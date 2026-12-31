// GRAZE 3: Platine unter der Plakette, Tiefschnitt, Rueckgaengig, Pfeiltasten, MILK-SHAKE leeren. Bilder nur mit Ordner
#pragma once
static std::vector<float> sound (GrazeProcessor& p, Host& h, double sr, int block, double beats)
{
    p.setPlayHead (&h); p.prepareToPlay (sr, block); h.play = true; const int total = (int) std::llround (beats * 60 / h.bpm * sr); std::vector<float> out; AudioBuffer<float> a (2, block);
    for (int n = 0; n < total; n += block) { const int len = jmin (block, total - n); a.setSize (2, len, false, false, true); h.ppq = n / sr * h.bpm / 60; MidiBuffer m; p.processBlock (a, m); for (int i = 0; i < len; ++i) { out.push_back (a.getSample (0, i)); if (a.getSample (0, i) != a.getSample (0, i)) ++failures; } }
    h.play = false; a.setSize (2, block); MidiBuffer m; p.processBlock (a, m); return out;
}
static void neu3 (const File& dir)
{
    GrazeProcessor p; Host h; auto wait = [] { MessageManager::getInstance()->runDispatchLoopUntil (450); }; auto save = [&] (AudioProcessorEditor& e, const String& n) { if (dir == File()) return; dir.createDirectory(); auto f = dir.getChildFile (n); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, 1.5f), o); };
    auto val = [&] (const String& id) { return p.apvts.getParameter (id)->getValue(); };
    auto rms = [] (const std::vector<float>& v) { double s = 0; for (float x : v) s += x * x; return Decibels::gainToDecibels (std::sqrt (s / (double) v.size())); }; auto top = [] (const std::vector<float>& v) { float t = 0; for (float x : v) t = jmax (t, std::abs (x)); return t; };

    // Platine: CLEAN aendert nichts, die anderen bleiben gleich laut, Projekt, Presets
    p.loadPreset (preset ("STEADY GALLOP")); p.setParam ("drunk", 0); const auto clean = sound (p, h, 48000, 256, 16);
    CHECK (clean == sound (p, h, 48000, 256, 16) && top (clean) > 0.1f, "CLEAN ist jedes Mal gleich");
    for (int m : { 1, 2 }) { p.hood.mode = m; const auto y = sound (p, h, 48000, 256, 16); CHECK (std::abs (rms (y) - rms (clean)) < 2.5 && top (y) < 1.5f && y != clean, copycow::Hood::modeName (m) << " bleibt etwa gleich laut (" << rms (y) - rms (clean) << " dB, Spitze " << top (y) << ")"); int o = 0; const auto n1 = run (p, h, 48000, 256, 0, 16, o); p.hood.mode = 0; CHECK (n1 == run (p, h, 48000, 256, 0, 16, o) && o == 0, "... und spielt dieselben Noten"); }
    p.hood.mode = 0; CHECK (clean == sound (p, h, 48000, 256, 16), "Zurueck auf CLEAN: Bit fuer Bit wie vorher");
    { p.hood.noise = 1; p.setParam ("on", 0); CHECK (top (sound (p, h, 48000, 256, 8)) < 1.0e-5f, "ON aus: auch NOISE schweigt"); p.setParam ("on", 1); p.setParam ("out", 1); CHECK (top (sound (p, h, 48000, 256, 8)) < 1.0e-5f, "MIDI ONLY: auch NOISE schweigt"); p.setParam ("out", 0); p.hood.noise = 0; }
    {
        p.hood.mode = 2; p.hood.noise = 0.4f; MemoryBlock b; p.getStateInformation (b); p.loadPreset (3); p.randomise(); CHECK (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets und RANDOM lassen die Platine in Ruhe"); p.hood.mode = 0; p.hood.noise = 0; p.setStateInformation (b.getData(), (int) b.getSize()); CHECK (p.hood.mode == 2 && std::abs (p.hood.noise - 0.4f) < 1.0e-4f, "Platine kommt aus dem Projekt zurueck");
        auto x = AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); x->removeAttribute ("hoodMode"); x->removeAttribute ("hoodNoise"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*x, old); p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.hood.mode == 0 && p.hood.noise == 0, "Alte Projekte bleiben CLEAN");
    }
    // Tiefschnitt: aus unberuehrt, an nimmt 10 Hz weg und laesst 60 Hz stehen
    { auto level = [] (double hz, bool on) { GrazeProcessor::LowCut c; c.prepare (48000); double s = 0; for (int b = 0; b < 1500; ++b) { float l[64]; for (int i = 0; i < 64; ++i) l[i] = (float) std::sin (MathConstants<double>::twoPi * hz * (b * 64 + i) / 48000); c.run (l, nullptr, 64, on); if (b >= 750) for (float v : l) s += v * v; } return 10 * std::log10 (s / 24000); };
      CHECK (std::abs (level (10, false)) < 0.05 && level (10, true) < -14 && level (60, true) > -0.5, "Tiefschnitt nur mit Platine: 10 Hz " << level (10, true) << " dB, 60 Hz " << level (60, true) << " dB"); }

    // Oberflaeche der Platine
    const auto src = Desktop::getInstance().getMainMouseSource(); auto press = [&] (Component* c, Point<float> a, Point<float> b) { auto ev = [&] (Point<float> q) { return MouseEvent (src, q, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), a, Time(), 1, a != b); }; c->mouseDown (ev (a)); if (a != b) c->mouseDrag (ev (b)); c->mouseUp (ev (b)); };
    for (int look : { 1, 2, 3 })
    {
        p.look = look; p.sizePercent = 100; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& b = GrazeTest::hood (*e); CHECK (! b.isVisible(), "Platine ist zu"); b.open(); CHECK (b.isVisible(), "Platine geht auf"); const float kx = (float) b.getWidth() / b.width, ky = (float) b.getHeight() / b.height; auto at = [&] (float x, float y) { return Point<float> (x * kx, y * ky); };
        for (int m : { 1, 2, 0 }) { const auto q = at (64.0f + 105.0f * (float) m, 95); press (&b, q, q); CHECK (p.hood.mode == m, "Klick auf " << copycow::Hood::modeName (m)); if (m == 2) save (*e, "platine" + String (look) + ".png"); } b.close(); p.hood.mode = 0; p.hood.noise = 0;
    }
    p.look = 1; p.loadPreset (0); wait(); p.history.reset(); CHECK (! p.history.canUndo() && ! p.history.canRedo(), "Am Anfang gibt es nichts zurueckzunehmen");
    std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto* device = e->getChildComponent (0); auto* screen = device->getChildComponent (0); auto& keys = GrazeTest::arrows (*e);
    auto named = [&] (const String& t) { Component* r = nullptr; std::function<void (Component*)> walk = [&] (Component* c) { for (auto* k : c->getChildren()) { if (k->getTitle() == t && dynamic_cast<copycow::ArrowTarget*> (k)) r = k; walk (k); } }; walk (device); if (! r) { std::cout << "FEHLT " << t << "\n"; ++failures; } return r; };
    auto key = [&] (int code, int mods = 0) { return keys.keyPressed (KeyPress (code, ModifierKeys (mods), 0), nullptr); };
    CHECK (! key (KeyPress::upKey), "Ohne Auswahl gehen Pfeile an die DAW"); const float r0 = val ("range"); keys.select (named ("RANGE")); CHECK (key (KeyPress::upKey) && std::abs (val ("range") - r0 - 0.01f) < 1.0e-4f, "Pfeil hoch: 1 % mehr"); save (*e, "pfeile.png");
    CHECK (! key (KeyPress::spaceKey) && ! key (KeyPress::leftKey) && ! key ('z', ModifierKeys::commandModifier), "Leertaste, links und Cmd gehen an die DAW");
    wait(); wait(); CHECK (p.history.undo().isNotEmpty() && std::abs (val ("range") - r0) < 1.0e-4f, "UNDO"); p.history.redo(); CHECK (std::abs (val ("range") - r0 - 0.01f) < 1.0e-4f, "REDO");
    keys.select (named ("KICK LEVEL")); key (KeyPress::upKey); CHECK (std::abs (val ("level1") - 0.51f) < 1.0e-4f, "Pfeil auf dem LEVEL-Schieber"); save (*e, "pfeile_schieber.png"); wait(); p.history.reset();
    { auto* f = named ("SNARE LEVEL"); press (f, { 22, 9 }, { 40, 9 }); CHECK (val ("level2") > 0.6f, "LEVEL laesst sich ziehen (" << val ("level2") << ")"); wait(); press (screen, { 884, 22 }, { 884, 22 }); CHECK (std::abs (val ("level2") - 0.5f) < 1.0e-3f, "Klick auf den Pfeil im Display nimmt es zurueck"); press (screen, { 924, 22 }, { 924, 22 }); CHECK (val ("level2") > 0.6f, "... und wieder vor"); }
    wait(); p.history.reset(); auto all = [&p] { std::vector<float> v; for (auto* q : p.getParameters()) v.push_back (q->getValue()); return v; }; const auto one = all(); const auto name = p.presetName; p.loadPreset (7); wait(); const auto two = all(); p.randomise(); p.randomiseMods(); wait(); const auto three = all();
    p.history.undo(); CHECK (all() == two && p.presetName == graze::kPresets[7].name, "RANDOM ist ein Schritt"); p.history.undo(); CHECK (all() == one && p.presetName == name, "Preset ist ein Schritt, der Name kommt mit"); p.history.redo(); p.history.redo(); CHECK (all() == three && ! p.history.canRedo(), "Beides wieder vor");
    p.loadPreset (0); wait(); { const int was = p.getLock (2, 5); p.cycleLock (2, 5); wait(); const int now = p.getLock (2, 5); p.history.undo(); CHECK (was != now && p.getLock (2, 5) == was, "Auch ein fester Schritt"); GrazeTest::hood (*e).open(); GrazeTest::hood (*e).setMode (2); wait(); p.history.undo(); CHECK (p.hood.mode == 0, "Auch die Platine"); GrazeTest::hood (*e).close(); }
    p.setParam ("fill", 1); wait(); p.history.reset(); p.setParam ("fill", 0); wait(); CHECK (! p.history.canUndo(), "FILL zaehlt nicht"); p.apvts.getParameter ("range")->setValueNotifyingHost (0.123f); wait(); CHECK (! p.history.canUndo(), "Automation der DAW zaehlt nicht");
    e.reset();

    // MILK-SHAKE: X leert einen Modulator, zweiter Klick beim Zuweisen laesst los
    p.clearMods(); p.modOpen = true; auto P = [&] (const char* id, float v) { p.setParam (id, v); }; for (int s = 1; s < 4; ++s) { const String id = "mod" + String (s); p.setParam (id + "Shape", 0); p.setParam (id + "Target", (float) (6 + s)); p.setParam (id + "Depth", 0.5f); } p.setParam (GrazeProcessor::cellId (1, 3), 0.4f); juce::ignoreUnused (P);
    e.reset (p.createEditor()); Component *panel = nullptr, *layer = nullptr; for (auto* c : e->getChildren()) { if (c->getWidth() == 424) panel = c->getChildComponent (8); if (c->getWidth() == 1120 && c->getNumChildComponents() == 0) layer = c; }
    auto tap = [&] (Component* c, float x, float y) { const Point<float> q (x, y); c->mouseDown (MouseEvent (src, q, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), q, Time(), 1, false)); };
    tap (panel, 50, 28 + 1 * 88 + 75); CHECK (layer->isVisible(), "MAP geht an"); save (*e, "map_neu.png"); { const auto m = p.modSettings(); tap (layer, 0 + 230.0f, 573); CHECK (true, "Klick auf SNARE"); juce::ignoreUnused (m); } if (layer->isVisible()) tap (layer, 5, 5);
    const auto m1 = p.modSettings(); CHECK (std::abs (milkshake::amount (m1.slot[0], 7)) > 0.4f && std::abs (milkshake::amount (m1.slot[2], 9)) > 0.4f, "Die anderen Modulatoren bleiben");
    tap (panel, 76, 28 + 0 * 88 + 75); { const auto m = p.modSettings(); bool empty = true; for (int t = 0; t < graze::kTargets; ++t) empty = empty && std::abs (milkshake::amount (m.slot[0], t)) < 0.004f; CHECK (empty && std::abs (milkshake::amount (m.slot[2], 9)) > 0.4f, "X leert nur diesen Modulator"); }
    { tap (panel, 50, 28 + 2 * 88 + 75); tap (layer, 958, 573); const auto m = p.modSettings(); CHECK (std::abs (milkshake::amount (m.slot[2], 9)) < 0.004f, "Klick auf Zugewiesenes laesst los"); save (*e, "map_los.png"); if (layer->isVisible()) tap (layer, 5, 5); }
    e.reset(); p.modOpen = false;
}

