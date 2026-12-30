#include "CurveDisplay.h"
#include "PumpScene.h"

namespace timeduck
{
using namespace juce;
namespace colours = ducks::colours;

ShapeTabs::ShapeTabs (RangedAudioParameter& p, ducks::DuckLookAndFeel& l) : parameter (p), look (l)
{
    setTitle ("Curve shape");
    auto x = 16;
    for (int i = 0; i < shapeNames.size(); ++i)
    {
        const auto w = GlyphArrangement::getStringWidthInt (look.font (20.0f), shapeNames[i].toUpperCase());
        areas[(size_t) i] = { x - 9, 2, w + 18, 19 };
        x += w + 37;
    }
    update();
}

int ShapeTabs::tabAt (Point<int> p) const
{
    for (int i = 0; i < (int) areas.size(); ++i)
        if (areas[(size_t) i].expanded (9, 2).contains (p)) return i;
    return -1;
}

void ShapeTabs::update()
{
    const auto now = roundToInt (parameter.convertFrom0to1 (parameter.getValue()));
    if (now != selected) { selected = now; repaint(); }
}

void ShapeTabs::paint (Graphics& g)
{
    g.setFont (look.font (20.0f));
    for (int i = 0; i < (int) areas.size(); ++i)
    {
        if (i == selected) { g.setColour (colours::hot); g.fillRect (areas[(size_t) i]); }
        g.setColour (i == selected || i == hover ? Colours::white : colours::label);
        g.drawText (shapeNames[i].toUpperCase(), areas[(size_t) i], Justification::centred, false);
    }
}

String ShapeTabs::getTooltip()
{
    static const char* const t[] { "PUMP: drops on the beat, then swells back up. The classic pumping.",
        "HOLD: stays down for a moment before it comes back.",
        "SINE: soft and round. Quiet on the beat, loudest in between.",
        "TRIANGLE: like SINE, but straight up and straight down.",
        "SAW UP: drops on the beat and rises evenly until the next one.",
        "SAW DOWN: loud on the beat, then fades away.",
        "SQUARE: a hard gate. First half quiet, second half loud.",
        "CUSTOM: your own curve. Move a point in the display and you land here." };
    const auto i = tabAt (getMouseXYRelative());
    return i >= 0 ? String (t[i]) : String();
}

void ShapeTabs::mouseDown (const MouseEvent& e)
{
    const auto i = tabAt (e.getPosition());
    if (i < 0 || i == selected) return;
    parameter.beginChangeGesture();
    parameter.setValueNotifyingHost (parameter.convertTo0to1 ((float) i));
    parameter.endChangeGesture();
    update();
}

CurveDisplay::CurveDisplay (TimeDuckProcessor& p, ducks::DuckLookAndFeel& l) : processor (p), look (l)
{
    setTitle ("Curve");
    update();
}

Rectangle<float> CurveDisplay::frame() const { return getLocalBounds().toFloat(); }
Rectangle<float> CurveDisplay::plot() const { return frame().reduced (14.0f, 0.0f); }
float CurveDisplay::skew() const { return processor.state.getRawParameterValue (ids::skew)->load() * 0.01f; }
float CurveDisplay::phase() const { return processor.state.getRawParameterValue (ids::phase)->load() * 0.01f; }

float CurveDisplay::toScreenX (float x) const
{
    // Umkehrung von warp, dann Phase abziehen
    const auto unwarped = std::pow (x, std::exp2 (2.0f * skew()));
    auto s = unwarped - phase();
    if (s < -1.0e-5f) s += 1.0f;
    return plot().getX() + jlimit (0.0f, 1.0f, s) * plot().getWidth();
}

float CurveDisplay::toCurveX (float screenX) const
{
    auto t = jlimit (0.0f, 1.0f, (screenX - plot().getX()) / plot().getWidth()) + phase();
    if (t > 1.0f) t -= 1.0f;
    return CurveDucker::warp (t, skew());
}

float CurveDisplay::heardAt (float t) const
{
    t += phase();
    if (t > 1.0f) t -= 1.0f;
    return curve.valueAt (CurveDucker::warp (t, skew()));
}

Point<float> CurveDisplay::position (int i) const
{
    const auto r = plot().reduced (0, 9);
    const auto& p = curve.getPoints()[(size_t) i];
    // Ohne Phase gehört der letzte Punkt an den rechten Rand
    const auto x = i == (int) curve.getPoints().size() - 1 && phase() < 0.001f ? plot().getRight() : toScreenX (p.x);
    return { x, r.getBottom() - p.y * r.getHeight() };
}

void CurveDisplay::update()
{
    if (processor.getCurveVersion() != version && dragPoint < 0 && dragSegment < 0)
    {
        version = processor.getCurveVersion();
        curve = processor.getCurve();
    }
    repaint();
}

void CurveDisplay::paint (Graphics& g)
{
    const auto r = plot();
    const auto inner = r.reduced (0, 9);
    auto& d = processor.getDisplay();

    for (int i = 0; i <= 16; ++i)
    {
        g.setColour (colours::grid.withAlpha (i % 4 == 0 ? 1.0f : 0.45f));
        g.fillRect (Rectangle<float> (r.getX() + r.getWidth() * (float) i / 16.0f, r.getY(), 1.0f, r.getHeight()));
    }
    g.setColour (colours::grid);
    g.fillRect (Rectangle<float> (0.0f, r.getCentreY(), (float) getWidth(), 1.0f));

    // --- Lautstärke vor und nach dem Ducken, zwei Messfächer je Balken
    constexpr int bars = CurveDucker::numBins / 2;
    const auto w = r.getWidth() / (float) bars;
    auto top = [&] (const auto& bins, int i)
    {
        const auto peak = jmax (bins[(size_t) i * 2].load (std::memory_order_relaxed), bins[(size_t) i * 2 + 1].load (std::memory_order_relaxed));
        const auto h = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (peak, -48.0f) + 48.0f) / 48.0f) * r.getHeight() * 0.85f;
        return h > 0.5f ? r.getBottom() - h : r.getBottom();
    };
    for (int pass = 0; pass < 2; ++pass)               // dunkel nur, was über dem hellen Balken herausschaut
    {
        g.setColour (pass == 0 ? colours::barDark.withAlpha (0.75f) : colours::bar);
        for (int i = 0; i < bars; ++i)
        {
            const auto after = top (d.after, i), from = pass == 0 ? top (d.before, i) : after, to = pass == 0 ? after : r.getBottom();
            if (to > from) g.fillRect (Rectangle<float> (r.getX() + w * (float) i + 0.6f, from, w - 1.2f, to - from));
        }
    }

    // --- Raster: lange Zyklen in Schlägen, kurze in Prozent, frei in Zeit
    const bool sync = processor.state.getRawParameterValue (ids::sync)->load() > 0.5f;
    const auto beats = divisions()[(size_t) roundToInt (processor.state.getRawParameterValue (ids::division)->load())].beats;
    const auto hz = processor.state.getRawParameterValue (ids::rate)->load();
    g.setFont (look.font (16.0f));
    g.setColour (Colour (0xffcfc8ff));
    for (int i = 0; i < 4; ++i)
    {
        String label;
        if (! sync) label = i == 0 ? "0 s" : ducks::msText (250.0f / hz * (float) i);
        else if (beats >= 4.0f) label = "Beat " + String (1 + roundToInt (beats * (float) i / 4.0f));
        else label = String (i * 25) + " %";
        g.drawText (label, Rectangle<float> (r.getX() + r.getWidth() * (float) i / 4.0f + (i == 0 ? 30.0f : 5.0f), r.getBottom() - 17.0f, 80.0f, 16.0f), Justification::centredLeft, false);
    }

    const auto key = curve.toString() + String (phase(), 5) + " " + String (skew(), 5) + " " + String (r.getWidth()) + " " + String (r.getHeight());
    if (key != lineKey)
    {
        lineKey = key;
        std::vector<Point<float>> points;
        const auto steps = roundToInt (r.getWidth());
        for (int i = 0; i <= steps; ++i)
        {
            const auto t = (float) i / (float) steps;
            points.push_back ({ r.getX() + t * r.getWidth(), inner.getBottom() - heardAt (t) * inner.getHeight() });
        }
        line = ducks::Drawing::simplified (points);
        lineDrawing.clear();
        lineDrawing.stroke (line, 8.0f, colours::glow.withAlpha (0.25f));
        lineDrawing.stroke (line, 3.0f, colours::curve);
    }
    lineDrawing.draw (g);
    if (hoverSegment >= 0 || dragSegment >= 0)
    {
        g.setColour (Colours::white.withAlpha (0.7f));
        g.strokePath (line, PathStrokeType (1.2f));
    }

    g.setColour (colours::hot);
    g.fillRect (Rectangle<float> (r.getX() + d.phase.load() * r.getWidth() - 1.25f, r.getY(), 2.5f, r.getHeight()));

    for (int i = 0; i < (int) curve.getPoints().size(); ++i)
    {
        const bool on = i == hoverPoint || i == dragPoint;
        const auto size = on ? 12.0f : 8.0f;
        const auto c = position (i);
        g.setColour (colours::screen);
        g.fillRect (Rectangle<float> (size + 2.0f, size + 2.0f).withCentre (c));
        g.setColour (on ? Colours::white : colours::point);
        g.fillRect (Rectangle<float> (size, size).withCentre (c));
    }
}

