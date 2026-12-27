#include "Engine.h"
#include "beads/dsp/processor.h"
#include <cstring>
#include <vector>

namespace moo
{
using namespace beads;
static constexpr int kBlock = 16, kHalf = 32, kPhases = 512, kRing = 1 << 14, kMask = kRing - 1;
static const Processor::Media kMedia[4] = { Processor::MEDIA_DIGITAL, Processor::MEDIA_VINTAGE_DIGITAL, Processor::MEDIA_CLEAN_TAPE, Processor::MEDIA_DIRTY_TAPE };
static const double kRate[4] = { 48000, 32000, 48000, 24000 }, kSeconds[4] = { 4.0, 8.0, 512000.0 / 48000.0, 16.0 };

// Windowed-sinc kernel, stored once; cutoff at 0.47 of the lower of the two rates.
struct Kernel
{
    float t[kHalf * kPhases + 2];
    static double bessel (double x) { double s = 1, k = 1; for (int i = 1; i < 30; ++i) { k *= x / (2 * i); s += k * k; } return s; }
    Kernel()
    {
        const double fc = 0.94, beta = 7.0, pi = 3.14159265358979;
        for (int i = 0; i < kHalf * kPhases + 2; ++i)
        {
            const double x = (double) i / kPhases, w = x < kHalf ? bessel (beta * std::sqrt (1 - x * x / (kHalf * kHalf))) / bessel (beta) : 0;
            t[i] = (float) (w * (i == 0 ? fc : std::sin (pi * fc * x) / (pi * x)));
        }
    }
    float at (double x) const { const double a = std::abs (x) * kPhases; const int i = (int) a; if (i >= kHalf * kPhases) return 0; const float f = (float) (a - i); return t[i] + f * (t[i + 1] - t[i]); }
};
static const Kernel& kernel() { static const Kernel k; return k; }

struct Engine::Impl
{
    alignas (16) uint8_t bank[3][262144];
    uint16_t reverb[32768];
    Processor proc;
    Freak freak;
    GrainFifo fifo;
    uint32_t rng = 1;

    double host = 48000, ratio = 1;       // host samples per engine sample
    int quality = 0, latency = 0;
    FloatFrame in[kRing], out[kRing];
    uint8_t tick[kRing];
    int64_t hostPos = 0, engPos = 0;
    float fade = 0; bool swapping = false;

    // wander: a slow Lorenz system, one lobe-hopping point steering four controls
    double lx = 1, ly = 1, lz = 20;
    std::atomic<float> wx { 0 }, wy { 0 };

    std::atomic<float> bins[kBins]; std::atomic<int> head { 0 }, written { 0 };
    float peak = 0; int binCount = 0;

    static int reach (double r) { return (int) std::ceil (kHalf * std::max (1.0, r)); }
    static int need (double h, double e)
    {
        const double r = h / e;
        if (h == e) return kBlock + 1;
        return (int) std::ceil (reach (r) + (kBlock + reach (1.0 / r) + 2) * r) + 2;
    }

    void configure (int q)
    {
        quality = q; ratio = host / kRate[q];
        proc.Configure (kMedia[q], false); proc.Trim();       // TIME spans what has been recorded so far, never empty tape
        freak.Init ((float) kRate[q]);
        engPos = (int64_t) std::ceil ((double) hostPos / ratio);
        for (auto& f : out) f.l = f.r = 0;
        std::memset (tick, 0, sizeof tick);
        for (auto& b : bins) b.store (0, std::memory_order_relaxed);
        peak = 0; binCount = 0; fade = 0;
    }

    void prepare (double h, unsigned seed)
    {
        kernel();
        host = h; latency = 0; for (double e : kRate) latency = std::max (latency, need (h, e));
        rng = seed; stmlib::Random::Seed (rng);
        uint8_t* b[3] = { bank[0], bank[1], bank[2] };
        proc.Init (b, reverb);
        freak.events = &fifo;
        for (auto& f : in) f.l = f.r = 0;
        hostPos = 0; swapping = false; lx = 1 + (seed % 97) * 0.05; ly = 1; lz = 20;
        configure (quality);
    }

