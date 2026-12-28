#include "StepGrid.h"

namespace { const int laneHeights[] = { 20, 102, 28, 16, 17, 16, 20 }; const char* const laneNames[] = { "", "Cutoff", "Resonance", "Drive", "Probab.", "Gate", "Type" }; }

StepGrid::StepGrid (FilterFarmProcessor& p) : proc (p)
{
    setTitle ("Step sequencer");
    refresh();
}

juce::Rectangle<int> StepGrid::laneArea (int lane) const
{
    int y = 0;
    for (int i = 0; i < lane; ++i) y += laneHeights[i] + 2;
    return { 0, y, getWidth(), laneHeights[lane] };
}

juce::Rectangle<int> StepGrid::cell (int lane, int step) const
{
    const auto a = laneArea (lane);
    const float w = (float) (getWidth() - gutter) / 16.0f;
    const int x0 = gutter + juce::roundToInt (w * (float) step), x1 = gutter + juce::roundToInt (w * (float) (step + 1));
    return { x0 + 2, a.getY(), x1 - x0 - 4, a.getHeight() };
}

int StepGrid::laneAt (int y) const
{
    for (int i = 0; i < kLanes; ++i) if (y < laneArea (i).getBottom() + 1) return i;
    return kLanes - 1;
}
int StepGrid::stepAt (int x) const
{
    return x < gutter ? -1 : juce::jlimit (0, 15, (x - gutter) * 16 / juce::jmax (1, getWidth() - gutter));
}

float StepGrid::valueOf (const fs::Step& s, int lane)
{
    switch (lane) { case Cutoff: return s.cutoff; case Reso: return s.resonance; case Drive: return s.drive; case Prob: return s.probability; case Gate: return s.gate; default: return 0; }
}
void StepGrid::setValue (fs::Step& s, int lane, float v)
{
    switch (lane) { case Cutoff: s.cutoff = v; break; case Reso: s.resonance = v; break; case Drive: s.drive = v; break;
                    case Prob: s.probability = v; break; case Gate: s.gate = v; break; default: break; }
}
juce::String StepGrid::valueText (const fs::Step& s, int lane)
{
    return lane == Cutoff ? theme::hz (s.cutoff) : juce::String (juce::roundToInt (valueOf (s, lane) * 100.0f));
}

juce::String StepGrid::hintAt (juce::Point<int> at) const
{
    if (milkSwitch().contains (at)) return "Milk bottles on or off. Off shows the cutoff as one line. The sound stays the same.";
    switch (laneAt (at.y))
    {
        case Head:   return "Click: step on or off. Right-click: copy, paste, shift and more.";
        case Cutoff: return juce::String (proc.milk ? "The fuller the bottle" : "The higher the line") + ", the higher the cutoff. Drag up or down, sweep across to draw, double-click to reset.";
        case Reso:   return "Whistle at the cutoff. Drag up or down, sweep across to draw, double-click to reset.";
        case Drive:  return "How dirty the step is. Drag left or right. 0 is off.";
        case Prob:   return "How often the step plays. Drag left or right. 100 is always.";
        case Gate:   return "How much of the step you hear the filter. Drag left or right.";
        default:     return "Click to choose the filter type of this step.";
    }
}

/** Only bottles that have just been played move. */
void StepGrid::animate()
{
    const double clock = juce::Time::getMillisecondCounterHiRes();
    const float dt = juce::jlimit (0.0f, 0.12f, (float) (clock - lastClock) * 0.001f);
    lastClock = clock;
    const auto& d = proc.engine.display;
    const int now = d.running ? d.step.load() : -1;
    if (now != lastPlayed) { lastPlayed = now; if (now >= 0 && d.stepPlays && proc.milk) shaking[(size_t) now] = 1.0f; }
    for (int i = 0; i < 16; ++i)
    {
        auto& s = shaking[(size_t) i];
        if (s <= 0.0f) continue;
        bubbles[(size_t) i] += dt * s * 1.5f;
        s *= std::exp (-dt * 3.4f);
        if (s < 0.015f) s = 0.0f;
        repaint (cell (Cutoff, i).expanded (2, 1));
    }
    const float drive = proc.apvts.getRawParameterValue ("driveOffset")->load() * 0.01f, res = proc.apvts.getRawParameterValue ("resOffset")->load() * 0.01f;
    if (std::abs (drive - driveOffset) > 0.004f || std::abs (res - resonanceOffset) > 0.004f) { driveOffset = drive; resonanceOffset = res; repaint(); }
}

