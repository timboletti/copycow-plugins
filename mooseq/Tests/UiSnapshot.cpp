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
    p.look = 1; p.sizePercent = 100; p.cows = 1;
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
    p.loadPreset (presets::find ("TIPSY CHILI")); p.setValue ("climb", 2);
    p.setBars (2); p.setSplit (2);
    for (auto [part, f] : { std::pair { 0, onward }, { 1, split }, { 2, stairs }, { 3, backward } }) p.setFigure (part, f);
    editor.panel.screen.choosePart (1); run (429);
    bool ok = save (editor, folder + "/metall.png");
    press ("Wood");    p.toggleSleep (1); mood (45, 0, 0, 20); p.setValue ("length", 4); run (330); ok = save (editor, folder + "/holz.png") && ok;
    press ("Cowhide"); p.toggleSleep (1); mood (0, 60, 30, 0); p.setValue ("length", 0); editor.panel.screen.showCows (false); run.chord ({ 76, 81 }); run (900); ok = save (editor, folder + "/fell.png") && ok;
    press ("Metal");   editor.panel.screen.showCows (true); mood (100, 100, 100, 70); run (290); ok = save (editor, folder + "/totally_gone.png") && ok;
    mood (0, 0, 60, 10);
    p.selectShake (ShakeBank::numFactory() - 1);
    MooseqProcessor::change (p.modParameter (3, MooseqProcessor::modRange), 2);
    editor.panel.mod.onClick();
    p.sizePercent = 100;                    // opening may have picked a smaller size for this screen
    press ("Metal");
    run (402);
    return save (editor, folder + "/milkshake.png") && ok ? 0 : 1;
}

