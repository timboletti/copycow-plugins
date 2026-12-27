// Randomizer: works on plain parameter states, so every result is an ordinary, editable sound.
#pragma once
#include "ParamDefs.h"
#include <array>
#include <random>

namespace zap
{
enum class RandomStyle { Full, Subtle, Extreme, Character };
enum class Character { Kick, Tom, Electro, Laser, SciFi, Metallic, Industrial, Experimental, NoisePerc, Count };
const char* characterName (Character);

struct Locks
{
    std::array<bool, kNumParams> param {};
    std::array<std::array<bool, (size_t) Group::NumGroups>, 2> group {}; // per channel
    bool isLocked (int index) const
    {
        const int c = channelOf (index);
        return param[(size_t) index] || (c >= 0 && group[(size_t) c][(size_t) defOf (index).group]);
    }
};

struct RandomRequest
{
    RandomStyle style = RandomStyle::Full;
    Character character = Character::Kick;
    bool channel[2] = { true, true };
    float amount = 1.0f; // 0..1
};

class Randomizer
{
public:
    explicit Randomizer (uint32_t seed = std::random_device{}()) : rng (seed) {}
    // Returns a new state. Locked and non-eligible parameters are left untouched.
    State generate (const State& base, const RandomRequest&, const Locks&);
    // Loudest 20 ms of the first 0.6 s (linear RMS) of one channel; used to reject silent results.
    static float loudness (const State&, int channel);
private:
    void rollChannel (State& target, const State& base, int ch, const RandomRequest&);
    void rollCharacter (State&, int ch, Character);
    float uni (float a, float b) { return std::uniform_real_distribution<float> (a, b) (rng); }
    bool chance (float p) { return uni (0, 1) < p; }
    int pick (std::initializer_list<float> weights) { return std::discrete_distribution<int> (weights.begin(), weights.end()) (rng); }
    float edge (float lo, float hi) { const float x = uni (0, 1); return lo + (hi - lo) * (0.5f - 0.5f * std::cos (3.14159265f * x)); } // favours both ends
    std::mt19937 rng;
};
}