/** One milk bottle for each step: the milk stands as high as the cutoff. Drive makes it strawberry milk,
    resonance makes bubbles, a muted step is an empty bottle. */
void StepGrid::drawBottle (juce::Graphics& g, int i, bool hot, float alpha) const
{
    const auto& s = shown[(size_t) i];
    const auto c = cell (Cutoff, i).toFloat().reduced (3.0f, 0.0f).withTrimmedTop (2.0f).withTrimmedBottom (1.0f);
    const float shaken = shaking[(size_t) i], neck = c.getWidth() * 0.24f, x = c.getCentreX(), t = c.getY(), b = c.getBottom(), round = 7.0f;
    juce::Path glass;
    glass.startNewSubPath (x - neck, t);
    glass.lineTo (x - neck, t + 12);
    glass.cubicTo (x - neck, t + 21, c.getX(), t + 20, c.getX(), t + 33);
    glass.lineTo (c.getX(), b - round);  glass.quadraticTo (c.getX(), b, c.getX() + round, b);
    glass.lineTo (c.getRight() - round, b); glass.quadraticTo (c.getRight(), b, c.getRight(), b - round);
    glass.lineTo (c.getRight(), t + 33);
    glass.cubicTo (c.getRight(), t + 20, x + neck, t + 21, x + neck, t + 12);
    glass.lineTo (x + neck, t);
    glass.closeSubPath();
    g.setColour (theme::barDark.withAlpha (0.34f * alpha)); g.fillPath (glass);

    const float level = cutoffY (s.cutoff);
    const bool shallow = s.enabled && level > b - 23.0f;                    // hardly any milk: the number stands above it
    const auto number = juce::Rectangle<float> (c.getX(), shallow ? level - 22.0f : b - 20.0f, c.getWidth(), 19.0f);
    const bool hover = (hoverStep == i && hoverLane == Cutoff) || (dragLane == Cutoff && lastStep == i);
    const auto text = theme::hz (s.cutoff);
    const auto write = [&] (juce::Colour colour) { g.setFont (theme::lcd (18.0f)); g.setColour (colour); g.drawText (text, number, juce::Justification::centred, false); };
    write ((hover ? juce::Colours::white : theme::neon).withAlpha (alpha));

    if (s.enabled)
    {
        juce::Graphics::ScopedSaveState save (g);
        juce::Path milk;
        milk.startNewSubPath (c.getX(), b + 1);
        for (int k = 0; k <= 12; ++k) milk.lineTo (c.getX() + c.getWidth() * (float) k / 12.0f, level + std::sin ((float) k * 0.95f + bubbles[(size_t) i] * 22.0f) * shaken * 4.0f);
        milk.lineTo (c.getRight(), b + 1); milk.closeSubPath();
        g.reduceClipRegion (glass);

        const float drive = juce::jlimit (0.0f, 1.0f, s.drive + driveOffset), res = juce::jlimit (0.0f, 1.0f, s.resonance + resonanceOffset);
        auto colour = juce::Colour (0xffbdb0f0).interpolatedWith (theme::typeColour (s.type), 0.30f).interpolatedWith (juce::Colour (0xffff6e8c), drive);
        colour = colour.interpolatedWith (juce::Colour (0xfffff4ff).interpolatedWith (theme::pink, 0.35f + 0.4f * drive), shaken * 0.85f);
        g.setColour (colour.withMultipliedAlpha (alpha)); g.fillPath (milk);
        g.reduceClipRegion (milk);
        const int count = juce::roundToInt (res * 9.0f);
        for (int k = 0; k < count; ++k)
        {
            const float rise = std::fmod ((float) k * 0.37f + 0.11f + bubbles[(size_t) i], 1.0f), size = 1.6f + res * 1.8f + (float) (k % 3) * 0.5f;
            const float bx = c.getX() + 8.0f + (float) ((k * 53 + i * 17) % 100) * 0.01f * (c.getWidth() - 16.0f), floor = b - 22.0f, by = floor - rise * (floor - 4.0f - level);
            if (floor - 6.0f < level) break;                                   // keep the number readable
            g.setColour (theme::screen.withAlpha (0.34f * alpha)); g.fillEllipse (juce::Rectangle<float> (2 * size, 2 * size).withCentre ({ bx, by }));
        }
        if (! shallow) write (hover ? juce::Colour (0xff000000) : juce::Colour (0xff140c2c).withAlpha (alpha));       // on the milk
    }
    else
    {
        const float dash[] = { 4.0f, 4.0f };
        juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (glass);
        g.setColour (theme::violet.withAlpha (0.8f * alpha)); g.drawDashedLine ({ c.getX(), level, c.getRight(), level }, dash, 2, 1.2f);
    }

    const auto edge = ! s.enabled ? theme::raster : theme::violet.interpolatedWith (theme::pink, hot ? 1.0f : shaken);
    if (shaken > 0.05f) { g.setColour (theme::pink.withAlpha (0.28f * shaken)); g.strokePath (glass, juce::PathStrokeType (6.0f)); }
    g.setColour (edge.withMultipliedAlpha (s.enabled ? alpha : juce::jmin (1.0f, alpha * 2.0f))); g.strokePath (glass, juce::PathStrokeType (1.6f));
    g.setColour ((s.enabled ? theme::neon : theme::raster).withMultipliedAlpha (alpha)); g.fillRoundedRectangle (x - neck - 2, t - 1.5f, 2 * neck + 4, 3.4f, 1.7f);

    // What you hear, if Morph has moved it away from the pattern you see
    if (const float ear = cutoffY (heard[(size_t) i].cutoff); std::abs (ear - level) > 1.5f && i < length)
    {
        juce::Graphics::ScopedSaveState save (g); g.reduceClipRegion (glass);
        g.setColour (theme::screen.withAlpha (0.7f)); g.fillRect (c.getX(), ear - 2.0f, c.getWidth(), 4.0f);
        g.setColour (theme::neon); g.fillRect (c.getX(), ear - 1.0f, c.getWidth(), 2.0f);
    }
}

