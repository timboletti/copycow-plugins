// MOO-WER, der Klang. Ohne Oberflaeche und ohne Speicheranforderung im Audio-Teil.
// Eine FFT hoert nur zu und findet, was heraussteht. Geschnitten wird mit einem minimalphasigen Filter, links und rechts mit demselben.
// Normal: ueberlappende Stuecke, 1024 Samples Latenz. LIVE: derselbe Filter als FIR im Zeitbereich, 0 Samples Latenz.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <vector>
#include <juce_dsp/juce_dsp.h>
#include "hoodsound.h"

namespace mower
{
constexpr int B = 150, kPoints = 3;                                   // Baender von 40 Hz bis 16 kHz, Punkte auf der Linie
constexpr double F0 = 40, FR = 400;
inline double hzOf (double u) { return F0 * std::pow (FR, u); }
inline double posOf (double f) { return std::log (f / F0) / std::log (FR); }

struct Point { bool on = false; float u = 0.5f, g = 0, w = 0.1f; };   // Stelle, Appetit -1 bis 1, Breite
using Points = std::array<Point, kPoints>;
inline float taste (const Points& p, float u) { float v = 0; for (auto& q : p) if (q.on) { const float d = (u - q.u) / q.w; v += q.g * std::exp (-0.5f * d * d); } return juce::jlimit (-1.0f, 1.0f, v); }
inline float times (float v) { return v >= 0 ? 1 + 2 * v : 1 + v; }

enum Quality { Skim, Whole, Cream, kQualities };
struct Settings
{
    float amount = 0.5f, focus = 0.55f, speed = 0.5f, mix = 1, lo = 0, hi = 1, line = -33;
    bool hard = false, ruffle = false, delta = false, bypass = false, hostBypass = false, live = false; int quality = Whole;
    Points pts {}; int solo = -1;                                     // solo: diesen Punkt allein hoeren
};

// Lautheit, wie Ohren sie wiegen (K-Kurve), ueber etwa drei Sekunden
class Ear
{
public:
    void prepare (double sr)
    {
        auto mk = [] (double b0, double b1, double b2, double a0, double a1, double a2) { return std::array<double, 5> { b0 / a0, b1 / a0, b2 / a0, a1 / a0, a2 / a0 }; }; const double pi = juce::MathConstants<double>::pi;
        double w = 2 * pi * 1682 / sr, c = std::cos (w), al = std::sin (w) / 1.414; const double A = std::pow (10.0, 4.0 / 40), q = 2 * std::sqrt (A) * al;
        f[0] = mk (A * (A + 1 + (A - 1) * c + q), -2 * A * (A - 1 + (A + 1) * c), A * (A + 1 + (A - 1) * c - q), A + 1 - (A - 1) * c + q, 2 * (A - 1 - (A + 1) * c), A + 1 - (A - 1) * c - q);
        w = 2 * pi * 38 / sr; c = std::cos (w); al = std::sin (w); f[1] = mk ((1 + c) / 2, -(1 + c), (1 + c) / 2, 1 + al, -2 * c, 1 - al); k = 1 / (3 * sr); reset();
    }
    void reset() { z = {}; p = n = 0; }
    void add (double x, int c)
    {
        for (int j = 0; j < 2; ++j) { const auto& q = f[(size_t) j]; auto* s = &z[(size_t) (c * 4 + j * 2)]; const double y = q[0] * x + s[0]; s[0] = q[1] * x - q[3] * y + s[1]; s[1] = q[2] * x - q[4] * y; x = y; }
        n = std::min (1 / k, n + 0.5); p += (x * x - p) * std::max (k, 1 / n);
    }
    double p = 0, n = 0;
private:
    std::array<std::array<double, 5>, 2> f {}; std::array<double, 8> z {}; double k = 0;
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate; m = sr > 140000 ? 4 : sr > 70000 ? 2 : 1; order = 11 + (m == 4 ? 2 : m == 2 ? 1 : 0); N = 1 << order; L = 1024 * m; fft = std::make_unique<juce::dsp::FFT> (order);
        for (auto& h : hist) h.assign ((size_t) (N + 512 * m), 0.0f); for (auto& o : ola) o.assign ((size_t) (N + 512 * m), 0.0f); for (auto& w : wet) w.assign ((size_t) (512 * m), 0.0f); for (auto& d : dry) d.assign ((size_t) (512 * m), 0.0f);
        a.assign ((size_t) N, {}); b = a; filt = a; ir[0].assign ((size_t) L, 0.0f); ir[1] = ir[0]; ir[0][0] = ir[1][0] = 1; for (auto& t : tmp) t.assign ((size_t) (512 * m), 0.0f); pw.assign ((size_t) (N / 2 + 1), 0.0f);
        const double pi = juce::MathConstants<double>::pi; hann.resize ((size_t) N); for (auto& t : tapers) t.resize ((size_t) N); slice.resize ((size_t) L); map.resize ((size_t) (N / 2 + 1));
        for (int i = 0; i < N; ++i) { hann[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * pi * i / N)); for (int k = 0; k < 2; ++k) tapers[(size_t) k][(size_t) i] = (float) (0.57 * std::sin (pi * (k + 1) * (i + 0.5) / N)); }
        for (int i = 0; i < L; ++i) slice[(size_t) i] = (float) ((0.5 - 0.5 * std::cos (2 * pi * i / L)) * 2 / L);
        for (int k = 0; k <= N / 2; ++k) map[(size_t) k] = (float) juce::jlimit (0.0, B - 1.0, posOf (std::max (1.0, k * sr / N)) * (B - 1));
        for (int i = 0; i < B; ++i) { const double c = hzOf ((double) i / (B - 1)) * N / sr, q = std::pow (1000 / hzOf ((double) i / (B - 1)), 0.35); from[(size_t) i] = c * 0.98; to[(size_t) i] = c * 1.02; slow[(size_t) i] = (float) q; }
        kernel (13, k13); kernel (11, k11); for (auto& e : ears) e.prepare (sr); hood.prepare (sr);
        const double r = 44100 / sr; auto rate = [r] (double q) { return (float) (1 - std::pow (1 - q, r)); }; kMix = rate (0.004); kGain = rate (0.002); kSolo = rate (0.003); kFade = rate (0.012);
        reset();
    }
    void reset()
    {
        for (auto& h : hist) std::fill (h.begin(), h.end(), 0.0f); clearOutput(); lev.fill (-90); base.fill (-90); gain.fill (0); fill = 0; top = -90; topKnown = false; ei = eo = 1.0e-6; trim = trimWas = 1; quiet = 1 << 28;
        std::fill (ir[0].begin(), ir[0].end(), 0.0f); ir[0][0] = 1; ir[1] = ir[0]; for (auto& e : ears) e.reset(); same = 1; bz = {}; fresh = true; fade = 1; H = 256 * m; soloMix = 0; publish();
    }
    int latency (bool live) const { return live ? 0 : L; }

    // Hoechstens 64 Samples je Stueck. r darf nullptr sein (mono)
    void process (float* l, float* r, int n, const Settings& s, int hoodMode, float hoodNoise)
    {
        if (fresh) { live = s.live; quality = s.quality; H = hopFor (quality); mix = s.bypass || s.hostBypass ? 0 : s.mix; delta = s.delta && ! s.bypass ? 1.0f : 0.0f; gainNow = 1; warm = s.ruffle ? 1.0f : 0.0f; fresh = false; }
        const bool off = s.bypass || s.hostBypass; hood.begin (off ? 0 : hoodMode, off ? 0.0f : hoodNoise, n);
        for (int at = 0; at < n;)
        {
            if (fill == 0 && s.live != live && fade < 0.001f) { live = s.live; clearOutput(); ir[0] = ir[1]; hold = live ? 0 : L; }   // LIVE blendet kurz aus und wieder ein
            const int c = std::min (n - at, H - fill); run (l + at, r ? r + at : nullptr, c, s); at += c; fill += c; if (fill == H) { hop (s); fill = 0; }
        }
        hood.wobble (l, r, n); hood.finish (l, r, n); if (r == nullptr) return;
    }

    // Fuers Bild
    std::array<std::atomic<float>, B> levNow {}, gainNowDb {}, baseNow {}; std::atomic<float> peakIn { 0 }, peakOut { 0 }, topNow { -90 }, sameNow { 1 }; std::atomic<int> hops { 0 };
    copycow::HoodSound hood;
    std::array<float, B> lev {}, base {}, gain {}; double same = 1;

