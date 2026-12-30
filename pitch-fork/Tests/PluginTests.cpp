// Tests von Prozessor, State, Presets und Oberflaeche. Aufruf mit Ordnerpfad: legt Screenshots ab.
#include "PluginEditor.h"
#include <cstdio>
#include <map>
#include <set>
using namespace juce;
using namespace pitchfork;
static int fails = 0;
static void pump() { for (int i = 0; i < 4; ++i) { Thread::sleep (30); Timer::callPendingTimersSynchronously(); } }
static void expect (bool ok, const String& n) { if (! ok) ++fails; std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", n.toRawUTF8()); std::fflush (stdout); }

struct Head : AudioPlayHead { double ppq = 0; bool playing = true; Optional<PositionInfo> getPosition() const override { PositionInfo i; i.setBpm (120.0); i.setPpqPosition (ppq); i.setIsPlaying (playing); i.setTimeSignature (TimeSignature { 4, 4 }); return i; } };
static void play (PitchForkProcessor& p, Head& h, int blocks, double fs = 48000, int n = 512)
{
    static double ph = 0; MidiBuffer m;
    for (int b = 0; b < blocks; ++b) { AudioBuffer<float> a (p.getTotalNumOutputChannels(), n); for (int i = 0; i < n; ++i) { ph += 220 / fs; for (int c = 0; c < a.getNumChannels(); ++c) a.setSample (c, i, .4f * (float) std::sin (MathConstants<double>::twoPi * ph)); }
        p.processBlock (a, m); h.ppq += n * 2 / fs; for (int c = 0; c < a.getNumChannels(); ++c) if (const float mag = a.getMagnitude (c, 0, n); ! std::isfinite (mag) || mag > 4) { expect (false, "Pegel im Prozessor"); std::printf ("   Block %d Kanal %d Pegel %f\n", b, c, mag); return; } }
}
static void shot (Component& c, const File& f) { auto img = c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o); }

static bool all (Component* c, const std::function<bool (Component*)>& f) { if (f (c)) return true; for (auto* d : c->getChildren()) if (all (d, f)) return true; return false; }
template <class T> static T* seek (Component* c, const String& id = {}) { T* hit = nullptr; all (c, [&] (Component* x) { if (auto* t = dynamic_cast<T*> (x); t != nullptr && (id.isEmpty() || x->getComponentID() == id)) hit = t; return hit != nullptr; }); return hit; }