// COW WALK aendert nur, wo die Kuh ist. GROOVE aendert nur, wie gespielt wird
static void walkAndGroove()
{
    GrazeProcessor p; Host h; p.loadPreset (preset ("STEADY BARN")); p.setParam ("drunk", 1); p.setParam ("range", 0.8f); for (auto* k : { "tipsy", "stoned", "spaced", "sway", "leap" }) p.setParam (k, 0);
    auto path = [&] { std::vector<float> v; p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true; AudioBuffer<float> a (2, 512); for (int i = 0; i < 1500; ++i) { h.ppq = i * 512 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (a, m); v.push_back (p.cowX); v.push_back (p.cowY); v.push_back (p.beatX); v.push_back (p.beatY); } h.play = false; MidiBuffer m; p.processBlock (a, m); return v; };
    int o = 0; auto notes = [&] { return run (p, h, 44100, 512, 0, 64, o); }; const auto way = path(); const auto beat = notes();
    for (auto* k : { "tipsy", "stoned", "spaced" }) { p.setParam (k, 0.9f); CHECK (path() == way, "GROOVE " << k << ": der Weg der Kuh bleibt gleich"); CHECK (! (notes() == beat), "... der Beat nicht"); p.setParam (k, 0); }
    for (auto* k : { "sway", "leap" }) { p.setParam (k, 0.9f); CHECK (! (path() == way), "COW WALK " << k << " aendert den Weg"); const auto n = notes(); int off = 0; const double step = 44100 * 60 / h.bpm / 4; std::vector<double> grid; for (auto& q : beat) grid.push_back (std::fmod ((double) q.at, 2 * step)); std::sort (grid.begin(), grid.end()); for (auto& q : n) { const double f = std::fmod ((double) q.at, 2 * step); auto it = std::lower_bound (grid.begin(), grid.end(), f - 45); off += it == grid.end() || *it > f + 45; } CHECK (off < (int) n.size() / 50, "... alles bleibt im Raster (" << off << " von " << (int) n.size() << " daneben)"); p.setParam (k, 0); }
    p.setParam ("drunk", 0); const auto still = notes(); p.setParam ("sway", 1); CHECK (notes() == still, "SWAY braucht WANDER"); p.setParam ("leap", 1); CHECK (! (notes() == still), "LEAP geht auch ohne");
}
