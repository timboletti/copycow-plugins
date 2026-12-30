#include "DuckEditor.h"
#include <BinaryData.h>

namespace ducks
{
using namespace juce;

//==============================================================================
void DuckEditor::Housing::paint (Graphics& g)
{
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    g.drawImage (image, getLocalBounds().toFloat());
}

void DuckEditor::Sprite::setLevel (float v)
{
    v = jlimit (0.0f, 1.0f, v);
    if (std::abs (v - level) < 0.004f && v > 0.0f && v < 1.0f) return;
    if (! exactlyEqual (v, level)) { level = v; repaint(); }
}

void DuckEditor::Sprite::paint (Graphics& g)
{
    if (level <= 0.0f) return;
    g.setImageResamplingQuality (Graphics::highResamplingQuality);
    auto draw = [&] (const Image& image, float opacity)
    {
        const auto k = image.getWidth() / designWidth;
        g.setOpacity (opacity);
        g.drawImage (image, 0, 0, getWidth(), getHeight(), getX() * k, getY() * k, getWidth() * k, getHeight() * k);
    };
    draw (editor.states[(size_t) editor.shownLook], level);
}

void DuckEditor::Switch::paintButton (Graphics& g, bool, bool)
{
    if (! hasKeyboardFocus (false)) return;
    g.setColour (Colours::black.withAlpha (0.6f));
    g.drawEllipse (getLocalBounds().toFloat().reduced (1.0f), 1.5f);
}

void DuckEditor::ArrowButton::paintButton (Graphics& g, bool over, bool)
{
    const auto c = getLocalBounds().toFloat().getCentre();
    const auto d = right ? 5.0f : -5.0f;
    Path p;
    p.addTriangle (c.x + d, c.y, c.x - d, c.y - 6.0f, c.x - d, c.y + 6.0f);
    g.setColour (over ? Colours::white : colours::value);
    g.fillPath (p);
}

void DuckEditor::TurnButton::paintButton (Graphics& g, bool over, bool)
{
    const auto on = lit();
    const auto d = forward ? 1.0f : -1.0f, x = (float) getWidth() * 0.5f;
    Path p; p.startNewSubPath (x - d * 5, 19); p.cubicTo (x - d * 11, 11, x - d * 3, 6, x + d * 6, 9);
    Path tip; tip.addTriangle (x + d * 9, 10.5f, x + d * 2.5f, 13.5f, x + d * 4, 4);
    g.setColour (on ? (over ? Colours::white : colours::value) : colours::label.withAlpha (0.45f));
    g.strokePath (p, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded));
    g.fillPath (tip);
}

void DuckEditor::Sign::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat().withTrimmedRight (4).withTrimmedBottom (4);
    g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).withTrimmedLeft (-1).expanded (0, 1), 3);
    g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2);
    g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    g.setColour (colours::pointer); g.fillPath (text); g.strokePath (text, PathStrokeType (0.5f));
}

void DuckEditor::addSign (const String& t, Point<int> corner)
{
    static const auto face = Typeface::createSystemTypefaceFor (BinaryData::BILLETimRegularclean_ttf, BinaryData::BILLETimRegularclean_ttfSize);
    const Font f (FontOptions (face).withHeight (18.0f));
    GlyphArrangement a; float at = 0;
    for (int i = 0; i < t.length(); ++i) { const auto c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += GlyphArrangement::getStringWidth (f, c) + 1.5f; }
    auto s = std::make_unique<Sign>();
    a.createPath (s->text);
    const auto b = s->text.getBounds(); const auto w = roundToInt (b.getWidth()) + 22;
    s->text.applyTransform (AffineTransform::translation ((float) w * 0.5f - b.getCentreX(), 11.5f - b.getCentreY()));
    s->setInterceptsMouseClicks (false, false);
    s->setBounds (corner.x + 10, corner.y + 5, w + 4, 27);
    content.addAndMakeVisible (*s);
    signs.push_back (std::move (s));
}

void DuckEditor::NameButton::paintButton (Graphics& g, bool over, bool)
{
    g.setColour (over ? Colours::white : colours::value);
    g.setFont (look.font (20.0f));
    g.drawText (getButtonText(), getLocalBounds(), Justification::centred, true);
}

