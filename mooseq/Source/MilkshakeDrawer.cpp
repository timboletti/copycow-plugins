#include "MilkshakeDrawer.h"

using namespace copycow;
using P = MooseqProcessor;

namespace
{
    const juce::Colour back { 0xff08061a }, panel { 0xff33205f }, key { 0xff5b2f9c }, grid { 0xff3b2f78 }, pink { 0xffff3d8b }, blue { 0xff3a6cff },
                       cyan { 0xff7dffe6 }, yellow { 0xffffe45c }, label { 0xffff6ba6 }, violet { 0xffa795ff }, ring { 0xff7a5cff };
    constexpr float off = 0.004f;

    juce::String percent (float v) { return (v > 0 ? "+" : "") + juce::String (juce::roundToInt (v * 100.0f)); }
    juce::Image picture (int look)
    {
        if (look == 2) return juce::ImageCache::getFromMemory (BinaryData::shake_holz_jpg, BinaryData::shake_holz_jpgSize);
        if (look == 3) return juce::ImageCache::getFromMemory (BinaryData::shake_fell_jpg, BinaryData::shake_fell_jpgSize);
        return juce::ImageCache::getFromMemory (BinaryData::shake_metall_jpg, BinaryData::shake_metall_jpgSize);
    }
}

//============================================================================== display
ShakeScreen::ShakeScreen (MooseqProcessor& p) : processor (p)
{
    setTitle ("Milk-Shake");
    setOpaque (true);
    mods = p.readMods();
    name = p.shakes.currentName();
}

void ShakeScreen::show (Page p) { page = p; repaint(); }

void ShakeScreen::refresh()
{
    const auto now = processor.readMods();
    if (! juce::Component::isMouseButtonDownAnywhere())
        processor.syncShake();
    if (! ShakeBank::same (now, mods) || name != processor.shakes.currentName())
    {
        mods = now;
        name = processor.shakes.currentName();
        repaint();
    }

    if (mapping >= 0 && ++blink % 8 == 0)
        repaint (0, rows[5], getWidth(), rows[6] - rows[5]);

    const auto blocks = processor.view.blocks.load();
    const bool playing = blocks != lastBlocks && processor.view.playhead >= 0;
    lastBlocks = blocks;
    if (! playing)
        return;
    tracePosition = (tracePosition + 1) % (int) trace[0].size();
    bool any = false;
    for (size_t i = 0; i < trace.size(); ++i)
    {
        auto& last = trace[i][(size_t) tracePosition];
        last = processor.view.out[i].load();
        any = any || mods.on[i];
    }
    if (any && page == Page::modulators)
        repaint (left, rows[1], getWidth() - left, rows[2] - rows[1]);
}

juce::Rectangle<int> ShakeScreen::choiceArea (int i) const { const int w = getWidth() / 6; return { (i % 6) * w + 4, 34 + (i / 6) * 39, w - 8, 32 }; }
juce::Rectangle<int> ShakeScreen::nameArea() const { return { left + 38, 0, juce::roundToInt (ScreenText::width (name, 20)) + 6, rows[1] }; }

void ShakeScreen::paint (juce::Graphics& g)
{
    g.fillAll (back);
    if (page == Page::modulators)  paintModulators (g);
    else if (page == Page::table)  paintTable (g);
    else                           paintChoice (g);

    const auto clip = g.getClipBounds();
    g.setColour (juce::Colours::black.withAlpha (0.32f));
    for (int y = clip.getY() / 3 * 3; y < clip.getBottom(); y += 3)
        g.fillRect (clip.getX(), y, clip.getWidth(), 1);
}

/** Keys below a modulator: 0 ON, 1 MAP, 2 further targets */
static juce::Rectangle<int> keyArea (int m, int key)
{
    const int x = ShakeScreen::left + ShakeScreen::columnWidth * m;
    const int from[] = { 5, 40, 78 }, width[] = { 32, 34, 22 };
    return { x + from[key], ShakeScreen::rows[5] + 3, width[key], 24 };
}