    void block (const Params& p, bool synced)
    {
        FloatFrame ein[kBlock], eout[kBlock]; bool freeze[kBlock]; stmlib::GateFlags gates[kBlock];
        const auto& k = kernel(); const int w = reach (ratio); const double stretch = 1.0 / std::max (1.0, ratio);
        for (int i = 0; i < kBlock; ++i)
        {
            const int64_t n = engPos + i;
            if (ratio == 1.0) ein[i] = in[n & kMask];
            else
            {
                const double c = (double) n * ratio; const int64_t a = (int64_t) std::floor (c); float l = 0, r = 0;
                for (int64_t j = a - w + 1; j <= a + w; ++j) { const float g = k.at (((double) j - c) * stretch); l += g * in[j & kMask].l; r += g * in[j & kMask].r; }
                ein[i].l = l * (float) stretch; ein[i].r = r * (float) stretch;
            }
            freeze[i] = p.freeze;
            auto& t = tick[n & kMask]; gates[i] = t ? stmlib::GateFlags (stmlib::GATE_FLAG_HIGH | stmlib::GATE_FLAG_RISING) : stmlib::GateFlags (stmlib::GATE_FLAG_LOW); t = 0;
        }

        // wander
        const double sec = kBlock / kRate[quality], dt = std::min (0.01, sec * 0.45);
        const double dx = 10 * (ly - lx), dy = lx * (28 - lz) - ly, dz = lx * ly - 8.0 / 3.0 * lz; lx += dx * dt; ly += dy * dt; lz += dz * dt;
        const float a = (float) std::max (-1.0, std::min (1.0, lx / 18)), b = (float) std::max (-1.0, std::min (1.0, (lz - 24) / 20));
        wx.store (a, std::memory_order_relaxed); wy.store (b, std::memory_order_relaxed);
        const float wd = p.wander, u = wd * wd;
        auto clamp = [] (float x, float lo, float hi) { return std::max (lo, std::min (hi, x)); };

        Parameters q {}; q.freak = &freak; q.monophonic_mode = false;
        auto set = [] (RandomizedParameter& r, float base, float rnd) { r.base = base; r.attenuverter = rnd; r.cv = 0; r.has_cv = false; };
        set (q.time, clamp (p.time + 0.45f * wd * a, 0, 1), p.rTime);
        if (p.delay) set (q.size, 1.0f, clamp (p.size * 2 - 1, -1, 1));
        else { const float s = p.size * 0.975f, lo = s < 0.3333f ? 0.0f : 0.34f, hi = s < 0.3333f ? 0.33f : 0.975f; set (q.size, clamp (s + 0.22f * wd * b, lo, hi), p.rSize); }
        set (q.shape, clamp (p.shape + 0.3f * wd * b, 0, 1), p.rShape);
        set (q.pitch, p.pitch + (p.scale > 0 && ! p.delay ? 14.0f * u * a : 1.6f * u * a), p.rPitch);
        freak.flip = p.flip; freak.hop = p.hop; freak.hiccup = p.hiccup; freak.glide = p.glide; freak.moo = p.moo; freak.scale = p.scale;

        ModulatedParameter d; d.cv = 0;
        const float half = p.density < 0.48f ? -1.0f : p.density > 0.52f ? 1.0f : 0.0f;          // stays on its side of the knob
        d.base = half == 0 ? p.density : half < 0 ? clamp (p.density + 0.10f * wd * b, 0, 0.475f) : clamp (p.density + 0.10f * wd * b, 0.525f, 1);
        Processor::MixParameters m; m.feedback = p.feedback; m.dry_wet = 1; m.reverb_amount = p.reverb; m.output_gate = false;
        proc.Process (SEED_BUTTON_STATE_LOCKED, synced ? gates : nullptr, freeze, d, q, m, ein, eout, kBlock);

        for (int i = 0; i < kBlock; ++i) out[(engPos + i) & kMask] = eout[i];
        engPos += kBlock;

        if (! p.freeze)
        {
            for (auto& f : ein) peak = std::max (peak, std::max (std::abs (f.l), std::abs (f.r)));
            const int per = (int) (kSeconds[quality] * kRate[quality] / kBins);
            if ((binCount += kBlock) >= per) { binCount -= per; const int h = (head.load (std::memory_order_relaxed) + 1) % kBins; bins[h].store (peak, std::memory_order_relaxed); head.store (h, std::memory_order_relaxed); written.fetch_add (1, std::memory_order_release); peak = 0; }
        }
    }

