#pragma once
#include "ParamDefs.h"
namespace zap
{
struct FactoryPreset { const char* name; const char* category; bool usesExtras; const char* c1; const char* c2; const char* mods; /* MILKSHAKE */ float trim; /* dB at the very end, for the loud ones */ };
const std::vector<FactoryPreset>& factoryPresets();
const std::vector<const char*>& presetCategories();
// Sets every sound parameter; notes, MIDI channel, sensitivity, pedal, mute, master stay as they are.
State makeState (const FactoryPreset&, const State& current);
bool isSoundParam (int index);
}
