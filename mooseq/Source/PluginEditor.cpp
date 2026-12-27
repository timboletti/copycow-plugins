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
      arp ("Arp", 40.0f), rate ("Rate", 29.0f), gate ("Gate", 40.0f), swing ("Swing", 29.0f), wild ("Wild", 54.0f), memory ("Memory", 40.0f),
      marble ("Marble", MOOSEQ_IMAGE (marble_on), { -34.0f, -48.0f, 68.0f, 94.0f }),
      skip ("Skip Muted", MOOSEQ_IMAGE (skip_on), { -22.0f, -22.0f, 44.0f, 44.0f }),
      keep ("Keep", MOOSEQ_IMAGE (keep_on), { -45.0f, -45.0f, 90.0f, 90.0f }),
      random ("Random", MOOSEQ_IMAGE (random_on), { -45.0f, -45.0f, 90.0f, 90.0f }),
      leds { DeviceLed { MOOSEQ_IMAGE (led0) }, DeviceLed { MOOSEQ_IMAGE (led1) }, DeviceLed { MOOSEQ_IMAGE (led2) }, DeviceLed { MOOSEQ_IMAGE (led3) },
             DeviceLed { MOOSEQ_IMAGE (led4) }, DeviceLed { MOOSEQ_IMAGE (led5) }, DeviceLed { MOOSEQ_IMAGE (led6) }, DeviceLed { MOOSEQ_IMAGE (led7) } }
{
    setOpaque (true);

    marble.setToggleable (true);
    marble.setClickingTogglesState (true);
    skip.setToggleable (true);
    skip.setClickingTogglesState (true);
    keep.onClick   = [this] { processor.keep(); };
    random.onClick = [this] { processor.randomise(); };
    keep.setTooltip ("Makes what you hear your pattern");
    random.setTooltip ("New pattern with a new name");
    arp.setTooltip ("Order of the notes. DRAWN plays them as drawn");
    skip.setTooltip ("Leaves out the steps that are off");
    wild.setTooltip ("How many steps the marbles take over");
    memory.setTooltip ("How much of the last round comes back");

    const std::pair<const char*, juce::Slider*> knobs[] = { { "arp", &arp }, { "rate", &rate }, { "gate", &gate }, { "swing", &swing }, { "wild", &wild }, { "memory", &memory } };
    for (size_t i = 0; i < knobAttachments.size(); ++i)
        knobAttachments[i] = std::make_unique<State::SliderAttachment> (p.state, knobs[i].first, *knobs[i].second);
    marbleAttachment = std::make_unique<State::ButtonAttachment> (p.state, "marble", marble);
    skipAttachment = std::make_unique<State::ButtonAttachment> (p.state, "skip", skip);
    badge.setMouseCursor (juce::MouseCursor::NormalCursor);

    addAndMakeVisible (screen);
    for (auto& l : leds)
        addAndMakeVisible (l);
    for (auto* c : std::initializer_list<juce::Component*> { &arp, &rate, &gate, &swing, &wild, &memory, &marble, &skip, &mod, &badge, &keep, &random, &smaller, &larger, &normal })
        addAndMakeVisible (c);
    for (auto& l : looks)
        addAndMakeVisible (l);

    setSize (width, height);
    refresh (true);
}

void DevicePanel::resized()
{
    const auto centred = [] (int x, int y, int half) { return juce::Rectangle<int> (x - half, y - half, 2 * half, 2 * half); };

    // Same coordinates as design/layout_mooseq.json
    screen.setBounds (40, 130, 880, 220);
    arp.setBounds (centred (82, 487, 46));
    rate.setBounds (centred (180, 487, 35));
    gate.setBounds (centred (278, 487, 46));
    swing.setBounds (centred (372, 487, 35));
    marble.setBounds (centred (460, 487, 80));
    wild.setBounds (centred (566, 472, 60));
    memory.setBounds (centred (676, 487, 46));
    keep.setBounds (centred (780, 487, 110));
    random.setBounds (centred (884, 487, 110));
    skip.setBounds (centred (262, 417, 40));
    for (int i = 0; i < (int) leds.size(); ++i)
        leds[(size_t) i].setBounds (centred (640 + 36 * i, 418, 40));

    badge.setBounds (690, 26, 230, 66);
    mod.setBounds (872, 588, 56, 66);
    normal.setBounds (44, 604, 48, 34);
    smaller.setBounds (centred (108, 621, 16));
    larger.setBounds (centred (140, 621, 16));
    for (int i = 0; i < numLooks; ++i)
        looks[(size_t) i].setBounds (centred (483 + 32 * i, 621, 16));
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
    screen.refresh();
    const float lit = screen.marbleAmount() * (float) leds.size();
    for (int i = 0; i < (int) leds.size(); ++i)
        leds[(size_t) i].update (juce::jlimit (0.0f, 1.0f, lit - (float) i), jump);
    for (auto* b : { &marble, &skip, &keep, &random })
        b->update (jump);

    const auto& view = processor.view;
    const bool shaking = view.shaking && view.playhead >= 0;
    DeviceKnob* const moved[] = { &gate, &swing, &wild, &memory };
    for (size_t i = 0; i < std::size (moved); ++i)
        moved[i]->showModulated (shaking ? view.now[i].load() : -1.0f);
}

//==============================================================================
MooseqEditor::MooseqEditor (MooseqProcessor& p) : AudioProcessorEditor (p), panel (p), drawer (p),
      deviceMap (p, { 40, 130, 880, 220 }, { 40, 326, 880, 24 }), drawerMap (p, {}, {}), processor (p)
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
    const auto view = [this] (int target, StepScreen::Lane lane)
    { return MapOverlay::Spot { target, (panel.screen.laneArea (lane) + panel.screen.getPosition()).toFloat(), false, 2 }; };

    using namespace copycow;
    deviceMap.show (m, { knob (targetGate, { 278, 487 }, 40, 9), knob (targetSwing, { 372, 487 }, 29, 9), knob (targetWild, { 566, 472 }, 54, 9), knob (targetMemory, { 676, 487 }, 40, 9),
                         // LENGTH does the same as GATE
                         view (targetNote, StepScreen::note), view (targetVelocity, StepScreen::velocity), view (targetGate, StepScreen::length), view (targetChance, StepScreen::chance) });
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
    if (seenLoads != processor.loads)
        applySaved (false);
    panel.refresh (false);
    if (drawer.isVisible())
        drawer.refresh (false);
}
