// Platine unter der Plakette: Klang, Speichern, Bedienung. Bilder nur mit Ordner
#pragma once
#include "CowTests.h"
inline double rumble (const Sound& a, double sr) { cow::Svf s; cow::Coef k; k.set (12, sr, 0.7071); double e = 1.0e-18, lo, mid, hi; for (int i = 0; i < a.getNumSamples(); ++i) { s.tick (a.getSample (0, i), k, lo, mid, hi); if (i > sr) e += lo * lo; } return 10 * std::log10 (e / a.getNumSamples()); }
inline void hoodTests (RumiProcessor& p, Host& h, const File& dir)
{
    const double sr = 48000; p.look = 1; p.loadPreset (0); p.random.setSeed (3);
    p.setParam ("gulp", 0.5f); Sound x (2, (int) (12 * sr)); x.clear(); Random q (5);
    for (int c = 0; c < 24; ++c) for (double f : { 220.0, 277.18, 329.63 }) { const double f2 = f * (c % 4 == 3 ? 1.122 : 1); for (int i = 0; i < (int) (0.3 * sr); ++i) { const int at = (int) (c * 0.375 * sr) + i; if (at < x.getNumSamples()) for (int s = 0; s < 2; ++s) for (int k = 1; k < 9; ++k) x.addSample (s, at, (float) (0.12 / k * std::sin (2 * cow::pi * f2 * k * i / sr) * std::exp (-i / (0.08 * sr)) * jmin (1.0, i / 90.0))); } }
    auto go = [&] (int mode, float noise) { p.hood.mode = mode; p.hood.noise = noise; h.ppq = 0; return run (p, h, x, sr, 256, true); };
    auto level = [&] (const Sound& a) { return Decibels::gainToDecibels (a.getRMSLevel (0, (int) sr, a.getNumSamples() - (int) sr)); };
    const auto clean = go (0, 0); { const auto again = go (0, 0); float d = 0; for (int i = 0; i < clean.getNumSamples(); ++i) d = jmax (d, std::abs (clean.getSample (0, i) - again.getSample (0, i))); CHECK (d == 0, "CLEAN ist jedes Mal gleich"); }
    for (int m : { 1, 2 }) { const auto y = go (m, 0); const float d = level (y) - level (clean); CHECK (std::abs (d) < 2.5f, copycow::Hood::modeName (m) << " bleibt etwa gleich laut (" << d << " dB)"); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.5f, copycow::Hood::modeName (m) << " uebersteuert nicht"); }
    { auto s = x; s.clear(); std::swap (x, s); const auto y = go (2, 1); std::swap (x, s); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.0e-5f, "NOISE schweigt ohne Musik (" << y.getMagnitude (0, y.getNumSamples()) << ")"); }
    { p.setParam ("on", 0); const auto y = go (2, 1); float d = 0; for (int i = (int) sr; i < y.getNumSamples(); ++i) d = jmax (d, std::abs (y.getSample (0, i) - x.getSample (0, i))); CHECK (d < 1.0e-6f, "ON aus: auch die Platine ist aus (" << d << ")"); p.setParam ("on", 1); }
    { p.hood.mode = 2; p.hood.noise = 0.4f; MemoryBlock b; p.getStateInformation (b); p.loadPreset (3); p.randomise(); CHECK (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets und RANDOM lassen die Platine in Ruhe"); p.hood.mode = 0; p.hood.noise = 0; p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (p.hood.mode == 2 && std::abs (p.hood.noise - 0.4f) < 1.0e-4f, "Platine kommt aus dem Projekt zurueck");
      auto xml = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("hoodMode"); xml->removeAttribute ("hoodNoise"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*xml, old); p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.hood.mode == 0 && p.hood.noise == 0, "Alte Projekte bleiben CLEAN"); }

    for (int m : { 1, 2 }) { const double r = rumble (go (m, 1), sr); CHECK (r < -50, copycow::Hood::modeName (m) << ": unter 12 Hz kommt nichts raus (" << String (r, 1) << " dB, CLEAN " << String (rumble (clean, sr), 1) << " dB)"); }
    p.loadPreset (0); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RumiEditor&> (*e); auto& b = he.hood; CHECK (! b.isVisible(), "Platine ist zu"); b.open(); CHECK (b.isVisible() && b.getBounds() == he.badge->getBounds(), "Platine geht auf, genau so gross wie die Plakette");
    const float kx = (float) b.getWidth() / b.width, ky = (float) b.getHeight() / b.height; auto at = [&] (float x_, float y_) { return Point<float> (x_ * kx, y_ * ky); };
    for (int m : { 1, 2, 0 }) { click (&b, at (64.0f + 105.0f * (float) m, 95), at (64.0f + 105.0f * (float) m, 95)); CHECK (p.hood.mode == m, "Klick auf " << copycow::Hood::modeName (m)); if (! dir.getFullPathName().isEmpty()) { b.setNoise ((float) m * 0.5f); save (dir.getChildFile ("platine" + String (m) + ".png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); } }
    b.setNoise (0); click (&b, at (388, 50), at (388, 50).translated (0, -85), true); CHECK (std::abs (p.hood.noise - 0.5f) < 0.03f, "NOISE laesst sich ziehen (" << p.hood.noise.load() << ")");
    he.updates.read (R"({"plugins":{"rumi-nate":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); click (&b, at (100, 20), at (100, 20)); CHECK (! he.updates.isPanelShowing(), "Klick auf die Platine oeffnet nicht die Neuerungen"); he.updates.showPanel (true); CHECK (he.updates.isPanelShowing(), "Die Lampe zeigt sie weiter");
    b.close(); CHECK (! b.isVisible(), "Platine geht wieder zu"); p.hood.mode = 0; p.hood.noise = 0;
}

// Pfeiltasten, Rueckgaengig, Preset-Pfeile
inline void handTests (RumiProcessor& p, const File& dir)
{
    auto wait = [] { MessageManager::getInstance()->runDispatchLoopUntil (450); }; p.look = 1; p.modOpen = false; p.motion = true; p.sizePercent = 100; p.loadPreset (0); wait(); p.history.reset(); CHECK (! p.history.canUndo() && ! p.history.canRedo(), "Am Anfang gibt es nichts zurueckzunehmen");
    std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RumiEditor&> (*e); auto hit = [&] (float x, float y) { auto* c = he.content().getComponentAt (Point<int> ((int) x, (int) y)); const auto l = c->getLocalPoint (&he.content(), Point<float> (x, y)); click (c, l, l); he.arrows.select (dynamic_cast<copycow::ArrowTarget*> (c) ? c : nullptr); return c; };
    auto key = [&] (int code, int mods = 0) { return he.arrows.keyPressed (KeyPress (code, ModifierKeys (mods), 0), nullptr); }; auto look = [&] (const char* n) { if (dir != File()) save (dir.getChildFile (n), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); };
    CHECK (! key (KeyPress::upKey), "Ohne Auswahl gehen Pfeile an die DAW");
    const float r0 = p.value ("belly"); hit (446, 540); key (KeyPress::upKey); const float r1 = p.value ("belly"); CHECK (r1 > r0 && r1 <= r0 + 0.0101f, "Pfeil hoch: 1 % mehr"); key (KeyPress::downKey, ModifierKeys::shiftModifier); const float r2 = p.value ("belly"); CHECK (std::abs (r2 - r1 + 0.001f) < 1.0e-4f, "Shift und Pfeil runter: 0.1 % weniger");
    CHECK (! key (KeyPress::spaceKey) && ! key (KeyPress::leftKey) && ! key ('z', ModifierKeys::commandModifier) && ! key (KeyPress::upKey, ModifierKeys::commandModifier), "Leertaste, links und Cmd gehen an die DAW"); look ("pfeile.png");
    wait(); wait(); CHECK (p.history.undo() == "BELLY" && std::abs (p.value ("belly") - r0) < 1.0e-4f, "UNDO nimmt schnelle Tastendruecke in einem Schritt zurueck"); CHECK (p.history.redo() == "BELLY" && std::abs (p.value ("belly") - r2) < 1.0e-4f, "REDO bringt sie wieder"); he.arrows.select (nullptr);
    wait(); wait(); p.history.reset(); auto all = [&p] { std::vector<float> v; for (auto* q : p.getParameters()) v.push_back (q->getValue()); return v; }; const auto one = all(); const auto name = p.presetName; p.loadPreset (7); wait(); const auto two = all(); p.randomise(); p.randomiseMods(); wait(); const auto three = all(); const auto rnd = p.presetName;
    CHECK (p.history.undo() == "WHOLE SOUND" && all() == two && p.presetName == p.presetTitle (7), "RANDOM ist ein Schritt"); p.history.undo(); CHECK (all() == one && p.presetName == name, "Preset ist ein Schritt, der Name kommt mit"); p.history.redo(); p.history.redo(); CHECK (all() == three && p.presetName == rnd && ! p.history.canRedo(), "Beides wieder vor");
    he.hood.open(); he.hood.setMode (2); wait(); p.history.undo(); CHECK (p.hood.mode == 0, "Auch die Platine"); he.hood.close();
    p.history.reset(); p.setParam ("tip", 1); p.setParam ("tip", 0); wait(); CHECK (! p.history.canUndo(), "Umkippen zaehlt nicht"); p.apvts.getParameter ("gulp")->setValueNotifyingHost (0.123f); wait(); CHECK (! p.history.canUndo(), "Automation der DAW zaehlt nicht"); p.setParam ("gulp", 0.5f); wait(); MemoryBlock b; p.getStateInformation (b); p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (! p.history.canUndo(), "Ein geladenes Projekt faengt neu an");
    p.setParam ("gulp", 0.6f); wait(); click (he.screen.get(), { 1056, 18 }, { 1056, 18 }); CHECK (std::abs (p.value ("gulp") - 0.5f) < 1.0e-3f, "Klick auf UNDO im Display"); look ("undo.png"); click (he.screen.get(), { 1096, 18 }, { 1096, 18 }); CHECK (std::abs (p.value ("gulp") - 0.6f) < 1.0e-3f, "Klick auf REDO im Display");
    p.loadPreset (4); for (int i = 0; i < 3; ++i) click (he.screen.get(), { 48, 20 }, { 48, 20 }); CHECK (p.presetIndex == 7, "> blaettert, ohne dass die Maus sich bewegt"); click (he.screen.get(), { 20, 20 }, { 20, 20 }); CHECK (p.presetIndex == 6, "< blaettert zurueck");
    {   // MILK-SHAKE: weiss, loslassen, X, jeder bewegt jeden
        p.clearMods(); he.setMapping (2); he.assign (rumi::Belly, false); CHECK (std::abs (p.modSettings().slot[2].depth) > 0.3f && p.modSettings().slot[2].target == rumi::Belly, "MAP weist BELLY zu"); he.setMapping (2); he.assign (rumi::Belly, false); CHECK (std::abs (p.modSettings().slot[2].depth) < 0.004f, "Noch einmal klicken laesst los");
        he.setMapping (2); he.assign (p.numOwn + 5, false); CHECK (p.targets[p.modSettings().slot[2].target] == "MOD6 RATE", "Modulator 3 bewegt RATE von 6"); p.setParam ("mod6Depth", 0.5f); he.clearSlot (2); CHECK (std::abs (p.modSettings().slot[2].depth) < 0.004f && std::abs (p.modSettings().slot[5].depth - 0.5f) < 0.01f, "X leert nur den einen"); p.clearMods();
    }
    p.loadPreset (0); wait(); p.history.reset();
}

// Projekt aus 1.4.3 und aelter: NEXT RATE, NEXT DEPTH und 16 Notenwerte werden umgerechnet
inline void oldProjects (RumiProcessor& p)
{
    p.loadPreset (0); MemoryBlock b; p.getStateInformation (b); auto xml = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("shake"); xml->removeAttribute ("hoodMode");
    auto set = [&] (const String& id, double v) { for (auto* c : xml->getChildIterator()) if (c->getStringAttribute ("id") == id) { c->setAttribute ("value", v); return; } auto* c = xml->createNewChildElement ("PARAM"); c->setAttribute ("id", id); c->setAttribute ("value", v); };
    Array<XmlElement*> gone; for (auto* c : xml->getChildIterator()) if (c->getStringAttribute ("id").contains ("ToMOD")) gone.add (c); for (auto* c : gone) xml->removeChildElement (c, true);
    set ("mod1Target", 15); set ("mod1Depth", 0.5); set ("mod1Sync", 1); set ("mod1Rate", 9.0 / 15); set ("mod8Target", 16); set ("mod8Depth", -0.3); set ("mod3ToNEXTDEPTH", 0.25); set ("mod4Sync", 0); set ("mod4Rate", 0.4); MemoryBlock old; AudioProcessor::copyXmlToBinary (*xml, old); p.setStateInformation (old.getData(), (int) old.getSize());
    const auto m = p.modSettings(); CHECK (p.targets[m.slot[0].target] == "MOD2 RATE" && p.targets[m.slot[7].target] == "MOD1 DEPTH", "Altes Projekt: NEXT RATE und NEXT DEPTH zeigen auf denselben Modulator"); CHECK (std::abs (milkshake::kNoteBeats[milkshake::noteIndex (m.slot[0].rate)] - milkshake::kNoteBeatsV1[9]) < 1.0e-9, "Altes Projekt: dieselbe Note"); CHECK (std::abs (p.value ("mod3ToMOD4DEPTH") - 0.25f) < 1.0e-4f && std::abs (m.slot[3].rate - 0.4f) < 1.0e-4f, "Altes Projekt: Nebenziel und FREE bleiben");
    p.getStateInformation (b); p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (p.targets[p.modSettings().slot[0].target] == "MOD2 RATE" && approximatelyEqual (p.modSettings().slot[0].rate, m.slot[0].rate), "Umgerechnet wird nur einmal");
    { RumiProcessor q; MemoryBlock s; q.getStateInformation (s); CHECK (! AudioProcessor::getXmlFromBinary (s.getData(), (int) s.getSize())->hasAttribute ("motion"), "COWS steht erst im Projekt, wenn jemand schaltet"); }
    p.clearMods(); p.loadPreset (0);
}