/** Platine unter der Plakette und Pfeiltasten */
static void boardAndKeys (const File& dir)
{
    const double fs = 48000; const int blocks = 900, n = 480; Head h;
    auto render = [&] (PitchForkProcessor& p, int mode, float noise, bool silent = false)
    {
        p.hood.mode = mode; p.hood.noise = noise; p.setPlayHead (&h); p.setRateAndBufferSizeDetails (fs, n); p.prepareToPlay (fs, n); AudioBuffer<float> out (2, blocks * n); MidiBuffer m; double t = 0;
        for (int b = 0; b < blocks; ++b)
        {
            AudioBuffer<float> a (2, n); for (int i = 0; i < n; ++i, t += 1 / fs) for (int c = 0; c < 2; ++c) { double x = 0; for (double f : { 220.0, 277.2, 329.6 }) for (int k = 1; k < 7; ++k) x += std::sin (MathConstants<double>::twoPi * f * k * t) / k; a.setSample (c, i, silent ? 0.0f : (float) (.1 * x * std::exp (-3 * std::fmod (t, .5)))); }
            h.ppq = b * n / fs * 2; p.processBlock (a, m); for (int c = 0; c < 2; ++c) out.copyFrom (c, b * n, a, c, 0, n);
        }
        return out;
    };
    auto far = [] (const AudioBuffer<float>& a, const AudioBuffer<float>& b, int from = 0) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = from; i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; };
    auto db = [] (const AudioBuffer<float>& a) { return Decibels::gainToDecibels (a.getRMSLevel (0, 48000, a.getNumSamples() - 48000)); };
    PitchForkProcessor p; p.loadFactoryPreset (3); const auto clean = render (p, 0, 0); expect (far (clean, render (p, 0, 0)) == 0, "CLEAN ist jedes Mal gleich");
    for (int m : { 1, 2 }) { const auto y = render (p, m, 0); const float d = db (y) - db (clean); expect (std::abs (d) < 2.5f && y.getMagnitude (0, y.getNumSamples()) < 1.5f, String (copycow::Hood::modeName (m)) + " bleibt etwa gleich laut " + String (d, 2) + " dB"); expect (far (y, clean) > .01f, String (copycow::Hood::modeName (m)) + " ist zu hoeren"); }
    { const auto y = render (p, 2, 1, true); expect (y.getMagnitude (0, y.getNumSamples()) < 1.0e-5f, "NOISE schweigt ohne Musik"); }
    { p.setParam (id::bypass, 1); const auto a = render (p, 0, 0), b = render (p, 2, 1); expect (far (a, b, 4800) == 0, "ON aus: auch die Platine ist aus"); p.setParam (id::bypass, 0); }
    {
        p.hood.mode = 2; p.hood.noise = .4f; MemoryBlock b; p.getStateInformation (b); p.loadFactoryPreset (6); p.randomiseCurve(); p.randomiseShake(); expect (p.hood.mode == 2 && p.hood.noise > .39f, "Presets und Zufall lassen die Platine in Ruhe");
        PitchForkProcessor q; q.setStateInformation (b.getData(), (int) b.getSize()); expect (q.hood.mode == 2 && std::abs (q.hood.noise - .4f) < 1.0e-4f, "Platine kommt aus dem Projekt zurueck");
        auto x = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); x->removeAttribute ("hoodMode"); x->removeAttribute ("hoodNoise"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*x, old); q.setStateInformation (old.getData(), (int) old.getSize()); expect (q.hood.mode == 0 && q.hood.noise == 0, "Alte Projekte bleiben CLEAN"); p.hood.mode = 0; p.hood.noise = 0;
    }
    p.loadFactoryPreset (3); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto* ed = dynamic_cast<PitchForkEditor*> (e.get()); auto* board = seek<copycow::Hood> (ed); auto* badge = seek<hw::Badge> (ed);
    expect (board != nullptr && ! board->isVisible(), "Platine ist zu"); board->open(); expect (board->isVisible() && board->getBounds() == badge->getBounds() && board->getWidth() == 230 && board->getHeight() == 66, "Platine geht auf, so gross wie die Plakette");
    for (int m : { 1, 2, 0 }) { board->setMode (m); board->setNoise ((float) m * .4f); ed->updateLights(); shot (*ed, dir.getChildFile ("platine" + String (m) + ".png")); } board->close();

    auto& keys = ed->arrowKeys(); auto press = [&] (int code, int mods = 0) { return keys.keyPressed (KeyPress (code, ModifierKeys (mods), 0), nullptr); }; auto v = [&p] (const String& pid) { return p.state.getRawParameterValue (pid)->load(); };
    expect (! press (KeyPress::upKey), "Ohne Auswahl gehen Pfeile an die DAW");
    keys.select (seek<hw::Knob> (ed, id::range)); const float r0 = v (id::range); expect (press (KeyPress::upKey) && v (id::range) == r0 + 1, "PITCH: ein Halbton je Druck"); press (KeyPress::downKey); expect (v (id::range) == r0, "und zurueck");
    keys.select (seek<hw::Knob> (ed, id::drive)); const float d0 = p.state.getParameter (id::drive)->getValue(); press (KeyPress::upKey); expect (std::abs (p.state.getParameter (id::drive)->getValue() - d0 - .01f) < 1.0e-4f, "DRIVE: 1 % mehr"); press (KeyPress::downKey, ModifierKeys::shiftModifier); expect (std::abs (p.state.getParameter (id::drive)->getValue() - d0 - .009f) < 1.0e-4f, "Mit Shift 0.1 %");
    expect (! press (KeyPress::spaceKey) && ! press (KeyPress::leftKey) && ! press ('z', ModifierKeys::commandModifier) && ! press (KeyPress::upKey, ModifierKeys::commandModifier), "Leertaste, links und Cmd gehen an die DAW");
    ed->updateLights(); shot (*ed, dir.getChildFile ("pfeile.png"));
    keys.select (seek<hw::Knob> (ed, id::rate)); const float t0 = v (id::rate); press (KeyPress::upKey); expect (v (id::rate) == t0 + 1, "RATE rastet eine Stufe weiter");
    ed->setMoreOpen (true); keys.select (seek<lcd::Bar> (ed, id::seed)); const float s0 = v (id::seed); press (KeyPress::upKey); expect (v (id::seed) == s0 + 1, "SEED: die naechste Nummer"); keys.select (seek<lcd::Bar> (ed, id::humanize)); press (KeyPress::upKey); expect (v (id::humanize) > 0, "Schieber unter MORE"); shot (*ed, dir.getChildFile ("pfeile_more.png")); ed->setMoreOpen (false);
    ed->setDrawerOpen (true); p.setParam (id::mod (1, "Sync"), 1); keys.select (seek<hw::Knob> (ed, id::mod (1, "Rate"))); const int k0 = milkshake::noteIndex (v (id::mod (1, "Rate"))); press (KeyPress::upKey); expect (milkshake::noteIndex (v (id::mod (1, "Rate"))) == k0 + 1, "MILK-SHAKE RATE geht im Takt von Note zu Note");
    {   // Laengste Namen neben dem X, dazu ein Modulator beim Zuweisen
        auto* ss = seek<ShakeScreen> (ed); p.setParam (id::mod (1, "Target"), tSpaced); p.setParam (id::mod (1, "Shape"), 3); p.setParam (id::mod (1, "Depth"), .5f); p.setParam (id::mod (2, "Target"), tModDepth + 7); p.setParam (id::mod (2, "Shape"), 1); p.setParam (id::mod (2, "Depth"), -.4f); p.setParam (id::modTo (2, tModRate + 3), .3f); p.setParam (id::modTo (2, tDrive), .3f); p.setParam (id::modTo (2, tPitch), .3f); p.setParam (id::modTo (2, tDrunk), .3f);
        ss->setMapping (1); ed->updateLights(); shot (*ed, dir.getChildFile ("zuweisen_shake.png")); ss->setMapping (-1);
    }
    auto* range = seek<ShakeRange> (ed); keys.select (range); press (KeyPress::upKey); expect (range->value() == 1, "Schieber eine Stellung weiter"); shot (*ed, dir.getChildFile ("pfeile_shake.png")); keys.select (nullptr); expect (! press (KeyPress::upKey), "Klick daneben hebt die Auswahl auf");
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui;
    const File dir (argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (argv[1]) : File::getSpecialLocation (File::tempDirectory).getChildFile ("pitchfork_tests")); dir.createDirectory();
    Head head; PitchForkProcessor p; p.setPlayHead (&head);
    p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512);
    expect (p.getLatencySamples() == p.core.latencyFor (Quality::balanced), "Latenz gemeldet");
    auto set = [&p] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };

    for (int i = 0; i < (int) factoryPresets().size(); ++i)
    {
        const auto& f = factoryPresets()[(size_t) i]; p.loadFactoryPreset (i); p.prepareToPlay (48000, 512); play (p, head, 60); // Neustart: geprueft wird das Preset, nicht der Wechsel vom vorigen
        bool ok = p.getPresetName() == f.name && p.getCurve().num >= 2 && f.category.isNotEmpty();
        for (auto& [pid, v] : f.values) ok = ok && p.state.getParameter (pid) != nullptr && std::abs (p.state.getRawParameterValue (pid)->load() - v) < .02f * jmax (1.0f, std::abs (v));
        expect (ok, String ("Preset ") + f.name);
    }
    {   // Presets: Kategorien vollstaendig, hoerbar, kein Ausreisser im Pegel
        const auto& f = factoryPresets(); std::set<String> names; std::map<String, int> per; for (auto& x : f) { names.insert (x.name.toLowerCase()); ++per[x.category]; }
        expect (names.size() == f.size() && per.size() == 15 && factoryPresetOrder().size() == f.size(), "Alle Presets im Menue, Namen eindeutig");
        std::set<String> bad;
        for (int k = 0; k < (int) f.size(); ++k)
        {
            p.loadFactoryPreset (k); set (id::quality, 0); Head h; p.setPlayHead (&h); double ph = 0, in = 0, out = 0, moved = 0; float peak = 0; MidiBuffer m; float env = 0;
            const int lat = p.core.latencyFor (Quality::lowLatency); std::vector<float> dry;
            for (int b = 0; b < 750; ++b) // 8 s, Akkord mit Anschlag auf jeder Zaehlzeit
            {
                AudioBuffer<float> a (2, 512); for (int i = 0; i < 512; ++i) { const int at = b * 512 + i; env = at % 24000 == 0 ? 1.0f : env * .9999f; ph += 1 / 48000.0; const float x = .3f * env * (float) (std::sin (6.2831853 * 220 * ph) + .5 * std::sin (6.2831853 * 330 * ph) + .3 * std::sin (6.2831853 * 660 * ph)); a.setSample (0, i, x); a.setSample (1, i, x); dry.push_back (x); }
                p.processBlock (a, m); h.ppq += 512 * 2 / 48000.0;
                for (int i = 0; i < 512; ++i) { const float y = a.getSample (0, i); const int d = b * 512 + i - lat; const float x = d >= 0 ? dry[(size_t) d] : 0; in += x * x; out += y * y; moved += (y - x) * (y - x); peak = jmax (peak, std::abs (y)); if (! std::isfinite (y)) peak = 99; }
            }
            const double db = 10 * std::log10 (out / in); if (db < -7 || db > 5 || peak > 1.6f || (moved / in < 1e-4 && f[(size_t) k].name != "Init")) { bad.insert (f[(size_t) k].name); std::printf ("      %-26s %5.1f dB  Spitze %.2f  Unterschied %.4f\n", f[(size_t) k].name.toRawUTF8(), db, peak, moved / in); }
            p.setPlayHead (&head);
        }
        expect (bad.empty(), "Alle Presets hoerbar und im Pegel"); p.loadFactoryPreset (0); set (id::quality, 1); head.ppq = 0;
    }
    {   // Preset-Ordner nicht beschreibbar: ausweichen
        const auto t = File::createTempFile ("pf"), good = t.getChildFile ("a/b"), locked = File ("/usr/share/copycow/x");
        expect (writableFolder (good, t.getChildFile ("c")) == good, "Preset-Ordner: ueblicher Ort"); if (! File ("/usr/share").hasWriteAccess()) expect (writableFolder (locked, t.getChildFile ("c")) == t.getChildFile ("c"), "Preset-Ordner: Ausweichort");
    }
    {   // State Recall
        p.loadFactoryPreset (7); set (id::quality, 2); set (id::mix, 63); set (id::seed, 1234); p.randomiseCurve(); const auto c = curveToString (p.getCurve()); const float s = p.state.getRawParameterValue (id::seed)->load();
        MemoryBlock mb; p.getStateInformation (mb); PitchForkProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        bool same = curveToString (q.getCurve()) == c && q.state.getRawParameterValue (id::seed)->load() == s;
        for (int i = 0; i < p.getParameters().size(); ++i) same = same && std::abs (p.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1e-5f;
        expect (same, "State Recall vollstaendig");
        q.setStateInformation ("Unsinn", 6); expect (curveToString (q.getCurve()) == c, "Defekter State wird ignoriert");
    }
    {   // Projekte aus Version 1 klingen gleich
        PitchForkProcessor q; auto t = q.state.copyState(); t.setProperty ("version", 1, nullptr);
        for (auto c : t) { const auto pid = c["id"].toString(); if (pid == id::range) c.setProperty ("value", .35f, nullptr); if (pid == id::fine) { c.setProperty ("id", "offset", nullptr); c.setProperty ("value", .25f, nullptr); } if (pid == id::rate) c.setProperty ("value", 5, nullptr); }
        MemoryBlock mb; AudioProcessor::copyXmlToBinary (*t.createXml(), mb); q.setStateInformation (mb.getData(), (int) mb.getSize()); auto v = [&q] (const char* pid) { return q.state.getRawParameterValue (pid)->load(); };
        expect (v (id::range) == 1 && std::abs (v (id::depth) - 35) < .01f && std::abs (v (id::fine) - 25) < .01f && v (id::rate) == 8, "Alter State wird uebersetzt");
        MemoryBlock again; q.getStateInformation (again); PitchForkProcessor z; z.setStateInformation (again.getData(), (int) again.getSize()); expect (z.state.getRawParameterValue (id::rate)->load() == 8, "Neuer State wird nicht doppelt uebersetzt");
    }
    {   // Randomize aendert nur Kurve und Seed
        std::vector<float> before; for (auto* a : p.getParameters()) before.push_back (a->getValue()); const auto old = curveToString (p.getCurve()); p.randomiseCurve(); bool only = true;
        for (int i = 0; i < p.getParameters().size(); ++i) if (auto* r = dynamic_cast<RangedAudioParameter*> (p.getParameters()[i]); r->paramID != id::seed) only = only && r->getValue() == before[(size_t) i];
        expect (only && curveToString (p.getCurve()) != old, "Randomize laesst Regler unberuehrt"); p.undo(); expect (curveToString (p.getCurve()) == old, "Undo"); 
        set (id::seedLock, 1); set (id::seed, 77); p.loadFactoryPreset (0); set (id::seed, 77); p.randomiseCurve(); const auto a = curveToString (p.getCurve()); p.loadFactoryPreset (0); set (id::seed, 77); p.randomiseCurve(); expect (a == curveToString (p.getCurve()), "Seed Lock reproduzierbar"); set (id::seedLock, 0);
    }
    {   // MILKSHAKE: Preset, State, Random, Clear
        PitchForkProcessor q; auto put = [&q] (const String& pid, float v) { q.setParam (pid, v); }; auto get = [&q] (const String& pid) { return q.state.getRawParameterValue (pid)->load(); };
        expect (! PitchForkCore::shakeActive (q.currentParams().shake), "Milkshake ab Werk aus");
        put (id::mod (3, "Depth"), .5f); put (id::mod (3, "Target"), tLevel); put (id::mod (3, "Shape"), milkshake::Wander); put (id::modTo (5, tFormant), -.3f); q.shakeOpen = true;
        MemoryBlock mb; q.getStateInformation (mb); PitchForkProcessor z; z.setStateInformation (mb.getData(), (int) mb.getSize()); auto zv = [&z] (const String& pid) { return z.state.getRawParameterValue (pid)->load(); };
        expect (std::abs (zv (id::mod (3, "Depth")) - .5f) < 1e-4f && zv (id::mod (3, "Target")) == tLevel && zv (id::mod (3, "Shape")) == milkshake::Wander && std::abs (zv (id::modTo (5, tFormant)) + .3f) < 1e-4f && z.shakeOpen, "Milkshake im Projekt gespeichert");
        const String name = "Milkshake Selbsttest"; expect (q.saveUserPreset (name), "Preset speichern"); const auto file = userPresetFolder().getChildFile (name + presetExtension);
        q.clearShake(); expect (! PitchForkCore::shakeActive (q.currentParams().shake) && get (id::mod (3, "Target")) == tLevel, "Clear laesst Form und Ziel stehen");
        q.loadUserPreset (file); expect (std::abs (get (id::mod (3, "Depth")) - .5f) < 1e-3f && std::abs (get (id::modTo (5, tFormant)) + .3f) < 1e-3f, "Preset mit Modulation und Tabelle laden");
        {   auto x = parseXML (file); if (x == nullptr) { expect (false, "Preset-Datei fehlt: " + file.getFullPathName()); return 1; } for (int i = x->getNumChildElements(); --i >= 0;) if (auto* e = x->getChildElement (i); e->getStringAttribute ("id").startsWith ("mod") && e->getStringAttribute ("id") != id::motion) x->removeChildElement (e, true); x->setAttribute ("version", 2); x->writeTo (file); }
        q.loadUserPreset (file); expect (! PitchForkCore::shakeActive (q.currentParams().shake), "Altes Preset setzt Modulation zurueck"); file.deleteFile();
        {   put (id::mod (1, "Depth"), 1); auto t = z.state.copyState(); for (int i = t.getNumChildren(); --i >= 0;) { const auto pid = t.getChild (i)["id"].toString(); if (pid.startsWith ("mod") && pid != id::motion) t.removeChild (i, nullptr); } t.setProperty ("version", 2, nullptr); t.removeProperty ("shakeOpen", nullptr); for (int m = 1; m <= 8; ++m) t.removeProperty ("target" + String (m), nullptr); MemoryBlock o; AudioProcessor::copyXmlToBinary (*t.createXml(), o); q.setStateInformation (o.getData(), (int) o.getSize()); expect (! PitchForkCore::shakeActive (q.currentParams().shake) && ! q.shakeOpen, "Altes Projekt laedt ohne Modulation"); }
        std::vector<float> before; for (auto* a : q.getParameters()) before.push_back (a->getValue());
        bool ok = true; for (int i = 0; i < 40; ++i) { q.randomiseShake(); int n = 0; const auto s = q.currentParams().shake; std::set<int> ts; for (auto& m : s.slot) if (m.depth != 0) { ++n; ok = ok && m.target != tLevel; ts.insert (m.target); } ok = ok && n >= 2 && n <= 5 && (int) ts.size() == n; }
        for (int i = 0; i < q.getParameters().size(); ++i) if (auto* r = dynamic_cast<RangedAudioParameter*> (q.getParameters()[i]); ! r->paramID.startsWith ("mod") || r->paramID == id::motion) ok = ok && r->getValue() == before[(size_t) i];
        expect (ok, "Milkshake Random: 2 bis 5 Ziele, Regler unberuehrt"); q.loadFactoryPreset (2); expect (! PitchForkCore::shakeActive (q.currentParams().shake), "Werkspreset setzt Modulation zurueck");
    }
    {   // Latenzwechsel ueber den Timer
        set (id::quality, 0); play (p, head, 200); pump();
        expect (p.getLatencySamples() == p.core.latencyFor (Quality::lowLatency), "Latenzwechsel gemeldet");
    }
    {   PitchForkProcessor m; AudioProcessor::BusesLayout l; l.inputBuses.add (AudioChannelSet::mono()); l.outputBuses.add (AudioChannelSet::mono()); expect (m.setBusesLayout (l), "Mono/Mono"); m.prepareToPlay (44100, 333); Head h; m.setPlayHead (&h); play (m, h, 50, 44100, 333);
        l.outputBuses.set (0, AudioChannelSet::stereo()); expect (m.setBusesLayout (l), "Mono/Stereo"); m.prepareToPlay (44100, 64); play (m, h, 50, 44100, 64); }

    {   // Oberflaeche: oeffnen, bedienen, schliessen
        p.loadFactoryPreset (4); head.ppq = 0; play (p, head, 70);
        for (int i = 0; i < 3; ++i) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); expect (e != nullptr && e->getWidth() <= 1080 && e->getWidth() >= 600, "Editor oeffnen " + String (i)); }
        std::unique_ptr<AudioProcessorEditor> e (p.createEditor());
        CurveEditor* ce = nullptr; StringArray controls;
        std::function<void (Component*)> walk = [&] (Component* c) { if (auto* x = dynamic_cast<CurveEditor*> (c)) ce = x; if (dynamic_cast<lcd::Chip*> (c) || dynamic_cast<lcd::Bar*> (c) || dynamic_cast<lcd::Choices*> (c) || dynamic_cast<hw::Knob*> (c) || dynamic_cast<hw::Toggle*> (c) || dynamic_cast<hw::LampButton*> (c)) controls.add (c->getComponentID()); for (auto* d : c->getChildren()) walk (d); };
        walk (e.get());
        bool all = true; int own = 0; for (auto* a : p.getParameters()) { const auto pid = dynamic_cast<RangedAudioParameter*> (a)->paramID; if (pid.startsWith ("mod") && pid != id::motion && CharacterFunctions::isDigit (pid[3])) { all = all && (! (pid.endsWith ("Rate") || pid.endsWith ("Depth")) || pid.contains ("To") || controls.contains (pid)); continue; } ++own; if (! controls.contains (pid)) { all = false; std::printf ("  fehlt: %s\n", pid.toRawUTF8()); } }
        expect (all && own == 44 && controls.size() == own + 1 + 1 + 16 + 2, "Jeder Parameter hat genau ein Bedienelement (plus Randomize und FORMANT bei LINK)");
        std::function<Component* (Component*, const String&)> byId = [&] (Component* c, const String& w) -> Component* { if (c->getComponentID() == w) return c; for (auto* d : c->getChildren()) if (auto* r = byId (d, w)) return r; return nullptr; };
        for (auto* pid : { id::sync, id::formantLink, id::character }) { auto* t = dynamic_cast<hw::Toggle*> (byId (e.get(), pid)); const float v = p.state.getRawParameterValue (pid)->load(); t->clicked(); const float w = p.state.getRawParameterValue (pid)->load(); t->clicked(); expect (v != w && p.state.getRawParameterValue (pid)->load() == v, String ("Schalter ") + pid); }
        { auto* b = dynamic_cast<hw::LampButton*> (byId (e.get(), id::bypass)); b->onClick(); const float w = p.state.getRawParameterValue (id::bypass)->load(); b->onClick(); expect (w == 1 && p.state.getRawParameterValue (id::bypass)->load() == 0, "Taster ON"); }
        auto mouse = [] (Component* c, Point<float> at, Point<float> down, int clicks = 1) { const auto now = Time::getCurrentTime(); return MouseEvent (Desktop::getInstance().getMainMouseSource(), at, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, now, down, now, clicks, at != down); };
        auto val = [&p] (const char* pid) { return p.state.getRawParameterValue (pid)->load(); };
        for (auto* pid : { id::loop, id::trigger, id::freeze }) { auto* c = byId (e.get(), pid); const float v = val (pid); c->mouseUp (mouse (c, { 9, 9 }, { 9, 9 })); const float w = val (pid); c->mouseUp (mouse (c, { 9, 9 }, { 9, 9 })); expect (v != w && val (pid) == v, String ("Leiste ") + pid); }
        {   // MORE-Seite
            auto* pe = dynamic_cast<PitchForkEditor*> (e.get()); lcd::MorePage* pg = nullptr; lcd::MoreButton* mb = nullptr; std::function<void (Component*)> f = [&] (Component* c) { if (auto* x = dynamic_cast<lcd::MorePage*> (c)) pg = x; if (auto* x = dynamic_cast<lcd::MoreButton*> (c)) mb = x; for (auto* d : c->getChildren()) f (d); }; f (pe);
            expect (! pg->isVisible(), "MORE zu"); mb->onClick(); expect (pg->isVisible() && mb->open, "MORE auf"); p.loadFactoryPreset (4); pe->updateLights(); expect (! mb->dot, "MORE ohne Punkt, solange nichts wirkt");
            auto* b = pg->bar (id::humanize); b->mouseDown (mouse (b, { 90, 29 }, { 90, 29 })); b->mouseUp (mouse (b, { 90, 29 }, { 90, 29 })); pe->updateLights(); expect (std::abs (val (id::humanize) - 50) < 1 && mb->dot, "Schieber springt zum Klick, MORE zeigt den Punkt");
            b->mouseDown (mouse (b, { 90, 29 }, { 90, 29 })); b->mouseDrag (mouse (b, { 126, 29 }, { 90, 29 })); b->mouseUp (mouse (b, { 126, 29 }, { 90, 29 })); expect (std::abs (val (id::humanize) - 70) < 1.5f, "Schieber ziehen"); b->mouseDoubleClick (mouse (b, { 90, 29 }, { 90, 29 }, 2)); pe->updateLights(); expect (val (id::humanize) == 0 && ! mb->dot, "Doppelklick stellt zurueck");
            for (auto [pid, x, want] : { std::tuple<const char*, float, float> (id::every, 160, 3), { id::lfoShape, 100, 2 }, { id::seedLock, 150, 1 }, { id::lfoSync, 150, 1 } }) { auto* c = byId (pg, pid); const float was = val (pid); c->mouseDown (mouse (c, { x, 30 }, { x, 30 })); expect (val (pid) == want, String ("Auswahl ") + pid); p.setParam (pid, was); }
            mb->onClick(); expect (! pg->isVisible(), "BACK"); p.loadFactoryPreset (4);
        }
        {   // LINK: PITCH und FORMANT drehen zusammen
            auto* pe = dynamic_cast<PitchForkEditor*> (e.get()); auto* own = byId (e.get(), id::formant); auto* tied = dynamic_cast<hw::Knob*> (byId (e.get(), "formantLinked")); auto* pitch = dynamic_cast<hw::Knob*> (byId (e.get(), id::range));
            p.setParam (id::formantLink, 1); pump(); pe->updateLights(); expect (tied->isVisible() && ! own->isVisible(), "LINK an: gemeinsamer Regler"); pitch->setValue (-7, sendNotificationSync); expect (tied->getValue() == -7, "PITCH nimmt FORMANT mit"); tied->setValue (9, sendNotificationSync); expect (pitch->getValue() == 9 && val (id::formant) == 0, "FORMANT nimmt PITCH mit, eigener Wert bleibt");
            p.setParam (id::formantLink, 0); pump(); pe->updateLights(); expect (! tied->isVisible() && own->isVisible(), "LINK aus: eigener Regler"); p.setParam (id::formantLink, 1); pump(); p.loadFactoryPreset (4);
        }
        { play (p, head, 20); expect (p.meterIn.load() > .3f && p.meterIn.load() < .5f && p.meterOut.load() > .2f, "Pegelanzeige bekommt Werte"); }
        { auto* k = dynamic_cast<hw::Knob*> (byId (e.get(), id::range)); k->setValue (5, sendNotificationSync); expect (std::abs (p.state.getRawParameterValue (id::range)->load() - 5) < .01f, "Regler Range"); auto* q = p.state.getParameter (id::range); expect (std::abs (q->convertFrom0to1 (q->getValueForText ("-7 st")) + 7) < .01f && q->getNumSteps() == 97, "Range in Halbtonschritten -48 bis +48"); k->setValue (12, sendNotificationSync); }
        auto ev = [&] (Point<float> pos, Point<float> down, int clicks) { const auto now = Time::getCurrentTime(); return MouseEvent (Desktop::getInstance().getMainMouseSource(), pos, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ce, ce, now, down, now, clicks, pos != down); };
        const int n0 = p.getCurve().num; ce->mouseDoubleClick (ev ({ 500, 40 }, { 500, 40 }, 2)); expect (p.getCurve().num == n0 + 1, "Doppelklick setzt Punkt"); p.undo(); expect (p.getCurve().num == n0, "Undo im Editor");
        ce->setTool (CurveEditor::Tool::steps); ce->mouseDown (ev ({ 60, 40 }, { 60, 40 }, 1)); for (int x = 60; x < 1040; x += 8) ce->mouseDrag (ev ({ (float) x, 40.0f + (float) x * .2f }, { 60, 40 }, 1)); ce->mouseUp (ev ({ 1040, 240 }, { 60, 40 }, 1));
        expect (p.getCurve().num == 17 && p.getCurve().pts[3].step, "Steps malen");
        ce->setTool (CurveEditor::Tool::draw); ce->mouseDown (ev ({ 60, 150 }, { 60, 150 }, 1)); for (int x = 60; x < 1040; x += 40) ce->mouseDrag (ev ({ (float) x, 150 + 100 * std::sin ((float) x * .012f) }, { 60, 150 }, 1)); ce->mouseUp (ev ({ 1040, 150 }, { 60, 150 }, 1));
        expect (p.getCurve().num == 48, "Freihand zeichnen"); ce->setTool (CurveEditor::Tool::point);
        {   // Schublade: Groesse, Tabelle, Auswahl
            auto* ed = dynamic_cast<PitchForkEditor*> (e.get()); const int w0 = ed->getWidth(); ed->setDrawerOpen (true); expect (std::abs ((double) ed->getHeight() / ed->getWidth() - layout::height / (1200.0 + layout::shakeGap + layout::shakeWidth)) < .003 && p.shakeOpen, "Schublade klappt nach rechts auf"); ed->setDrawerOpen (false); expect (ed->getWidth() == w0 && std::abs ((double) ed->getHeight() / ed->getWidth() - layout::height / 1200.0) < .003, "Schublade zu, alte Groesse"); ed->stepScale (0); expect (ed->getWidth() == 864, "Size 90 %"); ed->stepScale (-1); expect (ed->getWidth() == 768, "Size kleiner");
            ShakeScreen* ss = nullptr; std::function<void (Component*)> look = [&] (Component* c) { if (auto* x = dynamic_cast<ShakeScreen*> (c)) ss = x; for (auto* d : c->getChildren()) look (d); }; look (ed);
            auto sev = [&] (Point<float> pos, Point<float> down, int clicks) { const auto now = Time::getCurrentTime(); return MouseEvent (Desktop::getInstance().getMainMouseSource(), pos, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, ss, ss, now, down, now, clicks, pos != down); };
            auto v = [&p] (const String& pid) { return p.state.getRawParameterValue (pid)->load(); }; p.loadFactoryPreset (4); auto cell = [&] (int s, int t) { return ss->cell (s, t); };
            {   // ON und MAP
                MapOverlay* mo = nullptr; std::function<void (Component*)> f = [&] (Component* c) { if (auto* x = dynamic_cast<MapOverlay*> (c)) mo = x; for (auto* d : c->getChildren()) f (d); }; f (ed);
                auto col = [] (int m, float x) { return Point<float> (x, ShakeScreen::rowTop (m) + 84); }; auto click = [&] (Point<float> q) { ss->mouseDown (sev (q, q, 1)); ss->mouseUp (sev (q, q, 1)); };
                auto hit = [&] (Point<float> q, bool shift) { const auto now = Time::getCurrentTime(); mo->mouseDown (MouseEvent (Desktop::getInstance().getMainMouseSource(), q, ModifierKeys (ModifierKeys::leftButtonModifier | (shift ? ModifierKeys::shiftModifier : 0)), 0, 0, 0, 0, 0, mo, mo, now, q, now, 1, false)); };
                auto at = [] (const char* pid) { const auto& c = hw::control (pid); return Point<float> (c.x, c.y); };
                click (col (3, 60)); expect (ss->mapping() == 3 && mo->isVisible(), "Map startet"); hit (at (id::formant), false); expect (ss->mapping() == -1 && ! mo->isVisible() && v (id::mod (4, "Target")) == tFormant && std::abs (v (id::mod (4, "Depth")) - .4f) < 1e-3f, "Map weist Regler zu");
                click (col (3, 60)); hit (at (id::mix), true); hit (at (id::gain), true); expect (ss->mapping() == 3 && v (id::mod (4, "Target")) == tFormant && std::abs (v (id::modTo (4, tMix)) - .4f) < 1e-3f && std::abs (v (id::modTo (4, tLevel)) - .4f) < 1e-3f, "Umschalt fuegt Ziele hinzu"); hit ({ 1130, 470 }, false); expect (ss->mapping() == -1 && v (id::mod (4, "Target")) == tFormant, "Klick daneben bricht ab");
                click (col (3, 60)); hit (at (id::mix), false); expect (ss->mapping() == 3 && v (id::mod (4, "Target")) == tFormant && v (id::modTo (4, tMix)) == 0, "Klick auf ein weisses Ziel laesst es los, MAP bleibt an"); hit (at (id::mix), false); expect (ss->mapping() == -1 && v (id::mod (4, "Target")) == tMix && v (id::modTo (4, tMix)) == 0 && std::abs (v (id::mod (4, "Depth")) - .4f) < 1e-3f, "Zusatzziel wird Hauptziel, zaehlt nicht doppelt"); click (col (3, 60)); hit ({ 600, 250 }, false); expect (v (id::mod (4, "Target")) == tPitch, "Display ist Pitch");
                {   // Alles, was die Tabelle kann, geht auch per Klick
                    std::set<int> reach; click (col (7, 60)); const float dx = (float) layout::width + layout::shakeGap; auto row = [] (int m, float y) { return layout::shakeTop + layout::shakeRow * (float) m + y; }; for (int open = 0; open < 2; ++open) { ed->setMoreOpen (open > 0); for (float y = 0; y < (float) mo->getHeight(); y += 4) for (float x = 0; x < (float) mo->getWidth(); x += 4) if (const int t = mo->targetAt ({ x, y }); t >= 0 && mo->hitTest ((int) x, (int) y)) reach.insert (t); } expect (mo->targetAt ({ 500, 250 }) < 0 || mo->targetAt ({ 500, 250 }) != tPitch, "MORE offen: kein PITCH im Display"); ed->setMoreOpen (false);
                    expect ((int) reach.size() == kAllTargets, "Map erreicht alle Ziele der Tabelle");
                    for (int m = 0; m < 8; ++m) { ss->setMapping (7); hit ({ dx + layout::shakeRateX, row (m, layout::shakeRateY) }, false); expect (v (id::mod (8, "Target")) == tModRate + m, "Modulator 8 auf Tempo von jedem"); } click (col (3, 60)); hit ({ dx + layout::shakeDepthX, row (0, layout::shakeDepthY) }, false); expect (v (id::mod (4, "Target")) == tModDepth, "Modulator 4 auf Staerke von 1");
                    click (col (3, 60)); hit (at (id::range), false); expect (v (id::mod (4, "Target")) == tPitch, "Regler PITCH ist Ziel PITCH"); click (col (3, 60)); hit (at (id::rate), false); expect (v (id::mod (4, "Target")) == tRate, "Rate als Ziel"); click (col (7, 20)); click (col (3, 60)); expect (! mo->hitTest ((int) dx + 100, 300) && ! mo->hitTest ((int) (dx + layout::shakeRangeX), (int) row (2, 40)), "Schublade bleibt bedienbar"); ss->setMapping (-1);
                }
                click (col (3, 60)); mo->keyPressed (KeyPress (KeyPress::escapeKey)); expect (ss->mapping() == -1, "Esc bricht ab");
                expect (PitchForkCore::shakeActive (p.currentParams().shake), "Modulator an"); click (col (3, 20)); expect (! p.modOn (3) && ! PitchForkCore::shakeActive (p.currentParams().shake) && std::abs (v (id::mod (4, "Depth")) - .4f) < 1e-3f, "Aus: wirkt nicht, Einstellungen bleiben");
                MemoryBlock mb; p.getStateInformation (mb); PitchForkProcessor z; z.setStateInformation (mb.getData(), (int) mb.getSize()); expect (! z.modOn (3) && z.modOn (2), "An/Aus im Projekt gespeichert"); ss->setMapping (-1); click (col (3, 60)); hit (at (id::drive), false); expect (p.modOn (3), "Zuweisen schaltet ein"); click (col (3, 20));
                {   // X neben MAP und CLEAR in der Zeile: nur dieser eine Modulator
                    auto quiet = [&] (int m) { milkshake::Settings q; p.readShake (q); return ! ShakeScreen::active (q.slot[m]) && q.slot[m].range == 1; }; p.loadFactoryPreset (4); ss->setMapping (3); hit (at (id::drive), true); hit (at (id::mix), true); hit (at (id::spaced), true); p.setParam (id::mod (4, "Range"), 2); p.setParam (id::mod (2, "Depth"), .3f);
                    shot (*ed, dir.getChildFile ("zuweisen.png")); expect (! quiet (3), "Modulator 4 bewegt etwas"); hit (mo->clearArea().getCentre(), false); expect (quiet (3) && ! quiet (1) && ss->mapping() == 3, "CLEAR leert nur diesen Modulator, MAP bleibt an"); ss->setMapping (-1);
                    p.setParam (id::mod (4, "Depth"), .5f); p.setParam (id::modTo (4, tMix), .5f); click (ShakeScreen::clearAt (3).getCentre()); expect (quiet (3) && ! quiet (1) && v (id::mod (4, "Target")) == tDrive, "X leert nur diesen Modulator, Ziel und Form bleiben");
                }
                p.loadFactoryPreset (4); expect (p.modOn (3), "Werkspreset schaltet alle ein");
                click (col (2, 20)); expect (p.modOn (2) && std::abs (v (id::mod (3, "Depth")) - .4f) < 1e-3f, "ON ohne Wirkung startet mit +40 %"); click (col (2, 20)); expect (! p.modOn (2) && std::abs (v (id::mod (3, "Depth")) - .4f) < 1e-3f, "ON mit Wirkung schaltet nur um");
                p.setParam (id::mod (3, "Depth"), 0); click (col (2, 20)); expect (p.modOn (2) && std::abs (v (id::mod (3, "Depth")) - .4f) < 1e-3f, "Einschalten ohne Wirkung startet mit +40 %"); p.loadFactoryPreset (4);
                auto t = z.state.copyState(); for (int i = t.getNumChildren(); --i >= 0;) if (const auto pid = t.getChild (i)["id"].toString(); pid.startsWith ("mod") && pid.endsWith ("On")) t.removeChild (i, nullptr); t.setProperty ("target4", "MIX", nullptr); t.setProperty ("version", 3, nullptr); MemoryBlock o; AudioProcessor::copyXmlToBinary (*t.createXml(), o); z.setStateInformation (o.getData(), (int) o.getSize()); expect (z.modOn (3) && z.state.getRawParameterValue (id::mod (4, "Target"))->load() == tMix, "Projekt aus 1.5: an, Ziel MIX erkannt");
            }
            ss->mouseDown (sev ({ 200, 15 }, { 200, 15 }, 1)); ss->mouseDown (sev (cell (1, tDrive), cell (1, tDrive), 1)); ss->mouseUp (sev (cell (1, tDrive), cell (1, tDrive), 1)); expect (v (id::mod (2, "Target")) == tDrive && std::abs (v (id::mod (2, "Depth")) - .4f) < 1e-3f, "Tabelle: erstes Feld wird Hauptziel");
            ss->mouseDown (sev (cell (1, tMix), cell (1, tMix), 1)); ss->mouseDrag (sev (cell (1, tMix) + Point<float> (0, 55), cell (1, tMix), 1)); ss->mouseUp (sev (cell (1, tMix) + Point<float> (0, 55), cell (1, tMix), 1)); expect (std::abs (v (id::modTo (2, tMix)) + .5f) < .02f, "Tabelle: Zusatzziel ziehen");
            ss->mouseDoubleClick (sev (cell (1, tMix), cell (1, tMix), 2)); expect (v (id::modTo (2, tMix)) == 0, "Tabelle: Doppelklick loescht"); ss->mouseDown (sev ({ 20, 10 }, { 20, 10 }, 1));
            {   // Zeile: Timing, Liste der Zeiten, Form, Schieber
                auto at = [&] (Point<float> q) { ss->mouseDown (sev (q, q, 1)); ss->mouseUp (sev (q, q, 1)); }; const float y = ShakeScreen::rowTop (1);
                at ({ 200, y + 36 }); expect (v (id::mod (2, "Sync")) == 0, "Timing umschalten"); at ({ 200, y + 55 }); at (ss->pickCell (13)); expect (v (id::mod (2, "Sync")) == 1 && milkshake::noteIndex (v (id::mod (2, "Rate"))) == 13, "Notenwert aus der Liste stellt auf SYNC");
                at ({ 80, y + 30 }); at (ss->pickCell (milkshake::Follow)); expect (v (id::mod (2, "Shape")) == milkshake::Follow, "Form waehlen"); at ({ 100, y + 84 }); at (ss->pickCell (tLength)); expect (v (id::mod (2, "Target")) == tLength, "Ziel aus der Liste");
                String missing; for (float ty = 2; ty < (float) ss->getHeight() - 4; ty += 9) for (float tx : { 20.f, 55.f, 100.f, 200.f }) if (ty > 30 && ss->tipAt ({ tx, ty }).isEmpty()) missing << tx << "/" << ty << " "; expect (missing.isEmpty(), "Hinweis ueberall im Display der Schublade " + missing);
                std::vector<ShakeRange*> rs; std::function<void (Component*)> f = [&] (Component* c) { if (auto* q = dynamic_cast<ShakeRange*> (c)) rs.push_back (q); for (auto* d : c->getChildren()) f (d); }; f (ed);
                auto ev2 = [&] (Point<float> q) { const auto t = Time::getCurrentTime(); return MouseEvent (Desktop::getInstance().getMainMouseSource(), q, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, rs[1], rs[1], t, q, t, 1, false); };
                rs[1]->mouseDown (ev2 ({ 17, 72 })); rs[1]->mouseUp (ev2 ({ 17, 72 })); expect (rs.size() == 8 && v (id::mod (2, "Range")) == 1 && p.currentParams().shake.slot[1].range == 2, "Schieber: Klick auf den Wert schaltet auf 200 %"); rs[1]->mouseDown (ev2 ({ 17, 14 })); rs[1]->mouseUp (ev2 ({ 17, 14 })); expect (p.currentParams().shake.slot[1].range == 4, "Schieber ganz oben ist 400 %"); p.clearShake(); expect (rs[1]->value() == 0, "Clear stellt den Schieber auf 100 %");
            }
            {   // Jedes Bedienelement hat einen kurzen Hinweis
                String bad; std::function<void (Component*)> f = [&] (Component* c) { if (dynamic_cast<ShakeScreen*> (c) == nullptr) if (auto* t = dynamic_cast<TooltipClient*> (c)) if (const auto q = t->getTooltip(); (q.isEmpty() && dynamic_cast<Button*> (c) != nullptr) || (dynamic_cast<hw::Knob*> (c) != nullptr && q.isEmpty()) || q.length() > 150) bad << c->getName() << c->getComponentID() << " (" << q.length() << ") "; for (auto* d : c->getChildren()) f (d); }; f (ed); expect (bad.isEmpty(), "Hinweise vollstaendig und kurz " + bad);
            }
            p.loadFactoryPreset (4);
        }
        {   // Looks und Groesse: im Projekt, nicht im Preset, kein Parameter
            auto press = [&] (const String& name) { std::function<void (Component*)> f = [&] (Component* c) { if (auto* x = dynamic_cast<hw::FooterButton*> (c); x != nullptr && x->getName() == name) x->onClick(); for (auto* d : c->getChildren()) f (d); }; f (e.get()); };
            const int was = p.look; for (int n = 1; n <= 3; ++n) { press ("Look " + String (n)); expect (p.look == n, "Look waehlen"); PitchForkProcessor q; expect (q.look == n, "Neue Instanz uebernimmt letzte Wahl"); }
            { String tip; std::function<void (Component*)> f = [&] (Component* c) { if (auto* x = dynamic_cast<hw::Badge*> (c)) tip = x->getTooltip(); for (auto* d : c->getChildren()) f (d); }; f (e.get()); e->setVisible (true); auto* hit = e->getComponentAt (Point<int> (1045, 59) * e->getWidth() / 1200); expect (tip.startsWith ("PITCH-FORK 1.") && dynamic_cast<hw::Badge*> (hit) != nullptr, "Plakette zeigt " + tip); expect (p.getName() == "CC PITCH-FORK", "Name in der DAW"); }
            press ("Size"); const int w = e->getWidth(); press ("Larger"); expect (w == 864 && e->getWidth() == 960, "Fenster groesser"); press ("Mod"); expect (p.shakeOpen, "Mod oeffnet"); press ("Mod"); expect (! p.shakeOpen, "Mod schliesst"); press ("Smaller"); expect (e->getWidth() == 864, "Fenster kleiner"); for (int i = 0; i < 3; ++i) press ("Smaller"); // klein genug fuer jeden Bildschirm
            MemoryBlock mb; p.getStateInformation (mb); PitchForkProcessor z; z.look = 1; z.setStateInformation (mb.getData(), (int) mb.getSize()); expect (z.look == 3 && z.editorSize.x == 576, "Look und Groesse im Projekt gespeichert"); { std::unique_ptr<AudioProcessorEditor> ze (z.createEditor()); expect (ze->getWidth() == 576, "Fenstergroesse nach Neuladen"); }
            for (auto [w0, want] : { std::pair (1080, 864), std::pair (1200, 864), std::pair (840, 840) }) { auto t = p.state.copyState(); t.setProperty ("w", w0, nullptr); t.removeProperty ("sizing", nullptr); MemoryBlock o; AudioProcessor::copyXmlToBinary (*t.createXml(), o); PitchForkProcessor y; y.setStateInformation (o.getData(), (int) o.getSize()); expect (y.editorSize.x == want, "Alte Startgroesse " + String (w0)); }
            p.loadFactoryPreset (4); expect (p.look == 3, "Preset laesst Look stehen");
            auto load = [&] (auto change) { auto t = p.state.copyState(); t.removeProperty ("look", nullptr); t.removeProperty ("wood", nullptr); change (t); MemoryBlock o; AudioProcessor::copyXmlToBinary (*t.createXml(), o); z.setStateInformation (o.getData(), (int) o.getSize()); return z.look; };
            expect (load ([] (ValueTree&) {}) == 1 && load ([] (ValueTree& t) { t.setProperty ("wood", true, nullptr); }) == 2 && load ([] (ValueTree& t) { t.setProperty ("look", 9, nullptr); }) == 1, "Alte und unbekannte Looks"); p.chooseLook (was); dynamic_cast<PitchForkEditor*> (e.get())->setLook (was);
        }
        if (argc > 1)
        {
            auto view = [&] (int preset, const char* name) { p.loadFactoryPreset (preset); head.ppq = 0; play (p, head, 70); std::unique_ptr<AudioProcessorEditor> x (p.createEditor()); pump(); for (int i = 0; i < 20; ++i) dynamic_cast<PitchForkEditor*> (x.get())->updateLights(); shot (*x, dir.getChildFile (name)); };
            view (4, "bounce.png"); p.setParam (id::humanize, 20); p.setParam (id::drift, 15); { std::unique_ptr<AudioProcessorEditor> x (p.createEditor()); auto* pe = dynamic_cast<PitchForkEditor*> (x.get()); pe->setScale (1); pe->setMoreOpen (true); pump(); pe->updateLights(); shot (*x, dir.getChildFile ("more.png")); } set (id::mutate, 0); view (8, "drunken.png"); view (7, "glitch.png");
            p.loadFactoryPreset (11); set (id::mutate, 60); set (id::lfoSync, 1); head.ppq = 0; play (p, head, 70); std::unique_ptr<AudioProcessorEditor> x (p.createEditor()); x->setSize (1500, 1203); pump(); for (int i = 0; i < 20; ++i) dynamic_cast<PitchForkEditor*> (x.get())->updateLights(); shot (*x, dir.getChildFile ("mutate_free.png"));
            x.reset(); p.loadFactoryPreset (4); auto sp = [&p] (int m, int sh, int t, float d, int note) { p.setParam (id::mod (m, "Shape"), (float) sh); p.setParam (id::mod (m, "Target"), (float) t); p.setParam (id::mod (m, "Depth"), d); p.setParam (id::mod (m, "Rate"), milkshake::rateForBeats (milkshake::kNoteBeatsV1[note])); };
            sp (1, milkshake::Sine, tDepth, -.6f, 2); sp (2, milkshake::Wander, tFormant, .45f, 5); sp (3, milkshake::Hit, tDrive, .55f, 5); sp (4, milkshake::Random, tMutate, .4f, 8); p.setParam (id::modTo (1, tFormant), .2f); p.setParam (id::modTo (3, tMix), -.35f); sp (5, milkshake::Triangle, tModRate, .35f, 5); p.setParam (id::mod (4, "Depth"), .2f); p.setParam (id::mod (4, "Range"), 1); p.shakeOpen = true; head.ppq = 0;
            for (int g = 0; g < 2; ++g) { x.reset (p.createEditor()); auto* pe = dynamic_cast<PitchForkEditor*> (x.get()); pe->setScale (1); if (g) { std::function<void (Component*)> f = [&] (Component* c) { if (auto* q = dynamic_cast<ShakeScreen*> (c)) q->mouseDown (MouseEvent (Desktop::getInstance().getMainMouseSource(), { 200, 15 }, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, q, q, Time::getCurrentTime(), { 200, 15 }, Time::getCurrentTime(), 1, false)); for (auto* d : c->getChildren()) f (d); }; f (x.get()); }
                for (int i = 0; i < 80; ++i) { play (p, head, 3); pe->updateLights(); } shot (*x, dir.getChildFile (g ? "grid.png" : "shake.png")); if (g == 0) { p.setParam (id::mod (4, "On"), 0); std::function<void (Component*)> f = [&] (Component* c) { if (auto* q = dynamic_cast<ShakeScreen*> (c)) q->setMapping (2); for (auto* d : c->getChildren()) f (d); }; pe->updateLights(); f (x.get()); for (int i = 0; i < 12; ++i) pe->updateLights(); shot (*x, dir.getChildFile ("map.png")); p.setParam (id::mod (4, "On"), 1); pe->setDrawerOpen (true); } if (g == 0) { for (int l = 1; l <= 3; ++l) { pe->setLook (l); shot (*x, dir.getChildFile ("look" + String (l) + ".png")); } pe->setLook (1); } }
            {   // Felder hinter der Kurve
                Fields f; f.setBounds (0, 0, 1044, 188); f.setMode (Fields::calm); Image sheet (Image::ARGB, 1044, 196 * 6, true); Graphics sg (sheet); sg.fillAll (colours::display); int row = 0;
                auto draw = [&] { Graphics::ScopedSaveState save (sg); sg.addTransform (AffineTransform::translation (0, (float) (row++ * 196))); sg.reduceClipRegion (0, 0, 1044, 188); f.paintEntireComponent (sg, false); };
                auto calmDown = [&] { for (int i = 0; i < 300; ++i) f.tick (0, false); };
                auto peak = [&] (float centre, float v, float at) { calmDown(); f.step (centre, 1.0f / 16, v); float best = 0; for (int i = 0; i < 16; ++i) { f.tick (0, false); const float y = f.bounce (at * 1044); if (std::abs (y) > std::abs (best) && i < 7) best = y; } return best; };
                for (int i = 0; i < 400; ++i) f.tick (1, true); expect (std::abs (f.level (0) - 1) < .02f && ! f.bouncing(), "Huegel folgen dem Pitch"); for (int i = 0; i < 400; ++i) f.tick (0, true);
                const float up = peak (.5f, 1, .5f), mid = peak (.5f, .5f, .5f), down = peak (.5f, -1, .5f), away = peak (.5f, 1, .8f);
                std::printf ("Boden CALM: hoch %.1f, halb %.1f, tief %.1f, weit weg %.1f\n", up, mid, down, away);
                expect (up > 12 && up < 36 && mid > 5 && mid < up * .85f && down < -7 && down > -15 && std::abs (away) < 3, "Genau das Stueck unter dem Step federt, so stark wie der Pitch"); calmDown(); expect (! f.bouncing() && f.bounce (522) == 0, "Boden kommt zur Ruhe");
                f.setMode (Fields::lively); const float wild = peak (.5f, 1, .5f); expect (wild > up * 2.5f && wild < 188, "LIVELY federt staerker"); calmDown();
                for (int s = 0; s < 40; ++s) { const float x = ((float) (s % 16) + .5f) / 16, v = std::sin (x * 6.2832f); f.step (x, 1.0f / 16, v); for (int i = 0; i < 3; ++i) f.tick (v, true); if (s == 18 || s == 21 || s == 24 || s == 28 || s == 31) draw(); }
                float high = 188; for (int s = 0; s < 600; ++s) { f.step (((float) (s % 32) + .5f) / 32, 1.0f / 32, 1); f.tick (1, true); for (float x = 0; x < 1044; x += 12) { const float y = f.hill (2, x); expect (std::isfinite (y), "Boden bleibt endlich"); high = jmin (high, y); } } expect (high > 0, "Auch schnellste Raten bleiben im Display");
                f.shake(); f.tick (0, false); expect (f.bouncing(), "RANDOMIZE ruettelt alles durch"); for (int i = 0; i < 4; ++i) f.tick (0, false); draw();
                const File o = dir.getChildFile ("felder.png"); o.deleteFile(); FileOutputStream os (o); PNGImageFormat().writeImageToStream (sheet, os);
                const int was = p.fields; p.chooseFields (2); MemoryBlock mb; p.getStateInformation (mb); PitchForkProcessor z; z.chooseFields (0); z.setStateInformation (mb.getData(), (int) mb.getSize()); expect (z.fields == 2, "Felder im Projekt gespeichert"); PitchForkProcessor fresh; p.chooseFields (0); PitchForkProcessor next; expect (next.fields == 0, "Neue Instanz mit letzter Wahl"); p.chooseFields (was);
            }
            // Bilder fuer docs/screenshots: SIZE 100 % in 2-facher Aufloesung
            const auto docs = dir.getChildFile ("screenshots"); docs.createDirectory();
            for (int open = 0; open < 2; ++open)
            {
                x.reset(); p.shakeOpen = open > 0; for (int m = 1; m <= 8; ++m) p.setParam (id::mod (m, "On"), (float) open); head.ppq = 0; x.reset (p.createEditor()); auto* pe = dynamic_cast<PitchForkEditor*> (x.get()); pe->setScale ((float) PitchForkEditor::fullW / (float) PitchForkEditor::baseW); pe->setLook (1); pump();
                std::function<void (Component*)> walk = [&] (Component* c) { if (auto* q = dynamic_cast<CurveEditor*> (c)) q->updatePlayhead(); for (auto* d : c->getChildren()) walk (d); };
                for (int i = 0; i < (open ? 177 : 52); ++i) { play (p, head, 3); pe->updateLights(); walk (x.get()); }
                if (open) { shot (*x, docs.getChildFile ("milkshake.png")); break; }
                static const char* names[] = { "metall.png", "holz.png", "fell.png" };
                for (int l = 1; l <= 3; ++l) { pe->setLook (l); shot (*x, docs.getChildFile (names[l - 1])); }
            }
        }
    }
    p.setPlayHead (nullptr);
    boardAndKeys (dir);
    std::printf ("%d Fehler\n", fails);
    return fails ? 1 : 0;
}
