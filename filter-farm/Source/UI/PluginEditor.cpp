#include "PluginEditor.h"

FilterFarmEditor::FilterFarmEditor (FilterFarmProcessor& p) : AudioProcessorEditor (p), proc (p), drawer (p), grid (p)
{
    setLookAndFeel (&look);
    addAndMakeVisible (content);
    for (auto* c : std::initializer_list<juce::Component*> { &metal, &wood, &fur, &screen, &mini })
        content.addAndMakeVisible (c);

    for (auto* c : std::initializer_list<juce::Component*> {
            &prev, &presetBox, &next, &save, &open, &undo, &redo, &toA, &toB, &quality,
            &stepLength, &direction, &startFrom, &transition, &restMode, &character, &grid,
            &editA, &editB, &copyAB, &swapAB, &rndStyle, &seedBox, &seedLock, &followBox })
        content.addAndMakeVisible (c);
    content.addChildComponent (browser);
    content.addAndMakeVisible (glass);
    for (auto* c : std::initializer_list<juce::Component*> { &stepBack, &stepOn, &stepType, &stepMute, &miniGlass }) content.addAndMakeVisible (c);
    content.addChildComponent (valueEntry);

    // ---- controls on the plate: position, size and label. Must match Design/layout.json.
    const auto put = [this] (juce::Component& c, float x, float y, float r, float labelY, float labelSize, float labelWidth)
    {
        content.addAndMakeVisible (c);
        juce::String text;
        if (auto* k = dynamic_cast<Knob*> (&c))        { k->place (x, y, r); knobs.push_back (k); k->onTypeValue = [this] (Knob& n) { typeValue (n); }; text = k->printed; }
        if (auto* b = dynamic_cast<PushButton*> (&c))  { b->place (x, y, r); pushButtons.push_back (b); text = b->printed; }
        if (auto* l = dynamic_cast<LeverSwitch*> (&c)) { l->place (x, y); levers.push_back (l); text = l->printed; if (l->printedAbove.isNotEmpty()) prints.push_back ({ l->printedAbove, x, 2 * y - labelY - 1, labelSize, labelWidth }); }
        if (&c != &freeRate) prints.push_back ({ text, x, labelY, labelSize, labelWidth });      // shares its place with stepRate
    };
    const auto clock = [] (int i) { return 72.0f + 91.0f * (float) i; };

    put (rndGo, 88, 577, 36, 634, 20, 110);  put (rndAmount, 182, 577, 34, 634, 19, 80);  put (skipMuted, 269, 577, 27, 634, 18, 92);
    { float x = 391; for (auto* k : { &cutOff, &resOff, &drvOff, &morph }) { put (*k, x, 571, 47, 634, 22, 104); x += 105; } }
    { float x = 819; for (auto* k : { &stCut, &stRes, &stDrv, &stProb, &stGate }) { put (*k, x, 581, 34, 634, 16, 86); x += 88; } }

    put (run, clock (0), 760, 27, 804, 17, 60);       put (reset, clock (1), 760, 27, 804, 17, 82);   put (hostSync, clock (2), 760, 0, 804, 16, 84);
    put (freeRate, clock (3), 760, 34, 804, 18, 82);  put (stepRate, clock (3), 760, 34, 804, 18, 82); put (swing, clock (4), 760, 34, 804, 18, 82);
    put (length, clock (5), 760, 27, 804, 17, 82);    put (glide, clock (6), 760, 27, 804, 17, 84);    put (release, clock (7), 760, 27, 804, 17, 82);
    put (input, 820, 760, 27, 804, 17, 82);           put (output, 910, 760, 27, 804, 17, 82);         put (mix, 1000, 760, 34, 804, 18, 82);
    put (safety, 1090, 760, 0, 804, 16, 82);          put (on, 1172, 760, 27, 804, 19, 50);

    content.addAndMakeVisible (levels);
    content.addAndMakeVisible (safetyLamp); safetyLamp.place (1130, 746);

    targetKnobs = { &cutOff, &resOff, &drvOff, &morph, &glide, &release, &mix, &output, &input, &stepRate, &swing, &length };

    // ---- host parameters
    const std::pair<Knob*, const char*> knobIds[] = {
        { &freeRate, "freeRate" }, { &stepRate, "stepLength" }, { &swing, "swing" }, { &length, "length" }, { &glide, "glide" }, { &release, "release" },
        { &morph, "morph" }, { &cutOff, "cutoffOffset" }, { &resOff, "resOffset" }, { &drvOff, "driveOffset" },
        { &input, "input" }, { &output, "output" }, { &mix, "mix" } };
    for (const auto& [k, id] : knobIds) k->attach (p, id);
    stepLength.attach (p, "stepLength"); direction.attach (p, "direction"); startFrom.attach (p, "restart");
    transition.attach (p, "transition"); restMode.attach (p, "rest"); character.attach (p, "character");
    links.push_back (std::make_unique<ButtonLink> (p, "run", run, false));
    links.push_back (std::make_unique<ButtonLink> (p, "skipMuted", skipMuted, false));
    links.push_back (std::make_unique<ButtonLink> (p, "bypass", on, true));
    links.push_back (std::make_unique<ButtonLink> (p, "sync", hostSync, true));
    links.push_back (std::make_unique<ButtonLink> (p, "safety", safety, false));

    // ---- presets, undo, morph shortcuts
    presetBox.setTextWhenNothingSelected ("Choose one");
    presetBox.onOpen = [this] { browser.setVisible (! browser.isVisible()); if (browser.isVisible()) { browser.show (proc.presets.entries(), proc.presets.currentIndex()); browser.grabKeyboardFocus(); } };
    browser.onPick = [this] (int i) { loadPreset (i); };
    const auto stepPreset = [this] (int d)
    {
        const int n = (int) proc.presets.entries().size(), i = proc.presets.currentIndex();
        if (n > 0) loadPreset (i < 0 ? (d > 0 ? 0 : n - 1) : (i + d + n) % n);
    };
    prev.onClick = [stepPreset] { stepPreset (-1); };  prev.setTooltip ("Previous preset.");
    next.onClick = [stepPreset] { stepPreset (1); };   next.setTooltip ("Next preset.");
    save.onClick = [this] { savePreset(); };           save.setTooltip ("Saves the sound as your own preset.");
    open.onClick = [this]
    {
        chooser = std::make_unique<juce::FileChooser> ("Open preset", PresetManager::userFolder(), "*.filterfarm");
        const SafePointer<FilterFarmEditor> safe (this);              // outside the inner function, or Microsoft's compiler takes the wrong `this`
        chooser->launchAsync (juce::FileBrowserComponent::openMode | juce::FileBrowserComponent::canSelectFiles,
            [safe] (const juce::FileChooser& c)
            { if (safe != nullptr && c.getResult().existsAsFile()) safe->proc.presets.loadFile (c.getResult()); });
    };
    open.setTooltip ("Opens a preset file from your disk.");
    undo.onClick = [this] { const auto what = proc.undo(); say ("UNDO", what.isEmpty() ? juce::String ("NOTHING LEFT") : what); };
    redo.onClick = [this] { const auto what = proc.redo(); say ("REDO", what.isEmpty() ? juce::String ("NOTHING LEFT") : what); };
    toA.onClick = [this] { setMorph (0.0f); };    toA.setTooltip ("You hear pattern A only. Turns MORPH all the way left.");
    toB.onClick = [this] { setMorph (100.0f); };  toB.setTooltip ("You hear pattern B only. Turns MORPH all the way right.");
    links.push_back (std::make_unique<ButtonLink> (p, "hq", quality, false));
    quality.onStateChange = [this, was = quality.getToggleState()]() mutable
    { const bool now = quality.getToggleState(); if (now != was) { was = now; say (QualityField::word (now), QualityField::meaning (now)); } };
    reset.onClick = [this] { proc.engine.requestReset(); };

    // ---- selected step
    const auto stepKnob = [this] (Knob& k, float fs::Step::* field, double def)
    {
        k.setRange (field == &fs::Step::gate ? 5.0 : 0.0, 100.0, 0.1);
        k.setDoubleClickReturnValue (true, def);
        k.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (v)) + " %"; };
        k.onDragStart = [this] { };
        k.onDragEnd = [this] { proc.patternChanged(); };
        k.onValueChange = [this, &k, field] { editStep ([&] (fs::Step& s) { s.*field = (float) k.getValue() * 0.01f; }); };
    };
    stepKnob (stCut, &fs::Step::cutoff, 75);
    stepKnob (stRes, &fs::Step::resonance, 25);
    stepKnob (stDrv, &fs::Step::drive, 0);
    stepKnob (stProb, &fs::Step::probability, 100);
    stepKnob (stGate, &fs::Step::gate, 100);
    stCut.textFromValueFunction = [] (double v) { return juce::String (juce::roundToInt (fs::normToHz ((float) v * 0.01f))) + " Hz"; };
    stCut.valueFromTextFunction = [] (const juce::String& t)
    {
        const float f = t.getFloatValue() * (t.containsIgnoreCase ("k") ? 1000.0f : 1.0f);
        return (double) fs::hzToNorm (juce::jmax (20.0f, f)) * 100.0;
    };

    // ---- patterns
    editA.onClick = [this] { proc.editPattern = 0; };
    editB.onClick = [this] { proc.editPattern = 1; };
    editA.setTooltip ("Shows pattern A for editing. MORPH decides what you hear."); editB.setTooltip ("Shows pattern B for editing. MORPH decides what you hear.");
    copyAB.onClick = [this] { const int e = proc.editPattern; proc.patterns.set (1 - e, proc.patterns.get (e)); proc.patternChanged(); };
    copyAB.setTooltip ("Copies the pattern you see over the other one.");
    swapAB.onClick = [this] { const auto a = proc.patterns.get (0), b = proc.patterns.get (1); proc.patterns.set (0, b); proc.patterns.set (1, a); proc.patternChanged(); };
    swapAB.setTooltip ("Swaps patterns A and B.");

    // ---- mini display
    const auto moveStep = [this] (int d) { proc.selectedStep = (proc.selectedStep + d + 16) % 16; };
    stepBack.onClick = [moveStep] { moveStep (-1); };  stepBack.setTooltip ("Previous step.");
    stepOn.onClick = [moveStep] { moveStep (1); };     stepOn.setTooltip ("Next step.");
    for (int t = 0; t < fs::kNumTypes; ++t) stepType.addItem (theme::typeName (t), t + 1);
    stepType.onChange = [this] { editStep ([this] (fs::Step& s) { s.type = juce::jmax (0, stepType.getSelectedId() - 1); }); proc.patternChanged(); };
    stepMute.onClick = [this] { editStep ([] (fs::Step& s) { s.enabled = ! s.enabled; }); proc.patternChanged(); };
    stepMute.setTooltip ("Switches this step on or off.");

    // ---- randomizer
    int id = 1;
    for (const auto* n : fs::kStyleNames) rndStyle.addItem (n, id++);
    rndStyle.onChange = [this] { proc.randomStyle = rndStyle.getSelectedId() - 1; };
    rndStyle.setTooltip ("Which kind of pattern RANDOMIZE grows.");
    rndGo.onClick = [this] { proc.randomizePattern(); };
    rndAmount.setRange (0, 100, 1);
    rndAmount.setTextValueSuffix (" %");
    rndAmount.setDoubleClickReturnValue (true, 100);
    rndAmount.onValueChange = [this] { proc.randomAmount = (float) rndAmount.getValue() * 0.01f; };
    seedBox.setEditable (true);
    seedBox.setTitle ("Seed");
    seedBox.setFont (theme::lcd (FilterFarmLook::textSize));
    seedBox.setBorderSize ({ 0, 40, 0, 0 });   // room for the caption
    seedBox.setTooltip ("Click to type a number. The same number and style always grow the same pattern.");
    seedBox.onTextChange = [this] { proc.seed = juce::jlimit (1, 99999, seedBox.getText().getIntValue()); proc.seedLocked = true; proc.patternChanged(); };
    seedLock.setClickingTogglesState (true);
    seedLock.setTooltip ("Lit: RANDOMIZE keeps this seed and grows the same pattern again.");
    seedLock.onClick = [this] { proc.seedLocked = seedLock.getToggleState(); };

    followBox.setEditable (true);
    followBox.setTitle ("Follow sensitivity");
    followBox.setFont (theme::lcd (FilterFarmLook::textSize));
    followBox.setBorderSize ({ 0, 56, 0, 0 });
    followBox.setTooltip ("How strongly the MILK-SHAKE shape FOLLOW reacts to the input. Click to type a value in dB.");
    followBox.onTextChange = [this]
    {
        auto* q = proc.apvts.getParameter ("envSens");
        q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (juce::jlimit (-12.0f, 36.0f, followBox.getText().getFloatValue()))); q->endChangeGesture();
    };

    valueEntry.setFont (theme::lcd (FilterFarmLook::textSize));
    valueEntry.setBorderSize ({ 0, 2, 0, 0 });
    valueEntry.onEditorHide = [this]
    {
        if (typing != nullptr)
        {
            auto& k = *std::exchange (typing, nullptr);
            if (k.onDragStart) k.onDragStart();
            k.setValue (k.getValueFromText (valueEntry.getText()), juce::sendNotificationSync);
            if (k.onDragEnd) k.onDragEnd();
        }
        valueEntry.setVisible (false);
    };

    // ---- window size and MILKSHAKE
    content.addChildComponent (drawer);
    for (auto* k : drawer.knobs) { knobs.push_back (k); k->onTypeValue = [this] (Knob& n) { typeValue (n); }; }
    for (auto* k : knobs) k->onArrow = [this] (Knob& n) { say (n.name, n.getTextFromValue (n.getValue())); };
    normalSize.setTitle ("Normal size"); normalSize.setTooltip ("Back to the normal window size.");
    for (auto* b : std::initializer_list<juce::Component*> { &smaller, &normalSize, &bigger, &modButton }) content.addAndMakeVisible (b);
    normalSize.setBounds (36, 856, 54, 34); smaller.place (108); bigger.place (140);
    modButton.setBounds (1144, 831, 72, 71 + 13);
    smaller.onClick = [this] { stepSize (-1); }; bigger.onClick = [this] { stepSize (1); }; normalSize.onClick = [this] { stepSize (0); };
    modButton.onClick = [this] { openDrawer (! drawer.isVisible()); };

    for (auto* h : { &metal, &wood, &fur }) housings.add (*h);
    for (int i = 0; i < theme::numLooks; ++i)
    {
        auto& b = lookButtons[(size_t) i];
        content.addAndMakeVisible (b); b.place (623.0f + 32.0f * (float) i);
        b.onClick = [this, i] { proc.setLook (i); updateLook(); proc.patternChanged(); };
    }
    updateLook();
    content.addAndMakeVisible (plaque); plaque.setBounds (970, 26, 230, 66);
    modButton.open = proc.modOpen;

    // ---- MAP: choose a target by clicking its knob
    content.addChildComponent (mapLayer);
    for (int t = 0; t < fs::kNumOwnTargets; ++t) mapLayer.ownKnobs[(size_t) t] = targetKnobs[(size_t) t];
    mapLayer.drawerKnobs = drawer.knobs;
    mapLayer.onEnd = [this] { startMapping (-1); };
    drawer.onMap = [this] (int m) { startMapping (mapLayer.mod == m ? -1 : m); };

    drawer.setVisible (proc.modOpen);
    layout();
    sendLookAndFeelChange();
    timerCallback();
    for (auto* b : pushButtons) b->setLight (b->getToggleState() ? 1.0f : 0.0f);

    setResizable (true, true);
    const float saved = proc.uiScale;
    applySize (saved > 0.0f ? saved : juce::jmin (theme::startScale, largestScale (drawer.isVisible())));
    startTimerHz (30);
    updates.attach (content, plaque, theme::screenArea, theme::lcd (20).getTypefacePtr(), "filter-farm", "FILTER-FARM", JucePlugin_VersionString);
    hood.attach (content, plaque, theme::lcd (20).getTypefacePtr(), "FILTER-FARM", JucePlugin_VersionString, p.hood, [this] (const juce::String& name, const juce::String& value) { say (name, value); proc.patternChanged(); });
    updates.useHood (hood);

    // Keys belong to the DAW, only arrow up and down stay here. So a click on a button must not catch the space bar.
    const std::function<void (juce::Component&)> leaveKeys = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { if (dynamic_cast<juce::Button*> (k) || dynamic_cast<Knob*> (k)) k->setMouseClickGrabsKeyboardFocus (false); else leaveKeys (*k); } };
    leaveKeys (content);
    arrows.attach (*this);
}

