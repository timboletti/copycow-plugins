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
        if (x.shape != y.shape || x.sync != y.sync || x.rate != y.rate || x.depth != y.depth || x.target != y.target || ! std::equal (std::begin (x.extra), std::end (x.extra), std::begin (y.extra))) return true;
    }
    return false;
}

static const char* watched[] = { id::sync, id::trigger, id::lfoSync, id::bypass };

PitchForkEditor::PitchForkEditor (PitchForkProcessor& p)
    : AudioProcessorEditor (p), proc (p), panel ({ { { BinaryData::geraet_metall_jpg, BinaryData::geraet_metall_jpgSize }, { BinaryData::geraet_holz_jpg, BinaryData::geraet_holz_jpgSize }, { BinaryData::geraet_fell_jpg, BinaryData::geraet_fell_jpgSize } } }), curve (p),
      randomize ("randomize", "Creates a new curve on the grid. Leaves all other settings alone. Undo brings the old one back."),
      freeze (id::freeze, "Holds the curve at its current position."),
      on (id::bypass, "Lit: the effect is on. Off passes the original signal, still in time."),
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

    knob (id::range, "How far the curve reaches, in semitones. Negative values turn it upside down. Use Depth for smaller movements.");
    knob (id::fine, "Constant fine tuning in cents, added after Scale Snap.");
    knob (id::depth, "Strength of the curve. Negative values turn it upside down.");
    knob (id::motion, "Scales all movement at once: curve, LFO, humanize and drift.");
    knob (id::scale, "Snaps the pitch shift to musical intervals. Smooth or Attack turn the jumps into glides.");
    knob (id::mutate, "Gradually bends timing, intensity, steps and direction of the curve. Seed picks the variation.");
    knob (id::randomAmount, "How far Randomize moves away from the current curve.");
    knob (id::humanize, "Small timing and depth differences from cycle to cycle.");
    knob (id::drift, "Slow, uneven pitch wander like a tired tape machine.");
    knob (id::stepChance, "Chance that an eighth of the cycle jumps to a random pitch.");
    knob (id::seed, "Number behind Randomize, Mutate and Humanize. The same seed gives the same result.");
    toggle (id::seedLock, 1, "Randomize keeps the current seed, so the result can be repeated.");

    toggle (id::sync, 1, "Up: the curve follows the host tempo. Down: free rate in Hz.");
    knob (id::rate, "Length of one curve cycle."); knob (id::freeRate, "Free curve rate.", id::rate);
    knob (id::feel, "Straight, dotted or triplet timing.");
    knob (id::length, "Stretches the curve over several rate units.");
    knob (id::phase, "Shifts the curve against the beat.");
    toggle (id::trigger, 0, "Host: locked to the song position. Audio: every hit restarts the curve.");
    knob (id::threshold, "Input level that starts the curve when Retrigger is set to Audio.");
    knob (id::every, "Plays the curve only in every 2nd, 4th or 8th cycle. The original passes in between.");
    toggle (id::loop, 1, "Down: the curve runs once and holds its last value.");
    knob (id::attack, "Slows movement away from zero pitch."); knob (id::release, "Slows the return to zero pitch."); knob (id::smoothing, "Rounds off all corners and steps.");

    knob (id::stereoOffset, "The right channel follows the curve later."); knob (id::stereoSpread, "Detunes left against right.");
    knob (id::lfoDepth, "Adds an LFO on top of the curve, relative to Range."); knob (id::lfoShape, "LFO waveform.");
    toggle (id::lfoSync, 1, "LFO follows the host tempo."); knob (id::lfoRate, "LFO speed."); knob (id::lfoNote, "LFO cycle length.", id::lfoRate);
    knob (id::formant, "Moves the vocal character up or down without changing the note.");
    toggle (id::formantLink, 1, "Up: formants move with the pitch, like a sampler. Down: the voice keeps its character while the pitch moves.");
    toggle (id::character, 0, "Clean: pitch moves, timing stays in place. Tape: pitch and speed move together, the tape catches up at every cycle start.");
    knob (id::quality, "Low Latency: about 12 ms, for playing live. Balanced: about 26 ms. High Quality: about 243 ms, best for chords and full mixes, with 4x oversampled Drive. The host compensates the delay.");
    knob (id::drive, "Tube style saturation on the pitched signal. Loudness stays roughly the same.");
    knob (id::mix, "Balance of original and pitched signal. Both are time-aligned."); knob (id::gain, "Output level.");
    content.addAndMakeVisible (leds);
    // Leuchtboegen, Reihenfolge wie ModTarget. Pitch hat keinen eigenen Regler, dort zeigt es das Display.
    for (auto* pid : { id::depth, id::smoothing, id::mutate, id::drift, id::phase, id::stereoSpread, id::formant, id::drive, id::mix, id::gain, id::rate }) content.addChildComponent (arcs.add (new hw::Arc (pid)));
    normalSize.round = false; smaller.onClick = [this] { stepScale (-1); }; larger.onClick = [this] { stepScale (1); }; normalSize.onClick = [this] { stepScale (0); }; mod.onClick = [this] { setDrawerOpen (! proc.shakeOpen); };
    for (auto* b : { &smaller, &normalSize, &larger, &mod }) content.addAndMakeVisible (b);
    for (int i = 0; i < 3; ++i) { content.addAndMakeVisible (looks[i]); looks[i].onClick = [this, i] { if (proc.look != i + 1) { proc.chooseLook (i + 1); setLook (proc.look); } }; }
    content.addAndMakeVisible (badge);
    content.addChildComponent (drawer); drawer.setTopLeftPosition (0, baseH + 8);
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
    static const char* shapes[] = { "SINE", "TRI", "SAW", "SQUARE", "RANDOM", "STEP" }; int x = 560;
    for (int i = 0; i < 6; ++i) { const int w = (int) std::strlen (shapes[i]) * 8 + 10; lcd (shapes[i], x, w, "Replace the curve with this shape").onClick = [this, i] { proc.setCurve (makeShape ((Shape) i, i >= 4 ? (uint32_t) Random::getSystemRandom().nextInt (100000) : 1), true); }; x += w + 6; }
    undo = &lcd ("UNDO", 1020, 42, "Undo the last curve change"); redo = &lcd ("REDO", 1068, 42, "Redo the curve change"); undo->onClick = [this] { proc.undo(); }; redo->onClick = [this] { proc.redo(); };
    content.addAndMakeVisible (scan); scan.setBounds (0, 0, baseW, baseH);
    content.addChildComponent (overlay); overlay.setBounds (0, 0, baseW, heightFor (true));
    drawer.screen.onMapping = [this] { if (const int m = drawer.screen.mapping(); m >= 0) overlay.begin (m); else overlay.setVisible (false); };
    overlay.onDone = [this] { drawer.screen.setMapping (-1); };

    for (auto* pid : watched) proc.state.addParameterListener (pid, this);
    proc.addChangeListener (this);
    handleAsyncUpdate(); changeListenerCallback (nullptr);
    startTimerHz (30);

    setResizable (true, true);
    setScale (fittingScale ((float) proc.editorSize.x / baseW, proc.shakeOpen));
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
        if (const float room = (float) d->userArea.getHeight() - 60; room > 300 && wanted * (float) heightFor (open) > room) return jmax (.4f, std::floor (room / (float) heightFor (open) * 20) / 20);
    return wanted;
}

