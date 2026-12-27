// ZAPSTOCK - parameter table. Single source of truth for DSP, host, GUI, randomizer and presets.
// Framework-free on purpose, so the engine and its tests build without JUCE.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

namespace zap
{
enum class Kind { Float, Choice, Bool, Int };
enum class Group { Osc, Tune, Env, Filter, Sweep, Lfo, SampleHold, Analog, Mix, Setup, Mod, NumGroups };
inline const char* groupName (Group g)
{
    static const char* n[] = { "Oscillator", "Tuning", "Envelope", "Width / Filter", "Pitch Sweep", "LFO", "Sample & Hold", "Analog", "Mixer", "Setup", "MILK-SHAKE" };
    return n[(int) g];
}

// How a value is shown (and, for panel faders 0..10, what it means physically).
enum class Fmt { Panel, TuneHz, DecayTime, SweepTime, SweepRange, LfoHz, LfoDepth, OutDb, Percent, BiPercent, Semi, Ms, Hz, Oct, BiOct, Db, Note, Plain, Text };

// ---- physical laws of the panel faders, x = 0..1 -------------------------------------------
inline double tuneHz     (double x) { return 30.0 * std::exp2 (6.0 * x); }                       // 30 Hz .. 1.92 kHz
inline double decayBase  (double x) { return 0.012 * std::pow (2.5 / 0.012, x); }                // to -40 dB, at TUNE = 0
inline double decaySec   (double x, double tune) { return decayBase (x) * std::exp2 (-tune); }   // 6 ms .. 2.5 s over all tunings
inline double sweepSec   (double x) { return 4.0 * std::pow (0.006 / 4.0, x); }                  // time to cover 95 % of RANGE
inline double sweepOct   (double x) { return 5.0 * x; }
inline double lfoHz      (double x) { return 0.4 * std::pow (125.0, x); }                        // 0.4 .. 50 Hz
inline double lfoOct     (double x) { return 2.0 * x * x; }                                      // +- octaves
inline double outGain    (double x) { return 1.6 * x * x; }

struct Def
{
    const char* id;
    const char* name;
    const char* label;     // short label on the panel
    Group group;
    Kind kind;
    Fmt fmt;
    float lo, hi, def, mid; // mid: value at the centre of the control (skew); mid = 0 -> linear
    bool ext;               // not in the original instrument; neutral at its default
    bool rnd;               // eligible for the randomizer
    std::vector<const char*> choices;
    const char* tip;
};

// Per-channel parameters
enum P {
    pMode, pTune, pDecay, pWidth, pSwSpeed, pSwRange, pSwDir, pLfoSpeed, pLfoDepth, pLfoWave, pSH, pOutput,
    pSense, pMute, pPedal, pPan,
    xWave1, xWave2, xMix, xDetune, xFM, xPhase, xNoise,
    xAttack, xHold, xCurve, xGate, xRelease, xPAmt, xPTime,
    xFType, xFCut, xFRes, xFDrive, xFEnv,
    xL2Wave, xL2Rate, xL2Depth, xL2Dest, xL2Sync, xSHMode, xSHAmt,
    xDrift, xSat, xClip, xSpread,
    NumP
};
// Global parameters
enum G { gESrc, gMaster, gWidth, gNote1, gNote2, gNoteBoth, gMidiCh, gVel, gBend, gKeys, gVoices, gPlay, NumG };

// MILK-SHAKE: eight modulators. Targets: eight per channel, then the next modulator's rate and depth.
// The order of the targets is part of saved automation: never insert, only append.
constexpr int kMods = 8, kOwnTargets = 16, kTargets = kOwnTargets + 2;
enum M { mShape, mRate, mDepth, mTarget, mSync, mCell, NumM = mCell + kTargets };
constexpr int kModFirst = NumP * 2 + NumG, kModOnFirst = kModFirst + kMods * NumM, kNumParams = kModOnFirst + kMods; // the ON switches came with 2.1: at the very end
constexpr int modParam (int mod, int m) { return kModFirst + mod * NumM + m; }
constexpr int modOnParam (int mod) { return kModOnFirst + mod; }
constexpr int chParam (int ch, int p) { return ch * NumP + p; }
constexpr int glParam (int g) { return 2 * NumP + g; }

const std::vector<Def>& channelDefs();
const std::vector<Def>& globalDefs();
const std::vector<Def>& modDefs();
const char* targetName (int);
int targetFromName (const std::string&); // also knows the names of older versions; -1: unknown
inline const Def& defOf (int index)
{
    return index >= kModFirst ? modDefs()[(size_t) (index - kModFirst)] : index < 2 * NumP ? channelDefs()[(size_t) (index % NumP)] : globalDefs()[(size_t) (index - 2 * NumP)];
}
inline int channelOf (int index) { return index < 2 * NumP ? index / NumP : -1; }
std::string fullId (int index);
std::string fullName (int index);
int indexOfId (const std::string&);

float toNorm (const Def&, float value);
float fromNorm (const Def&, float norm);
std::string formatValue (const Def&, float value);
float parseValue (const Def&, const std::string& text);

struct State // plain (un-normalised) values of every parameter
{
    float v[kNumParams];
    State() { reset(); }
    void neutraliseExtras() { for (int i = 0; i < kNumParams; ++i) if (defOf (i).ext) v[i] = defOf (i).def; } // the bare original circuit
    void reset() { for (int i = 0; i < kNumParams; ++i) v[i] = defOf (i).def; }
    float& ch (int c, int p) { return v[chParam (c, p)]; }
    float ch (int c, int p) const { return v[chParam (c, p)]; }
    float& mod (int m, int k) { return v[modParam (m, k)]; }
    float mod (int m, int k) const { return v[modParam (m, k)]; }
    bool modOn (int m) const { return v[modOnParam (m)] > 0.5f; }
    float& gl (int g) { return v[glParam (g)]; }
    float gl (int g) const { return v[glParam (g)]; }
};
}
