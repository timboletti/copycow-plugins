#include "MilkshakeDrawer.h"

using namespace copycow;
using P = MooseqProcessor;

namespace
{
    const juce::Colour dark { 0xff08061a }, plum { 0xff33205f }, purple { 0xff5b2f9c }, grid { 0xff3b2f78 }, pink { 0xffff3d8b }, blue { 0xff3a6cff },
                       mint { 0xff7dffe6 }, yellow { 0xffffe45c }, rose { 0xffff6ba6 }, violet { 0xff7a5cff };
    constexpr float off = 0.004f;
    enum Align { left, centre, right };

    /** y is the baseline. */
    void text (juce::Graphics& g, const juce::String& t, float x, float y, juce::Colour c, float size, Align align = left)
    {
        const float w = align == left ? 0.0f : ScreenText::width (t, size);
        g.setFont (ScreenText::font (size));
        g.setColour (c);
        g.drawSingleLineText (t, juce::roundToInt (align == centre ? x - w / 2 : align == right ? x - w : x), juce::roundToInt (y));
    }
    juce::String percent (int v) { return (v > 0 ? "+" : "") + juce::String (v) + "%"; }
    juce::Image picture (int look)
    {
        if (look == 2) return juce::ImageCache::getFromMemory (BinaryData::shake_holz_jpg, BinaryData::shake_holz_jpgSize);
        if (look == 3) return juce::ImageCache::getFromMemory (BinaryData::shake_fell_jpg, BinaryData::shake_fell_jpgSize);
        return juce::ImageCache::getFromMemory (BinaryData::shake_metall_jpg, BinaryData::shake_metall_jpgSize);
    }
    const char* const shapeTips[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.",
                                      "Wanders smoothly to random values.", "Follows how hard you play the keys.", "Jumps up on every key and falls back.", "Rolls a new value on every step." };
}

