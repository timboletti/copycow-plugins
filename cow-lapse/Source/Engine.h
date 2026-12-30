// Der Klang von COW-LAPSE. Der Eingang laeuft staendig in ein Band. Ein Fenster aus 1, 2 oder 4 Takten wird in Chops geschnitten,
// die Chops werden umsortiert und einzeln verbogen. Ohne CATCH laeuft das ueber den lebenden Ton (0 Samples Latenz), mit CATCH steht das Band.
// Ein Chop, der noch nicht zu Ende gespielt ist, kann nicht rueckwaerts laufen: dafuer wird seine Aufnahme aus dem Durchlauf davor genommen.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>
#include <vector>
#include "CowDsp.h"

namespace lapse {

// Erst die Regler, die MILK-SHAKE bewegen darf, dann der Rest
enum Knob { Stripes, Shift, Fade, Shuffle, Twins, Mutate, Mix, DryWet, Size, Tune, Grit, Chunks, Stretch, Curve, Holes, Amount1, kKnobs = Amount1 + 7, kOwn = kKnobs };   // alle sind Ziele der Modulation, bis 1.0.0 nur die ersten elf
inline const char* const kKnobNames[kOwn] = { "STRIPES", "SHIFT", "FADE", "SHUFFLE", "TWINS", "MUTATE", "MIX", "DRY WET", "SIZE", "TUNE", "GRIT", "CHUNKS", "STRETCH", "CURVE", "HOLES", "REPEAT AMT", "REVERSE AMT", "HALF AMT", "PITCH AMT", "STOP AMT", "CRUSH AMT", "MUTE AMT" };
constexpr int kMax = 32, kFx = 7, kBins = 2048;
enum Effect { Repeat = 1, Reverse, Half, Pitch, Stop, Crush, Hole };
inline const char* const kFxNames[kFx + 1] = { "ERASE", "REPEAT", "REVERSE", "HALF", "PITCH", "STOP", "CRUSH", "MUTE" };
inline int amountKnob (int fx) { return Amount1 + fx - 1; }
inline int tweakKnob (int fx) { static const int k[kFx + 1] = { 0, Size, Chunks, Stretch, Tune, Curve, Grit, Holes }; return k[fx]; }
enum Mode { Grid, Hits, Free };

struct Settings
{
    std::array<float, kKnobs> v { 14.0f / 30, 0.5f, 0.3f, 0, 0, 0, 1, 1, 0.29f, 19.0f / 24, 0.5f, 0, 0.25f, 0.5f, 0, 1, 1, 1, 1, 1, 1, 1 };
    int mode = Grid, bars = 2; bool one = true, fx = true, caught = false, on = true; float a = 0, b = 1;
};
inline int stripesOf (const Settings& s) { return 2 + (int) std::lround (s.v[Stripes] * 30); }
inline double fadeOf (const Settings& s) { const double f = s.v[Fade]; return f < 0.02 ? 0 : f * f * 0.06; }
inline double beatsOf (int bars, double bpm) { double b = bars * 4; while (b > 4 && b * 60 / bpm > 12) b /= 2; return b; }   // hoechstens 12 Sekunden
template <size_t N> inline float step (const float (&l)[N], float x) { return l[std::clamp ((int) std::lround (x * (float) (N - 1)), 0, (int) N - 1)]; }
inline float tweak (const Settings& s, int fx)
{
    static const float size[] = { 2, 3, 4, 6, 8, 12, 16, 24 }, parts[] = { 1, 2, 3, 4, 6, 8 }, slow[] = { 1.5f, 2, 3, 4, 6 }; const float x = s.v[(size_t) tweakKnob (fx)];
    switch (fx) { case Repeat: return step (size, x); case Reverse: case Hole: return step (parts, x); case Half: return step (slow, x); case Pitch: return (float) std::lround (x * 24 - 12); case Stop: return std::pow (2.0f, (0.5f - x) * 4); default: return x; }
}

struct Dice { uint32_t s = 0x5eed1234u; float next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return (float) (s >> 8) / 16777216.0f; } int below (int n) { return std::min (n - 1, (int) (next() * (float) n)); } };