FilterFarmEditor::~FilterFarmEditor() { stopTimer(); setLookAndFeel (nullptr); }

void FilterFarmEditor::paint (juce::Graphics& g) { g.fillAll (juce::Colour (0xff0d0d0d)); }

void FilterFarmEditor::resized()
{
    const float scale = (float) getWidth() / (float) deviceWidth();
    content.setTransform (juce::AffineTransform::scale (scale));
    proc.uiScale = scale;
}

/** The largest size, up to 100 %, at which the whole device fits on the screen. */
float FilterFarmEditor::largestScale (bool open)
{
    const auto* d = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay();
    if (d == nullptr) return 1.0f;
    const float w = (float) (theme::width + (open ? Drawer::gap + Drawer::panelWidth : 0));
    return juce::jlimit (0.5f, 1.0f, juce::jmin ((open ? 0.98f : 0.94f) * (float) d->userBounds.getWidth() / w, ((float) d->userBounds.getHeight() - 60.0f) / (float) theme::height));
}

void FilterFarmEditor::applySize (float scale)
{
    scale = juce::jlimit (0.5f, 2.0f, scale);
    const int w = deviceWidth(), h = theme::height;
    content.setSize (w, h);
    getConstrainer()->setFixedAspectRatio ((double) w / h);
    setResizeLimits (w / 2, h / 2, w * 2, h * 2);
    setSize (juce::roundToInt ((float) w * scale), juce::roundToInt ((float) h * scale));
}

