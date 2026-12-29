#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;
using namespace pitchfork;

//==============================================================================
hw::Knob& PitchForkEditor::knob (const char* pid, const String& tip, const char* lid)
{
    if (lid == nullptr) lid = pid;
    auto* v = values.add (new hw::Value (proc.state, pid, lid)); content.addAndMakeVisible (v);
    auto* k = knobs.add (new hw::Knob (proc.state, pid, lid, tip)); content.addAndMakeVisible (k);
    k->onDrag = [v] (bool on) { v->setHot (on); };
    return *k;
}
void PitchForkEditor::toggle (const char* pid, float up, const String& tip)
{
    content.addAndMakeVisible (values.add (new hw::Value (proc.state, pid, pid)));
    content.addAndMakeVisible (toggles.add (new hw::Toggle (proc.state, pid, up, tip)));
}
TextButton& PitchForkEditor::lcd (const String& text, int x, int w, const String& tip, const char* style)
{
    auto* b = lcdButtons.add (new TextButton (text)); b->setTooltip (tip); b->setComponentID (style); b->setBounds (x, 4, w, 24); display.addAndMakeVisible (b); return *b;
}

static bool differs (const milkshake::Settings& a, const milkshake::Settings& b)
{
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto &x = a.slot[i], &y = b.slot[i];
        if (x.shape != y.shape || x.sync != y.sync || x.rate != y.rate || x.depth != y.depth || x.range != y.range || x.target != y.target || ! std::equal (std::begin (x.extra), std::end (x.extra), std::begin (y.extra))) return true;
    }
    return false;
}

static const char* watched[] = { id::sync, id::trigger, id::lfoSync, id::bypass };