// Was von Hand gesetzt wird: Effekte je Platz, Reihenfolge, freie Schnitte. Dazu der Wurf, aus dem SHUFFLE und TWINS schoepfen
struct Pattern
{
    std::array<uint8_t, kMax> cells {}; std::array<int8_t, kMax> ord {}, len {}; int n = 0; std::array<float, 48> a {}, b {}; std::array<float, kMax> t {}, u {}, cut {};
    void fit (int count) { if (n == count) return; n = count; for (int i = 0; i < kMax; ++i) ord[(size_t) i] = len[(size_t) i] = (int8_t) i; }
    void plain() { n = 0; }
    void roll (Dice& d) { for (auto* q : { &a, &b }) for (auto& x : *q) x = d.next(); for (auto* q : { &t, &u }) for (auto& x : *q) x = d.next(); }
    void move (int from, int to) { auto go = [&] (auto& q) { const auto x = q[(size_t) from]; if (from < to) for (int i = from; i < to; ++i) q[(size_t) i] = q[(size_t) i + 1]; else for (int i = from; i > to; --i) q[(size_t) i] = q[(size_t) i - 1]; q[(size_t) to] = x; }; go (ord); go (len); go (cells); }
};
// Klang und Fenster teilen sich das Muster ohne Sperre
class SharedPattern
{
public:
    void store (const Pattern& p) { auto put = [this, i = (size_t) 0] (float x) mutable { v[i++].store (x, std::memory_order_relaxed); }; put ((float) p.n); for (auto x : p.cells) put (x); for (auto x : p.ord) put (x); for (auto x : p.len) put (x); for (auto* q : { &p.a, &p.b }) for (float x : *q) put (x); for (auto* q : { &p.t, &p.u, &p.cut }) for (float x : *q) put (x); count.fetch_add (1); }
    Pattern load() const
    {
        Pattern p; auto get = [this, i = (size_t) 0]() mutable { return v[i++].load (std::memory_order_relaxed); }; auto place = [&] { return (int8_t) std::clamp ((int) get(), 0, kMax - 1); }; p.n = std::clamp ((int) get(), 0, kMax); for (auto& x : p.cells) x = (uint8_t) get(); for (auto& x : p.ord) x = place(); for (auto& x : p.len) x = place(); for (auto* q : { &p.a, &p.b }) for (float& x : *q) x = get(); for (auto* q : { &p.t, &p.u, &p.cut }) for (float& x : *q) x = get();
        if (p.n) { std::array<bool, kMax> seen {}; bool ok = true; for (int i = 0; i < p.n; ++i) { ok &= p.ord[(size_t) i] < p.n && p.len[(size_t) i] < p.n && ! seen[(size_t) p.len[(size_t) i]]; seen[(size_t) p.len[(size_t) i]] = true; } if (! ok) p.n = 0; } return p;
    }
    std::atomic<int> count { 0 };
private:
    std::array<std::atomic<float>, 1 + 3 * kMax + 96 + 3 * kMax> v {};
};

//==============================================================================
// Schnitte, Reihenfolge und Plaetze eines Durchlaufs. Alles 0 bis 1 im gewaehlten Ausschnitt
struct Frame { int n = 2; std::array<float, kMax + 1> c {}, lay {}; std::array<int, kMax> o {}, l {}; bool moved = false; };
struct Piece { float x0, x1, s, len, cr, dy, stretch; bool rev; float rate, brake, bend; float speed (float x) const { return brake > 0 ? std::max (0.02f, rate * (1 - brake * 0.98f * std::pow (x, bend))) : rate; } };

// Die n-1 staerksten Einsaetze im Ausschnitt
template <class Env> inline void hitCuts (int n, float a, float b, const Env& env, float* out)
{
    const int i0 = (int) (a * kBins), m = std::max (8, (int) ((b - a) * kBins)); std::array<float, kBins> on; for (int i = 0; i < m; ++i) { float p = 0; for (int q = 1; q < 7; ++q) p += i >= q ? env (std::min (kBins - 1, i0 + i - q)) : 0; on[(size_t) i] = std::max (0.0f, env (std::min (kBins - 1, i0 + i)) - p / 6 * 1.15f); }
    int count = 0; const int gap = std::max (2, (int) (std::min (0.5f / (float) n, 0.03f) * (float) m));
    while (count < n - 1) { int best = -1; float most = 0.002f; for (int i = gap; i < m - gap; ++i) if (on[(size_t) i] > most) { most = on[(size_t) i]; best = i; } if (best < 0) break; out[count++] = (float) best / (float) m; for (int i = std::max (0, best - gap); i <= std::min (m - 1, best + gap); ++i) on[(size_t) i] = 0; }
    std::sort (out, out + count); while (count < n - 1) { float wide = 0, at = 0.5f, last = 0; for (int i = 0; i <= count; ++i) { const float x = i < count ? out[i] : 1; if (x - last > wide) { wide = x - last; at = last + wide / 2; } last = x; } out[count++] = at; std::sort (out, out + count); }
}
template <class Env> inline Frame makeFrame (const Settings& s, Pattern p, const Env& env)
{
    Frame f; const int n = f.n = stripesOf (s); f.c[0] = 0; f.c[(size_t) n] = 1; const float move = s.mode == Free ? 0 : (s.v[Shift] - 0.5f) / (float) n; std::array<float, kMax> cut {};
    if (s.mode == Hits) hitCuts (n, s.a, s.b, env, cut.data()); else for (int i = 1; i < n; ++i) cut[(size_t) i - 1] = s.mode == Free && p.cut[(size_t) i - 1] > 0 ? p.cut[(size_t) i - 1] : (float) i / (float) n;
    if (s.mode == Free) std::sort (cut.begin(), cut.begin() + n - 1); for (int i = 1; i < n; ++i) f.c[(size_t) i] = std::clamp (cut[(size_t) i - 1] + move, 0.002f * (float) i / (float) n, 1 - 0.002f * (float) (n - i) / (float) n);
    p.fit (n); for (int i = 0; i < n; ++i) { f.o[(size_t) i] = p.ord[(size_t) i]; f.l[(size_t) i] = p.len[(size_t) i]; } const int lock = s.one ? 1 : 0;
    for (int i = 0, swaps = (int) std::lround (s.v[Shuffle] * (float) n * 1.3f); i < swaps; ++i) { auto pick = [&] (float r) { return (size_t) std::min (n - 1, lock + (int) (r * (float) (n - lock))); }; const auto x = pick (p.a[(size_t) i % 48]), y = pick (p.b[(size_t) i % 48]); std::swap (f.o[x], f.o[y]); std::swap (f.l[x], f.l[y]); }
    const auto was = f.o; for (int i = 1; i < n; ++i) if (p.t[(size_t) i] < s.v[Twins] * 0.75f) f.o[(size_t) i] = p.u[(size_t) i] < 0.75f ? f.o[(size_t) i - 1] : was[(size_t) ((int) (p.u[(size_t) i] * 97) % n)];
    f.lay[0] = 0; for (int i = 0; i < n; ++i) { f.lay[(size_t) i + 1] = f.lay[(size_t) i] + f.c[(size_t) f.l[(size_t) i] + 1] - f.c[(size_t) f.l[(size_t) i]]; f.moved |= f.o[(size_t) i] != i || f.l[(size_t) i] != i; } f.lay[(size_t) n] = 1; return f;
}
inline uint8_t cellsAt (const Settings& s, const Pattern& p, int place) { if (! s.fx || (s.one && place == 0)) return 0; uint8_t c = p.cells[(size_t) place]; for (int q = 1; q <= kFx; ++q) if (s.v[(size_t) amountKnob (q)] < 0.004f) c &= (uint8_t) ~(1 << q); return c; }

