// MOOCHLA, der ganze Klang, ohne JUCE: Komplex-Oszillator (FM), Wavefolder, Low Pass Gate, Echos, Scheune.
// Aus dem Mockup uebertragen. Oszillator, Falter und Gate laufen mit vierfacher Abtastrate, damit harte Faltungen sauber bleiben.
// Eine Huellkurve je Stimme oeffnet Lautstaerke, Filter, Falter und Verbiegung zugleich.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

namespace moo
{
enum Fader { Tune, Ratio, Twist, Fold, Skew, Attack, Decay, Tone, Wood, Speed, kFaders };
enum Source { SLoop, SChaos, SKeys, SPress, kSources };
constexpr double kPi = 3.14159265358979323846;
constexpr double kRatio[12] = { .25, .5, 1, 1.41, 1.5, 2, 2.76, 3, 3.5, 4, 5, 7 };
constexpr double kC = 65.406391;   // Ton 0: MIDI 36, in Ableton C1
inline double clamp (double v, double a, double b) { return v < a ? a : v > b ? b : v; }
// Ziele, die leiser reagieren, bekommen mehr Hub
inline double reach (int t) { return t == Twist ? 1.5 : t == Skew ? 1.4 : t == Tone ? 1.3 : t == Wood ? 1.6 : 1.0; }

struct Sound
{
    std::array<double, kFaders> v { .5, .18, .15, .42, .5, 0, .42, .85, .85, .5 };
    double drunk = 0, stoned = 0, spaced = 0, room = .25, level = .75;
    bool operator== (const Sound& o) const { return v == o.v && drunk == o.drunk && stoned == o.stoned && spaced == o.spaced && room == o.room && level == o.level; }
    double val (int k) const { return clamp (v[(size_t) k], 0, 1); }
    double ratio() const { return kRatio[(int) std::lround (val (Ratio) * 11)]; }
    double drive() const { return .5 + std::pow (val (Fold), 1.7) * 6; }
    double index() const { return val (Twist) * val (Twist) * 4.5; }
    double length() const { return .04 * std::pow (75.0, val (Decay)) * (1 + stoned * .6); }
    double rise() const { return .0012 + val (Attack) * val (Attack) * 1.1 + stoned * .03; }
};

struct Rng { uint32_t s = 1; double next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s / 4294967296.0; } double bi() { return next() * 2 - 1; } };

// Sinus fuer eine Phase in Umdrehungen, Fehler unter 1e-6
inline double sine (double t)
{
    t -= std::floor (t + .5); if (t > .25) t = .5 - t; else if (t < -.25) t = -.5 - t; const double x = t * 2 * kPi, y = x * x;
    return x * (1 + y * (-1.0 / 6 + y * (1.0 / 120 + y * (-1.0 / 5040 + y * (1.0 / 362880 - y / 39916800)))));
}

// Dasselbe fuer vier Unterschritte auf einmal, ohne Verzweigung, damit der Compiler SIMD daraus macht. Phase zwischen -1000 und 1000
constexpr int kMaxOver = 8;
inline void sines (const float* t, float* o, int n)
{
    for (int i = 0; i < n; ++i)
    {
        const float a = t[i] - (float) ((int) (t[i] + 1024.5f) - 1024), b = a < 0 ? -a : a, c = .5f - b, d = b < c ? b : c, x = d * 6.28318530718f, y = x * x;
        const float q = x * (1 + y * (-1.0f / 6 + y * (1.0f / 120 + y * (-1.0f / 5040 + y * (1.0f / 362880 - y / 39916800))))); o[i] = a < 0 ? -q : q;
    }
}
// 2 hoch x, Fehler unter 1e-7. Fuer x um 2 bis 20
inline double pow2 (double x) { const int i = (int) (x + 1024.5) - 1024; const double f = (x - i) * .69314718055994531; const uint64_t b = (uint64_t) (i + 1023) << 52; double e; std::memcpy (&e, &b, 8); return e * (1 + f * (1 + f * (.5 + f * (1.0 / 6 + f * (1.0 / 24 + f * (1.0 / 120 + f * (1.0 / 720 + f / 5040))))))); }
inline double tangent (double x) { if (x > .45) return std::tan (x); const double y = x * x; return x * (1 + y * (1.0 / 3 + y * (2.0 / 15 + y * (17.0 / 315 + y * (62.0 / 2835 + y * (1382.0 / 155925 + y * (21844.0 / 6081075 + y * 929569.0 / 638512875))))))); }