//============================================================================== display
ShakeScreen::ShakeScreen (MooseqProcessor& p) : processor (p)
{
    setTitle ("Milk-Shake");
    setOpaque (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

void ShakeScreen::refresh()
{
    const auto m = processor.readMods();
    const bool playing = processor.view.playhead >= 0;
    if (playing)
    {
        tracePosition = (tracePosition + 1) % points;
        const auto now = (size_t) ((tracePosition + points - 1) % points);
        for (size_t i = 0; i < trace.size(); ++i)
        {
            const auto& s = m.slot[i];
            const float v = processor.view.out[i].load();
            wave[i][now] = v;
            trace[i][now] = m.on[i] ? juce::jlimit (-1.0f, 1.0f, v * std::abs (s.depth) * (float) s.range) : 0.0f;
        }
    }
    if (playing || isMouseOverOrDragging() || ++nap % 5 == 0)       // nothing moves: a few times a second is enough
        repaint();
}

int ShakeScreen::choiceAt (juce::Point<float> p) { return p.y < 34 ? -1 : (int) ((p.y - 34) / choice) * 2 + (p.x > width / 2.0f ? 1 : 0); }

void ShakeScreen::paint (juce::Graphics& g)
{
    g.fillAll (dark);
    const auto m = processor.readMods();
    if (page == Page::modulators)  paintModulators (g, m);
    else if (page == Page::table)  paintTable (g, m);
    else                           paintChoice (g, m);
    g.setColour (juce::Colours::black.withAlpha (0.3f));
    for (int y = 0; y < height; y += 3)
        g.fillRect (0, y, width, 1);
}

void ShakeScreen::paintModulators (juce::Graphics& g, const ModSet& m) const
{
    // The ready-made ones and yours, behind the name
    const auto name = processor.shakes.currentName();
    const float wide = ScreenText::width (name, 19), size = wide > 138 ? 19 * 138 / wide : 19.0f;
    text (g, name, 10, 21, yellow, size);
    juce::Path arrow;
    const float x0 = 10 + juce::jmin (138.0f, wide) + 7;
    arrow.addTriangle (x0, 13, x0 + 8, 13, x0 + 4, 18);
    g.setColour (mint);
    g.fillPath (arrow);
    g.setColour (purple);
    g.fillRect (width - 58, 5, 52, 21);
    text (g, "GRID", width - 32, 21, mint, 19, centre);

    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto n = (size_t) i;
        const auto& s = m.slot[i];
        const float y = rowY (i), edge = width - 9.0f;
        const bool on = m.on[n];
        const float alpha = on ? 1.0f : 0.42f;
        g.setColour (plum.withAlpha (on ? 0.42f : 0.2f));
        g.fillRect (4.0f, y + 2, width - 8.0f, pitch - 4);
        g.setColour ((on ? violet : grid).withAlpha (0.9f));
        g.fillRect (4.0f, y + 2, width - 8.0f, 1.5f);

        if (i == mapping)                       // the one that looks for its targets
        {
            g.setColour (juce::Colours::white);
            g.drawRect (juce::Rectangle<float> (3, y + 1, width - 6.0f, pitch - 2), 2.0f);
        }

        // Dim: the whole shape. Bright: what arrives of it
        const bool up = milkshake::isUnipolar (s.shape);
        const float centreY = y + middle, sign = s.depth < 0 ? -1.0f : 1.0f, zero = up ? centreY + sign * amp : centreY, tall = up ? 2 * amp : amp;
        g.setColour (juce::Colour (0xff0b0820).withAlpha (0.75f));
        g.fillRect (curveLeft - 2, y + 5, curveRight - curveLeft + 6, 2 * amp + 6);
        g.setColour (violet.withAlpha (0.3f * alpha));
        for (float x = curveLeft; x < curveRight; x += 7)
            g.fillRect (x, zero - (up ? sign : 0.5f), 3.0f, 1.0f);
        juce::Path full, bright, fill;
        float x = 0, at = 0;
        fill.startNewSubPath (curveLeft, zero);
        for (int k = 0; k < points; ++k)
        {
            const auto q = (size_t) ((tracePosition + k) % points);
            x = curveLeft + (curveRight - curveLeft) * (float) k / (float) (points - 1);
            at = juce::jlimit (centreY - amp, centreY + amp, zero - sign * trace[n][q] * tall);
            const float whole = zero - sign * wave[n][q] * tall;
            if (k == 0) { full.startNewSubPath (x, whole); bright.startNewSubPath (x, at); }
            else        { full.lineTo (x, whole); bright.lineTo (x, at); }
            fill.lineTo (x, at);
        }
        fill.lineTo (curveRight, zero);
        fill.closeSubPath();
        g.setColour (violet.withAlpha (0.55f * alpha));
        g.strokePath (full, juce::PathStrokeType (1.2f));
        if (on)
        {
            g.setColour (mint.withAlpha (0.16f));
            g.fillPath (fill);
            g.setColour (mint);
            g.strokePath (bright, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
            g.setColour (yellow.withAlpha (0.3f));
            g.fillEllipse (x - 6, at - 6, 12, 12);
            g.setColour (yellow);
            g.fillEllipse (x - 3.2f, at - 3.2f, 6.4f, 6.4f);
        }

        text (g, juce::String (i + 1), 10, y + 21, yellow.withAlpha (alpha), 22);
        int more = 0;
        for (int t = 0; t < allTargets; ++t)
            more += t != s.target && std::abs (milkshake::amount (s, t)) >= off ? 1 : 0;
        if (more > 0)
            text (g, "+" + juce::String (more), 7, y + 60, rose, 17);
        text (g, percent (juce::roundToInt (s.depth * 100) * s.range), edge, y + 21, rose.withAlpha (alpha), 19, right);
        char rate[32];
        milkshake::rateText (s.rate, s.sync, s.shape, rate, sizeof rate);
        const bool dice = s.shape == milkshake::Dice;
        if (! dice)
            text (g, s.sync ? "SYNC" : "FREE", edge, y + 41, rose.withAlpha (0.8f * alpha), 17, right);
        text (g, dice ? "1 STEP" : rate, edge, y + (dice ? 50 : 61), mint.withAlpha (alpha), 19, right);

        // One line: ON, MAP, target, shape
        const juce::Rectangle<float> onKey (8, y + 72, 28, 18), mapKey (40, y + 72, 34, 18);
        const float base = y + 86;
        g.setColour (on ? purple : grid);
        if (on) g.fillRect (onKey); else g.drawRect (onKey, 1.0f);
        text (g, on ? "ON" : "OFF", onKey.getCentreX(), base, on ? juce::Colours::white : juce::Colour (0xff9a8fd0), 18, centre);
        if (i == mapping)
        {
            g.setColour (juce::Colours::white);
            g.fillRect (mapKey);
        }
        else
        {
            g.setColour (violet);
            g.drawRect (mapKey, 1.0f);
        }
        text (g, "MAP", mapKey.getCentreX(), base, i == mapping ? dark : mint, 18, centre);
        const bool busy = m.hasAmount (i);
        if (busy)
        {
            const auto c = clearKey (i);
            const auto middleOf = c.getCentre();
            g.setColour (c.contains (getMouseXYRelative().toFloat()) ? juce::Colours::white : rose);
            g.drawRect (c, 1.0f);
            g.drawLine (middleOf.x - 4, middleOf.y - 4, middleOf.x + 4, middleOf.y + 4, 2);
            g.drawLine (middleOf.x - 4, middleOf.y + 4, middleOf.x + 4, middleOf.y - 4, 2);
        }
        const juce::String aim (targetNames[(size_t) s.target]);
        const float from = busy ? 99.0f : 81.0f, room = edge - ScreenText::width (milkshake::kShapeNames[s.shape], 18) - 5 - from, wide2 = ScreenText::width (aim, 18);
        text (g, aim, from, base, (on ? yellow : mint).withAlpha (alpha), wide2 > room ? 18 * room / wide2 : 18.0f);
        text (g, milkshake::kShapeNames[s.shape], edge, base, mint.withAlpha (alpha), 18, right);
    }
}

/** Columns are the modulators, rows the targets. The bars rise and fall like the hand that drags them. */
void ShakeScreen::paintTable (juce::Graphics& g, const ModSet& m) const
{
    g.setColour (plum.withAlpha (0.7f));
    g.fillRect (3.0f, 3.0f, width - 6.0f, head - 4);
    g.setColour (purple);
    g.fillRect (5.0f, 5.0f, tableLeft - 10, head - 8);
    text (g, "BACK", tableLeft / 2, 20, mint, 18, centre);
    for (int i = 0; i < milkshake::kMods; ++i)
        text (g, juce::String (i + 1), tableLeft + ((float) i + 0.5f) * column, 20, m.on[(size_t) i] ? yellow : juce::Colour (0xffb06f9c), 19, centre);
    const float rowH = targetHeight();
    for (int t = 0; t < allTargets; ++t)
    {
        const float y = head + (float) t * rowH, mid = y + rowH / 2, half = rowH / 2 - 1.5f;
        text (g, targetNames[(size_t) t], 7, mid + 4.5f, t < numTargets ? mint : rose, 14);
        for (int i = 0; i < milkshake::kMods; ++i)
        {
            const auto& s = m.slot[i];
            const float a = milkshake::amount (s, t), x = tableLeft + (float) i * column + 1, w = column - 2;
            g.setColour (plum.withAlpha (0.35f));
            g.fillRect (x, y + 1.5f, w, 2 * half);
            if (std::abs (a) < off)
            {
                g.setColour (juce::Colour (0xff6a5bb0));
                g.fillRect (x + w / 2 - 1.5f, mid - 1, 3.0f, 2.0f);
                continue;
            }
            g.setColour ((a > 0 ? pink : blue).withAlpha (m.on[(size_t) i] ? 0.75f : 0.25f));
            g.fillRect (x, a > 0 ? mid - a * half : mid, w, std::abs (a) * half);
            text (g, juce::String (std::abs (juce::roundToInt (a * 100) * s.range)), x + w / 2 + 0.5f, mid + 4.5f, t == s.target ? juce::Colour (0xfffff08c) : juce::Colours::white, 14, centre);
        }
    }
}

void ShakeScreen::paintChoice (juce::Graphics& g, const ModSet& m) const
{
    const auto& s = m.slot[chosen];
    text (g, "MOD " + juce::String (chosen + 1) + (page == Page::targets ? " TARGET" : page == Page::shapes ? " SHAPE" : " TIME"), 10, 22, yellow, 20);
    text (g, "CLOSE", width - 10, 22, mint, 20, right);
    const int now = page == Page::targets ? s.target : page == Page::shapes ? s.shape : s.sync ? milkshake::noteIndex (s.rate) : -1;
    for (int i = 0; i < numChoices(); ++i)
    {
        const float w = width / 2.0f, x = (float) (i % 2) * w, y = 36 + (float) (i / 2) * choice;
        if (i == now)
        {
            g.setColour (pink.withAlpha (0.55f));
            g.fillRect (x + 5, y, w - 9, choice - 6);
        }
        text (g, page == Page::targets ? targetNames[(size_t) i] : page == Page::shapes ? milkshake::kShapeNames[i] : milkshake::kNoteNames[i], x + 11, y + 22, i == now ? juce::Colours::white : mint, 20);
    }
}

juce::String ShakeScreen::getTooltip()
{
    return isMouseButtonDown() || mapping >= 0 ? juce::String() : tipAt (getMouseXYRelative().toFloat());
}
juce::String ShakeScreen::tipAt (juce::Point<float> p) const
{
    static const char* const moves[] = { "Moves the melody to other notes of the chord.", "Louder and softer.", "Longer and shorter notes.", "More and less swing.", "Leaves steps out: only downwards it does something.", "How often WILD swaps food.", "Jumps by octaves.",
                                         "How many notes MARBLES moves.", "How much MEMORY brings back.", "How drunk it is.", "How stoned it is.", "How spaced out it is.", "How many notes the figure has." };
    const auto m = processor.readMods();
    if (page == Page::shapes || page == Page::targets || page == Page::times)
    {
        const int i = choiceAt (p);
        if (i < 0)              return p.x > width - 70 ? "Back without changing anything." : "";
        if (i >= numChoices())  return {};
        if (page == Page::times)  return "Runs at this speed, in time with the song. T means triplet.";
        if (page == Page::shapes) return shapeTips[i];
        return i < numTargets ? juce::String (moves[i]) : "Changes the " + juce::String (i < firstDepth ? "speed" : "depth") + " of modulator " + juce::String ((i - numTargets) % milkshake::kMods + 1) + ".";
    }
    if (page == Page::table)
        return p.y < head ? (p.x < tableLeft ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.")
             : p.x < tableLeft ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click clears it.";
    if (p.y < head)
        return p.x > width - 60 ? "Shows every modulator and every target in one table." : "Click for ready-made modulations and the ones you made in this project.";
    const int i = (int) ((p.y - head) / pitch);
    if (i >= milkshake::kMods)
        return {};
    const auto& s = m.slot[i];
    const float y = p.y - rowY (i);
    if (y < lower)
    {
        if (p.x < curveRight + 6)          return juce::String (shapeTips[s.shape]) + " The bright curve is what it does, the dim one its full shape. Click for more shapes.";
        if (y < 25)                        return "How far it moves the target. Click for the table with all targets.";
        if (s.shape == milkshake::Dice)    return "Rolls on every step, so it has no speed.";
        return y < 45 ? "SYNC follows the song, FREE does not. Click to switch." : "Its speed. Click for the list of all note values.";
    }
    return p.x < 39 ? "This modulator on or off." : p.x < 78 ? "Click MAP, then click what you want to move. White is what it moves already, another click lets go. Shift adds more, Esc cancels."
         : m.hasAmount (i) && p.x < 97 ? "Clears only this modulator. The others stay."
         : p.x < 156 ? "What it moves. Click to pick something else." : "Its shape. Click to pick another one.";
}

//============================================================================== mouse
void ShakeScreen::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    const auto m = processor.readMods();
    dragged = nullptr;

    if (page == Page::shapes || page == Page::targets || page == Page::times)
    {
        const int i = choiceAt (p);
        if (i < 0)
        {
            if (p.x > width - 70)
                page = back;
        }
        else if (i < numChoices())
        {
            if (page == Page::times)
            {
                P::change (processor.modParameter (chosen, P::modSync), 1);
                P::change (processor.modParameter (chosen, P::modRate), (float) i / (float) (milkshake::kNumNotes - 1));
            }
            else
            {
                if (page == Page::targets)
                    P::change (processor.modParameter (chosen, P::modTo + i), 0.0f);     // or it would count twice
                P::change (processor.modParameter (chosen, page == Page::shapes ? P::modShape : P::modTarget), (float) i);
            }
            page = back;
        }
        repaint();
        return;
    }

    if (page == Page::table)
    {
        const int i = (int) ((p.x - tableLeft) / column), t = (int) ((p.y - head) / targetHeight());
        if (p.x < tableLeft)
        {
            if (p.y < head)
                page = Page::modulators;
        }
        else if (i < milkshake::kMods && p.y < head)
        {
            back = Page::table;
            open (Page::shapes, i);
        }
        else if (i < milkshake::kMods && t < allTargets)
        {
            // The first field of an idle modulator becomes its main target
            if (! m.hasAmount (i))
                P::change (processor.modParameter (i, P::modTarget), (float) t);
            const bool main = ! m.hasAmount (i) || m.slot[i].target == t;
            dragged = &processor.modParameter (i, main ? (int) P::modDepth : P::modTo + t);
            dragged->beginChangeGesture();
            dragStart = dragged->convertFrom0to1 (dragged->getValue());
            moved = false;
        }
        repaint();
        return;
    }

    if (p.y < head)
    {
        if (p.x > width - 62)
            page = Page::table;
        else
            openPresetMenu();
        repaint();
        return;
    }
    const int i = (int) ((p.y - head) / pitch);
    if (i >= milkshake::kMods)
        return;
    const float y = p.y - rowY (i);
    back = Page::modulators;
    if (y < lower)
    {
        if (p.x < curveRight + 6)                          open (Page::shapes, i);
        else if (y < 25)                                   page = Page::table;
        else if (m.slot[i].shape == milkshake::Dice)       {}
        else if (y < 45)                                   P::change (processor.modParameter (i, P::modSync), m.slot[i].sync ? 0.0f : 1.0f);
        else                                               open (Page::times, i);
    }
    else if (p.x < 39)
    {
        const bool idle = ! m.hasAmount (i);               // the first click makes it do something
        P::change (processor.modParameter (i, P::modOn), ! idle && m.on[(size_t) i] ? 0.0f : 1.0f);
        if (idle)
            P::change (processor.modParameter (i, P::modDepth), 0.4f);
    }
    else if (p.x < 78)
    {
        if (onMap)
            onMap (i);
    }
    else if (m.hasAmount (i) && p.x < 97)
        processor.clearModulator (i);
    else
        open (p.x < 156 ? Page::targets : Page::shapes, i);
    repaint();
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
    menu.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (juce::Rectangle<int> (6, 4, 160, 24))),
                        [safe = SafePointer<ShakeScreen> (this)] (int result)
                        {
                            if (safe != nullptr && result > 0)
                                safe->processor.selectShake (result - 1);
                        });
}