PitchForkEditor::PitchForkEditor (PitchForkProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel ({ { { BinaryData::geraet_metall_jpg, BinaryData::geraet_metall_jpgSize }, { BinaryData::geraet_holz_jpg, BinaryData::geraet_holz_jpgSize }, { BinaryData::geraet_fell_jpg, BinaryData::geraet_fell_jpgSize } } }), curve (p),
      randomize ("randomize", "Rolls a new curve and leaves every knob alone. AMOUNT sets how different it gets, UNDO brings the old one back."),
      freeze (id::freeze, "Holds the pitch where it is right now until you click again."),
      on (id::bypass, "Lit: the effect is on. Off lets the original through, still in time."),
      drawer (p), overlay (p)
{
    setLookAndFeel (&look); tooltips.setLookAndFeel (&look);
    addAndMakeVisible (content); content.addAndMakeVisible (panel); panel.setBounds (0, 0, baseW, baseH);

    // Taster zuerst, damit ihr Schein unter den Zeigern liegt
    for (auto* b : { &randomize, &freeze, &on }) content.addAndMakeVisible (b);
    content.addAndMakeVisible (values.add (new hw::Value (proc.state, id::freeze, id::freeze))); content.addAndMakeVisible (values.add (new hw::Value (proc.state, id::bypass, id::bypass)));
    randomize.setTitle ("Randomize"); freeze.setTitle ("Freeze"); on.setTitle ("On");
    randomize.onClick = [this] { proc.randomiseCurve(); flash = 1; curve.shakeFields(); };
    freezeAtt = std::make_unique<ParameterAttachment> (*proc.state.getParameter (id::freeze), [] (float) {}); onAtt = std::make_unique<ParameterAttachment> (*proc.state.getParameter (id::bypass), [] (float) {});
    freeze.onClick = [this] { freezeAtt->setValueAsCompleteGesture (raw (id::freeze) > .5f ? 0.0f : 1.0f); }; on.onClick = [this] { onAtt->setValueAsCompleteGesture (raw (id::bypass) > .5f ? 0.0f : 1.0f); };

    knob (id::range, "How far the curve bends the pitch, in semitones. Left of the middle it is upside down. 0 is off.");
    knob (id::fine, "Shifts everything by up to one semitone. In the middle nothing changes.");
    knob (id::depth, "How much of RANGE is used, for movements smaller than a semitone. Left of the middle the curve is upside down.");
    knob (id::motion, "Turns all pitch movement up or down at once: curve, LFO, HUMANIZE and DRIFT. 0 stands still.");
    knob (id::scale, "The pitch jumps between notes of a scale instead of sliding. SMOOTH turns the jumps into glides.");
    knob (id::mutate, "Warps the curve step by step, from slightly off to a different one. SEED picks which. 0 is off.");
    knob (id::randomAmount, "How far RANDOMIZE moves away from the curve you have. 0 changes nothing, 100 is a new one.");
    knob (id::humanize, "Every pass gets slightly different timing and strength, as if played by hand. 0 is off.");
    knob (id::drift, "The pitch wanders slowly like a tired tape machine. 0 is off.");
    knob (id::stepChance, "How often a part of the curve jumps to a random pitch. 0 is off.");
    knob (id::seed, "Picks another variation for RANDOMIZE, MUTATE, HUMANIZE and STEPS. The same number sounds the same.");
    toggle (id::seedLock, 1, "Down is off. Up: RANDOMIZE keeps this SEED, so you can repeat a result.");

    toggle (id::sync, 1, "Up: the curve follows the song tempo. Down: it runs freely, in hertz.");
    knob (id::rate, "How long one pass of the curve takes. Shorter is faster."); knob (id::freeRate, "Speed of the curve in passes per second.", id::rate);
    knob (id::feel, "Straight, dotted or triplet. Only works with SYNC up.");
    knob (id::length, "Stretches the curve over up to eight times the RATE.");
    knob (id::phase, "Starts the curve at a later point, so it shifts against the beat. 0 is on the beat.");
    toggle (id::trigger, 0, "Up: the curve stays locked to the song. Down: every loud hit starts it over, THRESH sets how loud.");
    knob (id::threshold, "How loud a hit must be to start the curve. Only works with RETRIGGER down.");
    knob (id::every, "Bends only every 2nd, 4th or 8th pass, good for fills. In between the pitch stays put.");
    toggle (id::loop, 1, "Up: the curve repeats. Down: it runs once and stays at its last pitch.");
    knob (id::attack, "How slowly the pitch leaves the original note. 0 jumps at once."); knob (id::release, "How slowly the pitch comes back to the original note. 0 jumps back at once."); knob (id::smoothing, "Rounds off corners, so jumps become glides. 0 is off.");

    knob (id::stereoOffset, "The right side follows the curve later, for a wide swirl. 0 keeps both sides together."); knob (id::stereoSpread, "Detunes left against right for width. 0 is off.");
    knob (id::lfoDepth, "Adds a vibrato on top of the curve. It grows with RANGE. 0 is off."); knob (id::lfoShape, "Shape of the vibrato: sine, triangle and saw glide, square jumps, S&H rolls random steps.");
    toggle (id::lfoSync, 1, "Up: the vibrato follows the song tempo. Down: free speed in hertz."); knob (id::lfoRate, "Speed of the vibrato."); knob (id::lfoNote, "Length of one vibrato swing, in time with the song.", id::lfoRate);
    knob (id::formant, "Makes the voice smaller or bigger without changing the note. In the middle nothing changes.");
    toggle (id::formantLink, 1, "Up: high notes sound smaller, like a sampler. Down: the voice keeps its size while the pitch moves.");
    toggle (id::character, 0, "Up, CLEAN: only the pitch moves. Down, TAPE: the speed moves too and catches up when the curve starts over.");
    knob (id::quality, "LOW LATENCY for playing live, BALANCED for most things, HIGH QUALITY for chords, full mixes and clean DRIVE.");
    knob (id::drive, "Warm tube distortion on the bent signal. The volume stays about the same. 0 is off.");
    knob (id::mix, "Left only the original, right only the bent signal. In between you hear both, like a second voice."); knob (id::gain, "Volume at the very end.");
    content.addAndMakeVisible (leds);
    // Leuchtboegen, Reihenfolge wie ModTarget. Pitch hat keinen eigenen Regler, dort zeigt es das Display.
    for (auto* pid : { id::depth, id::smoothing, id::mutate, id::drift, id::phase, id::stereoSpread, id::formant, id::drive, id::mix, id::gain, id::rate,
        id::fine, id::motion, id::humanize, id::stepChance, id::attack, id::release, id::length, id::threshold, id::stereoOffset, id::lfoDepth, id::lfoRate }) content.addChildComponent (arcs.add (new hw::Arc (pid)));
    normalSize.round = false; smaller.onClick = [this] { stepScale (-1); }; larger.onClick = [this] { stepScale (1); }; normalSize.onClick = [this] { stepScale (0); }; mod.onClick = [this] { setDrawerOpen (! proc.shakeOpen); };
    for (auto* b : { &smaller, &normalSize, &larger, &mod }) content.addAndMakeVisible (b);
    for (int i = 0; i < 3; ++i) { content.addAndMakeVisible (looks[i]); looks[i].onClick = [this, i] { if (proc.look != i + 1) { proc.chooseLook (i + 1); setLook (proc.look); } }; }
    content.addAndMakeVisible (badge);
    content.addChildComponent (drawer); drawer.setTopLeftPosition (baseW + layout::shakeGap, 0);
    proc.readShake (shakeNow); setLook (proc.look);

    // Display mit Menuezeile und Kurve
    display.setBounds (hw::rect (layout::screen).toNearestInt()); content.addAndMakeVisible (display);
    curve.setBounds (0, 32, display.getWidth(), display.getHeight() - 32); display.addAndMakeVisible (curve);
    lcd ("<", 6, 18, "Previous preset", "arrow").onClick = [this] { stepPreset (-1); };
    presetName = &lcd ("", 26, 134, "Choose a preset", "value"); presetName->onClick = [this] { showPresetMenu(); };
    lcd (">", 162, 18, "Next preset", "arrow").onClick = [this] { stepPreset (1); };
    lcd ("SAVE", 188, 42, "Save as your own preset").onClick = [this] { askPresetName(); };
    static const char* toolNames[] = { "POINT", "DRAW", "STEPS" }; static const char* toolTips[] = { "Place and drag points, bend lines", "Draw the curve freehand", "Paint steps on the grid" };
    for (int i = 0; i < 3; ++i) { auto& b = lcd (toolNames[i], 256 + i * 54, 50, toolTips[i]); tools[i] = &b; b.setRadioGroupId (77); b.setClickingTogglesState (true); b.onClick = [this, i] { if (tools[i]->getToggleState()) curve.setTool ((CurveEditor::Tool) i); }; }
    tools[0]->setToggleState (true, dontSendNotification);
    grid = &lcd ("GRID 16", 424, 66, "Grid lines per cycle", "value"); grid->onClick = [this] { showGridMenu(); };
    static const char* shapeTips[] = { "New curve: a smooth wave up and down", "New curve: straight up and down", "New curve: starts high, falls, then jumps back", "New curve: jumps between high and low", "New curve: random points, different each time", "New curve: random steps, different each time" };
    static const char* shapes[] = { "SINE", "TRI", "SAW", "SQUARE", "RANDOM", "STEP" }; int x = 560;
    for (int i = 0; i < 6; ++i) { const int w = (int) std::strlen (shapes[i]) * 8 + 10; lcd (shapes[i], x, w, shapeTips[i]).onClick = [this, i] { proc.setCurve (makeShape ((Shape) i, i >= 4 ? (uint32_t) Random::getSystemRandom().nextInt (100000) : 1), true); }; x += w + 6; }
    undo = &lcd ("UNDO", 1020, 42, "Undo the last curve change"); redo = &lcd ("REDO", 1068, 42, "Redo the curve change"); undo->onClick = [this] { proc.undo(); }; redo->onClick = [this] { proc.redo(); };
    content.addAndMakeVisible (scan); scan.setBounds (0, 0, baseW, baseH);
    content.addChildComponent (overlay); overlay.setBounds (0, 0, widthFor (true), baseH);
    drawer.screen.onMapping = [this] { if (const int m = drawer.screen.mapping(); m >= 0) overlay.begin (m); else overlay.setVisible (false); };
    overlay.onDone = [this] { drawer.screen.setMapping (-1); };

    for (auto* pid : watched) proc.state.addParameterListener (pid, this);
    proc.addChangeListener (this);
    handleAsyncUpdate(); changeListenerCallback (nullptr);
    startTimerHz (30);

    setResizable (true, true);
    setScale (fittingScale ((float) proc.editorSize.x / baseW, proc.shakeOpen));
    updates.attach (content, badge, display.getBounds(), look.getTypefaceForFont (CopycowLook::font (19)), "pitch-fork", "PITCH-FORK", JucePlugin_VersionString);
}

PitchForkEditor::~PitchForkEditor()
{
    stopTimer(); cancelPendingUpdate();
    for (auto* pid : watched) proc.state.removeParameterListener (pid, this);
    proc.removeChangeListener (this);
    nameWindow.reset();
    tooltips.setLookAndFeel (nullptr); setLookAndFeel (nullptr);
}

float PitchForkEditor::fittingScale (float wanted, bool open) const
{
    if (const auto* d = Desktop::getInstance().getDisplays().getPrimaryDisplay())
        if (const auto room = d->userArea.toFloat().withTrimmedBottom (60).withTrimmedRight (20); room.getHeight() > 300 && room.getWidth() > 300)
            if (const float most = jmin (room.getWidth() / (float) widthFor (open), room.getHeight() / (float) baseH); wanted > most) return jmax (.4f, std::floor (most * 40) / 40);
    return wanted;
}

void PitchForkEditor::setScale (float s)
{
    const int w = widthFor (proc.shakeOpen); s = jlimit (.4f, 1.5f, s);
    drawer.setVisible (proc.shakeOpen); mod.lever = proc.shakeOpen ? "modRight" : "modLeft"; mod.repaint();
    // Erst die Grenzen, dann die Groesse: sonst zieht das alte Seitenverhaeltnis das Fenster zurueck
    getConstrainer()->setFixedAspectRatio ((double) w / baseH);
    getConstrainer()->setSizeLimits (w * 2 / 5, baseH * 2 / 5, w * 3 / 2, baseH * 3 / 2);
    setSize (roundToInt (s * (float) w), roundToInt (s * (float) baseH));
    resized(); // auch wenn die Groesse zufaellig gleich blieb
}

void PitchForkEditor::setLook (int n) { panel.setLook (n); drawer.panel.setLook (n); shownLook = n; }

void PitchForkEditor::setDrawerOpen (bool open)
{
    const float s = scaleNow(); float wanted = s;
    if (open) { wanted = fittingScale (s, true); closedScale = wanted < s ? s : 0; autoScale = wanted; }           // passt nicht auf den Bildschirm: verkleinern
    else if (closedScale > 0 && std::abs (s - autoScale) < .01f) wanted = closedScale;                             // und beim Schliessen zurueck
    drawer.screen.setMapping (-1); proc.shakeOpen = open; setScale (wanted);
}

void PitchForkEditor::stepScale (int d)
{
    static constexpr int steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 }; const int c = roundToInt (100.0f * scaleNow() * (float) baseW / (float) fullW); int n = d == 0 ? 90 : c;
    if (d > 0) { for (int v : steps) if (v > c + 1) { n = v; break; } } else if (d < 0) for (int i = 8; i >= 0; --i) if (steps[i] < c - 1) { n = steps[i]; break; }
    closedScale = 0; setScale ((float) n / 100.0f * (float) fullW / (float) baseW);
}

