// COW-RUS: Klang. Zwei Wege machen breit, beide liegen neben dem unveraenderten Original:
//   I / II   Eimerketten-Chorus nach dem Juno-60: ein Dreieck, rechts umgedreht, 1,66 bis 5,35 ms bei 0,513 oder 0,863 Hz.
//            Beide zusammen: 9,75 Hz und nur 3,3 bis 3,7 ms. Messwerte: github.com/pendragon-andyh/Juno60
//   TWINS    links etwas hoeher, rechts etwas tiefer, leicht verzoegert. Der Lesekopf springt nur dort, wo die Welle passt
// Danach die drei Zustaende, alle nur auf dem Effekt: DRUNK laesst Zeit und Tonhoehe torkeln, STONED bremst das Dreieck, wird dumpf und sackt ab,
// SPACED OUT schickt Echos im Tempo des Songs hin und her, jedes ein Stueck hoeher. Dann Mitte und Seite: WIDTH, BOING (Feder: gehalten Mono, losgelassen ueber das Ziel hinaus), MONO SUB (Trennung 24 dB, Mitte bekommt dieselbe Phase), SAFE.
// HQ: 4-fache statt 2-facher Ueberabtastung, echte Eimer mit eigenem Takt statt eines gleitenden Delays, laengere Interpolation.
#pragma once
#include "CowDsp.h"
#include "hoodsound.h"