void PitchForkEditor::setScale (float s)
{
    const int h = heightFor (proc.shakeOpen); s = jlimit (.4f, 1.5f, s);
    drawer.setVisible (proc.shakeOpen); mod.lever = proc.shakeOpen ? "modDown" : "modUp"; mod.repaint();
    // Erst die Grenzen, dann die Groesse: sonst zieht das alte Seitenverhaeltnis das Fenster zurueck
    getConstrainer()->setFixedAspectRatio ((double) baseW / h);
    getConstrainer()->setSizeLimits (fullW / 2, h * fullW / (2 * baseW), baseW * 3 / 2, h * 3 / 2);
    setSize (roundToInt (s * (float) baseW), roundToInt (s * (float) h));
    resized(); // auch wenn die Groesse zufaellig gleich blieb
    updates.attach (content, badge, display.getBounds(), look.getTypefaceForFont (CopycowLook::font (19)), "pitch-fork", "PITCH-FORK", JucePlugin_VersionString);
}

void PitchForkEditor::setLook (int n) { panel.setLook (n); drawer.panel.setLook (n); shownLook = n; }

void PitchForkEditor::setDrawerOpen (bool open)
{
    const float s = (float) getWidth() / (float) baseW; float wanted = s;
    if (open) { wanted = fittingScale (s, true); closedScale = wanted < s ? s : 0; autoScale = wanted; }           // passt nicht auf den Bildschirm: verkleinern
    else if (closedScale > 0 && std::abs (s - autoScale) < .01f) wanted = closedScale;                             // und beim Schliessen zurueck
    drawer.screen.setMapping (-1); proc.shakeOpen = open; setScale (wanted);
}

void PitchForkEditor::stepScale (int d)
{
    static constexpr int steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 }; const int c = roundToInt (100.0f * (float) getWidth() / (float) fullW); int n = d == 0 ? 90 : c;
    if (d > 0) { for (int v : steps) if (v > c + 1) { n = v; break; } } else if (d < 0) for (int i = 8; i >= 0; --i) if (steps[i] < c - 1) { n = steps[i]; break; }
    closedScale = 0; setScale ((float) n / 100.0f * (float) fullW / (float) baseW);
}

void PitchForkEditor::resized()
{
    proc.editorSize = { getWidth(), getHeight() };
    content.setBounds (0, 0, baseW, heightFor (proc.shakeOpen));
    content.setTransform (AffineTransform::scale ((float) getWidth() / (float) baseW));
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
