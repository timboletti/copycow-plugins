#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

class FilterFarmProcessor;

/** Factory presets (embedded in the plugin) and user presets (files on disk). Message thread only. */
class PresetManager
{
public:
    explicit PresetManager (FilterFarmProcessor&);

    struct Entry { juce::String name, category; bool factory = true; juce::String resource; juce::File file; };

    const std::vector<Entry>& entries() const { return list; }
    void refresh();
    bool load (int index);
    bool loadFile (const juce::File&);
    bool save (const juce::File&);
    int  currentIndex() const;
    juce::String currentName() const { const juce::ScopedLock sl (lock); return current; }
    void setCurrentName (const juce::String& n) { const juce::ScopedLock sl (lock); current = n; }
    static juce::File userFolder();

private:
    FilterFarmProcessor& processor;
    std::vector<Entry> list;
    juce::String current;
    juce::CriticalSection lock;   // hosts may save state from another thread; never taken in processBlock
};