void ShakeScreen::paintModulators (juce::Graphics& g) const
{
    const auto line = [] (int row) { return (float) (rows[row] + rows[row + 1]) / 2; };
    g.setColour (panel.withAlpha (0.7f));
    g.fillRect (0, 0, getWidth(), rows[1] - 2);
    ScreenText::draw (g, "PRESET", 7, line (0) - 1, 18, yellow);
    ScreenText::draw (g, "<", left + 16, line (0) - 1, 20, violet);
    ScreenText::draw (g, name, (float) nameArea().getX(), line (0) - 1, 20, yellow);
    ScreenText::draw (g, ">", (float) nameArea().getRight() + 8, line (0) - 1, 20, violet);

    g.setColour (panel.withAlpha (0.55f));
    g.fillRect (0, rows[1], left, getHeight() - rows[1]);
    const char* const heads[] = { "MOD", "SHAPE", "TIMING", "TARGET" };
    for (int i = 0; i < 4; ++i)
        ScreenText::draw (g, heads[i], 7, line (i + 1), 18, yellow);
    g.setColour (key);
    g.fillRect (5, rows[5] + 3, left - 10, 24);
    ScreenText::draw (g, "GRID", left / 2, line (5), 20, cyan, ScreenText::centre);

    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto& s = mods.slot[i];
        const bool on = mods.on[(size_t) i], active = on;
        const float alpha = active ? 1.0f : 0.42f;
        const int x = left + columnWidth * i;
        const juce::Rectangle<int> column { x + 2, rows[1] + 1, columnWidth - 5, rows[5] - rows[1] - 2 };
        g.setColour (panel.withAlpha (active ? 0.42f : 0.2f));
        g.fillRect (column);
        g.setColour (active ? ring : grid);
        g.fillRect (column.withHeight (2));

        const float text = (float) x + 8, right = (float) (x + columnWidth - 8), top = line (1) + 1;
        ScreenText::draw (g, juce::String (i + 1), text, top, 22, yellow.withAlpha (alpha));
        ScreenText::draw (g, (std::abs (s.depth) < off ? juce::String ("0") : percent (s.depth * (float) mods.range[(size_t) i])) + "%", right, top, 18, label.withAlpha (alpha), ScreenText::right);

        if (active)
        {
            juce::Path curve;
            const int points = (int) trace[0].size();
            float px = 0, py = 0;
            for (int k = 1; k <= points; ++k)
            {
                px = text + 13 + (std::abs (s.depth) * (float) mods.range[(size_t) i] > 0.99f ? 0.66f : 0.8f) * (float) k;
                py = top - 8.5f * trace[(size_t) i][(size_t) ((tracePosition + k) % points)];
                if (k == 1) curve.startNewSubPath (px, py); else curve.lineTo (px, py);
            }
            g.setColour (cyan);
            g.strokePath (curve, juce::PathStrokeType (1.3f));
            g.setColour (yellow);
            g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ px, py }));
        }

        ScreenText::draw (g, milkshake::kShapeNames[s.shape], text, line (2), 19, cyan.withAlpha (alpha));
        float after = text;
        if (s.shape != milkshake::Dice)
            after = ScreenText::draw (g, s.sync ? "SYNC" : "FREE", text, line (3), 18, label.withAlpha (alpha)) + 5;
        char rate[24];
        milkshake::rateText (s.rate, s.sync, s.shape, rate, sizeof rate);
        ScreenText::draw (g, juce::String (rate).toUpperCase(), after, line (3), 18, cyan.withAlpha (alpha));
        ScreenText::draw (g, targetNames[(size_t) s.target], text, line (4), 19, (active ? yellow : cyan).withAlpha (alpha));

        // The ON key stays readable while its modulator is dimmed
        const auto onKey = keyArea (i, 0), mapKey = keyArea (i, 1);
        g.setColour (on ? key : grid);
        if (on) g.fillRect (onKey); else g.drawRect (onKey, 1);
        ScreenText::draw (g, on ? "ON" : "OFF", (float) onKey.getCentreX(), (float) onKey.getCentreY(), 18, on ? juce::Colours::white : violet, ScreenText::centre);
        if (i == mapping)
        {
            g.setColour (blink / 8 % 2 == 0 ? pink : key);
            g.fillRect (mapKey);
        }
        else
        {
            g.setColour (ring);
            g.drawRect (mapKey, 1);
        }
        ScreenText::draw (g, "MAP", (float) mapKey.getCentreX(), (float) mapKey.getCentreY(), 18, i == mapping ? juce::Colours::white : cyan, ScreenText::centre);
        int more = 0;
        for (int t = 0; t < numTargets + 2; ++t)
            more += t != s.target && std::abs (s.extra[t]) >= off ? 1 : 0;
        if (more > 0)
            ScreenText::draw (g, "+" + juce::String (more), (float) keyArea (i, 2).getX(), (float) onKey.getCentreY(), 18, label);
    }
}

