#pragma once
#include <juce_audio_processors/juce_audio_processors.h>
#include <map>

namespace ducks
{
/** Werkspresets im Code, eigene Presets als XML-Dateien. Nur vom Message-Thread benutzen. */
class PresetManager
{
public:
    using Values = std::map<juce::String, float>;
    struct Factory
    {
        juce::String name;
        Values values;                 // Nicht genannte Parameter gehen auf ihren Standardwert
        juce::String extra = {};       // Zusatzdaten, bei TIME DUCK die gezeichnete Kurve
        juce::String category = {};
    };

    PresetManager (juce::AudioProcessorValueTreeState&, juce::String productName, juce::String formerName, std::vector<Factory>);

    // Optional: Daten, die keine Parameter sind
    std::function<juce::String()> getExtra;
    std::function<void()> onNameChange;      // auch wenn ein Preset sonst nichts ändert
    std::function<void (const juce::String&)> setExtra;

    juce::StringArray factoryNames() const;
    const std::vector<Factory>& getFactory() const { return factory; }
    juce::StringArray userNames() const;
    juce::String currentName() const;

    void loadFactory (int index);
    bool loadUser (const juce::String& name);
    bool saveUser (const juce::String& name);
    void step (int direction);
    /** Setzt Werte, die kein gespeichertes Preset sind, unter einem Anzeigenamen. */
    void applyValues (const Values&, const juce::String& extra, const juce::String& name);

    juce::File userFolder() const;
    /** Kopiert Presets, die noch unter dem alten Plugin-Namen liegen. Vorhandene Dateien bleiben unangetastet. */
    int adoptFormerPresets (const juce::File& formerFolder) const;
    static void setFolderForTests (const juce::File&);

private:
    void apply (const Values& plainValues, const juce::String& extra);
    void setCurrentName (const juce::String&);

    juce::AudioProcessorValueTreeState& state;
    const juce::String product, former;
    const std::vector<Factory> factory;
};
}
