#include "PresetManager.h"
#include "PluginProcessor.h"
#include <PresetData.h>

PresetManager::PresetManager (FilterFarmProcessor& p) : processor (p) { refresh(); }

juce::File PresetManager::userFolder()
{
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/COPYCOW/FILTER-FARM");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("COPYCOW/FILTER-FARM");
   #endif
}

void PresetManager::refresh()
{
    // The embedded presets never change, so their names are read once for all instances.
    static const auto embedded = []
    {
        std::vector<Entry> all;
        for (int i = 0; i < PresetData::namedResourceListSize; ++i)
        {
            int size = 0;
            const char* res = PresetData::namedResourceList[i];
            const char* data = PresetData::getNamedResource (res, size);
            juce::XmlDocument doc (juce::String::fromUTF8 (data, size));
            if (const auto xml = doc.getDocumentElement (true))                     // outer element only
                if (xml->hasTagName ("FILTERFARM"))
                    all.push_back ({ xml->getStringAttribute ("name"), xml->getStringAttribute ("category"), true, res, {} });
        }
        std::sort (all.begin(), all.end(), [] (const Entry& a, const Entry& b)
                   { return a.category != b.category ? a.category < b.category : a.name < b.name; });
        return all;
    }();
    list = embedded;

    auto files = userFolder().findChildFiles (juce::File::findFiles, false, "*.filterfarm");
    files.sort();
    for (const auto& f : files) list.push_back ({ f.getFileNameWithoutExtension(), "User", false, {}, f });
}

bool PresetManager::load (int index)
{
    if (index < 0 || index >= (int) list.size()) return false;
    const auto e = list[(size_t) index];
    if (! e.factory) return loadFile (e.file);

    int size = 0;
    const char* data = PresetData::getNamedResource (e.resource.toRawUTF8(), size);
    const auto xml = juce::parseXML (juce::String::fromUTF8 (data, size));
    if (xml == nullptr) return false;
    processor.pushUndo();
    if (! processor.fromXml (*xml, true)) return false;
    setCurrentName (e.name);
    processor.patternChanged();
    return true;
}

bool PresetManager::loadFile (const juce::File& f)
{
    const auto xml = juce::parseXML (f);
    if (xml == nullptr || ! xml->hasTagName ("FILTERFARM")) return false;
    processor.pushUndo();
    if (! processor.fromXml (*xml, true)) return false;
    setCurrentName (f.getFileNameWithoutExtension());
    processor.patternChanged();
    return true;
}

bool PresetManager::save (const juce::File& f)
{
    const auto file = f.withFileExtension ("filterfarm");
    if (! file.getParentDirectory().createDirectory()) return false;
    auto xml = processor.toXml (true);
    xml->setAttribute ("name", file.getFileNameWithoutExtension());
    xml->setAttribute ("category", "User");
    if (! xml->writeTo (file)) return false;
    setCurrentName (file.getFileNameWithoutExtension());
    refresh();
    return true;
}

int PresetManager::currentIndex() const
{
    const auto n = currentName();
    for (size_t i = 0; i < list.size(); ++i) if (list[i].name == n) return (int) i;
    return -1;
}