void ShakeScreen::paintTable (juce::Graphics& g) const
{
    g.setColour (panel.withAlpha (0.7f));
    g.fillRect (0.0f, 0.0f, (float) getWidth(), headHeight);
    g.setColour (key);
    g.fillRect (4, 3, tableLeft - 10, (int) headHeight - 5);
    ScreenText::draw (g, "BACK", tableLeft / 2 - 1, headHeight / 2, 18, cyan, ScreenText::centre);

    for (int t = 0; t < numTargets + 2; ++t)
        ScreenText::draw (g, targetNames[(size_t) t], tableLeft + fieldWidth * ((float) t + 0.5f), headHeight / 2, 17, yellow, ScreenText::centre);

    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto& s = mods.slot[i];
        const float y = headHeight + rowHeight * (float) i, middle = y + rowHeight / 2;
        ScreenText::draw (g, juce::String (i + 1) + " " + milkshake::kShapeNames[s.shape], 7, middle, 16, mods.on[(size_t) i] && mods.hasAmount (i) ? cyan : label.withAlpha (0.5f));
        for (int t = 0; t < numTargets + 2; ++t)
        {
            const float centre = tableLeft + fieldWidth * ((float) t + 0.5f), half = fieldWidth / 2 - 3, v = milkshake::amount (s, t);
            g.setColour (panel.withAlpha (0.35f));
            g.fillRect (centre - half, y + 1.5f, 2 * half, rowHeight - 3);
            if (std::abs (v) < off)
            {
                g.setColour (grid);
                g.fillRect (centre - 1.5f, middle - 1, 3.0f, 2.0f);
                continue;
            }
            g.setColour ((v > 0 ? pink : blue).withAlpha (mods.on[(size_t) i] ? 0.6f : 0.22f));
            g.fillRect (centre + juce::jmin (0.0f, v * half), y + 1.5f, std::abs (v) * half, rowHeight - 3);
            ScreenText::draw (g, percent (v * (float) mods.range[(size_t) i]), centre, middle, 16, t == s.target ? juce::Colour (0xfffff08c) : juce::Colours::white, ScreenText::centre);
        }
    }
}

void ShakeScreen::paintChoice (juce::Graphics& g) const
{
    g.setColour (panel.withAlpha (0.7f));
    g.fillRect (0, 0, getWidth(), 28);
    ScreenText::draw (g, "MOD " + juce::String (chosen + 1) + (page == Page::shapes ? " SHAPE" : " TARGET"), 12, 14, 22, yellow);
    ScreenText::draw (g, "CLOSE", (float) getWidth() - 12, 14, 22, label, ScreenText::right);
    const auto& s = mods.slot[chosen];
    for (int i = 0; i < numChoices(); ++i)
    {
        const auto area = choiceArea (i);
        if (i == (page == Page::shapes ? s.shape : s.target))
        {
            g.setColour (pink.withAlpha (0.55f));
            g.fillRect (area);
        }
        ScreenText::draw (g, page == Page::shapes ? milkshake::kShapeNames[i] : targetNames[(size_t) i], (float) area.getX() + 9, (float) area.getCentreY(), 22, cyan);
    }
}