namespace rus {

struct Settings
{
    float width = .5f, sway = .5f, detune = .36f, mix = .5f, rate = .5f, delay = .35f, drunkBy = .5f, stonedBy = .5f, spacedBy = .5f, sub = .55f, dust = 0, punch = 0;
    bool one = true, two = false, twins = false, mono = false, safe = false, on = true, hq = false, boing = false, drunk = false, stoned = false, spaced = false; double echo = 0.31;   // echo: Sekunden zwischen den Wiederholungen
};
inline double subHz (double v) { return v < 0.02 ? 0.0 : 20 * std::pow (25.0, v); }
inline double rateOf (double v) { return std::pow (4.0, v * 2 - 1); }
inline double centsOf (double v) { return 60 * std::pow (v, 1.575); }   // je Seite. Unten fein, oben kraeftig
inline double delayMs (double v) { return v * 40; }
// SPACED OUT: die Notenlaenge, die am naechsten an 0,31 s liegt
inline double echoSeconds (double bpm) { double best = 60 / bpm; for (double b : { 0.5, 0.25, 0.125 }) if (std::abs (std::log (b * 60 / bpm / 0.31)) < std::abs (std::log (best / 0.31))) best = b * 60 / bpm; return cow::clamp (best, 0.05, 0.5); }

// Fenster-Sinc-Interpolation. Tabelle einmal fuer alle
template <int taps> class Sinc
{
public:
    static const Sinc& get() { static const Sinc s; return s; }
    // liest v[(pos - d)], d >= taps / 2
    double read (const double* v, int mask, int pos, double d) const
    {
        const int whole = (int) d; const double p = (d - whole) * phases; const int k = (int) p; const float u = (float) (p - k); const float *a = t[(size_t) k].data(), *b = t[(size_t) k + 1].data(); double y = 0; const int first = pos - whole + taps / 2 - 1;
        for (int i = 0; i < taps; ++i) y += v[(size_t) ((first - i) & mask)] * (a[i] + (b[i] - a[i]) * u); return y;
    }
private:
    static constexpr int phases = 512; std::array<std::array<float, (size_t) taps>, phases + 1> t;
    static double bessel (double x) { double s = 1, q = 1; for (int k = 1; k < 30; ++k) { q *= x / (2 * k) * x / (2 * k); s += q; } return s; }
    Sinc()
    {
        const double beta = taps > 24 ? 9 : 6.5, cut = taps > 24 ? 0.965 : 0.93;
        for (int p = 0; p <= phases; ++p)
        {
            const double f = (double) p / phases; double sum = 0; std::array<double, (size_t) taps> w;
            for (int i = 0; i < taps; ++i) { const double x = i - (taps / 2 - 1) - f, q = x / (taps / 2.0); const double win = std::abs (q) < 1 ? bessel (beta * std::sqrt (1 - q * q)) / bessel (beta) : 0, a = cow::pi * x * cut; w[(size_t) i] = win * (std::abs (a) < 1e-9 ? 1 : std::sin (a) / a); sum += w[(size_t) i]; }
            for (int i = 0; i < taps; ++i) t[(size_t) p][(size_t) i] = (float) (w[(size_t) i] / sum);
        }
    }
};

struct Noise { uint32_t s = 22222; double next() { s = s * 1664525u + 1013904223u; return (double) (int32_t) s / 2147483648.0; } };

// Weiches Schlendern: zwischen Zufallswerten mit Kosinus, -1..1
struct Stroll { double from = 0, to = 0, x = 1; double tick (double step, Noise& n, bool used) { x += step; if (x >= 1) { x -= std::floor (x); from = to; to = n.next(); } if (! used) return 0; return from + (to - from) * (0.5 - 0.5 * std::cos (cow::pi * x)); } };

// Eine Eimerkette mit Filtern davor und dahinter. Laeuft in der Ueberabtastung
struct Bucket
{
    static constexpr int size = 4096, stages = 256;   // reicht fuer 10 ms bei 4 x 96 kHz
    std::vector<double> line; int pos = 0; cow::Svf f[4]; cow::Lowpass1 dc; std::array<double, 256> cell {}; int head = 0; double clock = 0, held = 0, before[3] {};
    void prepare() { line.assign (size, 0); reset(); }
    void reset() { std::fill (line.begin(), line.end(), 0.0); for (auto& q : f) q = {}; cell.fill (0); head = 0; clock = held = 0; before[0] = before[1] = before[2] = 0; dc = {}; }
    static double lp (cow::Svf& s, double x, const cow::Coef& c) { double l, b, h; s.tick (x, c, l, b, h); return l; }
    double tick (double x, double delay, const cow::Coef& a, const cow::Coef& b, double drive, double asym, double cDc, bool real)
    {
        x = lp (f[1], lp (f[0], x, a), b);
        { const double z = x * drive + asym; x = (std::tanh (z) - std::tanh (asym)) / (drive * (1 - std::tanh (asym) * std::tanh (asym))); }   // Eimer laufen weich voll
        double y;
        if (real)
        {   // Takt = Eimer / Verzoegerung. Der Wert steht bis zum naechsten Takt, Kanten anteilig gerechnet, damit nichts spiegelt
            const double step = stages / delay; double at = 0, area = 0, left = 1; clock += step;
            while (clock >= 1)
            {
                clock -= 1; const double when = std::max (0.0, 1 - clock / step - at); area += held * std::min (when, left); left -= std::min (when, left); at += when;
                const double u = std::min (1.0, at);
                const double p0 = before[2], p1 = before[1], p2 = before[0], p3 = x;   // Eingang zwischen den Samples, ein Sample spaeter
                const double in = p1 + 0.5 * u * (p2 - p0 + u * (2 * p0 - 5 * p1 + 4 * p2 - p3 + u * (3 * (p1 - p2) + p3 - p0)));
                held = cell[(size_t) head]; cell[(size_t) head] = in; head = (head + 1) & (stages - 1);
            }
            y = area + held * left; before[2] = before[1]; before[1] = before[0]; before[0] = x;
        }
        else
        {
            pos = (pos + 1) & (size - 1); line[(size_t) pos] = x; const double d = std::max (2.0, delay); const int i = (int) d; const double u = d - i;
            const double p0 = line[(size_t) ((pos - i + 1) & (size - 1))], p1 = line[(size_t) ((pos - i) & (size - 1))], p2 = line[(size_t) ((pos - i - 1) & (size - 1))], p3 = line[(size_t) ((pos - i - 2) & (size - 1))];
            y = p1 + 0.5 * u * (p2 - p0 + u * (2 * p0 - 5 * p1 + 4 * p2 - p3 + u * (3 * (p1 - p2) + p3 - p0)));
        }
        y = lp (f[3], lp (f[2], y, a), b); return y - dc.tick (y, cDc);
    }
};

// Ein Zwilling: Delay, dessen Lesekopf langsam wandert. Am Rand springt er auf die aehnlichste Stelle und blendet ueber
struct Twin
{
    std::vector<double> v; int mask = 0, pos = 0; double off = 0, old = 0, fade = 1, step = 1, similar = 1;
    void prepare (double sr) { int n = 1024; while (n < (int) (0.13 * sr) + 256) n *= 2; v.assign ((size_t) n, 0); mask = n - 1; reset (0.5, sr); }
    void reset (double start, double sr) { std::fill (v.begin(), v.end(), 0.0); pos = 0; off = start * reach (sr); fade = 1; }
    static double reach (double sr) { return 0.022 * sr; }
    // drift = Samples je Sample, negativ = hoeher
    // heard = false: laeuft weiter mit, rechnet aber keinen Ton
    double tick (double x, double base, double drift, double sr, bool fine, bool heard = true)
    {
        pos = (pos + 1) & mask; v[(size_t) pos] = x; off += drift; old += drift; const double top = reach (sr);
        const double floor = std::max (0.0, -drift) * 0.025 * sr;   // Platz lassen, damit der alte Kopf beim Ueberblenden weiterlaufen kann
        if (fade >= 1 && (off < floor || off > top)) jump (base, sr, off < floor);
        if (! heard) { if (fade < 1) fade += step; return 0; }
        double y = read (base + std::max (0.0, off), fine);
        if (fade < 1)
        {
            const double u = 0.5 - 0.5 * std::cos (cow::pi * fade), a = u, b = 1 - u; y = (y * a + read (base + std::max (0.0, old), fine) * b) / std::sqrt (a * a + b * b + 2 * a * b * similar); fade += step;
        }
        return y;
    }
    double read (double d, bool fine) const { d += fine ? 24 : 8; return fine ? Sinc<48>::get().read (v.data(), mask, pos, d) : Sinc<16>::get().read (v.data(), mask, pos, d); }
    void jump (double base, double sr, bool up)
    {
        const double top = reach (sr); const int by = std::max (1, (int) std::lround (sr / 24000)), n = (int) (0.011 * sr) / by, here = pos - (int) (base + cow::clamp (off, 0, top)); double best = -2; int bestLag = (int) (top * 0.7);
        auto score = [&] (int lag, int s) { double xy = 0, xx = 1e-12, yy = 1e-12; const int other = up ? here - lag : here + lag; for (int i = 0; i < n * by / s; ++i) { const double a = v[(size_t) ((here - i * s) & mask)], b = v[(size_t) ((other - i * s) & mask)]; xy += a * b; xx += a * a; yy += b * b; } return xy / std::sqrt (xx * yy); };
        for (int lag = (int) (top * 0.3); lag < (int) (top * 0.95); lag += by) { const double q = score (lag, by); if (q > best) { best = q; bestLag = lag; } }
        if (by > 1) { const int mid = bestLag; for (int lag = mid - by + 1; lag < mid + by; ++lag) { const double q = score (lag, by); if (q > best) { best = q; bestLag = lag; } } }
        old = cow::clamp (off, 0, top); off = up ? old + bestLag : old - bestLag; off = cow::clamp (off, 0, top); fade = 0; similar = cow::clamp (best, 0, 1); step = 1 / ((0.024 - 0.012 * similar) * sr);   // passt es schlecht, laenger blenden
    }
};

// Einfaches Delay fuer Absacken und Echos
struct Line
{
    std::vector<double> v; int mask = 0, pos = 0;
    void prepare (double samples) { int n = 256; while (n < (int) samples + 64) n *= 2; v.assign ((size_t) n, 0); mask = n - 1; pos = 0; }
    void clear() { std::fill (v.begin(), v.end(), 0.0); }
    void put (double x) { pos = (pos + 1) & mask; v[(size_t) pos] = x; }
    double read (double d) const { return Sinc<16>::get().read (v.data(), mask, pos, std::max (8.0, d)); }
};

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave, nach HAY-HAT. 22 Hz, denn auf dem Delay kann auch ein ganzer Song liegen. Laeuft nur mit, wenn die Platine etwas tut
struct RumbleCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 22 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
};