//==============================================================================
struct Barn   // Hall: acht Leitungen, je Kanal vier davon mit anderem Vorzeichen
{
    void prepare (double sr)
    {
        static const double ms[8] = { 23.7, 29.3, 33.1, 38.9, 43.3, 50.9, 57.1, 63.7 }, ap[3] = { 4.3, 7.9, 12.1 };
        for (size_t i = 0; i < 8; ++i) { line[i].assign ((size_t) (ms[i] * sr / 1000) | 1, 0.0f); at[i] = 0; g[i] = std::pow (10.0, -3 * ms[i] / 1000 / 1.9); lp[i] = 0; }
        for (size_t i = 0; i < 3; ++i) { pass[i].assign ((size_t) (ap[i] * sr / 1000) | 1, 0.0f); pa[i] = 0; }
        damp = 1 - std::exp (-2 * kPi * 4200 / sr); quiet = 1 << 30;
    }
    bool idle() const { return quiet > (int) line[7].size() * 2; }
    void process (double in, double& l, double& r)
    {
        l = r = 0; if (std::abs (in) > 1.0e-7) quiet = 0; if (idle()) return;
        double x = in; for (size_t i = 0; i < 3; ++i) { auto& b = pass[i][pa[i]]; const double y = b - .6 * x; b = (float) (x + .6 * y); x = y; if (++pa[i] >= pass[i].size()) pa[i] = 0; }
        double o[8], sum = 0; for (size_t i = 0; i < 8; ++i) { lp[i] += (line[i][at[i]] - lp[i]) * damp; o[i] = lp[i] * g[i]; sum += o[i]; }
        for (size_t i = 0; i < 8; ++i) { line[i][at[i]] = (float) (o[i] - sum * .25 + (i & 1 ? -x : x)); if (++at[i] >= line[i].size()) at[i] = 0; }
        l = (o[0] + o[1] - o[2] + o[3] - o[4] + o[5] + o[6] - o[7]) * kGain; r = (o[0] - o[1] + o[2] + o[3] + o[4] + o[5] - o[6] - o[7]) * kGain;
        if (std::abs (l) + std::abs (r) < 1.0e-6) ++quiet; else quiet = 0;
    }
    static constexpr double kGain = .125;
    std::array<std::vector<float>, 8> line; std::array<size_t, 8> at {}; std::array<double, 8> g {}, lp {}; std::array<std::vector<float>, 3> pass; std::array<size_t, 3> pa {}; double damp = .5; int quiet = 1 << 30;
};

//==============================================================================
struct Strike { double s = 0, vel = 1, pan = 0, dec = 1; bool echo = false; };

class Engine
{
public:
    static constexpr int kVoices = 12;
    void prepare (double rate, int over = 4, uint32_t seed = 77)
    {
        sr = rate; os = over; sr4 = sr * os; for (auto& v : vo) v = {}; rng.s = seed; barn.prepare (sr); last = 0; queued = 0; hp[0] = hp[1] = {}; first = true; clock = 0;
        // Achtpoliger Butterworth vor dem Ausduennen
        const double f = std::min (20000.0, sr * .43); for (int i = 0; i < 4; ++i) { const double w = 2 * kPi * f / sr4, q = 1 / (2 * std::sin (kPi * (2 * i + 1) / 16)), a = std::sin (w) / (2 * q), c = std::cos (w), a0 = 1 + a; auto& b = dec[(size_t) i]; b.b0 = (1 - c) / 2 / a0; b.b1 = 2 * b.b0; b.a1 = -2 * c / a0; b.a2 = (1 - a) / a0; for (int k = 0; k < 2; ++k) b.x[k] = b.y[k] = 0; }
        hpk = std::exp (-2 * kPi * 25 / sr);
    }
    void stop() { for (auto& v : vo) v.e = v.stage = 0; queued = 0; }
    int waiting() const { return queued; }
    void drop() { int keep = 0; for (int i = 0; i < queued; ++i) if (queue[(size_t) i].hit.echo) queue[(size_t) keep++] = queue[(size_t) i]; queued = keep; }   // Song gestoppt: nur die Echos klingen zu Ende

