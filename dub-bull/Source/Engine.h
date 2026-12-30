// Der Klang von DUB-BULL: eine Echoschleife auf Band. TIME ist ein schwerer Motor, der die Tonhoehe mitreisst, REPEAT sagt, wie lange
// jedes Echo steht, HORNS ist Tuer und Farbe zugleich: in der Mitte zu, links geht es dunkel auf, rechts duenn.
// Hits im Sequencer sind Impulse, sie stossen HORNS an und fallen mit DECAY zurueck. Ist HORNS zu, werfen sie den Klang gefaerbt ins Echo,
// ist es offen, reissen sie an allem, was gerade klingt.
// Laeuft unter 60 kHz mit doppelter Abtastrate. Alles, was sich bewegt, faehrt je Sample oder alle 16, sonst rauscht es beim Drehen.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "CowDsp.h"
#include "hoodsound.h"

namespace dub {

// Die ersten zwoelf stehen auf dem Geraet und sind Ziele von MILK-SHAKE. CHEW, TAIL und STONED gab es bis 1.0.1 als Regler,
// sie klingen in alten Projekten weiter. DRUNK bringt heute STONED mit, SPACED OUT bringt TAIL mit
enum Knob { Horns, Swing /* TIME */, Rep, Dirt, Moo, Drunk, Spaced, Glide, Decay, Mix, Level, Length, kOwn, Chew = kOwn, Tail, Stoned, kKnobs };
enum Move { Throw, Ole, Stampede, kMoves };   // THROW und OLE nur noch fuer Projekte aus 1.0, STAMPEDE fuer die bis 1.1
constexpr int kTimes = 13, kBar = 16, kSteps = 64;              // ein Schritt ist immer ein Sechzehntel, 16 sind ein Takt, hoechstens vier Takte
struct NoteValue { const char* name; double beats; };
inline const NoteValue kNotes[kTimes] = { { "1/64", 1.0 / 16 }, { "1/32", 1.0 / 8 }, { "1/16T", 1.0 / 6 }, { "1/16", 1.0 / 4 }, { "1/8T", 1.0 / 3 }, { "1/16D", 3.0 / 8 }, { "1/8", 1.0 / 2 }, { "1/4T", 2.0 / 3 }, { "1/8D", 3.0 / 4 }, { "1/4", 1 }, { "1/4D", 1.5 }, { "1/2", 2 }, { "1 BAR", 4 } };
constexpr double kLongest = 8;                                        // Sekunden, reicht fuer einen Takt bis 30 BPM

struct Settings
{
    std::array<float, kKnobs> v { 0.5f, 8.0f / 12, 0.63f, 0.2f, 0, 0, 0, 0, 0.45f, 0.5f, 0.7f, 15.0f / 63, 0, 0, 0 };
    std::array<bool, kMoves> move { false, false, false }; std::array<uint64_t, kMoves> steps { 0, 0, 0 };   // steps: ein Bit je Schritt
    std::array<float, kSteps> lane {};                                                                   // HORNS je Schritt, -1 bis 1, 0 kein Hit. Bis 0.05 flach (bis 1.1): Farbe des Reglers
    bool seq = false, free = false, grab = false, on = true, hits = true, dark = false, thin = false, hold = false;   // grab: die Hand liegt auf TIME, hold: auf HORNS. hits aus (bis 1.1): Echo immer offen, auch in der Mitte. dark und thin ebenso nur noch bis 1.1
    int hood = 0; float noise = 0;                                                                       // Platine unter der Plakette
};
inline bool flat (float x) { return std::abs (x) < 0.05f; }
inline double stepsOf (double decay) { return 0.5 * std::pow (32.0, decay); }                            // DECAY in Schritten, danach sind noch 5 % uebrig
inline double shape (double t, double len) { return std::exp (-3 * t / len); }                           // Rueckfall eines Hits, t und len in derselben Einheit
inline double glideMs (double g) { return 1.2 * std::pow (220.0, g); }
inline double horns (const Settings& s) { const double a = s.v[Horns] * 2.0 - 1; return std::abs (a) < 0.04 ? 0 : a; }          // -1 dunkel, 0 zu, 1 duenn
inline double openAt (double horn) { return cow::clamp ((std::abs (horn) - 0.04) / 0.16, 0, 1); }           // wie weit HORNS das Echo aufmacht
inline int noteIndex (const Settings& s) { return std::clamp ((int) std::lround (s.v[Swing] * 12), 0, kTimes - 1); }
inline double beatsOf (const Settings& s)
{
    if (! s.free && ! s.grab) return kNotes[noteIndex (s)].beats; const double x = cow::clamp (s.v[Swing], 0, 1) * 12; const int i = std::min (11, (int) x); return kNotes[i].beats * std::pow (kNotes[i + 1].beats / kNotes[i].beats, x - i);
}
inline double secondsOf (const Settings& s, double bpm) { return cow::clamp (beatsOf (s) * 60 / bpm, 0.005, kLongest); }
inline int lengthOf (double v) { return 1 + std::clamp ((int) std::lround (v * (kSteps - 1)), 0, kSteps - 1); } inline float lengthKnob (int steps) { return (float) (steps - 1) / (kSteps - 1); }
inline long long countAt (double beat) { return (long long) std::floor (beat * 4 + 1.0e-6); }                 // Sechzehntel seit Songanfang
inline int wrap (long long n, int length) { return (int) (((n % length) + length) % length); }             // ungerade Laengen wandern gegen den Takt

// Ringspeicher, gelesen mit 16 Punkten Sinc, aus MOO-BIUS. Der Anfang steht am Ende noch einmal, so liegen die 16 immer am Stueck
struct Tape
{
    static constexpr int taps = 16, phases = 512; std::vector<float> v; int M = 0, w = 0;
    static const std::vector<float>& table()
    {
        static const std::vector<float> t = [] { std::vector<float> r ((size_t) ((phases + 1) * taps)); auto bessel = [] (double x) { double s = 1, y = 1; for (int k = 1; k < 40; ++k) { y *= x * x / (4.0 * k * k); s += y; } return s; };
            for (int p = 0; p <= phases; ++p) { double sum = 0; auto at = [&] (int k) -> float& { return r[(size_t) (p * taps + taps - 1 - k)]; }; for (int k = 0; k < taps; ++k) { const double x = k - 7 - (double) p / phases, u = x / 8, y = std::abs (u) >= 1 ? 0 : (std::abs (x) < 1.0e-9 ? 1.0 : std::sin (cow::pi * x) / (cow::pi * x)) * bessel (7 * std::sqrt (1 - u * u)) / bessel (7); at (k) = (float) y; sum += y; } for (int k = 0; k < taps; ++k) at (k) /= (float) sum; } return r; }(); return t;
    }
    void prepare (int least) { int n = 1024; while (n < least + 64) n *= 2; v.assign ((size_t) (n + taps), 0); M = n - 1; w = 0; }
    void put (double x) { w = (w + 1) & M; v[(size_t) w] = (float) x; if (w < taps) v[(size_t) (w + M + 1)] = (float) x; }
    double read (double d) const
    {
        d = std::max (9.0, d); const int i = (int) d; const double p = (d - i) * phases; const int q = std::min (phases - 1, (int) p); const float g = (float) (p - q), *a = table().data() + q * taps, *b = a + taps, *x = v.data() + ((w - i - 8) & M); float s[4] = {};
        for (int k = 0; k < taps; k += 4) for (int j = 0; j < 4; ++j) s[j] += (a[k + j] + g * (b[k + j] - a[k + j])) * x[k + j];
        return (double) s[0] + s[1] + s[2] + s[3];
    }
};
// Wert, der bis zum naechsten Rechenschritt (16 Samples) gerade durchfaehrt
struct Ramp { double y = 0, d = 0; void to (double x) { d = (x - y) / 16; } void set (double x) { y = x; d = 0; } double next() { return y += d; } };
struct OnePole { double s = 0; double low (double x, double k) { return s += (x - s) * k; } double high (double x, double k) { s += (x - s) * k; return x - s; } };

class Engine
{
public:
    // Fuers Bild. history: was ins Echo ging, 100 Werte je Sekunde
    static constexpr int histSize = 4096; std::array<std::atomic<float>, histSize> history {}; std::atomic<int> histAt { 0 };
    std::atomic<float> inLevel { 0 }, wetL { 0 }, wetR { 0 }, delay { 0.375f }, bend { 0 }, feedback { 0.5f }, mouth { 0 }, beatNow { 0 }; std::atomic<int> stage { 0 }, step { -1 }, moves { 0 };
    std::atomic<float> hornsNow { 0 }, push { 0 }, key { 0 };   // wo HORNS wirklich steht, Farbe des laufenden Hits, wie weit DARK (-1) oder THIN (1) schon zieht
    copycow::HoodSound hood;
    int latency() const { return over ? rs.latency : 0; }