int CurveDisplay::pointAt (Point<float> p) const
{
    int best = -1; float distance = 12.0f;
    for (int i = 0; i < (int) curve.getPoints().size(); ++i)
    {
        // Anfang und Ende lassen sich nur hoch und runter ziehen, liegen sie übereinander, hat der freie Punkt Vorrang
        const bool fixed = i == 0 || i == (int) curve.getPoints().size() - 1;
        if (const auto d = position (i).getDistanceFrom (p) + (fixed ? 4.0f : 0.0f); d < distance) { distance = d; best = i; }
    }
    return best;
}

int CurveDisplay::segmentAt (Point<float> p) const
{
    if (! frame().contains (p)) return -1;
    const auto inner = plot().reduced (0, 9);
    const auto x = toCurveX (p.x);
    if (std::abs (inner.getBottom() - curve.valueAt (x) * inner.getHeight() - p.y) > 14.0f) return -1;
    const auto& pts = curve.getPoints();
    for (int i = (int) pts.size() - 2; i >= 0; --i)
        if (pts[(size_t) i].x <= x) return std::abs (pts[(size_t) i].y - pts[(size_t) i + 1].y) > 0.01f ? i : -1;
    return -1;
}

void CurveDisplay::mouseMove (const MouseEvent& e)
{
    hoverPoint = pointAt (e.position);
    hoverSegment = hoverPoint < 0 ? segmentAt (e.position) : -1;
    setMouseCursor (hoverPoint >= 0 ? MouseCursor::PointingHandCursor : hoverSegment >= 0 ? MouseCursor::UpDownResizeCursor : MouseCursor::NormalCursor);
}
void CurveDisplay::mouseExit (const MouseEvent&) { hoverPoint = hoverSegment = -1; }

