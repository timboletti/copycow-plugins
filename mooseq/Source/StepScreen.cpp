#include "StepScreen.h"
#include <BinaryData.h>

using namespace copycow;

namespace
{
    const juce::Colour back { 0xff08061a }, faint { 0xff1c1646 }, line { 0xff3b2f78 }, block { 0xff7b48c4 }, tab { 0xff5b2f9c },
                       violet { 0xffa795ff }, number { 0xff7d6cc8 }, pink { 0xffff6ba6 }, hot { 0xffff3d8b }, hotBack { 0xff3a1238 },
                       cyan { 0xff7dffe6 }, yellow { 0xffffe45c };

    constexpr float big = 22.0f, small = 17.0f, topY = 19.0f, bottomY = 208.0f, numberY = 189.0f;
    constexpr float nameX = 400.0f, valueStep = 146.0f;
    const char* const laneNames[] = { "NOTE", "VELOCITY", "LENGTH", "CHANCE" };
    const char* const valueNames[] = { "ARP", "RATE", "GATE", "SWING", "WILD", "MEMORY" };
    const char* const valueIds[] = { "arp", "rate", "gate", "swing", "wild", "memory" };

    /** With flats, as chords in pop and club music are usually written. Live's octaves: 60 = C3. */
    juce::String pitchName (int n, bool octave) { return juce::MidiMessage::getMidiNoteName (n, false, octave, 3); }

    int laneValue (const Step& s, StepScreen::Lane l)
    { return l == StepScreen::velocity ? s.velocity : l == StepScreen::length ? s.length : s.chance; }
    int laneMaximum (StepScreen::Lane l)
    { return l == StepScreen::velocity ? 127 : l == StepScreen::length ? 200 : 100; }
    int laneMinimum (StepScreen::Lane l)
    { return l == StepScreen::velocity ? 1 : l == StepScreen::length ? 5 : 0; }
}

StepScreen::StepScreen (MooseqProcessor& p)
    : processor (p), typeface (juce::Typeface::createSystemTypefaceFor (BinaryData::VT323Regular_ttf, BinaryData::VT323Regular_ttfSize))
{
    setTitle ("Steps");
    setOpaque (true);

    valueEditor.setTitle ("Value");
    valueEditor.setFont (font (big));
    valueEditor.setInputRestrictions (6, "0123456789.,");
    valueEditor.setIndents (0, 0);
    valueEditor.setBorder ({});
    valueEditor.setJustification (juce::Justification::centredLeft);
    for (auto [id, colour] : { std::pair { (int) juce::TextEditor::backgroundColourId, back }, { (int) juce::TextEditor::textColourId, cyan },
                               { (int) juce::TextEditor::highlightColourId, line }, { (int) juce::TextEditor::highlightedTextColourId, cyan },
                               { (int) juce::TextEditor::outlineColourId, juce::Colours::transparentBlack },
                               { (int) juce::TextEditor::focusedOutlineColourId, juce::Colours::transparentBlack },
                               { (int) juce::CaretComponent::caretColourId, pink } })
        valueEditor.setColour (id, colour);
    valueEditor.onReturnKey = [this] { closeValueEditor (true); };
    valueEditor.onEscapeKey = [this] { closeValueEditor (false); };
    valueEditor.onFocusLost = [this] { closeValueEditor (true); };
    addChildComponent (valueEditor);
}

//============================================================================== text
juce::Font StepScreen::font (float height) const
{
    // The size in the design is the em size. Without ligatures "off" stays readable.
    return juce::Font (juce::FontOptions (typeface).withPointHeight (height).withFeatureDisabled (juce::FontFeatureTag { "liga" }));
}

float StepScreen::textWidth (const juce::String& t, float height) const { return juce::GlyphArrangement::getStringWidth (font (height), t); }