void FilterFarmEditor::stepSize (int way)
{
    static constexpr int steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };
    const int now = juce::roundToInt ((float) getWidth() * 100.0f / (float) deviceWidth());
    int size = way == 0 ? juce::roundToInt (theme::startScale * 100.0f) : now;
    if (way > 0) { for (int v : steps) if (v > now + 1) { size = v; break; } }
    if (way < 0) { for (int v : steps) if (v < now - 1) size = v; }
    scaleBeforeOpen = 0.0f;
    applySize ((float) size / 100.0f);
    say ("Size", juce::String (size) + " %");
}

void FilterFarmEditor::startMapping (int m)
{
    if (m >= 0) browser.setVisible (false);
    mapLayer.start (m);
    drawer.showMapping (m);
}

bool FilterFarmEditor::keyPressed (const juce::KeyPress& k)
{
    if (mapLayer.mod < 0 || k != juce::KeyPress::escapeKey) return false;
    startMapping (-1);
    return true;
}

/** The open device is wide: shrink it to fit the screen, and return to the old size when it closes. */
void FilterFarmEditor::openDrawer (bool show)
{
    float scale = (float) getWidth() / (float) deviceWidth();
    if (! show) startMapping (-1);
    drawer.setVisible (show);
    proc.modOpen = show;
    if (show)
    {
        const float fits = std::floor (largestScale (true) * 20.0f) / 20.0f;
        scaleBeforeOpen = 0.0f;
        if (scale > fits) { scaleBeforeOpen = scale; scale = scaleWhenOpened = fits; }
    }
    else if (scaleBeforeOpen > 0.0f && std::abs (scale - scaleWhenOpened) < 0.01f) { scale = scaleBeforeOpen; scaleBeforeOpen = 0.0f; }
    applySize (scale);
    modButton.open = show; modButton.repaint();
    proc.patternChanged();
}