    // Ein Ton aus Fingern oder Sequencer. loose: DRUNK darf ihn verspaeten
    void note (const Sound& p, double s, double vel, bool loose, double beat, double delay = 0)
    {
        const double wait = delay + (loose ? rng.next() * p.drunk * beat * .12 : 0); add (wait, { s, vel, 0, 1, false });
        if (p.spaced > .02) for (int k = 1; k < 4; ++k) add (wait + k * beat * .75, { s + k * 12, vel * p.spaced * .6 * std::pow (.6, k - 1), k % 2 ? .85 : -.85, .7, true });
    }
    // Rechnet n Samples dazu. now: Regler samt Kabeln. onHit bekommt jeden Ton in dem Moment, in dem er klingt
    template <typename F> void process (const Sound& now, double bend, float* l, float* r, int n, F&& onHit)
    {
        while (n > 0)
        {
            int m = std::min (n, 16); for (int i = 0; i < queued; ++i) { auto& q = queue[(size_t) i]; if (q.at < 1) { const auto h = q.hit; queue[(size_t) i] = queue[(size_t) --queued]; start (now, h); onHit (h); --i; } else m = std::min (m, (int) q.at); }
            run (now, bend, l, r, m); for (int i = 0; i < queued; ++i) queue[(size_t) i].at -= m; l += m; r += m; n -= m;
        }
    }
    bool sounding() const { for (auto& v : vo) if (v.stage) return true; return queued > 0 || ! barn.idle(); }
    double glow() const { return newest < 0 ? 0 : vo[(size_t) newest].e; }
    Rng rng; std::array<double, kVoices> detune = [] { std::array<double, kVoices> a; a.fill (1); return a; }();   // Faktor je Stimme, fuer ANALOG und BARN FIND
private:
    struct Voice { double f = 110, ft = 110, fk = 1, e = 0, vel = 0, t = 0, at = 0, de = 0, ka = 0, kd = 0, kr = 0, pl = 0, pr = 0, dz = 1, o = 0, m = 0, ic1 = 0, ic2 = 0; int stage = 0; uint32_t born = 0; };
    struct Smooth { double v = 0, step = 0; void go (double to, double k, int n, bool jump) { if (jump) { v = to; step = 0; return; } step = (to - v) * k / n; } double next() { return v += step; } };
    struct Due { double at = 0; Strike hit; };
    struct Biquad { double b0 = 0, b1 = 0, a1 = 0, a2 = 0, x[2] {}, y[2] {}; void go (double* s) { for (int c = 0; c < 2; ++c) { const double in = s[c], o = b0 * in + x[c]; x[c] = b1 * in - a1 * o + y[c]; y[c] = b0 * in - a2 * o; s[c] = o; } } };
    struct High { double x = 0, y = 0; };
    void add (double wait, const Strike& s) { if (queued < (int) queue.size()) queue[(size_t) queued++] = { wait * sr, s }; }
    void start (const Sound& p, const Strike& h)
    {
        int pickd = 0; double least = 1e9; for (int i = 0; i < kVoices; ++i) { const auto& v = vo[(size_t) i]; const double q = v.stage ? v.e + (v.stage == 1 ? 1 : 0) - (double) (clock - v.born) * 1.0e-3 : -1e6; if (q < least) { least = q; pickd = i; } }
        auto& v = vo[(size_t) pickd]; if (! h.echo) newest = pickd; v.born = ++clock; const double f = kC * std::exp2 ((h.s + rng.bi() * p.drunk * .8) / 12);
        const bool slide = p.stoned > .02 && last > 0; v.ft = f; v.f = slide ? last : f; v.fk = slide ? 1 - std::exp (-1 / (sr * (.01 + p.stoned * .14))) : 1; if (! h.echo) last = f;
        if (! v.stage) v.ic1 = v.ic2 = v.o = v.m = v.e = 0;   // frische Stimme beginnt immer gleich
        v.dz = 1 + rng.bi() * p.drunk * .6; const double pan = h.pan != 0 ? h.pan : rng.bi() * .15; v.pl = std::cos ((pan + 1) * kPi / 4); v.pr = std::sin ((pan + 1) * kPi / 4);
        v.vel = h.vel; v.at = p.rise(); v.de = p.length() * h.dec; v.t = 0; v.stage = 1; v.ka = 1 - std::exp (-3 / (sr * v.at)); v.kd = 1 - std::exp (-1 / (sr * v.de * .34)); v.kr = 1 - std::exp (-1 / (sr * v.de * .5));
    }
    void run (const Sound& p, double bend, float* l, float* r, int n)
    {
        const double k = 1 - std::exp (-n / (sr * .015)), w = p.val (Wood), u = clamp ((.85 - w) / .85, 0, 1) * .55, ix = p.index(), d = p.drive() / 10, lv = p.level;
        tr.go (std::exp2 ((p.val (Tune) - .5) * 2 + bend / 12), k, n, first); rt.go (p.ratio(), k, n, first); sx.go (ix * (.35 + u), k, n, first); dx.go (ix * (.8 - u), k, n, first); sd.go (d * (.5 + u), k, n, first); dd.go (d * (.6 - u), k, n, first);
        sk.go ((p.val (Skew) * 2 - 1) * .12, k, n, first); lf.go (std::max (std::log2 (10.0), std::log2 (15000.0) - 6.4 * w - 7.5 * (1 - p.val (Tone))), k, n, first); le.go (6.4 * w, k, n, first); out.go (lv < .01 ? 0 : lv * lv / .5625 * .75, k, n, first); room.go (p.room * .9, k, n, first); first = false;
        const double lim = std::min (22000.0, sr4 * .45);
        for (int i = 0; i < n; ++i)
        {
            const double T = tr.next(), R = rt.next(), SX = sx.next(), DX = dx.next(), SD = sd.next(), DD = dd.next(), SK = sk.next(), LF = lf.next(), LE = le.next(), G = out.next(), RM = room.next(); double bl[kMaxOver] {}, br[kMaxOver] {}; bool any = false;
            for (size_t c = 0; c < vo.size(); ++c)
            {
                auto& v = vo[c]; if (! v.stage) continue;
                any = true; v.f += (v.ft - v.f) * v.fk; v.t += 1 / sr; const double e0 = v.e;
                if (v.stage == 1) { v.e += (v.vel - v.e) * v.ka; if (v.t >= v.at) v.stage = 2; } else if (v.stage == 2) { v.e += (v.vel * .22 - v.e) * v.kd; if (v.t >= v.at + v.de * .6) v.stage = 3; } else { v.e -= v.e * v.kr; if (v.e < 3.0e-6) { v.stage = 0; v.e = 0; continue; } }
                const double f = v.f * T * detune[c] / sr4, fm = f * R, dev = SX + DX * v.e, dr = (SD + DD * v.e) * v.dz, fc = std::min (lim, pow2 (LF + LE * v.e)), g = tangent (kPi * fc / sr4), kq = .912, a1 = 1 / (1 + g * (g + kq)), a2 = g * a1, a3 = g * a2, de = (v.e - e0) / os; double e = e0;
                // Erst alle Phasen, dann alle Sinus, zuletzt das Filter. So rechnet der Prozessor vier Unterschritte zugleich
                float a[kMaxOver], b[kMaxOver]; for (int j = 0; j < os; ++j) a[j] = (float) (v.m + fm * (j + 1)); v.m += fm * os; sines (a, b, os);
                for (int j = 0; j < os; ++j) { v.o += f * (1 + dev * (double) b[j]); a[j] = (float) v.o; } sines (a, b, os);
                const float D = (float) (2.5 * dr), S = (float) (2.5 * SK); for (int j = 0; j < os; ++j) a[j] = D * b[j] + S; sines (a, b, os);   // sin (pi/2 * 10 * x)
                for (int j = 0; j < os; ++j)
                {
                    e += de; const double v3 = (double) b[j] - v.ic2, v1 = a1 * v.ic1 + a2 * v3, v2 = v.ic2 + a2 * v.ic1 + a3 * v3; v.ic1 = 2 * v1 - v.ic1; v.ic2 = 2 * v2 - v.ic2; const double y = v2 * e; bl[j] += y * v.pl; br[j] += y * v.pr;
                }
                if (v.m > 1) v.m -= std::floor (v.m);
                if (v.o > 1 || v.o < 0) v.o -= std::floor (v.o);
            }
            double yl = 0, yr = 0; if (any) tail = 4000; if (tail > 0) { --tail; double s[2] {}; for (int j = 0; j < os; ++j) { s[0] = bl[j]; s[1] = br[j]; for (auto& b : dec) b.go (s); } yl = s[0]; yr = s[1]; }
            auto high = [this] (High& h, double x) { const double y = hpk * (h.y + x - h.x); h.x = x; h.y = std::abs (y) < 1.0e-15 ? 0 : y; return h.y; }; yl = high (hp[0], yl); yr = high (hp[1], yr);
            double wl, wr; barn.process ((yl + yr) * RM, wl, wr); l[i] = (float) ((yl + wl) * G); r[i] = (float) ((yr + wr) * G);
        }
    }
    double sr = 48000, sr4 = 192000, hpk = .99, last = 0; int os = 4, queued = 0, newest = -1, tail = 0; bool first = true; uint32_t clock = 0;
    std::array<Voice, kVoices> vo; std::array<Due, 256> queue; std::array<Biquad, 4> dec; High hp[2]; Barn barn; Smooth tr, rt, sx, dx, sd, dd, sk, lf, le, out, room;
};