void PitchForkEditor::resized()
{
    proc.editorSize = { roundToInt (scaleNow() * (float) baseW), getHeight() };   // ohne Schublade, damit alte und neue Projekte gleich gross aufgehen
    content.setBounds (0, 0, widthFor (proc.shakeOpen), baseH);
    content.setTransform (AffineTransform::scale (scaleNow()));
}

void PitchForkEditor::changeListenerCallback (ChangeBroadcaster*)
{
    if (shownLook != proc.look) setLook (proc.look);
    presetName->setButtonText (proc.getPresetName().toUpperCase()); undo->setEnabled (proc.canUndo()); redo->setEnabled (proc.canRedo());
}

void PitchForkEditor::handleAsyncUpdate()
{
    const bool s = raw (id::sync) > .5f, ls = raw (id::lfoSync) > .5f, audio = raw (id::trigger) > .5f;
    // Ein Regler, zwei Parameter: der Sync-Schalter entscheidet, welcher gerade obenauf liegt
    auto show = [this] (const char* pid, bool v) { for (auto* k : knobs) if (k->getComponentID() == pid) { k->setVisible (v); values[valueIndex (pid)]->setVisible (v); } };
    show (id::rate, s); show (id::freeRate, ! s); show (id::lfoNote, ls); show (id::lfoRate, ! ls);
    for (auto* k : knobs) if (k->getComponentID() == id::threshold) { k->setEnabled (audio); values[valueIndex (id::threshold)]->setEnabled (audio); }
    for (auto* k : knobs) if (k->getComponentID() == id::feel) { k->setEnabled (s); values[valueIndex (id::feel)]->setEnabled (s); } // punktiert/triolisch gibt es nur im Takt
    display.setAlpha (raw (id::bypass) > .5f ? .35f : 1.0f);
}