    void prepare (double sampleRate)
    {
        base = sampleRate; over = base < 60000; if (over) { rs.prepare (1); sr = base * 2; } else sr = base; Tape::table();
        for (size_t c = 0; c < 2; ++c) { auto& q = ch[c]; q = {}; q.tape.prepare ((int) ((kLongest + 0.3) * sr)); q.missed.prepare ((int) ((kLongest + 0.3) * sr)); q.comb.assign (8192, 0); static const int len[2][3] = { { 1117, 1723, 2657 }, { 1201, 1811, 2549 } }; for (size_t k = 0; k < 3; ++k) { q.ap[k].b.assign ((size_t) (len[c][k] * sr / 44100), 0); q.ap[k].i = 0; } }
        for (auto& d : dryLine) d.fill (0); dryPos = 0; count = 0; t = 0; free = 0; fresh = true; st = 0; now = 0; m0 = m1 = 1; xf = 1; tv = 0; holdN = 0; histCount = 0; was = -1; ht = 999; hv = off = key0 = tone = print = handNow = 0; hood.prepare (sampleRate); low.prepare (sampleRate); topIn = topL = topR = 0; for (auto& h : history) h.store (0, std::memory_order_relaxed);
    }

    // hoechstens 32 Samples
    void process (float* L, float* R, int n, const Settings& s, double bpm, double beat, bool playing)
    {
        goal = s; tempo = bpm; running = playing; if (playing) free = beat; float* x[2] = { L, R }; std::array<std::array<float, 32>, 2> wet; const int late = latency();
        for (size_t c = 0; c < 2; ++c) std::copy (x[c], x[c] + n, wet[c].begin()); float* w[2] = { wet[0].data(), wet[1].data() };
        if (over)
        {
            juce::dsp::AudioBlock<float> b (w, 2, (size_t) n); auto up = rs.os->processSamplesUp (b); float* u[2] = { up.getChannelPointer (0), up.getChannelPointer (1) }; core (u[0], u[1], n * 2);
            for (int i = 0; i < n * 2; ++i) { for (int c = 0; c < 2; ++c) u[c][i] = rs.delay (c, u[c][i]); rs.step(); } rs.os->processSamplesDown (b);
        }
        else core (w[0], w[1], n);
        hood.begin (s.on ? s.hood : 0, s.on ? s.noise : 0.0f, n); hood.wobble (w[0], w[1], n);   // Platine: es leiert nur das Echo
        const double k = 1 - std::exp (-1 / (0.005 * base)); const float fall = (float) std::exp (-1 / (0.09 * base));
        for (int i = 0; i < n; ++i)
        {
            dry += (dryGoal - dry) * k; if (std::abs (dryGoal - dry) < 1.0e-5) dry = dryGoal; topIn = std::max (topIn * fall, std::max (std::abs (L[i]), std::abs (R[i]))); topL = std::max (topL * fall, std::abs (wet[0][(size_t) i])); topR = std::max (topR * fall, std::abs (wet[1][(size_t) i]));
            for (size_t c = 0; c < 2; ++c) { auto& z = dryLine[c]; z[(size_t) dryPos] = x[c][i]; x[c][i] = (float) (z[(size_t) ((dryPos - late) & 127)] * dry) + wet[c][(size_t) i]; } dryPos = (dryPos + 1) & 127;
        }
        hood.finish (L, R, n); low.run (L, R, n, hood.active());
        inLevel.store (topIn, std::memory_order_relaxed); wetL.store (topL, std::memory_order_relaxed); wetR.store (topR, std::memory_order_relaxed);
    }

private:
    // Sanfter Tiefschnitt hinter der Platine, 25 Hz mit 12 dB je Oktave. Laeuft nur mit, wenn sie etwas tut, und blendet weich ein. Vorlage: HAY-HAT
    struct LowCut
    {
        double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double rate) { *this = {}; g = std::tan (cow::pi * 25 / rate); fade = (float) (1 / (0.03 * rate)); }
        void run (float* l, float* r, int n, bool on)
        {
            if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; } static constexpr double damp = 1.4142136; float* x[2] = { l, r };
            for (int j = 0; j < n; ++j) { mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade); for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; } }
        }
    };
    struct Allpass { std::vector<float> b; size_t i = 0; double tick (double x) { const double d = b[i], o = d - 0.62 * x; b[i] = (float) (x + 0.62 * o); if (++i >= b.size()) i = 0; return o; } };
    struct Chan { Tape tape, missed; OnePole inH1, inH2, inL1, inL2, hp, lp, throat; std::vector<double> comb; std::array<double, 4> f {}; std::array<Allpass, 3> ap; double held = 0; cow::Svf thin, dark, inThin, inDark; };
    static double go (double& a, double b, double k) { a += (b - a) * k; if (std::abs (b - a) < 1.0e-6) a = b; return a; }
    // Bandpass, Gewinn 1 in der Mitte
    static double mouthBand (double x, double f, double q, double* z) { const double k = 1 / q, a1 = 1 / (1 + f * (f + k)), v3 = x - z[1], v1 = a1 * z[0] + f * a1 * v3, v2 = z[1] + f * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return v1 * k; }

    void control()   // alle 16 Samples
    {
        const double dt = 16 / sr; auto k = [dt] (double sec) { return 1 - std::exp (-dt / sec); }; t += dt; free += dt * tempo / 60; const double beat = free, beats = dt * tempo / 60;
        for (size_t i = 0; i < kKnobs; ++i) { const double want = i == Horns ? horns (goal) : goal.v[i]; if (fresh) v[i] = want; else if (i != Swing) go (v[i], want, k (0.016)); }
        const double stoned = std::max (v[Stoned], v[Drunk] * 0.5), tail = std::max (v[Tail], std::min (1.0, v[Spaced] * 1.6));
        // Ohne laufenden Song steht der Sequencer. THROW, OLE und STAMPEDE: Schalter oder Schritt, beides tut dasselbe
        const long long count16 = countAt (beat + 0.006 * tempo / 60);   // einen Hauch frueher, der Anschlag gehoert zum Hit
         const int at = running ? wrap (count16, lengthOf (goal.v[Length])) : -1; const bool live = goal.seq && at >= 0; auto lit = [&] (int m) { return goal.on && (goal.move[(size_t) m] || (live && (goal.steps[(size_t) m] >> at & 1))); }; const bool T = lit (Throw), O = lit (Ole), Z = lit (Stampede);
        // HORNS-Spur: ein Hit stoesst HORNS an, DECAY sagt, wie lange es zurueckfaellt. Die Hand am Regler geht vor
        if (! live) { was = -1; ht = 999; } else { ht += beats * 4; if (count16 != was) { was = count16; if (goal.lane[(size_t) at] != 0) { hv = goal.lane[(size_t) at]; ht = 0; } } }
        const double env = live && ! goal.hold ? shape (ht, stepsOf (v[Decay])) : 0, en = env > 0.02 ? std::min (1.0, env * 1.6) : 0, to = flat ((float) hv) ? v[Horns] : hv; go (off, (to - v[Horns]) * env, fresh ? 1 : k (glideMs (v[Glide]) / 1000)); double he = cow::clamp (v[Horns] + off, -1, 1);
        // DARK und THIN ziehen HORNS innerhalb eines Schlags hinueber und lassen es ebenso wieder los
        { const double want = goal.dark ? -1 : goal.thin ? 1 : 0, d = dt * std::max (1.2, tempo / 60); key0 += cow::clamp (want - key0, -d, d); } const double e = std::abs (key0), hand = e * e * (3 - 2 * e); he += ((key0 < 0 ? -0.9 : 0.9) - he) * hand;
        // open: wie weit HORNS von Hand offen ist. Zu: der Hit faerbt, was er hineinwirft, so kommt das Echo auch spaeter in seiner Farbe. Offen: er dreht alles
        const double open1 = goal.hits ? openAt (v[Horns]) : 1, shut = (1 - open1) * (1 - hand), own = off * shut, paint = flat ((float) hv) ? 0 : hv * std::sqrt (env) * shut; go (tone, cow::clamp (he - own, -1, 1), fresh ? 1 : k (0.0005)); go (print, paint, fresh ? 1 : k (0.0005));
        const double want = secondsOf (goal, tempo); if (fresh) { D = want; tv = 0; }
        { const double wn = 2 * cow::pi * (goal.grab ? 3.4 : 2.1); tv += (wn * wn * std::log (want / D) - 2 * (goal.grab ? 0.75 : 0.38) * wn * tv) * dt; tv = cow::clamp (tv, -3 / D, 1.8 / D); D = cow::clamp (D * std::exp (tv * dt), 0.004, kLongest); }
        double send = T || ! goal.hits ? 1 : std::max ({ en, hand, open1, goal.grab ? 0.8 : 0.0 }), fb = 0.2 + 0.86 * v[Rep]; if (O) send = T ? 1 : 0; if (Z) { send = O ? 0.3 : std::max (0.45, goal.hits ? en * 0.6 : 0.0); fb = std::max (fb, 0.93); } if (goal.grab) fb = std::max (fb, 0.86);   // solange die Hand auf TIME liegt, bleibt die Fahne stehen
        const double lo = std::max (0.0, -tone), hi = std::max (0.0, tone), mix = v[Mix]; if (! goal.on) send = 0; go (sendNow, send, fresh ? 1 : k (send > sendNow ? 0.001 : 0.0055)); go (handNow, goal.hits && goal.on ? std::max (hand, open1) : 0, fresh ? 1 : k (0.0055)); go (fbNow, fb, fresh ? 1 : k (0.0067)); go (wetNow, goal.on ? (1 + (goal.hits ? 0.15 : 0.5) * hi) * std::min (1.0, 2 * mix) : 0, fresh ? 1 : k (0.016));
        dryGoal = goal.on ? O ? 0 : (1 - 0.35 * tone * tone) * std::min (1.0, 2 - 2 * mix) : 1; if (fresh) dry = dryGoal;
        // STAMPEDE: mit jedem Schlag halbiert sich die Schleife, bis zum Achtel. Weich umgeblendet
        if (Z) { st += beats; const int q = std::min (3, 1 + (int) st); if (q != now && xf >= 1) { m0 = m1; now = q; m1 = std::pow (0.5, q); xf = 0; } } else { st = 0; if (now != 0 && xf >= 1) { m0 = m1; m1 = 1; now = 0; xf = 0; } }
        double F = 12000 * std::pow (0.16, stoned) * (1 - 0.45 * v[Dirt]), H = 45.0 * (1 + now); F = cow::clamp (F, 260, sr * 0.4); H = std::min (H, F * 0.6);
        auto pole = [this] (double f) { return 1 - std::exp (-2 * cow::pi * std::min (f, sr * 0.45) / sr); }; il = pole (F); ih = pole (H); lp = pole (F * 3); hp = pole (std::min (900.0, H * 0.3));
        thinC.set (25 * std::pow (100.0, hi), sr, 1 / 0.95); darkC.set (std::min (sr * 0.45, 16000 * std::pow (0.022, lo)), sr, 1 / 0.95);   // HORNS, hinter der Schleife
        { const double a = std::max (0.0, -print), b = std::max (0.0, print); inThinC.set (25 * std::pow (100.0, b), sr, 1 / 0.95); inDarkC.set (std::min (sr * 0.45, 16000 * std::pow (0.022, a)), sr, 1 / 0.95); printMix.to (std::min (1.0, std::abs (print) / 0.05)); printGain = 1 + 1.3 * a + 0.05 * b; hand1.to (handNow); }   // dieselbe Farbe vor der Schleife, fuer Hits
        drive = 1 + v[Dirt] * v[Dirt] * 14; send1.to (sendNow * 1.15); fb1.to (fbNow); cross.to (v[Spaced] * 0.8); every = std::max (1, (int) std::lround (1 + v[Dirt] * sr / 9000));
        for (int i = 0; i < 2; ++i) wob[i].to (sr * (v[Drunk] * (0.0055 * std::sin (t * 6.1 + i * 1.3) + 0.012 * std::sin (t * 2.3 + i) + 0.02) + stoned * 0.055 * (0.5 + 0.5 * std::sin (t * 1.15 + i * 0.3)) + 0.0004 * std::sin (t * 3 + i * 2) + 0.0004)); len.to (D * sr);
        const double c3 = 0.5 + 0.5 * std::cos (2 * cow::pi * beat * 3), chew = 1 - v[Chew] * 0.92 * (1 - std::pow (c3, 0.8)), pan = tail * std::sin (cow::pi * beat), loud = v[Level] / 0.7, g = wetNow * std::pow (drive, 0.35) * (1 + 0.55 * lo + 0.4 * hi) * loud * loud * chew; out[0].to (g * std::sqrt (1 - pan)); out[1].to (g * std::sqrt (1 + pan));
        double u = beat * 60 / tempo / std::max (0.05, D); u -= std::floor (u); const double open = std::pow (std::sin (cow::pi * std::min (1.0, u * 1.15)), 2); fa = std::tan (cow::pi * (230 + 420 * open) / sr); fo = std::tan (cow::pi * (620 + 480 * open) / sr); throat.to (sr / (98 + 34 * std::sin (cow::pi * u)));   // MOO macht einmal je Echo das Maul auf
        if (fresh) { for (auto* r : { &printMix, &hand1, &send1, &fb1, &cross, &wob[0], &wob[1], &len, &out[0], &out[1], &throat }) r->set (r->y + r->d * 16); fresh = false; }
        auto put = [] (std::atomic<float>& a, double x) { a.store ((float) x, std::memory_order_relaxed); }; put (hornsNow, he); put (push, en > 0.05 ? hv : 0); put (key, key0); put (delay, D); put (bend, tv * D); put (feedback, fbNow); put (mouth, open); put (beatNow, std::fmod (beat, 64.0)); stage.store (now, std::memory_order_relaxed); step.store (goal.seq ? at : -1, std::memory_order_relaxed); moves.store ((T ? 1 : 0) | (O ? 2 : 0) | (Z ? 4 : 0), std::memory_order_relaxed);
        histCount += dt * 100; while (histCount >= 1) { histCount -= 1; const int h = histAt.load (std::memory_order_relaxed), nx = (h + 1) & (histSize - 1); const float old = history[(size_t) h].load (std::memory_order_relaxed); history[(size_t) nx].store (std::max ((float) std::min (1.0, topIn * sendNow * 1.3), old * 0.93f), std::memory_order_relaxed); histAt.store (nx, std::memory_order_relaxed); }
    }
    void core (float* L, float* R, int n)
    {
        for (int k = 0; k < n; ++k)
        {
            if (! (count & 15)) { count = 16; control(); } ++count; if (xf < 1) xf = std::min (1.0, xf + 1 / (sr * 0.008)); holdN = (holdN + 1) % every;
            const double x[2] = { L[k], R[k] }, d = len.next(), se = send1.next(), fb = fb1.next(), X = cross.next(), cd = throat.next(), pm = printMix.next(), hd = hand1.next(); double y[2], o[2]; at = (at + 1) & 8191;
            for (int i = 0; i < 2; ++i)
            {
                auto& c = ch[(size_t) i]; const double w = wob[i].next() + 9; double q = c.tape.read (d * m1 + w * m1 + 9 * (1 - m1)); if (xf < 1) q = q * xf + c.tape.read (d * m0 + w * m0 + 9 * (1 - m0)) * (1 - xf);
                if (hd > 0.0005) q += hd * c.missed.read (d * m1 + w * m1 + 9 * (1 - m1));   // was gerade gespielt wurde, liegt bereit: ein Wurf von Hand antwortet sofort
                q = c.lp.low (c.hp.high (q, hp), lp); double u = q;
                if (v[Moo] > 0.002)   // Kehle (Kammfilter) und zwei Formanten
                {
                    const double r = (double) at - cd + 16384; const int j = (int) r; const double f = r - j, z = c.comb[(size_t) (j & 8191)] * (1 - f) + c.comb[(size_t) ((j + 1) & 8191)] * f, e = u * 0.5 + c.throat.low (z, 1 - std::pow (0.65, 48000 / sr)) * 0.93; c.comb[(size_t) at] = std::tanh (e);
                    const double m = mouthBand (e, fa, 5, &c.f[0]) * 1.5 + mouthBand (e, fo, 7, &c.f[2]) * 0.9; q = u * (1 - 0.3 * v[Moo]) + m * v[Moo] * 0.16; u = u * (1 - 0.7 * v[Moo]) + m * v[Moo] * 1.15;
                }
                if (v[Dirt] > 0.002) { q = std::tanh (q * drive) / drive; if (holdN == 0) c.held = u; u = std::tanh ((u + (c.held - u) * v[Dirt] * v[Dirt] * 0.8) * drive) / drive; }
                { double z = q; for (auto& p : c.ap) z = p.tick (z); z = (z - q) * v[Spaced] * 0.75; q += z; u += z; }   // laeuft immer mit, sonst knackt es beim Aufdrehen
                y[i] = q; o[i] = u;
            }
            for (int i = 0; i < 2; ++i) { auto& c = ch[(size_t) i]; double in = c.inL2.low (c.inL1.low (c.inH2.high (c.inH1.high (x[i], ih), ih), il), il); c.missed.put (in * std::max (0.0, 1.15 - se));
                { double l, m, h; c.inThin.tick (in, inThinC, l, m, h); c.inDark.tick (h, inDarkC, l, m, h); in += (l * printGain - in) * pm; }
                c.tape.put (std::tanh (in * se + fb * (y[i] * (1 - X) + y[1 - i] * X))); double l, m, h; c.thin.tick (o[i] * out[i].next(), thinC, l, m, h); c.dark.tick (h, darkC, l, m, h); (i ? R : L)[k] = (float) l; }
        }
    }

    double base = 48000, sr = 96000; bool over = true, fresh = true, running = false; cow::Resampler rs; std::array<Chan, 2> ch; Settings goal; std::array<double, kKnobs> v {};
    Ramp printMix, hand1, send1, fb1, cross, wob[2], len, out[2], throat; std::array<std::array<float, 128>, 2> dryLine {}; cow::Coef thinC, darkC, inThinC, inDarkC; double printGain = 1; LowCut low; int dryPos = 0, count = 0, at = 0, now = 0, every = 1, holdN = 0; float topIn = 0, topL = 0, topR = 0;
    long long was = -1; double tempo = 120, free = 0, t = 0, D = 0.375, tv = 0, ht = 999, hv = 0, off = 0, key0 = 0, tone = 0, print = 0, handNow = 0, sendNow = 0, fbNow = 0.5, wetNow = 1, dry = 1, dryGoal = 1, st = 0, m0 = 1, m1 = 1, xf = 1, il = 1, ih = 0, lp = 1, hp = 0, drive = 1, fa = 0, fo = 0, histCount = 0;
};
} // namespace dub
