// Randomizer: works on plain parameter states, so every result is an ordinary, editable sound.
#pragma once
#include "ParamDefs.h"
#include <random>

namespace zap
{
enum class Sound { Any, Kick, Tom, Electro, Laser, SciFi, Metallic, Industrial, Experimental, NoisePerc, Count };
const char* soundName (Sound);
enum Keep { kKeepTune, kKeepDecay, kKeepTone, kKeepMove, kKeeps }; // TONE: oscillators, mixer and filter. MOVE: SWEEP, LFO and S/H
int keepGroupOf (int channelParam); // -1: RANDOM never touches it

struct RandomRequest
{
    Sound sound = Sound::Any;
    bool channel[2] = { true, true };
    float amount = 0.8f; // 0..1. Up to 0.8: how far away from the current sound. Above: more and more rolls without musical rules
    bool keep[kKeeps] = {};
};

class Randomizer
{
public:
    explicit Randomizer (uint32_t seed = std::random_device{}()) : rng (seed) {}
    // Returns a new state. Everything that is kept or not eligible stays untouched.
    State generate (const State& base, const RandomRequest&);
    // Loudest 20 ms of the first 0.6 s (linear RMS) of one channel; used to reject silent results.
    static float loudness (const State&, int channel);
private:
    void rollMusical (State&, int ch);
    void rollWild (State&, int ch);
    void rollSound (State&, int ch, Sound);
    float uni (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); }
    bool chance (float p) { return uni (0, 1) < p; }
    int pick (std::initializer_list<float> weights) { return std::discrete_distribution<int> (weights.begin(), weights.end()) (rng); }
    float edge (float lo, float hi) { const float x = uni (0, 1); return lo + (hi - lo) * (0.5f - 0.5f * std::cos (3.14159265f * x)); } // favours both ends
    std::mt19937 rng;
};
}