void ShakeScreen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged == nullptr || (! moved && std::abs (e.getDistanceFromDragStartY()) <= 2))
        return;
    moved = true;
    const float v = juce::jlimit (-1.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / 90.0f);
    dragged->setValueNotifyingHost (dragged->convertTo0to1 (std::abs (v) < 0.03f ? 0.0f : std::round (v * 100.0f) / 100.0f));
    repaint();
}

void ShakeScreen::mouseUp (const juce::MouseEvent&)
{
    if (dragged != nullptr)
    {
        if (! moved && std::abs (dragged->convertFrom0to1 (dragged->getValue())) < off)      // a plain click into an empty field
            dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.4f));
        dragged->endChangeGesture();
    }
    dragged = nullptr;
    repaint();
}

void ShakeScreen::mouseDoubleClick (const juce::MouseEvent&)
{
    // The second click of the pair is still held here
    if (page == Page::table && dragged != nullptr)
    {
        dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.0f));
        dragged->endChangeGesture();
        dragged = nullptr;
        repaint();
    }
}

//============================================================================== range switch
RangeSwitch::RangeSwitch (juce::RangedAudioParameter& p)
    : numbers (juce::ImageCache::getFromMemory (BinaryData::prozent_png, BinaryData::prozent_pngSize)),
      parameter (p), attachment (p, [this] (float v) { position = juce::roundToInt (v); repaint(); })
{
    setTitle (p.getName (40));
    setTooltip ("Multiplies DEPTH: up to four times stronger.");
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
    attachment.sendInitialUpdate();
}