void StepScreen::glowText (juce::Graphics& g, const juce::String& text, float x, float centreY, float height, juce::Colour colour, bool fromRight) const
{
    if (! g.clipRegionIntersects ({ 0, (int) (centreY - height * 0.5f), getWidth(), (int) height }))
        return;
    const auto f = font (height);
    if (fromRight)
        x -= textWidth (text, height);

    juce::GlyphArrangement glyphs;
    glyphs.addLineOfText (f, text, x, centreY + (f.getAscent() - f.getDescent()) * 0.5f);
    juce::Path path;
    glyphs.createPath (path);
    // Cheap phosphor glow
    g.setColour (colour.withMultipliedAlpha (0.12f));
    g.strokePath (path, juce::PathStrokeType (4.0f));
    g.setColour (colour);
    g.fillPath (path);
}

void StepScreen::plainText (juce::Graphics& g, const juce::String& text, juce::Rectangle<float> area, float height, juce::Colour colour, juce::Justification j) const
{
    g.setColour (colour);
    g.setFont (font (height));
    g.drawText (text, area, j, false);
}

void StepScreen::resized() { layoutTexts(); }

void StepScreen::layoutTexts()
{
    float x = 14.0f;
    for (int i = 0; i < numLanes; ++i)
    {
        const float w = textWidth (laneNames[i], big);
        laneAreas[(size_t) i] = juce::Rectangle<float> (x - 6.0f, 7.0f, w + 12.0f, 24.0f).toNearestInt();
        x += w + 24.0f;
    }
    previousArea = { (int) nameX - 8, 4, 26, 30 };
    const int nameWidth = juce::roundToInt (textWidth (content.name, big));
    nameArea = { (int) nameX + 18, 4, nameWidth + 4, 30 };
    nextArea = { nameArea.getRight(), 4, 26, 30 };
    const int holdWidth = juce::roundToInt (textWidth ("HOLD OFF", big));
    holdArea = { getWidth() - 14 - holdWidth, 4, holdWidth + 8, 30 };
    lockArea = juce::Rectangle<float> (gridLeft, gridBottom + 1.0f, columnWidth * numSteps, 20.0f).toNearestInt();
    for (int i = 0; i < 6; ++i)
        valueAreas[(size_t) i] = { 8 + (int) valueStep * i, 198, (int) valueStep - 8, 22 };
}

//============================================================================== state
void StepScreen::setLane (Lane l)
{
    lane = l;
    repaint();
}

juce::Rectangle<float> StepScreen::columnArea (int c) const { return { gridLeft + columnWidth * (float) c, gridTop, columnWidth, gridBottom - gridTop }; }

void StepScreen::repaintColumn (int c)
{
    // Marbles glow a little beyond their column
    if (c >= 0)
        repaint (columnArea (c).expanded (4.0f, 4.0f).withBottom (198.0f).getSmallestIntegerContainer());
}