//============================================================================== mouse
/** The parameter behind a field of the table. The first field of an idle modulator becomes its main target. */
juce::RangedAudioParameter* ShakeScreen::field (int m, int t, bool create)
{
    const auto now = processor.readMods();
    if (create && ! now.hasAmount (m))
        P::change (processor.modParameter (m, P::modTarget), (float) t);
    const bool main = juce::roundToInt (processor.readMods().slot[m].target) == t;
    return &processor.modParameter (m, main ? (int) P::modDepth : P::modTo + t);
}

void ShakeScreen::mouseMove (const juce::MouseEvent& e)
{
    const bool inTable = page == Page::table && e.x >= tableLeft && (float) e.y >= headHeight;
    setMouseCursor (inTable ? juce::MouseCursor::UpDownResizeCursor : juce::MouseCursor::PointingHandCursor);
}

void ShakeScreen::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    endDrag();

    if (page == Page::shapes || page == Page::targets)
    {
        for (int i = 0; i < numChoices(); ++i)
            if (choiceArea (i).contains (p))
            {
                if (page == Page::targets)
                    P::change (processor.modParameter (chosen, P::modTo + i), 0.0f);     // or it would count twice
                P::change (processor.modParameter (chosen, page == Page::shapes ? P::modShape : P::modTarget), (float) i);
                show (Page::modulators);
                return;
            }
        if (p.y < 28 && p.x > getWidth() - 80)
            show (Page::modulators);
        return;
    }

    if (page == Page::table)
    {
        const int m = (int) (((float) p.y - headHeight) / rowHeight), t = (int) ((float) (p.x - tableLeft) / fieldWidth);
        if ((float) p.y < headHeight)
        {
            if (p.x < tableLeft)
                show (Page::modulators);
            return;
        }
        if (p.x < tableLeft || m < 0 || m >= milkshake::kMods || t < 0 || t >= numTargets + 2)
            return;
        newField = std::abs (milkshake::amount (mods.slot[m], t)) < off;
        dragged = field (m, t, true);
        dragged->beginChangeGesture();
        dragStart = dragged->convertFrom0to1 (dragged->getValue());
        return;
    }

    if (p.y < rows[1])
    {
        if (p.x < left)                                        return;
        if (p.x < nameArea().getX() - 4)                       processor.selectShake (processor.shakes.index() - 1);
        else if (nameArea().contains (p))                      openPresetMenu();
        else if (p.x < nameArea().getRight() + 30)             processor.selectShake (processor.shakes.index() + 1);
        refresh();
        return;
    }
    if (p.x < left)
    {
        if (p.y >= rows[5])
            show (Page::table);
        return;
    }

    const int m = (p.x - left) / columnWidth;
    if (m >= milkshake::kMods)
        return;
    if (p.y >= rows[5])
    {
        if (keyArea (m, 0).contains (p))
        {
            const bool idle = ! mods.hasAmount (m);             // the first click makes it do something
            P::change (processor.modParameter (m, P::modOn), ! idle && mods.on[(size_t) m] ? 0.0f : 1.0f);
            if (idle)
                P::change (processor.modParameter (m, P::modDepth), 0.4f);
        }
        else if (keyArea (m, 1).contains (p) && onMap)         onMap (m);
        else if (keyArea (m, 2).contains (p))                  show (Page::table);
        refresh();
        return;
    }
    chosen = m;
    if (p.y < rows[3])       show (Page::shapes);
    else if (p.y >= rows[4]) show (Page::targets);
    else if (mods.slot[m].shape != milkshake::Dice)
        P::change (processor.modParameter (m, P::modSync), mods.slot[m].sync ? 0.0f : 1.0f);
    refresh();
}

void ShakeScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged == nullptr || e.getDistanceFromDragStartY() == 0)
        return;
    newField = false;
    const float v = juce::jlimit (-1.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / 110.0f);
    dragged->setValueNotifyingHost (dragged->convertTo0to1 (std::abs (v) < 0.03f ? 0.0f : std::round (v * 100.0f) / 100.0f));
    refresh();
}

