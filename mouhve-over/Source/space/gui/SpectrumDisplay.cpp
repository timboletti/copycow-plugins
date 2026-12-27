#include "SpectrumDisplay.h"

namespace spaceduck
{
using namespace juce;
namespace colours = ducks::colours;

SpectrumDisplay::SpectrumDisplay (SpaceDuckProcessor& p, ducks::DuckLookAndFeel& l)
    : processor (p), look (l),
      params { p.state.getParameter (ids::lowCut), p.state.getParameter (ids::highCut),
               p.state.getParameter (ids::protectLow), p.state.getParameter (ids::protectHigh) },
      protectParam (p.state.getParameter (ids::protect))
{
    sc.fill (-120.0f); red.fill (0.0f);
    setTitle ("Spectrum");
}

Rectangle<float> SpectrumDisplay::plot() const { return getLocalBounds().toFloat(); }

float SpectrumDisplay::xForHz (float hz) const
{
    const auto r = plot();
    return r.getX() + r.getWidth() * std::log (hz / DisplayData::minHz) / std::log (DisplayData::maxHz / DisplayData::minHz);
}
float SpectrumDisplay::hzForX (float x) const
{
    const auto r = plot();
    return DisplayData::minHz * std::pow (DisplayData::maxHz / DisplayData::minHz, jlimit (0.0f, 1.0f, (x - r.getX()) / r.getWidth()));
}

void SpectrumDisplay::analyseBass()
{
    auto& d = processor.getDisplay();
    const auto fs = d.sampleRate.load();
    const auto order = fs <= 50000.0 ? 13 : fs <= 100000.0 ? 14 : 15;
    const auto n = 1 << order;
    if (fft == nullptr || fft->getSize() != n)
    {
        fft = std::make_unique<dsp::FFT> (order);
        buffer.resize ((size_t) n * 2);
        window.resize ((size_t) n);
        for (int i = 0; i < n; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / (float) n);
    }
    const auto end = d.scopePosition.load (std::memory_order_acquire);
    for (int i = 0; i < n; ++i)
        buffer[(size_t) i] = window[(size_t) i] * d.scope[(size_t) ((end - n + i + DisplayData::scopeSize) % DisplayData::scopeSize)].load (std::memory_order_relaxed);
    std::fill (buffer.begin() + n, buffer.end(), 0.0f);
    fft->performFrequencyOnlyForwardTransform (buffer.data(), true);

    const auto binHz = (float) fs / (float) n;
    auto dbAt = [&] (int k) { return Decibels::gainToDecibels (buffer[(size_t) jlimit (1, n / 2, k)] * 4.0f / (float) n, -120.0f); };
    for (size_t i = 0; i < bass.size(); ++i)
    {
        const auto x = DisplayData::minHz * std::pow (1000.0f, (float) i / (float) (bass.size() - 1)) / binHz;
        const auto k = (int) x;
        auto t = x - (float) k;
        t = t * t * (3.0f - 2.0f * t);
        bass[i] = dbAt (k) * (1.0f - t) + dbAt (k + 1) * t;
    }
}

void SpectrumDisplay::update (float seconds)
{
    analyseBass();
    auto& d = processor.getDisplay();
    float loudest = -120.0f, own = -120.0f;
    for (size_t i = 0; i < sc.size(); ++i)
    {
        auto follow = [seconds] (float& v, float target, float fall) { v = jmax (target, v - fall * seconds); };
        const auto octave = std::log2 (20.0f) + (float) i / (float) (sc.size() - 1) * std::log2 (1000.0f);
        // Höhen werden wie üblich angehoben gezeigt (+3 dB/Okt.), der Bass bleibt in voller Höhe
        const auto tilt = 3.0f * (jmax (octave, std::log2 (200.0f)) - std::log2 (1000.0f));
        const auto fine = jlimit (0.0f, 1.0f, std::log2 (400.0f) - octave);      // unter 200 Hz ganz fein
        const auto raw = d.sidechainDb[i].load (std::memory_order_relaxed) * (1.0f - fine) + bass[i] * fine;
        loudest = jmax (loudest, raw);
        follow (sc[i], raw + tilt, 60.0f);
        own = jmax (own, d.mainDb[i].load (std::memory_order_relaxed));
        red[i] = d.reductionDb[i].load (std::memory_order_relaxed);
    }
    idleSeconds = own > -80.0f ? 0.0f : idleSeconds + seconds;
    quietSeconds = loudest > -80.0f ? 0.0f : quietSeconds + seconds;
    repaint();
}

void SpectrumDisplay::paint (Graphics& g)
{
    const auto r = plot();
    const std::array<int, 8> marks { 50, 100, 200, 500, 1000, 2000, 5000, 10000 };
    g.setColour (colours::grid);
    for (auto hz : marks) g.fillRect (Rectangle<float> (xForHz ((float) hz), r.getY(), 1.0f, r.getHeight()));
    const auto range = rangeFor (processor.state.getRawParameterValue (ids::amount)->load());
    const auto redY = [&] (float db) { return r.getY() + 20.0f + 110.0f / 173.0f * r.getHeight() * sinkFor (db, range); };
    const std::array<int, 4> depths { 3, 6, 12, 24 };
    for (auto db : depths) if ((float) db < range) g.fillRect (Rectangle<float> (r.getX(), redY ((float) db), r.getWidth(), 1.0f));

    auto curve = [&] (const std::array<float, DisplayData::numPoints>& v, auto&& toY)
    {
        Path p;
        for (size_t i = 0; i < v.size(); ++i)
        {
            const auto x = r.getX() + r.getWidth() * (float) i / (float) (v.size() - 1);
            const auto y = jlimit (r.getY(), r.getBottom(), toY (v[i]));
            if (i == 0) p.startNewSubPath (x, y); else p.lineTo (x, y);
        }
        return p;
    };
    auto closed = [&] (Path p, float y) { p.lineTo (r.getRight(), y); p.lineTo (r.getX(), y); p.closeSubPath(); return p; };
    auto levelY = [&] (float db) { return jmap (jlimit (-84.0f, 0.0f, db), -84.0f, 0.0f, r.getBottom(), r.getY() + r.getHeight() * 0.15f); };

    // --- Zaun: Querlatten, davor 32 Latten über den ganzen Frequenzbereich
    const auto redPath = curve (red, redY);
    const auto step = r.getWidth() / (float) numPickets;
    auto redAt = [&] (float x) { return red[(size_t) jlimit (0, (int) red.size() - 1, roundToInt ((x - r.getX()) / r.getWidth() * (float) (red.size() - 1)))]; };
    auto tipAt = [&] (float x) { return redY (redAt (x)) + 8.0f; };
    for (auto share : { 0.36f, 0.74f })
    {
        Path rail;
        for (float x = r.getX(); x <= r.getRight(); x += 4.0f)
        {
            const Point<float> p (x, tipAt (x) + (r.getBottom() - tipAt (x)) * share);
            if (x <= r.getX()) rail.startNewSubPath (p); else rail.lineTo (p);
        }
        g.setColour (colours::bar.withAlpha (0.9f));
        g.strokePath (rail, PathStrokeType (7.0f));
    }
    for (int i = 0; i < numPickets; ++i)
    {
        const auto x = r.getX() + step * ((float) i + 0.5f), half = step * 0.36f, tip = tipAt (x), sink = sinkFor (redAt (x), range);
        Path p;
        p.startNewSubPath (x - half, r.getBottom()); p.lineTo (x - half, tip + 9.0f); p.lineTo (x, tip); p.lineTo (x + half, tip + 9.0f); p.lineTo (x + half, r.getBottom());
        const auto lit = jmin (1.0f, sink * 1.5f);
        g.setColour (colours::barDark.interpolatedWith (colours::hot, lit * 0.45f));
        g.fillPath (p);
        g.setColour (colours::axis.withAlpha (0.55f).interpolatedWith (colours::hot, lit));
        g.strokePath (p, PathStrokeType (1.5f + lit));
        g.setColour (colours::axis.withAlpha (0.8f));
        for (auto share : { 0.36f, 0.74f }) g.fillEllipse (Rectangle<float> (3.0f, 3.0f).withCentre ({ x, tip + (r.getBottom() - tip) * share }));
    }

    // --- Sidechain
    const auto scPath = curve (sc, levelY);
    g.setColour (colours::axis.withAlpha (0.14f));
    g.fillPath (closed (scPath, r.getBottom()));
    g.setColour (Colour (0xffcfc8ff));
    g.strokePath (scPath, PathStrokeType (1.6f));

    // --- Nicht bearbeitete Bereiche
    g.setColour (colours::screen.withAlpha (0.65f));
    g.fillRect (Rectangle<float>::leftTopRightBottom (r.getX(), r.getY(), xForHz (value (low)), r.getBottom()));
    g.fillRect (Rectangle<float>::leftTopRightBottom (xForHz (value (high)), r.getY(), r.getRight(), r.getBottom()));
    if (protectOn())
    {
        const auto a = xForHz (value (protectLow)), b = xForHz (value (protectHigh));
        const auto zone = Rectangle<float>::leftTopRightBottom (jmin (a, b), r.getY(), jmax (a, b), r.getBottom());
        g.setColour (colours::hot.withAlpha (0.24f));
        g.fillRect (zone);
        if (zone.getWidth() > 66.0f)
        {
            g.setColour (colours::name);
            g.setFont (look.font (18.0f));
            g.drawText ("PROTECT", zone.withTrimmedTop (r.getHeight() * 0.56f).withHeight (18.0f), Justification::centred, false);
        }
    }
    ducks::DuckLookAndFeel::strokeGlowing (g, redPath);

    // --- Beschriftung
    g.setFont (look.font (16.0f));
    auto label = [&] (const String& text, float x, float y)
    {
        const auto box = Rectangle<float> (x, y, (float) GlyphArrangement::getStringWidthInt (look.font (16.0f), text) + 5.0f, 14.0f);
        g.setColour (colours::screen);
        g.fillRect (box);
        g.setColour (Colour (0xffcfc8ff));
        g.drawText (text, box, Justification::centred, false);
    };
    for (auto hz : marks) label (hz < 1000 ? String (hz) : String (hz / 1000) + "k", xForHz ((float) hz) + 3.0f, r.getBottom() - 16.0f);
    for (auto db : depths) if ((float) db < range) label ("-" + String (db), r.getRight() - 42.0f, redY ((float) db) - 7.0f);

    // --- Griffe
    auto handle = [&] (Handle h, Colour c)
    {
        const auto x = jlimit (r.getX() + 4.0f, r.getRight() - 4.0f, xForHz (value (h)));
        const bool on = hover == h || drag == h;
        g.setColour (on ? c.brighter (0.5f) : c);
        g.fillRect (Rectangle<float> (x - 0.75f, r.getY(), 1.5f, r.getHeight()));
        g.fillRect (Rectangle<float> (on ? 10.0f : 8.0f, 22.0f).withCentre ({ x, r.getBottom() - 41.0f }));
        if (on)
        {
            const auto left = x > r.getRight() - 90.0f;
            g.setFont (look.font (20.0f));
            g.drawText (params[(size_t) h]->getCurrentValueAsText(),
                        Rectangle<float> (left ? x - 90.0f : x + 10.0f, r.getBottom() - 51.0f, 80.0f, 20.0f),
                        left ? Justification::centredRight : Justification::centredLeft, false);
        }
    };
    if (protectOn()) { handle (protectLow, colours::hot); handle (protectHigh, colours::hot); }
    handle (low, colours::point);
    handle (high, colours::point);

    // --- Zustand
    auto message = [&] (const String& title, const String& hint)
    {
        auto box = r.withSizeKeepingCentre (610.0f, 54.0f);
        g.setColour (colours::screen);
        g.fillRect (box);
        box.reduce (0.0f, 4.0f);
        g.setColour (colours::name);
        g.setFont (look.font (22.0f));
        g.drawText (title, box.removeFromTop (23.0f), Justification::centred, false);
        g.setColour (colours::value);
        g.setFont (look.font (18.0f));
        g.drawText (hint, box, Justification::centred, false);
    };
    if (quietSeconds > 1.5f)
        message (processor.isSidechainConnected() ? "No sidechain signal" : "Sidechain input is off", "Choose a source in the Sidechain section of your DAW, then press play.");
    else if (idleSeconds > 1.5f)
        message ("Nothing to duck on this track", "Put the plugin on the track that should make room, for example the bass.");
}

SpectrumDisplay::Handle SpectrumDisplay::handleAt (Point<float> p) const
{
    if (! plot().contains (p)) return none;
    auto best = none;
    float distance = 9.0f;
    auto test = [&] (Handle h)
    {
        const auto d = std::abs (jlimit (plot().getX(), plot().getRight(), xForHz (value (h))) - p.x);
        if (d < distance) { distance = d; best = h; }
    };
    test (low); test (high);
    if (protectOn())
    {
        test (protectLow); test (protectHigh);
        if (best == none && p.x > xForHz (value (protectLow)) && p.x < xForHz (value (protectHigh))) return protectBody;
    }
    return best;
}

void SpectrumDisplay::setValue (Handle h, float hz)
{
    auto* p = params[(size_t) h];
    p->setValueNotifyingHost (p->convertTo0to1 (jlimit (20.0f, 20000.0f, hz)));
}

void SpectrumDisplay::mouseMove (const MouseEvent& e)
{
    const auto h = handleAt (e.position);
    if (h != hover) { hover = h; repaint(); }
    setMouseCursor (h == none ? MouseCursor::NormalCursor : h == protectBody ? MouseCursor::DraggingHandCursor
                                                                            : MouseCursor::LeftRightResizeCursor);
}
void SpectrumDisplay::mouseExit (const MouseEvent&) { hover = none; repaint(); }

void SpectrumDisplay::mouseDown (const MouseEvent& e)
{
    drag = handleAt (e.position);
    if (drag == none) return;
    if (drag == protectBody)
    {
        dragStartHz = hzForX (e.position.x);
        dragStartLow = value (protectLow);
        dragStartHigh = value (protectHigh);
        params[protectLow]->beginChangeGesture();
        params[protectHigh]->beginChangeGesture();
    }
    else params[(size_t) drag]->beginChangeGesture();
}

void SpectrumDisplay::mouseDrag (const MouseEvent& e)
{
    const auto hz = hzForX (e.position.x);
    constexpr float gap = 1.2f;
    switch (drag)
    {
        case low:         setValue (low, jmin (hz, value (high) / gap)); break;
        case high:        setValue (high, jmax (hz, value (low) * gap)); break;
        case protectLow:  setValue (protectLow, jmin (hz, value (protectHigh) / gap)); break;
        case protectHigh: setValue (protectHigh, jmax (hz, value (protectLow) * gap)); break;
        case protectBody:
        {
            const auto k = jlimit (20.0f / dragStartLow, 20000.0f / dragStartHigh, hz / dragStartHz);
            setValue (protectLow, dragStartLow * k);
            setValue (protectHigh, dragStartHigh * k);
            break;
        }
        case none: break;
    }
}

void SpectrumDisplay::mouseUp (const MouseEvent&)
{
    if (drag == protectBody) { params[protectLow]->endChangeGesture(); params[protectHigh]->endChangeGesture(); }
    else if (drag != none) params[(size_t) drag]->endChangeGesture();
    drag = none;
    repaint();
}

void LevelMeter::update (float seconds)
{
    const auto peak = processor.getDisplay().sidechainPeak.exchange (0.0f, std::memory_order_relaxed);
    const auto db = Decibels::gainToDecibels (peak, -90.0f);
    level = jmax (db, level - 40.0f * seconds);
    holdAge += seconds;
    if (db >= hold) { hold = db; holdAge = 0.0f; }
    else if (holdAge > 1.2f) hold = jmax (level, hold - 30.0f * seconds);
    repaint();
}

void LevelMeter::paint (Graphics& g)
{
    auto r = getLocalBounds().toFloat();
    const auto label = r.removeFromBottom (18.0f);
    auto y = [&] (float db) { return jmap (jlimit (-60.0f, 6.0f, db), -60.0f, 6.0f, r.getBottom(), r.getY()); };
    g.setColour (colours::barDark.withAlpha (0.55f));
    g.fillRect (r);
    g.setColour (colours::value.withAlpha (0.8f));
    g.fillRect (r.withTop (y (jmin (level, 0.0f))));
    if (level > 0.0f) { g.setColour (colours::hot); g.fillRect (r.withTop (y (level)).withBottom (y (0.0f))); }
    if (hold > -59.0f) { g.setColour (colours::point); g.fillRect (r.getX(), y (hold), r.getWidth(), 2.0f); }
    g.setColour (colours::label);
    g.setFont (look.font (16.0f));
    g.drawText ("SC", label, Justification::centred, false);
}
}