void StepScreen::refresh()
{
    const auto& view = processor.view;
    const auto blocks = view.blocks.load (std::memory_order_acquire);
    idleTicks = blocks != lastBlocks ? 0 : idleTicks + 1;
    lastBlocks = blocks;
    const bool active = idleTicks < 15;

    Content c;
    c.pattern = processor.bank.steps();
    c.name = processor.bank.currentName();
    c.marbleMode = processor.state.getRawParameterValue ("marble")->load() > 0.5f;
    c.hold = processor.state.getRawParameterValue ("hold")->load() > 0.5f;
    c.dimmed = processor.state.getRawParameterValue ("bypass")->load() > 0.5f || (active && view.bypassed);
    c.marbles = c.marbleMode && active && ! c.dimmed;
    c.playhead = active ? view.playhead.load() : -1;

    const int style = juce::roundToInt (processor.state.getRawParameterValue ("arp")->load());
    c.arp = style != 0;
    c.skip = processor.state.getRawParameterValue ("skip")->load() > 0.5f;

    // The chord, and which pitch each row stands for
    HeldNotes held;
    const uint64_t bits[] = { view.heldLow.load(), view.heldHigh.load() };
    juce::StringArray names;
    for (int n = 0; n < 128; ++n)
        if ((bits[n / 64] >> (n % 64) & 1) != 0)
        {
            MidiIn e;
            e.note = n;
            e.value = 100;
            held.handle (e);
            names.addIfNotAlreadyThere (pitchName (n, false));
        }
    if (names.size() > 5)
    {
        names.removeRange (4, names.size());
        names.add ("..");
    }
    c.chord = names.isEmpty() ? juce::String ("PLAY A CHORD") : names.joinIntoString (" ");
    for (int d = 0; d < numDegrees; ++d)
        c.pitches[(size_t) d] = ArpEngine::pitchOf (held, d);

    // While playing, the engine knows best; otherwise work the melody out here
    if (active && c.arp)
        for (size_t i = 0; i < c.pattern.size(); ++i)
            c.pattern[i] = Step::unpack (view.base[i].load (std::memory_order_relaxed));
    else
        applyStyle (c.pattern, (Style) style, held, {});
    const bool moving = c.marbles || (active && ! c.dimmed && view.shaking);
    for (size_t i = 0; i < c.heard.size(); ++i)
        c.heard[i] = moving ? Step::unpack (view.steps[i].load (std::memory_order_relaxed)) : c.pattern[i];
    marbleShare = c.marbles ? (float) view.marbles.load() / (float) numSteps : 0.0f;

    c.values[0] = styleNames[(size_t) style];
    c.values[1] = processor.state.getParameter ("rate")->getCurrentValueAsText();
    for (size_t i = 2; i < 6; ++i)
        c.values[i] = juce::String (juce::roundToInt (processor.state.getRawParameterValue (valueIds[i])->load())) + "%";

    // Compare and repaint as little as possible
    const auto strip = [this] (float y, int h) { repaint (0, (int) y - h / 2, getWidth(), h); };
    if (c.dimmed != content.dimmed || c.skip != content.skip)
        repaint();
    if (c.name != content.name || c.chord != content.chord || c.hold != content.hold)
        strip (topY, 34);
    if (c.values != content.values || c.marbleMode != content.marbleMode)
        strip (bottomY, 24);
    if (c.pitches != content.pitches && lane == note)
        repaint (0, (int) gridTop, (int) gridLeft, (int) (gridBottom - gridTop));
    for (int i = 0; i < numSteps; ++i)
        if (c.pattern[(size_t) i] != content.pattern[(size_t) i] || c.heard[(size_t) i] != content.heard[(size_t) i])
            repaintColumn (i);
    if (c.playhead != content.playhead)
    {
        repaintColumn (c.playhead);
        repaintColumn (content.playhead);
    }

    const bool newName = c.name != content.name;
    content = c;
    if (newName)
        layoutTexts();
}

//============================================================================== drawing
void StepScreen::paintNotes (juce::Graphics& g, int i) const
{
    const auto area = columnArea (i);
    const auto cell = [&] (int degree)
    { return juce::Rectangle<float> (area.getX(), gridBottom - rowHeight * (float) (degree + 1), columnWidth, rowHeight).reduced (5.0f, 3.5f); };

    const auto& original = content.pattern[(size_t) i];
    const auto& heard = content.heard[(size_t) i];
    const bool moved = heard.degree != original.degree;

    if (original.degree >= 0)
    {
        if (moved)
        {
            g.setColour (tab);
            g.drawRoundedRectangle (cell (original.degree), 3.0f, 1.5f);
        }
        else
        {
            // Quieter and less likely steps are paler
            const float strength = 0.45f + 0.55f * (float) heard.velocity / 127.0f * (0.4f + 0.6f * (float) heard.chance / 100.0f);
            g.setColour (i == content.playhead ? hot : block.withMultipliedAlpha (juce::jlimit (0.35f, 1.0f, strength * 1.15f)));
            g.fillRoundedRectangle (cell (original.degree), 3.0f);
        }
    }

    if (moved && heard.degree >= 0)
    {
        const auto centre = cell (heard.degree).getCentre();
        const float r = 9.0f;
        if (original.degree >= 0)
        {
            g.setColour (yellow.withAlpha (0.45f));
            g.drawLine ({ cell (original.degree).getCentre(), centre }, 1.5f);
        }
        g.setGradientFill (juce::ColourGradient (yellow.withAlpha (0.5f), centre, yellow.withAlpha (0.0f), centre.translated (r * 2.0f, 0), true));
        g.fillEllipse (juce::Rectangle<float> (r * 4, r * 4).withCentre (centre));
        g.setColour (yellow);
        g.fillEllipse (juce::Rectangle<float> (r * 2, r * 2).withCentre (centre));
        g.setColour (juce::Colours::white.withAlpha (0.85f));
        g.fillEllipse (centre.x - r * 0.55f, centre.y - r * 0.6f, r * 0.5f, r * 0.45f);
    }
}

