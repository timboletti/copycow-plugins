#pragma once
#include "Presets.h"

namespace ducks
{
/** Liest Preset-Listen: "# Kategorie", darunter je Zeile "Name;Werte". read bekommt ein Preset und seine Werte als Wörter. */
inline std::vector<PresetManager::Factory> readPresetText (const char* text, std::function<void (PresetManager::Factory&, const juce::StringArray&)> read)
{
    std::vector<PresetManager::Factory> list;
    juce::String category;
    for (auto& raw : juce::StringArray::fromLines (text))
    {
        const auto line = raw.trim();
        if (line.startsWith ("#")) { category = line.substring (1).trim(); continue; }
        if (line.isEmpty()) continue;
        PresetManager::Factory f;
        f.name = line.upToFirstOccurrenceOf (";", false, false).trim();
        f.category = category;
        read (f, juce::StringArray::fromTokens (line.fromFirstOccurrenceOf (";", false, false), " ", ""));
        list.push_back (std::move (f));
    }
    return list;
}
}