/** Follows the chosen look. */
void FilterFarmEditor::updateLook()
{
    const int l = proc.look;
    housings.show (l);
    drawer.useLook (l);
}

/** Arcs around the knobs that MILKSHAKE is moving right now. */
void FilterFarmEditor::updateModulation()
{
    auto s = proc.modulation();
    fs::silence (s, proc.modsOn());
    for (int t = 0; t < fs::kNumOwnTargets; ++t)
    {
        bool active = false;
        for (const auto& m : s.slot) active |= std::abs (milkshake::amount (m, t)) > 0.004f;
        targetKnobs[(size_t) t]->setModulation (active && ! glass.dimmed, proc.engine.display.modded[(size_t) t].load());
        if (t == fs::mtRate) freeRate.setModulation (active && ! glass.dimmed, proc.engine.display.modded[(size_t) t].load());      // the same place without HOST SYNC
    }
    if (drawer.isVisible() != proc.modOpen.load()) openDrawer (proc.modOpen);        // project was reloaded
    if (drawer.isVisible()) drawer.tick (glass.dimmed);
    mapLayer.tick();
}

void FilterFarmEditor::setMorph (float percent)
{
    auto* p = proc.apvts.getParameter ("morph");
    p->beginChangeGesture();
    p->setValueNotifyingHost (p->convertTo0to1 (percent));
    p->endChangeGesture();
}