void StepScreen::paintBar (juce::Graphics& g, int i) const
{
    const auto& original = content.pattern[(size_t) i];
    const auto& heard = content.heard[(size_t) i];
    const auto area = columnArea (i).reduced (6.0f, 0);
    const auto top = [&] (const Step& s) { return gridBottom - 1.0f - (gridBottom - gridTop - 4.0f) * (float) laneValue (s, lane) / (float) laneMaximum (lane); };

    if (heard.degree >= 0)
    {
        const bool now = i == content.playhead;
        const bool marble = heard != original;
        g.setColour (now ? hot : block);
        g.fillRect (area.withTop (top (heard)).withBottom (gridBottom - 1.0f));
        g.setColour (now || marble ? yellow : cyan);
        g.fillRect (area.withTop (top (heard)).withHeight (2.0f));
    }
    else if (original.degree >= 0)
    {
        g.setColour (tab);          // the marbles have silenced this one
        g.drawRect (area.withTop (top (original)).withBottom (gridBottom - 1.0f), 1.5f);
    }
}

void StepScreen::paintGrid (juce::Graphics& g) const
{
    if (content.playhead >= 0)
    {
        g.setColour (hotBack);
        g.fillRect (columnArea (content.playhead));
    }

    g.setColour (faint);
    const int rows = lane == note ? numDegrees : 4;
    for (int r = 1; r < rows; ++r)
        g.fillRect (gridLeft, gridTop + (gridBottom - gridTop) * (float) r / (float) rows, columnWidth * numSteps, 1.0f);
    for (int c = 1; c < numSteps; ++c)
    {
        g.setColour (c % 4 == 0 ? line : faint);
        g.fillRect (gridLeft + columnWidth * (float) c, gridTop, 1.0f, gridBottom - gridTop);
    }
    g.setColour (line);
    g.drawRect (juce::Rectangle<float> (gridLeft, gridTop, columnWidth * numSteps, gridBottom - gridTop), 1.0f);

    if (g.clipRegionIntersects ({ 0, 0, (int) gridLeft - 4, getHeight() }))
    {
        if (lane == note)
        {
            for (int d = 0; d < numDegrees; ++d)
                plainText (g, content.pitches[(size_t) d] >= 0 ? pitchName (content.pitches[(size_t) d], true) : juce::String (d + 1),
                           { 0, gridBottom - rowHeight * (float) (d + 1), gridLeft - 8.0f, rowHeight }, small, violet, juce::Justification::centredRight);
        }
        else
        {
            const juce::String unit = lane == velocity ? "" : "%";
            plainText (g, juce::String (laneMaximum (lane)) + unit, { 0, gridTop, gridLeft - 8.0f, 16 }, small, violet, juce::Justification::centredRight);
            plainText (g, "0", { 0, gridBottom - 16.0f, gridLeft - 8.0f, 16 }, small, violet, juce::Justification::centredRight);
        }
    }

    for (int i = 0; i < numSteps; ++i)
    {
        if (! g.clipRegionIntersects (columnArea (i).expanded (12.0f, 4.0f).withBottom (198.0f).toNearestInt()))
            continue;
        if (lane == note) paintNotes (g, i);
        else              paintBar (g, i);

        const juce::Point<float> c { gridLeft + columnWidth * ((float) i + 0.5f), numberY };
        if (content.pattern[(size_t) i].locked)
        {
            g.setColour (cyan);
            g.fillRoundedRectangle (c.x - 6.0f, c.y - 2.0f, 12.0f, 9.0f, 2.0f);
            juce::Path bow;
            bow.addCentredArc (c.x, c.y - 2.5f, 4.0f, 5.0f, 0.0f, -juce::MathConstants<float>::halfPi, juce::MathConstants<float>::halfPi, true);
            g.strokePath (bow, juce::PathStrokeType (2.0f));
        }
        else
        {
            plainText (g, juce::String (i + 1), juce::Rectangle<float> (columnWidth, 18.0f).withCentre (c), small,
                       (i == content.playhead ? hot : number).withMultipliedAlpha (content.skip && content.pattern[(size_t) i].degree < 0 ? 0.3f : 1.0f), juce::Justification::centred);
        }
    }

    // While dragging bars, say the number
    if (drag == Drag::bars && lastColumn >= 0 && content.pattern[(size_t) lastColumn].degree >= 0)
    {
        const auto area = columnArea (lastColumn).withHeight (18.0f);
        g.setColour (back.withAlpha (0.8f));
        g.fillRect (area.reduced (4.0f, 1.0f));
        plainText (g, juce::String (laneValue (content.pattern[(size_t) lastColumn], lane)), area, small, juce::Colours::white, juce::Justification::centred);
    }
}