void ShakeScreen::mouseUp (const juce::MouseEvent&)
{
    if (dragged != nullptr && newField)                        // a plain click into an empty field
        dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.4f));
    endDrag();
    refresh();
}

void ShakeScreen::mouseDoubleClick (const juce::MouseEvent&)
{
    // The second click of the pair is still held here
    if (page == Page::table && dragged != nullptr)
    {
        newField = false;
        dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.0f));
        endDrag();
        refresh();
    }
}

void ShakeScreen::endDrag()
{
    if (dragged != nullptr)
        dragged->endChangeGesture();
    dragged = nullptr;
    newField = false;
}

void ShakeScreen::openPresetMenu()
{
    processor.syncShake();
    const auto& bank = processor.shakes;
    juce::PopupMenu menu;
    for (int i = 0; i < ShakeBank::numFactory(); ++i)
        menu.addItem (i + 1, bank.at (i).name, true, i == bank.index());
    if (bank.size() > ShakeBank::numFactory())
        menu.addSectionHeader ("In this project");
    for (int i = bank.size(); --i >= ShakeBank::numFactory();)
        menu.addItem (i + 1, bank.at (i).name, true, i == bank.index());
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (nameArea())),
                        [safe = SafePointer<ShakeScreen> (this)] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->processor.selectShake (result - 1);
                        });
}

//============================================================================== range switch
RangeSwitch::RangeSwitch (juce::RangedAudioParameter& p)
    : parameter (p), numbers (juce::ImageCache::getFromMemory (BinaryData::prozent_png, BinaryData::prozent_pngSize)),
      attachment (p, [this] (float v) { position = juce::roundToInt (v); repaint(); })
{
    setTitle (p.getName (40));
    setTooltip ("Multiplies the effect of this modulator");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void RangeSwitch::paint (juce::Graphics& g)
{
    const auto bar = [&g] (float x0, float x1, float y, float radius, juce::Colour c)
    { g.setColour (c); g.fillRoundedRectangle (x0 - radius, y - radius, x1 - x0 + 2 * radius, 2 * radius, radius); };
    const float y = (float) getHeight() / 2, x0 = first, x1 = first + 3 * pitch, x = first + pitch * (float) position;
    bar (x0, x1, y + 0.7f, 4.3f, juce::Colours::white.withAlpha (0.35f));
    bar (x0, x1, y, 4.0f, juce::Colour (0xff161518));
    for (int i = 0; i < 4; ++i)
        bar (first + pitch * (float) i, first + pitch * (float) i, y, 0.9f, juce::Colour (0xff8a8890));
    bar (x - 1, x + 3, y + 1.5f, 5.0f, juce::Colours::black.withAlpha (0.35f));
    bar (x - 2, x + 2, y, 5.0f, juce::Colour (0xff0c0c0e));
    bar (x - 2, x + 2, y - 0.5f, 4.0f, juce::Colour (0xff4a4950));
    bar (x - 2, x + 2, y + 0.7f, 3.5f, juce::Colour (0xff2b2a2f));
    g.setColour (juce::Colour (0xfff6ecd0));
    g.fillRoundedRectangle (x - 0.9f, y - 3.4f, 1.8f, 6.8f, 0.9f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (numbers, 50, juce::roundToInt (y) - 7, 32, 14, 0, 28 * position, 64, 28);
}

void RangeSwitch::slide (float x) { attachment.setValueAsPartOfGesture ((float) juce::jlimit (0, 3, juce::roundToInt ((x - first) / pitch))); }
void RangeSwitch::mouseDown (const juce::MouseEvent& e)
{
    attachment.beginGesture();
    if (e.position.x > first + 3 * pitch + 8) attachment.setValueAsPartOfGesture ((float) ((position + 1) % 4));
    else                                      slide (e.position.x);
}
void RangeSwitch::mouseDrag (const juce::MouseEvent& e) { if (e.getDistanceFromDragStart() > 3) slide (e.position.x); }
void RangeSwitch::mouseUp (const juce::MouseEvent&)     { attachment.endGesture(); }

//============================================================================== drawer
MilkshakeDrawer::MilkshakeDrawer (MooseqProcessor& p)
    : screen (p), processor (p), housing (picture (1)),
      random ("Shake", BinaryData::shake_random_on_png, BinaryData::shake_random_on_pngSize, { -20.0f, -20.0f, 40.0f, 40.0f }),
      clear ("Clear", BinaryData::shake_clear_on_png, BinaryData::shake_clear_on_pngSize, { -20.0f, -20.0f, 40.0f, 40.0f })
{
    setOpaque (true);
    addAndMakeVisible (screen);
    const std::pair<const char*, int> lamps[] = {
        { BinaryData::shake_led0_png, BinaryData::shake_led0_pngSize }, { BinaryData::shake_led1_png, BinaryData::shake_led1_pngSize },
        { BinaryData::shake_led2_png, BinaryData::shake_led2_pngSize }, { BinaryData::shake_led3_png, BinaryData::shake_led3_pngSize },
        { BinaryData::shake_led4_png, BinaryData::shake_led4_pngSize }, { BinaryData::shake_led5_png, BinaryData::shake_led5_pngSize },
        { BinaryData::shake_led6_png, BinaryData::shake_led6_pngSize }, { BinaryData::shake_led7_png, BinaryData::shake_led7_pngSize } };

    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto n = (size_t) i;
        const auto number = juce::String (i + 1);
        rates[n]  = std::make_unique<DeviceKnob> ("Mod " + number + " Rate", rateRadius);
        depths[n] = std::make_unique<DeviceKnob> ("Mod " + number + " Depth", depthRadius);
        leds[n]   = std::make_unique<DeviceLed> (lamps[i].first, lamps[i].second);
        ranges[n] = std::make_unique<RangeSwitch> (p.modParameter (i, P::modRange));
        for (auto* c : std::initializer_list<juce::Component*> { leds[n].get(), rates[n].get(), depths[n].get(), ranges[n].get() })
            addAndMakeVisible (c);
        const auto attach = [&] (int part, juce::Slider& s)
        { return std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.state, p.modParameter (i, part).getParameterID(), s); };
        attachments[n] = attach (P::modRate, *rates[n]);
        attachments[n + milkshake::kMods] = attach (P::modDepth, *depths[n]);
        depths[n]->setDoubleClickReturnValue (true, 0.0);
    }
    random.setTooltip ("New modulators with a new name");
    clear.setTooltip ("All amounts to 0");
    random.onClick = [this] { processor.randomShake(); };
    clear.onClick  = [this] { processor.clearShake(); };
    addAndMakeVisible (random);
    addAndMakeVisible (clear);
    setSize (width, height);
}

