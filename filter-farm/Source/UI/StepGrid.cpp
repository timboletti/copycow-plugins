#include "StepGrid.h"

namespace { const int laneHeights[] = { 20, 102, 28, 16, 17, 16, 20 }; const char* const laneNames[] = { "", "Cutoff", "Resonance", "Drive", "Probab.", "Gate", "Type" }; }

StepGrid::StepGrid (FilterFarmProcessor& p) : proc (p)
{
    setTitle ("Step sequencer");
    setTooltip ("Drag to change a value, sweep sideways to draw across steps. Click the number to switch a step on or off. Right-click for more.");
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

void StepGrid::refresh()
{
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
        else                        { g.setColour (theme::raster.withAlpha (alpha)); g.drawRect (head, 1.0f); }
        g.setFont (font);
        g.setColour (hot ? juce::Colours::white : lit ? theme::neon : theme::neon.withAlpha (inRange ? 0.5f : 0.25f));
        g.drawText (s.enabled ? juce::String (i + 1) : juce::String (i + 1) + " MUTE", head, juce::Justification::centred);

        for (int l = Cutoff; l <= Gate; ++l)
        {
            const auto c = cell (l, i).toFloat();
            const float v = valueOf (s, l);
            const bool vertical = l == Cutoff || l == Reso;
            g.setColour (theme::barDark.withAlpha (0.30f * alpha));
            g.fillRect (c);
            const auto filled = vertical ? c.withTop (l == Cutoff ? juce::jmin (c.getBottom() - 2.0f, cutoffY (v)) : c.getBottom() - juce::jmax (2.0f, c.getHeight() * v)) : c.withWidth (juce::jmax (1.5f, c.getWidth() * v));
            if (hot && l == Cutoff) g.setColour (theme::pink);
            else if (vertical)      g.setGradientFill (juce::ColourGradient (colour.withMultipliedAlpha (alpha), 0, c.getY(), colour.interpolatedWith (theme::barDark, 0.55f).withMultipliedAlpha (alpha), 0, c.getBottom(), false));
            else                    g.setColour (theme::bar.interpolatedWith (theme::barDark, 0.35f).withMultipliedAlpha (alpha));
            g.fillRect (filled);

            const bool hover = (hoverStep == i && hoverLane == l) || (dragLane == l && lastStep == i);
            if (hover || l == Cutoff || l == Reso || l == Prob)
            {
                g.setColour ((hover || (hot && l == Cutoff) ? juce::Colours::white : theme::neon).withAlpha (inRange ? (s.enabled ? 1.0f : 0.55f) : 0.25f));
                g.drawText (valueText (s, l), l == Cutoff ? c.withTop (c.getBottom() - 19.0f) : c, juce::Justification::centred, false);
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

    // What you hear: the morphed cutoffs as one glowing line
    juce::Path line;
    const auto yOf = [&] (float v) { return cutoffY (v); };
    for (int i = 0; i < length; ++i)
    {
        const auto c = cell (Cutoff, i).toFloat();
        const float y = yOf (heard[(size_t) i].cutoff);
        if (i == 0) line.startNewSubPath (c.getX(), y);
        else { const float px = cell (Cutoff, i - 1).toFloat().getRight(), py = yOf (heard[(size_t) i - 1].cutoff); line.cubicTo (px + 6, py, c.getX() - 6, y, c.getX() + 2, y); }
        line.lineTo (c.getRight() - 2, y);
    }
    g.setColour (theme::neonGlow.withAlpha (0.20f)); g.strokePath (line, juce::PathStrokeType (7.0f, juce::PathStrokeType::curved));
    g.setColour (theme::neon.withAlpha (0.95f));     g.strokePath (line, juce::PathStrokeType (2.0f, juce::PathStrokeType::curved));

    if (running)
    {
        const auto c = cell (Cutoff, activeStep).toFloat();
        const float y = yOf (liveCutoff);
        g.setColour (theme::yellow);
        g.fillRect (c.getX(), y - 1.0f, c.getWidth(), 2.0f);
        g.fillRect (juce::Rectangle<float> (9, 9).withCentre ({ c.getCentreX(), y }));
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
