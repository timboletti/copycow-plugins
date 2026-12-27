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

/** The pictures for docs/screenshots: the real interface while playing, at twice its size. */
static int screenshots (const juce::String& folder)
{
    MooseqProcessor p;
    p.look = 1; p.sizePercent = 100;
    Transport transport;
    p.setPlayHead (&transport);
    p.setRateAndBufferSizeDetails (48000, 512);
    p.prepareToPlay (48000, 512);
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    for (int n : { 60, 63, 67, 70 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
    const auto set = [&] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };
    set ("marble", 1); set ("wild", 45); set ("memory", 85); set ("gate", 60); set ("swing", 14);
    for (int i = 0; i < PatternBank::numFactory(); ++i)
        if (patterns::factory()[(size_t) i].name == "MUDDY HOOFBEAT")
            p.selectPattern (i);

    MooseqEditor editor (p);
    editor.setVisible (true);
    const auto run = [&] (int blocks)
    {
        for (int i = 0; i < blocks; ++i)
        {
            p.processBlock (audio, midi);
            midi.clear();
            transport.ppq += 512.0 / 24000.0;
            if (i % 3 == 2) { editor.panel.refresh (true); editor.drawer.refresh (true); }
        }
    };
    const auto press = [&] (const char* title) { for (auto* c : editor.panel.getChildren()) if (c->getTitle() == title) dynamic_cast<juce::Button*> (c)->onClick(); };

    run (402);
    bool ok = save (editor, folder + "/metall.png");
    press ("Wood");    ok = save (editor, folder + "/holz.png") && ok;
    press ("Cowhide"); ok = save (editor, folder + "/fell.png") && ok;
    press ("Metal");
    p.selectShake (ShakeBank::numFactory() - 1);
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
    juce::AudioBuffer<float> audio (2, 512);
    juce::MidiBuffer midi;
    for (int n : { 60, 63, 67, 70 }) midi.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0);
    auto run = [&] (int blocks) { for (int i = 0; i < blocks; ++i) { p.processBlock (audio, midi); midi.clear(); if (transport.playing) transport.ppq += 512.0 / 24000.0; } };
    const auto value = [&] (const char* id) { return p.state.getRawParameterValue (id)->load(); };
    const auto set = [&] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); };

    MooseqEditor editor (p);
    editor.setVisible (true);   // hidden components don't take clicks
    auto& panel = editor.panel;
    auto& screen = panel.screen;
    auto find = [&] (const juce::String& title) -> juce::Component* { for (auto* c : panel.getChildren()) if (c->getTitle() == title) return c; return nullptr; };
    using S = StepScreen;
    auto cell = [] (int column, int degree) { return juce::Point<float> { S::gridLeft + S::columnWidth * ((float) column + 0.5f), S::gridBottom - S::rowHeight * ((float) degree + 0.5f) }; };

    // --- every control is there, clickable where it is drawn, and does its job
    struct Place { const char* title; int x, y; };
    bool all = true;
    for (auto& w : { Place { "Arp", 82, 487 }, { "Rate", 180, 487 }, { "Gate", 278, 487 }, { "Swing", 372, 487 }, { "Marble", 460, 487 }, { "Wild", 566, 472 }, { "Memory", 676, 487 },
                     { "Keep", 780, 487 }, { "Random", 884, 487 }, { "Skip Muted", 262, 417 }, { "Mod", 900, 621 }, { "Smaller", 108, 621 }, { "Larger", 140, 621 }, { "Metal", 483, 621 }, { "Wood", 515, 621 }, { "Cowhide", 547, 621 } })
        if (find (w.title) == nullptr || panel.getComponentAt (w.x, w.y) != find (w.title)) { all = false; std::printf ("      %s\n", w.title); }
    check (all, "all 16 controls are clickable where they are drawn");
    if (! all) return 1;

    for (auto [title, id, v] : { std::tuple { "Rate", "rate", 10.0 }, { "Gate", "gate", 80.0 }, { "Swing", "swing", 12.0 }, { "Wild", "wild", 45.0 }, { "Memory", "memory", 30.0 } })
    {
        dynamic_cast<juce::Slider*> (find (title))->setValue (v, juce::sendNotificationSync);
        all = all && std::abs (value (id) - (float) v) < 0.06f;
    }
    check (all, "five knobs set five parameters");
    check (find ("MOOSEQ " JucePlugin_VersionString) == panel.getComponentAt (800, 60), "the badge knows the version: " JucePlugin_VersionString);
    set ("rate", 13); set ("gate", 60);

    // --- drawing on the screen
    auto& bank = p.bank;
    p.selectPattern (0);
    click (screen, cell (2, 5));
    check (bank.steps()[2].degree == 5 && bank.index() == PatternBank::numFactory() && bank.currentName() == "PLAIN GRAZING 2", "a click places a note, in a copy of the ready-made pattern");
    check (patterns::factory()[0].steps[2].degree == 2, "the ready-made pattern stays as it was");
    click (screen, cell (2, 5));
    check (bank.steps()[2].degree == -1 && bank.size() == PatternBank::numFactory() + 1, "a click on a note removes it, no further copy");
    drag (screen, cell (4, 0), cell (9, 5));
    { bool line = true; const auto s = bank.steps(); for (int i = 4; i <= 9; ++i) line = line && s[(size_t) i].degree == i - 4; check (line, "a fast drag draws a line without gaps"); }

    click (screen, { 130.0f, 19.0f });
    check (screen.getLane() == S::velocity, "tab VELOCITY");
    drag (screen, { cell (0, 0).x, S::gridBottom - 1 }, { cell (15, 0).x, S::gridTop + 1 });
    { const auto s = bank.steps(); bool rising = s[0].velocity < 5 && s[15].velocity > 120 && s[2].velocity == 84; for (size_t i = 4; i < 16; ++i) rising = rising && s[i].velocity > s[i - 1].velocity - 1; check (rising, "bars follow the mouse, rests stay alone"); }
    screen.setLane (S::length); click (screen, { cell (0, 0).x, S::gridTop + 1 });
    screen.setLane (S::chance); click (screen, { cell (1, 0).x, (S::gridTop + S::gridBottom) / 2 });
    check (bank.steps()[0].length == 200 && std::abs (bank.steps()[1].chance - 50) < 4, "LENGTH up to 200 %, CHANCE");
    screen.setLane (S::note);

    click (screen, { cell (0, 0).x, 189.0f });
    check (bank.steps()[0].locked, "click under a step locks it");
    const auto locked = bank.steps()[0];
    const auto before = bank.steps();
    dynamic_cast<juce::Button*> (find ("Random"))->onClick();
    check (bank.steps() != before && bank.steps()[0] == locked && bank.currentName().containsChar (' '), "RANDOM: new pattern and name, locked step stays");
    std::printf ("      %s\n", bank.currentName().toRawUTF8());
    click (screen, { 406.0f, 19.0f });
    check (bank.steps() == before, "arrow left brings the previous pattern back");
    click (screen, { 850.0f, 19.0f });
    check (value ("hold") > 0.5f, "HOLD on the screen");

    // --- typing a value
    auto* entry = [&] { for (auto* c : screen.getChildren()) if (auto* t = dynamic_cast<juce::TextEditor*> (c)) return t; return (juce::TextEditor*) nullptr; }();
    click (screen, { 330.0f, 208.0f });
    check (entry != nullptr && entry->isVisible(), "a click on GATE opens the entry");
    entry->setText ("62,5"); entry->onReturnKey();
    check (std::abs (value ("gate") - 62.5f) < 0.06f, "typed value arrives");
    click (screen, { 330.0f, 208.0f }); entry->setText ("10"); entry->onEscapeKey();
    check (std::abs (value ("gate") - 62.5f) < 0.06f, "Escape keeps the old value");
    click (screen, { 330.0f, 208.0f }); entry->setText ("900"); entry->onReturnKey();
    check (value ("gate") <= 100.0f, "typed value is limited");

    // --- ARP knob and SKIP MUTED
    p.selectPattern (0);
    dynamic_cast<juce::Slider*> (find ("Arp"))->setValue (2, juce::sendNotificationSync);
    run (2); screen.refresh();
    check (Step::unpack (p.view.base[0].load()).degree == 3 && bank.steps()[0].degree == 0, "ARP on DOWN: starts at the top, the drawing stays");
    const int own = bank.size();
    drag (screen, cell (1, 0), cell (3, 5));
    check (bank.size() == own + 1 && bank.steps()[1].degree < 0 && bank.steps()[3].degree < 0 && bank.steps()[4].degree == 0, "with ARP on, the grid switches steps off");
    click (screen, cell (2, 1));
    check (bank.steps()[2].degree == 2, "and on again, with their old note");
    dynamic_cast<juce::Button*> (find ("Skip Muted"))->setToggleState (true, juce::sendNotificationSync);
    run (200); panel.refresh (true); save (editor, name + "_skip.png");
    check (value ("skip") > 0.5f, "SKIP MUTED");
    dynamic_cast<juce::Button*> (find ("Keep"))->onClick();
    check (value ("arp") < 0.5f && bank.steps()[0].degree == 3, "KEEP takes over the ARP melody, knob back on DRAWN");
    set ("skip", 0);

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
        const auto slot = [&] (int m) { return p.readMods().slot[m]; };

        bool placed = true;
        for (int i = 0; i < 8; ++i)
            placed = placed && drawer.getComponentAt (130 + 102 * i, 311) == part ("Mod " + juce::String (i + 1) + " Rate") && drawer.getComponentAt (173 + 102 * i, 304) == part ("Mod " + juce::String (i + 1) + " Depth");
        check (placed && drawer.getComponentAt (786, 34) == part ("Shake") && drawer.getComponentAt (896, 34) == part ("Clear"), "16 knobs and two buttons where they are drawn");

        dynamic_cast<juce::Slider*> (part ("Mod 3 Depth"))->setValue (0.5, juce::sendNotificationSync);
        drawer.refresh (true);
        check (std::abs (slot (2).depth - 0.5f) < 0.001f && p.shakes.currentName() == "EMPTY GLASS 2", "a DEPTH knob; the change is filed under a new name");
        click (shake, column (2, 70)); check (shake.getPage() == D::Page::shapes, "SHAPE opens its page"); save (drawer, name + "_shapes.png");
        click (shake, { 60, 90 }); check (slot (2).shape == milkshake::Wander && shake.getPage() == D::Page::modulators, "choose a shape");
        click (shake, column (2, 95)); check (! slot (2).sync, "TIMING: FREE");
        click (shake, column (2, 120)); check (shake.getPage() == D::Page::targets, "TARGET opens its page");
        click (shake, { 200, 50 }); check (slot (2).target == targetVelocity, "choose a target");
        click (shake, { 30, 147 }); check (shake.getPage() == D::Page::table, "GRID");
        click (shake, field (2, targetGate)); check (std::abs (slot (2).extra[targetGate] - 0.4f) < 0.001f, "a click adds a target with +40 %");
        drag (shake, field (2, targetGate), field (2, targetGate).translated (0, 77)); check (std::abs (slot (2).extra[targetGate] + 0.3f) < 0.011f, "dragging changes the amount");
        click (shake, field (5, targetSwing)); check (slot (5).target == targetSwing && std::abs (slot (5).depth - 0.4f) < 0.001f, "the first field of an idle modulator is its main target");
        drawer.refresh (true); save (drawer, name + "_grid.png");
        { const auto at = field (5, targetSwing); shake.mouseDown (mouse (shake, at, at, false)); shake.mouseDoubleClick (mouse (shake, at, at, false)); shake.mouseUp (mouse (shake, at, at, false)); }
        check (juce::exactlyEqual (slot (5).depth, 0.0f), "double click: 0");
        click (shake, { 30, 12 }); check (shake.getPage() == D::Page::modulators, "BACK");

        // --- ON and MAP
        const auto keyAt = [] (int m, int x) { return juce::Point<float> { (float) (D::left + D::columnWidth * m + x), 149.0f }; };
        const auto keep = p.readMods();
        click (shake, keyAt (2, 20));
        check (! p.readMods().on[2] && std::abs (slot (2).depth - 0.5f) < 0.001f && ! Shaker::isActive (p.readMods().playing()), "ON off: no effect, the settings stay");
        drawer.refresh (true); save (drawer, name + "_off.png");
        auto& map = editor.deviceMap; auto& map2 = editor.drawerMap;
        click (shake, keyAt (2, 55));
        check (editor.mappedModulator() == 2 && map.isVisible() && map2.isVisible() && panel.getComponentAt (278, 487) == &map, "MAP lies over the device");
        check (drawer.getComponentAt (MilkshakeDrawer::rateCentre (3)) == &map2 && drawer.getComponentAt (MilkshakeDrawer::rateCentre (5)) != &map2 && drawer.getComponentAt (300, 200) == &shake, "in the drawer it only takes RATE and DEPTH of the next one");
        map.mouseMove (mouse (map, { 372, 487 }, { 372, 487 }, false)); save (editor, name + "_map.png");
        click (map, { 372, 487 });
        check (slot (2).target == targetSwing && p.readMods().on[2] && editor.mappedModulator() < 0 && ! map.isVisible(), "click on SWING: main target, switched on, done");

        const std::tuple<int, float, float> places[] = { { targetNote, 85, 149 }, { targetVelocity, 180, 149 }, { targetGate, 278, 487 }, { targetSwing, 372, 487 }, { targetChance, 335, 149 }, { targetWild, 566, 472 }, { targetMemory, 676, 487 } };
        bool every = true;
        for (auto [t, x, y] : places) { editor.startMapping (4); click (map, { x, y }); every = every && slot (4).target == t; }
        editor.startMapping (7); click (map2, MilkshakeDrawer::rateCentre (0).toFloat()); every = every && slot (7).target == numTargets;
        editor.startMapping (7); click (map2, MilkshakeDrawer::depthCentre (0).toFloat()); every = every && slot (7).target == numTargets + 1;
        check (every && std::abs (slot (4).depth - 0.4f) < 0.001f, "MAP reaches all nine targets, starting at +40 %");

        editor.startMapping (4);
        const auto shift = [&] (juce::Point<float> at) { auto e = mouse (map, at, at, false); map.mouseDown ({ e.source, at, juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier, 0, 0, 0, 0, 0, &map, &map, e.eventTime, at, e.eventTime, 1, false }); };
        shift ({ 278, 487 });
        check (slot (4).target == targetMemory && std::abs (slot (4).extra[targetGate] - 0.4f) < 0.001f && editor.mappedModulator() == 4, "with SHIFT: one more target, MAP stays on");
        click (map, { 278, 487 });
        check (slot (4).target == targetGate && juce::exactlyEqual (slot (4).extra[targetGate], 0.0f), "an extra target that becomes the main one counts once");
        editor.startMapping (1); map.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); const bool esc = editor.mappedModulator() < 0;
        editor.startMapping (1); click (map, { 600, 610 }); check (esc && editor.mappedModulator() < 0, "Esc or a click elsewhere ends it");
        click (shake, keyAt (1, 55)); click (shake, keyAt (1, 55)); check (editor.mappedModulator() < 0, "a second click on MAP, too");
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

        p.selectPattern (0); run (100); Steps sounding; for (size_t i = 0; i < 16; ++i) sounding[i] = Step::unpack (p.view.steps[i].load());
        dynamic_cast<juce::Button*> (find ("Keep"))->onClick();
        check (bank.steps() == sounding && ! Shaker::isActive (p.readMods().playing()) && p.shakes.currentName() == "EMPTY GLASS", "KEEP takes the modulation into the pattern and empties the glass");
        p.selectShake (3); dynamic_cast<juce::Button*> (part ("Clear"))->onClick();
        check (! Shaker::isActive (p.readMods().playing()) && slot (0).shape == milkshake::SawDown, "CLEAR: amounts to 0, shapes stay");
        p.selectShake (0);
        editor.startMapping (0);
        panel.mod.onClick(); check (editor.mappedModulator() < 0 && ! drawer.isVisible() && editor.getHeight() == closed, "MOD closes it again");
    }

    // --- marbles and KEEP
    p.selectPattern (6);
    set ("gate", 60); set ("memory", 70);
    dynamic_cast<juce::Button*> (find ("Keep"))->onClick();
    check (bank.index() == 6, "KEEP does nothing on FIX");
    dynamic_cast<juce::Button*> (find ("Marble"))->setToggleState (true, juce::sendNotificationSync);
    run (590);
    panel.refresh (true);
    check (value ("marble") > 0.5f && screen.marbleAmount() > 0.1f, "marbles roll");
    check (save (editor, name + "_marble.png"), "picture on MARBLE");
    Steps heard; for (size_t i = 0; i < 16; ++i) heard[i] = Step::unpack (p.view.steps[i].load());
    dynamic_cast<juce::Button*> (find ("Keep"))->onClick();
    check (bank.steps() == heard && value ("marble") < 0.5f && bank.currentName() == "MUDDY HOOFBEAT 2", "KEEP: the marbles' round is the pattern now, switch on FIX");
    run (1); panel.refresh (true);
    check (juce::exactlyEqual (screen.marbleAmount(), 0.0f), "FIX plays the pattern untouched");
    screen.setLane (S::velocity);
    save (editor, name + "_velocity.png");
    screen.setLane (S::note);

    // --- looks and size
    dynamic_cast<juce::Button*> (find ("Wood"))->onClick();
    check (p.look == 2 && panel.currentLook() == 2, "LOOKS 2");
    for (int i = 0; i < 12; ++i) panel.refresh (true);
    save (editor, name + "_wood.png");
    dynamic_cast<juce::Button*> (find ("Cowhide"))->onClick();
    for (int i = 0; i < 12; ++i) panel.refresh (true);
    save (editor, name + "_hide.png");
    dynamic_cast<juce::Button*> (find ("Larger"))->onClick();
    check (editor.getWidth() == 1104 && editor.getHeight() == 748, "SIZE +");
    for (int i = 0; i < 20; ++i) dynamic_cast<juce::Button*> (find ("Smaller"))->onClick();
    check (editor.getWidth() == 480 && editor.getHeight() == 325, "SIZE - stops at 50 %");
    dynamic_cast<juce::Button*> (find ("Size 90 %"))->onClick();
    check (editor.getWidth() == 864 && editor.getHeight() == 585, "click on SIZE: 90 %");
    dynamic_cast<juce::Button*> (find ("Metal"))->onClick();
    for (int i = 0; i < 12; ++i) panel.refresh (true);

    // --- saving and loading, also from before there were patterns
    dynamic_cast<juce::Button*> (find ("Cowhide"))->onClick();
    juce::MemoryBlock saved; p.getStateInformation (saved);
    {
        MooseqProcessor q; q.setStateInformation (saved.getData(), (int) saved.getSize());
        check (q.bank.steps() == bank.steps() && q.bank.currentName() == bank.currentName() && q.bank.size() == bank.size() && q.look == 3
               && q.bank.seed() == bank.seed() && std::abs (q.state.getRawParameterValue ("wild")->load() - 45.0f) < 0.06f, "project saves patterns, names, look and knobs");

        juce::XmlElement old ("COPYCOW_ARP");
        for (auto [id, v] : { std::pair { "rate", 7.0 }, { "gate", 25.0 }, { "source", 1.0 } })
        { auto* e = old.createNewChildElement ("PARAM"); e->setAttribute ("id", id); e->setAttribute ("value", v); }
        juce::MemoryBlock block; juce::AudioProcessor::copyXmlToBinary (old, block);
        q.setStateInformation (block.getData(), (int) block.getSize());
        check ((int) q.state.getRawParameterValue ("rate")->load() == 7 && std::abs (q.state.getRawParameterValue ("gate")->load() - 25.0f) < 0.06f
               && std::abs (q.state.getRawParameterValue ("wild")->load() - 35.0f) < 0.06f && q.bank.index() == 0
               && ! Shaker::isActive (q.readMods().playing()) && q.readMods().on == ModSet().on && q.shakes.size() == ShakeBank::numFactory(), "a project from version 0.2 still loads, without modulation");
        const char junk[] = "not a project"; q.setStateInformation (junk, sizeof junk);
        check ((int) q.state.getRawParameterValue ("rate")->load() == 7, "damaged data changes nothing");
    }

    // --- drawing time while playing: two columns per step
    {
        juce::Image canvas (juce::Image::ARGB, 1760, 440, true);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        for (int i = 0; i < 100; ++i)
        {
            juce::Graphics g (canvas);
            g.addTransform (juce::AffineTransform::scale (2.0f));
            g.reduceClipRegion (juce::Rectangle<int> (200, 40, 110, 158));
            screen.paint (g);
        }
        std::printf ("info  redraw per step %.2f ms\n", (juce::Time::getMillisecondCounterHiRes() - start) / 100.0);
    }

    set ("bypass", 1);
    run (2); panel.refresh (true);
    save (editor, name + "_bypass.png");
    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