void RangeSwitch::paint (juce::Graphics& g)
{
    const auto bar = [&g] (float x, float a, float b, float r, juce::Colour c) { g.setColour (c); g.fillRoundedRectangle (x - r, a - r, 2 * r, b - a + 2 * r, r); };
    const auto cap = [&g] (float x, float y, float w, float h, float r, juce::Colour c) { g.setColour (c); g.fillRoundedRectangle (x - w / 2, y - h / 2, w, h, r); };
    const float x = (float) getWidth() / 2, y = bottom - notch * (float) position, end = bottom - 3 * notch;
    bar (x + 0.7f, end, bottom, 4.3f, juce::Colours::white.withAlpha (0.35f));
    bar (x, end, bottom, 4, juce::Colour (0xff161518));
    for (int i = 0; i < 4; ++i)
        bar (x, bottom - notch * (float) i, bottom - notch * (float) i, 0.9f, juce::Colour (0xff8a8890));
    cap (x + 1, y + 1.5f, 15, 11, 4.5f, juce::Colours::black.withAlpha (0.35f));
    cap (x, y, 15, 10.5f, 4.5f, juce::Colour (0xff0c0c0e));
    cap (x, y - 0.5f, 13, 8, 3.5f, juce::Colour (0xff4a4950));
    cap (x, y + 0.7f, 12.5f, 6.5f, 3, juce::Colour (0xff2b2a2f));
    if (arrowOn)
    {
        juce::Path line;
        line.addRoundedRectangle (x - 3.75f, y - 0.9f, 7.5f, 1.8f, 0.9f);
        copycow::ArrowKeys::glow (g, line, 1.8f);
    }
    else
        cap (x, y, 7.5f, 1.8f, 0.9f, juce::Colour (0xfff6ecd0));
    g.setOpacity (1.0f);
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (numbers, juce::roundToInt (x) - 16, 62, 32, 14, 0, 28 * position, 64, 28);
}

