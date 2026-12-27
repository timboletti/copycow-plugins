// Does a project or preset of an older version still sound and load the same? "save DIR" in the old build, "check DIR" in the new one.
#include "../Source/PluginEditor.h"
#include <iostream>
static juce::MemoryBlock play (MooProcessor& p) { p.fixedSeed = 5; p.prepareToPlay (48000, 256); juce::MemoryOutputStream o; juce::MidiBuffer m; for (int b = 0; b < 700; ++b) { juce::AudioBuffer<float> x (2, 256); for (int i = 0; i < 256; ++i) { const double t = (b * 256 + i) / 48000.0; const float s = (float) (0.4 * std::exp (-std::fmod (t, 0.25) * 9) * (std::sin (1382 * t) + 0.4 * std::sin (4146 * t))); x.setSample (0, i, s); x.setSample (1, i, s * 0.8f); } p.processBlock (x, m); o.write (x.getReadPointer (0), 1024); o.write (x.getReadPointer (1), 1024); } return o.getMemoryBlock(); }
static juce::String params (MooProcessor& p) { juce::String s; for (auto* x : p.getParameters()) { auto* q = dynamic_cast<juce::RangedAudioParameter*> (x); s << q->paramID << "|" << q->getName (99) << "|" << q->getVersionHint() << "|" << q->getNumSteps() << "|" << juce::String (q->getDefaultValue(), 6) << "|" << juce::String (q->getValue(), 5) << "|" << q->getCurrentValueAsText() << "\n"; } return s; }
int main (int, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui; const juce::File dir (argv[2]); const bool save = juce::String (argv[1]) == "save"; dir.createDirectory(); int bad = 0;
    for (int i = 0; i < 20; ++i)
    {
        const auto at = [&] (const char* e) { return dir.getChildFile (juce::String (i) + e); };
        if (save)
        {
           #ifdef OLD
            MooProcessor p; p.loadPreset (p.presets()[(size_t) juce::jmin (i, 16)]); if (i > 16) p.shake(); p.wood = i % 2; p.uiScale = 0.7f; p.savePreset ("own" + juce::String (i)); juce::MemoryBlock s; p.getStateInformation (s); at (".state").replaceWithData (s.getData(), s.getSize()); at (".name").replaceWithText (p.presets()[(size_t) juce::jmin (i, 16)].name);
            const auto keep = [&] (const char* n, MooProcessor& x) { at ((juce::String (n) + ".params").toRawUTF8()).replaceWithText (params (x)); const auto a = play (x); at ((juce::String (n) + ".audio").toRawUTF8()).replaceWithData (a.getData(), a.getSize()); };
            MooProcessor q, r, f; q.setStateInformation (s.getData(), (int) s.getSize()); keep ("state", q); for (auto& l : r.presets()) if (l.factory < 0 && l.name == "own" + juce::String (i)) r.loadPreset (l); keep ("own", r); f.loadPreset (f.presets()[(size_t) juce::jmin (i, 16)]); keep ("factory", f);
           #endif
            continue;
        }
       #ifndef OLD
        const auto same = [&] (const char* n, MooProcessor& x) { juce::MemoryBlock want; at ((juce::String (n) + ".audio").toRawUTF8()).loadFileAsData (want); const auto a = juce::StringArray::fromLines (params (x)), b = juce::StringArray::fromLines (at ((juce::String (n) + ".params").toRawUTF8()).loadFileAsString()); for (int k = 0; k < b.size(); ++k) if (b[k].isNotEmpty() && a[k] != b[k]) { std::cout << a[k] << " <> " << b[k] << std::endl; return false; } return want.getSize() > 0 && play (x) == want; };
        juce::MemoryBlock s; at (".state").loadFileAsData (s); MooProcessor p, q, r; p.setStateInformation (s.getData(), (int) s.getSize()); const bool look = p.look == (i % 2 ? 2 : 1) && std::abs (p.uiScale - 0.7f) < 1e-4f, snd = same ("state", p);
        for (auto& l : q.presets()) if (l.factory < 0 && l.name == "own" + juce::String (i)) q.loadPreset (l); const bool own = same ("own", q);
        for (auto& l : r.presets()) if (l.name == at (".name").loadFileAsString()) { r.loadPreset (l); break; } const bool fac = same ("factory", r);
        const bool ok = look && snd && own && fac; bad += ! ok; std::cout << (ok ? "ok   " : "FAIL ") << at (".name").loadFileAsString() << " look " << look << " project " << snd << " own preset " << own << " factory " << fac << std::endl;
       #endif
    }
    std::cout << bad << " failed" << std::endl; return bad != 0;
}