void DuckEditor::Screen::paint (Graphics& g)
{
    g.fillAll (colours::screen);
    g.setColour (colours::grid);
    g.fillRect (0, headerHeight, getWidth(), 1);
    g.fillRect (0, readoutTop, getWidth(), 1);

    g.setFont (editor.look.font (20.0f));
    const auto w = GlyphArrangement::getStringWidthInt (editor.look.font (20.0f), editor.reductionText);
    auto right = Rectangle<int> (0, 0, getWidth() - 16, headerHeight);
    g.setColour (colours::value);
    g.drawText (editor.reductionText, right.removeFromRight (w + 2), Justification::centredRight, false);
    right.removeFromRight (7);
    g.setColour (colours::name);
    g.drawText ("DUCK", right, Justification::centredRight, false);
    if (editor.undo.isOver() || editor.redo.isOver())
    {
        const auto& b = editor.undo.isOver() ? editor.undo : editor.redo;
        g.setColour (b.lit() ? colours::value : colours::label.withAlpha (0.6f));
        g.drawText (b.forward ? "REDO" : "UNDO", editor.redo.getRight() + 8, 0, 60, headerHeight, Justification::centredLeft, false);
    }
    for (auto& k : editor.knobs)
    {
        if (! k->visible) continue;
        g.setColour (colours::name);
        g.drawText (k->name.toUpperCase(), k->readout.x, k->readout.y, 160, 20, Justification::centredLeft, false);
    }
}

void DuckEditor::Screen::paintOverChildren (Graphics& g)
{
    RectangleList<float> lines;
    for (int y = 0; y < getHeight(); y += 3) lines.addWithoutMerging ({ 0.0f, (float) y, (float) getWidth(), 1.0f });
    g.setColour (Colours::black.withAlpha (0.32f));
    g.fillRectList (lines);
    if (brightness < 1.0f)
    {
        g.setColour (colours::screen.withAlpha (1.0f - brightness));
        g.fillAll();
    }
}

