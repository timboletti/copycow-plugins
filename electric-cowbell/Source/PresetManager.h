#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include "FactoryPresets.h"

struct PresetInfo
{
    juce::String name, category;
    int factoryIndex = -1;   // >= 0: built in
    juce::File file;         // user preset, or the user's changed version of a factory preset
    bool isUser() const { return factoryIndex < 0; }
    bool isChangedFactory() const { return factoryIndex >= 0 && file != juce::File(); }
};

class PresetManager
{
public:
    PresetManager();
    void refresh();
    const std::vector<PresetInfo>& all() const { return list; }
    juce::StringArray categories() const;
    int indexOf (const juce::String& name, bool factory) const;

    static void adoptMilkshake1 (juce::XmlElement&, bool project); // MILK-SHAKE settings from before 2.6
    bool load (const PresetInfo&, zap::State&, float* trim = nullptr) const;                       // sound parameters only
    bool save (const juce::String& name, const juce::String& category, const zap::State&, bool overFactory, float trim = 1);
    bool rename (const PresetInfo&, const juce::String& newName);
    bool remove (const PresetInfo&);          // user presets; goes to the Trash
    int restoreFactory();                     // drops every changed version of a factory preset

    static juce::File folder();               // can be redirected with the ZAPSTOCK_PRESETS environment variable (tests)
    static juce::Array<juce::File> orphans(); // changed factory presets whose original is gone
    static bool adoptOldFolder (const juce::File& oldFolder, const juce::File& newFolder); // the plugin used to be called ZAPSTOCK
private:
    static juce::String safeName (const juce::String&);
    std::vector<PresetInfo> list;
};
