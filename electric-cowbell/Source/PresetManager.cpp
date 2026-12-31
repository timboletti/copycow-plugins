#include "PresetManager.h"
#include "dsp/milkshake.h"
using namespace zap;

PresetManager::PresetManager() { const auto f = folder(); adoptOldFolder (f.getSiblingFile ("ZAPSTOCK"), f); refresh(); }
bool PresetManager::adoptOldFolder (const juce::File& from, const juce::File& to)
{
    return from != to && from.isDirectory() && ! to.exists() && from.copyDirectoryTo (to); // copies: the old folder stays
}

juce::File PresetManager::folder()
{
    const auto env = juce::SystemStats::getEnvironmentVariable ("ZAPSTOCK_PRESETS", {});
    if (env.isNotEmpty()) return juce::File (env);
   #if JUCE_MAC
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Library/Audio/Presets/COPYCOW/Electric Cowbell");
   #else
    return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory).getChildFile ("COPYCOW/Electric Cowbell");
   #endif
}
juce::String PresetManager::safeName (const juce::String& n) { return juce::File::createLegalFileName (n.trim()).substring (0, 60).trim(); }

void PresetManager::refresh()
{
    list.clear();
    const auto changed = folder().getChildFile ("Changed Factory");
    const auto& f = factoryPresets();
    for (int i = 0; i < (int) f.size(); ++i)
    {
        PresetInfo p; p.name = f[(size_t) i].name; p.category = f[(size_t) i].category; p.factoryIndex = i;
        const auto alt = changed.getChildFile (safeName (p.name) + ".zapstock");
        if (alt.existsAsFile()) p.file = alt;
        list.push_back (p);
    }
    auto files = folder().findChildFiles (juce::File::findFiles, false, "*.zapstock");
    files.addArray (orphans()); // saved over a factory preset that is no longer part of the bank: now one of the user's own
    files.sort();
    for (auto& file : files)
        if (auto xml = juce::parseXML (file); xml != nullptr && xml->hasTagName ("ZapstockPreset"))
        {
            PresetInfo p; p.name = xml->getStringAttribute ("name", file.getFileNameWithoutExtension());
            p.category = xml->getStringAttribute ("category", "Experimental"); p.file = file;
            list.push_back (p);
        }
}
juce::Array<juce::File> PresetManager::orphans()
{
    auto files = folder().getChildFile ("Changed Factory").findChildFiles (juce::File::findFiles, false, "*.zapstock");
    for (auto& f : factoryPresets()) files.removeFirstMatchingValue (folder().getChildFile ("Changed Factory").getChildFile (safeName (f.name) + ".zapstock"));
    return files;
}
juce::StringArray PresetManager::categories() const
{
    juce::StringArray a;
    for (auto* c : presetCategories()) a.add (c);
    return a;
}
int PresetManager::indexOf (const juce::String& name, bool factory) const
{
    for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].name == name && list[(size_t) i].isUser() != factory) return i;
    return -1;
}
// Up to 2.5 MILK-SHAKE had 16 note values instead of 30, and NEXT RATE and NEXT DEPTH instead of RATE and DEPTH of all eight.
// Projects keep normalised values and the target's name next to its number, presets plain values and the name itself.
void PresetManager::adoptMilkshake1 (juce::XmlElement& x, bool project)
{
    for (int k = 0; k < kMods; ++k)
    {
        const auto id = "mod" + juce::String (k + 1), next = "MOD" + juce::String ((k + 1) % kMods + 1), target = id + (project ? "TargetName" : "Target"); // 8 moved 1
        if (x.hasAttribute (id + "Rate") && x.getDoubleAttribute (id + "Sync", 1.0) > 0.5) x.setAttribute (id + "Rate", milkshake::rateFromV1 ((float) x.getDoubleAttribute (id + "Rate")));
        if (project && ! x.hasAttribute (target) && x.hasAttribute (id + "Target")) { const int t = juce::jlimit (0, 17, juce::roundToInt (x.getDoubleAttribute (id + "Target") * 17)); x.setAttribute (target, t == 16 ? "NEXT RATE" : t == 17 ? "NEXT DEPTH" : targetName (t)); }
        for (auto* w : { "RATE", "DEPTH" })
        {
            if (x.getStringAttribute (target) == juce::String ("NEXT ") + w) x.setAttribute (target, next + " " + w);
            const auto old = id + "ToNext" + (*w == 'R' ? "Rate" : "Depth"); if (x.hasAttribute (old)) { x.setAttribute (id + "To" + next + w, x.getStringAttribute (old)); x.removeAttribute (old); }
        }
    }
}
bool PresetManager::load (const PresetInfo& p, State& s, float* trim) const
{
    if (p.file == juce::File())
    {
        if (p.factoryIndex < 0) return false;
        const auto& f = factoryPresets()[(size_t) p.factoryIndex]; s = makeState (f, s); if (trim != nullptr) *trim = juce::Decibels::decibelsToGain (f.trim);
        return true;
    }
    auto xml = juce::parseXML (p.file);
    if (xml == nullptr || ! xml->hasTagName ("ZapstockPreset")) return false;
    if (xml->getIntAttribute ("version", 1) < 3) adoptMilkshake1 (*xml, false);
    if (trim != nullptr) { const double t = xml->getDoubleAttribute ("trim", 1.0); *trim = std::isfinite (t) ? (float) juce::jlimit (0.05, 1.0, t) : 1.0f; }
    for (int i = 0; i < kNumParams; ++i)
        if (isSoundParam (i))
        {
            const auto& d = defOf (i);
            const auto v = (float) xml->getDoubleAttribute (fullId (i).c_str(), d.def);
            s.v[i] = std::isfinite (v) ? juce::jlimit (d.lo, d.hi, v) : d.def;
        }
    for (int m = 0; m < kMods; ++m) // stored by name
    {
        const int i = modParam (m, mTarget); s.v[i] = defOf (i).def; const auto name = xml->getStringAttribute (fullId (i).c_str());
        if (const int t = targetFromName (name.toStdString()); t >= 0) s.v[i] = (float) t; else if (name.isNotEmpty()) s.mod (m, mDepth) = 0; // the control it moved is gone
    }
    if (xml->getIntAttribute ("version", 1) < 2) for (int c = 0; c < 2; ++c) { auto old = [&] (const char* id, int d) { return juce::roundToInt (xml->getDoubleAttribute (juce::String (c == 0 ? "c1_" : "c2_") + id, d)); }; s.adoptBefore25 (c, old ("sweep_dir", 1), old ("lfo_wave", 1), old ("osc1_wave", 0), old ("osc2_wave", 0)); }
    if (xml->getDoubleAttribute ("engine", 1.0) < 0.5) s.neutraliseExtras(); // saved before 1.4 in Original mode
    for (int c = 0; c < 2; ++c) if (const int i = chParam (c, pMute); xml->hasAttribute (fullId (i).c_str())) s.v[i] = xml->getDoubleAttribute (fullId (i).c_str()) > 0.5 ? 1.0f : 0.0f; // which channels are on
    return true;
}
bool PresetManager::save (const juce::String& name, const juce::String& category, const State& s, bool overFactory, float trim)
{
    const auto n = safeName (name);
    if (n.isEmpty()) return false;
    const auto dir = overFactory ? folder().getChildFile ("Changed Factory") : folder();
    if (dir.createDirectory().failed()) return false;
    juce::XmlElement xml ("ZapstockPreset");
    xml.setAttribute ("version", 3); xml.setAttribute ("name", overFactory ? name : n); xml.setAttribute ("category", category); xml.setAttribute ("trim", juce::String (trim, 5));
    for (int i = 0; i < kNumParams; ++i) if (isSoundParam (i)) xml.setAttribute (juce::Identifier (fullId (i).c_str()), juce::String (s.v[i], 7));
    for (int m = 0; m < kMods; ++m) { const int i = modParam (m, mTarget); xml.setAttribute (juce::Identifier (fullId (i).c_str()), juce::String (targetName ((int) s.v[i]))); }
    for (int c = 0; c < 2; ++c) xml.setAttribute (juce::Identifier (fullId (chParam (c, pMute)).c_str()), juce::String (s.ch (c, pMute), 0));
    const bool ok = xml.writeTo (dir.getChildFile (n + ".zapstock")); // writes a temporary file first, then swaps
    refresh();
    return ok;
}
bool PresetManager::rename (const PresetInfo& p, const juce::String& newName)
{
    const auto n = safeName (newName);
    if (! p.isUser() || n.isEmpty()) return false;
    const auto target = p.file.getSiblingFile (n + ".zapstock");
    if (target != p.file && target.existsAsFile()) return false;
    auto xml = juce::parseXML (p.file);
    if (xml == nullptr) return false;
    xml->setAttribute ("name", n);
    if (! xml->writeTo (target)) return false;
    if (target != p.file) p.file.deleteFile();
    refresh();
    return true;
}
bool PresetManager::remove (const PresetInfo& p)
{
    if (! p.isUser() || ! p.file.existsAsFile()) return false;
    const bool ok = p.file.moveToTrash();
    refresh();
    return ok;
}
int PresetManager::restoreFactory()
{
    int n = 0;
    for (auto& f : folder().getChildFile ("Changed Factory").findChildFiles (juce::File::findFiles, false, "*.zapstock")) if (! orphans().contains (f) && f.moveToTrash()) ++n;
    refresh();
    return n;
}
