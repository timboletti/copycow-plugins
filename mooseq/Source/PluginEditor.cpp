#include "PluginEditor.h"

#define MOOSEQ_IMAGE(name) BinaryData::name##_png, BinaryData::name##_pngSize

namespace
{
    constexpr int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };

    constexpr int standardSize = 90;

    /** New instances start with the last look chosen anywhere. */
    juce::PropertiesFile::Options settingsFile()
    {
        juce::PropertiesFile::Options o;
        o.applicationName = "MOOSEQ";
        o.folderName = "COPYCOW";
        o.filenameSuffix = "settings";
        o.osxLibrarySubFolder = "Application Support";
        return o;
    }
    int remembered (const char* key, int fallback) { return juce::PropertiesFile (settingsFile()).getIntValue (key, fallback); }
    void remember (const char* key, int value)
    {
        juce::PropertiesFile f (settingsFile());
        f.setValue (key, value);
        f.saveIfNeeded();
    }
}

//==============================================================================
juce::Image DevicePanel::picture (int l)
{
    if (l == 2) return juce::ImageCache::getFromMemory (BinaryData::device_holz_jpg, BinaryData::device_holz_jpgSize);
    if (l == 3) return juce::ImageCache::getFromMemory (BinaryData::device_fell_jpg, BinaryData::device_fell_jpgSize);
    return juce::ImageCache::getFromMemory (BinaryData::device_metall_jpg, BinaryData::device_metall_jpgSize);
}

