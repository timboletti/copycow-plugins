// Uses the interface like a person would (real mouse events on the real components),
// checks what arrives in the plugin and saves pictures: <name>_*.png
#include "../Source/PluginEditor.h"
#include <cstdio>
#include <set>

using namespace copycow;

struct Transport final : juce::AudioPlayHead
{
    double ppq = 0; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override
    { PositionInfo p; p.setBpm (120.0); p.setPpqPosition (ppq); p.setIsPlaying (playing); return p; }
};

static bool save (juce::Component& c, const juce::String& name)
{
    const auto file = juce::File::getCurrentWorkingDirectory().getChildFile (name);
    file.deleteFile();
    juce::FileOutputStream out (file);
    return juce::PNGImageFormat().writeImageToStream (c.createComponentSnapshot (c.getLocalBounds(), true, 2.0f), out);
}

static juce::MouseEvent mouse (juce::Component& c, juce::Point<float> p, juce::Point<float> down, bool dragged)
{
    const auto now = juce::Time::getCurrentTime();
    return { juce::Desktop::getInstance().getMainMouseSource(), p, juce::ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, &c, &c, now, down, now, 1, dragged };
}
static void drag (juce::Component& c, juce::Point<float> from, juce::Point<float> to)
{
    c.mouseDown (mouse (c, from, from, false));
    if (from != to) c.mouseDrag (mouse (c, to, from, true));
    c.mouseUp (mouse (c, to, from, from != to));
}
static void click (juce::Component& c, juce::Point<float> p) { drag (c, p, p); }

/** Plays and moves the display along, 30 pictures a second. */
struct Player
{
    MooseqProcessor& p; Transport& t; MooseqEditor* e;
    juce::AudioBuffer<float> audio { 2, 512 }; juce::MidiBuffer midi; int blocks = 0; float peak = 0; std::vector<int> notes;
    Player (MooseqProcessor& a, Transport& b, MooseqEditor* c = nullptr) : p (a), t (b), e (c) {}
    void operator() (int n) { for (int i = 0; i < n; ++i) { p.processBlock (audio, midi); for (auto m : midi) if (m.getMessage().isNoteOn()) notes.push_back (m.getMessage().getNoteNumber()); midi.clear(); peak = juce::jmax (peak, audio.getMagnitude (0, 512)); if (t.playing) t.ppq += 512.0 / 24000.0; if (e != nullptr && ++blocks % 3 == 0) { e->panel.refresh (false); if (e->drawer.isVisible()) e->drawer.refresh (false); } } }
    void chord (std::initializer_list<int> keys, bool on = true) { for (int n : keys) midi.addEvent (on ? juce::MidiMessage::noteOn (1, n, (juce::uint8) 100) : juce::MidiMessage::noteOff (1, n), 0); }
};

