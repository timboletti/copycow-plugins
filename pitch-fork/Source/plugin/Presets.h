#pragma once
#include "Parameters.h"

namespace pitchfork
{
juce::String curveToString (const Curve&);
Curve curveFromString (const juce::String&);

struct FactoryPreset
{
    juce::String name, curve;                                // Kurve: "x y tension step; ..."
    std::vector<std::pair<juce::String, float>> values;      // Abweichungen vom Standardwert, in Klartexteinheiten
    juce::String category {};
};
const std::vector<FactoryPreset>& factoryPresets();
/** Reihenfolge nach Kategorie, fuer Menue und Weiterblaettern. */
const std::vector<int>& factoryPresetOrder();

/** Quality, Output Gain, Bypass und Seed Lock gehoeren zum Projekt, nicht zum Preset. */
bool isPresetParameter (const juce::String& paramID);
juce::File writableFolder (const juce::File& preferred, const juce::File& fallback);
juce::File userPresetFolder();
inline constexpr const char* presetExtension = ".pitchfork";
} // namespace pitchfork