void StepGrid::drawNumber (juce::Graphics& g, int i, float alpha) const
{
    const auto c = cell (Cutoff, i).toFloat(); const bool hover = (hoverStep == i && hoverLane == Cutoff) || (dragLane == Cutoff && lastStep == i);
    g.setFont (theme::lcd (18.0f)); const auto r = juce::Rectangle<float> (c.getX(), c.getBottom() - 20.0f, c.getWidth(), 19.0f);
    g.setColour (theme::screen.withAlpha (0.55f)); g.fillRect (r.reduced (12, 1));
    g.setColour ((hover ? juce::Colours::white : theme::neon).withAlpha (alpha)); g.drawText (theme::hz (shown[(size_t) i].cutoff), r, juce::Justification::centred, false);
}

/** Without the bottles: the cutoff as one line through the bar, bent the way TRANSITION bends it. */
void StepGrid::drawCurve (juce::Graphics& g) const
{
    const float w = (float) (getWidth() - gutter) / 16.0f, base = (float) laneArea (Cutoff).getBottom();
    const int kind = juce::roundToInt (proc.apvts.getRawParameterValue ("transition")->load());
    const float bend = kind == 0 ? 0.0f : kind == 1 ? 0.22f : 0.6f;
    const auto xOf = [&] (int i) { return (float) gutter + w * (float) i; };
    const auto line = [&] (const fs::Pattern& p, int i)
    {
        juce::Path path; const float x = xOf (i), y = cutoffY (p[(size_t) i].cutoff), from = cutoffY (p[(size_t) (i == 0 ? length - 1 : i - 1)].cutoff);
        if (i == 0 || ! p[(size_t) i - 1].enabled) path.startNewSubPath (x, y); else { path.startNewSubPath (x, from); if (bend > 0) path.cubicTo (x + w * bend * 0.5f, from, x + w * bend * 0.5f, y, x + w * bend, y); else path.lineTo (x, y); }
        path.lineTo (x + w, y); return path;
    };
    for (int i = 0; i < 16; ++i)
    {
        const auto& s = shown[(size_t) i]; const bool in = i < length, hot = running && i == activeStep && plays && in; const float x = xOf (i), y = cutoffY (s.cutoff);
        if (! s.enabled || ! in) { const float dash[] = { 4.0f, 4.0f }; g.setColour (theme::violet.withAlpha (in ? 0.7f : 0.25f)); g.drawDashedLine ({ x + 3, y, x + w - 3, y }, dash, 2, 1.4f); drawNumber (g, i, in ? 0.42f : 0.22f); continue; }
        auto path = line (shown, i); auto fill = path; fill.lineTo (x + w, base); fill.lineTo (x, base); fill.closeSubPath();
        const float drive = juce::jlimit (0.0f, 1.0f, s.drive + driveOffset), res = juce::jlimit (0.0f, 1.0f, s.resonance + resonanceOffset);
        const auto tint = hot ? theme::pink : theme::typeColour (s.type).interpolatedWith (juce::Colour (0xffff5a4e), drive * 0.8f);
        g.setGradientFill (juce::ColourGradient (tint.withAlpha (hot ? 0.75f : 0.62f), 0, y, tint.withAlpha (0.08f), 0, base, false)); g.fillPath (fill);
        const auto ink = hot ? juce::Colour (0xffffc2da) : theme::neon;
        g.setColour (ink.withAlpha (0.14f + 0.16f * res)); g.strokePath (path, juce::PathStrokeType (5.0f + 12.0f * res, juce::PathStrokeType::curved, juce::PathStrokeType::butt));
        g.setColour (ink); g.strokePath (path, juce::PathStrokeType (2.6f, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        if (const float ear = cutoffY (heard[(size_t) i].cutoff); std::abs (ear - y) > 1.5f) { g.setColour (theme::yellow.withAlpha (0.8f)); g.strokePath (line (heard, i), juce::PathStrokeType (1.2f)); }
        drawNumber (g, i, 1.0f);
    }
    if (running)
    {
        const juce::Point<float> p { xOf (activeStep) + w * 0.6f, cutoffY (liveCutoff) };
        for (const auto [r, a] : { std::pair<float, float> { 9.0f, 0.25f }, { 4.6f, 1.0f } }) { g.setColour (theme::yellow.withAlpha (a)); g.fillEllipse (juce::Rectangle<float> (2 * r, 2 * r).withCentre (p)); }
    }
}

void StepGrid::refresh()
{
    animate();
    const auto& d = proc.engine.display;
    const int pat = proc.editPattern, sel = proc.selectedStep, act = d.step;
    const int len = juce::roundToInt (proc.apvts.getRawParameterValue ("length")->load());
    const bool run = d.running, pl = d.stepPlays;
    const float cut = d.cutoff, m = d.morph;
    const auto now = proc.patterns.get (pat);

    // What is actually heard: the morphed cutoff, drawn as a thin marker.
    auto h = proc.patterns.get (0);
    const auto b = proc.patterns.get (1);
    for (size_t i = 0; i < 16; ++i)
    {
        h[i].cutoff += (b[i].cutoff - h[i].cutoff) * m;
        h[i].resonance += (b[i].resonance - h[i].resonance) * m;
        h[i].drive += (b[i].drive - h[i].drive) * m;
    }

    if (now != shown || h != heard || pat != pattern || sel != selected || act != activeStep || len != length
        || run != running || pl != plays || (run && std::abs (cut - liveCutoff) > 0.002f))
    {
        shown = now; heard = h; pattern = pat; selected = sel; activeStep = act; length = len;
        running = run; plays = pl; liveCutoff = cut; morph = m;
        repaint();
    }
}

void StepGrid::paint (juce::Graphics& g)
{
    const auto font = theme::lcd (18.0f);
    g.setFont (font);
    for (int l = 1; l < kLanes; ++l)
    {
        g.setColour (hoverLane == l || dragLane == l ? juce::Colours::white : theme::pinkText);
        g.drawText (juce::String (laneNames[l]).toUpperCase(), laneArea (l).withWidth (gutter - 8), juce::Justification::centredLeft);
    }

    // Raster behind the cutoff lane: one line per decade region
    const auto cut = laneArea (Cutoff).withTrimmedLeft (gutter).toFloat();
    g.setColour (theme::raster.withAlpha (0.55f));
    for (float f : { 100.0f, 1000.0f, 10000.0f }) { const float y = cutoffY (fs::hzToNorm (f)); g.fillRect (cut.getX(), y, cut.getWidth(), 1.0f); }
    for (int i = 0; i <= 16; i += 4) g.fillRect (cut.getX() + cut.getWidth() * (float) i / 16.0f - 0.5f, cut.getY(), 1.0f, (float) laneArea (Type).getBottom() - cut.getY());

    for (int i = 0; i < 16; ++i)
    {
        const auto& s = shown[(size_t) i];
        const bool inRange = i < length, isActive = running && i == activeStep, lit = inRange && s.enabled, hot = isActive && plays;
        const float alpha = ! inRange ? 0.22f : s.enabled ? 1.0f : 0.42f;
        const auto colour = theme::typeColour (s.type);

        const auto head = cell (Head, i).reduced (0, 1).toFloat();
        if (hot)                    { g.setColour (theme::pink); g.fillRect (head); }
        else if (lit)               { g.setColour (theme::bar.withAlpha (0.75f)); g.fillRect (head); }
        else if (! isActive)                               { g.setColour (theme::raster.withAlpha (alpha)); g.drawRect (head, 1.0f); }
        if (isActive && ! hot)      { g.setColour (theme::pink.withAlpha (0.35f)); g.fillRect (head); }     // skipped
        g.setFont (font);
        g.setColour (hot ? juce::Colours::white : lit ? theme::neon : theme::neon.withAlpha (inRange ? 0.5f : 0.25f));
        g.drawText (s.enabled ? juce::String (i + 1) : juce::String (i + 1) + " MUTE", head, juce::Justification::centred);

        if (proc.milk) drawBottle (g, i, hot, alpha);
        for (int l = Reso; l <= Gate; ++l)
        {
            const auto c = cell (l, i).toFloat();
            const float v = valueOf (s, l);
            const bool vertical = l == Reso;
            g.setColour (theme::barDark.withAlpha (0.30f * alpha));
            g.fillRect (c);
            const auto filled = vertical ? c.withTop (c.getBottom() - juce::jmax (2.0f, c.getHeight() * v)) : c.withWidth (juce::jmax (1.5f, c.getWidth() * v));
            if (vertical) g.setGradientFill (juce::ColourGradient (colour.withMultipliedAlpha (alpha), 0, c.getY(), colour.interpolatedWith (theme::barDark, 0.55f).withMultipliedAlpha (alpha), 0, c.getBottom(), false));
            else          g.setColour (theme::bar.interpolatedWith (theme::barDark, 0.35f).withMultipliedAlpha (alpha));
            g.fillRect (filled);

            const bool hover = (hoverStep == i && hoverLane == l) || (dragLane == l && lastStep == i);
            if (hover || l == Reso || l == Prob)
            {
                g.setColour ((hover ? juce::Colours::white : theme::neon).withAlpha (inRange ? (s.enabled ? 1.0f : 0.55f) : 0.25f));
                g.drawText (valueText (s, l), c, juce::Justification::centred, false);
            }
        }

        const auto chip = cell (Type, i).reduced (0, 1).toFloat();
        g.setColour (colour.withMultipliedAlpha (0.55f * alpha)); g.fillRect (chip);
        g.setColour (juce::Colours::white.withAlpha (inRange ? (s.enabled ? 0.95f : 0.5f) : 0.25f));
        g.drawText (theme::typeShort (s.type), chip, juce::Justification::centred);

        if (i == selected)
        {
            g.setColour (theme::yellow);
            g.drawRect (cell (Head, i).getUnion (cell (Type, i)).expanded (1, 0).toFloat(), 1.5f);
        }
    }

    if (! proc.milk) drawCurve (g);

    // The switch for the bottles
    {
        const bool milk = proc.milk; const auto r = milkSwitch().toFloat(); const auto box = juce::Rectangle<float> (r.getX(), r.getCentreY() - 7.5f, 28, 15);
        g.setColour (milk ? theme::neon : juce::Colour (0xff5b4fa0)); g.drawRect (box, 2.0f);
        g.setColour (milk ? theme::yellow : juce::Colour (0xffa79ad8)); g.fillRect (box.reduced (3.5f).withWidth (10).withX (milk ? box.getRight() - 13.5f : box.getX() + 3.5f));
        g.setFont (font); g.setColour (milk ? theme::neon : juce::Colour (0xffa79ad8)); g.drawText ("MILK", r.withTrimmedLeft (35), juce::Justification::centredLeft, false);
    }

    // Where the filter is right now, modulation included
    if (running && proc.milk)
    {
        const auto c = cell (Cutoff, activeStep).toFloat();
        const float y = cutoffY (liveCutoff);
        for (const float side : { c.getX(), c.getRight() })
        {
            const float in = side < c.getCentreX() ? 9.0f : -9.0f;
            juce::Path arrow; arrow.addTriangle (side, y - 5, side, y + 5, side + in, y);
            g.setColour (theme::screen); g.strokePath (arrow, juce::PathStrokeType (2.5f));
            g.setColour (theme::yellow); g.fillPath (arrow);
        }
    }
}

void StepGrid::write (int step, int lane, int y)
{
    const auto c = cell (lane, step);
    auto s = proc.patterns.get (pattern, step);
    float v = 0;
    if (lane == Cutoff) v = ((float) c.getBottom() - (float) y) / ((float) c.getHeight() - headroom);
    else if (lane == Reso) v = 1.0f - (float) (y - c.getY()) / (float) c.getHeight();
    else v = (float) y;   // horizontal lanes pass a ready value * 1000
    if (lane != Cutoff && lane != Reso) v *= 0.001f;
    setValue (s, lane, juce::jlimit (0.0f, 1.0f, v));
    proc.patterns.set (pattern, step, s);
}

void StepGrid::mouseDown (const juce::MouseEvent& e)
{
    const int step = stepAt (e.x), lane = laneAt (e.y);
    if (milkSwitch().contains (e.getPosition()) && ! e.mods.isPopupMenu()) { proc.setMilk (! proc.milk); shaking.fill (0.0f); repaint(); return; }
    if (step < 0) return;
    proc.selectedStep = step;

    if (e.mods.isPopupMenu()) { showMenu (step, lane); return; }
    if (lane == Head)
    {
        proc.pushUndo();
        auto s = proc.patterns.get (pattern, step);
        s.enabled = ! s.enabled;
        proc.patterns.set (pattern, step, s);
        proc.patternChanged();
    }
    else if (lane == Type)
    {
        juce::PopupMenu m;
        const int current = proc.patterns.get (pattern, step).type;
        for (int t = 0; t < fs::kNumTypes; ++t) m.addItem (t + 1, theme::typeName (t), true, t == current);
        const auto area = localAreaToGlobal (cell (Type, step));
        m.showMenuAsync (juce::PopupMenu::Options().withTargetScreenArea (area).withParentComponent (getTopLevelComponent()),
            [safe = juce::Component::SafePointer<StepGrid> (this), step] (int r)
            {
                if (safe == nullptr || r == 0) return;
                auto& p = safe->proc;
                p.pushUndo();
                auto s = p.patterns.get (safe->pattern, step);
                s.type = r - 1;
                p.patterns.set (safe->pattern, step, s);
                p.patternChanged();
            });
    }
    else
    {
        proc.pushUndo();
        dragLane = lane; lastStep = step; lastY = e.y;
        mouseDrag (e);
    }
    refresh();
}

void StepGrid::mouseDrag (const juce::MouseEvent& e)
{
    if (dragLane < 0) return;
    const int step = juce::jmax (0, stepAt (juce::jmax (gutter, e.x)));

    if (dragLane == Cutoff || dragLane == Reso)
    {
        // Fill skipped columns when the mouse moves fast.
        const int from = lastStep, n = std::abs (step - from);
        for (int k = 0; k <= n; ++k)
        {
            const int st = from + (step > from ? k : -k);
            write (st, dragLane, n == 0 ? e.y : lastY + (e.y - lastY) * k / n);
        }
        lastStep = step; lastY = e.y;
    }
    else
    {
        // Horizontal bars: the clicked column sets its value, other columns the sweep crosses take it over.
        const int origin = stepAt (e.getMouseDownX());
        const auto c = cell (dragLane, origin);
        if (step == origin || std::abs (e.y - e.getMouseDownY()) > 40)
            write (origin, dragLane, juce::roundToInt (1000.0f * juce::jlimit (0.0f, 1.0f, (float) (e.x - c.getX()) / (float) c.getWidth())));
        else
        {
            const auto src = valueOf (proc.patterns.get (pattern, origin), dragLane);
            for (int st = juce::jmin (origin, step); st <= juce::jmax (origin, step); ++st)
                write (st, dragLane, juce::roundToInt (src * 1000.0f));
        }
        lastStep = step;
    }
    proc.selectedStep = step;
    hoverStep = step; hoverLane = dragLane;
    refresh();
}

void StepGrid::mouseUp (const juce::MouseEvent&)
{
    if (dragLane >= 0) proc.patternChanged();
    dragLane = -1; lastStep = -1;
    repaint();
}

void StepGrid::mouseMove (const juce::MouseEvent& e)
{
    const int s = stepAt (e.x), l = laneAt (e.y);
    if (s != hoverStep || l != hoverLane) { hoverStep = s; hoverLane = l; repaint(); }
}
void StepGrid::mouseExit (const juce::MouseEvent&) { hoverStep = hoverLane = -1; repaint(); }

void StepGrid::mouseDoubleClick (const juce::MouseEvent& e)
{
    const int step = stepAt (e.x), lane = laneAt (e.y);
    if (step < 0 || lane < Cutoff || lane > Gate) return;
    auto s = proc.patterns.get (pattern, step);
    setValue (s, lane, valueOf (fs::Step{}, lane));
    proc.patterns.set (pattern, step, s);
    proc.patternChanged();
    dragLane = -1;
    refresh();
}

void StepGrid::showMenu (int step, int lane)
{
    juce::PopupMenu m;
    m.addSectionHeader ("Step " + juce::String (step + 1));
    m.addItem (1, "Copy step");
    m.addItem (2, "Paste step");
    if (lane != Head) m.addItem (3, juce::String (laneNames[lane]) + ": apply to all steps");
    m.addItem (4, "Shift pattern left");
    m.addItem (5, "Shift pattern right");
    m.addItem (6, "Switch all steps on");
    m.showMenuAsync (juce::PopupMenu::Options().withMousePosition().withParentComponent (getTopLevelComponent()),
        [safe = juce::Component::SafePointer<StepGrid> (this), step, lane] (int r)
        {
            if (safe == nullptr || r == 0) return;
            auto& p = safe->proc;
            auto pat = p.patterns.get (safe->pattern);
            const auto src = pat[(size_t) step];
            if (r == 1) { safe->clipboard = src; return; }
            p.pushUndo();
            if (r == 2) pat[(size_t) step] = safe->clipboard;
            if (r == 3) for (auto& s : pat) { if (lane == Type) s.type = src.type; else setValue (s, lane, valueOf (src, lane)); }
            if (r == 4) std::rotate (pat.begin(), pat.begin() + 1, pat.end());
            if (r == 5) std::rotate (pat.begin(), pat.end() - 1, pat.end());
            if (r == 6) for (auto& s : pat) s.enabled = true;
            p.patterns.set (safe->pattern, pat);
            p.patternChanged();
        });
}
