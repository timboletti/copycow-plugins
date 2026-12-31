// Verbindet MILK-SHAKE mit GRAZE. Getaktet auf 64tel, damit jeder Schritt den Wert genau an seiner Stelle bekommt.
#pragma once
#include "Engine.h"
#include "milkshake.h"

namespace graze {
// Eigene Ziele. Die ersten 15 stehen wie in GRAZE 2.3, CHAOS hat keinen Regler mehr und bleibt nur fuer alte Projekte
enum Target { kChaos = kLanes, kSwing, kCowX, kCowY, kTipsy, kStoned, kSpaced, kStepsMod, kRangeMod, kSpeedMod, kLevels, kSway = kLevels + kLanes, kLeap, kOwnTargets };
constexpr int kTargets = kOwnTargets + 2 * milkshake::kMods, kTicksPerQuarter = 16;   // dann MOD1 bis MOD8 RATE, dann MOD1 bis MOD8 DEPTH
static_assert (kOwnTargets == milkshake::kMaxOwn);
inline const char* const kTargetNames[kTargets] = { "KICK", "SNARE", "LO TOM", "MID TOM", "HI TOM", "RIM", "CLAP", "CL HAT", "OP HAT", "CRASH", "RIDE", "CHAOS", "SWING", "COW X", "COW Y", "DRUNK", "STONED", "SPACED OUT", "STEPS", "RANGE", "SPEED",
    "KICK LVL", "SNARE LVL", "LO TOM LVL", "MID TOM LVL", "HI TOM LVL", "RIM LVL", "CLAP LVL", "CL HAT LVL", "OP HAT LVL", "CRASH LVL", "RIDE LVL", "SWAY", "LEAP",
    "MOD1 RATE", "MOD2 RATE", "MOD3 RATE", "MOD4 RATE", "MOD5 RATE", "MOD6 RATE", "MOD7 RATE", "MOD8 RATE", "MOD1 DEPTH", "MOD2 DEPTH", "MOD3 DEPTH", "MOD4 DEPTH", "MOD5 DEPTH", "MOD6 DEPTH", "MOD7 DEPTH", "MOD8 DEPTH" };

inline void addOffsets (Settings& s, const float* o)
{
    for (int i = 0; i < kLanes; ++i) { s.density[i] = clamp01 (s.density[i] + o[i]); s.level[i] = clamp01 (s.level[i] + o[kLevels + i]); }
    s.chaos = clamp01 (s.chaos + o[kChaos]); s.swing = clamp01 (s.swing + o[kSwing]); s.x = clamp01 (s.x + o[kCowX]); s.y = clamp01 (s.y + o[kCowY]);
    s.tipsy = clamp01 (s.tipsy + o[kTipsy]); s.stoned = clamp01 (s.stoned + o[kStoned]); s.spaced = clamp01 (s.spaced + o[kSpaced]); s.sway = clamp01 (s.sway + o[kSway]); s.leap = clamp01 (s.leap + o[kLeap]); s.range = clamp01 (s.range + o[kRangeMod]); s.speed = clamp01 (s.speed + o[kSpeedMod]);
    s.steps = std::min (16, std::max (5, s.steps + roundInt (o[kStepsMod] * 11)));
}
inline bool movesSteps (const milkshake::Settings& m) { for (auto& q : m.slot) if (std::abs (milkshake::amount (q, kStepsMod)) > 0.004f) return true; return false; }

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