//==============================================================================
DuckEditor::DuckEditor (AudioProcessor& p, APVTS& s, PresetManager& m, std::array<HousingImages, appearance::numLooks> images, Point<int> onCentre,
                        copycow::HoodState& hoodState, copycow::History& h)
    : AudioProcessorEditor (p), state (s), presets (m), onLight (*this), screen (*this), history (h)
{
    setLookAndFeel (&look);
    setOpaque (true);
    addAndMakeVisible (content);
    content.setBounds (0, 0, designWidth, designHeight);

    for (int i = 0; i < appearance::numLooks; ++i)
    {
        housings[(size_t) i].image = images[(size_t) i].off;
        states[(size_t) i] = images[(size_t) i].on;
        auto* h = &housings[(size_t) i];
        h->setOpaque (true);
        h->setBufferedToImage (true);         // skaliert das große Bild nur bei Größenänderung neu
        h->setInterceptsMouseClicks (false, false);
        h->setBounds (content.getLocalBounds());
        content.addAndMakeVisible (h);
    }
    shownLook = appearance::getLook (state.state) - 1;
    showLook (shownLook);

    // Plakette, den Hinweis mit Name und Version setzt die Update-Lampe
    badge.setName ("Badge");
    badge.setBounds (690, 26, 230, 66);
    content.addAndMakeVisible (badge);

    addFooterButton ("Smaller", "Smaller window", { 92, footer - 17, 32, 34 }, [this] { changeSize (-1); });
    addFooterButton ("Larger", "Larger window, as far as it fits the screen", { 124, footer - 17, 32, 34 }, [this] { changeSize (1); });
    addFooterButton ("Size", "Back to standard size", { 40, footer - 17, 50, 34 }, [this] { changeSize (0); });
    for (int i = 0; i < appearance::numLooks; ++i)
        addFooterButton ("Look " + String (i + 1), "Look: " + appearance::names[i] + ". Changes only what you see, not the sound", { 467 + 32 * i, footer - 17, 32, 34 },
                         [this, i] { appearance::chooseLook (state.state, processor.getName(), i + 1); showLook (i); });

    for (int i = 0; i < numLeds; ++i)
    {
        leds[(size_t) i] = std::make_unique<Sprite> (*this);
        leds[(size_t) i]->place ({ 62 + 76 * i, 413 }, 20);
        content.addAndMakeVisible (*leds[(size_t) i]);
    }

    onLight.place (onCentre, 56);      // Ausschnitte dürfen sich nicht überlappen, sonst scheint der Nachbar durch
    onLight.setLevel (isOn() ? 1.0f : 0.0f);
    content.addAndMakeVisible (onLight);
    onButton.setBounds (Rectangle<int> (76, 76).withCentre (onCentre));
    onButton.setTooltip ("Lit: the effect works. Dark: your sound passes through untouched");
    onButton.onClick = [this]
    {
        auto* bypass = state.getParameter ("bypass");
        bypass->beginChangeGesture();
        bypass->setValueNotifyingHost (isOn() ? 1.0f : 0.0f);
        bypass->endChangeGesture();
    };
    content.addAndMakeVisible (onButton);

    screen.setBounds (40, 130, 880, 250);
    screen.brightness = isOn() ? 1.0f : 0.35f;
    content.addAndMakeVisible (screen);
    previous.onClick = [this] { presets.step (-1); updatePresetName(); };
    next.onClick = [this] { presets.step (1); updatePresetName(); };
    presetButton.onClick = [this] { showPresetMenu(); };
    presetButton.setTooltip ("Click for the list of presets and to save your own");
    previous.setTooltip ("Previous preset");
    next.setTooltip ("Next preset");
    undo.setTooltip ("Undo: takes back the last change you made, a preset or RANDOM too.");
    redo.setTooltip ("Redo: brings back what you just took back.");
    undo.onClick = [this] { history.undo(); updatePresetName(); };
    redo.onClick = [this] { history.redo(); updatePresetName(); };
    previous.setBounds (10, 3, 24, 24);           // bleiben stehen, damit man durchklicken kann
    next.setBounds (34, 3, 24, 24);
    screen.addAndMakeVisible (undo);
    screen.addAndMakeVisible (redo);
    screen.addAndMakeVisible (previous);
    screen.addAndMakeVisible (next);
    screen.addAndMakeVisible (presetButton);
    presetName.setFont (look.font (20.0f));
    presetName.setBounds (62, 3, 420, 25);
    presetName.setJustification (Justification::centredLeft);
    presetName.setColour (TextEditor::outlineColourId, colours::hot);
    presetName.setColour (TextEditor::focusedOutlineColourId, colours::hot);
    presetName.onReturnKey = [this] { finishSave(); };
    presetName.onEscapeKey = [this] { presetName.setVisible (false); };
    presetName.onFocusLost = [this] { presetName.setVisible (false); };
    screen.addChildComponent (presetName);

    updatePresetName();
    setResizable (true, true);
    getConstrainer()->setFixedAspectRatio ((double) designWidth / designHeight);
    setResizeLimits (designWidth / 2, designHeight / 2, designWidth * 3 / 2, designHeight * 3 / 2);
    const auto size = appearance::getSize (state.state);
    setSize (roundToInt ((float) designWidth * (float) size * 0.01f), roundToInt ((float) designHeight * (float) size * 0.01f));
    ready = true;
    startTimerHz (40);
   #ifdef JucePlugin_VersionString
    const String version (JucePlugin_VersionString);
   #else
    const String version ("0.0 test build");
   #endif
    const auto name = processor.getName();
    updates.attach (content, badge, screen.getBounds(), look.getTypefaceForFont (look.font (20.0f)), name.toLowerCase(), name, version);
    hood.attach (content, badge, look.getTypefaceForFont (look.font (20.0f)), name, version, hoodState, [this] (const String&, const String&)
    {
        history.poke();
        processor.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
    });
    updates.useHood (hood);
    arrows.attach (*this);
}

DuckEditor::~DuckEditor()
{
    stopTimer();
    setLookAndFeel (nullptr);
}

void DuckEditor::resized()
{
    content.setTransform (AffineTransform::scale ((float) getWidth() / (float) designWidth));
    if (ready) state.state.setProperty (appearance::size, roundToInt (100.0f * (float) getWidth() / (float) designWidth), nullptr);
}

void DuckEditor::addKnob (const char* id, const String& name, const String& tip, Point<int> centre, int radius, int column, int row)
{
    auto k = std::make_unique<Knob>();
    auto* param = state.getParameter (id);
    k->id = id;
    k->name = name;
    auto& s = k->slider;
    s.setSliderStyle (Slider::RotaryHorizontalVerticalDrag);
    s.setTextBoxStyle (Slider::NoTextBox, true, 0, 0);
    s.setRotaryParameters (MathConstants<float>::pi * 1.25f, MathConstants<float>::pi * 2.75f, true);
    s.setTitle (name);
    s.setTooltip (tip);
    s.setWantsKeyboardFocus (false);          // die Pfeiltasten verteilt ArrowKeys
    s.parameter = param;
    s.setBounds (Rectangle<int> (radius * 2, radius * 2).withCentre (centre));
    content.addAndMakeVisible (s);
    k->attachment = std::make_unique<APVTS::SliderAttachment> (state, id, s);
    s.setDoubleClickReturnValue (true, param->convertFrom0to1 (param->getDefaultValue()));

    k->readout = { 16 + column * 174, 208 + row * 20 };
    const auto nameWidth = GlyphArrangement::getStringWidthInt (look.font (20.0f), name.toUpperCase() + " ");
    auto& v = k->value;
    v.setBounds (k->readout.x + nameWidth, k->readout.y, 168 - nameWidth, 20);
    v.setFont (look.font (20.0f));
    v.setJustificationType (Justification::centredLeft);
    v.setEditable (true);
    v.setTitle (name);
    v.setTooltip ("Click to type a value");
    v.setText (param->getCurrentValueAsText(), dontSendNotification);
    v.onTextChange = [param, label = &v]
    {
        if (label->getText().containsAnyOf ("0123456789"))
        {
            param->beginChangeGesture();
            param->setValueNotifyingHost (param->getValueForText (label->getText()));
            param->endChangeGesture();
        }
        label->setText (param->getCurrentValueAsText(), dontSendNotification);
    };
    screen.addAndMakeVisible (v);
    knobs.push_back (std::move (k));
}