void RangeSwitch::slide (float y) { attachment.setValueAsPartOfGesture ((float) juce::jlimit (0, 3, juce::roundToInt ((bottom - y) / notch))); }
void RangeSwitch::mouseDown (const juce::MouseEvent& e)
{
    attachment.beginGesture();
    if (e.position.y > 57) attachment.setValueAsPartOfGesture ((float) ((position + 1) % 4));
    else                   slide (e.position.y);
}
void RangeSwitch::mouseDrag (const juce::MouseEvent& e) { if (e.getDistanceFromDragStart() > 3) slide (e.position.y); }
void RangeSwitch::mouseUp (const juce::MouseEvent&)     { attachment.endGesture(); }

//============================================================================== drawer
MilkshakeDrawer::MilkshakeDrawer (MooseqProcessor& p)
    : screen (p), processor (p), housing (picture (1)),
      random ("Shake", BinaryData::shake_random_on_png, BinaryData::shake_random_on_pngSize, { -20.0f, -20.0f, 40.0f, 40.0f }),
      clear ("Clear", BinaryData::shake_clear_on_png, BinaryData::shake_clear_on_pngSize, { -20.0f, -20.0f, 40.0f, 40.0f })
{
    setOpaque (true);
    addAndMakeVisible (screen);
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto n = (size_t) i;
        const auto number = juce::String (i + 1);
        rates[n]  = std::make_unique<DeviceKnob> ("Mod " + number + " Rate", rateRadius);
        depths[n] = std::make_unique<DeviceKnob> ("Mod " + number + " Depth", depthRadius);
        rates[n]->setTooltip ("Its speed. In SYNC it locks to note values, in FREE it runs on its own.");
        depths[n]->setTooltip ("How far the target moves. In the middle nothing moves, left of it goes the other way.");
        leds[n]   = std::make_unique<DeviceLed> (BinaryData::shake_led_png, BinaryData::shake_led_pngSize);
        ranges[n] = std::make_unique<RangeSwitch> (p.modParameter (i, P::modRange));
        for (auto* c : std::initializer_list<juce::Component*> { leds[n].get(), rates[n].get(), depths[n].get(), ranges[n].get() })
            addAndMakeVisible (c);
        const auto attach = [&] (int part, juce::Slider& s)
        { return std::make_unique<juce::AudioProcessorValueTreeState::SliderAttachment> (p.state, p.modParameter (i, part).getParameterID(), s); };
        attachments[n] = attach (P::modRate, *rates[n]);
        attachments[n + milkshake::kMods] = attach (P::modDepth, *depths[n]);
        depths[n]->setDoubleClickReturnValue (true, 0.0);
        rates[n]->parameter = &p.modParameter (i, P::modRate);
        rates[n]->nextValue = [this, i] (int direction, bool fine)
        {
            const auto now = processor.readMods().slot[i];     // SYNC: from one note value to the next
            return now.sync ? juce::jlimit (0.0f, 1.0f, (float) (milkshake::noteIndex (now.rate) + direction) / (float) (milkshake::kNumNotes - 1))
                            : copycow::ArrowKeys::next (processor.modParameter (i, P::modRate), direction, fine);
        };
        depths[n]->parameter = &p.modParameter (i, P::modDepth);
        depths[n]->nextValue = [this, i] (int direction, bool fine) { return copycow::ArrowKeys::next (processor.modParameter (i, P::modDepth), direction, fine, 0.005f); };
    }
    random.setTooltip ("Rolls new modulations.");
    clear.setTooltip ("Clears all eight. The X next to MAP clears only that one.");
    random.onClick = [this] { processor.randomShake(); };
    clear.onClick  = [this] { processor.clearShake(); };
    addAndMakeVisible (random);
    addAndMakeVisible (clear);
    setSize (width, height);
}