void StepScreen::paint (juce::Graphics& g)
{
    g.fillAll (back);

    for (int i = 0; i < numLanes; ++i)
    {
        const auto area = laneAreas[(size_t) i].toFloat();
        if (i == lane)
        {
            g.setColour (tab);
            g.fillRect (area);
        }
        glowText (g, laneNames[i], area.getX() + 6.0f, topY, big, i == lane ? juce::Colours::white : violet);
    }

    glowText (g, "<", nameX, topY, big, violet);
    glowText (g, content.name, nameX + 18.0f, topY, big, yellow);
    glowText (g, ">", (float) nextArea.getX() + 6.0f, topY, big, violet);
    glowText (g, content.hold ? "HOLD ON" : "HOLD OFF", (float) holdArea.getX(), topY, big, content.hold ? cyan : violet);
    glowText (g, content.chord, (float) holdArea.getX() - 18.0f, topY, big, content.pitches[0] < 0 ? pink : cyan, true);

    if (g.clipRegionIntersects ({ 0, (int) gridTop - 4, getWidth(), 160 }))
        paintGrid (g);

    for (int i = 0; i < 6; ++i)
    {
        // WILD and MEMORY do nothing on FIX
        const float alpha = i >= 4 && ! content.marbleMode ? 0.42f : 1.0f;
        const float x = 14.0f + valueStep * (float) i;
        glowText (g, valueNames[i], x, bottomY, big, pink.withAlpha (alpha));
        if (editedValue != i)
            glowText (g, content.values[(size_t) i], x + textWidth (juce::String (valueNames[i]) + " ", big), bottomY, big, cyan.withAlpha (alpha));
    }

    const auto clip = g.getClipBounds();
    g.setColour (juce::Colours::black.withAlpha (0.32f));
    for (int y = clip.getY() / 3 * 3; y < clip.getBottom(); y += 3)
        g.fillRect (clip.getX(), y, clip.getWidth(), 1);

    if (content.dimmed)
        g.fillAll (juce::Colour (0xff05040e).withAlpha (0.65f));

    for (int i = 0; i < 6; ++i)     // shadow of the frame
    {
        g.setColour (juce::Colours::black.withAlpha (0.58f * (1.0f - (float) i / 6.0f)));
        g.drawRect (getLocalBounds().reduced (i), 1);
    }
}

//============================================================================== mouse
int StepScreen::columnAt (float x) const { return juce::jlimit (0, numSteps - 1, (int) ((x - gridLeft) / columnWidth)); }

bool StepScreen::isClickable (juce::Point<int> p) const
{
    for (auto& a : laneAreas)  if (a.contains (p)) return true;
    for (auto& a : valueAreas) if (a.contains (p)) return true;
    return previousArea.contains (p) || nameArea.contains (p) || nextArea.contains (p) || holdArea.contains (p) || lockArea.contains (p);
}

