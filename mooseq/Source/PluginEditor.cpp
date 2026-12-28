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
    setTooltip ("MILK-SHAKE: modulators that move the knobs");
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
      arp ("Arp", 38.0f), rate ("Rate", 38.0f), climb ("Climb", 27.0f), gate ("Gate", 27.0f), swing ("Swing", 27.0f), wild ("Wild", 50.0f), marbles ("Marbles", 36.0f), memory ("Memory", 27.0f),
      skip ("Skip Muted", MOOSEQ_IMAGE (skip_on), { -28.0f, -28.0f, 56.0f, 56.0f }),
      drunk ("Drunk", MOOSEQ_IMAGE (drunk_on), { -34.0f, -46.0f, 68.0f, 88.0f }),
      stoned ("Stoned", MOOSEQ_IMAGE (stoned_on), { -34.0f, -46.0f, 68.0f, 88.0f }),
      spaced ("Spaced Out", MOOSEQ_IMAGE (spaced_on), { -34.0f, -46.0f, 68.0f, 88.0f }),
      keep ("Keep", MOOSEQ_IMAGE (keep_on), { -34.0f, -34.0f, 68.0f, 68.0f }),
      random ("Random", MOOSEQ_IMAGE (random_on), { -34.0f, -34.0f, 68.0f, 68.0f })
{
    setOpaque (true);

    arp.setTooltip ("The way through the herd");
    rate.setTooltip ("How fast they eat");
    climb.setTooltip ("Octaves to climb");
    wild.setTooltip ("Swaps the food and makes the moods stronger");
    marbles.setTooltip ("How many notes the marbles knock somewhere else");
    memory.setTooltip ("How much of the last round comes back. 100 %: always the same");
    skip.setTooltip ("Leaves out empty places: odd loops");
    drunk.setTooltip ("Staggers around the beat, and the wrong cow sings");
    stoned.setTooltip ("Late, forgetful, hangs on one note");
    spaced.setTooltip ("Jumps octaves and leaves echoes");
    keep.setTooltip ("Repeats the round you just heard");
    random.setTooltip ("Tips a new bucket onto the belt");
    random.onClick = [this] { processor.randomise(); screen.closeList(); };

    struct KnobSpec { const char* id; const char* title; DeviceKnob* knob; };
    const KnobSpec knobs[] = { { "order", "ARP", &arp }, { "rate", "RATE", &rate }, { "climb", "CLIMB", &climb }, { "gate", "GATE", &gate }, { "swing", "SWING", &swing }, { "wild", "WILD", &wild }, { "marbles", "MARBLES", &marbles }, { "memory", "MEMORY", &memory } };
    for (size_t i = 0; i < knobAttachments.size(); ++i)
    {
        const auto k = knobs[i];
        knobAttachments[i] = std::make_unique<State::SliderAttachment> (p.state, k.id, *k.knob);
        auto* parameter = p.state.getParameter (k.id);
        k.knob->setDoubleClickReturnValue (true, parameter->convertFrom0to1 (parameter->getDefaultValue()));
        k.knob->onValueChange = [this, k]
        {
            if (! ready || ! k.knob->isMouseOverOrDragging (true))
                return;
            const auto v = k.knob->getValue();
            const int n = juce::roundToInt (v);
            screen.message (k.title, k.knob == &arp ? juce::String (copycow::orderNames[(size_t) n])
                                   : k.knob == &rate ? juce::String (copycow::divisions[(size_t) n].name)
                                   : k.knob == &climb ? juce::String (n) + " OCT" : juce::String (n) + "%");
        };
    }
    struct SwitchSpec { const char* id; const char* title; const char* on; DeviceButton* button; };
    const SwitchSpec switches[] = { { "skip", "SKIP MUTED", "ON", &skip }, { "drunk", "DRUNK", "HIC", &drunk }, { "stoned", "STONED", "DUDE", &stoned }, { "spaced", "SPACED OUT", "WOW", &spaced }, { "keep", "KEEP", "THIS ROUND", &keep } };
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
    for (auto* c : std::initializer_list<juce::Component*> { &arp, &rate, &climb, &gate, &swing, &wild, &marbles, &memory, &skip, &drunk, &stoned, &spaced, &mod, &badge, &keep, &random, &smaller, &larger, &normal })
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
    screen.setBounds (40, 130, HerdScreen::width, HerdScreen::height);
    arp.setBounds (centred (112, 602, 44));
    rate.setBounds (centred (232, 602, 44));
    skip.setBounds (centred (352, 602, 50));
    climb.setBounds (centred (112, 696, 33));
    gate.setBounds (centred (232, 696, 33));
    swing.setBounds (centred (352, 696, 33));
    wild.setBounds (centred (512, 628, 56));
    marbles.setBounds (centred (628, 600, 42));
    memory.setBounds (centred (628, 696, 33));
    drunk.setBounds (centred (718, 602, 60));
    stoned.setBounds (centred (798, 602, 60));
    spaced.setBounds (centred (884, 602, 60));
    keep.setBounds (centred (752, 698, 60));
    random.setBounds (centred (852, 698, 60));

    badge.setBounds (690, 26, 230, 66);
    mod.setBounds (872, 752, 56, 66);
    normal.setBounds (44, 768, 48, 34);
    smaller.setBounds (centred (108, 785, 16));
    larger.setBounds (centred (140, 785, 16));
    for (int i = 0; i < numLooks; ++i)
        looks[(size_t) i].setBounds (centred (483 + 32 * i, 785, 16));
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
    for (auto* b : { &skip, &drunk, &stoned, &spaced, &keep, &random })
        b->update (jump);

    const auto& view = processor.view;
    const bool shaking = view.shaking && view.playhead >= 0;
    DeviceKnob* const moved[] = { &gate, &swing, &wild, &marbles, &memory };
    for (size_t i = 0; i < std::size (moved); ++i)
        moved[i]->showModulated (shaking ? view.now[i].load() : -1.0f);
}