void MilkshakeDrawer::resized()
{
    const auto centred = [] (int x, int y, int half) { return juce::Rectangle<int> (x - half, y - half, 2 * half, 2 * half); };
    screen.setBounds (24, 74, ShakeScreen::width, ShakeScreen::height);
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        rates[(size_t) i]->setBounds (centred (rateCentre (i).x, rateCentre (i).y, 18));
        depths[(size_t) i]->setBounds (centred (depthCentre (i).x, depthCentre (i).y, 26));
        leds[(size_t) i]->setBounds (centred (290, rowTop (i) + 20, 18));
        ranges[(size_t) i]->setBounds (376, rowTop (i) + 6, 34, 78);
    }
    random.setBounds (centred (158, 889, 40));
    clear.setBounds (centred (356, 889, 40));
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
    const auto moved = [&mods] (int target) { for (int j = 0; j < milkshake::kMods; ++j) if (mods.on[(size_t) j] && std::abs (milkshake::amount (mods.slot[j], target)) >= off) return true; return false; };
    for (int i = 0; i < milkshake::kMods; ++i)
    {
        const auto n = (size_t) i;
        leds[n]->update (playing && mods.on[n] && mods.hasAmount (i) ? juce::jmin (1.0f, std::abs (processor.view.out[n].load())) : 0.0f, jump);
        rates[n]->showModulated (playing && moved (firstRate + i) ? juce::jlimit (0.0f, 1.0f, mods.slot[i].rate + processor.view.rate[n].load()) : -1.0f);
        depths[n]->showModulated (playing && moved (firstDepth + i) ? juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * (mods.slot[i].depth + processor.view.depth[n].load())) : -1.0f);
    }
    random.update (jump);
    clear.update (jump);
}
