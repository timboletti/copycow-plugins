// PAN-COW, der Klang: vier feste Baender mit flacher Summe, je Fliege eine 2x2-Matrix fuers Panorama.
// Alle Bewegungen sind reine Funktionen des Schlags. Dieselbe Songstelle klingt deshalb immer gleich,
// und die Oberflaeche rechnet mit denselben Funktionen wie der Klang.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <vector>

namespace pan
{
constexpr int kFlies = 4, kPoints = 96;
enum Route { Swing, Sweep, Hop, Stairs, Lasso, Buzz, Draw, kPaths };
enum Link { Free, Same, Mirror, Chase, Double, kLinks };
inline const char* const kPathNames[kPaths] = { "SWING", "SWEEP", "HOP", "STAIRS", "LASSO", "BUZZ", "DRAW" };
inline const char* const kLinkNames[kLinks] = { "FREE", "SAME", "MIRROR", "CHASE", "DOUBLE" };
constexpr int kTimes = 9;
inline const char* const kTimeNames[kTimes] = { "1/16", "1/8 T", "1/8", "1/4", "1/4 D", "1/2", "1 BAR", "2 BARS", "4 BARS" };
inline const double kBeats[kTimes] = { 0.25, 1.0 / 3, 0.5, 1, 1.5, 2, 4, 8, 16 };
constexpr double kPi = 3.14159265358979323846, kEdges[3] = { 250, 1100, 4500 };   // Trennung der vier Baender

struct Fly { int path = Swing, time = 7; float width = 0.8f; };
// Selbst gemalte Routen. Schreiben tut nur die Oberflaeche, lesen auch der Klang
struct Drawing
{
    Drawing() { for (int i = 0; i < kPoints; ++i) { const double a = 2 * kPi * i / kPoints, r = 0.55 + 0.4 * std::cos (3 * a); x[(size_t) i] = (float) (std::sin (a) * r); y[(size_t) i] = (float) (std::cos (a) * r); } }
    static float read (const std::array<std::atomic<float>, kPoints>& p, double q) { const double i = (q - std::floor (q)) * kPoints; const int j = (int) i % kPoints; const float a = p[(size_t) j].load (std::memory_order_relaxed), b = p[(size_t) ((j + 1) % kPoints)].load (std::memory_order_relaxed); return a + (b - a) * (float) (i - std::floor (i)); }
    std::array<std::atomic<float>, kPoints> x, y;
};
struct Settings
{
    std::array<Fly, kFlies> fly; int flies = 1, link = Free; bool split = false, swat = false, on = true;
    float drunk = 0, stoned = 0, spaced = 0, sub = 0.65f, mix = 1;
};

inline double subHz (float v) { return v < 0.01f ? 0 : 20 * std::pow (12.5, (double) v); }   // bis 250 Hz
inline double raw (int path, double p, const Drawing& d)
{
    const double q = p - std::floor (p), a = 2 * kPi * q;
    switch (path)
    {
        case Swing: return std::sin (a);
        case Sweep: return q * 2 - 1;
        case Hop: return q < 0.5 ? -1 : 1;
        case Stairs: { static const double s[8] = { -1, -0.5, 0, 0.5, 1, 0.5, 0, -0.5 }; return s[(int) (q * 8) & 7]; }
        case Lasso: { const double e = std::sin (q * kPi); return std::sin (a * 6) * (0.12 + 0.88 * e * e); }
        case Buzz: { const double u = 2 * kPi * p; return std::max (-1.0, std::min (1.0, 0.62 * std::sin (u) + 0.36 * std::sin (u * 2.71 + 1) + 0.22 * std::sin (u * 5.3 + 2))); }
        default: return Drawing::read (d.x, q);
    }
}
// Wie eine Fliege wirklich fliegt. LINK: Weg, Zeit und Start kommen von der ersten, WIDTH bleibt eigen
struct Flight { int path; double beats, start, flip; float width; int source; };
inline Flight flightOf (const Settings& s, int i, bool right)
{
    const auto& own = s.fly[(size_t) i]; const bool linked = s.link != Free && i > 0; const auto& f = linked ? s.fly[0] : own;
    Flight r { f.path, kBeats[std::max (0, std::min (kTimes - 1, f.time))], s.link == Free ? i * 0.25 : 0.0, 1, own.width, linked ? 0 : i };
    if (linked) { if (s.link == Mirror && i % 2) r.flip = -1; if (s.link == Chase) r.start = -0.11 * i; if (s.link == Double) r.beats /= std::pow (2.0, i); }
    if (right) r.start += 0.5; return r;
}
// STONED: die Zeit bleibt alle zwei Takte fast stehen und holt danach auf, im Mittel bleibt alles im Takt
inline double warp (double beat, float stoned) { return beat - 0.94 * stoned * 8 / (2 * kPi) * std::sin (2 * kPi * beat / 8); }
// Ort im Panorama, -1 links bis 1 rechts, noch ohne SWAT. slow > 1: Zeitlupe fuers Bild
using Drawings = std::array<Drawing, kFlies>;
inline double whereIs (const Settings& s, const Drawings& all, int i, bool right, double beat, double slow = 1)
{
    const auto f = flightOf (s, i, right); const auto& d = all[(size_t) f.source]; const double b = warp (beat, s.stoned) / slow, w = f.width, r = raw (f.path, b / f.beats + f.start, d) * f.flip;
    // L und R einzeln: jeder Kanal ist auf seiner Seite zu Hause, WIDTH sagt, wie weit er sich weg traut
    double x = s.split ? (right ? 1 : -1) * (1 - w) + w * r : w * r; const double t = beat / slow, o = i * 2 + (right ? 5 : 0);
    if (w > 0.001) x += s.drunk * std::min (1.0, w * 3) * (0.3 * std::sin (t * 0.7 + o) + 0.16 * std::sin (t * 1.6 + o * 0.5));
    return std::max (-1.0, std::min (1.0, x));
}

//==============================================================================
// Links und rechts als Paar. Der Compiler rechnet beide zugleich, das Ergebnis ist dasselbe wie einzeln
struct Two { double l = 0, r = 0; };
inline Two operator+ (Two a, Two b) { return { a.l + b.l, a.r + b.r }; }
inline Two operator- (Two a, Two b) { return { a.l - b.l, a.r - b.r }; }
inline Two operator* (double k, Two a) { return { k * a.l, k * a.r }; }
inline Two operator* (Two a, double k) { return { a.l * k, a.r * k }; }
// Linkwitz-Riley 4. Ordnung aus zwei Zustandsfiltern, tief + hoch = Allpass
struct Cross
{
    void set (double hz, double sr) { g = std::tan (kPi * std::min (hz, sr * 0.45) / sr); h = 1 / (1 + std::sqrt (2.0) * g + g * g); }
    void reset() { s1 = s2 = s3 = s4 = {}; }
    struct Pair { Two low, high; };
    Pair split (Two x)
    {
        constexpr double R = 1.4142135623730951; const double q = R + g; const Two yh = (x - q * s1 - s2) * h, yb = g * yh + s1, yl = g * yb + s2; s1 = g * yh + yb; s2 = g * yb + yl;
        const Two yh2 = (yl - q * s3 - s4) * h, yb2 = g * yh2 + s3, yl2 = g * yb2 + s4; s3 = g * yh2 + yb2; s4 = g * yb2 + yl2;
        return { yl2, yl - R * yb + yh - yl2 };
    }
    Two all (Two x) { const auto p = split (x); return p.low + p.high; }
    double g = 0, h = 1; Two s1, s2, s3, s4;
};
struct Splitter   // beide Kanaele in fuenf Teilen: SUB und vier Baender. Die Allpaesse halten die Summe flach
{
    void prepare (double sr) { mid.set (kEdges[1], sr); low.set (kEdges[0], sr); high.set (kEdges[2], sr); lowAp.set (kEdges[2], sr); highAp.set (kEdges[0], sr); setSub (80, sr); reset(); }
    void setSub (double hz, double sr) { sub.set (hz, sr); subAp.set (hz, sr); subAp2.set (hz, sr); }
    void reset() { for (auto* c : { &mid, &low, &high, &lowAp, &highAp, &sub, &subAp, &subAp2 }) c->reset(); }
    void run (Two x, Two* out)
    {
        const auto m = mid.split (x); const auto a = low.split (lowAp.all (m.low)); const auto b = high.split (subAp2.all (highAp.all (m.high))); const auto s = sub.split (a.low);
        out[0] = s.low; out[1] = s.high; out[2] = subAp.all (a.high); out[3] = b.low; out[4] = b.high;
    }
    Cross mid, low, high, lowAp, highAp, sub, subAp, subAp2;
};

struct Matrix { double ll = 1, rl = 0, lr = 0, rr = 1; };   // lr: von links nach rechts
// Als Ganzes: das Stereobild bleibt in der Mitte erhalten und wandert als Ganzes, laut bleibt gleich laut
inline Matrix moveWhole (double x)
{
    const double k = 1 - 0.16 * x * x; Matrix m;
    if (x <= 0) { const double t = (x + 1) * kPi / 2; m.rl = k * std::cos (t); m.rr = k * std::sin (t); m.ll = k; } else { const double t = x * kPi / 2; m.ll = k * std::cos (t); m.lr = k * std::sin (t); m.rr = k; } return m;
}
inline Matrix moveEach (double l, double r) { const double a = (l + 1) * kPi / 4, b = (r + 1) * kPi / 4; return { std::cos (a), std::cos (b), std::sin (a), std::sin (b) }; }

class Engine
{
public:
    void prepare (double rate)
    {
        sr = rate; bands.prepare (sr); subSet = 0; chunk = 0; k1 = 1 - std::exp (-16 / (0.0045 * sr)); kSwatIn = 1 - std::exp (-16 / (0.02 * sr)); kSwatOut = 1 - std::exp (-16 / (0.22 * sr));
        size = (int) (sr * 2.1) + 8; for (auto& e : echo) e.assign ((size_t) size, 0.0f); at = 0; delay = target = sr * 0.375; other = 0; fade = 1; first = true; hp = lp = {}; send = back = dryWet = 0; swatted = 0; silent = 0;
        kHp = 1 - std::exp (-2 * kPi * 260 / sr); kLp = 1 - std::exp (-2 * kPi * 4200 / sr);
    }
    // Hoechstens der Rest eines Stuecks von 16 Samples. beat gilt fuer das erste Sample
    void process (float* left, float* right, int n, const Settings& s, const Drawings& d, double beat, double bpm)
    {
        const double perSample = bpm / 60 / sr;
        for (int i = 0; i < n;)
        {
            if (chunk == 0) control (s, d, beat + i * perSample, bpm);
            const int m = std::min (16 - chunk, n - i); for (int k = 0; k < m; ++k) tick (left[i + k], right[i + k]); chunk = (chunk + m) & 15; i += m;
        }
    }
    double swatNow() const { return swatted; }
private:
    void control (const Settings& s, const Drawings& d, double beat, double bpm)
    {
        swatted += ((s.swat ? 1 : 0) - swatted) * (s.swat ? kSwatIn : kSwatOut); if (! s.swat && swatted < 1e-5) swatted = 0; const double hz = subHz (s.sub), stay = hz > 0 ? 1 : 0;
        if (hz > 0) { subNow = first ? hz : subNow + (hz - subNow) * k1; if (! (subNow == subSet)) bands.setSub (subSet = subNow, sr); }
        std::array<Matrix, kFlies> f; const int count = std::max (1, std::min (kFlies, s.flies)); const double mix = s.mix, calm = 1 - swatted;
        for (int i = 0; i < count; ++i)
        {
            const double x = whereIs (s, d, i, false, beat) * calm; Matrix m = s.split ? moveEach (x, whereIs (s, d, i, true, beat) * calm) : moveWhole (x); if (! s.split && s.fly[(size_t) i].width < 0.001f) m = {};
            m.ll = 1 + (m.ll - 1) * mix; m.rr = 1 + (m.rr - 1) * mix; m.rl *= mix; m.lr *= mix; f[(size_t) i] = m;
        }
        // Welche Fliege traegt welches Band. Die Trennfrequenzen bleiben immer gleich, deshalb knackt beim Umschalten nichts
        static const int owner[4][4] = { { 0, 0, 0, 0 }, { 0, 0, 1, 1 }, { 0, 1, 1, 2 }, { 0, 1, 2, 3 } };
        for (int b = 0; b < 5; ++b)
        {
            Matrix m = f[(size_t) owner[count - 1][std::max (0, b - 1)]]; if (b == 0) { const double c = stay * mix, o = 1 - c; m = { m.ll * o + 0.5 * c, m.rl * o + 0.5 * c, m.lr * o + 0.5 * c, m.rr * o + 0.5 * c }; }
            const double want[4] = { m.ll, m.rl, m.lr, m.rr }; for (int q = 0; q < 4; ++q) { auto& g = gain[b][q]; if (first) g.a = g.b = g.now = want[q]; g.a += (want[q] - g.a) * k1; g.b += (g.a - g.b) * k1; g.step = (g.b - g.now) / 16; }
        }
        const double wet = s.on && mix > 0.0005 ? 1 : 0; if (first) dryWet = wet; wetStep = std::max (-1.0, std::min (1.0, wet - dryWet)); const double most = 16 / (0.012 * sr); wetStep = std::max (-most, std::min (most, wetStep)) / 16;
        sendStep = (s.spaced * (s.on ? 1.0 : 0.0) * 0.75 * mix - send) * k1 / 16; backStep = ((s.on ? 0.34 + 0.42 * s.spaced : 0.0) - back) * k1 / 16;
        // Echo auf der punktierten Achtel, neue Laenge wird ueberblendet
        double t = 0.75 * 60 / bpm; while (t > 1.0) t *= 0.5; const double want = std::max (64.0, t * sr); if (first) delay = target = want; if (fade >= 1 && std::abs (want - delay) > 2) { other = delay; delay = want; fade = 0; }
        first = false;
    }
    float tap (int c, double t) const { double p = at - t; while (p < 0) p += size; const int i = (int) p; const float x = echo[(size_t) c][(size_t) i], y = echo[(size_t) c][(size_t) ((i + 1) % size)]; return x + (y - x) * (float) (p - i); }
    void tick (float& left, float& right)
    {
        Two part[5]; bands.run ({ left + 1e-20, right + 1e-20 }, part); double l = 0, r = 0, el = 0, er = 0;
        for (int i = 0; i < 5; ++i) { auto& g = gain[i]; for (auto& q : g) q.now += q.step; const double a = part[i].l, b = part[i].r, x = a * g[0].now + b * g[1].now, y = a * g[2].now + b * g[3].now; l += x; r += y; if (i) { el += x; er += y; } }
        send += sendStep; back += backStep; dryWet = std::max (0.0, std::min (1.0, dryWet + wetStep));
        // Jede Wiederholung kommt auf der anderen Seite heraus
        if (send > 1e-6) silent = 0; else if (silent < size * 12) ++silent;
        if (silent < size * 12)
        {
            double x[2]; for (int c = 0; c < 2; ++c) { x[c] = tap (1 - c, delay); if (fade < 1) x[c] = x[c] * fade + tap (1 - c, other) * (1 - fade); } if (fade < 1) fade += 1 / (0.03 * sr);
            const double in[2] = { el, er }; for (int c = 0; c < 2; ++c) { auto& h = hp[(size_t) c]; auto& q = lp[(size_t) c]; h += (x[c] - h) * kHp; q += (x[c] - h - q) * kLp; echo[(size_t) c][(size_t) at] = (float) (in[c] * send + q * back); (c ? r : l) += q; } at = (at + 1) % size;
        }
        left += (float) ((l - left) * dryWet); right += (float) ((r - right) * dryWet);
    }
    struct Glide { double a = 0, b = 0, now = 0, step = 0; };
    double sr = 48000, k1 = 0.1, kSwatIn = 0.1, kSwatOut = 0.1, swatted = 0, subNow = 80, subSet = 0, dryWet = 1, wetStep = 0, send = 0, sendStep = 0, back = 0, backStep = 0, delay = 0, other = 0, target = 0, fade = 1, kHp = 0, kLp = 0;
    Splitter bands; Glide gain[5][4]; std::array<std::vector<float>, 2> echo; std::array<double, 2> hp {}, lp {}; int size = 0, at = 0, chunk = 0, silent = 0; bool first = true;
};
} // namespace pan