void CurveDisplay::mouseDown (const MouseEvent& e)
{
    dragPoint = pointAt (e.position);
    dragSegment = dragPoint < 0 ? segmentAt (e.position) : -1;
    if (dragPoint >= 0) dragBeforeStart = std::pow (curve.getPoints()[(size_t) dragPoint].x, std::exp2 (2.0f * skew())) >= phase() - 1.0e-5f;
    if (dragSegment >= 0)
    {
        dragStartBend = curve.getPoints()[(size_t) dragSegment].bend;
        dragStartY = e.position.y;
    }
}

void CurveDisplay::mouseDrag (const MouseEvent& e)
{
    if (e.getDistanceFromDragStart() < 2) return;
    if (dragPoint >= 0)
    {
        const auto inner = plot().reduced (0, 9);
        auto t = (e.position.x - plot().getX()) / plot().getWidth();
        if (! e.mods.isShiftDown())                       // rastet auf 16tel des Zyklus ein, Umschalt schaltet das ab
        {
            const auto snapped = std::round (t * 16.0f) / 16.0f;
            if (std::abs (snapped - t) * plot().getWidth() < 7.0f) t = snapped;
        }
        // Bei verschobener Phase liegt der Taktanfang mitten im Bild. Der rechte Rand ist dann dieselbe Stelle wie der linke
        const auto start = 1.0f - phase();
        const bool shifted = start > 0.001f && start < 0.999f;
        t = jlimit (0.0f, shifted ? 0.9995f : 1.0f, t);
        auto x = toCurveX (plot().getX() + t * plot().getWidth());
        const auto last = (int) curve.getPoints().size() - 2;
        if (shifted && dragPoint >= 1 && dragPoint <= last)
        {
            const bool wasBefore = dragBeforeStart, isBefore = t < start;
            if (! isBefore && t - start < 1.0e-4f) x = 0.0f;      // genau auf dem Taktanfang
            if (wasBefore != isBefore)
            {
                if (dragPoint == (wasBefore ? last : 1)) { dragPoint = curve.wrapPoint (dragPoint); dragBeforeStart = isBefore; }
                else x = wasBefore ? 1.0f : 0.0f;             // ein anderer Punkt liegt dazwischen, dort ist Schluss
            }
        }
        curve.movePoint (dragPoint, x,
                         (inner.getBottom() - e.position.y) / inner.getHeight());
        processor.beginCurveEdit();
        processor.setCustomCurve (curve);
    }
    else if (dragSegment >= 0)
    {
        // Nach oben ziehen hebt die Strecke an, egal ob sie steigt oder fällt
        const auto& pts = curve.getPoints();
        const auto rising = pts[(size_t) dragSegment + 1].y > pts[(size_t) dragSegment].y;
        curve.setBend (dragSegment, dragStartBend + (dragStartY - e.position.y) / 110.0f * (rising ? 1.0f : -1.0f));
        processor.beginCurveEdit();
        processor.setCustomCurve (curve);
    }
}