//==============================================================================
// Ring-Sequencer: Toene 0 bis 27 ueber Ton 0, an oder stumm
constexpr int kMaxSteps = 16, kTop = 27;
struct Scale { const char* name; int n; int t[12]; };
constexpr int kScales = 16;   // Reihenfolge nie aendern, sie wird gespeichert
inline const Scale kScale[kScales] = { { "PENTA", 5, { 0, 3, 5, 7, 10 } }, { "MINOR", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "ALL", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } },
    { "MAJOR PENTA", 5, { 0, 2, 4, 7, 9 } }, { "BLUES", 6, { 0, 3, 5, 6, 7, 10 } }, { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } }, { "PHRYGIAN", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "LYDIAN", 7, { 0, 2, 4, 6, 7, 9, 11 } }, { "MIXOLYDIAN", 7, { 0, 2, 4, 5, 7, 9, 10 } },
    { "HARMONIC", 7, { 0, 2, 3, 5, 7, 8, 11 } }, { "HIJAZ", 7, { 0, 1, 4, 5, 7, 8, 10 } }, { "HIRAJOSHI", 5, { 0, 2, 3, 7, 8 } }, { "IN SEN", 5, { 0, 1, 5, 7, 10 } }, { "WHOLE TONE", 6, { 0, 2, 4, 6, 8, 10 } }, { "FIFTHS", 2, { 0, 7 } } };
