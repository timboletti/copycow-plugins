// Der Klang von DUB-BULL: eine Echoschleife auf Band. HORNS faerbt, was hineingeht, TIME ist ein schwerer Motor, der die Tonhoehe
// mitreisst, THROW, OLE und STAMPEDE spielen die Schleife. Schalter und Schritte des Sequencers tun dasselbe.
// Laeuft unter 60 kHz mit doppelter Abtastrate. Alles, was sich bewegt, faehrt je Sample, sonst rauscht es beim Drehen an TIME.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include "CowDsp.h"

namespace dub {

enum Knob { Horns, Swing /* TIME */, Dirt, Moo, Chew, Tail, Drunk, Stoned, Spaced, kKnobs };
enum Move { Throw, Ole, Stampede, kMoves };
constexpr int kTimes = 13, kSteps = 16;
struct NoteValue { const char* name; double beats; };
inline const NoteValue kNotes[kTimes] = { { "1/64", 1.0 / 16 }, { "1/32", 1.0 / 8 }, { "1/16T", 1.0 / 6 }, { "1/16", 1.0 / 4 }, { "1/8T", 1.0 / 3 }, { "1/16D", 3.0 / 8 }, { "1/8", 1.0 / 2 }, { "1/4T", 2.0 / 3 }, { "1/8D", 3.0 / 4 }, { "1/4", 1 }, { "1/4D", 1.5 }, { "1/2", 2 }, { "1 BAR", 4 } };
constexpr double kLongest = 8;                                        // Sekunden, reicht fuer einen Takt bis 30 BPM

struct Settings
{
    std::array<float, kKnobs> v { 0.5f, 8.0f / 12, 0.2f, 0, 0, 0.4f, 0, 0, 0 };
    std::array<bool, kMoves> move { false, false, false }; std::array<int, kMoves> steps { 0, 0, 0 };   // steps: ein Bit je Schritt
    bool seq = false, free = false, grab = false, on = true; int bars = 1;                               // grab: die Hand liegt auf TIME
};
inline double horns (const Settings& s) { const double a = s.v[Horns] * 2.0 - 1; return std::abs (a) < 0.04 ? 0 : a; }          // -1 dunkel, 0 aus, 1 duenn
inline int noteIndex (const Settings& s) { return std::clamp ((int) std::lround (s.v[Swing] * 12), 0, kTimes - 1); }
inline double beatsOf (const Settings& s)
{
    if (! s.free && ! s.grab) return kNotes[noteIndex (s)].beats; const double x = cow::clamp (s.v[Swing], 0, 1) * 12; const int i = std::min (11, (int) x); return kNotes[i].beats * std::pow (kNotes[i + 1].beats / kNotes[i].beats, x - i);
}
inline double secondsOf (const Settings& s, double bpm) { return cow::clamp (beatsOf (s) * 60 / bpm, 0.005, kLongest); }
inline int stepAt (double beat, int bars) { const auto n = (long long) std::floor (beat / (bars / 4.0) + 1.0e-6); return (int) (((n % kSteps) + kSteps) % kSteps); }

// Ringspeicher, gelesen mit 16 Punkten Sinc, aus MOO-BIUS
struct Tape
{
    static constexpr int taps = 16, phases = 512; std::vector<float> v; int M = 0, w = 0;
    static const std::vector<float>& table()
    {
        static const std::vector<float> t = [] { std::vector<float> r ((size_t) ((phases + 1) * taps)); auto bessel = [] (double x) { double s = 1, y = 1; for (int k = 1; k < 40; ++k) { y *= x * x / (4.0 * k * k); s += y; } return s; };
            for (int p = 0; p <= phases; ++p) { double sum = 0; for (int k = 0; k < taps; ++k) { const double x = k - 7 - (double) p / phases, u = x / 8, y = std::abs (u) >= 1 ? 0 : (std::abs (x) < 1.0e-9 ? 1.0 : std::sin (cow::pi * x) / (cow::pi * x)) * bessel (7 * std::sqrt (1 - u * u)) / bessel (7); r[(size_t) (p * taps + k)] = (float) y; sum += y; } for (int k = 0; k < taps; ++k) r[(size_t) (p * taps + k)] /= (float) sum; } return r; }(); return t;
    }
    void prepare (int least) { int n = 1024; while (n < least + 64) n *= 2; v.assign ((size_t) n, 0); M = n - 1; w = 0; }
    void put (double x) { w = (w + 1) & M; v[(size_t) w] = (float) x; }
    double read (double d) const
    {
        d = std::max (9.0, d); const int i = (int) d; const double p = (d - i) * phases; const int q = std::min (phases - 1, (int) p); const float g = (float) (p - q), *a = table().data() + q * taps, *b = a + taps; double s = 0;
        for (int k = 0; k < taps; ++k) s += (a[k] + g * (b[k] - a[k])) * v[(size_t) ((w - (i + k - 7)) & M)]; return s;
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
    int latency() const { return over ? rs.latency : 0; }

    void prepare (double sampleRate)
    {
        base = sampleRate; over = base < 60000; if (over) { rs.prepare (1); sr = base * 2; } else sr = base; Tape::table();
        for (size_t c = 0; c < 2; ++c) { auto& q = ch[c]; q = {}; q.tape.prepare ((int) ((kLongest + 0.3) * sr)); q.comb.assign (8192, 0); static const int len[2][3] = { { 1117, 1723, 2657 }, { 1201, 1811, 2549 } }; for (size_t k = 0; k < 3; ++k) { q.ap[k].b.assign ((size_t) (len[c][k] * sr / 44100), 0); q.ap[k].i = 0; } }
        for (auto& d : dryLine) d.fill (0); dryPos = 0; count = 0; t = 0; free = 0; fresh = true; hold = 0.55; st = 0; now = 0; m0 = m1 = 1; xf = 1; tv = 0; holdN = 0; env = 0; histCount = 0; topIn = topL = topR = 0; for (auto& h : history) h.store (0, std::memory_order_relaxed);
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
        const double k = 1 - std::exp (-1 / (0.005 * base)); const float fall = (float) std::exp (-1 / (0.09 * base));
        for (int i = 0; i < n; ++i)
        {
            dry += (dryGoal - dry) * k; if (std::abs (dryGoal - dry) < 1.0e-5) dry = dryGoal; topIn = std::max (topIn * fall, std::max (std::abs (L[i]), std::abs (R[i]))); topL = std::max (topL * fall, std::abs (wet[0][(size_t) i])); topR = std::max (topR * fall, std::abs (wet[1][(size_t) i]));
            for (size_t c = 0; c < 2; ++c) { auto& z = dryLine[c]; z[(size_t) dryPos] = x[c][i]; x[c][i] = (float) (z[(size_t) ((dryPos - late) & 127)] * dry) + wet[c][(size_t) i]; } dryPos = (dryPos + 1) & 127;
        }
        inLevel.store (topIn, std::memory_order_relaxed); wetL.store (topL, std::memory_order_relaxed); wetR.store (topR, std::memory_order_relaxed);
    }

private:
    struct Allpass { std::vector<float> b; size_t i = 0; double tick (double x) { const double d = b[i], o = d - 0.62 * x; b[i] = (float) (x + 0.62 * o); if (++i >= b.size()) i = 0; return o; } };
    struct Chan { Tape tape; OnePole inH1, inH2, inL1, inL2, hp, lp, throat; std::vector<double> comb; std::array<double, 4> f {}; std::array<Allpass, 3> ap; double held = 0; };
    static double go (double& a, double b, double k) { a += (b - a) * k; if (std::abs (b - a) < 1.0e-6) a = b; return a; }
    // Bandpass, Gewinn 1 in der Mitte
    static double mouthBand (double x, double f, double q, double* z) { const double k = 1 / q, a1 = 1 / (1 + f * (f + k)), v3 = x - z[1], v1 = a1 * z[0] + f * a1 * v3, v2 = z[1] + f * v1; z[0] = 2 * v1 - z[0]; z[1] = 2 * v2 - z[1]; return v1 * k; }

    void control()   // alle 16 Samples
    {
        const double dt = 16 / sr; auto k = [dt] (double sec) { return 1 - std::exp (-dt / sec); }; t += dt; free += dt * tempo / 60; const double beat = free;
        for (size_t i = 0; i < kKnobs; ++i) { const double want = i == Horns ? horns (goal) : goal.v[i]; if (fresh) v[i] = want; else if (i != Swing) go (v[i], want, k (0.016)); }
        // Schalter oder Schritt, beides tut dasselbe. Ohne laufenden Song steht der Sequencer
        const int at = running ? stepAt (beat, goal.bars) : -1; auto lit = [&] (int m) { return goal.on && (goal.move[(size_t) m] || (goal.seq && at >= 0 && (goal.steps[(size_t) m] >> at & 1))); }; const bool T = lit (Throw), O = lit (Ole), Z = lit (Stampede);
        const double want = secondsOf (goal, tempo); if (fresh) { D = want; tv = 0; }
        { const double wn = 2 * cow::pi * (goal.grab ? 3.4 : 2.1); tv += (wn * wn * std::log (want / D) - 2 * (goal.grab ? 0.75 : 0.38) * wn * tv) * dt; tv = cow::clamp (tv, -3 / D, 1.8 / D); D = cow::clamp (D * std::exp (tv * dt), 0.004, kLongest); }
        const double a = std::abs (horns (goal)), amount = a < 0.04 ? 0.55 : 0.3 + 0.64 * std::pow (a, 0.8) + (a > 0.94 ? (a - 0.94) * 2 : 0); if (T) hold = std::max (0.74, amount); else hold += (amount - hold) * k (1.33);
        double send = T ? 1 : a < 0.04 ? 0 : std::min (1.0, a * 1.5), fb = std::max (amount, hold); if (O) { send = T ? 1 : 0; fb = std::max (fb, 0.88); } if (Z) { send = O ? 0.3 : 0.45; fb = 0.93; } if (goal.grab) { fb = std::max (fb, 0.86); hold = std::max (hold, 0.8); }   // solange die Hand auf TIME liegt, bleibt die Fahne stehen
        const double lo = std::max (0.0, -v[Horns]), hi = std::max (0.0, v[Horns]); if (! goal.on) send = 0; go (sendNow, send, fresh ? 1 : k (0.0055)); go (fbNow, fb, fresh ? 1 : k (0.0067)); go (wetNow, goal.on ? 1 + 0.5 * hi : 0, fresh ? 1 : k (0.016)); dryGoal = goal.on ? O ? 0 : 1 - 0.35 * v[Horns] * v[Horns] : 1; if (fresh) dry = dryGoal;
        // STAMPEDE: mit jedem Schlag halbiert sich die Schleife, bis zum Achtel. Weich umgeblendet
        if (Z) { st += dt * tempo / 60; const int q = std::min (3, 1 + (int) st); if (q != now && xf >= 1) { m0 = m1; now = q; m1 = std::pow (0.5, q); xf = 0; } } else { st = 0; if (now != 0 && xf >= 1) { m0 = m1; m1 = 1; now = 0; xf = 0; } }
        double F = 11000 * std::pow (0.05, lo) * std::pow (0.16, v[Stoned]) * (1 - 0.45 * v[Dirt]), H = 45 * std::pow (42.0, hi) * (1 + now); F = cow::clamp (F, 260, sr * 0.4); H = std::min (H, F * 0.6);
        auto pole = [this] (double f) { return 1 - std::exp (-2 * cow::pi * std::min (f, sr * 0.45) / sr); }; il = pole (F); ih = pole (H); lp = pole (F * 3); hp = pole (std::min (900.0, H * 0.3));
        drive = 1 + v[Dirt] * v[Dirt] * 14; send1.to (sendNow * (1.15 + 1.6 * hi + 0.25 * lo)); fb1.to (fbNow); cross.to (v[Spaced] * 0.8); every = std::max (1, (int) std::lround (1 + v[Dirt] * sr / 9000));
        for (int i = 0; i < 2; ++i) wob[i].to (sr * (v[Drunk] * (0.0055 * std::sin (t * 6.1 + i * 1.3) + 0.012 * std::sin (t * 2.3 + i) + 0.02) + v[Stoned] * 0.055 * (0.5 + 0.5 * std::sin (t * 1.15 + i * 0.3)) + 0.0004 * std::sin (t * 3 + i * 2) + 0.0004)); len.to (D * sr);
        // full: lange Fahnen stapeln sich und werden sonst zu laut. CHEW kaut Triolen, TAIL braucht zwei Schlaege je Runde, MOO macht einmal je Echo das Maul auf
        const double c3 = 0.5 + 0.5 * std::cos (2 * cow::pi * beat * 3), chew = 1 - v[Chew] * 0.92 * (1 - std::pow (c3, 0.8)), pan = v[Tail] * std::sin (cow::pi * beat), full = std::pow (cow::clamp ((1 - fbNow * fbNow) / 0.45, 0.06, 1), 0.24), g = wetNow * full * std::pow (drive, 0.35) * chew; out[0].to (g * std::sqrt (1 - pan)); out[1].to (g * std::sqrt (1 + pan));
        double u = beat * 60 / tempo / std::max (0.05, D); u -= std::floor (u); const double open = std::pow (std::sin (cow::pi * std::min (1.0, u * 1.15)), 2); fa = std::tan (cow::pi * (230 + 420 * open) / sr); fo = std::tan (cow::pi * (620 + 480 * open) / sr); throat.to (sr / (98 + 34 * std::sin (cow::pi * u)));
        if (fresh) { for (auto* r : { &send1, &fb1, &cross, &wob[0], &wob[1], &len, &out[0], &out[1], &throat }) r->set (r->y + r->d * 16); fresh = false; }
        delay.store ((float) D, std::memory_order_relaxed); bend.store ((float) (tv * D), std::memory_order_relaxed); feedback.store ((float) fbNow, std::memory_order_relaxed); mouth.store ((float) open, std::memory_order_relaxed); beatNow.store ((float) std::fmod (beat, 64.0), std::memory_order_relaxed); stage.store (now, std::memory_order_relaxed); step.store (goal.seq ? at : -1, std::memory_order_relaxed); moves.store ((T ? 1 : 0) | (O ? 2 : 0) | (Z ? 4 : 0), std::memory_order_relaxed);
        env = std::max ((double) topIn, env * 0.98); histCount += dt * 100; while (histCount >= 1) { histCount -= 1; const int h = histAt.load (std::memory_order_relaxed), nx = (h + 1) & (histSize - 1); const float old = history[(size_t) h].load (std::memory_order_relaxed); history[(size_t) nx].store (std::max ((float) std::min (1.0, topIn * sendNow * 1.3), old * 0.93f), std::memory_order_relaxed); histAt.store (nx, std::memory_order_relaxed); }
    }
    void core (float* L, float* R, int n)
    {
        for (int k = 0; k < n; ++k)
        {
            if (! (count & 15)) { count = 16; control(); } ++count; if (xf < 1) xf = std::min (1.0, xf + 1 / (sr * 0.008)); holdN = (holdN + 1) % every;
            const double x[2] = { L[k], R[k] }, d = len.next(), se = send1.next(), fb = fb1.next(), X = cross.next(), cd = throat.next(); double y[2], o[2]; at = (at + 1) & 8191;
            for (int i = 0; i < 2; ++i)
            {
                auto& c = ch[(size_t) i]; const double w = wob[i].next() + 9; double q = c.tape.read (d * m1 + w * m1 + 9 * (1 - m1)); if (xf < 1) q = q * xf + c.tape.read (d * m0 + w * m0 + 9 * (1 - m0)) * (1 - xf);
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
            for (int i = 0; i < 2; ++i) { auto& c = ch[(size_t) i]; const double in = c.inL2.low (c.inL1.low (c.inH2.high (c.inH1.high (x[i], ih), ih), il), il); c.tape.put (std::tanh (in * se + fb * (y[i] * (1 - X) + y[1 - i] * X))); (i ? R : L)[k] = (float) (o[i] * out[i].next()); }
        }
    }

    double base = 48000, sr = 96000; bool over = true, fresh = true, running = false; cow::Resampler rs; std::array<Chan, 2> ch; Settings goal; std::array<double, kKnobs> v {};
    Ramp send1, fb1, cross, wob[2], len, out[2], throat; std::array<std::array<float, 128>, 2> dryLine {}; int dryPos = 0, count = 0, at = 0, now = 0, every = 1, holdN = 0; float topIn = 0, topL = 0, topR = 0;
    double tempo = 120, free = 0, t = 0, D = 0.375, tv = 0, hold = 0.55, sendNow = 0, fbNow = 0.5, wetNow = 1, dry = 1, dryGoal = 1, st = 0, m0 = 1, m1 = 1, xf = 1, il = 1, ih = 0, lp = 1, hp = 0, drive = 1, fa = 0, fo = 0, env = 0, histCount = 0;
};
} // namespace dub