// Ein Platz als Liste von Stuecken. Ohr und Auge benutzen dieselbe Liste
constexpr int kPieces = 128;
inline int makePieces (const Settings& s, uint8_t cells, float from, float width, double seconds, Piece* out)
{
    if (! cells) { out[0] = { 0, 1, from, width, 0, 0, 1, false, 1, 0, 1 }; return 1; }
    auto A = [&] (int q) { return cells >> q & 1 ? s.v[(size_t) amountKnob (q)] : 0.0f; }; const float sec = (float) std::max (0.001, seconds), semi = A (Pitch) * tweak (s, Pitch), slow = tweak (s, Half); int count = 0;
    const Piece base { 0, 1, 0, 0, A (Crush), semi, 1, A (Reverse) > 0, std::pow (2.0f, semi / 12), A (Stop), tweak (s, Stop) }; std::array<float, 5> bp { 0, 1 - A (Repeat), 1 - A (Reverse), 1 - A (Half), 1 }; std::sort (bp.begin(), bp.end());
    auto add = [&] (float x0, float x1, float f, bool rev, bool half) { if (count >= kPieces || x1 - x0 < 1.0e-4f) return; Piece p = base; p.x0 = x0; p.x1 = x1; p.stretch = half ? slow : 1; p.s = from + f * width; p.len = (x1 - x0) * width / p.stretch; p.rev = rev; out[count++] = p; };
    for (size_t k = 0; k < 4; ++k)
    {
        const float u = bp[k], z = bp[k + 1]; if (z - u < 0.004f) continue; auto on = [&] (int q) { return A (q) > 0 && u >= 1 - A (q) - 1.0e-6f; }; const bool rev = on (Reverse), half = on (Half);
        auto split = [&] (float f0, float g, bool again) { for (int i = (int) std::floor ((u - f0) / g + 1.0e-4f); ; ++i) { const float x = f0 + (float) i * g; if (x >= z - 1.0e-4f) break; const float x0 = std::max (x, u); add (x0, std::min (x + g, z), again ? f0 + x0 - x : x0, rev, half); } };
        if (on (Repeat)) split (1 - A (Repeat), std::max (1 / tweak (s, Repeat), 0.006f / sec), true); else if (rev) split (1 - A (Reverse), A (Reverse) / tweak (s, Reverse), false); else add (u, z, u, false, half);
    }
    if (const float gone = A (Hole); gone > 0)
    {
        std::array<Piece, kPieces> keep; int m = 0; const int holes = (int) tweak (s, Hole);
        for (int i = 0; i < count; ++i) for (int q = 0; q < holes; ++q) { Piece p = out[i]; const float x0 = std::max (p.x0, (float) q / (float) holes), x1 = std::min (p.x1, ((float) q + 1 - gone) / (float) holes); if (x1 - x0 < 1.0e-4f || m >= kPieces) continue; const float L = p.x1 - p.x0, fa = (x0 - p.x0) / L, fb = (x1 - p.x0) / L; p.s += (p.rev ? 1 - fb : fa) * p.len; p.len *= fb - fa; p.x0 = x0; p.x1 = x1; keep[(size_t) m++] = p; }
        std::copy (keep.begin(), keep.begin() + m, out); count = m;
    }
    return count;
}