void MilkshakeDrawer::resized()
{
    const auto centred = [] (int x, int y, int half) { return juce::Rectangle<int> (x - half, y - half, 2 * half, 2 * half); };
    screen.setBounds (40, 76, 880, 164);
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        rates[(size_t) i]->setBounds (centred (rateCentre (i).x, rateCentre (i).y, 18));
        depths[(size_t) i]->setBounds (centred (depthCentre (i).x, depthCentre (i).y, 26));
        leds[(size_t) i]->setBounds (centred (124 + 102 * i, 280, 24));
        ranges[(size_t) i]->setBounds (112 + 102 * i, 342, 86, 18);
    }
    random.setBounds (centred (786, 34, 40));
    clear.setBounds (centred (896, 34, 40));
}

void MilkshakeDrawer::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (housing, getLocalBounds().toFloat());
}

void MilkshakeDrawer::showLook (int look) { housing = picture (look); repaint(); }

void MilkshakeDrawer::refresh (bool jump)
{
    screen.refresh();
    const bool playing = processor.view.playhead >= 0;
    const auto mods = processor.readMods();
    for (size_t i = 0; i < leds.size(); ++i)
        leds[i]->update (playing && mods.on[i] && mods.hasAmount ((int) i) ? juce::jmin (1.0f, std::abs (processor.view.out[i].load())) : 0.0f, jump);
    random.update (jump);
    clear.update (jump);
}