void StepScreen::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.getPosition();
    const bool inGrid = columnArea (0).withRight (columnArea (numSteps - 1).getRight()).contains (e.position);
    setMouseCursor (isClickable (p) ? juce::MouseCursor::PointingHandCursor
                    : inGrid ? (lane == note ? juce::MouseCursor::CrosshairCursor : juce::MouseCursor::UpDownResizeCursor)
                             : juce::MouseCursor::NormalCursor);
    setTooltip (lockArea.contains (p) ? "Lock: marbles and RANDOM leave this step alone"
                : holdArea.contains (p) ? "Keeps the chord playing after you let go"
                : nameArea.contains (p) ? "All patterns" : juce::String());
}

void StepScreen::mouseDown (const juce::MouseEvent& e)
{
    drag = Drag::none;
    clickedNote = -1;
    const auto p = e.getPosition();
    if (! columnArea (0).withRight (columnArea (numSteps - 1).getRight()).contains (e.position))
    {
        for (int i = 0; i < numLanes; ++i)
            if (laneAreas[(size_t) i].contains (p))
                setLane ((Lane) i);

        if (lockArea.contains (p))
        {
            auto s = processor.bank.steps();
            auto& step = s[(size_t) columnAt (e.position.x)];
            step.locked = ! step.locked;
            processor.editPattern (s);
            refresh();
        }
        return;
    }

    lastColumn = columnAt (e.position.x);
    lastY = e.position.y;
    if (lane == note && content.arp)
    {
        drag = Drag::mute;
        muting = processor.bank.steps()[(size_t) lastColumn].degree >= 0;
        muteStep (lastColumn, muting);
        return;
    }
    if (lane == note)
    {
        const int degree = juce::jlimit (0, numDegrees - 1, (int) ((gridBottom - e.position.y) / rowHeight));
        drag = Drag::paintNotes;
        // On an existing note: a plain click removes it, dragging moves on from it.
        if (processor.bank.steps()[(size_t) lastColumn].degree == degree)
        {
            clickedNote = degree;
            return;
        }
    }
    else
    {
        drag = Drag::bars;
    }
    applyDrag (e.position);
}

void StepScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (drag == Drag::none)
        return;
    if (drag == Drag::mute)
    {
        // Fast drags skip columns
        for (const int target = columnAt (e.position.x); lastColumn != target;)
        {
            lastColumn += target > lastColumn ? 1 : -1;
            muteStep (lastColumn, muting);
        }
        return;
    }
    if (clickedNote >= 0)
    {
        if (columnAt (e.position.x) == lastColumn && (int) ((gridBottom - e.position.y) / rowHeight) == clickedNote)
            return;                         // still the same cell: not a drag yet
        clickedNote = -1;
    }
    applyDrag (e.position);
}

void StepScreen::muteStep (int c, bool off)
{
    auto s = processor.bank.steps();
    auto& degree = s[(size_t) c].degree;
    if ((degree < 0) == off)
        return;
    if (off)
        parked[(size_t) c] = degree;
    degree = off ? -1 : parked[(size_t) c];
    processor.editPattern (s);
    refresh();
}

void StepScreen::applyDrag (juce::Point<float> p)
{
    // Fast drags skip columns; fill them in along the line.
    const int target = columnAt (p.x), from = lastColumn;
    const float startY = lastY;
    auto s = processor.bank.steps();

    for (int c = from;; c += target > from ? 1 : -1)
    {
        const float y = target == from ? p.y : startY + (p.y - startY) * (float) std::abs (c - from) / (float) std::abs (target - from);
        auto& step = s[(size_t) c];

        if (drag == Drag::paintNotes)
            step.degree = juce::jlimit (0, numDegrees - 1, (int) ((gridBottom - y) / rowHeight));
        else if (step.degree >= 0)
        {
            const float share = (gridBottom - y) / (gridBottom - gridTop - 4.0f);
            const int v = juce::jlimit (laneMinimum (lane), laneMaximum (lane), juce::roundToInt (share * (float) laneMaximum (lane)));
            (lane == velocity ? step.velocity : lane == length ? step.length : step.chance) = v;
        }
        if (c == target)
            break;
    }

    repaintColumn (lastColumn);
    lastColumn = target;
    lastY = p.y;
    processor.editPattern (s);
    refresh();
    repaintColumn (lastColumn);
}