void FilterFarmEditor::typeValue (Knob& k)
{
    if (! k.isEnabled()) return;
    typing = &k;
    valueEntry.setText (k.getTextFromValue (k.getValue()), juce::dontSendNotification);
    valueEntry.setVisible (true);
    valueEntry.toFront (false);
    valueEntry.showEditor();
}

void FilterFarmEditor::editStep (std::function<void (fs::Step&)> change)
{
    auto s = proc.patterns.get (proc.editPattern, proc.selectedStep);
    change (s);
    proc.patterns.set (proc.editPattern, proc.selectedStep, s);
    grid.refresh();
}

void FilterFarmEditor::loadPreset (int index) { if (index >= 0) proc.presets.load (index); }

void FilterFarmEditor::savePreset()
{
    PresetManager::userFolder().createDirectory();
    const auto suggested = proc.presets.currentName().isEmpty() ? juce::String ("My Preset") : juce::File::createLegalFileName (proc.presets.currentName());
    chooser = std::make_unique<juce::FileChooser> ("Save preset", PresetManager::userFolder().getChildFile (suggested + ".filterfarm"), "*.filterfarm");
    chooser->launchAsync (juce::FileBrowserComponent::saveMode | juce::FileBrowserComponent::canSelectFiles | juce::FileBrowserComponent::warnAboutOverwriting,
        [safe = SafePointer<FilterFarmEditor> (this)] (const juce::FileChooser& c)
        {
            if (safe == nullptr || c.getResult() == juce::File()) return;
            if (! safe->proc.presets.save (c.getResult()))
                juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::WarningIcon, "Preset not saved",
                    "The file could not be written. Choose a folder you can write to and try again.");
        });
}

