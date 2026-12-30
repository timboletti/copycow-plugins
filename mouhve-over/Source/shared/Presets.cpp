#include "Presets.h"

namespace ducks
{
namespace
{
    juce::File& folderOverride() { static juce::File f; return f; }
    constexpr auto bypassId = "bypass";
}

PresetManager::PresetManager (juce::AudioProcessorValueTreeState& s, juce::String name, juce::String formerName, std::vector<Factory> f)
    : state (s), product (std::move (name)), former (std::move (formerName)), factory (std::move (f))
{
   #if JUCE_MAC
    if (folderOverride() == juce::File())
        adoptFormerPresets (juce::File::getSpecialLocation (juce::File::userHomeDirectory)
                                .getChildFile ("Library/Audio/Presets/Timboletti").getChildFile (former));
   #endif
}

juce::File PresetManager::userFolder() const
{
    if (folderOverride() != juce::File()) return folderOverride();
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory)
        .getChildFile ("Library/Audio/Presets/COPYCOW").getChildFile (product);
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
        .getChildFile ("COPYCOW").getChildFile (product);
   #endif
}
void PresetManager::setFolderForTests (const juce::File& f) { folderOverride() = f; }

// "SPACE DUCK" -> ".spaceduck"
static juce::String extensionFor (const juce::String& product) { return "." + product.toLowerCase().removeCharacters (" "); }

int PresetManager::adoptFormerPresets (const juce::File& folder) const
{
    int copied = 0;
    for (auto& f : folder.findChildFiles (juce::File::findFiles, false, "*" + extensionFor (former)))
    {
        const auto target = userFolder().getChildFile (f.getFileNameWithoutExtension() + extensionFor (product));
        if (! target.exists() && userFolder().createDirectory() && f.copyFileTo (target)) ++copied;
    }
    return copied;
}

juce::StringArray PresetManager::factoryNames() const
{
    juce::StringArray a;
    for (auto& f : factory) a.add (f.name);
    return a;
}

juce::StringArray PresetManager::userNames() const
{
    juce::StringArray a;
    for (auto& f : userFolder().findChildFiles (juce::File::findFiles, false, "*" + extensionFor (product)))
        a.add (f.getFileNameWithoutExtension());
    a.sortNatural();
    return a;
}

juce::String PresetManager::currentName() const { return state.state.getProperty ("presetName", "Default"); }
void PresetManager::setCurrentName (const juce::String& n) { state.state.setProperty ("presetName", n, nullptr); if (onNameChange) onNameChange(); }

void PresetManager::apply (const Values& values, const juce::String& extra)
{
    if (setExtra) setExtra (extra);
    for (auto* base : state.processor.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (base);
        if (p == nullptr || p->paramID == bypassId) continue;     // Bypass gehört nicht zum Preset
        const auto it = values.find (p->paramID);
        const auto target = it != values.end() ? p->convertTo0to1 (it->second) : p->getDefaultValue();
        if (juce::approximatelyEqual (target, p->getValue())) continue;
        p->beginChangeGesture();
        p->setValueNotifyingHost (target);
        p->endChangeGesture();
    }
}

void PresetManager::applyValues (const Values& v, const juce::String& extra, const juce::String& name)
{
    apply (v, extra);
    setCurrentName (name);
}

void PresetManager::loadFactory (int index)
{
    if (! juce::isPositiveAndBelow (index, (int) factory.size())) return;
    const auto& f = factory[(size_t) index];
    apply (f.values, f.extra);
    setCurrentName (f.name);
}

bool PresetManager::loadUser (const juce::String& name)
{
    const auto xml = juce::parseXML (userFolder().getChildFile (name + extensionFor (product)));
    if (xml == nullptr || ! xml->getTagName().endsWith ("DuckPreset")) return false;
    Values v;
    for (auto* e : xml->getChildWithTagNameIterator ("Param"))
    {
        const auto x = (float) e->getDoubleAttribute ("value");
        if (std::isfinite (x)) v[e->getStringAttribute ("id")] = x;
    }
    apply (v, xml->getStringAttribute ("extra"));
    setCurrentName (name);
    return true;
}

bool PresetManager::saveUser (const juce::String& rawName)
{
    const auto name = juce::File::createLegalFileName (rawName.trim());
    if (name.isEmpty() || ! userFolder().createDirectory()) return false;
    juce::XmlElement xml ("DuckPreset");
    xml.setAttribute ("version", 2);
    if (getExtra) xml.setAttribute ("extra", getExtra());
    for (auto* base : state.processor.getParameters())
        if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (base); p != nullptr && p->paramID != bypassId)
        {
            auto* e = xml.createNewChildElement ("Param");
            e->setAttribute ("id", p->paramID);
            e->setAttribute ("value", (double) p->convertFrom0to1 (p->getValue()));
        }
    if (! xml.writeTo (userFolder().getChildFile (name + extensionFor (product)))) return false;
    setCurrentName (name);
    return true;
}

void PresetManager::step (int direction)
{
    const auto f = factoryNames();
    auto all = f;
    all.addArray (userNames());
    auto i = all.indexOf (currentName());
    i = i < 0 ? 0 : (i + direction + all.size()) % all.size();
    if (i < f.size()) loadFactory (i);
    else              loadUser (all[i]);
}
}