void DuckEditor::addToggle (const char* id, const String& name, const String& tip, Point<int> centre, int upValue)
{
    auto t = std::make_unique<Toggle> (name, *this);
    auto* param = state.getParameter (id);
    t->parameter = param;
    t->upValue = upValue;
    t->down.place (centre, 58);
    t->down.setLevel (roundToInt (param->getValue()) == upValue ? 0.0f : 1.0f);
    t->button.setBounds (Rectangle<int> (76, 92).withCentre (centre));
    t->button.setTooltip (tip);
    t->button.onClick = [param]
    {
        param->beginChangeGesture();
        param->setValueNotifyingHost (param->getValue() > 0.5f ? 0.0f : 1.0f);
        param->endChangeGesture();
    };
    content.addAndMakeVisible (t->down);
    content.addAndMakeVisible (t->button);
    toggles.push_back (std::move (t));
}

void DuckEditor::addPushButton (const String& name, const String& tip, Point<int> centre, std::function<void()> onPress)
{
    auto p = std::make_unique<Push> (name, *this);
    p->light.place (centre, 56);
    p->button.setBounds (Rectangle<int> (76, 76).withCentre (centre));
    p->button.setTooltip (tip);
    p->button.onClick = [light = &p->light, onPress] { light->setLevel (1.0f); onPress(); };
    content.addAndMakeVisible (p->light);
    content.addAndMakeVisible (p->button);
    pushButtons.push_back (std::move (p));
}

void DuckEditor::setKnobVisible (const char* id, bool visible)
{
    for (auto& k : knobs)
        if (k->id == id && k->visible != visible)
        {
            k->visible = visible;
            k->slider.setVisible (visible);
            k->value.setVisible (visible);
        }
}

void DuckEditor::showLook (int look)
{
    shownLook = look;
    for (int i = 0; i < appearance::numLooks; ++i) housings[(size_t) i].setVisible (i == look);
    content.repaint();
}

void DuckEditor::addFooterButton (const String& name, const String& tip, Rectangle<int> area, std::function<void()> action)
{
    auto b = std::make_unique<Switch> (name);
    b->setBounds (area);
    b->setTooltip (tip);
    b->onClick = std::move (action);
    content.addAndMakeVisible (*b);
    footerButtons.push_back (std::move (b));
}

void DuckEditor::changeSize (int direction)
{
    const auto now = roundToInt (100.0f * (float) getWidth() / (float) designWidth);
    auto target = appearance::standardSize;
    if (direction > 0) { target = now; for (auto s : appearance::sizes) if (s > now) { target = s; break; } }
    if (direction < 0) { target = now; for (auto s : appearance::sizes) if (s < now) target = s; }
    // Größer als der Bildschirm geht nicht, sonst wäre die Fußzeile nicht mehr erreichbar
    if (target > now)
        if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
            if (designHeight * target / 100 > d->userBounds.getHeight() || designWidth * target / 100 > d->userBounds.getWidth()) return;
    setSize (roundToInt ((float) designWidth * (float) target * 0.01f), roundToInt ((float) designHeight * (float) target * 0.01f));
}

void DuckEditor::setLed (int i, float b) { leds[(size_t) i]->setLevel (isOn() ? b : 0.0f); }