static juce::String playNotes (MooseqProcessor& p, int seed)
{
    Transport t; p.setPlayHead (&t); p.setRateAndBufferSizeDetails (48000, 512); p.prepareToPlay (48000, 512); juce::AudioBuffer<float> a (2, 512); juce::MidiBuffer m; juce::Random r (seed); juce::String s;
    for (int i = 0, n = 1 + r.nextInt (7); i < n; ++i) m.addEvent (juce::MidiMessage::noteOn (1, 40 + r.nextInt (40), (juce::uint8) (40 + r.nextInt (80))), i);
    for (int b = 0; b < 375 * 8; ++b) { p.processBlock (a, m); for (auto e : m) s << b * 512 + e.samplePosition << " " << (e.getMessage().isNoteOn() ? 1 : 0) << " " << e.getMessage().getNoteNumber() << " " << (e.getMessage().isNoteOn() ? e.getMessage().getVelocity() : 0) << "\n"; m.clear(); t.ppq += 512 / 24000.0; }
    p.setPlayHead (nullptr); return s;
}
/** Projects written with 1.2.1, each with the notes it played there: <n>.project and <n>.txt */
static int oldProjects (const juce::String& folder)
{
    int same = 0, all = 0;
    for (auto& f : juce::File (folder).findChildFiles (juce::File::findFiles, false, "*.project"))
    {
        juce::MemoryBlock b; f.loadFileAsData (b); MooseqProcessor p; p.setStateInformation (b.getData(), (int) b.getSize());
        juce::MemoryBlock again; p.getStateInformation (again); MooseqProcessor q; q.setStateInformation (again.getData(), (int) again.getSize());     // and saved once more
        const int seed = f.getFileNameWithoutExtension().getIntValue(); const auto then = f.withFileExtension ("txt").loadFileAsString().removeCharacters ("\r"), now = playNotes (p, seed);
        ++all; if (now == then && playNotes (q, seed) == then) ++same; else std::printf ("differs: %d (%d and %d lines)\n", seed, juce::StringArray::fromLines (then).size(), juce::StringArray::fromLines (now).size());
    }
    std::printf ("%d of %d projects play the same notes\n", same, all);
    return same == all && all > 0 ? 0 : 1;
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 2 && juce::String (argv[1]) == "--screenshots")
        return screenshots (argv[2]);
    if (argc > 2 && juce::String (argv[1]) == "--projects")
        return oldProjects (argv[2]);
    const juce::String name = argc > 1 ? argv[1] : "ui";
    int failures = 0;
    auto check = [&] (bool ok, const char* what) { std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what); failures += ok ? 0 : 1; };

    MooseqProcessor p;
    p.look = 1; p.sizePercent = 100; p.cows = 1;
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
    using L = LadderScreen;
    auto find = [&] (const juce::String& title) -> juce::Component* { for (auto* c : panel.getChildren()) if (c->getTitle() == title) return c; return nullptr; };
    const auto button = [&] (const char* title) { return dynamic_cast<juce::Button*> (find (title)); };
    const auto knob = [&] (const char* title) { return dynamic_cast<juce::Slider*> (find (title)); };
    const auto slot = [] (int i) { return L::stepKey (i).getCentre(); };
    const auto food = [] (int f) { return L::foodKey (f).getCentre(); };
    const auto cow = [&] (int place) { return juce::Point<float> (60, screen.cowY (place)); };
    const auto chip = [] (int c) { return L::chip (c).getCentre().toFloat(); };
    const auto tile = [] (int f) { return L::tile ((int) (std::find (figures.begin(), figures.end(), f) - figures.begin())).getCentre(); };
    const auto belt = [&] { std::vector<int> v; for (int i = 0; i < numSteps; ++i) v.push_back (p.foods (i)); return v; };

    // --- every control is there, clickable where it is drawn, explains itself and does its job
    struct Place { const char* title; int x, y; };
    bool all = true, hints = true;
    for (auto& w : { Place { "Arp", 94, 619 }, { "Climb", 194, 619 }, { "Length", 292, 619 }, { "Rate", 434, 619 }, { "Gate", 524, 619 }, { "Swing", 604, 619 }, { "Skip Muted", 694, 619 }, { "Keep", 849, 619 }, { "Wild", 96, 789 }, { "Marbles", 198, 789 }, { "Memory", 294, 789 },
                     { "Drunk", 424, 789 }, { "Stoned", 544, 789 }, { "Spaced Out", 664, 789 }, { "Random", 849, 789 }, { "Mod", 900, 897 }, { "Smaller", 108, 897 }, { "Larger", 140, 897 }, { "Metal", 483, 897 }, { "Wood", 515, 897 }, { "Cowhide", 547, 897 } })
    {
        auto* c = find (w.title);
        if (c == nullptr || panel.getComponentAt (w.x, w.y) != c) { all = false; std::printf ("      %s\n", w.title); continue; }
        auto* tip = dynamic_cast<juce::TooltipClient*> (c);
        if (tip == nullptr || tip->getTooltip().length() < 15) { hints = false; std::printf ("      no hint: %s\n", w.title); }
    }
    check (all, "all 21 controls are clickable where they are drawn");
    if (! all) return 1;
    run (4);
    for (auto at : { juce::Point<float> { 12, 17 }, { 36, 17 }, { 120, 17 }, chip (0), chip (1), chip (2), chip (3), chip (4), chip (5), { 60, 99 }, { 400, 99 }, { 800, 99 }, { 40, 316 }, { 60, 200 }, { 500, 200 }, slot (3) }) if (screen.tipAt (at).length() < 12) { hints = false; std::printf ("      no hint at %.0f %.0f\n", at.x, at.y); }
    for (int f = 0; f < numFoods; ++f) hints = hints && screen.tipAt (food (f)).length() > 12;
    for (int f : figures) hints = hints && screen.tipAt (tile (f)).length() > 30;
    check (hints, "every knob, button and field has a hint");
    for (auto [title, id, v] : { std::tuple { "Rate", "rate", 10.0 }, { "Climb", "climb", 3.0 }, { "Length", "length", 4.0 }, { "Gate", "gate", 80.0 }, { "Swing", "swing", 12.0 }, { "Wild", "wild", 45.0 }, { "Marbles", "marbles", 55.0 }, { "Memory", "memory", 20.0 }, { "Drunk", "drunk", 33.0 }, { "Stoned", "stoned", 66.0 }, { "Spaced Out", "spaced", 99.0 } })
    {
        knob (title)->setValue (v, juce::sendNotificationSync);
        all = all && std::abs (value (id) - (float) v) < 0.06f;
    }
    check (all, "eleven knobs set eleven parameters");
    for (auto [title, id] : { std::pair { "Skip Muted", "skip" }, { "Keep", "keep" } })
    {
        const bool was = value (id) > 0.5f;
        button (title)->setToggleState (! was, juce::sendNotificationSync); all = all && (value (id) > 0.5f) != was;
        button (title)->setToggleState (was, juce::sendNotificationSync);   all = all && (value (id) > 0.5f) == was;
    }
    check (all, "two switches switch");
    check (find ("MOOSEQ " JucePlugin_VersionString) == panel.getComponentAt (800, 60), "the badge knows the version: " JucePlugin_VersionString);

    // --- JAM: it plays without a key, and stops doing so with the first one
    p.loadPreset (0);
    check (value ("drunk") < 0.1f && value ("length") < 0.5f, "a preset puts moods and LENGTH back");
    run (100);
    check (p.jam && p.view.cows == 4 && run.notes.size() > 5 && run.peak > 0.02f, "JAM: plays and sounds at once, without a key");
    save (editor, name + "_jam.png");
    run.notes.clear(); run.chord ({ 48, 60, 67 }); run (100);
    check (! p.jam && p.view.cows == 3 && std::all_of (run.notes.begin(), run.notes.end(), [] (int n) { return n % 12 == 0 || n % 12 == 7; }), "the first key ends JAM: three keys, three cows");
    set ("climb", 1);

    // --- steps and food
    click (screen, slot (2)); check (screen.picked() == 4, "click a step: chosen");
    click (screen, food (chili)); check (p.foods (2) == bit (chili), "then food: it lies there");
    click (screen, food (chili)); check (p.foods (2) == empty, "the same food again takes it away");
    drag (screen, slot (9), slot (4)); click (screen, food (chili)); { bool row = true; for (int i = 4; i <= 9; ++i) row = row && has (p.foods (i), chili); check (row && ! has (p.foods (10), chili) && ! has (p.foods (3), chili), "drag across steps: all of them get it"); }
    click (screen, chip (L::undoChip)); { bool row = true; for (int i = 4; i <= 9; ++i) row = row && ! has (p.foods (i), chili); check (row, "UNDO takes all of them back at once"); }
    drag (screen, food (salt), slot (12)); check (has (p.foods (12), salt) && screen.picked() == 1u << 12, "drag food onto a step");
    drag (screen, food (salt), slot (12)); check (has (p.foods (12), salt), "dragging never takes away");
    click (screen, slot (6)); click (screen, food (empty)); check (p.foods (6) == 0, "X: a rest");
    click (screen, slot (7)); click (screen, slot (7)); check (p.foods (7) == 0, "double click switches a step off"); juce::Thread::sleep (400); click (screen, slot (7)); click (screen, slot (7)); check (p.foods (7) == bit (hay), "and on again");
    run (2); drag (screen, food (apple), cow (1)); run (2); check (has ((Foods) p.view.treats[1].load(), apple), "drag food onto a cow: a treat");
    run.notes.clear(); run (300); check (std::count (run.notes.begin(), run.notes.end(), 72) > 0, "and she sings an octave higher"); save (editor, name + "_treat.png");
    run (400); check (p.view.treats[1] == 0, "after two bars it is over");
    p.loadPreset (0); click (screen, slot (4));
    for (auto f : { apple, chili, salt }) click (screen, food (f));
    check (p.foods (4) == (bit (apple) | bit (chili) | bit (salt)), "three foods share a step, hay makes room");
    click (screen, food (salt)); check (p.foods (4) == (bit (apple) | bit (chili)), "one of them goes alone");

    const auto before = belt();
    set ("swing", 7); set ("drunk", 40); p.setBars (2); button ("Random")->onClick(); check (std::abs (value ("swing") - 7) < 0.1f && value ("drunk") > 39 && juce::roundToInt (value ("rate")) == 13 && p.bars() == 2, "RANDOM leaves timing, moods and the number of bars alone"); set ("drunk", 0); set ("swing", 0);
    check (belt() != before && p.presetName().containsChar (' '), "RANDOM: new food, new name");
    std::printf ("      %s\n", p.presetName().toRawUTF8());
    click (screen, chip (L::undoChip)); check (belt() == before, "UNDO brings the old steps back");

    // --- figures and parts
    p.loadPreset (0); set ("climb", 1);
    for (int f : figures) { click (screen, tile (f)); all = all && p.figure (0) == f; click (screen, tile (onward)); }
    check (all, "twelve figures, twelve clicks");
    for (int i = 0; i < (int) figures.size(); ++i) { knob ("Arp")->setValue (i, juce::sendNotificationSync); all = all && p.figure (0) == figures[(size_t) i]; }
    check (all, "ARP goes through the same twelve"); panel.refresh (true);
    click (screen, tile (onward)); panel.refresh (true); check (knob ("Arp")->getValue() < 0.5, "and turns along with a click in the display");
    click (screen, L::barKey (2).getCentre()); click (screen, L::splitKey (1).getCentre()); check (p.bars() == 2 && p.split() == 2 && p.numParts() == 4, "two bars in halves: four parts");
    int turn = 0; for (int f : { onward, backward, stairs, thereAndBack }) { click (screen, screen.partKey (turn).getCentre()); all = all && screen.part() == turn; click (screen, tile (f)); ++turn; }
    check (all && p.figure (0) == onward && p.figure (1) == backward && p.figure (2) == stairs && p.figure (3) == thereAndBack, "every part gets its own figure");
    knob ("Arp")->setValue (3, juce::sendNotificationSync); check (p.figure (3) == outIn && p.figure (0) == onward, "ARP turns the figure of the chosen part");
    run (400); save (editor, name + "_parts.png");
    click (screen, L::barKey (4).getCentre()); check (p.numParts() == 8 && p.figure (4) == onward && p.figure (5) == backward && p.figure (7) == outIn, "more bars begin as copies");
    click (screen, L::splitKey (2).getCentre()); check (p.numParts() == 16 && p.figure (2) == backward && p.figure (3) == backward && p.figure (4) == stairs, "quarters take over what the halves did"); run (30); save (editor, name + "_sixteen.png");
    click (screen, L::barKey (1).getCentre()); click (screen, L::splitKey (0).getCentre()); check (p.numParts() == 1 && screen.part() == 0, "and back to one");
    click (screen, tile (split)); run (3); save (editor, name + "_split.png"); click (screen, L::wayKey (true, wayDice).getCentre()); click (screen, L::wayKey (false, wayDown).getCentre()); check (p.way (true) == wayDice && p.way (false) == wayDown, "SPLIT: a direction for each half");
    click (screen, { 500, 200 }); check (p.figure (0) == split, "a click elsewhere closes the little window"); click (screen, tile (onward));

    // Held down: only for the moment
    screen.mouseDown (mouse (screen, tile (backward), tile (backward), false)); check (p.readSettings().over == backward && p.figure (0) == onward, "a figure held down plays at once");
    juce::Thread::sleep (330); screen.mouseUp (mouse (screen, tile (backward), tile (backward), false)); check (p.readSettings().over < 0 && p.figure (0) == onward, "and is gone when you let go");

    // Drawing: takes over what was there, then follows the hand
    p.loadPreset (0); set ("climb", 2); p.setFigure (0, onward); run (60);
    const auto pad = [&] (float step, float rung) { return juce::Point<float> { L::left + L::step * step, screen.rungY (rung) }; };
    drag (screen, pad (8.5f, 0), pad (11.5f, 3));
    check (p.figure (0) == drawn && p.rung (0, 8) == 0 && p.rung (0, 9) == 1 && p.rung (0, 10) == 2 && p.rung (0, 11) == 3, "draw across the ladder: DRAW, rung by rung");
    check (p.rung (0, 0) == 0 && p.rung (0, 1) == 1 && p.rung (0, 2) == 2, "the rest keeps the melody of the figure before"); run (100); save (editor, name + "_draw.png");
    click (screen, chip (L::undoChip)); check (p.figure (0) == onward, "UNDO");

    // Press and hold: stutter
    { while (transport.ppq < std::ceil (transport.ppq / 4) * 4 - 0.022) run (1); run (100); const auto at = pad (8, 2); screen.mouseDown (mouse (screen, at, at, false)); run (40); run.notes.clear(); run (150); std::set<int> two (run.notes.begin(), run.notes.end()); const auto n = run.notes.size();
      check (two.size() <= 2 && n >= 10, "press and hold: the same two steps again and again");
      screen.mouseDrag (mouse (screen, at.translated (68, 0), at, true)); run (40); run.notes.clear(); run (150); two = { run.notes.begin(), run.notes.end() }; check (two.size() > 2, "to the side: four steps"); save (editor, name + "_stutter.png");
      screen.mouseUp (mouse (screen, at, at, false)); run (60); run.notes.clear(); run (190); two = { run.notes.begin(), run.notes.end() }; check (two.size() > 4, "let go: on in time"); }

    // --- the ladder shows what sounds
    p.loadPreset (0); click (screen, slot (0)); click (screen, food (trough)); click (screen, slot (8)); click (screen, food (trough)); set ("climb", 1); p.setBars (2); p.setFigure (1, shuffle); run (375 * 2);
    for (float marbles : { 0.0f, 60.0f })
    {
        set ("marbles", marbles);
        run.notes.clear(); while (transport.ppq < std::ceil (transport.ppq / 4) * 4 - 0.022) run (1);
        run (6); run.notes.clear(); const auto shown = screen.events(); run (181);   // the rest of the bar
        std::multiset<int> seen, heard (run.notes.begin(), run.notes.end()); for (auto& e : shown) if (e.x > 0.5f) for (auto& n : e.notes) seen.insert (n.pitch);
        check (! seen.empty() && seen == heard, "the ladder shows the notes that sound");
    }
    set ("marbles", 0);
    click (screen, chip (L::restartChip)); check (value ("restart") < 0.5f, "RESTART LOOP"); click (screen, chip (L::restartChip)); check (value ("restart") > 0.5f, "RESTART BAR");
    set ("length", 4); run (60); save (editor, name + "_length.png"); set ("length", 0); p.setBars (1);

    // --- cows
    check (p.herdLine() == std::vector<int> { 0, 1, 2 }, "the herd stands from low to high");
    drag (screen, cow (0), cow (2)); check (p.herdLine() == std::vector<int> { 1, 2, 0 }, "drag a cow to another rung");
    run (60); click (screen, cow (0)); check (p.isAsleep (1), "click: she sleeps"); run (60); save (editor, name + "_asleep.png");
    click (screen, cow (0)); check (! p.isAsleep (1), "click: awake again");
    click (screen, chip (L::undoChip)); check (p.isAsleep (1), "UNDO works for cows, too"); p.toggleSleep (1);
    click (screen, { 30, 316 }); check (! screen.showsCows() && p.cows == 0, "COWS off"); run (30); save (editor, name + "_plain.png");
    { MooseqEditor second (p); check (! second.panel.screen.showsCows(), "the project remembers it"); }
    click (screen, { 30, 316 }); check (screen.showsCows() && p.cows == 1, "COWS on");
    click (screen, chip (L::holdChip)); check (value ("hold") > 0.5f, "HOLD");
    click (screen, chip (L::holdChip));
    click (screen, chip (L::soundChip)); run (40); run.peak = 0; run.notes.clear(); run (60); check (run.peak < 1.0e-3f && ! run.notes.empty(), "MIDI: silent, but the notes go on");
    click (screen, chip (L::soundChip));

    // --- presets
    click (screen, { 120, 17 }); run (3); save (editor, name + "_list.png");
    click (screen, { 40, 38 + 36 * 3 + 10 }); click (screen, { 118 + 152 * 2 + 10, 38 + 22 * 2 + 8 });
    const int picked = presets::firstOf (3) + 12;
    check (p.presetIndex() == picked, "a preset from the list"); click (screen, { 850, 17 });
    click (screen, { 38, 17 }); check (p.presetIndex() == picked + 1, "arrow right"); click (screen, { 14, 17 }); check (p.presetIndex() == picked, "arrow left");
    { bool offered = true; for (int k = 0; k < presets::total; ++k) offered = offered && std::count (figures.begin(), figures.end(), presets::make (k).order) == 1; for (uint32_t k = 0; k < 500; ++k) for (auto f : presets::random (k).figs) offered = offered && std::count (figures.begin(), figures.end(), (int) f) == 1; check (offered, "presets and RANDOM only use the twelve figures"); }

    // --- KEEP: from here on every bar is the same
    p.loadPreset (presets::find ("WOBBLY FEAST")); set ("rate", 13); set ("skip", 0); set ("wild", 80);
    run (375 * 3); button ("Keep")->setToggleState (true, juce::sendNotificationSync);
    run (375); run.notes.clear(); run (375); auto one = run.notes; run.notes.clear(); run (375);
    check (one == run.notes && ! one.empty(), "KEEP: the same bar again and again");

    // --- the clip
    { const auto file = p.writeMidiClip(); juce::FileInputStream in (file); juce::MidiFile m; const bool ok = m.readFrom (in); int ons = 0; double last = 0; bool chord = true;
      if (ok) for (auto* e : *m.getTrack (0)) { if (e->message.isNoteOn()) { ++ons; const int k = e->message.getNoteNumber() % 12; chord = chord && (k == 0 || k == 7); } last = e->message.getTimeStamp(); }
      check (ok && ons > 20 && chord && std::abs (last - 16 * 960) < 1, "DRAG MIDI: four bars with the last chord"); }
    button ("Keep")->setToggleState (false, juce::sendNotificationSync);
    for (const char* id : { "drunk", "stoned", "spaced", "wild", "marbles" }) set (id, 0);

    // --- MILK-SHAKE
    {
        auto& drawer = editor.drawer; auto& shake = drawer.screen;
        using D = ShakeScreen;
        const int closed = editor.getWidth(), high = editor.getHeight();
        panel.mod.onClick();
        check (drawer.isVisible() && editor.getWidth() > closed / 2 && p.modOpen, "MOD opens the drawer"); button ("Size 90 %")->onClick(); button ("Larger")->onClick();
        check (editor.getWidth() == 960 + 6 + 424 && editor.getHeight() == high && drawer.getX() == 0, "to the right, as high as the device");
        auto part = [&] (const juce::String& title) -> juce::Component* { for (auto* c : drawer.getChildren()) if (c->getTitle() == title) return c; return nullptr; };
        const auto row = [] (int m, float x, float y) { return juce::Point<float> { x, D::rowY (m) + y }; };
        const auto field = [] (int m, int t) { return juce::Point<float> { D::tableLeft + D::column * ((float) m + 0.5f), D::head + D::targetHeight() * ((float) t + 0.5f) }; };
        const auto choice = [] (int i) { return juce::Point<float> { i % 2 ? 170.0f : 50.0f, 34 + D::choice * ((float) (i / 2) + 0.5f) }; };
        const auto modulator = [&] (int m) { return p.readMods().slot[m]; };

        bool placed = true;
        for (int m = 0; m < 8; ++m)
            placed = placed && drawer.getComponentAt (MilkshakeDrawer::rateCentre (m)) == part ("Mod " + juce::String (m + 1) + " Rate") && drawer.getComponentAt (MilkshakeDrawer::depthCentre (m)) == part ("Mod " + juce::String (m + 1) + " Depth");
        check (placed && drawer.getComponentAt (158, 889) == part ("Shake") && drawer.getComponentAt (356, 889) == part ("Clear"), "16 knobs and two buttons where they are drawn");
        bool tips = true; for (int m = 0; m < 8; ++m) for (auto at : { row (m, 80, 40), row (m, 200, 12), row (m, 200, 35), row (m, 200, 60), row (m, 20, 80), row (m, 60, 80), row (m, 100, 80), row (m, 200, 80) }) tips = tips && shake.tipAt (at).length() > 15; check (tips, "hints for every field");

        dynamic_cast<juce::Slider*> (part ("Mod 3 Depth"))->setValue (0.5, juce::sendNotificationSync); p.syncShake();
        check (std::abs (modulator (2).depth - 0.5f) < 0.001f && p.shakes.currentName() == "EMPTY GLASS 2", "a DEPTH knob; the change is filed under a new name");
        click (shake, row (2, 80, 40)); check (shake.getPage() == D::Page::shapes, "the curve opens the shapes"); save (drawer, name + "_shapes.png");
        click (shake, choice (milkshake::Wander)); check (modulator (2).shape == milkshake::Wander && shake.getPage() == D::Page::modulators, "choose a shape");
        click (shake, row (2, 200, 35)); check (! modulator (2).sync, "SYNC to FREE");
        click (shake, row (2, 200, 60)); check (shake.getPage() == D::Page::times, "the time opens the list of note values"); save (drawer, name + "_times.png"); click (shake, choice (17)); check (modulator (2).sync && milkshake::noteIndex (modulator (2).rate) == 17, "1/4, in SYNC again");
        click (shake, row (2, 100, 80)); check (shake.getPage() == D::Page::targets, "TARGET opens its page"); save (drawer, name + "_targets.png");
        click (shake, choice (targetVelocity)); check (modulator (2).target == targetVelocity, "choose a target");
        click (shake, { 200, 15 }); check (shake.getPage() == D::Page::table, "GRID");
        click (shake, field (2, targetGate)); check (std::abs (modulator (2).extra[targetGate] - 0.4f) < 0.001f, "a click adds a target with +40 %");
        drag (shake, field (2, targetGate), field (2, targetGate).translated (0, 63)); check (std::abs (modulator (2).extra[targetGate] + 0.3f) < 0.011f, "dragging changes the amount");
        click (shake, field (5, firstDepth + 1)); check (modulator (5).target == firstDepth + 1 && std::abs (modulator (5).depth - 0.4f) < 0.001f, "the first field of an idle modulator is its main target, and any of them can move any other");
        drawer.refresh (true); save (drawer, name + "_grid.png");
        { const auto at = field (5, firstDepth + 1); shake.mouseDown (mouse (shake, at, at, false)); shake.mouseDoubleClick (mouse (shake, at, at, false)); shake.mouseUp (mouse (shake, at, at, false)); }
        check (juce::exactlyEqual (modulator (5).depth, 0.0f), "double click: 0");
        click (shake, { 30, 12 }); check (shake.getPage() == D::Page::modulators, "BACK");

        // --- ON and MAP
        const auto keep = p.readMods();
        click (shake, row (2, 20, 80));
        check (! p.readMods().on[2] && std::abs (modulator (2).depth - 0.5f) < 0.001f && ! Shaker::isActive (p.readMods().playing()), "ON off: no effect, the settings stay");
        auto& map = editor.deviceMap; auto& map2 = editor.drawerMap;
        click (shake, row (2, 57, 80));
        check (editor.mappedModulator() == 2 && map.isVisible() && map2.isVisible() && panel.getComponentAt (524, 619) == &map, "MAP lies over the device");
        check (drawer.getComponentAt (MilkshakeDrawer::rateCentre (3)) == &map2 && drawer.getComponentAt (MilkshakeDrawer::depthCentre (5)) == &map2 && drawer.getComponentAt (100, 300) == &shake, "in the drawer it takes every RATE and DEPTH, the rest stays usable");
        map.mouseMove (mouse (map, { 604, 619 }, { 604, 619 }, false)); save (editor, name + "_map.png");
        click (map, { 604, 619 });
        check (modulator (2).target == targetSwing && p.readMods().on[2] && editor.mappedModulator() < 0 && ! map.isVisible(), "click on SWING: main target, switched on, done");

        const std::tuple<int, float, float> places[] = { { targetNote, 500, 330 }, { targetVelocity, 500, 445 }, { targetGate, 524, 619 }, { targetSwing, 604, 619 }, { targetChance, 300, 495 }, { targetWild, 96, 789 }, { targetOctave, 194, 619 }, { targetMarbles, 198, 789 }, { targetMemory, 294, 789 },
                                                         { targetDrunk, 424, 789 }, { targetStoned, 544, 789 }, { targetSpaced, 664, 789 }, { targetLength, 292, 619 } };
        bool every = std::size (places) == numTargets;
        for (auto [t, x, y] : places) { editor.startMapping (4); click (map, { x, y }); every = every && modulator (4).target == t; }
        for (int m = 0; m < 8; ++m)
        {
            editor.startMapping (7); click (map2, MilkshakeDrawer::rateCentre (m).toFloat());  every = every && modulator (7).target == firstRate + m;
            editor.startMapping (7); click (map2, MilkshakeDrawer::depthCentre (m).toFloat()); every = every && modulator (7).target == firstDepth + m;
        }
        check (every && std::abs (modulator (4).depth - 0.4f) < 0.001f, "MAP reaches all 29 targets, starting at +40 %");

        editor.startMapping (4);
        const auto shift = [&] (juce::Point<float> at) { auto e = mouse (map, at, at, false); map.mouseDown ({ e.source, at, juce::ModifierKeys::leftButtonModifier | juce::ModifierKeys::shiftModifier, 0, 0, 0, 0, 0, &map, &map, e.eventTime, at, e.eventTime, 1, false }); };
        shift ({ 524, 619 });
        check (modulator (4).target == targetLength && std::abs (modulator (4).extra[targetGate] - 0.4f) < 0.001f && editor.mappedModulator() == 4, "with SHIFT: one more target, MAP stays on");
        click (map, { 524, 619 });
        check (modulator (4).target == targetGate && juce::exactlyEqual (modulator (4).extra[targetGate], 0.0f), "an extra target that becomes the main one counts once");
        editor.startMapping (1); map.keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); const bool esc = editor.mappedModulator() < 0;
        editor.startMapping (1); click (map, { 600, 897 }); check (esc && editor.mappedModulator() < 0, "Esc or a click elsewhere ends it");
        click (shake, row (1, 57, 80)); click (shake, row (1, 57, 80)); check (editor.mappedModulator() < 0, "a second click on MAP, too");
        p.applyMods (keep);

        // ON without any effect starts at +40 %, and the range switch multiplies
        p.selectShake (0); drawer.refresh (true); click (shake, row (3, 20, 80));
        check (std::abs (modulator (3).depth - 0.4f) < 0.001f && p.readMods().on[3], "ON on an idle modulator: +40 %");
        click (shake, row (3, 20, 80)); check (! p.readMods().on[3] && std::abs (modulator (3).depth - 0.4f) < 0.001f, "the next click switches it off");
        { auto* range = drawer.getComponentAt (393, MilkshakeDrawer::rowTop (3) + 20); click (*range, { 17, 13 }); check (modulator (3).range == 4, "range switch: 400 %"); drawer.refresh (true); save (drawer, name + "_range.png"); click (*range, { 17, 68 }); check (modulator (3).range == 1, "a click on the value goes on, back to 100 %"); }
        p.applyMods (keep); p.syncShake();

        const auto mine = p.readMods(); const int before2 = p.shakes.index();
        dynamic_cast<juce::Button*> (part ("Shake"))->onClick();
        check (p.shakes.index() == before2 + 1 && ! ShakeBank::same (p.readMods(), mine), "RANDOM: new modulators");
        std::printf ("      %s\n", p.shakes.currentName().toRawUTF8());
        bool different = true;
        for (int k = 0; k < 300; ++k) { p.randomShake(); std::set<int> targets; int n = 0; for (auto& x : p.readMods().slot) if (std::abs (x.depth) > 0.004f) { ++n; targets.insert (x.target); } different = different && n >= 2 && n <= 5 && (int) targets.size() == n; }
        check (different && p.shakes.size() <= ShakeBank::numFactory() + 100, "300 times RANDOM: 2 to 5 modulators, all different targets");

        p.selectShake (11); set ("gate", 40);
        for (int k = 0; k < 80; ++k) { run (4); panel.refresh (true); drawer.refresh (true); }
        check (p.view.shaking && std::abs (p.view.now[0].load() - 0.4f) + std::abs (p.view.now[1].load() - value ("swing") * 0.01f) > 0.01f, "GATE and SWING are being moved");
        save (editor, name + "_mod.png");
        for (int l : { 2, 3 }) { button (l == 2 ? "Wood" : "Cowhide")->onClick(); save (editor, name + "_mod" + juce::String (l) + ".png"); }
        button ("Metal")->onClick();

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
        panel.mod.onClick(); check (editor.mappedModulator() < 0 && ! drawer.isVisible() && editor.getWidth() == closed, "MOD closes it again");
    }

    // --- six cows, all moods
    run.chord ({ 72, 76, 79 }); p.loadPreset (presets::find ("WOBBLY FEAST")); set ("drunk", 90); set ("stoned", 70); set ("spaced", 80); run (400);
    check (p.view.cows == 6, "six keys, six cows"); save (editor, name + "_gone.png");

    // --- looks and size
    button ("Wood")->onClick(); check (p.look == 2 && panel.currentLook() == 2, "LOOKS 2"); save (editor, name + "_wood.png");
    button ("Cowhide")->onClick(); save (editor, name + "_hide.png");
    button ("Larger")->onClick(); check (editor.getWidth() == 1104 && editor.getHeight() == 1065, "SIZE +");
    for (int k = 0; k < 20; ++k)
        button ("Smaller")->onClick();
    check (editor.getWidth() == 480 && editor.getHeight() == 463, "SIZE - stops at 50 %");
    button ("Size 90 %")->onClick(); check (editor.getWidth() == 864 && editor.getHeight() == 833, "click on SIZE: 90 %");
    button ("Metal")->onClick();

    // --- saving and loading, also from before
    p.setBars (3); p.setSplit (2); for (int k = 0; k < 6; ++k) p.setFigure (k, figures[(size_t) (k + 4)]); p.setFigure (5, drawn); for (int k = 0; k < 16; ++k) p.draw (2, k, 15 - k); p.setWay (true, wayDice); set ("length", 3);
    p.moveCow (0, 3); p.toggleSleep (2); p.setFoods (5, bit (marble) | bit (chili)); set ("keep", 1); run (3);
    juce::MemoryBlock saved; p.getStateInformation (saved);
    {
        MooseqProcessor q; q.setStateInformation (saved.getData(), (int) saved.getSize());
        bool same = q.presetName() == p.presetName() && q.isAsleep (2) && ! q.jam && q.presetIndex() == p.presetIndex() && q.bars() == 3 && q.split() == 2 && q.way (true) == wayDice && q.rung (2, 3) == 12;
        for (int k = 0; k < numSteps; ++k) same = same && q.foods (k) == p.foods (k);
        for (int k = 0; k < 6; ++k) same = same && q.figure (k) == p.figure (k);
        Transport t2; t2.ppq = transport.ppq; q.setPlayHead (&t2); q.setRateAndBufferSizeDetails (48000, 512); q.prepareToPlay (48000, 512);
        Player other { q, t2 }; other.chord ({ 48, 60, 67, 72, 76, 79 }); run.notes.clear(); run (375 * 2); other (375 * 2);
        std::vector<int> a (run.notes.end() - 20, run.notes.end()), b (other.notes.end() - 20, other.notes.end());
        check (same && q.herdLine() == p.herdLine() && a == b, "a project saves steps, parts, figures, drawing, herd, name, and even the bar kept with KEEP");

        // Saved before the window was ever open: COWS stays undecided
        { MooseqProcessor fresh; juce::MemoryBlock m; fresh.getStateInformation (m); MooseqProcessor z; z.setStateInformation (m.getData(), (int) m.getSize()); check (z.cows == -1, "COWS: undecided stays undecided"); }

        // What a project from 1.2 looks like inside
        {
            MooseqProcessor earlier; earlier.loadPreset (5); juce::MemoryBlock then; earlier.getStateInformation (then);
            auto xml = juce::AudioProcessor::getXmlFromBinary (then.getData(), (int) then.getSize());
            auto* extra = xml->getChildByName ("MOOSEQ"); for (const char* n : { "version", "bars", "split", "figures", "steady", "low", "high" }) extra->removeAttribute (n);
            const auto put = [&xml] (const char* id, double v) { auto* e = xml->getChildByAttribute ("id", id); if (e == nullptr) { e = xml->createNewChildElement ("PARAM"); e->setAttribute ("id", id); } e->setAttribute ("value", v); };
            for (auto [id, v] : { std::pair { "order", 6.0 }, { "drunk", 1.0 }, { "stoned", 0.0 }, { "spaced", 1.0 }, { "wild", 40.0 }, { "mod1Rate", 3.0 / 15 }, { "mod1Sync", 1.0 }, { "mod2Rate", 0.4 }, { "mod2Sync", 0.0 }, { "mod3Target", 9.0 }, { "mod3Depth", 0.7 }, { "mod8Target", 10.0 }, { "mod4ToNextRate", 0.3 }, { "mod4ToWild", 0.6 } }) put (id, v);
            juce::AudioProcessor::copyXmlToBinary (*xml, then); q.setStateInformation (then.getData(), (int) then.getSize());
            const auto m = q.readMods();
            check (q.figure (0) == asPlayed && std::abs (q.value ("drunk") - 70) < 0.1f && q.value ("stoned") < 0.1f && std::abs (q.value ("spaced") - 70) < 0.1f && ! q.readSettings().steady && q.numParts() == 1, "1.2: figure and moods are converted");
            check (milkshake::noteIndex (m.slot[0].rate) == 7 && std::abs (m.slot[1].rate - 0.4f) < 0.001f && m.slot[2].target == firstRate + 3 && m.slot[7].target == firstDepth && std::abs (m.slot[3].extra[firstRate + 4] - 0.3f) < 0.001f && std::abs (m.slot[3].extra[targetDrunk] - 0.3f) < 0.001f && std::abs (m.slot[3].extra[targetStoned]) < 0.001f, "1.2: MILK-SHAKE is converted");
        }

        juce::XmlElement old ("COPYCOW_ARP");
        for (auto [id, v] : { std::pair { "rate", 7.0 }, { "gate", 25.0 }, { "wild", 90.0 }, { "marble", 1.0 }, { "mod1Depth", 0.8 } })
        { auto* e = old.createNewChildElement ("PARAM"); e->setAttribute ("id", id); e->setAttribute ("value", v); }
        juce::MemoryBlock block; juce::AudioProcessor::copyXmlToBinary (old, block);
        q.setStateInformation (block.getData(), (int) block.getSize());
        check ((int) q.value ("rate") == 7 && std::abs (q.value ("gate") - 25.0f) < 0.06f && q.value ("wild") < 0.1f && q.value ("sound") < 0.5f && ! q.jam && q.figure (0) == onward
               && ! Shaker::isActive (q.readMods().playing()), "a project from before 1.0 opens quietly: RATE and GATE stay, no extra sound");
        const char junk[] = "not a project"; q.setStateInformation (junk, sizeof junk);
        check ((int) q.value ("rate") == 7, "damaged data changes nothing");
    }

    for (bool drawerToo : { false, true })
    {
        juce::Image canvas (juce::Image::ARGB, 1760, 1600, true);
        const auto start = juce::Time::getMillisecondCounterHiRes();
        for (int k = 0; k < 60; ++k) { juce::Graphics g (canvas); g.addTransform (juce::AffineTransform::scale (2.0f)); if (drawerToo) editor.drawer.screen.paint (g); else screen.paint (g); }
        std::printf ("info  one picture of %s %.1f ms\n", drawerToo ? "the drawer" : "the display", (juce::Time::getMillisecondCounterHiRes() - start) / 60.0);
    }

    set ("bypass", 1); run (4); save (editor, name + "_bypass.png");
    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