private:
    using C = juce::dsp::Complex<float>; using Bands = std::array<float, B>;
    static constexpr int kr = 33; using Kernel = std::array<float, kr + 1>;
    int hopFor (int q) const { return (q == Skim ? 512 : q == Whole ? 256 : 128) * m; }
    void clearOutput() { for (auto& o : ola) std::fill (o.begin(), o.end(), 0.0f); for (auto& w : wet) std::fill (w.begin(), w.end(), 0.0f); for (auto& d : dry) std::fill (d.begin(), d.end(), 0.0f); }
    static void kernel (float s, Kernel& k) { const int r = (int) std::ceil (s * 2.5f); for (int i = 0; i <= kr; ++i) k[(size_t) i] = i <= r ? std::exp (-(float) (i * i) / 2 / s / s) : 0; }
    static Bands blur (const Bands& x, const Kernel& k, int r)
    {
        Bands o; for (int i = 0; i < B; ++i) { float v = 0, n = 0; for (int j = std::max (0, i - r); j <= std::min (B - 1, i + r); ++j) { const float g = k[(size_t) std::abs (j - i)]; v += x[(size_t) j] * g; n += g; } o[(size_t) i] = v / n; } return o;
    }
    static float db (float p) { return 10 * std::log10 (p + 1.0e-12f); }

    void run (float* l, float* r, int n, const Settings& s)
    {
        float* x[2] = { l, r }; const bool off = s.bypass || s.hostBypass; float pi = 0, po = 0;
        for (int c = 0; c < 2; ++c) { auto* h = hist[c].data() + N + fill; const float* q = x[c] ? x[c] : l; for (int i = 0; i < n; ++i) { h[i] = std::isfinite (q[i]) ? q[i] : 0.0f; pi = std::max (pi, std::abs (h[i])); } }
        quiet = pi > 1.0e-7f ? 0 : std::min (1 << 28, quiet + n);
        if (live) for (int c = 0; c < 2; ++c)
        {   // FIR direkt, zwischen altem und neuem Filter ueberblendet
            auto* w = wet[c].data() + fill; juce::FloatVectorOperations::clear (tmp[0].data(), n); juce::FloatVectorOperations::clear (tmp[1].data(), n); const float* h = hist[c].data() + N + fill;
            if (quiet < N + L) for (int k = 0; k < L; ++k) { juce::FloatVectorOperations::addWithMultiply (tmp[0].data(), h - k, ir[0][(size_t) k], n); juce::FloatVectorOperations::addWithMultiply (tmp[1].data(), h - k, ir[1][(size_t) k], n); }
            for (int i = 0; i < n; ++i) { const float f = (float) (fill + i) / (float) H; w[i] = tmp[0][(size_t) i] + (tmp[1][(size_t) i] - tmp[0][(size_t) i]) * f; dry[c][(size_t) (fill + i)] = h[i]; ei2 += (double) h[i] * h[i]; eo2 += (double) w[i] * w[i]; }
        }
        std::array<float, 3> bp {}; if (s.solo >= 0) { const auto& p = s.pts[(size_t) s.solo]; const double w = 2 * juce::MathConstants<double>::pi * std::min (hzOf (p.u), sr * 0.45) / sr, al = std::sin (w) / 2 / juce::jlimit (0.5, 5.0, 0.16 / p.w); bpNow = { (float) (al / (1 + al)), (float) (-2 * std::cos (w) / (1 + al)), (float) ((1 - al) / (1 + al)) }; } bp = bpNow;
        if (ears[0].n > sr * 0.3 && ears[0].p > 1.0e-8) same = juce::jlimit (0.2, 2.5, std::sqrt (ears[1].p / ears[0].p));
        const float M = off ? 0 : s.mix, D = s.delta && ! off ? 1.0f : 0.0f, G = s.bypass && ! s.hostBypass ? (float) same : 1.0f, S = s.solo >= 0 && ! off ? 1.0f : 0.0f; const bool leaving = s.live != live; const int channels = r ? 2 : 1;
        for (int i = 0; i < n; ++i)
        {
            mix += (M - mix) * kMix; delta += (D - delta) * kMix; gainNow += (G - gainNow) * kGain; soloMix += (S - soloMix) * kSolo; warm += ((s.ruffle ? 1.0f : 0.0f) - warm) * kMix; if (hold > 0) --hold; else if (leaving) fade = std::max (0.0f, fade - kFade); else fade = std::min (1.0f, fade + kFade);
            if (std::abs (mix - M) < 1.0e-5f) mix = M; if (std::abs (gainNow - G) < 1.0e-6f) gainNow = G; if (std::abs (delta - D) < 1.0e-5f) delta = D; const float t = (float) (trimWas + (trim - trimWas) * (fill + i) / H);
            for (int c = 0; c < channels; ++c)
            {
                const float d = dry[c][(size_t) (fill + i)]; float w = wet[c][(size_t) (fill + i)] * t; if (warm > 0.0005f) w += (std::tanh (w) - w) * warm;
                const float y = d + (w - d) * mix; float z = (y + (d - y - y) * delta) * gainNow;
                if (soloMix > 0.001f) { float v = d; for (int j = 0; j < 2; ++j) { auto* q = &bz[(size_t) (c * 4 + j * 2)]; const float o = bp[0] * v + q[0]; q[0] = q[1] - bp[1] * o; q[1] = -bp[0] * v - bp[2] * o; v = o; } z += (v * 1.6f - z) * soloMix; }
                ears[0].add (d, c); ears[1].add (d + (w - d) * s.mix, c); if (r == nullptr) { ears[0].add (d, 1); ears[1].add (d + (w - d) * s.mix, 1); } z *= fade; x[c][i] = z; po = std::max (po, std::abs (z));
            }
        }
        if (pi > peakIn.load (std::memory_order_relaxed)) peakIn.store (pi, std::memory_order_relaxed); if (po > peakOut.load (std::memory_order_relaxed)) peakOut.store (po, std::memory_order_relaxed); sameNow.store ((float) same, std::memory_order_relaxed);
    }

    // Einmal je H Samples: zuhoeren, Kurve bestimmen, Filter bauen, naechstes Stueck rechnen
    void hop (const Settings& s)
    {
        for (auto& h : hist) std::memmove (h.data(), h.data() + H, (size_t) N * sizeof (float));
        if (s.quality != quality) { quality = s.quality; H = hopFor (quality); }   // die neue Schrittweite gilt ab dem naechsten Stueck, die Stuecke passen nahtlos aneinander
        const bool silent = quiet >= N + L; const auto part = (float) H / (float) (512 * m); auto c1 = [part] (float q) { return 1 - std::pow (1 - q, part); };
        listen (silent, c1); shape (s, silent); if (silent) { for (int c = 0; c < 2; ++c) { std::fill (wet[c].begin(), wet[c].end(), 0.0f); std::fill (dry[c].begin(), dry[c].end(), 0.0f); std::fill (ola[c].begin(), ola[c].end(), 0.0f); } trimWas = trim; ei2 = eo2 = 0; publish(); return; }
        filter();
        if (live)
        {
            std::swap (ir[0], ir[1]); fft->perform (filt.data(), b.data(), true); const int tail = L * 3 / 4; for (int i = 0; i < L; ++i) { float f = 1; if (i > tail) { const float q = (float) (i - tail) / (float) (L - tail); f = 0.5f + 0.5f * std::cos (juce::MathConstants<float>::pi * q); } ir[1][(size_t) i] = b[(size_t) i].real() * f; }
        }
        else
        {
            const float* h0 = hist[0].data() + N - L; const float* h1 = hist[1].data() + N - L; std::fill (a.begin(), a.end(), C()); const float q = (float) H; for (int i = 0; i < L; ++i) { const float w = slice[(size_t) i] * q; a[(size_t) i] = { h0[i] * w, h1[i] * w }; }
            fft->perform (a.data(), b.data(), false); for (int k = 0; k < N; ++k) { const auto x = b[(size_t) k], y = filt[(size_t) k]; b[(size_t) k] = { x.real() * y.real() - x.imag() * y.imag(), x.real() * y.imag() + x.imag() * y.real() }; } fft->perform (b.data(), a.data(), true);
            for (int c = 0; c < 2; ++c)
            {
                auto* o = ola[c].data(); for (int i = 0; i < N; ++i) o[i] += c ? a[(size_t) i].imag() : a[(size_t) i].real(); const float* h = c ? h1 : h0; for (int i = 0; i < H; ++i) { dry[c][(size_t) i] = h[i]; wet[c][(size_t) i] = o[i]; ei2 += (double) h[i] * h[i]; eo2 += (double) o[i] * o[i]; }
                std::memmove (o, o + H, (size_t) N * sizeof (float)); std::fill (o + N, o + N + H, 0.0f);
            }
        }
        // RUFFLE bleibt gleich laut
        ei += (ei2 / H / 2 - ei) * c1 (0.05f); eo += (eo2 / H / 2 - eo) * c1 (0.05f); ei2 = eo2 = 0; const double want = s.ruffle ? juce::jlimit (0.1, 2.0, std::sqrt ((ei + 1.0e-9) / (eo + 1.0e-9))) : 1.0; trimWas = trim; trim += (want - trim) * c1 (0.2f); if (std::abs (trim - want) < 1.0e-6) trim = want;
        publish();
    }
    template <class F> void listen (bool silent, F c1)
    {
        std::fill (pw.begin(), pw.end(), 0.0f); const int runs = quality == Skim ? 1 : 2; const float nm = 16.0f / ((float) N * (float) N * (float) runs);
        if (! silent) for (int t = 0; t < runs; ++t)
        {   // beide Kanaele in einer Transformation, ihre Leistung zusammengezaehlt
            const auto& w = runs == 1 ? hann : tapers[(size_t) t]; for (int i = 0; i < N; ++i) a[(size_t) i] = { hist[0][(size_t) i] * w[(size_t) i], hist[1][(size_t) i] * w[(size_t) i] };
            fft->perform (a.data(), b.data(), false); for (int k = 0; k <= N / 2; ++k) pw[(size_t) k] += (std::norm (b[(size_t) k]) + std::norm (b[(size_t) ((N - k) & (N - 1))])) * 0.25f;
        }
        const float up = c1 (0.6f), down = c1 (0.3f); float tp = -90; auto mag = [&] (int k) { return db (pw[(size_t) juce::jlimit (0, N / 2, k)] * nm); };
        for (int i = 0; i < B; ++i)
        {
            const int k0 = (int) std::ceil (from[(size_t) i]), k1 = (int) std::floor (to[(size_t) i]); float v = 0; if (k1 - k0 >= 1) { for (int k = k0; k <= std::min (k1, N / 2); ++k) v = std::max (v, pw[(size_t) k]); v = db (v * nm); } else { const double c = (from[(size_t) i] + to[(size_t) i]) / 2; const int k = (int) c; const float x = mag (k); v = x + (mag (k + 1) - x) * (float) (c - k); }
            auto& q = lev[(size_t) i]; q += (v - q) * (v > q ? up : down); tp = std::max (tp, q + ((float) i / (B - 1) - 0.5f) * 26);
        }
        if (! topKnown) { top = tp; topKnown = true; } else top += (tp - top) * c1 (tp > top ? 0.12f : 0.003f);
        // Was heraussteht: gegen die Umgebung und gegen die Nachbarn. Ein Oberton, so laut wie die anderen, ist Musik und keine Resonanz
        const auto b1 = blur (lev, k13, 33); Bands cl, lin; for (size_t i = 0; i < B; ++i) { cl[i] = std::min (lev[i], b1[i] + 2); lin[i] = std::pow (10.0f, lev[i] / 10); } const auto pq = blur (lin, k11, 28), lg = blur (cl, k13, 33);
        for (int i = 0; i < B; ++i)
        {
            const float v = lg[(size_t) i]; float e = 0.3f * v + 0.7f * std::max (v, 10 * std::log10 (pq[(size_t) i] + 1.0e-30f)), l = -200, r = -200; for (int d = 4; d <= 19; ++d) { if (i - d >= 0) l = std::max (l, lev[(size_t) (i - d)]); if (i + d < B) r = std::max (r, lev[(size_t) (i + d)]); }
            const float nb = l < -190 ? r : r < -190 ? l : std::min (l, r) * 0.55f + std::max (l, r) * 0.45f; base[(size_t) i] = std::max (e, std::min (nb - 1.5f, lev[(size_t) i] + 4));
        }
    }
    void shape (const Settings& s, bool silent)
    {
        const float am = s.amount * 1.35f; Bands t {}; bool any = false; for (auto& q : s.pts) any |= q.on;
        if (! silent) for (int i = 0; i < B; ++i)
        {
            const float u = (float) i / (B - 1), v = lev[(size_t) i], e = v - base[(size_t) i], w = juce::jlimit (0.0f, 1.0f, (v + 78) / 12) * (any ? times (taste (s.pts, u)) : 1.0f) * juce::jlimit (0.0f, 1.0f, (u - s.lo) * 25 + 1) * juce::jlimit (0.0f, 1.0f, (s.hi - u) * 25 + 1);
            if (s.ruffle) t[(size_t) i] = (e > 1 ? std::min (16.0f, (e - 1) * am * 0.9f) : e < -2 ? std::max (-16.0f, (e + 2) * am * 0.8f) : 0.0f) * w;
            else if (s.hard) t[(size_t) i] = -std::min (24.0f, std::max (0.0f, v + (u - 0.5f) * 26 - s.line) * std::min (0.95f, s.amount * 1.24f) * (0.3f + 0.7f * juce::jlimit (0.0f, 1.0f, e / 6))) * w;
            else t[(size_t) i] = -std::min (30.0f, std::max (0.0f, e - 2) * am) * w;
        }
        const float sg = 5 - s.focus * 4.3f; Kernel k; kernel (sg, k); const auto tb = blur (t, k, (int) std::ceil (sg * 2.5f)); const float dt = (float) (H / sr);
        for (size_t i = 0; i < B; ++i)
        {
            const float at = (0.045f - s.speed * 0.042f) * slow[i], rl = (0.34f - s.speed * 0.3f) * slow[i], y = s.ruffle ? tb[i] * 1.2f : std::min (t[i] * s.focus, tb[i] * (1.5f - 0.3f * s.focus)); auto& g = gain[i]; g += (y - g) * (1 - std::exp (-dt / (std::abs (y) > std::abs (g) ? at : rl))); if (std::abs (g) < 1.0e-5f) g = 0;
        }
    }
    // Kurve -> minimale Phase, ueber das Cepstrum
    void filter()
    {
        for (int k = 0; k <= N / 2; ++k) { const float p = map[(size_t) k]; const int i = std::min (B - 2, (int) p); const float v = (gain[(size_t) i] + (gain[(size_t) i + 1] - gain[(size_t) i]) * (p - (float) i)) * 0.1151292546f; a[(size_t) k] = v; if (k && k < N / 2) a[(size_t) (N - k)] = v; }
        fft->perform (a.data(), b.data(), true); b[0] = b[0].real(); b[(size_t) N / 2] = b[(size_t) N / 2].real(); for (int i = 1; i < N / 2; ++i) { b[(size_t) i] = 2 * b[(size_t) i].real(); b[(size_t) (N - i)] = 0; }
        fft->perform (b.data(), a.data(), false); for (int k = 0; k <= N / 2; ++k) { const float e = std::exp (a[(size_t) k].real()), p = a[(size_t) k].imag(); const C h (e * std::cos (p), e * std::sin (p)); filt[(size_t) k] = h; if (k && k < N / 2) filt[(size_t) (N - k)] = std::conj (h); }
    }
    void publish() { for (size_t i = 0; i < B; ++i) { levNow[i].store (lev[i], std::memory_order_relaxed); gainNowDb[i].store (gain[i], std::memory_order_relaxed); baseNow[i].store (base[i], std::memory_order_relaxed); } topNow.store (top, std::memory_order_relaxed); hops.fetch_add (1, std::memory_order_release); }

    double sr = 44100; int m = 1, order = 11, N = 2048, L = 1024, H = 256, fill = 0, quality = Whole, quiet = 0, hold = 0; bool live = false, fresh = true, topKnown = false;
    std::unique_ptr<juce::dsp::FFT> fft; std::vector<float> hist[2], ola[2], wet[2], dry[2], ir[2], tmp[2], pw, hann, tapers[2], slice, map; std::vector<C> a, b, filt; Kernel k13 {}, k11 {}; std::array<double, B> from {}, to {}; Bands slow {};
    Ear ears[2]; std::array<float, 8> bz {}; std::array<float, 3> bpNow {}; double ei = 0, eo = 0, ei2 = 0, eo2 = 0, trim = 1, trimWas = 1;
    float top = -90, mix = 1, delta = 0, gainNow = 1, soloMix = 0, warm = 0, fade = 1, kMix = 0, kGain = 0, kSolo = 0, kFade = 0;
};
}