//==============================================================================
// Lesen zwischen den Samples: Sinc mit 48 Punkten. Beim Schnellerlesen mit tieferer Grenze, sonst spiegeln sich die Hoehen
class Sinc
{
public:
    static constexpr int taps = 48, half = taps / 2, phases = 256, sets = 7;
    static const Sinc& get() { static const Sinc s; return s; }
    static int pick (double speed) { return speed < 1.06 ? 0 : std::min (sets - 1, (int) std::ceil (std::log2 (speed) * 4 - 0.1)); }
    void row (int set, double frac, float* c) const { const double p = frac * phases; const int i = std::min (phases - 1, (int) p); const float f = (float) (p - i), *a = t.data() + ((size_t) set * (phases + 1) + (size_t) i) * taps, *b = a + taps; for (int k = 0; k < taps; ++k) c[k] = a[k] + f * (b[k] - a[k]); }
    static float dot (const float* x, const float* c) { float s[8] {}; for (int k = 0; k < taps; k += 8) for (int q = 0; q < 8; ++q) s[q] += x[k + q] * c[k + q]; return s[0] + s[1] + s[2] + s[3] + s[4] + s[5] + s[6] + s[7]; }
private:
    std::vector<float> t = std::vector<float> ((size_t) (sets * (phases + 1) * taps));
    static double bessel (double x) { double s = 1, y = 1; for (int k = 1; k < 40; ++k) { y *= x * x / (4.0 * k * k); s += y; } return s; }
    Sinc()
    {
        const double beta = 8.5, b0 = bessel (beta); for (int n = 0; n < sets; ++n) { const double fc = n == 0 ? 1.0 : 1.0 / std::pow (2.0, n / 4.0) - 0.075; for (int i = 0; i <= phases; ++i) { float* c = t.data() + (size_t) ((n * (phases + 1) + i) * taps); double sum = 0; std::array<double, taps> v;
            for (int k = 0; k < taps; ++k) { const double x = k - (half - 1) - (double) i / phases, w = x / half, y = std::abs (x) < 1.0e-9 ? fc : std::sin (cow::pi * fc * x) / (cow::pi * x); v[(size_t) k] = std::abs (w) >= 1 ? 0 : y * bessel (beta * std::sqrt (1 - w * w)) / b0; sum += v[(size_t) k]; } for (int k = 0; k < taps; ++k) c[k] = (float) (v[(size_t) k] / sum); } }
    }
};

// Sanfter Tiefschnitt bei 22 Hz hinter der Platine, 12 dB je Oktave. Aus HERD-AGAIN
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

// Ein festgehaltener Loop zum Speichern und Laden
struct Clip { std::vector<float> l, r; double rate = 48000, beats = 8; };

class Engine
{
public:
    static constexpr int kSegs = 64;
    std::array<std::atomic<float>, kBins> energy {}, peak {};           // Huellkurve des Fensters fuer HITS und das Bild
    std::atomic<float> loopPos { 0 }, level { 0 }; std::atomic<int> starts { 0 }, frozenId { 0 }, changes { 0 }; std::atomic<double> beatsShown { 8 }; std::atomic<bool> frozenNow { false }; SharedPattern pattern;
    float env (int i) const { return energy[(size_t) i].load (std::memory_order_relaxed); }
    double rate() const { return sr; }

    void prepare (double sampleRate)
    {
        sr = sampleRate; N = 1; while (N < (int64_t) (26 * sr)) N *= 2; M = N - 1; left.assign ((size_t) (N + pad), 0); right = left; wr = 0; now = 0; sinc = &Sinc::get(); for (auto& v : voices) v.on = false; for (auto& r : runs) r.count = r.next = 0; clearTape();
        frozen = false; frozenNow = false; dice = {}; first = true; fresh = true; nextAt = 0; beat = 0; window = 8; mix = wet = 1; on = 1; bin = -1;
    }
    // Loop aus einem Projekt einsetzen. Der alte Behaelter wird beim naechsten Aufruf freigegeben, nie im Klang
    void give (std::unique_ptr<Clip> c) { delete used.exchange (nullptr); delete pending.exchange (c.release()); }
    ~Engine() { delete used.exchange (nullptr); delete pending.exchange (nullptr); }
    // Nur waehrend das Band steht
    std::unique_ptr<Clip> grab() const
    {
        if (! frozen) return {}; auto c = std::make_unique<Clip>(); c->rate = sr; c->beats = window; double spb = 0; for (auto& g : segs) if (g.at[0] >= 0) spb = g.spb[0]; if (spb <= 0) return {};
        const int total = (int) std::lround (window * spb); c->l.assign ((size_t) total, 0); c->r = c->l; const double each = (double) total / kSegs;
        for (int k = 0; k < kSegs; ++k) { const int i0 = (int) std::lround (k * each), i1 = (int) std::lround ((k + 1) * each); const auto& g = segs[(size_t) k]; int64_t at = g.at[0]; if (at >= 0 && at + (i1 - i0) > wr) at = g.at[1]; if (at < 0 || wr - at > N - 64) continue; for (int i = i0; i < i1; ++i) { c->l[(size_t) i] = left[(size_t) ((at + i - i0) & M)]; c->r[(size_t) i] = right[(size_t) ((at + i - i0) & M)]; } }
        return c;
    }

