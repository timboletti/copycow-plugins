// Platine unter der Plakette: Klang, Speichern, Bedienung. Bilder nur mit Ordner
#pragma once
#include "CowTests.h"
inline void hoodTests (RusProcessor& p, Host& h, const File& dir)
{
    const double sr = 48000; p.look = 1; p.loadPreset (0); p.random.setSeed (3);
    Sound x (2, (int) (12 * sr)); x.clear(); Random q (5);
    for (int c = 0; c < 24; ++c) for (double f : { 220.0, 277.18, 329.63 }) { const double f2 = f * (c % 4 == 3 ? 1.122 : 1); for (int i = 0; i < (int) (0.3 * sr); ++i) { const int at = (int) (c * 0.375 * sr) + i; if (at < x.getNumSamples()) for (int s = 0; s < 2; ++s) for (int k = 1; k < 9; ++k) x.addSample (s, at, (float) (0.12 / k * std::sin (2 * cow::pi * f2 * k * i / sr) * std::exp (-i / (0.08 * sr)) * jmin (1.0, i / 90.0))); } }
    auto go = [&] (int mode, float noise) { p.hood.mode = mode; p.hood.noise = noise; h.ppq = 0; return run (p, h, x, sr, 256, true); }; const int late = [&] { p.prepareToPlay (sr, 256); return p.getLatencySamples(); }();
    auto level = [&] (const Sound& a) { return Decibels::gainToDecibels (a.getRMSLevel (0, (int) sr, a.getNumSamples() - (int) sr)); };
    const auto clean = go (0, 0); { const auto again = go (0, 0); float d = 0; for (int i = 0; i < clean.getNumSamples(); ++i) d = jmax (d, std::abs (clean.getSample (0, i) - again.getSample (0, i))); CHECK (d == 0, "CLEAN ist jedes Mal gleich"); }
    for (int m : { 1, 2 }) { const auto y = go (m, 0); const float d = level (y) - level (clean); CHECK (std::abs (d) < 2.5f, copycow::Hood::modeName (m) << " bleibt etwa gleich laut (" << d << " dB)"); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.5f, copycow::Hood::modeName (m) << " uebersteuert nicht"); }
    {   // Tiefschnitt: die Platine macht kein Rumpeln, dem Bass nimmt er nichts weg
        auto low = [&] (const Sound& a) { double s1 = 0, s2 = 0, e = 0; const double k = 1 - std::exp (-2 * cow::pi * 9 / sr); for (int i = 0; i < a.getNumSamples(); ++i) { s1 += (a.getSample (0, i) - s1) * k; s2 += (s1 - s2) * k; if (i > (int) sr) e += s2 * s2; } return toDb (std::sqrt (e / (a.getNumSamples() - sr))); };
        const double base = low (clean); for (int m : { 1, 2 }) { const double d = low (go (m, 1)); CHECK (d < jmax (base + 6, -62.0), copycow::Hood::modeName (m) << " mit NOISE rumpelt nicht (" << d << " dB, CLEAN " << base << " dB)"); }
        rus::RumbleCut cut; cut.prepare (sr); auto a = sine (sr, 2, 40, 0.5f); cut.run (a.getWritePointer (0), a.getWritePointer (1), a.getNumSamples(), true); const double d = toDb (a.getMagnitude (0, (int) sr, (int) sr / 2) / 0.5); CHECK (d > -0.6, "40 Hz bleiben da (" << d << " dB)");
    }
    { auto s = x; s.clear(); std::swap (x, s); const auto y = go (2, 1); std::swap (x, s); CHECK (y.getMagnitude (0, y.getNumSamples()) < 1.0e-5f, "NOISE schweigt ohne Musik (" << y.getMagnitude (0, y.getNumSamples()) << ")"); }
    { p.setParam ("on", 0); const auto y = go (2, 1); float d = 0; for (int i = (int) sr; i < y.getNumSamples(); ++i) d = jmax (d, std::abs (y.getSample (0, i) - x.getSample (0, i - late))); CHECK (d < 1.0e-6f, "ON aus: auch die Platine ist aus (" << d << ")"); p.setParam ("on", 1); }
    { p.hood.mode = 2; p.hood.noise = 0.4f; MemoryBlock b; p.getStateInformation (b); p.loadPreset (3); p.randomise(); CHECK (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets und RANDOM lassen die Platine in Ruhe"); p.hood.mode = 0; p.hood.noise = 0; p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (p.hood.mode == 2 && std::abs (p.hood.noise - 0.4f) < 1.0e-4f, "Platine kommt aus dem Projekt zurueck");
      auto xml = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("hoodMode"); xml->removeAttribute ("hoodNoise"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*xml, old); p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.hood.mode == 0 && p.hood.noise == 0, "Alte Projekte bleiben CLEAN"); }

    p.loadPreset (0); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RusEditor&> (*e); auto& b = he.hood; CHECK (! b.isVisible(), "Platine ist zu"); b.open(); CHECK (b.isVisible() && b.getBounds() == he.badge->getBounds(), "Platine geht auf, genau so gross wie die Plakette");
    const float kx = (float) b.getWidth() / b.width, ky = (float) b.getHeight() / b.height; auto at = [&] (float x_, float y_) { return Point<float> (x_ * kx, y_ * ky); };
    for (int m : { 1, 2, 0 }) { click (&b, at (64.0f + 105.0f * (float) m, 95), at (64.0f + 105.0f * (float) m, 95)); CHECK (p.hood.mode == m, "Klick auf " << copycow::Hood::modeName (m)); if (! dir.getFullPathName().isEmpty()) { b.setNoise ((float) m * 0.5f); save (dir.getChildFile ("platine" + String (m) + ".png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); } }
    b.setNoise (0); click (&b, at (388, 50), at (388, 50).translated (0, -85), true); CHECK (std::abs (p.hood.noise - 0.5f) < 0.03f, "NOISE laesst sich ziehen (" << p.hood.noise.load() << ")");
    he.updates.read (R"({"plugins":{"cow-rus":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); click (&b, at (100, 20), at (100, 20)); CHECK (! he.updates.isPanelShowing(), "Klick auf die Platine oeffnet nicht die Neuerungen"); he.updates.showPanel (true); CHECK (he.updates.isPanelShowing(), "Die Lampe zeigt sie weiter");
    b.close(); CHECK (! b.isVisible(), "Platine geht wieder zu"); p.hood.mode = 0; p.hood.noise = 0;
}

// Pfeiltasten und Rueckgaengig
inline void handTests (RusProcessor& p, const File& dir)
{
    auto wait = [] { MessageManager::getInstance()->runDispatchLoopUntil (450); }; p.look = 1; p.modOpen = false; p.loadPreset (0); wait(); p.history.reset(); CHECK (! p.history.canUndo() && ! p.history.canRedo(), "Am Anfang gibt es nichts zurueckzunehmen");
    std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RusEditor&> (*e); auto hit = [&] (float x, float y) { auto* c = he.content().getComponentAt (Point<int> ((int) x, (int) y)); const auto l = c->getLocalPoint (&he.content(), Point<float> (x, y)); click (c, l, l); he.arrows.select (dynamic_cast<copycow::ArrowTarget*> (c) ? c : nullptr); return c; };
    auto key = [&] (int code, int mods = 0) { return he.arrows.keyPressed (KeyPress (code, ModifierKeys (mods), 0), nullptr); };
    CHECK (! key (KeyPress::upKey), "Ohne Auswahl gehen Pfeile an die DAW");
    const float r0 = p.value ("sway"); hit (228, 498); CHECK (key (KeyPress::upKey) && std::abs (p.value ("sway") - r0 - 0.01f) < 1.0e-4f, "Pfeil hoch: 1 % mehr"); key (KeyPress::downKey, ModifierKeys::shiftModifier); CHECK (std::abs (p.value ("sway") - r0 - 0.009f) < 1.0e-4f, "Shift und Pfeil runter: 0.1 % weniger");
    CHECK (! key (KeyPress::spaceKey) && ! key (KeyPress::leftKey) && ! key ('z', ModifierKeys::commandModifier) && ! key (KeyPress::upKey, ModifierKeys::commandModifier), "Leertaste, links und Cmd gehen an die DAW");
    if (dir != File()) save (dir.getChildFile ("pfeile.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f));
    wait(); wait(); CHECK (p.history.undo() == "DEPTH" && std::abs (p.value ("sway") - r0) < 1.0e-4f, "UNDO nimmt schnelle Tastendruecke in einem Schritt zurueck"); CHECK (p.history.redo() == "DEPTH" && std::abs (p.value ("sway") - r0 - 0.009f) < 1.0e-4f, "REDO bringt sie wieder");
    wait(); wait(); p.history.reset(); auto all = [&p] { std::vector<float> v; for (auto* q : p.getParameters()) v.push_back (q->getValue()); return v; }; const auto one = all(); const auto name = p.presetName; p.loadPreset (7); wait(); const auto two = all(); p.randomise(); p.randomiseMods(); wait(); const auto three = all(); const auto rnd = p.presetName;
    CHECK (p.history.undo() == "WHOLE SOUND" && all() == two && p.presetName == p.presetTitle (7), "RANDOM ist ein Schritt"); p.history.undo(); CHECK (all() == one && p.presetName == name, "Preset ist ein Schritt, der Name kommt mit"); p.history.redo(); p.history.redo(); CHECK (all() == three && p.presetName == rnd && ! p.history.canRedo(), "Beides wieder vor");
    he.hood.open(); he.hood.setMode (2); wait(); p.history.undo(); CHECK (p.hood.mode == 0, "Auch die Platine"); he.hood.close(); p.history.reset(); p.setParam ("boing", 1); p.setParam ("boing", 0); wait(); CHECK (! p.history.canUndo(), "BOING zaehlt nicht als Schritt");
    p.history.reset(); p.apvts.getParameter ("mix")->setValueNotifyingHost (0.123f); wait(); CHECK (! p.history.canUndo(), "Automation der DAW zaehlt nicht"); p.setParam ("mix", 0.5f); wait(); MemoryBlock b; p.getStateInformation (b); p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (! p.history.canUndo(), "Ein geladenes Projekt faengt neu an");
    p.setParam ("mix", 0.6f); wait(); click (he.screen.get(), { 642, 19 }, { 642, 19 }); CHECK (std::abs (p.value ("mix") - 0.5f) < 1.0e-3f, "Klick auf den Pfeil im Display"); if (dir != File()) save (dir.getChildFile ("undo.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f));
    p.loadPreset (0); wait(); p.history.reset();
}