class Engine
{
public:
    copycow::HoodSound hood; RumbleCut lowRest;   // Platine unter der Plakette. begin und finish ruft der Prozessor
    cow::Resampler quality[2]; cow::Tap outL, outR; std::atomic<int> tapPos { 0 };
    std::atomic<float> wave { 0 }, swing { 0 }, fastness { 0 }, hitNow { 0 }, brake { 1 }, together { 1 }, spread { 0 }, tipsyL { 0 }, tipsyR { 0 }, spring { 1 }, sagNow { 0 };   // fuers Display

    void prepare (double sampleRate)
    {
        sr = sampleRate; hood.prepare (sr); lowRest.prepare (sr); const int stages = sr <= 50000 ? 1 : 0; for (int q = 0; q < 2; ++q) quality[q].prepare (stages + q); total = std::max (quality[0].latency, quality[1].latency); for (auto& q : quality) q.align (total, 0);
        for (auto& b : chain) b.prepare(); for (auto& t : twin) t.prepare (sr); for (auto& t : climb) t.prepare (sr); for (auto& s : sagLine) s.prepare (0.05 * sr); for (auto& e : echo) e.prepare (0.8 * sr); Sinc<16>::get(); Sinc<48>::get(); gate = {}; started = false; clear();
        cDc = cow::Shelf::coef (12, sr); cHissL = cow::Shelf::coef (900, sr); cHissH = cow::Shelf::coef (7500, sr); lfo = 0; noise = {}; for (auto& s : stroll) s = {}; build();
    }
    int latency() const { return total; }