/** The pictures for docs/screenshots: the real interface while playing, at twice its size. */
static int screenshots (const juce::String& folder)
{
    MooseqProcessor p;
    p.look = 1; p.sizePercent = 100;
    Transport transport;
    p.setPlayHead (&transport);
    p.setRateAndBufferSizeDetails (48000, 512);
    p.prepareToPlay (48000, 512);
    MooseqEditor editor (p);
    editor.setVisible (true);
    Player run { p, transport, &editor };
    const auto press = [&] (const char* title) { for (auto* c : editor.panel.getChildren()) if (c->getTitle() == title) dynamic_cast<juce::Button*> (c)->onClick(); };
    const auto mood = [&] (float drunk, float stoned, float spaced, float wild) { p.setValue ("drunk", drunk); p.setValue ("stoned", stoned); p.setValue ("spaced", spaced); p.setValue ("wild", wild); };

    run.chord ({ 45, 57, 64, 72 });
    p.loadPreset (presets::find ("TIPSY CHILI")); p.setValue ("marbles", 30); run (423);
    bool ok = save (editor, folder + "/metall.png");
    press ("Wood");    p.toggleSleep (1); p.treat (3, chili); mood (1, 0, 0, 30); run (330); ok = save (editor, folder + "/holz.png") && ok;
    press ("Cowhide"); p.toggleSleep (1); mood (0, 1, 0, 40); run.chord ({ 76, 81 }); run (900); ok = save (editor, folder + "/fell.png") && ok;
    press ("Metal");   mood (1, 1, 1, 70); run (290); ok = save (editor, folder + "/totally_gone.png") && ok;
    mood (0, 0, 1, 20);
    p.selectShake (ShakeBank::numFactory() - 1);
    MooseqProcessor::change (p.modParameter (3, MooseqProcessor::modRange), 2);
    editor.panel.mod.onClick();
    p.sizePercent = 100;                    // opening may have picked a smaller size for this screen
    press ("Metal");
    run (402);
    return save (editor, folder + "/milkshake.png") && ok ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--screenshots")
        return screenshots (argv[2]);
    const juce::String name = argc > 1 ? argv[1] : "ui";
    int failures = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); failures += ok ? 0 : 1; };

    MooseqProcessor p;
    p.look = 1; p.sizePercent = 100;
    Transport transport;
    p.setPlayHead (&transport);
    p.setRateAndBufferSizeDetails (48000, 512);
    p.prepareToPlay (48000, 512);
    const auto value = [&] (const char* id) { return p.value (id); };
    const auto set = [&] (const char* id, float v) { p.setValue (id, v); };

    MooseqEditor editor (p);
    editor.setVisible (true);   // hidden components don't take clicks
    Player run { p, transport, &editor };
    auto& panel = editor.panel;
    auto& screen = panel.screen;
    using H = HerdScreen;
    auto find = [&] (const juce::String& title) -> juce::Component* { for (auto* c : panel.getChildren()) if (c->getTitle() == title) return c; return nullptr; };
    const auto button = [&] (const char* title) { return dynamic_cast<juce::Button*> (find (title)); };
    const auto slot = [] (int i) { return H::slotCentre (i); };
    const auto cow = [&] (int place) { return juce::Point<float> (H::cowX (place, p.view.cows), 120); };
    const auto belt = [&] { std::vector<int> v; for (int i = 0; i < numSteps; ++i) v.push_back (p.foods (i)); return v; };

    // --- every control is there, clickable where it is drawn, and does its job
    struct Place { const char* title; int x, y; };
    bool all = true;
    for (auto& w : { Place { "Arp", 112, 602 }, { "Rate", 232, 602 }, { "Skip Muted", 352, 602 }, { "Climb", 112, 696 }, { "Gate", 232, 696 }, { "Swing", 352, 696 }, { "Wild", 512, 628 }, { "Marbles", 628, 600 }, { "Memory", 628, 696 }, { "Drunk", 718, 602 }, { "Stoned", 798, 602 }, { "Spaced Out", 884, 602 },
                     { "Keep", 752, 698 }, { "Random", 852, 698 }, { "Mod", 900, 785 }, { "Smaller", 108, 785 }, { "Larger", 140, 785 }, { "Metal", 483, 785 }, { "Wood", 515, 785 }, { "Cowhide", 547, 785 } })
        if (find (w.title) == nullptr || panel.getComponentAt (w.x, w.y) != find (w.title)) { all = false; std::printf ("      %s\n", w.title); }
    check (all, "all 20 controls are clickable where they are drawn");
    if (! all) return 1;
    for (auto [title, id, v] : { std::tuple { "Arp", "order", 3.0 }, { "Rate", "rate", 10.0 }, { "Climb", "climb", 3.0 }, { "Gate", "gate", 80.0 }, { "Swing", "swing", 12.0 }, { "Wild", "wild", 45.0 }, { "Marbles", "marbles", 55.0 }, { "Memory", "memory", 20.0 } })
    {
        dynamic_cast<juce::Slider*> (find (title))->setValue (v, juce::sendNotificationSync);
        all = all && std::abs (value (id) - (float) v) < 0.06f;
    }
    check (all, "eight knobs set eight parameters");
    for (auto [title, id] : { std::pair { "Skip Muted", "skip" }, { "Drunk", "drunk" }, { "Stoned", "stoned" }, { "Spaced Out", "spaced" }, { "Keep", "keep" } })
    {
        const bool was = value (id) > 0.5f;
        button (title)->setToggleState (! was, juce::sendNotificationSync); all = all && (value (id) > 0.5f) != was;
        button (title)->setToggleState (was, juce::sendNotificationSync);   all = all && (value (id) > 0.5f) == was;
    }
    check (all, "five switches switch");
    check (find ("MOOSEQ " JucePlugin_VersionString) == panel.getComponentAt (800, 60), "the badge knows the version: " JucePlugin_VersionString);

    // --- JAM: it plays without a key, and stops doing so with the first one
    p.loadPreset (0);
    run (100);
    check (p.jam && p.view.cows == 4 && run.notes.size() > 5 && run.peak > 0.02f, "JAM: plays and sounds at once, without a key");
    save (editor, name + "_jam.png");
    run.notes.clear(); run.chord ({ 48, 60, 67 }); run (100);
    check (! p.jam && p.view.cows == 3 && std::all_of (run.notes.begin(), run.notes.end(), [] (int n) { return n % 12 == 0 || n % 12 == 7; }), "the first key ends JAM: three keys, three cows");
    set ("climb", 1); set ("order", 0);

    // --- belt and buckets
    click (screen, H::bucketCentre (chili)); check (screen.brush() == chili, "choose CHILI");
    click (screen, slot (2)); check (p.foods (2) == bit (chili), "a click lays it on the belt");
    click (screen, slot (2)); check (p.foods (2) == empty, "a second click takes it away");
    drag (screen, slot (4), slot (9)); { bool row = true; for (int i = 4; i <= 9; ++i) row = row && has (p.foods (i), chili); check (row && p.foods (10) == bit (hay), "a fast drag leaves no gaps"); }
    drag (screen, H::bucketCentre (salt), slot (12)); check (has (p.foods (12), salt), "drag from the bucket onto the belt");
    drag (screen, H::bucketCentre (apple), cow (1)); run (2); check (has ((Foods) p.view.treats[1].load(), apple), "drag from the bucket onto a cow: a treat");
    run.notes.clear(); run (300); check (std::count (run.notes.begin(), run.notes.end(), 72) > 0, "and she sings an octave higher"); save (editor, name + "_treat.png");
    run (300); check (p.view.treats[1] == 0, "after two bars it is over");
    const auto before = belt();
    set ("swing", 7); set ("drunk", 1); button ("Random")->onClick(); check (std::abs (value ("swing") - 7) < 0.1f && value ("drunk") > 0.5f && juce::roundToInt (value ("rate")) == 13, "RANDOM leaves timing and moods alone"); set ("drunk", 0); set ("swing", 0); check (belt() != before && p.presetName().containsChar (' '), "RANDOM: new food, new name");
    std::printf ("      %s\n", p.presetName().toRawUTF8());
    run (20); save (editor, name + "_falling.png");
    click (screen, H::chip (H::undoChip).getCentre().toFloat()); check (belt() == before, "UNDO brings the old belt back");

    // --- several foods on one place
    p.loadPreset (0);
    for (auto f : { apple, chili, salt }) { click (screen, H::bucketCentre (f)); click (screen, slot (4)); }
    check (p.foods (4) == (bit (apple) | bit (chili) | bit (salt)), "three foods share a place, hay makes room");
    click (screen, slot (4)); check (p.foods (4) == (bit (apple) | bit (chili)), "a second click takes only that one away");
    click (screen, H::bucketCentre (empty)); click (screen, slot (4)); check (p.foods (4) == 0, "EMPTY clears the place");
    click (screen, H::bucketCentre (trough)); click (screen, slot (0)); click (screen, slot (8));
    set ("order", 0); set ("climb", 1); run (375 * 2);

    // --- the roll shows what sounds
    {
        run.notes.clear(); while (transport.ppq < std::ceil (transport.ppq / 4) * 4 - 0.022) run (1);
        run (3); run.notes.clear(); const auto shownNotes = screen.notes(); run (184);   // the rest of the bar
        std::multiset<int> drawn, heard (run.notes.begin(), run.notes.end()); for (auto& n : shownNotes) if (! n.ghost && n.x > 0.5f) drawn.insert (n.pitch);
        check (! drawn.empty() && drawn == heard, "the roll shows the notes that sound");
        set ("marbles", 60); run (400); bool balls = false, ghosts = false; for (auto& n : screen.notes()) { balls = balls || n.marble; ghosts = ghosts || n.ghost; }
        check (balls && ghosts, "MARBLES: balls roll, and leave an outline where the note was"); save (editor, name + "_marbles.png"); set ("marbles", 0);
        click (screen, H::chip (H::restartChip).getCentre().toFloat()); check (value ("restart") < 0.5f, "RESTART off"); click (screen, H::chip (H::restartChip).getCentre().toFloat());
    }

    // --- cows
    check (p.herdLine() == std::vector<int> { 0, 1, 2 }, "the herd stands from low to high");
    drag (screen, cow (0), cow (2)); check (p.herdLine() == std::vector<int> { 1, 2, 0 }, "drag a cow to another place");
    run (60); click (screen, cow (0)); check (p.isAsleep (1), "click: she sleeps"); run (60); save (editor, name + "_asleep.png");
    click (screen, cow (0)); check (! p.isAsleep (1), "click: awake again");
    click (screen, H::chip (H::undoChip).getCentre().toFloat()); check (p.isAsleep (1), "UNDO works for cows, too"); p.toggleSleep (1);
    click (screen, H::chip (H::holdChip).getCentre().toFloat()); check (value ("hold") > 0.5f, "HOLD");
    click (screen, H::chip (H::holdChip).getCentre().toFloat());
    click (screen, H::chip (H::soundChip).getCentre().toFloat()); run (40); run.peak = 0; run.notes.clear(); run (60); check (run.peak < 1.0e-3f && ! run.notes.empty(), "MIDI: silent, but the notes go on");
    click (screen, H::chip (H::soundChip).getCentre().toFloat());

    // --- presets
    click (screen, { 120, 17 }); run (3); save (editor, name + "_list.png");
    click (screen, { 40, 38 + 36 * 3 + 10 }); click (screen, { 118 + 152 * 2 + 10, 38 + 22 * 2 + 8 });
    const int picked = presets::firstOf (3) + 12;
    check (p.presetIndex() == picked, "a preset from the list"); click (screen, { 850, 17 });
    click (screen, { 252, 17 }); check (p.presetIndex() == picked + 1, "arrow right"); click (screen, { 14, 17 }); check (p.presetIndex() == picked, "arrow left");

    // --- KEEP: from here on every round is the same
    p.loadPreset (presets::find ("WOBBLY FEAST")); set ("rate", 13); set ("skip", 0); set ("wild", 80);
    run (375 * 3); button ("Keep")->setToggleState (true, juce::sendNotificationSync);
    run (375); run.notes.clear(); run (375); auto one = run.notes; run.notes.clear(); run (375);
    check (one == run.notes && ! one.empty(), "KEEP: the same round again and again");

    // --- the clip
    { const auto file = p.writeMidiClip(); juce::FileInputStream in (file); juce::MidiFile m; const bool ok = m.readFrom (in); int ons = 0; double last = 0; bool chord = true;
      if (ok) for (auto* e : *m.getTrack (0)) { if (e->message.isNoteOn()) { ++ons; const int k = e->message.getNoteNumber() % 12; chord = chord && (k == 0 || k == 7); } last = e->message.getTimeStamp(); }
      check (ok && ons > 20 && chord && std::abs (last - 16 * 960) < 1, "DRAG MIDI: four bars with the last chord"); }
    button ("Keep")->setToggleState (false, juce::sendNotificationSync);
    for (auto [id, on] : { std::pair { "drunk", 0 }, { "stoned", 0 }, { "spaced", 0 }, { "wild", 0 }, { "marbles", 0 } }) set (id, (float) on);

    // --- MILK-SHAKE
    {
        auto& drawer = editor.drawer; auto& shake = drawer.screen;
        using D = ShakeScreen;
        const int closed = editor.getHeight();
        panel.mod.onClick();
        check (drawer.isVisible() && editor.getHeight() > closed && p.modOpen, "MOD opens the drawer");
        auto part = [&] (const juce::String& title) -> juce::Component* { for (auto* c : drawer.getChildren()) if (c->getTitle() == title) return c; return nullptr; };
        const auto column = [] (int m, float y) { return juce::Point<float> { D::left + D::columnWidth * ((float) m + 0.5f), y }; };
        const auto field = [] (int m, int t) { return juce::Point<float> { D::tableLeft + D::fieldWidth * ((float) t + 0.5f), D::headHeight + D::rowHeight * ((float) m + 0.5f) }; };
        const auto modulator = [&] (int m) { return p.readMods().slot[m]; };

        bool placed = true;
        for (int i = 0; i < 8; ++i)
            placed = placed && drawer.getComponentAt (130 + 102 * i, 311) == part ("Mod " + juce::String (i + 1) + " Rate") && drawer.getComponentAt (173 + 102 * i, 304) == part ("Mod " + juce::String (i + 1) + " Depth");
        check (placed && drawer.getComponentAt (786, 34) == part ("Shake") && drawer.getComponentAt (896, 34) == part ("Clear"), "16 knobs and two buttons where they are drawn");

        dynamic_cast<juce::Slider*> (part ("Mod 3 Depth"))->setValue (0.5, juce::sendNotificationSync);
        drawer.refresh (true);
        check (std::abs (modulator (2).depth - 0.5f) < 0.001f && p.shakes.currentName() == "EMPTY GLASS 2", "a DEPTH knob; the change is filed under a new name");
        click (shake, column (2, 70)); check (shake.getPage() == D::Page::shapes, "SHAPE opens its page"); save (drawer, name + "_shapes.png");
        click (shake, { 60, 90 }); check (modulator (2).shape == milkshake::Wander && shake.getPage() == D::Page::modulators, "choose a shape");
        click (shake, column (2, 95)); check (! modulator (2).sync, "TIMING: FREE");
        click (shake, column (2, 120)); check (shake.getPage() == D::Page::targets, "TARGET opens its page");
        click (shake, { 200, 50 }); check (modulator (2).target == targetVelocity, "choose a target");
        click (shake, { 30, 147 }); check (shake.getPage() == D::Page::table, "GRID");
        click (shake, field (2, targetGate)); check (std::abs (modulator (2).extra[targetGate] - 0.4f) < 0.001f, "a click adds a target with +40 %");
        drag (shake, field (2, targetGate), field (2, targetGate).translated (0, 77)); check (std::abs (modulator (2).extra[targetGate] + 0.3f) < 0.011f, "dragging changes the amount");
        click (shake, field (5, targetSwing)); check (modulator (5).target == targetSwing && std::abs (modulator (5).depth - 0.4f) < 0.001f, "the first field of an idle modulator is its main target");
        drawer.refresh (true); save (drawer, name + "_grid.png");
        { const auto at = field (5, targetSwing); shake.mouseDown (mouse (shake, at, at, false)); shake.mouseDoubleClick (mouse (shake, at, at, false)); shake.mouseUp (mouse (shake, at, at, false)); }
        check (juce::exactlyEqual (modulator (5).depth, 0.0f), "double click: 0");
        click (shake, { 30, 12 }); check (shake.getPage() == D::Page::modulators, "BACK");

        // --- ON and MAP
        const auto keyAt = [] (int m, int x) { return juce::Point<float> { (float) (D::left + D::columnWidth * m + x), 149.0f }; };
        const auto keep = p.readMods();
        click (shake, keyAt (2, 20));
        check (! p.readMods().on[2] && std::abs (modulator (2).depth - 0.5f) < 0.001f && ! Shaker::isActive (p.readMods().playing()), "ON off: no effect, the settings stay");
        drawer.refresh (true); save (drawer, name + "_off.png");
        auto& map = editor.deviceMap; auto& map2 = editor.drawerMap;
        click (shake, keyAt (2, 55));
        check (editor.mappedModulator() == 2 && map.isVisible() && map2.isVisible() && panel.getComponentAt (232, 696) == &map, "MAP lies over the device");
        check (drawer.getComponentAt (MilkshakeDrawer::rateCentre (3)) == &map2 && drawer.getComponentAt (MilkshakeDrawer::rateCentre (5)) != &map2 && drawer.getComponentAt (300, 200) == &shake, "in the drawer it only takes RATE and DEPTH of the next one");
        map.mouseMove (mouse (map, { 352, 696 }, { 352, 696 }, false)); save (editor, name + "_map.png");
        click (map, { 352, 696 });
        check (modulator (2).target == targetSwing && p.readMods().on[2] && editor.mappedModulator() < 0 && ! map.isVisible(), "click on SWING: main target, switched on, done");

        const std::tuple<int, float, float> places[] = { { targetNote, 440, 230 }, { targetVelocity, 300, 440 }, { targetGate, 232, 696 }, { targetSwing, 352, 696 }, { targetChance, 300, 495 }, { targetWild, 512, 628 }, { targetOctave, 112, 696 }, { targetMarbles, 628, 600 }, { targetMemory, 628, 696 } };
        bool every = true;
        for (auto [t, x, y] : places) { editor.startMapping (4); click (map, { x, y }); every = every && modulator (4).target == t; }
        editor.startMapping (7); click (map2, MilkshakeDrawer::rateCentre (0).toFloat()); every = every && modulator (7).target == numTargets;
        editor.startMapping (7); click (map2, MilkshakeDrawer::depthCentre (0).toFloat()); every = every && modulator (7).target == numTargets + 1;
        check (every && std::abs (modulator (4).depth - 0.4f) < 0.001f, "MAP reaches all eleven targets, starting at +40 %");

        editor.startMapping (4);
        const auto shift = [&] (juce::Point<float> at) { auto e = mouse (map, at, at, false); map.mouseDown ({ e.source, at, juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier, 0, 0, 0, 0, 0, &map, &map, e.eventTime, at, e.eventTime, 1, false }); };
        shift ({ 232, 696 });
        check (modulator (4).target == targetMemory && std::abs (modulator (4).extra[targetGate] - 0.4f) < 0.001f && editor.mappedModulator() == 4, "with SHIFT: one more target, MAP stays on");
        click (map, { 232, 696 });
        check (modulator (4).target == targetGate && juce::exactlyEqual (modulator (4).extra[targetGate], 0.0f), "an extra target that becomes the main one counts once");
        editor.startMapping (1); map.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); const bool esc = editor.mappedModulator() < 0;
        editor.startMapping (1); click (map, { 600, 785 }); check (esc && editor.mappedModulator() < 0, "Esc or a click elsewhere ends it");
        click (shake, keyAt (1, 55)); click (shake, keyAt (1, 55)); check (editor.mappedModulator() < 0, "a second click on MAP, too");
        p.applyMods (keep);

        // ON without any effect starts at +40 %, and the range switch multiplies
        p.selectShake (0); drawer.refresh (true); click (shake, keyAt (3, 20));
        check (std::abs (modulator (3).depth - 0.4f) < 0.001f && p.readMods().on[3], "ON on an idle modulator: +40 %");
        click (shake, keyAt (3, 20)); check (! p.readMods().on[3] && std::abs (modulator (3).depth - 0.4f) < 0.001f, "the next click switches it off");
        { auto* range = drawer.getComponentAt (112 + 102 * 3 + 9 + 33, 351); click (*range, { 9 + 33, 9 }); check (p.readMods().range[3] == 4, "range switch: 400 %"); drawer.refresh (true); save (drawer, name + "_range.png"); click (*range, { 70, 9 }); check (p.readMods().range[3] == 1, "a click on the value goes on, back to 100 %"); }
        p.applyMods (keep);

        const auto mine = p.readMods(); const int before2 = p.shakes.index();
        dynamic_cast<juce::Button*> (part ("Shake"))->onClick();
        check (p.shakes.index() == before2 + 1 && ! ShakeBank::same (p.readMods(), mine), "RANDOM: new modulators");
        std::printf ("      %s\n", p.shakes.currentName().toRawUTF8());
        drawer.refresh (true);
        click (shake, { 80, 12 }); check (ShakeBank::same (p.readMods(), mine) && p.shakes.index() == before2, "arrow left brings the previous ones back");
        bool different = true; juce::StringArray names;
        for (int i = 0; i < 300; ++i) { p.randomShake(); std::set<int> targets; int n = 0; for (auto& x : p.readMods().slot) if (std::abs (x.depth) > 0.004f) { ++n; targets.insert (x.target); } different = different && n >= 2 && n <= 5 && (int) targets.size() == n; }
        check (different && p.shakes.size() <= ShakeBank::numFactory() + 100, "300 times RANDOM: 2 to 5 modulators, all different targets");

        p.selectShake (11); set ("gate", 40);
        for (int i = 0; i < 80; ++i) { run (4); panel.refresh (true); drawer.refresh (true); }
        check (p.view.shaking && std::abs (p.view.now[0].load() - 0.4f) + std::abs (p.view.now[1].load() - value ("swing") * 0.01f) > 0.01f, "GATE and SWING are being moved");
        save (editor, name + "_mod.png");
        for (int l : { 2, 3 }) { dynamic_cast<juce::Button*> (find (l == 2 ? "Wood" : "Cowhide"))->onClick(); save (editor, name + "_mod" + juce::String (l) + ".png"); }
        dynamic_cast<juce::Button*> (find ("Metal"))->onClick();

        MooseqProcessor::change (p.modParameter (6, MooseqProcessor::modOn), 0);
        juce::MemoryBlock saved2; p.getStateInformation (saved2);
        MooseqProcessor::change (p.modParameter (6, MooseqProcessor::modOn), 1);
        { MooseqProcessor z; z.setStateInformation (saved2.getData(), (int) saved2.getSize()); check (! z.readMods().on[6] && z.readMods().on[5], "ON is saved"); }
        p.getStateInformation (saved2);
        MooseqProcessor q; q.setStateInformation (saved2.getData(), (int) saved2.getSize());
        check (ShakeBank::same (q.readMods(), p.readMods()) && q.shakes.currentName() == "FULL SHAKER" && q.shakes.size() == p.shakes.size() && ShakeBank::same (q.shakes.at (20).settings, p.shakes.at (20).settings) && q.modOpen && q.readMods().on == p.readMods().on, "project saves modulators, their presets and the open drawer");

        p.selectShake (3); dynamic_cast<juce::Button*> (part ("Clear"))->onClick();
        check (! Shaker::isActive (p.readMods().playing()) && modulator (0).shape == milkshake::SawDown, "CLEAR: amounts to 0, shapes stay");
        p.selectShake (0);
        editor.startMapping (0);
        panel.mod.onClick(); check (editor.mappedModulator() < 0 && ! drawer.isVisible() && editor.getHeight() == closed, "MOD closes it again");
    }

    // --- six cows, all moods
    run.chord ({ 72, 76, 79 }); p.loadPreset (presets::find ("WOBBLY FEAST")); set ("drunk", 1); set ("stoned", 1); set ("spaced", 1); run (400);
    check (p.view.cows == 6, "six keys, six cows"); save (editor, name + "_gone.png");

    // --- looks and size
    button ("Wood")->onClick(); check (p.look == 2 && panel.currentLook() == 2, "LOOKS 2"); save (editor, name + "_wood.png");
    button ("Cowhide")->onClick(); save (editor, name + "_hide.png");
    button ("Larger")->onClick(); check (editor.getWidth() == 1104 && editor.getHeight() == 936, "SIZE +");
    for (int i = 0; i < 20; ++i)
        button ("Smaller")->onClick();
    check (editor.getWidth() == 480 && editor.getHeight() == 407, "SIZE - stops at 50 %");
    button ("Size 90 %")->onClick(); check (editor.getWidth() == 864 && editor.getHeight() == 733, "click on SIZE: 90 %");
    button ("Metal")->onClick();

    // --- saving and loading, also from before 1.0
    p.moveCow (0, 3); p.toggleSleep (2); p.setFoods (5, bit (marble) | bit (chili)); set ("keep", 1); run (3);
    juce::MemoryBlock saved; p.getStateInformation (saved);
    {
        MooseqProcessor q; q.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = q.presetName() == p.presetName() && q.isAsleep (2) && ! q.jam && q.presetIndex() == p.presetIndex();
        for (int i = 0; i < numSteps; ++i) same = same && q.foods (i) == p.foods (i);
        Transport t2; t2.ppq = transport.ppq; q.setPlayHead (&t2); q.setRateAndBufferSizeDetails (48000, 512); q.prepareToPlay (48000, 512);
        Player other { q, t2 }; other.chord ({ 48, 60, 67, 72, 76, 79 }); run.notes.clear(); run (375 * 2); other (375 * 2);
        std::vector<int> a (run.notes.end() - 20, run.notes.end()), b (other.notes.end() - 20, other.notes.end());
        check (same && q.herdLine() == p.herdLine() && a == b, "a project saves belt, herd, name, and even the round kept with KEEP");

        // A project made with 1.1, whose preset is no longer in the list, or is at another place in it
        for (int recipe : { 202, 366 })
        {
            MooseqProcessor earlier; earlier.loadPreset (5);
            const auto r = presets::recipe (recipe);
            for (int i = 0; i < numSteps; ++i) earlier.setFoods (i, r.belt[(size_t) i]);
            earlier.setValue ("gate", 37); earlier.setValue ("order", (float) r.order);
            juce::MemoryBlock then; earlier.getStateInformation (then);
            auto xml = juce::AudioProcessor::getXmlFromBinary (then.getData(), (int) then.getSize());
            auto* extra = xml->getChildByName ("MOOSEQ"); extra->setAttribute ("preset", recipe); extra->setAttribute ("name", juce::String (r.name)); extra->setAttribute ("seed", "1366");
            juce::AudioProcessor::copyXmlToBinary (*xml, then);
            q.setStateInformation (then.getData(), (int) then.getSize());
            bool kept = q.presetName() == juce::String (r.name) + " *" && q.presetIndex() == juce::jmax (0, presets::find (r.name)) && (presets::find (r.name) >= 0) == (recipe == 366);
            for (int i = 0; i < numSteps; ++i) kept = kept && q.foods (i) == r.belt[(size_t) i];
            for (int i = 0; i < earlier.getParameters().size(); ++i) kept = kept && std::abs (earlier.getParameters()[i]->getValue() - q.getParameters()[i]->getValue()) < 1.0e-4f;
            check (kept, recipe == 366 ? "a 1.1 project finds its preset at the new place" : "a 1.1 project with a preset that is gone keeps name, food and every value");
        }

        juce::XmlElement old ("COPYCOW_ARP");
        for (auto [id, v] : { std::pair { "rate", 7.0 }, { "gate", 25.0 }, { "wild", 90.0 }, { "marble", 1.0 }, { "mod1Depth", 0.8 } })
        { auto* e = old.createNewChildElement ("PARAM"); e->setAttribute ("id", id); e->setAttribute ("value", v); }
        juce::MemoryBlock block; juce::AudioProcessor::copyXmlToBinary (old, block);
        q.setStateInformation (block.getData(), (int) block.getSize());
        check ((int) q.value ("rate") == 7 && std::abs (q.value ("gate") - 25.0f) < 0.06f && q.value ("wild") < 0.1f && q.value ("sound") < 0.5f && ! q.jam
               && ! Shaker::isActive (q.readMods().playing()), "a project from before 1.0 opens quietly: RATE and GATE stay, no extra sound");
        const char junk[] = "not a project"; q.setStateInformation (junk, sizeof junk);
        check ((int) q.value ("rate") == 7, "damaged data changes nothing");
    }

    {
        juce::Image canvas (juce::Image::ARGB, 1760, 600, true);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 60; ++i) { juce::Graphics g (canvas); g.addTransform (juce::AffineTransform::scale (2.0f)); screen.paint (g); }
        std::printf ("info  one picture of the display %.1f ms\n", (juce::Time::getMillisecondCounterHiRes() - start) / 60.0);
    }

    set ("bypass", 1); run (4); save (editor, name + "_bypass.png");
    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