void DuckEditor::refresh (float seconds)
{
    update (seconds);
    updatePresetName();
    placeTurnButtons();
    for (auto& k : knobs)
        if (! k->value.isBeingEdited())
            k->value.setText (state.getParameter (k->id)->getCurrentValueAsText(), dontSendNotification);
    for (auto& t : toggles)
        t->down.setLevel (roundToInt (t->parameter->getValue()) == t->upValue ? 0.0f : 1.0f);

    // Auch wenn der Host ein Projekt lädt
    if (const auto wanted = appearance::getLook (state.state) - 1; wanted != shownLook) showLook (wanted);
    if (const auto wanted = appearance::getSize (state.state); wanted != roundToInt (100.0f * (float) getWidth() / (float) designWidth))
        setSize (roundToInt ((float) designWidth * (float) wanted * 0.01f), roundToInt ((float) designHeight * (float) wanted * 0.01f));

    for (auto& p : pushButtons) p->light.setLevel (p->light.level - seconds * 3.0f);

    // Taster und Display blenden weich um
    const auto target = isOn() ? 1.0f : 0.0f;
    const auto step = seconds * 8.0f;
    onLight.setLevel (onLight.level + jlimit (-step, step, target - onLight.level));
    screen.brightness = 0.35f + 0.65f * onLight.level;
    screen.repaint();
}

//==============================================================================
void DuckEditor::updatePresetName()
{
    const auto n = presets.currentName();
    if (n == shownPreset) return;
    shownPreset = n;
    presetButton.setButtonText (n);
    const auto w = jlimit (30, 420, GlyphArrangement::getStringWidthInt (look.font (20.0f), n) + 6);
    presetButton.setBounds (64, 3, w, 24);
    placeTurnButtons();
}

/** Gleich hinter dem Namen. Solange die Maus darauf ist, bleiben sie stehen, auch wenn der Name wechselt. */
void DuckEditor::placeTurnButtons()
{
    if (undo.isOver() || redo.isOver()) return;
    const auto x = presetButton.getRight() + 10;
    undo.setBounds (x, 3, 26, 24);
    redo.setBounds (x + 26, 3, 26, 24);
}

void DuckEditor::showPresetMenu()
{
    PopupMenu m;
    const auto factory = presets.factoryNames(), user = presets.userNames();
    // Kategorien als Untermenüs, der Startpunkt steht zusätzlich ganz oben
    m.addItem (100 + factory.indexOf ("Default"), "Default", true, shownPreset == "Default");
    const auto& list = presets.getFactory();
    for (size_t i = 0; i < list.size();)
    {
        const auto category = list[i].category;
        PopupMenu sub;
        auto current = false;
        const auto first = i;
        for (; i < list.size() && list[i].category == category; ++i)
        {
            if (i == first + 15) sub.addColumnBreak();
            sub.addItem (100 + (int) i, list[i].name, true, list[i].name == shownPreset);
            current |= list[i].name == shownPreset;
        }
        m.addSubMenu (category, sub, true, nullptr, current);
    }
    if (! user.isEmpty())
    {
        m.addSectionHeader ("My presets");
        for (int i = 0; i < user.size(); ++i) m.addItem (1000 + i, user[i], true, user[i] == shownPreset);
    }
    m.addSeparator();
    m.addItem (1, "Save as...");
    m.addItem (2, "Show preset folder");
    m.setLookAndFeel (&look);
    m.showMenuAsync (PopupMenu::Options().withTargetComponent (presetButton).withParentComponent (this),
                     [safe = SafePointer<DuckEditor> (this), user] (int id)
    {
        if (safe == nullptr || id == 0) return;
        auto& p = safe->presets;
        if (id == 1)         safe->beginSave();
        else if (id == 2)    { p.userFolder().createDirectory(); p.userFolder().revealToUser(); }
        else if (id >= 1000) p.loadUser (user[id - 1000]);
        else                 p.loadFactory (id - 100);
        safe->updatePresetName();
    });
}

void DuckEditor::beginSave()
{
    presetName.setTextToShowWhenEmpty ("Preset name, then Enter", colours::label);
    // Gewürfelte Namen gleich vorschlagen
    const auto known = presets.factoryNames().contains (shownPreset) || presets.userNames().contains (shownPreset);
    presetName.setText (known ? String() : shownPreset, dontSendNotification);
    presetName.setVisible (true);
    presetName.toFront (true);
    presetName.grabKeyboardFocus();
    presetName.selectAll();
}

void DuckEditor::finishSave()
{
    const auto name = presetName.getText().trim();
    if (name.isEmpty()) return;
    const auto taken = presets.factoryNames().contains (name, true);
    if (taken || ! presets.saveUser (name))
    {
        presetName.setTextToShowWhenEmpty (taken ? "Name is taken by a factory preset" : "Could not save. Try another name", colours::hot);
        presetName.clear();
        presetName.repaint();
        return;
    }
    presetName.setVisible (false);
    updatePresetName();
}
}