void PitchForkEditor::updateLights()
{
    const bool bypassed = raw (id::bypass) > .5f;
    on.setLight (bypassed ? 0.0f : 1.0f, .5f); freeze.setLight (raw (id::freeze) > .5f ? 1.0f : 0.0f, .5f);
    randomize.setLight (flash, .8f); flash = flash < .05f ? 0.0f : flash * .75f;
    // LEDs: wie weit die Tonhoehe gerade verschoben ist, bezogen auf Range, gewichtet mit Dry/Wet
    const float st = jmax (std::abs (proc.core.uiSemiL.load()), std::abs (proc.core.uiSemiR.load()));
    leds.setLevel (bypassed ? 0.0f : st / jmax (1.0f, std::abs (raw (id::range))) * raw (id::mix) * .01f);

    milkshake::Settings next; proc.readShake (next); const bool changed = differs (next, shakeNow); shakeNow = next;
    if (proc.shakeOpen) drawer.tick (shakeNow, changed, bypassed);
    const auto params = proc.currentParams();
    for (int t = tDepth; t < kOwnTargets; ++t)
    {
        bool moved = false; for (auto& m : params.shake.slot) moved = moved || std::abs (milkshake::amount (m, t)) >= .004f;
        auto* a = arcs[t - tDepth]; if (! moved || bypassed) { a->set (false, 0, 0); continue; }
        a->set (true, PitchForkCore::normalised ((ModTarget) t, params), proc.core.uiTarget[t].load (std::memory_order_relaxed));
    }
}

