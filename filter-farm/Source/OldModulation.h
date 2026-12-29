#pragma once
#include <juce_core/juce_core.h>
#include "Core/ModTargets.h"

/*  Up to version 1.2 the device had its own LFO and envelope follower. MILKSHAKE replaced them.
    This converts their saved settings into MILKSHAKE modulators when an older project or preset is loaded.

    Differences that remain: S&H rolls other random values, the follower's attack is always 5 ms. */
namespace fs
{
inline void importOldModulation (const juce::XmlElement& params, milkshake::Settings& mods)
{
    using namespace milkshake;
    const auto get = [&params] (const char* id, double fallback) { const double v = params.getDoubleAttribute (id, fallback); return std::isfinite (v) ? v : fallback; };
    const auto unit = [] (double v) { return (float) juce::jlimit (-1.0, 1.0, v); };
    const auto freeSlot = [&mods]() -> Slot* { for (auto& s : mods.slot) if (! isActive (s)) return &s; return nullptr; };
    /** Writes up to four amounts into a slot: the strongest becomes the main target. */
    const auto fill = [] (Slot& s, const float (&a)[4])
    {
        static constexpr int targets[] = { mtCutoff, mtResonance, mtDrive, mtMorph };
        int main = 0;
        for (int i = 1; i < 4; ++i) if (std::abs (a[i]) > std::abs (a[main])) main = i;
        for (auto& e : s.extra) e = 0.0f;
        for (int i = 0; i < 4; ++i) s.extra[targets[i]] = i == main ? 0.0f : a[i];
        s.target = targets[main]; s.depth = a[main];
    };
    const auto any = [] (const float (&a)[4]) { for (float v : a) if (std::abs (v) > 0.004f) return true; return false; };
    const auto freeRate = [] (double hz) { return (float) juce::jlimit (0.0, 1.0, std::log (hz / 0.02) / std::log (2000.0)); };

    // LFO. Morph used to move twice as far, so more than 50 % needs a second modulator.
    const double morph = get ("lfoMorph", 0) * 0.02;
    float lfo[4] = { unit (get ("lfoCutoff", 0) * 0.01), unit (get ("lfoRes", 0) * 0.01), unit (get ("lfoDrive", 0) * 0.01), unit (morph) };
    float rest[4] = { 0, 0, 0, unit (morph - (double) lfo[3]) };
    for (auto* a : { &lfo, &rest })
        if (any (*a))
            if (auto* s = freeSlot())
            {
                static constexpr int shapes[] = { Sine, Triangle, SawDown, Square, Random };
                static constexpr int notes[] = { 0, 1, 2, 3, 5, 8, 11, 13, 10, 12, 6, 9 };      // old divisions in MILKSHAKE's list
                s->shape = shapes[juce::jlimit (0, 4, juce::roundToInt (get ("lfoShape", 0)))];
                s->sync = get ("lfoSync", 1) > 0.5;
                s->rate = s->sync ? rateFromV1 ((float) notes[juce::jlimit (0, 11, juce::roundToInt (get ("lfoDiv", 2)))] / 15.0f) : freeRate (juce::jmax (0.02, get ("lfoRate", 0.5)));
                fill (*s, *a);
            }

    // Envelope follower. FOLLOW falls by 95 % in one period, which is three time constants.
    float env[4] = { unit (get ("envCutoff", 0) * 0.005), unit (get ("envRes", 0) * 0.005), unit (get ("envDrive", 0) * 0.005), unit (get ("envMorph", 0) * 0.01) };
    if (any (env))
        if (auto* s = freeSlot())
        {
            s->shape = Follow; s->sync = false;
            s->rate = freeRate (1000.0 / (3.0 * juce::jmax (5.0, get ("envRelease", 120.0))));
            fill (*s, env);
        }
}
} // namespace fs