    void process (const float* il, const float* ir, const bool* ticks, float* ol, float* or_, int num, const Params& p)
    {
        stmlib::Random::Seed (rng);
        const auto& k = kernel(); const float step = (float) (1.0 / (0.008 * host));
        for (int s = 0; s < num; ++s)
        {
            if (p.quality != quality) swapping = true;
            if (swapping && fade <= 0) { swapping = false; configure (p.quality); }
            fade = swapping ? std::max (0.0f, fade - step) : std::min (1.0f, fade + step);

            const int64_t m = hostPos;
            // Bad input (NaN, inf) must never get into the feedback loop.
            auto clean = [] (float x) { return std::isfinite (x) ? std::max (-8.0f, std::min (8.0f, x)) : 0.0f; };
            in[m & kMask].l = clean (il[s]); in[m & kMask].r = clean (ir[s]);
            if (ticks && ticks[s]) tick[(int64_t) std::ceil ((double) m / ratio) & kMask] = 1;

            const int w = ratio == 1.0 ? 0 : reach (ratio);
            while ((double) (engPos + kBlock - 1) * ratio + w <= (double) m) block (p, ticks != nullptr);

            float l = 0, r = 0;
            if (ratio == 1.0) { const auto& f = out[(m - latency) & kMask]; l = f.l; r = f.r; }
            else
            {
                const double c = (double) (m - latency) / ratio, stretch = std::min (1.0, ratio); const int64_t a = (int64_t) std::floor (c); const int z = reach (1.0 / ratio);
                for (int64_t j = a - z + 1; j <= a + z; ++j) { const float g = k.at (((double) j - c) * stretch); l += g * out[j & kMask].l; r += g * out[j & kMask].r; }
                l *= (float) stretch; r *= (float) stretch;
            }
            // The original limiter lets short peaks through; round them off just below full scale.
            auto round = [] (float x) { const float a = std::abs (x); return a <= 0.85f ? x : std::copysign (0.85f + 0.15f * std::tanh ((a - 0.85f) / 0.15f), x); };
            ol[s] = round (l * fade); or_[s] = round (r * fade);
            ++hostPos;
        }
        rng = stmlib::Random::state();
    }
};

Engine::Engine() : d (new Impl) { d->prepare (48000, 1); }
Engine::~Engine() = default;
void Engine::prepare (double r, unsigned s) { d->prepare (r, s); }
int Engine::latency() const { return d->latency; }
void Engine::process (const float* a, const float* b, const bool* t, float* l, float* r, int n, const Params& p) { d->process (a, b, t, l, r, n, p); }
int Engine::takeStarts() { const int n = d->freak.starts; d->freak.starts = 0; return n; }
double Engine::bufferSeconds (int q) { return kSeconds[q]; }
float Engine::grainSeconds (float size)
{
    const float d = size * 0.975f; const bool rev = d < 0.3333333f;
    const float s = std::min (1.0f, 1.025f * (rev ? d * 3 * (2 - d * 3) : 1 - 1.5f * (d - 0.3333333f)));
    return (rev ? -4.0f : 4.0f) * std::pow (2.0f, s * -9.0f);
}
bool Engine::popGrain (Grain& g) { GrainEvent e; if (! d->fifo.Pop (&e)) return false; g = { e.position, e.seconds, e.semitones, e.pan, e.reverse, e.hiccup }; return true; }
int Engine::written() const { return d->written.load (std::memory_order_acquire); }
void Engine::scope (float* b) const { const int h = d->head.load (std::memory_order_relaxed); for (int i = 0; i < kBins; ++i) b[i] = d->bins[(h - i + kBins) % kBins].load (std::memory_order_relaxed); }
float Engine::wanderX() const { return d->wx.load (std::memory_order_relaxed); }
float Engine::wanderY() const { return d->wy.load (std::memory_order_relaxed); }
}