void PitchForkEditor::showGridMenu()
{
    PopupMenu m; for (int g : { 4, 6, 8, 12, 16, 24, 32 }) m.addItem ("Grid " + String (g), true, g == gridSize, [this, g] { gridSize = g; grid->setButtonText ("GRID " + String (g)); curve.setGrid (g); });
    m.setLookAndFeel (&look); m.showMenuAsync (PopupMenu::Options().withTargetComponent (grid));
}

//==============================================================================
void PitchForkEditor::showPresetMenu()
{
    PopupMenu m; const auto current = proc.getPresetName(); const auto& f = factoryPresets();
    m.addSectionHeader ("Factory");
    PopupMenu sub; String category; bool inside = false;
    auto close = [&] { if (category.isNotEmpty()) m.addSubMenu (category, sub, true, nullptr, inside); sub.clear(); inside = false; };
    for (const int i : factoryPresetOrder())
    {
        const auto& x = f[(size_t) i]; if (x.category != category) { close(); category = x.category; }
        const bool here = current == x.name; inside = inside || here; sub.addItem (x.name, true, here, [this, i] { proc.loadFactoryPreset (i); });
    }
    close();
    const auto files = PitchForkProcessor::userPresets();
    if (! files.isEmpty()) { m.addColumnBreak(); m.addSectionHeader ("Yours"); for (auto& file : files) m.addItem (file.getFileNameWithoutExtension(), true, current == file.getFileNameWithoutExtension(), [this, file] { proc.loadUserPreset (file); }); }
    m.addSeparator(); m.addItem ("Show preset folder", [] { userPresetFolder().createDirectory(); userPresetFolder().revealToUser(); });
    m.setLookAndFeel (&look);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetName));
}

void PitchForkEditor::stepPreset (int d)
{
    const auto& f = factoryPresets(); const auto& order = factoryPresetOrder(); const auto files = PitchForkProcessor::userPresets(); const int nf = (int) f.size(), n = nf + files.size(); int at = 0;
    const auto name = proc.getPresetName(); at = d > 0 ? -1 : 0; // unbekannter Name (Preset gibt es nicht mehr): vorn anfangen
    for (int i = 0; i < nf; ++i) if (name == f[(size_t) order[(size_t) i]].name) at = i;
    for (int i = 0; i < files.size(); ++i) if (name == files[i].getFileNameWithoutExtension()) at = nf + i;
    at = (at + d + n) % n;
    if (at < nf) proc.loadFactoryPreset (order[(size_t) at]); else proc.loadUserPreset (files[at - nf]);
}

void PitchForkEditor::askPresetName()
{
    nameWindow = std::make_unique<AlertWindow> ("Save preset", "Saves the curve and all settings except Quality and Gain.", MessageBoxIconType::NoIcon, this);
    nameWindow->setLookAndFeel (&look);
    nameWindow->addTextEditor ("name", proc.getPresetName());
    nameWindow->addButton ("Save", 1, KeyPress (KeyPress::returnKey)); nameWindow->addButton ("Cancel", 0, KeyPress (KeyPress::escapeKey));
    nameWindow->enterModalState (true, ModalCallbackFunction::create ([safe = SafePointer<PitchForkEditor> (this)] (int r)
    {
        if (safe == nullptr || safe->nameWindow == nullptr) return;
        const auto name = safe->nameWindow->getTextEditorContents ("name");
        safe->nameWindow->setVisible (false);
        if (r == 1 && ! safe->proc.saveUserPreset (name)) AlertWindow::showMessageBoxAsync (MessageBoxIconType::WarningIcon, "Preset not saved", "Enter a name and check that the preset folder is writable.");
        MessageManager::callAsync ([safe] { if (safe != nullptr) safe->nameWindow.reset(); });
    }), false);
}