ModSwitch::ModSwitch() : juce::Button ("Mod")
{
    setTitle ("Mod");
setTooltip ("Opens MILK-SHAKE on the right: eight modulators that move the knobs for you.");
    setToggleable (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    showLook (1);
}
void ModSwitch::showLook (int l)
{
    down = l == 2 ? juce::ImageCache::getFromMemory (BinaryData::mod_open_holz_png, BinaryData::mod_open_holz_pngSize)
         : l == 3 ? juce::ImageCache::getFromMemory (BinaryData::mod_open_fell_png, BinaryData::mod_open_fell_pngSize)
                  : juce::ImageCache::getFromMemory (BinaryData::mod_open_metall_png, BinaryData::mod_open_metall_pngSize);
    repaint();
}
void ModSwitch::paintButton (juce::Graphics& g, bool, bool)
{
    if (! getToggleState())
        return;
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (down, getLocalBounds().toFloat());
}

DevicePanel::DevicePanel (MooseqProcessor& p)
    : screen (p), processor (p), housing (picture (1)),
      arp ("Arp", 38.0f), rate ("Rate", 38.0f), climb ("Climb", 31.0f), length ("Length", 31.0f), gate ("Gate", 31.0f), swing ("Swing", 31.0f), wild ("Wild", 38.0f), marbles ("Marbles", 31.0f), memory ("Memory", 27.0f),
      drunk ("Drunk", 34.0f), stoned ("Stoned", 34.0f), spaced ("Spaced Out", 34.0f), style ("Style", 27.0f),
      skip ("Skip Muted", MOOSEQ_IMAGE (skip_on), { -28.0f, -28.0f, 56.0f, 56.0f }),
      keep ("Keep", MOOSEQ_IMAGE (keep_on), { -34.0f, -34.0f, 68.0f, 68.0f }),
      random ("Random", MOOSEQ_IMAGE (random_on), { -30.0f, -30.0f, 60.0f, 60.0f }),
      moodLeds { DeviceLed (MOOSEQ_IMAGE (mood_led)), DeviceLed (MOOSEQ_IMAGE (mood_led)), DeviceLed (MOOSEQ_IMAGE (mood_led)) }
{
    setOpaque (true);

    arp.setTooltip ("The figure of the chosen part, the same twelve as in the display.");
    climb.setTooltip ("How many octaves the figure climbs up.");
    length.setTooltip ("The figure begins again after this many notes. OFF: after all of them.");
    rate.setTooltip ("How fast the steps go by, from whole bars to 1/64. T means triplet, D dotted.");
    gate.setTooltip ("How long the notes are: short and picked, or right up to the next step.");
    swing.setTooltip ("Every second step comes later.");
    skip.setTooltip ("Leaves out empty steps, so the pattern gets shorter and runs against the bar.");
    keep.setTooltip ("Repeats the bar you just heard, with everything chance did in it.");
    wild.setTooltip ("Now and then a step gets other food. The first note of the bar stays as it is.");
    marbles.setTooltip ("Knocks notes to other places in the chord. The further up, the more and the wider.");
    memory.setTooltip ("How much of the last bar MARBLES brings back. 100 %: always the same melody.");
    drunk.setTooltip ("Staggers around the beat and sometimes hits the note next door.");
    stoned.setTooltip ("Comes late, plays longer, forgets notes and hangs on others.");
    spaced.setTooltip ("Jumps octaves now and then and leaves rising echoes.");
    random.setTooltip ("Throws a new pattern: steps, figures, CLIMB and LENGTH, cooked by STYLE. Speed, swing, moods and marbles stay.");
    random.onClick = [this] { processor.randomise(); screen.closeList(); screen.message ("", copycow::presets::styleNames[(size_t) processor.style()]); };
    style.setTooltip ("The recipe of RANDOM. CLASSIC repeats an idea, ROLLING never stops, ANSWER asks and replies, HYPNO circles against the bar, WILD does anything. Turn it after a throw and the same throw is cooked again.");
    smaller.setTooltip ("Makes the window smaller.");
    larger.setTooltip ("Makes the window bigger.");
    normal.setTooltip ("Back to the normal size, 90 %.");
    static const char* const lookNames[] = { "Metal", "Wood", "Cowhide" };
    for (size_t i = 0; i < looks.size(); ++i)
        looks[i].setTooltip (juce::String (lookNames[i]) + " housing. Changes only the look.");

    struct KnobSpec { const char* id; const char* title; DeviceKnob* knob; };
    const KnobSpec knobs[] = { { "rate", "RATE", &rate }, { "climb", "CLIMB", &climb }, { "length", "LENGTH", &length }, { "gate", "GATE", &gate }, { "swing", "SWING", &swing }, { "wild", "WILD", &wild }, { "marbles", "MARBLES", &marbles }, { "memory", "MEMORY", &memory },
                               { "drunk", "DRUNK", &drunk }, { "stoned", "STONED", &stoned }, { "spaced", "SPACED OUT", &spaced } };
    static_assert (std::size (knobs) == std::tuple_size_v<decltype (knobAttachments)>);
    for (size_t i = 0; i < knobAttachments.size(); ++i)
    {
        const auto k = knobs[i];
        knobAttachments[i] = std::make_unique<State::SliderAttachment> (p.state, k.id, *k.knob);
        auto* parameter = p.state.getParameter (k.id);
        k.knob->parameter = parameter;
        k.knob->setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
        k.knob->onValueChange = [this, k]
        {
            if (! ready || ! (k.knob->isMouseOverOrDragging (true) || k.knob->byArrow))
                return;
            const int n = juce::roundToInt (k.knob->getValue());
            screen.message (k.title, k.knob == &rate ? juce::String (copycow::divisions[(size_t) n].name)
                                   : k.knob == &climb ? juce::String (n) + " OCT"
                                   : k.knob == &length ? (n == 0 ? juce::String ("OFF") : juce::String (copycow::lengths[(size_t) n]))
                                   : n == 0 && k.knob != &gate ? juce::String ("OFF") : juce::String (n) + "%");
        };
    }
    // ARP belongs to the part that is chosen in the display
    arp.setRange (0, (double) copycow::figures.size() - 1, 1);
    arp.setDoubleClickReturnValue (true, 0);
    arp.onDragStart = [this] { processor.holdHistory (true, screen.part() == 0); };
    arp.onDragEnd = [this] { processor.holdHistory (false); };
    arp.onValueChange = [this] { screen.chooseFigure (copycow::figures[(size_t) juce::roundToInt (arp.getValue())]); };

    style.setRange (0, (double) copycow::presets::numStyles - 1, 1);
    style.setDoubleClickReturnValue (true, 0);
    style.setValue (p.style(), juce::dontSendNotification);
    style.onValueChange = [this] { processor.setStyle (juce::roundToInt (style.getValue())); screen.message ("STYLE", copycow::presets::styleNames[(size_t) processor.style()]); };

    struct SwitchSpec { const char* id; const char* title; const char* on; DeviceButton* button; };
    const SwitchSpec switches[] = { { "skip", "SKIP MUTED", "ON", &skip }, { "keep", "KEEP", "THIS BAR", &keep } };
    for (size_t i = 0; i < switchAttachments.size(); ++i)
    {
        const auto s = switches[i];
        s.button->setToggleable (true);
        s.button->setClickingTogglesState (true);
        switchAttachments[i] = std::make_unique<State::ButtonAttachment> (p.state, s.id, *s.button);
        s.button->onClick = [this, s] { screen.message (s.title, s.button->getToggleState() ? s.on : "OFF"); };
    }
    badge.setMouseCursor (juce::MouseCursor::NormalCursor);

    addAndMakeVisible (screen);
    for (auto& l : moodLeds)
        addAndMakeVisible (l);
    for (auto* c : std::initializer_list<juce::Component*> { &arp, &rate, &climb, &length, &gate, &swing, &wild, &marbles, &memory, &drunk, &stoned, &spaced, &style, &skip, &mod, &badge, &keep, &random, &smaller, &larger, &normal })
        addAndMakeVisible (c);
    for (auto& l : looks)
        addAndMakeVisible (l);

    setSize (width, height);
    refresh (true);
    ready = true;
}

void DevicePanel::resized()
{
    const auto centred = [] (int x, int y, int half) { return juce::Rectangle<int> (x - half, y - half, 2 * half, 2 * half); };

    // Same coordinates as design/layout_mooseq.json
    screen.setBounds (40, 130, LadderScreen::width, LadderScreen::height);
    struct At { juce::Component* c; int x, y, half; };
    for (const auto& a : { At { &arp, 94, 619, 44 }, { &climb, 194, 619, 37 }, { &length, 292, 619, 37 }, { &rate, 434, 619, 44 }, { &gate, 524, 619, 37 }, { &swing, 604, 619, 37 }, { &skip, 694, 619, 50 }, { &keep, 849, 619, 60 },
                           { &wild, 96, 789, 44 }, { &marbles, 198, 789, 37 }, { &memory, 294, 789, 33 }, { &drunk, 424, 789, 40 }, { &stoned, 544, 789, 40 }, { &spaced, 664, 789, 40 }, { &style, 818, 789, 33 }, { &random, 893, 789, 60 },
                           { &moodLeds[0], 466, 757, 18 }, { &moodLeds[1], 586, 757, 18 }, { &moodLeds[2], 706, 757, 18 } })
        a.c->setBounds (centred (a.x, a.y, a.half));

    badge.setBounds (690, 26, 230, 66);
    mod.setBounds (867, 869, 66, 56);
    normal.setBounds (44, 880, 48, 34);
    smaller.setBounds (centred (108, 897, 16));
    larger.setBounds (centred (140, 897, 16));
    for (int i = 0; i < numLooks; ++i)
        looks[(size_t) i].setBounds (centred (483 + 32 * i, 897, 16));
}

void DevicePanel::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (housing, getLocalBounds().toFloat());
}