void CurveDisplay::mouseUp (const MouseEvent&) { dragPoint = dragSegment = -1; processor.endCurveEdit(); }

void CurveDisplay::mouseDoubleClick (const MouseEvent& e)
{
    if (e.getNumberOfClicks() > 2) return;             // schnelles Nachfassen löscht den eben gesetzten Punkt nicht
    if (const auto i = pointAt (e.position); i >= 0) curve.removePoint (i);
    else if (frame().contains (e.position))
    {
        const auto inner = plot().reduced (0, 9);
        curve.addPoint (toCurveX (e.position.x), (inner.getBottom() - e.position.y) / inner.getHeight());
    }
    else return;
    dragPoint = dragSegment = hoverPoint = -1;
    processor.setCustomCurve (curve);
}

//==============================================================================
RangeDisplay::RangeDisplay (TimeDuckProcessor& p, ducks::DuckLookAndFeel& l)
    : processor (p), look (l), params { p.state.getParameter (ids::lowCut), p.state.getParameter (ids::highCut) },
      buffer ((size_t) 2 << fftOrder), window ((size_t) 1 << fftOrder)
{
    setTitle ("Frequency range");
    bars.fill (-120.0f);
    for (size_t i = 0; i < window.size(); ++i)
        window[i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / (float) window.size());
}

float RangeDisplay::xForHz (float hz) const { return plot().getX() + plot().getWidth() * std::log (hz / 20.0f) / std::log (1000.0f); }
float RangeDisplay::hzForX (float x) const { return 20.0f * std::pow (1000.0f, jlimit (0.0f, 1.0f, (x - plot().getX()) / plot().getWidth())); }

float RangeDisplay::weightAt (float hz, float lowCut, float highCut) noexcept
{
    const auto low = jmin (lowCut, highCut), high = jmax (lowCut, highCut);
    auto fourth = [] (float v) { return v * v * v * v; };
    auto w = 1.0f;
    if (low > 20.5f)     { const auto k = fourth (hz / low); w *= k / (1.0f + k); }
    if (high < 19500.0f) w /= 1.0f + fourth (hz / high);
    return w;
}

void RangeDisplay::toggleView()
{
    processor.state.state.setProperty ("view", showsSpectrum() ? "pump" : "cuts", nullptr);
    hover = drag = -1;
    setMouseCursor (MouseCursor::NormalCursor);
    repaint();
}

void RangeDisplay::setMoves (bool on)
{
    ducks::appearance::chooseMotion (processor.state.state, processor.getName(), on);
    repaint();
}

void MotionSwitch::paintButton (Graphics& g, bool over, bool)
{
    const auto on = range.moves();
    g.setFont (look.font (18.0f));
    g.setColour (over ? Colours::white : on ? colours::value : colours::label);
    g.drawText ("ANIM", 0, 0, 34, getHeight(), Justification::centredLeft, false);
    const Rectangle<float> r (38.0f, ((float) getHeight() - 13.0f) * 0.5f, 28.0f, 13.0f);
    g.setColour (on ? colours::value.withAlpha (0.35f) : colours::barDark); g.fillRoundedRectangle (r, 6.5f);
    g.setColour (on ? colours::value : colours::label); g.drawRoundedRectangle (r, 6.5f, 1.5f);
    g.fillEllipse (Rectangle<float> (9, 9).withCentre ({ on ? r.getRight() - 6.5f : r.getX() + 6.5f, r.getCentreY() }));
}

