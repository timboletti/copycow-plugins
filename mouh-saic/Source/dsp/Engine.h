#pragma once
#include <atomic>
#include <memory>

// Plugin-side wrapper around the Beads engine (ThirdParty/beads). It runs the engine at
// its native rate for the chosen quality (48, 48, 32 or 24 kHz) and resamples to the host.
namespace moo
{
enum class Quality { Bright, Cold, Sunny, Scorched };       // hi-fi, 12 bit 32 kHz, tape, 8 bit 24 kHz
struct Params
{
    bool freeze = false, delay = false;
    int quality = 0, scale = 0;
    float density = 0.8f, size = 0.7f, shape = 0.6f, time = 0.2f, pitch = 0;      // pitch in semitones
    float rTime = 0, rSize = 0, rShape = 0, rPitch = 0;                            // -1 to 1
    float feedback = 0, reverb = 0;
    float flip = 0, hop = 0, hiccup = 0, glide = 0, wander = 0, moo = 0;           // 0 to 1
};
struct Grain { float position, seconds, semitones, pan; bool reverse, hiccup; };

class Engine
{
public:
    static constexpr int kBins = 320;
    Engine();
    ~Engine();
    void prepare (double hostRate, unsigned seed);
    int latency() const;                                                           // host samples, constant
    // ticks: one flag per sample, or null when the grains run freely. Output is the wet signal.
    void process (const float* inL, const float* inR, const bool* ticks, float* outL, float* outR, int n, const Params&);

    int takeStarts();                                                              // grains begun since the last call

    static double bufferSeconds (int quality);
    static float grainSeconds (float size);                                         // negative: plays backwards
    // interface side
    bool popGrain (Grain&);
    int written() const;                                                            // how many bins have been recorded, so a picture can stick to the sound
    void scope (float* bins) const;                                                 // newest first
    float wanderX() const, wanderY() const;
private:
    struct Impl; std::unique_ptr<Impl> d;
};
}