void DevicePanel::showLook (int l)
{
    l = l >= 1 && l <= numLooks ? l : 1;
    if (l == look)
        return;
    look = l;
    housing = picture (l);
    mod.showLook (l);
    repaint();
}

void DevicePanel::refresh (bool jump)
{
    screen.tick (1.0f / 30.0f);
    for (auto* b : { &skip, &keep, &random })
        b->update (jump);
    const char* const moods[] = { "drunk", "stoned", "spaced" };
    for (size_t i = 0; i < moodLeds.size(); ++i)
        moodLeds[i].update (processor.value (moods[i]) > 0 ? 1.0f : 0.0f, jump);
    if (! arp.isMouseButtonDown())
    {
        const auto at = std::find (copycow::figures.begin(), copycow::figures.end(), processor.figure (screen.part()));
        if (at != copycow::figures.end())            // IN OUT and AS PLAYED only live on in old projects
            arp.setValue ((double) (at - copycow::figures.begin()), juce::dontSendNotification);
    }

    if (! style.isMouseButtonDown())
        style.setValue (processor.style(), juce::dontSendNotification);

    const auto& view = processor.view;
    const bool shaking = view.shaking && view.playhead >= 0;
    DeviceKnob* const moved[] = { &gate, &swing, &wild, &marbles, &memory, &drunk, &stoned, &spaced, &length };
    for (size_t i = 0; i < std::size (moved); ++i)
        moved[i]->showModulated (shaking ? view.now[i].load() : -1.0f);
}