struct Ring   // shift: Tasten transponieren in Halbtoenen, deg: PITCH in Stufen der Tonleiter
{
    struct Step { int s = 12; bool on = false; bool operator== (const Step& o) const { return s == o.s && on == o.on; } };
    int n = 16, scale = 0, shift = 0, deg = 0; std::array<Step, kMaxSteps> st {};
    bool operator== (const Ring& o) const { return n == o.n && scale == o.scale && shift == o.shift && deg == o.deg && st == o.st; }
    int snap (int s) const { const auto& q = kScale[scale]; int b = 0; for (int o = 0; o < 3; ++o) for (int i = 0; i < q.n; ++i) { const int v = q.t[i] + o * 12; if (v <= kTop && std::abs (v - s) < std::abs (b - s)) b = v; } return b; }
    int walk (int s, int d) const { const auto& q = kScale[scale]; s = snap (s); int i = 0; while (i + 1 < q.n && q.t[i] != s % 12) ++i; i += s / 12 * q.n + d; const int o = i >= 0 ? i / q.n : -((q.n - 1 - i) / q.n); return o * 12 + q.t[i - o * q.n]; }   // d Stufen hoeher oder tiefer, immer in der Tonleiter
    static double accent (int i) { return i % 4 ? .72 : .95; }
    void read (const char* t) { n = std::min (kMaxSteps, (int) std::strlen (t)); int p = 12; std::array<Step, kMaxSteps> a {}; for (int i = 0; i < n; ++i) { const char c = t[i]; if (c != '.') p = c <= '9' ? c - '0' : c - 'a' + 10; a[(size_t) i] = { p, c != '.' }; } for (int i = 0; i < kMaxSteps; ++i) st[(size_t) i] = a[(size_t) (i % n)]; }
};