    // hoechstens 32 Samples. songBeat ist die Songposition am ersten Sample
    void process (float* L, float* R, int n, const Settings& s, double songBeat, double bpm, bool playing)
    {
        const double per = bpm / 60 / sr; if (auto* c = pending.exchange (nullptr)) { insert (*c, per); delete used.exchange (c); }
        const double want = playing ? songBeat : beat; if (first || std::abs (want - beat) > 0.003 * sr * per) { fresh = true; jumped = true; } beat = want; if (first) { mix = s.v[Mix]; wet = s.v[DryWet]; on = s.on ? 1.0f : 0.0f; } first = false;
        if (s.caught != frozen) { frozen = s.caught; if (frozen) { frozenId.fetch_add (1); extra = 0; } frozenNow = frozen; fresh = true; }
        if (const double w = beatsOf (s.bars, bpm); ! frozen && w != window) { window = w; clearTape(); fresh = true; } beatsShown.store (window, std::memory_order_relaxed);
        const int64_t w0 = wr; if (! frozen) record (L, R, n, per); else if (extra < 0.075 * sr) { for (int j = 0; j < n; ++j) write (wr + extra + j, L[j], R[j]); extra += n; }   // ausklingende Stuecke lesen kurz weiter
        // Wo im Loop sind wir
        Settings q = s; if (! frozen) { q.a = 0; q.b = 1; } if (q.b - q.a < 0.004f) q.b = std::min (1.0f, q.a + 0.004f), q.a = q.b - 0.004f; const double size = (q.b - q.a) * window;
        for (int guard = 0; guard < 8 && (fresh || nextAt < now + n); ++guard)
        {
            const int j = fresh ? 0 : (int) std::max<int64_t> (0, nextAt - now); if (fresh) for (auto& v : voices) v.release (0.004 * sr); double pos = (beat + j * per - q.a * window) / size; pos -= std::floor (pos); start (q, pos, size, per, j, w0); fresh = false;
        }
        std::array<float, 32> l {}, r {}, go {}, gf {}; const float k = 1 - (float) std::exp (-1 / (0.008 * sr)); for (int j = 0; j < n; ++j) { mix += (s.v[Mix] - mix) * k; if (std::abs (s.v[Mix] - mix) < 1.0e-5f) mix = s.v[Mix]; wet += (s.v[DryWet] - wet) * k; if (std::abs (s.v[DryWet] - wet) < 1.0e-5f) wet = s.v[DryWet]; go[(size_t) j] = mix; gf[(size_t) j] = wet; }
        for (auto& run : runs) while (run.next < run.count && run.at (run.next) < now + n) spawn (run, run.next++);
        for (auto& v : voices) if (v.on) play (v, n, l.data(), r.data(), go.data(), gf.data());
        float top = 0; for (int j = 0; j < n; ++j) { const float to = s.on ? 1.0f : 0.0f; on += (to - on) * k; if (std::abs (to - on) < 1.0e-5f) on = to; if (on >= 1) { L[j] = l[(size_t) j]; R[j] = r[(size_t) j]; } else { L[j] += (l[(size_t) j] - L[j]) * on; R[j] += (r[(size_t) j] - R[j]) * on; } top = std::max (top, std::max (std::abs (L[j]), std::abs (R[j]))); }
        { double p = (beat - q.a * window) / size; loopPos.store ((float) (p - std::floor (p)), std::memory_order_relaxed); level.store (top, std::memory_order_relaxed); } beat += n * per; now += n;
    }

private:
    static constexpr int pad = 64;
    struct Seg { std::array<int64_t, 2> at { -1, -1 }; std::array<double, 2> spb {}; };      // wo dieses 64stel des Fensters zuletzt und davor auf dem Band liegt
    enum Bus { Same, NewSide, OldSide, WetSide, DrySide };
    struct Run { std::array<Piece, kPieces + 1> piece; std::array<bool, kPieces + 1> clean {}; int count = 0, next = 0, order = Same, fx = Same; int64_t t0 = 0, end = 0; double dur = 1, base = 0, baseClean = 0, region = 1, fade = 0, enter = 0; float from = 0, skip = 0, ref = 0.5f, grit = 0; int64_t at (int i) const { return t0 + (int64_t) std::llround (std::max (skip, piece[(size_t) i].x0) * dur); } };
    struct Voice
    {
        bool on = false, plain = true; Piece p {}; int64_t t0 = 0, src = 0; int n = 0, age = 0, order = Same, fx = Same, set = 0, hop = 0, grain = 0; double f = 0, in = 0, pos = 0, speed = 1, old = 0, run = 0, off = 0, offBy = 0; int dir = 1; float ref = 0.5f, levels = 7, hold = 14, left = 0, hl = 0, hr = 0;
        void release (double samples) { if (on && offBy == 0) { off = 1; offBy = 1 / samples; } }
    };