//==============================================================================
juce::TextLayout MooseqEditor::TipLook::layout (const juce::String& t, float width)
{
    juce::AttributedString s;
    s.append (t, ScreenText::font (18), juce::Colour (0xff7ffbe0));
    juce::TextLayout l;
    l.createLayout (s, width);
    return l;
}
juce::Rectangle<int> MooseqEditor::TipLook::getTooltipBounds (const juce::String& t, juce::Point<int> p, juce::Rectangle<int> area)
{
    const auto l = layout (t, 320);
    const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12;
    return juce::Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area);
}
void MooseqEditor::TipLook::drawTooltip (juce::Graphics& g, const juce::String& t, int w, int h)
{
    g.fillAll (juce::Colour (0xff08061a));
    g.setColour (juce::Colour (0xff7ffbe0));
    g.drawRect (0, 0, w, h, 1);
    layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 });
}

MooseqEditor::MooseqEditor (MooseqProcessor& p) : AudioProcessorEditor (p), panel (p), drawer (p),
      deviceMap (p, { 40, 130, 880, 384 }, { 40, 130, 880, 33 }), drawerMap (p, {}, {}), processor (p)
{
    setOpaque (true);
    tooltips.setLookAndFeel (&tipLook);
    addAndMakeVisible (panel);
    addChildComponent (drawer);
    panel.addChildComponent (deviceMap);
    drawer.addChildComponent (drawerMap);
    deviceMap.setBounds (panel.getLocalBounds());
    drawerMap.setBounds (drawer.getLocalBounds());
    deviceMap.onDone = drawerMap.onDone = [this] { startMapping (-1); };
    deviceMap.onClear = [this] { processor.clearModulator (mapping); };
    panel.screen.onCows = [this] (bool on) { processor.cows = on ? 1 : 0; remember ("cows", on ? 1 : 0); };
    drawer.screen.onMap = [this] (int m) { startMapping (m == mapping ? -1 : m); };
    panel.mod.onClick = [this] { openDrawer (! processor.modOpen); };

    for (int i = 0; i < DevicePanel::numLooks; ++i)
        panel.looks[(size_t) i].onClick = [this, i] { chooseLook (i + 1); };
    const auto step = [this] (int direction)
    {
        int i = 0;
        while (i < (int) std::size (sizes) - 1 && sizes[i] < size)
            ++i;
        chooseSize (sizes[juce::jlimit (0, (int) std::size (sizes) - 1, i + direction)]);
    };
    panel.smaller.onClick = [step] { step (-1); };
    panel.larger.onClick  = [step] { step (1); };
    panel.normal.onClick  = [this] { chooseSize (standardSize); };

    applySaved (true);
    startTimerHz (30);
    arrows.attach (*this);
    updates.attach (panel, panel.badge, panel.screen.getBounds(), face->typeface, "mooseq", "MOOSEQ", JucePlugin_VersionString);
    if (! processor.isMidiEffect())         // that one makes no sound of its own
    {
        hood.attach (panel, panel.badge, face->typeface, "MOOSEQ", JucePlugin_VersionString, processor.hood, [this] (const juce::String& name, const juce::String& value)
        {
            panel.screen.message (name, value);
            processor.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
            processor.history.poke();
        });
        updates.useHood (hood);
    }
}

