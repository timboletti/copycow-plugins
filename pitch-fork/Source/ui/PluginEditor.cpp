#include "PluginEditor.h"
#include "BinaryData.h"
using namespace juce;
using namespace pitchfork;

//==============================================================================
hw::Knob& PitchForkEditor::knob (const char* pid, const String& name, const String& tip, const char* lid)
{
    auto* k = knobs.add (new hw::Knob (proc.state, pid, lid == nullptr ? pid : lid, tip)); content.addAndMakeVisible (k);
    k->onTouch = [this, k, name] (int s) { touch (*k, name, s); }; k->onType = [this, pid] { if (touched != nullptr) readout.type (*proc.state.getParameter (pid)); };
    return *k;
}
void PitchForkEditor::toggle (const char* pid, float up, const String& tip) { content.addAndMakeVisible (toggles.add (new hw::Toggle (proc.state, pid, up, tip))); }
void PitchForkEditor::touch (hw::Knob& k, const String& name, int s) { if (s > 0) { touched = &k; touchedName = name; boardName = {}; } else if (touched == &k) touched = nullptr; turning = s >= 2; keyed = s == 3 ? 45 : 0; }
void PitchForkEditor::showValue (const String& n, const String& v) { touched = nullptr; boardName = n; boardValue = v; keyed = 45; }
TextButton& PitchForkEditor::key (const String& text, int x, int w, const String& tip, const char* style)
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

static const char* watched[] = { id::sync, id::trigger, id::lfoSync, id::bypass, id::formantLink };