    void clearTape() { for (auto& g : segs) g = {}; for (auto& x : energy) x = 0; for (auto& x : peak) x = 0; bin = -1; seg = -1; }
    void insert (const Clip& c, double)
    {
        const int total = (int) std::min<int64_t> ((int64_t) c.l.size(), N / 2); if (total < 64) return; window = c.beats; clearTape(); const double spb = total / window; for (int k = 0; k < kSegs; ++k) { segs[(size_t) k].at[0] = wr + (int64_t) std::llround ((double) k * total / kSegs); segs[(size_t) k].spb[0] = spb; }
        std::vector<float>::const_iterator a = c.l.begin(), b = c.r.begin(); int at = -1, cnt = 0; float sum = 0, top = 0; for (int i = 0; i < total; ++i) { const float x = *a++, y = *b++; write (wr + i, x, y); const int k = (int) ((int64_t) i * kBins / total); if (k != at) { if (at >= 0) { energy[(size_t) at] = sum / (float) std::max (1, cnt); peak[(size_t) at] = top; } at = k; sum = top = 0; cnt = 0; } const float m = std::max (std::abs (x), std::abs (y)); sum += m; top = std::max (top, m); ++cnt; }
        wr += total; extra = N; frozen = true; frozenNow = true; fresh = true;
    }
    void write (int64_t at, float l, float r) { const auto i = (size_t) (at & M); left[i] = l; right[i] = r; if (i < (size_t) pad) { left[(size_t) N + i] = l; right[(size_t) N + i] = r; } }
    void record (const float* L, const float* R, int n, double per)
    {
        for (int j = 0; j < n; ++j) write (wr + j, L[j], R[j]); double ph = beat / window; ph -= std::floor (ph); const double step = per / window; if (jumped) { seg = -1; jumped = false; }
        const int k0 = std::min (kSegs - 1, (int) (ph * kSegs + 1.0e-9)); auto mark = [&] (int k, int64_t at) { auto& g = segs[(size_t) k]; g.at[1] = g.at[0]; g.spb[1] = g.spb[0]; g.at[0] = at; g.spb[0] = 1 / per; seg = k; };
        if (k0 != seg) mark (k0, wr - (int64_t) std::llround (std::max (0.0, ph * kSegs - k0) / kSegs / step)); { const double end = ph + step * n; const double edge = (k0 + 1.0) / kSegs; if (end > edge + 1.0e-9) mark ((k0 + 1) % kSegs, wr + (int64_t) std::llround ((edge - ph) / step)); }
        const int b = std::min (kBins - 1, (int) (ph * kBins)); if (b != bin) { if (bin >= 0) { energy[(size_t) bin].store (binSum / (float) std::max (1, binCount), std::memory_order_relaxed); peak[(size_t) bin].store (binTop, std::memory_order_relaxed); for (int i = (bin + 1) % kBins, c = 0; i != b && c < 8; i = (i + 1) % kBins, ++c) { energy[(size_t) i].store (binSum / (float) std::max (1, binCount)); peak[(size_t) i].store (binTop); } } bin = b; binSum = binTop = 0; binCount = 0; }
        for (int j = 0; j < n; ++j) { const float m = std::max (std::abs (L[j]), std::abs (R[j])); binSum += m; binTop = std::max (binTop, m); ++binCount; } wr += n;
    }
    // Bandstelle zu einer Stelle im Fenster, -1 wenn dort noch nichts liegt
    double tape (double ph, int gen, double& spb) const { const int k = std::clamp ((int) (ph * kSegs + 1.0e-6), 0, kSegs - 1); const auto& g = segs[(size_t) k]; if (g.spb[(size_t) gen] <= 0) return -1; spb = g.spb[(size_t) gen]; return (double) g.at[(size_t) gen] + (ph - (double) k / kSegs) * window * spb; }