void ViewSwitch::paintButton (Graphics& g, bool over, bool)
{
    const auto cuts = range.showsSpectrum();
    auto r = getLocalBounds().toFloat().reduced (0.5f, 1.0f);
    g.setColour (over ? colours::label : colours::grid);
    g.drawRect (r, 1.0f);
    g.setFont (look.font (18.0f));
    for (bool right : { false, true })
    {
        const auto half = r.withWidth (r.getWidth() * 0.5f).translated (right ? r.getWidth() * 0.5f : 0.0f, 0.0f);
        const bool on = right == cuts;
        if (on) { g.setColour (colours::hot); g.fillRect (half); }
        g.setColour (on ? Colours::white : over ? Colours::white.withAlpha (0.8f) : colours::label);
        g.drawText (right ? "CUTS" : "PUMP", half, Justification::centred, false);
    }
}

void RangeDisplay::update (float seconds)
{
    auto& d = processor.getDisplay();
    const auto gain = d.gain.load();
    flow = gain > lastGain + 0.002f ? 0.08f : jmax (0.0f, flow - seconds);      // Milch fließt, solange es lauter wird
    lastGain = gain;
    time = std::fmod (time + seconds, 1000.0f);
    repaint();
    if (! showsSpectrum()) return;                  // die Pumpe braucht kein Spektrum
    const auto n = (int) window.size();
    const auto end = d.scopePosition.load (std::memory_order_acquire);
    for (int i = 0; i < n; ++i)
        buffer[(size_t) i] = window[(size_t) i] * d.scope[(size_t) ((end - n + i + CurveDucker::Display::scopeSize) % CurveDucker::Display::scopeSize)].load (std::memory_order_relaxed);
    std::fill (buffer.begin() + n, buffer.end(), 0.0f);
    fft.performFrequencyOnlyForwardTransform (buffer.data(), true);

    const auto binHz = (float) d.sampleRate.load() / (float) n;
    for (int b = 0; b < numBars; ++b)
    {
        const auto a = jlimit (1, n / 2 - 1, roundToInt (20.0f * std::pow (1000.0f, (float) b / numBars) / binHz));
        const auto z = jlimit (a + 1, n / 2, roundToInt (20.0f * std::pow (1000.0f, (float) (b + 1) / numBars) / binHz));
        const auto peak = *std::max_element (buffer.begin() + a, buffer.begin() + z) * 4.0f / (float) n;
        const auto tilt = 3.0f * std::log2 (20.0f * std::pow (1000.0f, ((float) b + 0.5f) / numBars) / 1000.0f);
        bars[(size_t) b] = jmax (Decibels::gainToDecibels (peak, -120.0f) + tilt, bars[(size_t) b] - 50.0f * seconds);
    }
}

void RangeDisplay::paint (Graphics& g)
{
    if (showsSpectrum()) paintSpectrum (g);
    else { const auto gain = processor.getDisplay().gain.load(); paintPump (g, getLocalBounds().toFloat(), gain, flow > 0.0f && moves(), time, moves() ? gain : 0.62f, &barn); }
}

