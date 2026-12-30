#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

namespace ducks
{
/** Aussehen (1 = Metall, 2 = Holz, 3 = Kuhfell) und Fenstergröße in Prozent.
    Beides steht im Projekt, ist aber weder Parameter noch Teil der Presets.
    Fehlt der Look oder ist er unbekannt, gilt 1. Neue Instanzen starten mit dem zuletzt gewählten Look. */
namespace appearance
{
    inline const juce::Identifier look { "look" }, size { "windowSize" }, motion { "motion" };
    inline constexpr int numLooks = 3;
    inline const juce::StringArray names { "Metal", "Wood", "Cowhide" };
    inline constexpr int standardSize = 90;       // so öffnen alle COPYCOW-Plugins, siehe DESIGN.md
    inline constexpr int sizes[] { 50, 60, 70, 80, 90, 100, 115, 130, 150 };

    inline juce::File& fileOverride() { static juce::File f; return f; }     // für Tests
    inline juce::File memory (const juce::String& plugin)
    {
        if (fileOverride() != juce::File()) return fileOverride();
       #if JUCE_MAC
        return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
            .getChildFile ("Library/Application Support/COPYCOW").getChildFile (plugin + " look.txt");
       #else
        return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
            .getChildFile ("COPYCOW").getChildFile (plugin + " look.txt");
       #endif
    }
    inline juce::File motionMemory (const juce::String& plugin) { const auto f = memory (plugin); return f.getSiblingFile (f.getFileNameWithoutExtension() + " anim.txt"); }
    inline void chooseMotion (juce::ValueTree s, const juce::String& plugin, bool on)
    {
        s.setProperty (motion, on, nullptr);
        const auto f = motionMemory (plugin);
        if (f.getParentDirectory().createDirectory()) f.replaceWithText (on ? "on" : "off");
    }
    inline int valid (int n) { return n >= 1 && n <= numLooks ? n : 1; }
    inline int getLook (const juce::ValueTree& s)
    {
        if (s.hasProperty (look)) return valid ((int) s.getProperty (look));
        return s.getProperty ("housing").toString() == "wood" ? 2 : 1;       // Versionen 0.5 und 0.4 vom 26.12.2026
    }
    inline void startWithLastLook (juce::ValueTree s, const juce::String& plugin)
    {
        s.setProperty (look, valid (memory (plugin).loadFileAsString().getIntValue()), nullptr);
        s.setProperty (motion, motionMemory (plugin).loadFileAsString().trim() != "off", nullptr);
    }
    inline void chooseLook (juce::ValueTree s, const juce::String& plugin, int n)
    {
        s.setProperty (look, valid (n), nullptr);
        const auto f = memory (plugin);
        if (f.getParentDirectory().createDirectory()) f.replaceWithText (juce::String (valid (n)));
    }
    inline int getSize (const juce::ValueTree& s) { return juce::jlimit (50, 150, (int) s.getProperty (size, standardSize)); }
}
}