    void start (const Settings& s, double pos, double size, double per, int j, int64_t w0)
    {
        auto p = pattern.load(); auto e = [this] (int i) { return env (i); }; Frame f = makeFrame (s, p, e); const double loop = size / per, tol = std::min (64 / loop, 0.2 / f.n); if (pos > 1 - tol) pos = 0; int k = 0; while (k < f.n - 1 && f.lay[(size_t) k + 1] <= pos + tol) ++k; const double w = f.lay[(size_t) k + 1] - f.lay[(size_t) k]; double x = (pos - f.lay[(size_t) k]) / w; if (x * w < tol) x = 0;
        if (k == 0 && x == 0 && s.v[Mutate] > 0.004f) { mutate (p, s, f.n); f = makeFrame (s, p, e); }
        const int64_t t = now + j; nextAt = t + std::max<int64_t> (1, (int64_t) std::llround ((f.lay[(size_t) k + 1] - pos) * loop)); const uint8_t cells = cellsAt (s, p, k); starts.fetch_add (1, std::memory_order_relaxed);
        for (int side = 0; side < 2; ++side)
        {
            auto& r = runs[(size_t) side]; r.count = r.next = 0; if (side == 1 && ! f.moved) continue; r.order = f.moved ? (side ? OldSide : NewSide) : Same; r.fx = cells ? WetSide : Same; r.dur = w * loop; r.t0 = t - (int64_t) std::llround (x * r.dur); r.end = nextAt; r.skip = (float) x; r.fade = fadeOf (s) * sr; r.enter = fresh && now > 0 ? 0.004 * sr : 0; r.grit = s.v[Grit];
            const float from = side ? f.lay[(size_t) k] : f.c[(size_t) f.o[(size_t) k]]; r.from = from; const double here = s.a + pos * (s.b - s.a), chop = s.a + from * (s.b - s.a); const bool live = ! frozen && std::abs (chop + x * w * (s.b - s.a) - here) < 0.75 * tol * (s.b - s.a) + 1.0e-7;
            r.count = makePieces (s, cells, from, (float) w, r.dur / sr, r.piece.data()); bool ahead = false; float fast = 1; for (int i = 0; i < r.count; ++i) { const auto& z = r.piece[(size_t) i]; ahead |= z.rev || z.rate > 1.001f; fast = std::max (fast, z.rate); r.clean[(size_t) i] = false; }
            double spb = 1 / per; const double tail = 0.06 * sr; auto find = [&] (bool full) -> double
            {
                if (live && ! full) return (double) (w0 + j) - x * r.dur; const double need = r.dur * (full ? fast : 1.0f) + tail; double g = 0; for (int gen = 0; gen < 2; ++gen) { const double at = tape (chop, gen, g); if (g <= 0 || at < -0.5) { g = 0; continue; } if ((double) wr - at > (double) N - need - 4096) continue; const bool done = at + need <= (double) wr + tail; if (done || (! full && ! frozen && at <= (double) (w0 + j))) { spb = g; return at; } g = 0; } return -1;
            };
            r.base = find (ahead); r.region = (s.b - s.a) * window * spb; double cleanAt = ahead ? find (false) : r.base; if (r.base < 0) { r.count = 0; r.fx = Same; if (! frozen) { r.count = makePieces (s, 0, from, (float) w, r.dur / sr, r.piece.data()); r.clean[0] = false; r.base = (double) (w0 + j) - x * r.dur; } }   // noch nichts aufgenommen: das Original
            else if (cells) { if (cleanAt < 0) cleanAt = r.base; Piece z { 0, 1, from, (float) w, 0, 0, 1, false, 1, 0, 1 }; for (int i = r.count; i > 0; --i) { r.piece[(size_t) i] = r.piece[(size_t) i - 1]; r.clean[(size_t) i] = false; } r.piece[0] = z; r.clean[0] = true; ++r.count; } r.baseClean = cleanAt < 0 ? r.base : cleanAt;
            float top = 0.02f; const int b0 = (int) (chop * kBins), b1 = std::min (kBins - 1, (int) ((chop + w * (s.b - s.a)) * kBins)); for (int i = b0; i <= b1; ++i) top = std::max (top, peak[(size_t) i].load (std::memory_order_relaxed)); r.ref = top;
            while (r.next < r.count && r.piece[(size_t) r.next].x1 <= r.skip + 1.0e-5f) ++r.next;
        }
    }
    void mutate (Pattern& p, const Settings& s, int n)
    {
        p.fit (n); const float m = s.v[Mutate]; for (int i = 0; i < n; ++i) if (dice.next() < m * 0.5f) { int c = 0; if (dice.next() > 0.3f) { c = 1 << (1 + dice.below (kFx)); if (dice.next() < 0.3f) c |= 1 << (1 + dice.below (kFx - 1)); } p.cells[(size_t) i] = (uint8_t) c; }
        if (dice.next() < m) { if (s.v[Shuffle] + s.v[Twins] > 0.004f) { for (auto* q : { &p.a, &p.b }) for (auto& x : *q) if (dice.next() < m * 0.35f) x = dice.next(); for (auto* q : { &p.t, &p.u }) for (auto& x : *q) if (dice.next() < m * 0.35f) x = dice.next(); } else { const int f = s.one ? 1 : 0; if (n - f > 1) p.move (f + dice.below (n - f), f + dice.below (n - f)); } } pattern.store (p); changes.fetch_add (1);
    }