void FilterFarmEditor::updatePresetBox()
{
    const auto& list = proc.presets.entries();
    if (presetCount != (int) list.size())
    {
        presetCount = (int) list.size();
        if (browser.isVisible()) browser.show (list, proc.presets.currentIndex());
        shownPreset = "?";
    }
    const auto name = proc.presets.currentName();
    if (name != shownPreset)
    {
        shownPreset = name;
        presetBox.setText (name, juce::dontSendNotification);
        browser.setCurrent (proc.presets.currentIndex());
    }
}

void FilterFarmEditor::updateStepKnobs()
{
    const int pat = proc.editPattern, idx = proc.selectedStep;
    const auto s = proc.patterns.get (pat, idx);
    if (s == shownStep && pat == shownPattern && idx == shownIndex) return;
    if (pat != shownPattern || idx != shownIndex)
    {
        mini.number = juce::String (idx + 1).paddedLeft ('0', 2);
        mini.pattern = pat == 0 ? "A" : "B";
        mini.repaint();
    }
    stepType.setSelectedId (s.type + 1, juce::dontSendNotification);
    stepMute.setToggleState (s.enabled, juce::dontSendNotification);
    stepMute.setButtonText (s.enabled ? "ON" : "MUTED");
    shownStep = s; shownPattern = pat; shownIndex = idx;
    const auto set = [] (Knob& k, float v) { if (! k.isMouseButtonDown()) k.setValue (v * 100.0, juce::dontSendNotification); };
    set (stCut, s.cutoff); set (stRes, s.resonance); set (stDrv, s.drive); set (stProb, s.probability); set (stGate, s.gate);
}

void FilterFarmEditor::updateEnablement()
{
    const auto v = [this] (const char* id) { return juce::roundToInt (proc.apvts.getRawParameterValue (id)->load()); };
    const bool free = v ("sync") == 1;
    freeRate.setVisible (free); stepRate.setVisible (! free);
    for (auto* f : { &stepLength, &startFrom }) { f->setEnabled (! free); f->setAlpha (free ? 0.35f : 1.0f); }
    glide.setEnabled (v ("transition") != 0);
    release.setEnabled (v ("rest") != 2);
    const bool off = v ("bypass") == 1;
    if (off != glass.dimmed) { glass.dimmed = miniGlass.dimmed = off; glass.repaint(); miniGlass.repaint(); }
}