    void process (float* l, float* r, int n, const Settings& s)
    {
        const double openA = started ? gate.open : 1, openB = gate.plan (s.hq, started, n, sr, [this] { build(); }); plan (s, n); auto& rs = quality[gate.hq]; float* io[] = { l, r }; std::array<std::array<float, 32>, 2> feed {}, raw; std::array<std::array<double, 32>, 2> time, shift; std::array<double, 32> tr, sp;
        const double inv = 1.0 / n;
        // Eingang: halb eigener Kanal, halb Mitte. So bleibt Stereo stereo
        for (int i = 0; i < n; ++i)
        {
            const double a = l[i], b = r[i], m = 0.5 * (a + b); feed[0][(size_t) i] = (float) (m + 0.5 * (a - m)); feed[1][(size_t) i] = (float) (m + 0.5 * (b - m));
            for (size_t c = 0; c < 2; ++c) { keep[c][(size_t) keepPos] = io[c][i]; raw[c][(size_t) i] = keep[c][(size_t) ((keepPos - total) & 511)]; } keepPos = (keepPos + 1) & 511;
            // Anschlag erkennen: schnelle gegen langsame Huellkurve. Der Klang kommt um die Latenz spaeter, PUNCH ist also schon da
            const double e = std::abs (m) + 0.5 * std::abs (a - b); quick += (e - quick) * (e > quick ? kUp : kDown); slow += (e - slow) * kSlow; const double ratio = quick / (slow + 2.0e-4), hit = cow::clamp ((ratio - 1.6) / 1.2, 0, 1);
            if (hit > 0.5) holdFor = holdLength; else if (holdFor > 0) --holdFor; const double want = holdFor > 0 ? 1.0 : hit; strike += (want - strike) * (want > strike ? kStrike : kLet); tr[(size_t) i] = strike;
            loud += (e - loud) * (e > loud ? kUp : kHiss);
            // Dreieck mit leicht runden Spitzen, dazu das Torkeln
            const double st = P.stoned + (Q.stoned - P.stoned) * ((i + 1) * inv); double hang = 1; if (st > 1.0e-5) { stuck += 0.143 / sr; if (stuck >= 1) stuck -= 1; hang = 1 - 0.94 * st * cow::clamp (0.5 + 1.4 * std::sin (2 * cow::pi * stuck), 0, 1); }   // STONED bleibt immer wieder haengen
            lfo += freq * hang / sr; if (lfo >= 1) lfo -= 1; const double tri = lfo < 0.25 ? 4 * lfo : lfo < 0.75 ? 2 - 4 * lfo : 4 * lfo - 4; soft += (tri - soft) * kRound; const double u = (i + 1) * inv;
            const double dr = P.drunk + (Q.drunk - P.drunk) * u; const bool reel = P.drunk > 0 || Q.drunk > 0; for (int k = 0; k < 4; ++k) walk[k] = stroll[k].tick ((k < 2 ? 1.3 : 0.55) * (1 + 0.23 * k) / sr, noise, reel); for (int k = 0; k < 2; ++k) flutter[k] = stroll[4 + k].tick (6.5 / sr, noise, reel);
            if (s.boing || spring1 != 1 || speed != 0)
            {   // Feder: zusammendruecken ohne Wackeln, loslassen mit
                const double w = 2 * cow::pi * (s.boing ? 2.6 : 2.9), damp = s.boing ? 1.0 : 0.17, goal = s.boing ? 0 : 1; speed += (w * w * (goal - spring1) - 2 * damp * w * speed) / sr; spring1 += speed / sr; if (! s.boing && std::abs (spring1 - 1) < 2.0e-4 && std::abs (speed) < 2.0e-3) { spring1 = 1; speed = 0; }
            }
            sp[(size_t) i] = std::max (0.0, spring1); depth += (depthTo - depth) * kGlide; const double mid = std::max (3.505, 1.66 + depth);
            for (size_t c = 0; c < 2; ++c)
            {
                time[c][(size_t) i] = 0.001 * (mid + (c ? -1 : 1) * depth * soft + dr * (1.35 * walk[c] + 0.05 * flutter[c]) + 0.9 * (1 - spring1));
                wait[c] += (waitTo[c] - wait[c]) * kWait; shift[c][(size_t) i] = wait[c] + 0.001 * sr * dr * 2.6 * (1 + walk[2 + c]) + 0.0026 * sr * (1 - spring1); shift[c][(size_t) i] = std::max (0.0, shift[c][(size_t) i]);
            }
        }
        // Chorus in der Ueberabtastung
        std::array<std::array<float, 32>, 2> cho = feed; float* cp[] = { cho[0].data(), cho[1].data() }; juce::dsp::AudioBlock<float> block (cp, 2, (size_t) n);
        if (P.chorus > 1.0e-5 || Q.chorus > 1.0e-5)
        {
            resting = false; auto up = rs.os->processSamplesUp (block); const int f = rs.factor; float* x[] = { up.getChannelPointer (0), up.getChannelPointer (1) };
            for (int i = 0; i < n * f; ++i) { const double u = (i + 1.0) / (n * f); for (size_t c = 0; c < 2; ++c) { const size_t k = (size_t) (i / f); const double a = k ? time[c][k - 1] : lastTime[c], d = a + (time[c][k] - a) * ((i % f) + 1) / f; x[c][i] = rs.delay ((int) c, (float) chain[c].tick (x[c][i], std::max (0.0004, d) * fs, coA, coB, P.drive + (Q.drive - P.drive) * u, 0.12, cDcOs, gate.hq)); } rs.step(); }
            rs.os->processSamplesDown (block);
        }
        else { for (auto& c : cho) c.fill (0); if (! resting) { resting = true; for (auto& b : chain) b.reset(); rs.reset(); } }
        for (size_t c = 0; c < 2; ++c) lastTime[c] = time[c][(size_t) n - 1];

        const bool woozy = P.woozy > 0 || Q.woozy > 0, floating = P.afloat > 0 || Q.afloat > 0 || Q.spaced > 0; if (! woozy && wasWoozy) { for (auto& s : stoneLp) s = {}; sagDepth = sagSeen = 0; } if (! floating && wasFloating) { for (auto& e : echo) e.clear(); for (auto& t : climb) t.reset (0.5, sr); } wasWoozy = woozy; wasFloating = floating;
        const bool twinsOn = P.twins > 1.0e-5 || Q.twins > 1.0e-5; std::array<std::array<double, 32>, 2> eff; int tap = tapPos.load (std::memory_order_relaxed);
        for (int i = 0; i < n; ++i)
        {
            const size_t I = (size_t) i; const double u = (i + 1) * inv; auto mixOf = [u] (double a, double b) { return a + (b - a) * u; };
            const double cg = mixOf (P.chorus, Q.chorus), tg = mixOf (P.twins, Q.twins), hiss = mixOf (P.hiss, Q.hiss) * std::min (1.0, loud * 6); double wv[2];
            for (size_t c = 0; c < 2; ++c)
            {
                double w = cho[c][I] * cg;
                const double tw = twin[c].tick (feed[c][I], total + shift[c][I], c ? driftDown : driftUp, sr, gate.hq, twinsOn); if (twinsOn) { double a, b, h; dull[c].tick (tw, coDull, a, b, h); w += mixOf (dullA, dullB) < 0.001 ? tw * tg : (tw + (a - tw) * mixOf (dullA, dullB)) * tg; }
                if (hiss > 1.0e-7) { double z = noise.next(); z -= hissLow[c].tick (z, cHissL); w += hissHigh[c].tick (z, cHissH) * hiss; }
                wv[c] = w;
            }
            sagLine[0].put (wv[0]); sagLine[1].put (wv[1]);   // laeuft immer mit, sonst knackt das Einschalten
            if (woozy)
            {   // Absacken: schnell tiefer, langsam zurueck
                const double in = mixOf (P.woozy, Q.woozy); sagDepth += (Q.stoned - sagDepth) * kSag; sagAt += 0.18 / sr; if (sagAt >= 1) sagAt -= 1; const double u2 = sagAt < 0.3 ? sagAt / 0.3 : (1 - sagAt) / 0.7, bend = 0.5 - 0.5 * std::cos (cow::pi * u2); sagSeen = bend * sagDepth;
                for (size_t c = 0; c < 2; ++c) { double a, b, h; stoneLp[c].tick (sagLine[c].read (8 + sr * (0.001 + 0.030 * sagSeen)), coStone, a, b, h); wv[c] += (a - wv[c]) * in; }
            }
            if (floating)
            {   // Echos springen auf die andere Seite und steigen dabei
                const double so = mixOf (P.spaced, Q.spaced); far += (farTo - far) * kSag; const double e0 = echo[0].read (far * sr), e1 = echo[1].read (far * 1.5 * sr), back = 0.4 + 0.3 * so;
                for (size_t c = 0; c < 2; ++c) { double z = wv[c] * mixOf (P.afloat, Q.afloat) + (c ? e0 : e1) * back; z -= airLow[c].tick (z, cAirL); z = airHigh[c].tick (z, cAirH); echo[c].put (std::tanh (climb[c].tick (z, 0, climbDrift, sr, false))); }
                wv[0] += e0 * so * 0.9; wv[1] += e1 * so * 0.9;
            }
            for (size_t c = 0; c < 2; ++c) eff[c][I] = wv[c];
        }
        if (hood.active())
        {   // BARN FIND und ANALOG leiern nur im Effekt, dein Original bleibt gerade stehen. In CLEAN laeuft das nicht mit, der Klang bleibt bitgleich
            std::array<std::array<float, 32>, 2> w; for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < (size_t) n; ++i) w[c][i] = (float) eff[c][i];
            hood.wobble (w[0].data(), w[1].data(), n); for (size_t c = 0; c < 2; ++c) for (size_t i = 0; i < (size_t) n; ++i) eff[c][i] = w[c][i];
        }
        for (int i = 0; i < n; ++i)
        {
            const size_t I = (size_t) i; const double u = (i + 1) * inv; auto mixOf = [u] (double a, double b) { return a + (b - a) * u; }; double y[2];
            const double tuck = mixOf (P.punch, Q.punch) * tr[I], wet = mixOf (P.wet, Q.wet) * (1 - tuck), wetOpen = openA + (openB - openA) * u, d0 = mixOf (P.dry, Q.dry), dry = d0 + (1 - d0) * std::max (tuck, 1 - wetOpen);
            for (size_t c = 0; c < 2; ++c) y[c] = raw[c][I] * dry + eff[c][I] * wet * wetOpen;
            // Mitte und Seite
            double mid = 0.5 * (y[0] + y[1]), side = 0.5 * (y[0] - y[1]); const double sb = mixOf (P.sub, Q.sub);
            { double lo, hi; const double all = midSplit.allpass (mid, coSub); sideSplit.tick (side, coSub, lo, hi); mid += (all - mid) * sb; side += (hi - side) * sb; }
            side *= mixOf (P.width, Q.width) * sp[I]; mm += (mid * mid - mm) * kMeter; ss += (side * side - ss) * kMeter;
            { const double want = ss > 1.0e-12 ? std::min (1.0, std::sqrt (0.62 * mm / ss)) : 1.0, w2 = std::max (0.2, want); guard += (w2 - guard) * (w2 < guard ? kBite : kFree); }
            side *= 1 + (guard - 1) * mixOf (P.safe, Q.safe); side *= mixOf (P.stereo, Q.stereo);
            const double o = mixOf (P.on, Q.on); y[0] = mid + side; y[1] = mid - side;
            for (size_t c = 0; c < 2; ++c) { double z = y[c] * o + raw[c][I] * (1 - o); if (! std::isfinite (z)) { z = 0; broken = true; } y[c] = cow::clamp (z, -8, 8); io[c][i] = o <= 0 ? raw[c][I] : (float) y[c]; }
            outL.put (tap, io[0][i]); outR.put (tap, io[1][i]); ++tap;
            xy += (y[0] * y[1] - xy) * kMeter; xx += (y[0] * y[0] - xx) * kMeter; yy += (y[1] * y[1] - yy) * kMeter;
        }
        tapPos.store (tap, std::memory_order_relaxed); if (broken) { broken = false; prepare (sr); }
        const auto R = std::memory_order_relaxed; wave.store ((float) (lfo * 2 * cow::pi), R); swing.store ((float) depth, R); fastness.store ((float) freq, R); spring.store ((float) spring1, R); hitNow.store ((float) (strike * Q.punch), R); brake.store ((float) (1 + (guard - 1) * Q.safe), R); together.store ((float) (xx * yy > 1.0e-16 ? xy / std::sqrt (xx * yy) : 1.0), R); spread.store ((float) (mm + ss > 1.0e-10 ? std::sqrt (ss / (mm + ss)) : 0.0), R); sagNow.store ((float) sagSeen, R); tipsyL.store ((float) (walk[2] * Q.drunk), R); tipsyR.store ((float) (walk[3] * Q.drunk), R);
        P = Q; dullA = dullB;
    }