void RangeDisplay::paintSpectrum (Graphics& g)
{
    const auto r = plot();
    const auto inner = r.reduced (0, 9);
    g.setColour (colours::grid);
    g.fillRect (0.0f, r.getY(), 1.0f, r.getHeight());
    for (auto hz : { 100.0f, 1000.0f, 10000.0f }) g.fillRect (Rectangle<float> (xForHz (hz), r.getY(), 1.0f, r.getHeight()));
    g.fillRect (Rectangle<float> (0.0f, r.getCentreY(), (float) getWidth(), 1.0f));

    // --- Spektrum: hell, was geduckt wird, dunkel, was unberührt bleibt
    const auto w = r.getWidth() / (float) numBars;
    for (int b = 0; b < numBars; ++b)
    {
        const auto h = jlimit (0.0f, 1.0f, (bars[(size_t) b] + 78.0f) / 78.0f) * r.getHeight() * 0.85f;
        const auto amount = weightAt (hzForX (r.getX() + w * ((float) b + 0.5f)), value (0), value (1));
        g.setColour (colours::barDark.withAlpha (0.8f).interpolatedWith (colours::bar.brighter (0.15f), amount));
        g.fillRect (Rectangle<float> (r.getX() + w * (float) b + 0.6f, r.getBottom() - h, w - 1.2f, h));
    }

    // --- Was gerade fehlt, im selben Maßstab wie die Kurve daneben
    const auto drop = 1.0f - processor.getDisplay().gain.load();
    Path line;
    for (int i = 0; i <= 100; ++i)
    {
        const auto x = r.getX() + r.getWidth() * (float) i / 100.0f;
        const auto y = inner.getY() + inner.getHeight() * drop * weightAt (hzForX (x), value (0), value (1));
        if (i == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
    }
    auto area = line;
    area.lineTo (r.getTopRight()); area.lineTo (r.getTopLeft()); area.closeSubPath();
    g.setColour (colours::axis.withAlpha (0.35f));
    g.fillPath (area);

    const auto a = xForHz (jmin (value (0), value (1))), b = xForHz (jmax (value (0), value (1)));
    g.setColour (colours::screen.withAlpha (0.55f));
    g.fillRect (Rectangle<float>::leftTopRightBottom (r.getX(), r.getY(), a, r.getBottom()));
    g.fillRect (Rectangle<float>::leftTopRightBottom (b, r.getY(), r.getRight(), r.getBottom()));
    ducks::DuckLookAndFeel::strokeGlowing (g, line);

    g.setFont (look.font (16.0f));
    g.setColour (Colour (0xffcfc8ff));
    for (auto [hz, text] : { std::pair<float, const char*> { 100.0f, "100" }, { 1000.0f, "1k" }, { 10000.0f, "10k" } })
        g.drawText (text, Rectangle<float> (xForHz (hz) + 4.0f, r.getBottom() - 17.0f, 30.0f, 16.0f), Justification::centredLeft, false);

    for (int h = 0; h < 2; ++h)
    {
        const auto x = jlimit (r.getX() + 4.0f, r.getRight() - 4.0f, xForHz (value (h)));
        const bool on = hover == h || drag == h;
        g.setColour (on ? colours::point.brighter (0.5f) : colours::point);
        g.fillRect (Rectangle<float> (x - 0.75f, r.getY(), 1.5f, r.getHeight()));
        g.fillRect (Rectangle<float> (on ? 10.0f : 8.0f, 22.0f).withCentre ({ x, r.getCentreY() }));
        if (on)
        {
            const auto left = x > r.getCentreX();
            g.setFont (look.font (20.0f));
            g.drawText (params[(size_t) h]->getCurrentValueAsText(), Rectangle<float> (left ? x - 90.0f : x + 10.0f, r.getCentreY() - 10.0f, 80.0f, 20.0f),
                        left ? Justification::centredRight : Justification::centredLeft, false);
        }
    }
}

int RangeDisplay::handleAt (float x) const
{
    if (! showsSpectrum()) return -1;
    const auto a = std::abs (jmax (plot().getX() + 4.0f, xForHz (value (0))) - x), b = std::abs (jmin (plot().getRight() - 4.0f, xForHz (value (1))) - x);
    return jmin (a, b) > 11.0f ? -1 : a <= b ? 0 : 1;
}

void RangeDisplay::mouseMove (const MouseEvent& e)
{
    hover = handleAt (e.position.x);
    setMouseCursor (hover >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::NormalCursor);
}

void RangeDisplay::mouseDown (const MouseEvent& e)
{
    drag = handleAt (e.position.x);
    if (drag >= 0) params[(size_t) drag]->beginChangeGesture();
}

void RangeDisplay::mouseDrag (const MouseEvent& e)
{
    if (drag < 0) return;
    const auto hz = hzForX (e.position.x);
    auto* p = params[(size_t) drag];
    p->setValueNotifyingHost (p->convertTo0to1 (jlimit (20.0f, 20000.0f, drag == 0 ? jmin (hz, value (1) / 1.2f) : jmax (hz, value (0) * 1.2f))));
}

void RangeDisplay::mouseUp (const MouseEvent&)
{
    if (drag >= 0) params[(size_t) drag]->endChangeGesture();
    drag = -1;
}
}