/** Right end of the first display line: the control under the mouse, otherwise the play position. */
void FilterFarmEditor::updateStatus()
{
    juce::String n, val;
    for (auto* k : knobs) if (k->isVisible() && k->isMouseOverOrDragging()) { n = k->name; val = k->getTextFromValue (k->getValue()); }
    for (auto* b : levers) if (b->isMouseOver()) { n = b->getTitle(); val = b->getToggleState() ? "on" : "off"; if (b->printedAbove.isNotEmpty()) { n = "CLOCK"; val = b->getToggleState() ? b->printedAbove : b->printed; } }
    for (auto* b : { &undo, &redo }) if (b->isMouseOver()) { n = b->getName(); val = {}; }
    if (messageTicks > 0) { --messageTicks; n = messageName; val = message; }
    if (n.isEmpty())
    {
        const auto& d = proc.engine.display;
        const int m = juce::roundToInt (d.morph.load() * 100.0f);
        n = d.running ? "STEP" : "STOPPED";
        val = (d.running ? juce::String (d.step.load() + 1).paddedLeft ('0', 2) + (skipMuted.getToggleState() ? "  CYCLE " : "/") + juce::String (d.cycle.load()).paddedLeft ('0', 2) + "  " : " ")
            + (m == 0 ? "A" : m == 100 ? "B" : "A " + juce::String (100 - m) + " B " + juce::String (m));
    }
    if (n != statusName || val != statusValue) { statusName = n; statusValue = val; screen.repaint (statusArea.translated (-screen.getX(), -screen.getY())); }
}

void FilterFarmEditor::timerCallback()
{
    grid.refresh();
    updateStepKnobs();
    updatePresetBox();
    updateEnablement();
    updateStatus();
    updateModulation();
    updateLook();
    for (auto* b : pushButtons) b->animate();
    safetyLamp.update (safety.getToggleState() && ! glass.dimmed, proc.engine.display.safety.exchange (0.0f));
    levels.update (proc.meterIn.exchange (0.0f), proc.meterOut.exchange (0.0f));

    editA.setToggleState (proc.editPattern == 0, juce::dontSendNotification);
    editB.setToggleState (proc.editPattern == 1, juce::dontSendNotification);
    copyAB.setButtonText (proc.editPattern == 0 ? "COPY > B" : "COPY > A");
    undo.setLit (proc.history.canUndo()); redo.setLit (proc.history.canRedo());
    rndStyle.setSelectedId (proc.randomStyle + 1, juce::dontSendNotification);
    if (! rndAmount.isMouseButtonDown()) rndAmount.setValue (proc.randomAmount * 100.0, juce::dontSendNotification);
    if (! seedBox.isBeingEdited()) seedBox.setText (juce::String (proc.seed.load()), juce::dontSendNotification);
    if (! followBox.isBeingEdited()) { const int f = juce::roundToInt (proc.apvts.getRawParameterValue ("envSens")->load()); followBox.setText ((f > 0 ? "+" : "") + juce::String (f) + " dB", juce::dontSendNotification); }
    seedLock.setToggleState (proc.seedLocked, juce::dontSendNotification);
}

void FilterFarmEditor::layout()
{
    for (auto* h : { &metal, &wood, &fur }) h->setBounds (0, 0, theme::width, theme::height);
    screen.setBounds (theme::screenArea);
    glass.setBounds (theme::screenArea);
    drawer.setBounds (theme::width + Drawer::gap, 0, Drawer::panelWidth, theme::height);
    mapLayer.setBounds (0, 0, drawer.getRight(), theme::height);
    mini.setBounds (theme::miniArea);
    miniGlass.setBounds (theme::miniArea);
    {
        auto m = theme::miniArea.reduced (3, 1);
        stepBack.setBounds (m.removeFromLeft (24));
        stepOn.setBounds (m.removeFromRight (24)); m.removeFromRight (8);
        stepMute.setBounds (m.removeFromRight (54)); m.removeFromRight (5);
        stepType.setBounds (m.removeFromRight (stepType.idealWidth()));
    }
    grid.setBounds (theme::gridArea);
    browser.setBounds (44, 160, 1076, 284);
    levels.setBounds (theme::meterArea);

    const int left = theme::gridArea.getX(), width = theme::gridArea.getWidth(), h = 23;
    const auto textW = [] (const juce::TextButton& b) { return b.getButtonText().length() * 8 + 14; };

    int x = left;
    const auto put = [&] (juce::Component& c, int w, int gap) { c.setBounds (x, 135, w, h); x += w + gap; };
    put (prev, 24, 2); put (next, 24, 6); put (presetBox, 240, 8);          // the arrows stay together, the name may be as long as it likes
    for (auto* b : { &save, &open }) put (*b, textW (*b), 4);
    x += 10; for (auto* b : { &toA, &toB }) put (*b, textW (*b), 4);
    x += 10; put (quality, 114, 4);
    undo.setBounds (left + width - 76, 135, 36, 24); redo.setBounds (left + width - 36, 135, 36, 24);     // far from the presets
    statusArea = { left + width - 94 - 262, 135, 262, h };
    valueEntry.setBounds (statusArea);

    // Lines of fields share the leftover space evenly.
    const auto line = [&] (int y, std::vector<std::pair<juce::Component*, int>> items)
    {
        int sum = 0; for (const auto& i : items) sum += i.second;
        const float gap = (float) (width - sum) / (float) (items.size() - 1);
        float px = (float) left;
        for (const auto& i : items) { i.first->setBounds (juce::roundToInt (px), y, i.second, h); px += (float) i.second + gap; }
    };
    const auto f = [] (Field& c) { return std::pair<juce::Component*, int> { &c, c.idealWidth() }; };
    const auto b = [&] (juce::TextButton& c) { return std::pair<juce::Component*, int> { &c, textW (c) }; };
    line (161, { f (stepLength), f (direction), f (startFrom), f (transition), f (restMode), f (character) });
    line (422, { b (editA), b (editB), b (copyAB), b (swapAB), f (rndStyle), { &seedBox, 84 }, b (seedLock), { &followBox, 116 } });
}