private:
    struct Global { double dry = 1, wet = 0, chorus = 0, twins = 0, width = 1, sub = 0, punch = 0, safe = 0, stereo = 1, on = 1, drunk = 0, stoned = 0, spaced = 0, woozy = 0, afloat = 0, hiss = 0, drive = 0.5; } P, Q;
    void clear() { for (auto& b : chain) b.reset(); twin[0].reset (0.75, sr); twin[1].reset (0.2, sr); midSplit = sideSplit = {}; for (auto& d : dull) d = {}; for (auto& h : hissLow) h = {}; for (auto& h : hissHigh) h = {}; for (auto& k : keep) k.fill (0); keepPos = 0; quick = slow = strike = loud = 0; holdFor = 0; mm = ss = xx = yy = xy = 0; guard = 1; soft = 0; spring1 = 1; speed = 0; resting = true; for (auto& s : sagLine) s.clear(); for (auto& e : echo) e.clear(); climb[0].reset (0.5, sr); climb[1].reset (0.3, sr); for (auto& s : stoneLp) s = {}; for (auto& a : airLow) a = {}; for (auto& a : airHigh) a = {}; sagAt = sagDepth = sagSeen = stuck = 0; far = farTo; wasWoozy = wasFloating = false; for (auto& w : walk) w = 0; for (auto& f : flutter) f = 0; for (auto& t : lastTime) t = 0.0035; }
    // Alles, was von der Rechenrate abhaengt. Fordert keinen Speicher an
    void build()
    {
        auto& rs = quality[gate.hq]; rs.reset(); fs = sr * rs.factor; for (auto& b : chain) b.reset(); cDcOs = cow::Shelf::coef (12, fs); dustFor = -1; auto one = [this] (double t) { return 1 - std::exp (-1 / (t * sr)); };
        kUp = one (0.0005); kDown = one (0.022); kSlow = one (0.06); kStrike = one (0.0006); kLet = one (0.045); kHiss = one (0.35); kRound = one (0.004); kGlide = one (0.05); kWait = one (0.09); kMeter = one (0.12); kBite = one (0.03); kFree = one (0.4); kSag = one (0.35); cAirL = cow::Shelf::coef (220, sr); cAirH = cow::Shelf::coef (5200, sr); climbDrift = 1 - std::pow (2.0, 18.0 / 1200);
    }
    void plan (const Settings& s, int n)
    {
        const double k = started ? 1 - std::exp (-n / (0.012 * sr)) : 1; auto go = [k] (double& v, double w) { v += (w - v) * k; if (std::abs (v - w) < 1.0e-6) v = w; };
        const bool ch = s.one || s.two, both = s.one && s.two, any = ch || s.twins; const double share = ch && s.twins ? 0.74 : 1.0, m = any ? s.mix : 0;
        go (Q.dry, std::cos (m * cow::pi / 2)); go (Q.wet, std::sin (m * cow::pi / 2)); go (Q.chorus, ch ? share * 1.12 : 0); go (Q.twins, s.twins ? share : 0); go (Q.width, s.width * 2); go (Q.sub, subHz (s.sub) > 0 ? 1 : 0); go (Q.punch, s.punch); go (Q.safe, s.safe ? 1 : 0); go (Q.stereo, s.mono ? 0 : 1); go (Q.on, s.on ? 1 : 0); go (Q.drunk, s.drunk ? std::pow (s.drunkBy, 1.4) : 0); go (Q.stoned, s.stoned ? s.stonedBy : 0); go (Q.spaced, s.spaced && any ? s.spacedBy : 0); go (Q.woozy, s.stoned ? 1 : 0); go (Q.afloat, s.spaced && any ? 1 : 0); farTo = s.echo; if (! started) far = farTo; coStone.set (19000 * std::pow (0.07, Q.stoned), sr, 0.6); go (Q.hiss, any ? s.dust * s.dust * 0.03 : 0); go (Q.drive, 0.45 + 1.5 * s.dust);
        const double goal = (both ? 9.75 : s.two ? 0.863 : 0.513) * rateOf (s.rate), kf = started ? 1 - std::exp (-n / (0.08 * sr)) : 1; if (ch || ! started) logF += (std::log (goal) - logF) * kf; freq = std::exp (logF); if (ch || ! started) depthTo = (both ? 0.2 : 1.845) * 2 * s.sway; if (! started) depth = depthTo;
        const double cents = centsOf (s.detune); go (detune, cents); driftUp = 1 - std::pow (2.0, detune / 1200); driftDown = 1 - std::pow (2.0, -detune / 1200);
        const double base = 0.0015 + 0.001 * delayMs (s.delay); waitTo[0] = base * 0.72 * sr; waitTo[1] = base * sr; if (! started) { wait[0] = waitTo[0]; wait[1] = waitTo[1]; }
        holdLength = (int) ((0.010 + 0.0007 * delayMs (s.delay)) * sr) + total;
        go (dust, s.dust); if (dust != dustFor) { dustFor = dust; const double fc = 10500 * std::pow (0.3, dust); coA.set (fc, fs, 0.5412); coB.set (fc, fs, 1.3066); coDull.set (fc * 1.25, sr, 0.6); } go (dullB, std::min (1.0, s.dust / 0.15));
        const double f = subHz (s.sub); if (f > 0) { if (P.sub < 1.0e-6 || ! started) logSub = std::log (f); else logSub += (std::log (f) - logSub) * k; } if (logSub != subFor) { subFor = logSub; coSub.set (std::exp (logSub), sr, 0.70710678); }
        if (! started) { started = true; P = Q; dullA = dullB; }
    }
    double sr = 48000, fs = 96000, lfo = 0, soft = 0, freq = 0.5, logF = -0.67, depth = 1.845, depthTo = 1.845, detune = 9, driftUp = 0, driftDown = 0, dust = 0, dustFor = -1, logSub = 4.8, subFor = -99, cDc = 0, cDcOs = 0, cHissL = 0, cHissH = 0, quick = 0, slow = 0, strike = 0, loud = 0, mm = 0, ss = 0, xx = 0, yy = 0, xy = 0, guard = 1, spring1 = 1, speed = 0, dullA = 0, dullB = 0, stuck = 0, sagAt = 0, sagDepth = 0, sagSeen = 0, far = 0.31, farTo = 0.31, climbDrift = 0;
    double kUp = 0, kDown = 0, kSlow = 0, kStrike = 0, kLet = 0, kHiss = 0, kRound = 0, kGlide = 0, kWait = 0, kMeter = 0, kBite = 0, kFree = 0, kSag = 0, cAirL = 0, cAirH = 0, wait[2] {}, waitTo[2] {}, walk[4] {}, flutter[2] {}, lastTime[2] {};
    int total = 0, keepPos = 0, holdFor = 0, holdLength = 0; bool started = false, broken = false, resting = true, wasWoozy = false, wasFloating = false; cow::QualityGate gate; Noise noise; Stroll stroll[6]; Bucket chain[2]; Twin twin[2], climb[2]; Line sagLine[2], echo[2];
    cow::Coef coA, coB, coDull, coSub, coStone; cow::Split midSplit, sideSplit; std::array<cow::Svf, 2> dull, stoneLp; std::array<cow::Lowpass1, 2> hissLow, hissHigh, airLow, airHigh; std::array<std::array<float, 512>, 2> keep {};
};
} // namespace rus
