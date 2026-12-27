#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "dsp/Engine.h"

enum Pid { pDensity, pSize, pShape, pTime, pPitch,
           pRSize, pRShape, pRTime, pRPitch, pMode, pSeed, pRate, pSense, pScale, pFreeze,
           pFreak, pFlip, pHop, pHiccup, pGlide, pWander, pMoo,
           pFeedback, pReverb, pQuality, pMix, pOutput, kNumParams };
enum class Kind { Percent, Bipolar, Semitones, Decibel, Choice, Bool };
enum Group { gGrain, gPlace, gPitch, gRandom, gFreak, gSpace, gQuality, kNumGroups, gNone = -1 };

struct Def { const char *id, *name, *label; Kind kind; float lo, hi, def; int group; const char* tip; juce::StringArray choices; };
const Def& defOf (int);
constexpr double kRateBeats[] = { 4, 2, 1, 2.0 / 3, 0.75, 0.5, 1.0 / 3, 0.25, 1.0 / 6, 0.125 };
juce::String formatValue (int pid, float value);
float parseValue (int pid, const juce::String&);
juce::AudioProcessorValueTreeState::ParameterLayout makeLayout();

struct FactoryPreset { const char *category, *name, *values; };      // values: id=value, spaces inside a name written as _
const std::vector<FactoryPreset>& factoryPresets();
