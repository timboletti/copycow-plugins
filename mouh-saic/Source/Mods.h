#pragma once
#include "Params.h"
#include "dsp/milkshake.h"

// MILK-SHAKE targets. The order is part of saved automation: only ever add behind a new parameter, never here.
enum Target { tDensity, tSize, tTime, tShape, tPitch, tFeedback, tReverb, tFreak, tMoo, tMix, kOwnTargets, tNextRate = kOwnTargets, tNextDepth, kTargets };
using milkshake::kMods;
constexpr int kTargetPid[kOwnTargets] = { pDensity, pSize, pTime, pShape, pPitch, pFeedback, pReverb, pFreak, pMoo, pMix };
inline const char* const kTargetName[kTargets] = { "DENSITY", "SIZE", "TIME", "SHAPE", "PITCH", "FEEDBACK", "REVERB", "FREAK", "MOO", "MIX", "NEXT RATE", "NEXT DEPTH" };
enum ModPart { mShape, mRate, mDepth, mTarget, mSync, kModParts };
// One flat list per modulator: the five parts, then the table fields, then ON (added in 1.5, so it comes last everywhere).
constexpr int mOn = kModParts + kTargets, kPerMod = mOn + 1;
juce::String modId (int mod, int part);
juce::StringArray modTargetNames(); juce::StringArray modShapeNames();
float modDefault (int mod, int part);
void addModParameters (juce::AudioProcessorValueTreeState::ParameterLayout&);
inline juce::String modAmount (float a) { const int v = juce::roundToInt (a * 100); return (v > 0 ? "+" : "") + juce::String (v) + "%"; }