//==============================================================================
MooseqEditor::MooseqEditor (MooseqProcessor& p) : AudioProcessorEditor (p), panel (p), drawer (p),
      deviceMap (p, { 40, 130, 880, 384 }, { 40, 130, 880, 33 }), drawerMap (p, {}, {}), processor (p)
{
    setOpaque (true);
    addAndMakeVisible (panel);
    addChildComponent (drawer);
    panel.addChildComponent (deviceMap);
    drawer.addChildComponent (drawerMap);
    deviceMap.setBounds (panel.getLocalBounds());
    drawerMap.setBounds (drawer.getLocalBounds());
    deviceMap.onDone = drawerMap.onDone = [this] { startMapping (-1); };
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
    updates.attach (panel, panel.badge, panel.screen.getBounds(), face->typeface, "mooseq", "MOOSEQ", JucePlugin_VersionString);
}

void MooseqEditor::applySaved (bool jump)
{
    seenLoads = processor.loads;
    if (processor.look == 0)
        processor.look = remembered ("look", 1);
    if (processor.sizePercent == 0)
        processor.sizePercent = standardSize;

    panel.showLook (processor.look);
    drawer.showLook (panel.currentLook());
    size = juce::jlimit (sizes[0], sizes[std::size (sizes) - 1], processor.sizePercent.load());

    const bool open = processor.modOpen;
    const float scale = (float) size / 100.0f;
    const auto place = juce::AffineTransform::scale (scale);
    panel.setTransform (place);
    drawer.setTransform (place.translated (0.0f, (float) (DevicePanel::height + gap) * scale));
    drawer.setVisible (open);
    panel.mod.setToggleState (open, juce::dontSendNotification);
    setSize (juce::roundToInt (DevicePanel::width * scale),
             juce::roundToInt ((float) (open ? DevicePanel::height + gap + MilkshakeDrawer::height : DevicePanel::height) * scale));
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
    deviceMap.show (m, { knob (targetGate, { 232, 696 }, 27, 9), knob (targetSwing, { 352, 696 }, 27, 9), knob (targetWild, { 512, 628 }, 50, 9), knob (targetMarbles, { 628, 600 }, 36, 9), knob (targetMemory, { 628, 696 }, 27, 9),
                         knob (targetOctave, { 112, 696 }, 27, 9),        // CLIMB moves octaves as well
                         view (targetNote, 6, 40, 868, 150), view (targetVelocity, 28, 286, 824, 54), view (targetChance, 24, 346, 832, 34) });
    const int next = (m + 1) % milkshake::kMods;
    drawerMap.show (m, { knob (numTargets, MilkshakeDrawer::rateCentre (next), MilkshakeDrawer::rateRadius, 3),
                         knob (numTargets + 1, MilkshakeDrawer::depthCentre (next), MilkshakeDrawer::depthRadius, 3) });
}

/** The open device is tall. If it doesn't fit the screen, it opens smaller and goes back when it closes. */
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
                if (s <= size && (DevicePanel::height + gap + MilkshakeDrawer::height) * s / 100 <= display->userBounds.getHeight() - 60)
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