void StepScreen::mouseUp (const juce::MouseEvent& e)
{
    if (drag != Drag::none)
    {
        if (clickedNote >= 0)
        {
            auto s = processor.bank.steps();
            s[(size_t) lastColumn].degree = -1;
            processor.editPattern (s);
            clickedNote = -1;
        }
        drag = Drag::none;
        repaintColumn (lastColumn);
        refresh();
        return;
    }
    const auto p = e.getPosition();
    if (e.mouseWasDraggedSinceMouseDown() || ! isClickable (p))
        return;

    auto& bank = processor.bank;
    if (previousArea.contains (p))     processor.selectPattern ((bank.index() + bank.size() - 1) % bank.size());
    else if (nextArea.contains (p))    processor.selectPattern ((bank.index() + 1) % bank.size());
    else if (nameArea.contains (p))    openPatternMenu();
    else if (holdArea.contains (p))
    {
        auto* h = processor.state.getParameter ("hold");
        h->beginChangeGesture();
        h->setValueNotifyingHost (h->getValue() > 0.5f ? 0.0f : 1.0f);
        h->endChangeGesture();
    }
    else if (valueAreas[0].contains (p)) openListMenu (0);
    else if (valueAreas[1].contains (p)) openListMenu (1);
    else
        for (int i = 2; i < 6; ++i)
            if (valueAreas[(size_t) i].contains (p))
                openValueEditor (i);
    refresh();
}

//============================================================================== menus and typing
void StepScreen::openPatternMenu()
{
    const auto& bank = processor.bank;
    const int current = bank.index();
    juce::PopupMenu menu;
    for (auto& group : patterns::groups())
    {
        juce::PopupMenu sub;
        for (int i = group.first; i < group.first + group.count; ++i)
            sub.addItem (i + 1, bank.name (i), true, i == current);
        menu.addSubMenu (group.title, sub, true, nullptr, current >= group.first && current < group.first + group.count);
    }
    if (bank.size() > PatternBank::numFactory())
        menu.addSectionHeader ("In this project");
    for (int i = bank.size() - 1; i >= PatternBank::numFactory(); --i)
        menu.addItem (i + 1, bank.name (i), true, i == current);

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (nameArea)),
                        [safe = SafePointer<StepScreen> (this)] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->processor.selectPattern (result - 1);
                        });
}

void StepScreen::openListMenu (int index)
{
    auto* p = dynamic_cast<juce::AudioParameterChoice*> (processor.state.getParameter (valueIds[index]));
    juce::PopupMenu menu;
    for (int i = 0; i < p->choices.size(); ++i)
        menu.addItem (i + 1, p->choices[i], true, i == p->getIndex());

    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (valueAreas[(size_t) index])),
                        [p, safe = SafePointer<StepScreen> (this)] (int result)
                        {
                            if (safe == nullptr || result == 0)
                                return;
                            p->beginChangeGesture();
                            p->setValueNotifyingHost (p->convertTo0to1 ((float) (result - 1)));
                            p->endChangeGesture();
                        });
}

void StepScreen::openValueEditor (int index)
{
    closeValueEditor (true);
    editedValue = index;
    const int x = 14 + (int) valueStep * index + juce::roundToInt (textWidth (juce::String (valueNames[index]) + " ", big));
    valueEditor.setBounds (x, 197, 60, 22);
    valueEditor.setText (content.values[(size_t) index].upToFirstOccurrenceOf ("%", false, false), false);
    valueEditor.setVisible (true);
    valueEditor.grabKeyboardFocus();
    valueEditor.selectAll();
    repaint();
}

void StepScreen::closeValueEditor (bool accept)
{
    if (editedValue < 0)
        return;
    const int index = std::exchange (editedValue, -1);
    const auto text = valueEditor.getText().replaceCharacter (',', '.');
    valueEditor.setVisible (false);
    repaint();

    if (accept && text.containsAnyOf ("0123456789"))
    {
        auto* p = processor.state.getParameter (valueIds[index]);
        p->beginChangeGesture();
        p->setValueNotifyingHost (p->convertTo0to1 (juce::jlimit (0.0f, 100.0f, text.getFloatValue())));
        p->endChangeGesture();
    }
}
