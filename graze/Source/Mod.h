// Verbindet MILKSHAKE mit GRAZE. Getaktet auf 64tel, damit jeder Schritt den Wert genau an seiner Stelle bekommt.
#pragma once
#include "Engine.h"
#include "milkshake.h"

namespace graze {
constexpr int kOwnTargets = kLanes + 4, kTargets = kOwnTargets + 2, kTicksPerQuarter = 16;
inline const char* const kTargetNames[kTargets] = { "KICK", "SNARE", "LO TOM", "MID TOM", "HI TOM", "RIM", "CLAP", "CL HAT", "OP HAT", "CRASH", "RIDE", "CHAOS", "SWING", "COW X", "COW Y", "NEXT RATE", "NEXT DEPTH" };
inline const char* const kTargetShort[kTargets] = { "KICK", "SNARE", "LO TM", "MD TM", "HI TM", "RIM", "CLAP", "CL HT", "OP HT", "CRASH", "RIDE", "CHAOS", "SWING", "COW X", "COW Y", "RATE", "DEPTH" };
constexpr int kChaos = kLanes, kSwing = kLanes + 1, kCowX = kLanes + 2, kCowY = kLanes + 3;

inline void addOffsets (Settings& s, const float* o)
{
    for (int i = 0; i < kLanes; ++i) s.density[i] = clamp01 (s.density[i] + o[i]);
    s.chaos = clamp01 (s.chaos + o[kChaos]); s.swing = clamp01 (s.swing + o[kSwing]); s.x = clamp01 (s.x + o[kCowX]); s.y = clamp01 (s.y + o[kCowY]);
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