void FilterFarmEditor::paintScreen (juce::Graphics& g)
{
    g.fillAll (theme::screen);
    g.setColour (theme::raster.withAlpha (0.35f));
    for (float x = 32.75f; x < (float) screen.getWidth(); x += 61.25f) g.fillRect (juce::roundToInt (x), 0, 1, screen.getHeight());
    for (int y = 28; y < screen.getHeight(); y += 33) g.fillRect (0, y, screen.getWidth(), 1);

    const auto st = statusArea.translated (-screen.getX(), -screen.getY());
    g.setColour (theme::screen.withAlpha (0.8f)); g.fillRect (st);
    const auto font = theme::lcd (FilterFarmLook::textSize);
    g.setFont (font);
    const float vw = theme::textWidth (font, statusValue);
    g.setColour (theme::neon);
    g.drawText (statusValue, st, juce::Justification::centredRight, false);
    g.setColour (theme::pinkText);
    g.drawText (statusName.toUpperCase(), st.withTrimmedRight (juce::roundToInt (vw) + 9), juce::Justification::centredRight, false);

    const auto sb = seedBox.getBounds().translated (-screen.getX(), -screen.getY());
    g.setColour (theme::pinkText);
    g.drawText ("SEED", sb.withTrimmedLeft (2), juce::Justification::centredLeft, false);
    g.drawText ("FOLLOW", followBox.getBounds().translated (-screen.getX(), -screen.getY()).withTrimmedLeft (2), juce::Justification::centredLeft, false);
}

void FilterFarmEditor::paintHousing (juce::Graphics& g, int look)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (theme::housing (look), juce::Rectangle<float> (theme::width, theme::height));

    // Title, subtitle below it, plaque
    const auto colour = theme::letteringFor (look);
    theme::drawTitle (g, DesignData::title_svg, DesignData::title_svgSize, { 40, 25.5f, 360, 39.5f }, colour);
    theme::drawHandAt (g, "CULTIVATE YOUR GROOVE", 41, 83, 27.0f, colour, false, 0.8f);
    theme::drawPlaque (g, { 998, 36, 174, 46 });

    // Footer
    theme::drawHandAt (g, "SIZE", 88, theme::footerY, 22.0f, colour, true);
    theme::drawHandAt (g, "LOOKS", 603, theme::footerY, 22.0f, colour, true);
    theme::drawHandAt (g, "MOD", 1148, theme::footerY, 22.0f, colour, true);

    for (const auto& p : prints)
        theme::drawHand (g, p.text, juce::Rectangle<float> (p.width, 24).withCentre ({ p.x, p.y }), p.size, theme::ink);

    // Black labels: one for each plate
    theme::drawTag (g, "PATTERN", 38, 487);      theme::drawTag (g, "ALL STEPS", 346, 487);  theme::drawTag (g, "STEP", 789, 487);
    theme::drawTag (g, "CLOCK", 38, 692);        theme::drawTag (g, "OUTPUT", 789, 692);
}