//==============================================================================
// Laeuft durch den Ring. Alles haengt nur von Runde und Schritt ab, deshalb klingt der Song bei jedem Durchlauf gleich.
// STRAY laesst Toene auf Nachbarn rutschen, ausfallen, doppelt kommen. Jede vierte Runde ist wieder die gemalte Melodie
enum Way { Forward, Backward, PingPong, Staggering, Skip, Graze, Grow, Spiral, kWays }; constexpr int kVariations = 16;
struct Walk
{
    struct Note { int step = 0, at = 0, s = 0; double vel = 0; bool on = false, twice = false, strayed = false, broke = false; };
    int i = 0, round = 0;
    static int down (int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
    void seek (int count, int n) { round = down (count, n); i = count - round * n; }
    double roll (uint32_t k) const { uint32_t h = (uint32_t) round * 374761393u ^ (uint32_t) (i + 7) * 668265263u ^ (k + 3) * 2246822519u; h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return (h ^ (h >> 16)) / 4294967296.0; }
    // Welcher Schritt in Runde round an Stelle i dran ist, bei n Schritten
    static int order (int way, int n, int round, int i)
    {
        auto wrap = [n] (int x) { return x - down (x, n) * n; }; const int t = round * n + i;
        switch (way)
        {
            case Backward: return n - 1 - i; case PingPong: return round & 1 ? n - 1 - i : i; case Staggering: { const int c = down (t, 3); return wrap (c + t - c * 3); }   // zwei vor, einen zurueck
            case Skip: return i < (n + 1) / 2 ? i * 2 : (i - (n + 1) / 2) * 2 + 1; case Graze: { const int b = n > 4 ? 4 : 2, c = down (t, b * 4); return wrap (c * b + (t - c * b * 4) % b); }   // vier Schritte viermal, dann die naechsten
            case Spiral: return i % 2 ? n - 1 - i / 2 : i / 2; default: return i;
        }
    }
    // GROW: in Runde round klingen nur die ersten Toene, am Ende vier Runden lang alle
    static int grown (int round, int m) { const int c = m + 3; return std::min (m, round - down (round, c) * c + 1); }
    static int count (const Ring& r, int n, int start, int upTo) { int m = 0; for (int k = 0; k < upTo; ++k) m += r.st[(size_t) ((k + start) % n)].on; return m; }
    static double fixed (int wheel, int step, uint32_t k) { Walk w; w.i = step; w.round = wheel * 7919; return w.roll (k + 40); }
    // Variationsrad: welche Toene ausreissen. STRAY sagt wie viele, das Rad welche und wohin. 0: bleibt, sonst Stufen
    static int breakout (const Ring& r, int n, double stray, int wheel, int step, bool* octave = nullptr)
    {
        if (wheel < 1 || stray <= .01 || ! r.st[(size_t) step].on) return 0; const double mine = fixed (wheel, step, 1); int m = 0, before = 0; for (int k = 0; k < n; ++k) if (r.st[(size_t) k].on) { ++m; before += fixed (wheel, k, 1) < mine; }
        if (before >= std::max (1, (int) std::lround (stray * m * .75))) return 0; const int s = r.snap (r.st[(size_t) step].s), oct = kScale[r.scale].n; const double u = fixed (wheel, step, 2), v = fixed (wheel, step, 3);
        if (u < .6) { if (octave) *octave = true; return s < 8 ? (v < .35 ? 2 : 1) * oct : s > 17 ? -oct : v < .6 ? oct : -oct; } const int d = 1 + (int) (u * 97) % 3; return v < .5 ? d : -d;
    }
    Note next (const Ring& r, int n, int start, double stray, int way, int wheel = 0)
    {
        if (i >= n) { i = 0; ++round; } Note o; o.at = i; const int p = order (way, n, round, i);
        o.step = (p + start) % n; const auto& q = r.st[(size_t) o.step]; o.on = q.on; o.vel = Ring::accent (i); int d = r.deg;
        if (way == Grow && count (r, n, start, i + 1) > grown (round, count (r, n, start, n))) o.on = false;
        else if (wheel > 0 && stray > .01)
        {
            const double more = (stray - .1) * .22;   // erst ab 10 % kommen Pausen, doppelte und neue Toene dazu
            if (const int b = breakout (r, n, stray, wheel, o.step, &o.broke)) { d += b; o.strayed = true; if (o.broke) o.vel = 1; } else if (q.on) { if (i > 0 && fixed (wheel, o.step, 4) < more) o.on = false; o.twice = fixed (wheel, o.step, 5) < more; } else if (fixed (wheel, o.step, 6) < more) { o.on = o.strayed = true; o.vel *= .7; }
        }
        else if (stray > .01 && (round & 3) != 0)
        {
            const int far = 1 + (int) (stray * 3 * roll (2)), away = roll (3) < .5 ? -far : far;
            if (q.on) { if (roll (1) < stray * .6) { d += away; o.strayed = true; } if (i > 0 && roll (4) < stray * .3) o.on = false; o.twice = roll (5) < stray * .25; } else if (roll (6) < stray * .3) { o.on = o.strayed = true; o.vel *= .7; d += away; }
        }
        o.s = r.walk (q.s, d) + r.shift; ++i; return o;
    }
};

//==============================================================================
// Auto Gain: spielt den Klang kurz unhoerbar vor und misst die lauten Stellen in dB, Bass zaehlt weniger
constexpr double kTarget = -16.3;
struct Weigh { double lp = 0; double go (double x, double k) { lp += (x - lp) * k; const double y = x - lp * .75; return y * y; } };
struct Scout
{
    Engine e; std::vector<float> l, r; std::vector<double> w;
    double measure (Sound p, const Ring* ring, bool loop, double stepSec, double lastNote, double loopLift[kFaders])
    {
        const double sr = 32000, dur = p.v[Decay] > .55 || p.stoned > .3 ? 2.8 : 1.7; const int n = (int) (sr * dur); p.level = .75; for (int k = 0; k < kFaders; ++k) p.v[(size_t) k] += loopLift[k]; e.prepare (sr, 2, 4711); l.assign ((size_t) n, 0); r.assign ((size_t) n, 0);
        int at = 0; auto to = [&] (double t) { const int m = std::min (n, (int) (t * sr)); if (m > at) { e.process (p, 0, l.data() + at, r.data() + at, m - at, [] (const Strike&) {}); at = m; } };
        if (ring != nullptr) { const double len = std::max (.03, stepSec); for (int k = 0; k * len < dur - .1; ++k) { const auto& q = ring->st[(size_t) (k % ring->n)]; if (q.on) { to (.01 + k * len); e.note (p, ring->walk (q.s, ring->deg) + ring->shift, Ring::accent (k % ring->n), false, .5); } } }
        else if (loop) for (double t = .01, len = std::max (.025, stepSec); t < dur - .1; t += len) { to (t); e.note (p, lastNote, .75, false, .5); }
        else { static const int riff[7] = { 0, 12, 7, 15, 0, 12, 19 }; for (int i = 0; i < 7; ++i) { to (.01 + i * .22); e.note (p, riff[i], .9, false, .5); } }
        to (dur); w.clear(); Weigh q; for (int i = 0; i + 1600 <= n; i += 1600) { double s = 0; for (int k = i; k < i + 1600; ++k) s += q.go ((l[(size_t) k] + r[(size_t) k]) * .5, .041); w.push_back (s / 1600); }
        std::sort (w.begin(), w.end(), std::greater<double>()); const size_t m = std::max ((size_t) 1, w.size() / 4); double s = 0; for (size_t i = 0; i < m; ++i) s += w[i]; return 10 * std::log10 (s / (double) m + 1.0e-9);
    }
};
} // namespace moo
