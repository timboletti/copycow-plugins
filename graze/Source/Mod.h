// Verbindet MILKSHAKE mit GRAZE. Getaktet auf 64tel, damit jeder Schritt den Wert genau an seiner Stelle bekommt.
#pragma once
#include "Engine.h"
#include "milkshake.h"

namespace graze {
constexpr int kOwnTargets = 9, kTargets = kOwnTargets + 2, kTicksPerQuarter = 16;
inline const char* const kTargetNames[kTargets] = { "KICK", "SNARE", "HATS", "PERC", "BELL", "CHAOS", "SWING", "COW X", "COW Y", "NEXT RATE", "NEXT DEPTH" };

inline void addOffsets (Settings& s, const float* o)
{
    for (int i = 0; i < kLanes; ++i) s.density[i] = clamp01 (s.density[i] + o[i]);
    s.chaos = clamp01 (s.chaos + o[5]); s.swing = clamp01 (s.swing + o[6]); s.x = clamp01 (s.x + o[7]); s.y = clamp01 (s.y + o[8]);
}

struct Modulator
{
    milkshake::Engine engine;
    float level = 0, offsets[kOwnTargets] {};
    void prepare() { engine.prepare (kOwnTargets, -1); level = 0; for (auto& o : offsets) o = 0; }

    // tick = Position in 64teln ab Songanfang
    void run (int64_t tick, bool playing, double bpm, const milkshake::Settings& m)
    {
        engine.process (60.0 / bpm / kTicksPerQuarter, m, { playing, (double) tick / kTicksPerQuarter + 1.0e-9, bpm }, level);
        level = 0;
        for (int i = 0; i < kOwnTargets; ++i) offsets[i] = engine.offset (i);
    }
    void played (int lane, float velocity) { level = std::max (level, velocity); if (lane == 0) engine.hit(); }   // Hit = jeder Kick
};
} // namespace graze
