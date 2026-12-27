#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

/*  Pattern data model. No JUCE dependency.
    Cutoff is stored as 0..1 on a logarithmic 20 Hz - 20 kHz scale so that
    morphing, gliding and modulation are all musically even (octave-linear). */
namespace fs
{
constexpr int kNumSteps = 16;

enum class FilterType : int { Lowpass = 0, Highpass, Bandpass, Notch, Ladder, Count };
constexpr int kNumTypes = (int) FilterType::Count;

inline float normToHz (float n)  { return 20.0f * std::exp2 (n * 9.965784f); }
inline float hzToNorm (float hz) { return std::clamp (std::log2 (hz / 20.0f) / 9.965784f, 0.0f, 1.0f); }
template <typename T> bool same (T a, T b) { return ! (a < b) && ! (b < a); }   // exact comparison, on purpose
inline float clamp01 (float v)   { return std::isfinite (v) ? std::clamp (v, 0.0f, 1.0f) : 0.0f; }

struct Step
{
    float cutoff = 0.75f;
    float resonance = 0.25f;
    float drive = 0.0f;
    float probability = 1.0f;
    float gate = 1.0f;
    int   type = 0;
    bool  enabled = true;

    void sanitise()
    {
        cutoff = clamp01 (cutoff);       resonance = clamp01 (resonance);
        drive = clamp01 (drive);         probability = clamp01 (probability);
        gate = std::max (0.05f, clamp01 (gate));
        type = std::clamp (type, 0, kNumTypes - 1);
    }

    bool operator== (const Step& o) const
    {
        return same (cutoff, o.cutoff) && same (resonance, o.resonance) && same (drive, o.drive)
            && same (probability, o.probability) && same (gate, o.gate) && type == o.type && enabled == o.enabled;
    }
};

using Pattern = std::array<Step, kNumSteps>;
struct PatternPair { Pattern a, b; };

/*  Lock-free store: the message thread writes, the audio thread reads.
    Each field is its own atomic. A reader may briefly see a half-updated
    pattern, which is harmless because every value is smoothed downstream. */
class PatternStore
{
public:
    PatternStore() { set (0, Pattern{}); set (1, Pattern{}); }

    Step get (int pattern, int i) const noexcept
    {
        const auto& s = data[(size_t) pattern][(size_t) i];
        Step r;
        r.cutoff      = s.cutoff.load (std::memory_order_relaxed);
        r.resonance   = s.resonance.load (std::memory_order_relaxed);
        r.drive       = s.drive.load (std::memory_order_relaxed);
        r.probability = s.probability.load (std::memory_order_relaxed);
        r.gate        = s.gate.load (std::memory_order_relaxed);
        r.type        = s.type.load (std::memory_order_relaxed);
        r.enabled     = s.enabled.load (std::memory_order_relaxed);
        return r;
    }

    void set (int pattern, int i, Step v) noexcept
    {
        v.sanitise();
        auto& s = data[(size_t) pattern][(size_t) i];
        s.cutoff.store (v.cutoff, std::memory_order_relaxed);
        s.resonance.store (v.resonance, std::memory_order_relaxed);
        s.drive.store (v.drive, std::memory_order_relaxed);
        s.probability.store (v.probability, std::memory_order_relaxed);
        s.gate.store (v.gate, std::memory_order_relaxed);
        s.type.store (v.type, std::memory_order_relaxed);
        s.enabled.store (v.enabled, std::memory_order_relaxed);
    }

    Pattern get (int pattern) const noexcept
    {
        Pattern p;
        for (int i = 0; i < kNumSteps; ++i) p[(size_t) i] = get (pattern, i);
        return p;
    }

    void set (int pattern, const Pattern& p) noexcept
    {
        for (int i = 0; i < kNumSteps; ++i) set (pattern, i, p[(size_t) i]);
    }

private:
    struct AtomicStep
    {
        std::atomic<float> cutoff, resonance, drive, probability, gate;
        std::atomic<int> type;
        std::atomic<bool> enabled;
    };
    std::array<std::array<AtomicStep, kNumSteps>, 2> data;
};

/*  Stateless hash: the same inputs always give the same "random" number.
    This makes probability, random direction and generators reproducible. */
inline uint64_t hash64 (uint64_t x) noexcept
{
    x += 0x9E3779B97F4A7C15ull;
    x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
    x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
    return x ^ (x >> 31);
}
inline float hash01 (uint64_t a, uint64_t b, uint64_t c = 0) noexcept
{
    return (float) (hash64 (a ^ hash64 (b ^ hash64 (c))) >> 40) / 16777216.0f;
}

struct Rng
{
    explicit Rng (uint64_t seed) : state (hash64 (seed)) {}
    float next()                      { state += 0x9E3779B97F4A7C15ull; return (float) (hash64 (state) >> 40) / 16777216.0f; }
    float range (float lo, float hi)  { return lo + (hi - lo) * next(); }
    int   integer (int n)             { return std::min (n - 1, (int) (next() * (float) n)); }
    bool  chance (float p)            { return next() < p; }
    uint64_t state;
};
} // namespace fs