PitchForkEditor::PitchForkEditor (PitchForkProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel ({ { { BinaryData::geraet_metall_jpg, BinaryData::geraet_metall_jpgSize }, { BinaryData::geraet_holz_jpg, BinaryData::geraet_holz_jpgSize }, { BinaryData::geraet_fell_jpg, BinaryData::geraet_fell_jpgSize } } }), curve (p),
      randomize ("randomize", "Rolls a new curve and leaves every knob alone. AMOUNT sets how different it gets, UNDO brings the old one back."),
      on (id::bypass, "Lit: the effect is on. Off lets the original through, still in time."),
      page (p.state), drawer (p), overlay (p)
{
    setLookAndFeel (&look); tooltips.setLookAndFeel (&look);
    addAndMakeVisible (content); content.addAndMakeVisible (panel); panel.setBounds (0, 0, baseW, baseH);

    // Taster zuerst, damit ihr Schein unter den Zeigern liegt
    for (auto* b : { &randomize, &on }) content.addAndMakeVisible (b);
    randomize.setTitle ("Randomize"); on.setTitle ("On");
    randomize.onClick = [this] { proc.randomiseCurve(); flash = 1; curve.shakeFields(); };
    onAtt = std::make_unique<ParameterAttachment> (*proc.state.getParameter (id::bypass), [] (float) {}); on.onClick = [this] { onAtt->setValueAsCompleteGesture (raw (id::bypass) > .5f ? 0.0f : 1.0f); };

    // VOICE
    knob (id::range, "PITCH", "How far the curve bends the pitch, in semitones. Left of the middle it is upside down. 0 is off. Right-click to type.");
    toggle (id::formantLink, 1, "Up: FORMANT turns along with PITCH, high notes sound smaller. Down: the voice keeps its size while the pitch moves.");
    knob (id::formant, "FORMANT", "Makes the voice smaller or bigger without changing the note. In the middle nothing changes.");
    linked = &knob (id::range, "FORMANT + PITCH", "Linked: turns PITCH and FORMANT together and keeps the distance between them. Flip LINK down to set FORMANT on its own.", id::formant); linked->setComponentID ("formantLinked"); linked->setTitle ("Formant, linked");
    // SOUND
    toggle (id::character, 0, "Up, CLEAN: only the pitch moves. Down, TAPE: the speed moves too and catches up when the curve starts over.");
    knob (id::drive, "DRIVE", "Warm tube distortion on the bent signal. The volume stays about the same. 0 is off.");
    // TIME
    knob (id::rate, "RATE", "How long one pass of the curve takes. Shorter is faster."); knob (id::freeRate, "RATE", "Speed of the curve in passes per second.", id::rate);
    toggle (id::sync, 1, "Up: the curve follows the song tempo. Down: it runs freely, in hertz.");
    knob (id::smoothing, "SMOOTH", "Rounds off corners, so jumps become glides. 0 is off.");
    // MOOD
    knob (id::drunk, "DRUNK", "Staggers around the beat, overshoots the note and sometimes misses it. 0 is sober.");
    knob (id::stoned, "STONED", "Slow and dull. The pitch comes late, sags a little and gets stuck now and then. 0 is off.");
    knob (id::spaced, "SPACED OUT", "Parts of the curve jump up an octave and float back down, left and right drift apart. 0 is off.");
    // LUCK, STEREO, OUTPUT
    knob (id::mutate, "MUTATE", "Warps the curve step by step, from slightly off to a different one. SEED picks which. 0 is off.");
    knob (id::stereoOffset, "OFFSET", "The right side follows the curve later, for a wide swirl. 0 keeps both sides together."); knob (id::stereoSpread, "SPREAD", "Detunes left against right for width. 0 is off.");
    knob (id::mix, "DRY WET", "Left only the original, right only the bent signal. In between you hear both, like a second voice."); knob (id::gain, "GAIN", "Volume at the very end.");
    content.addAndMakeVisible (meter);
    // Leuchtboegen um modulierte Regler, auf der MORE-Seite leuchtet der Schieber
    for (auto [t, pid] : { std::pair<int, const char*> (tPitch, id::range), { tSmooth, id::smoothing }, { tMutate, id::mutate }, { tSpread, id::stereoSpread }, { tFormant, id::formant }, { tDrive, id::drive }, { tMix, id::mix }, { tLevel, id::gain },
        { tRate, id::rate }, { tOffset, id::stereoOffset }, { tDrunk, id::drunk }, { tStoned, id::stoned }, { tSpaced, id::spaced } }) { auto* a = arcs.add (new hw::Arc (pid)); content.addChildComponent (a); glow[(size_t) t] = [a] (bool show, float base, float now) { a->set (show, base, now); }; }
    for (auto [t, pid] : { std::pair<int, const char*> (tDepth, id::depth), { tDrift, id::drift }, { tPhase, id::phase }, { tFine, id::fine }, { tMotion, id::motion }, { tHumanize, id::humanize }, { tSteps, id::stepChance }, { tAttack, id::attack }, { tRelease, id::release },
        { tThresh, id::threshold }, { tLfoDepth, id::lfoDepth } }) { auto* b = page.bar (pid); glow[(size_t) t] = [b] (bool show, float, float now) { b->glow (show, now); }; }
    glow[(size_t) tLfoRate] = [this] (bool show, float, float now) { page.bar (id::lfoRate)->glow (show, now); page.bar (id::lfoNote)->glow (show, now); };
    normalSize.round = false; smaller.onClick = [this] { stepScale (-1); }; larger.onClick = [this] { stepScale (1); }; normalSize.onClick = [this] { stepScale (0); }; mod.onClick = [this] { setDrawerOpen (! proc.shakeOpen); };
    for (auto* b : { &smaller, &normalSize, &larger, &mod }) content.addAndMakeVisible (b);
    for (int i = 0; i < 3; ++i) { content.addAndMakeVisible (looks[i]); looks[i].onClick = [this, i] { if (proc.look != i + 1) { proc.chooseLook (i + 1); setLook (proc.look); } }; }
    content.addAndMakeVisible (badge);
    content.addChildComponent (drawer); drawer.setTopLeftPosition (baseW + layout::shakeGap, 0);
    proc.readShake (shakeNow); setLook (proc.look);

    // Display mit Menuezeile und Kurve
    display.setBounds (hw::rect (layout::screen).toNearestInt()); content.addAndMakeVisible (display);
    curve.setBounds (0, 32, display.getWidth(), 255); display.addAndMakeVisible (curve);
    display.addChildComponent (page); page.setBounds (curve.getBounds());
    {   // Leiste unten
        int x = 10; auto chip = [&] (const char* pid, const char* name, int longest, const char* tip) { auto* c = chips.add (new lcd::Chip (proc.state, pid, name, longest, tip)); display.addAndMakeVisible (c); c->setTopLeftPosition (x, 292); x = c->getRight() + 6; return c; };
        chip (id::feel, "FEEL", 8, "Straight, dotted or triplet. Only works with SYNC up.");
        auto* length = chip (id::length, "LENGTH", 2, "Stretches the curve over up to eight times the RATE."); glow[(size_t) tLength] = [length] (bool show, float, float now) { length->glow (show, now); };
        chip (id::loop, "LOOP", 3, "ON: the curve repeats. OFF: it runs once and stays at its last pitch.");
        chip (id::trigger, "RETRIGGER", 5, "HOST: the curve stays locked to the song. AUDIO: every loud hit starts it over, THRESH under MORE sets how loud.");
        chip (id::scale, "SCALE", 10, "The pitch jumps between notes of a scale instead of sliding. SMOOTH turns the jumps into glides.");
        chip (id::freeze, "FREEZE", 0, "Holds the pitch where it is right now until you click again.");
        chip (id::quality, "QUALITY", 12, "LOW LATENCY for playing live, BALANCED for most things, HIGH QUALITY for chords, full mixes and clean DRIVE.");
        display.addAndMakeVisible (more); more.setBounds (940, 292, 74, 24); more.onClick = [this] { setMoreOpen (! page.isVisible()); };
        display.addAndMakeVisible (readout); readout.setBounds (x, 288, 932 - x, 32);
    }
    key ("<", 6, 18, "Previous preset", "arrow").onClick = [this] { stepPreset (-1); }; key (">", 26, 18, "Next preset", "arrow").onClick = [this] { stepPreset (1); };
    presetName = &key ("", 46, 148, "Choose a preset", "value"); presetName->onClick = [this] { showPresetMenu(); };
    key ("SAVE", 200, 42, "Save as your own preset").onClick = [this] { askPresetName(); };
    static const char* toolNames[] = { "POINT", "DRAW", "STEPS" }; static const char* toolTips[] = { "Place and drag points, bend lines", "Draw the curve freehand", "Paint steps on the grid" };
    for (int i = 0; i < 3; ++i) { auto& b = key (toolNames[i], 262 + i * 54, 50, toolTips[i]); tools[i] = &b; b.setRadioGroupId (77); b.setClickingTogglesState (true); b.onClick = [this, i] { if (tools[i]->getToggleState()) curve.setTool ((CurveEditor::Tool) i); }; }
    tools[0]->setToggleState (true, dontSendNotification);
    grid = &key ("GRID 16", 428, 66, "Grid lines per cycle", "value"); grid->onClick = [this] { showGridMenu(); };
    static const char* shapeTips[] = { "New curve: a smooth wave up and down", "New curve: straight up and down", "New curve: starts high, falls, then jumps back", "New curve: jumps between high and low", "New curve: random points, different each time", "New curve: random steps, different each time" };
    static const char* shapes[] = { "SINE", "TRI", "SAW", "SQUARE", "RANDOM", "STEP" }; int x = 520;
    for (int i = 0; i < 6; ++i) { const int w = (int) std::strlen (shapes[i]) * 8 + 10; key (shapes[i], x, w, shapeTips[i]).onClick = [this, i] { proc.setCurve (makeShape ((Shape) i, i >= 4 ? (uint32_t) Random::getSystemRandom().nextInt (100000) : 1), true); }; x += w + 6; }
    for (auto* b : lcdButtons) if (b->getX() > 250) keysForCurve.push_back (b);   // auf der MORE-Seite ohne Aufgabe
    undo = &key ("UNDO", 914, 42, "Undo the last curve change"); redo = &key ("REDO", 968, 42, "Redo the curve change"); undo->onClick = [this] { proc.undo(); }; redo->onClick = [this] { proc.redo(); };
    content.addAndMakeVisible (scan); scan.setBounds (0, 0, baseW, baseH);
    content.addChildComponent (overlay); overlay.setBounds (0, 0, widthFor (true), baseH);
    drawer.screen.onMapping = [this] { if (const int m = drawer.screen.mapping(); m >= 0) { refreshFields(); overlay.begin (m); } else overlay.setVisible (false); };
    overlay.onDone = [this] { drawer.screen.setMapping (-1); }; drawer.screen.onCleared = [this] { overlay.repaint(); };

    for (auto* pid : watched) proc.state.addParameterListener (pid, this);
    proc.addChangeListener (this);
    handleAsyncUpdate(); changeListenerCallback (nullptr);
    startTimerHz (30);

    setResizable (true, true);
    setScale (fittingScale ((float) proc.editorSize.x / baseW, proc.shakeOpen));
    updates.attach (content, badge, display.getBounds(), look.getTypefaceForFont (CopycowLook::font (19)), "pitch-fork", "PITCH-FORK", JucePlugin_VersionString);
    hood.attach (content, badge, look.getTypefaceForFont (CopycowLook::font (19)), "PITCH-FORK", JucePlugin_VersionString, proc.hood, [this] (const String& n, const String& v) { showValue (n, v); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); });
    updates.useHood (hood); arrows.attach (*this);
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

void PitchForkEditor::setMoreOpen (bool open)
{
    page.setVisible (open); more.set (open, more.dot); refreshFields();
    for (auto* b : keysForCurve) b->setVisible (! open);
}

void PitchForkEditor::refreshFields()
{
    std::vector<MapOverlay::Field> f; auto area = [this] (const Component* c) { return content.getLocalArea (c, c->getLocalBounds()).toFloat(); };
    for (auto* c : chips) if (c->getComponentID() == id::length) f.push_back ({ tLength, area (c) });
    if (page.isVisible()) for (auto [t, pid] : { std::pair<int, const char*> (tDepth, id::depth), { tFine, id::fine }, { tAttack, id::attack }, { tRelease, id::release }, { tPhase, id::phase }, { tThresh, id::threshold }, { tSteps, id::stepChance },
        { tLfoDepth, id::lfoDepth }, { tLfoRate, id::lfoRate }, { tHumanize, id::humanize }, { tDrift, id::drift }, { tMotion, id::motion } }) f.push_back ({ t, area (page.bar (pid)) });
    overlay.setFields (std::move (f), page.isVisible(), area (&more));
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
    // Ein Platz, zwei Parameter: der Schalter daneben entscheidet, welcher Regler gerade obenauf liegt
    const bool s = raw (id::sync) > .5f, tied = raw (id::formantLink) > .5f; auto show = [this] (const char* pid, bool v) { for (auto* k : knobs) if (k->getComponentID() == pid) k->setVisible (v); };
    show (id::rate, s); show (id::freeRate, ! s); show (id::formant, ! tied); linked->setVisible (tied);
    for (auto* c : chips) if (c->getComponentID() == id::feel) { c->setEnabled (s); c->setAlpha (s ? 1.0f : .4f); } // punktiert/triolisch gibt es nur im Takt
    page.update(); display.setAlpha (raw (id::bypass) > .5f ? .35f : 1.0f);
}

void PitchForkEditor::updateLights()
{
    const bool bypassed = raw (id::bypass) > .5f, tied = raw (id::formantLink) > .5f;
    if (tied != linked->isVisible()) handleAsyncUpdate();
    on.setLight (bypassed ? 0.0f : 1.0f, .5f); randomize.setLight (flash, .8f); flash = flash < .05f ? 0.0f : flash * .75f;
    meter.tick (proc.meterIn.exchange (0), proc.meterOut.exchange (0)); more.set (page.isVisible(), page.busy());
    // Bei LINK steht FORMANT auf PITCH plus dem eigenen Abstand
    const float gap = proc.state.getParameter (id::formant)->getValue() - .5f; linked->setExtra (gap);
    if (keyed > 0 && --keyed == 0) { boardName = {}; turning = false; if (touched != nullptr && ! touched->isMouseOver()) touched = nullptr; }
    if (touched != nullptr && ! touched->isVisible()) touched = nullptr;
    if (boardName.isNotEmpty()) readout.show (boardName, boardValue, true);
    else if (touched == nullptr) readout.show ({}, {}, false);
    else if (touched == linked) { const float st = raw (id::range) + raw (id::formant); readout.show ("FORMANT", (st > 0 ? "+" : "") + String (st, std::abs (st - std::round (st)) < .05f ? 0 : 1) + " st", turning); }
    else readout.show (touchedName, lcd::shown (*proc.state.getParameter (touched->getComponentID())), turning);

    milkshake::Settings next; proc.readShake (next); const bool changed = differs (next, shakeNow); shakeNow = next;
    if (proc.shakeOpen) drawer.tick (shakeNow, changed, bypassed);
    const auto params = proc.currentParams(); const float turn = proc.state.getParameter (id::range)->getValue();
    for (int t = 0; t < kOwnTargets; ++t)
    {
        bool moved = false; for (auto& m : params.shake.slot) moved = moved || std::abs (milkshake::amount (m, t)) >= .004f;
        auto& show = glow[(size_t) t]; if (! moved || bypassed) { show (false, 0, 0); continue; }
        float base = PitchForkCore::normalised ((ModTarget) t, params), now = proc.core.uiTarget[t].load (std::memory_order_relaxed);
        if (t == tPitch) { base = turn; now = jlimit (0.0f, 1.0f, turn + proc.core.uiShake.load (std::memory_order_relaxed) / 96); }
        else if (t == tFormant && tied) { now = jlimit (0.0f, 1.0f, now + turn - .5f); base = jlimit (0.0f, 1.0f, base + turn - .5f); }
        show (true, base, now);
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