    Voice& voice() { Voice* best = &voices[0]; for (auto& v : voices) { if (! v.on) return v; if (v.age - v.n > best->age - best->n) best = &v; } return *best; }
    void spawn (Run& r, int i)
    {
        Piece z = r.piece[(size_t) i]; const int64_t length = std::min (r.end, z.x1 > 0.99999f ? r.end : r.t0 + (int64_t) std::llround (z.x1 * r.dur)) - r.at (i); if (length < 1) return;   // kuerzer als ein Sample: sonst laegen viele Stuecke uebereinander
        const double cut = std::max (0.0f, r.skip - z.x0), len = z.x1 - z.x0; if (cut > 0) { const float fa = (float) (cut / len); if (! z.rev) z.s += fa * z.len; z.len *= 1 - fa; z.x0 += (float) cut; } auto& v = voice(); v = {}; v.on = true; v.p = z; v.order = r.order; v.fx = r.clean[(size_t) i] ? (int) DrySide : r.fx; v.t0 = r.at (i); v.n = (int) length; v.dir = z.rev ? -1 : 1;
        const double base = r.clean[(size_t) i] ? r.baseClean : r.base; v.plain = z.stretch == 1 && z.brake <= 0 && std::abs (z.rate - 1) < 1.0e-6f; double f = r.fade; if (! v.plain || z.rev) f = std::max (f, 0.0007 * sr); v.f = std::min (f, v.n * 0.5); v.in = r.t0 + (int64_t) (r.skip * r.dur) <= 0 ? 0 : z.x0 <= r.skip + 1.0e-5f ? std::max (v.f, std::min (r.enter, v.n * 0.5)) : v.f; const double a = base + (z.s - r.from) * r.region, b = a + v.n; v.src = z.rev ? (int64_t) std::llround (z.stretch > 1 ? a + v.n / z.stretch : b) - 1 : (int64_t) std::llround (a);
        if (! v.plain) { v.pos = (double) v.src; if (! z.rev && v.pos > (double) wr - 2 * n48()) v.pos -= 40; v.set = Sinc::pick (z.rate); v.speed = z.speed (z.x0); v.old = v.pos; v.run = 0; v.hop = (int) (0.030 * sr); v.grain = v.hop; }
        const float g = r.grit; v.ref = r.ref; v.hold = 4 * std::pow (10.0f, g) * (float) (sr / 44100); v.levels = 20 * std::pow (0.1f, g);
    }
    double n48() const { return 0.02 * sr; }
    float raw (int64_t i) const { const auto k = (size_t) (i & M); return left[k] + right[k]; }
    void read (double at, int set, float& l, float& r) const
    {
        const double fl = std::floor (at); const auto i = (int64_t) fl; const double part = at - fl; if (part < 1.0e-7 && set == 0) { const auto k = (size_t) (i & M); l = left[k]; r = right[k]; return; }
        alignas (32) float c[Sinc::taps]; sinc->row (set, part, c); const auto k = (size_t) ((i - (Sinc::half - 1)) & M); l = Sinc::dot (left.data() + k, c); r = Sinc::dot (right.data() + k, c);
    }
    // HALF: das naechste Korn dort ansetzen, wo die Welle am besten weiterlaeuft. So bleibt der Ton sauber statt zu flattern
    double match (double from, double want, int dir) const
    {
        const int span = (int) (0.009 * sr), stepBy = std::max (1, (int) (sr / 12000)), count = 72; const auto a = (int64_t) std::llround (from), b = (int64_t) std::llround (want); float best = -1.0e9f; int at = 0; std::array<float, 72> x; float ex = 1.0e-9f; for (int i = 0; i < count; ++i) { x[(size_t) i] = raw (a - dir * i * stepBy); ex += x[(size_t) i] * x[(size_t) i]; }
        auto score = [&] (int d) { float c = 0, e = 1.0e-9f; for (int i = 0; i < count; ++i) { const float y = raw (b + d - dir * i * stepBy); c += x[(size_t) i] * y; e += y * y; } return c / std::sqrt (e * ex) - 0.02f * (float) std::abs (d) / (float) span; };
        for (int d = -span; d <= span; d += stepBy * 2) { const float q = score (d); if (q > best) { best = q; at = d; } } const int mid = at; for (int d = mid - stepBy * 2; d <= mid + stepBy * 2; ++d) { const float q = score (d); if (q > best) { best = q; at = d; } } return from + (double) (b + at - a);
    }
    void play (Voice& v, int n, float* l, float* r, const float* go, const float* gf)
    {
        for (int j = (int) std::max<int64_t> (0, v.t0 + v.age - now); j < n; ++j)
        {
            float g = 1; if (v.age < v.in) g = (float) (v.age / v.in); if (v.f > 0) { if (v.age >= v.n) g = (float) (1 - (v.age - v.n) / v.f); } else if (v.age >= v.n) g = 0; if (v.age >= v.n && g <= 0) { v.on = false; return; } if (v.offBy > 0) { v.off -= v.offBy; if (v.off <= 0) { v.on = false; return; } g *= (float) v.off; }
            float a, b;
            if (v.plain) { const auto k = (size_t) ((v.src + (int64_t) v.dir * v.age) & M); a = left[k]; b = right[k]; }
            else
            {
                if (v.p.brake > 0 && (v.age & 15) == 0) { v.speed = v.p.speed (v.p.x0 + (v.p.x1 - v.p.x0) * std::min (1.0f, (float) v.age / (float) v.n)); }
                read (v.pos, v.set, a, b);
                if (v.p.stretch > 1)
                {
                    if (v.grain < v.hop) { float c, d; read (v.old, v.set, c, d); const float u = (float) v.grain / (float) v.hop; a = c + (a - c) * u; b = d + (b - d) * u; v.old += v.dir * v.speed; } v.pos += v.dir * v.speed; v.run += v.speed / v.p.stretch;
                    if (++v.grain >= 2 * v.hop) { v.grain = 0; v.old = v.pos; v.pos = match (v.pos, (double) v.src + v.dir * v.run, v.dir); }
                }
                else v.pos += v.dir * v.speed;
            }
            if (v.p.cr > 0) { if (--v.left <= 0) { v.left += v.hold; v.hl = v.ref * std::round (a / v.ref * v.levels) / v.levels; v.hr = v.ref * std::round (b / v.ref * v.levels) / v.levels; } if (v.p.cr >= 0.999f) { a = v.hl; b = v.hr; } else { a += (v.hl - a) * v.p.cr; b += (v.hr - b) * v.p.cr; } }
            if (v.order == NewSide) g *= go[j]; else if (v.order == OldSide) g *= 1 - go[j]; if (v.fx == WetSide) g *= gf[j]; else if (v.fx == DrySide) g *= 1 - gf[j]; l[j] += a * g; r[j] += b * g; ++v.age;
        }
    }

    double sr = 48000, beat = 0, window = 8; int64_t N = 1, M = 0, wr = 0, now = 0, nextAt = 0; std::vector<float> left, right; const Sinc* sinc = nullptr; std::array<Seg, kSegs> segs; std::array<Voice, 48> voices; std::array<Run, 2> runs; Dice dice; int64_t extra = 0; int seg = -1, bin = -1, binCount = 0; float binSum = 0, binTop = 0, mix = 1, wet = 1, on = 1; bool frozen = false, first = true, fresh = true, jumped = false;
    std::atomic<Clip*> pending { nullptr }, used { nullptr };
};
} // namespace lapse