void MooseqEditor::applySaved (bool jump)
{
    seenLoads = processor.loads;
    if (processor.look == 0)
        processor.look = remembered ("look", 1);
    if (processor.sizePercent == 0)
        processor.sizePercent = standardSize;

    panel.showLook (processor.look);
    panel.screen.showCows ((processor.cows < 0 ? remembered ("cows", 1) : processor.cows.load()) != 0);
    drawer.showLook (panel.currentLook());
    size = juce::jlimit (sizes[0], sizes[std::size (sizes) - 1], processor.sizePercent.load());

    const bool open = processor.modOpen;
    const float scale = (float) size / 100.0f;
    const auto place = juce::AffineTransform::scale (scale);
    panel.setTransform (place);
    drawer.setTransform (place.translated ((float) (DevicePanel::width + gap) * scale, 0.0f));
    drawer.setVisible (open);
    panel.mod.setToggleState (open, juce::dontSendNotification);
    setSize (juce::roundToInt ((float) (open ? DevicePanel::width + gap + MilkshakeDrawer::width : DevicePanel::width) * scale),
             juce::roundToInt (DevicePanel::height * scale));
    juce::ignoreUnused (jump);
}

void MooseqEditor::startMapping (int m)
{
    mapping = m;
    drawer.screen.showMapping (m);
    if (m < 0)
    {
        deviceMap.hide();
        drawerMap.hide();
        return;
    }

    // Same places as in DevicePanel::resized()
    const auto knob = [] (int target, juce::Point<int> centre, float radius, float reach)
    { return MapOverlay::Spot { target, juce::Rectangle<float> (2 * radius, 2 * radius).withCentre (centre.toFloat()), true, reach }; };
    const auto view = [] (int target, float x, float y, float w, float height)
    { return MapOverlay::Spot { target, { 40 + x, 130 + y, w, height }, false, 2 }; };

    using namespace copycow;
    deviceMap.show (m, { knob (targetGate, { 524, 619 }, 31, 9), knob (targetSwing, { 604, 619 }, 31, 6), knob (targetLength, { 292, 619 }, 31, 9), knob (targetOctave, { 194, 619 }, 31, 9),        // CLIMB moves octaves as well
                         knob (targetWild, { 96, 789 }, 38, 9), knob (targetMarbles, { 198, 789 }, 31, 9), knob (targetMemory, { 294, 789 }, 27, 9),
                         knob (targetDrunk, { 424, 789 }, 34, 9), knob (targetStoned, { 544, 789 }, 34, 9), knob (targetSpaced, { 664, 789 }, 34, 9),
                         view (targetNote, 180, 122, 694, 162), view (targetVelocity, 180, 288, 694, 53), view (targetChance, 5, 344, 870, 38) });
    std::vector<MapOverlay::Spot> spots;
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        spots.push_back (knob (firstRate + i, MilkshakeDrawer::rateCentre (i), MilkshakeDrawer::rateRadius, 3));
        spots.push_back (knob (firstDepth + i, MilkshakeDrawer::depthCentre (i), MilkshakeDrawer::depthRadius, 3));
    }
    drawerMap.show (m, std::move (spots));
}

/** The open device is wide. If it doesn't fit the screen, it opens smaller and goes back when it closes. */
void MooseqEditor::openDrawer (bool open)
{
    processor.modOpen = open;
    if (! open)
        startMapping (-1);
    if (open)
    {
        sizeWhenClosed = 0;
        int fits = size;
        if (const auto* display = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds()))
        {
            fits = sizes[0];
            for (int s : sizes)
                if (s <= size && (DevicePanel::width + gap + MilkshakeDrawer::width) * s / 100 <= display->userBounds.getWidth() - 20)
                    fits = s;
        }
        if (fits != size)
        {
            sizeWhenClosed = size;
            processor.sizePercent = fits;
        }
    }
    else if (sizeWhenClosed != 0)
    {
        processor.sizePercent = std::exchange (sizeWhenClosed, 0);
    }
    applySaved (true);
}

void MooseqEditor::chooseLook (int l)
{
    processor.look = l;
    remember ("look", l);
    panel.showLook (l);
    drawer.showLook (l);
}

void MooseqEditor::chooseSize (int percent)
{
    sizeWhenClosed = 0;
    processor.sizePercent = percent;
    applySaved (true);
}

void MooseqEditor::timerCallback()
{
    if (! juce::Component::isMouseButtonDownAnywhere())
        processor.syncShake();
    if (seenLoads != processor.loads)
        applySaved (false);
    panel.refresh (false);
    if (drawer.isVisible())
        drawer.refresh (false);
}
