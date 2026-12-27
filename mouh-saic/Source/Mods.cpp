#include "Mods.h"
juce::String modId (int m, int part)
{
    static const char* const p[kModParts] = { "Shape", "Rate", "Depth", "Target", "Sync" }; static const char* const t[kTargets] = { "Density", "Size", "Time", "Shape", "Pitch", "Feedback", "Reverb", "Freak", "Moo", "Mix", "NextRate", "NextDepth" };
    if (part == mOn) return "mod" + juce::String (m + 1) + "On";
    return "mod" + juce::String (m + 1) + (part < kModParts ? juce::String (p[part]) : "To" + juce::String (t[part - kModParts]));
}
juce::StringArray modTargetNames() { return juce::StringArray (kTargetName, kTargets); }
juce::StringArray modShapeNames() { return juce::StringArray (milkshake::kShapeNames, milkshake::kNumShapes); }
float modDefault (int m, int part)
{
    using namespace milkshake;
    static const int shape[kMods] = { Sine, Wander, Hit, Random, Wander, Sine, Hit, Dice }, rate[kMods] = { 3, 2, 8, 8, 1, 5, 11, 8 }, target[kMods] = { tSize, tTime, tShape, tPitch, tDensity, tReverb, tFreak, tMoo };
    switch (part) { case mShape: return (float) shape[m]; case mRate: return (float) rate[m] / 15.0f; case mTarget: return (float) target[m]; case mSync: case mOn: return 1; default: return 0; }
}
void addModParameters (juce::AudioProcessorValueTreeState::ParameterLayout& l)
{
    static const char* const part[kModParts] = { "Shape", "Rate", "Depth", "Target", "Sync" };
    const auto percent = juce::AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return modAmount (v); }).withValueFromStringFunction ([] (const juce::String& s) { return juce::jlimit (-1.0f, 1.0f, s.retainCharacters ("0123456789.-").getFloatValue() / 100); });
    for (int m = 0; m < kMods; ++m) for (int p = 0; p < mOn; ++p)
    {
        const juce::ParameterID id (modId (m, p), 2); const float d = modDefault (m, p);
        const juce::String name = "Mod " + juce::String (m + 1) + " " + (p < kModParts ? juce::String (part[p]) : "to " + juce::String (kTargetName[p - kModParts]).toLowerCase());
        if (p == mShape) l.add (std::make_unique<juce::AudioParameterChoice> (id, name, modShapeNames(), (int) d));
        else if (p == mTarget) l.add (std::make_unique<juce::AudioParameterChoice> (id, name, modTargetNames(), (int) d));
        else if (p == mSync) l.add (std::make_unique<juce::AudioParameterBool> (id, name, d > 0.5f));
        else if (p == mRate) l.add (std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (0, 1), d));
        else l.add (std::make_unique<juce::AudioParameterFloat> (id, name, juce::NormalisableRange<float> (-1, 1), d, percent));
    }
    for (int m = 0; m < kMods; ++m) l.add (std::make_unique<juce::AudioParameterBool> (juce::ParameterID (modId (m, mOn), 3), "Mod " + juce::String (m + 1) + " on", true));        // new in 1.5: behind everything else
}
