#include "HerdScreen.h"

using namespace copycow;

namespace
{
    const juce::Colour back { 0xff08061a }, night { 0xff0d0a26 }, panel { 0xff33205f }, key { 0xff5b2f9c }, grid { 0xff3b2f78 }, pink { 0xffff3d8b }, rose { 0xffff6ba6 },
                       mint { 0xff7dffe6 }, yellow { 0xffffe45c }, lilac { 0xffb79bff }, pale { 0xffb3a6ea }, violet { 0xff7a5cff }, plum { 0xff33205f }, cream { 0xfff6ecd0 }, ink { 0xff120b2c };
    // One coat per cow, so that you can tell them apart
    const juce::Colour coats[] = { juce::Colour (0xffb79bff), juce::Colour (0xff7dffe6), juce::Colour (0xffffc766), juce::Colour (0xffff8fb8), juce::Colour (0xffa8e86a), juce::Colour (0xff8fb6ff) };
    constexpr float pi = juce::MathConstants<float>::pi, fence = 158;
    const juce::PathStrokeType penOf (float w) { return { w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }
    float toward (float v, float target, float dt, float speed) { return v + (target - v) * (1.0f - std::exp (-dt * speed)); }
    juce::String noteName (int n) { return juce::MidiMessage::getMidiNoteName (n, true, true, 3); }
    constexpr int listTop = 38, listRow = 22, listLeft = 118, listColumns = 5, listWidth = 152;
}

HerdScreen::HerdScreen (MooseqProcessor& p) : processor (p)
{
    setTitle ("Herd");
    setOpaque (true);
    for (int i = 0; i < numSteps; ++i)
    {
        shown[(size_t) i] = p.foods (i);
        swapped[(size_t) i] = -1;
    }
    for (int i = 0; i < maxCows; ++i)
        cows[(size_t) i].x = cowX (i, 4);
}

float HerdScreen::cowX (int place, int size)
{
    const float gap = juce::jmin (190.0f, 840.0f / (float) juce::jmax (1, size));
    return 440.0f + gap * ((float) place - (float) (size - 1) / 2);
}

juce::Rectangle<float> HerdScreen::bucket (int food)
{
    return food == empty ? juce::Rectangle<float> (bucketLeft + 8 * bucketWidth + 2, bucketTop, 44, 34)
                         : juce::Rectangle<float> (bucketLeft + (float) (food - 1) * bucketWidth + 2, bucketTop, bucketWidth - 4, 34);
}

juce::Rectangle<int> HerdScreen::chip (int c)
{
    const int x[] = { 262, 474, 532, 582, 648, 778 }, w[] = { 54, 54, 46, 62, 94, 90 };
    return { x[c], 6, w[c], 23 };
}

void HerdScreen::message (const juce::String& what, const juce::String& value)
{
    messageWhat = what;
    messageValue = value;
    messageLife = 1.8f;
    repaint();
}

float HerdScreen::headY (int rank) const
{
    const auto& c = cows[(size_t) rank];
    const float asleep = processor.isAsleep (rank) ? 9.0f : 0.0f;
    return 116.0f + 14.0f * (1.0f - c.size) + asleep - c.lift + (1.0f - c.there) * 90.0f - moodSpaced * (9.0f + 5.0f * std::sin (time * 1.1f + (float) rank * 1.7f));
}
juce::Point<float> HerdScreen::mouthOf (int rank) const { return { cows[(size_t) rank].x, headY (rank) + 40.0f * cows[(size_t) rank].size }; }

//============================================================================== movement
void HerdScreen::play (const LiveView::Step& s)
{
    const auto place = (size_t) s.index;
    const auto f = (Foods) s.foods;
    number = s.number;
    shaken[place].offset = s.offset;
    lastStep = s.seconds;
    current = s.index;
    flash[place] = 1;
    swapped[place] = s.swapped ? f : -1;

    int first = -1;
    for (int rank = 0; rank < maxCows; ++rank)
    {
        if ((s.mouths >> rank & 1) == 0)
            continue;
        if (first < 0)
            first = rank;
        auto& c = cows[(size_t) rank];
        c.mouth = 1;
        c.glow = 1;
        c.chew = 1;
        c.octave = s.octave;
        c.badge = s.octave != 0 ? 1.0f : 0.0f;
        c.lift = juce::jlimit (-6.0f, 16.0f, 5.0f * (float) s.octave);
        // Too fast to follow: then she only lights up
        if (s.seconds > 0.09f && flights.size() < 24)
            flights.push_back ({ f, slotCentre (s.index), rank, 0, juce::jmin (0.16f, s.seconds * 0.8f) });
        if (has (f | (Foods) processor.view.treats[(size_t) rank].load(), chili))
            for (int i = 0; i < 5 && puffs.size() < 90; ++i)
            {
                const auto m = mouthOf (rank);
                puffs.push_back ({ m.x + random (-12, 12), m.y, random (-45, 45), random (-20, 30), 1, juce::Colour (dice.nextBool() ? 0xffff5a2a : 0xffffc03a) });
            }
    }
    if (first >= 0)
        eaten[place] = 1;

    static const char* const words[] = { "", "HIC", "OOPS", "HUH", "ZZZ", "WOW" };
    if (s.say != nothing && s.say != zzz)
        bubble = { words[s.say], first >= 0 ? first : line.empty() ? 0 : line[(size_t) (s.index % (int) line.size())], 1.0f };
}

void HerdScreen::tick (float dt)
{
    time += dt;
    auto& view = processor.view;
    {
        const auto read = view.fifo.read (view.fifo.getNumReady());
        for (int i = 0; i < read.blockSize1; ++i) play (view.steps[(size_t) (read.startIndex1 + i)]);
        for (int i = 0; i < read.blockSize2; ++i) play (view.steps[(size_t) (read.startIndex2 + i)]);
    }
    if (view.playhead < 0)
        current = -1;
    else
        turning += dt * juce::jmin (260.0f, slotWidth / lastStep) * 0.5f;

    // The herd: who is there and where
    const int size = view.cows;
    line = processor.herdLine();
    for (int rank = 0; rank < maxCows; ++rank)
    {
        auto& c = cows[(size_t) rank];
        const bool here = rank < size;
        const int note = here ? view.notes[(size_t) rank].load() : -1;
        if (here)
        {
            c.note = note;
            const float target = juce::jlimit (0.7f, 1.12f, 1.12f - (float) (note - 40) * 0.0105f) * (size > 5 ? 0.92f : 1.0f);
            const int place = (int) (std::find (line.begin(), line.end(), rank) - line.begin());
            const float x = drag == Drag::cow && moved && grabbed == rank ? hand.x : cowX (place, size);
            if (c.there < 0.02f) { c.x = x; c.size = target; }
            c.size = toward (c.size, target, dt, 12);
            c.x = toward (c.x, x, dt, drag == Drag::cow && grabbed == rank ? 40.0f : 11.0f);
        }
        c.there = toward (c.there, here ? 1.0f : 0.0f, dt, 14);
        c.mouth = juce::jmax (0.0f, c.mouth - dt / juce::jlimit (0.12f, 0.5f, lastStep * 1.4f));
        c.glow = juce::jmax (0.0f, c.glow - dt * 3);
        c.chew = juce::jmax (0.0f, c.chew - dt * 0.5f);
        c.badge = juce::jmax (0.0f, c.badge - dt * 1.4f);
        if (c.glow <= 0) c.lift = toward (c.lift, 0, dt, 5);
    }

    // The belt: new food falls onto it
    for (int i = 0; i < numSteps; ++i)
    {
        const auto n = (size_t) i;
        const auto f = processor.foods (i);
        if (f != shown[n])
        {
            shown[n] = f;
            swapped[n] = -1;
            eaten[n] = 0;
            drop[n] = drag == Drag::none ? 0.5f + 0.022f * (float) i : 0.2f;
        }
        drop[n] = juce::jmax (0.0f, drop[n] - dt);
        eaten[n] = juce::jmax (0.0f, eaten[n] - dt / juce::jlimit (0.25f, 0.8f, lastStep * 4));
        flash[n] = juce::jmax (0.0f, flash[n] - dt / juce::jlimit (0.1f, 0.6f, lastStep * 1.6f));
        if (flash[n] <= 0) swapped[n] = -1;
    }
    for (auto& f : flights) f.life += dt / f.time;
    flights.erase (std::remove_if (flights.begin(), flights.end(), [] (auto& f) { return f.life >= 1; }), flights.end());
    for (auto& p : puffs) { p.life -= dt * 2.2f; p.vy -= 60 * dt; p.x += p.vx * dt; p.y += p.vy * dt; }
    puffs.erase (std::remove_if (puffs.begin(), puffs.end(), [] (auto& p) { return p.life <= 0; }), puffs.end());

    updateRoll();

    const auto on = [this] (const char* id) { return processor.value (id) > 0.5f ? 1.0f : 0.0f; };
    moodDrunk  = toward (moodDrunk, on ("drunk"), dt, 5);
    moodStoned = toward (moodStoned, on ("stoned"), dt, 5);
    moodSpaced = toward (moodSpaced, on ("spaced"), dt, 5);
    bubble.life = juce::jmax (0.0f, bubble.life - dt * 1.1f);
    messageLife = juce::jmax (0.0f, messageLife - dt);
    repaint();
}

//============================================================================== picture
void HerdScreen::paint (juce::Graphics& g)
{
    g.fillAll (back);
    if (listOpen)
    {
        paintList (g);
    }
    else
    {
        paintSky (g);
        // Rails behind the cows, then the cows, back to front by size
        g.setColour (juce::Colour (0xff2a1f58));
        g.fillRect (0.0f, fence - 26, (float) width, 5.0f);
        std::array<int, maxCows> order { 0, 1, 2, 3, 4, 5 };
        if (drag == Drag::cow && grabbed >= 0)
            std::swap (order[(size_t) grabbed], order[maxCows - 1]);
        for (int rank : order)
            if (cows[(size_t) rank].there > 0.02f)
                paintCow (g, rank);
        paintRoll (g);
        paintBelt (g);
        for (auto& f : flights)
        {
            const auto to = mouthOf (f.cow);
            const float x = f.from.x + (to.x - f.from.x) * f.life, y = f.from.y + (to.y - f.from.y) * f.life - std::sin (f.life * pi) * 34;
            drawFoods (g, f.foods, { x, y }, 26.0f - 9.0f * f.life);
        }
        for (auto& p : puffs)
        {
            g.setColour (p.colour.withAlpha (p.life));
            g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre ({ p.x, p.y }));
        }
        if (bubble.life > 0)
        {
            const auto& c = cows[(size_t) bubble.cow];
            const float w = ScreenText::width (bubble.text, 20) + 14, x = juce::jlimit (6.0f, width - w - 6.0f, c.x + 30 * c.size), y = juce::jmax (38.0f, headY (bubble.cow) - 52 * c.size);
            g.setColour (cream.withAlpha (juce::jmin (1.0f, bubble.life * 3)));
            g.fillRoundedRectangle (x, y, w, 21, 6);
            juce::Path tip; tip.addTriangle (x + 9, y + 19, x + 19, y + 19, x + 5, y + 28); g.fillPath (tip);
            ScreenText::draw (g, bubble.text, x + w / 2, y + 10, 20, ink.withAlpha (juce::jmin (1.0f, bubble.life * 3)), ScreenText::centre);
        }
        if (processor.view.cows == 0)
        {
            ScreenText::draw (g, "THE HERD IS YOUR CHORD", width / 2.0f, 92, 30, yellow, ScreenText::centre);
            ScreenText::draw (g, "HOLD SOME KEYS, EVERY NOTE BRINGS A COW", width / 2.0f, 120, 22, mint, ScreenText::centre);
        }
        cached (g, bucketLayer, juce::String ((int) chosen), { 0, 342, width, 42 }, [this] (auto& layer) { paintBuckets (layer); });
        if (drag == Drag::bucket && moved)
            drawFood (g, chosen, hand, 40);
        juce::String state;
        for (const char* id : { "hold", "sound", "drunk", "stoned", "spaced", "restart" })
            state << (processor.value (id) > 0.5f ? 1 : 0);
        state << (processor.jam ? "j" : "") << (processor.canUndo() ? "u" : "") << processor.presetName();
        if (messageLife > 0)
            state << "|" << messageWhat << "|" << messageValue;
        cached (g, barLayer, state, { 0, 0, width, 33 }, [this] (auto& layer) { paintBar (layer); });
        if (processor.value ("bypass") > 0.5f)
        {
            g.setColour (back.withAlpha (0.65f));
            g.fillAll();
        }
    }

    const auto clip = g.getClipBounds();
    g.setColour (juce::Colours::black.withAlpha (0.2f));
    for (int y = clip.getY() / 3 * 3; y < clip.getBottom(); y += 3)
        g.fillRect (clip.getX(), y, clip.getWidth(), 1);
}

/** Draws an area once and keeps the picture until its key changes. */
void HerdScreen::cached (juce::Graphics& g, Layer& layer, const juce::String& now, juce::Rectangle<int> area, const std::function<void (juce::Graphics&)>& draw) const
{
    const float scale = juce::jlimit (1.0f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
    if (layer.key != now || ! juce::approximatelyEqual (layer.scale, scale))
    {
        layer.key = now;
        layer.scale = scale;
        layer.image = juce::Image (juce::Image::ARGB, juce::roundToInt ((float) area.getWidth() * scale), juce::roundToInt ((float) area.getHeight() * scale), true);
        juce::Graphics inner (layer.image);
        inner.addTransform (juce::AffineTransform::translation ((float) -area.getX(), (float) -area.getY()).scaled (scale));
        draw (inner);
    }
    g.setOpacity (1.0f);
    g.drawImage (layer.image, area.toFloat());
}

void HerdScreen::paintBar (juce::Graphics& g) const
{
    g.setColour (juce::Colour (0xff100c2c));
    g.fillRect (0, 0, width, 33);
    ScreenText::draw (g, "<", 12, 17, 24, mint);
    ScreenText::draw (g, processor.presetName(), 137, 17, 22, yellow, ScreenText::centre);
    ScreenText::draw (g, ">", 250, 17, 24, mint);

    const auto tag = [&g] (int c, const char* text, bool on, juce::Colour colour)
    {
        const auto r = chip (c);
        g.setColour (on ? key : juce::Colour (0xff1d164a));
        g.fillRect (r);
        ScreenText::draw (g, text, (float) r.getCentreX(), (float) r.getCentreY(), 19, colour, ScreenText::centre);
    };
    tag (undoChip, "UNDO", false, processor.canUndo() ? mint : grid.brighter (0.3f));
    const bool hold = processor.value ("hold") > 0.5f, sound = processor.value ("sound") > 0.5f && ! processor.isMidiEffect();
    tag (holdChip, "HOLD", hold, hold ? juce::Colours::white : pale);
    tag (jamChip, "JAM", processor.jam, processor.jam ? juce::Colours::white : pale);
    tag (soundChip, sound ? "SOUND" : "MIDI", sound, sound ? juce::Colours::white : rose);
    tag (clipChip, "DRAG MIDI", false, mint);
    const bool restart = processor.value ("restart") > 0.5f;
    tag (restartChip, "RESTART", restart, restart ? juce::Colours::white : pale);

    if (messageLife > 0)
    {
        const float x = ScreenText::width (messageValue, 20), what = ScreenText::width (messageWhat, 20);
        const bool both = messageWhat.isNotEmpty() && x + what < 132;
        const float left = 395 - (x + (both ? what + 8 : 0)) / 2;
        if (both)
            ScreenText::draw (g, messageWhat, left, 17, 20, rose);
        ScreenText::draw (g, messageValue, left + (both ? what + 8 : 0), 17, 20, mint);
        return;
    }
    static const char* const names[] = { "SOBER", "DRUNK", "STONED", "CROSSFADED", "SPACED OUT", "LOST IN SPACE", "HIGH ORBIT", "TOTALLY GONE" };
    static const juce::uint32 colours[] = { 0xffa79ae0, 0xffff9d3d, 0xff8dff6a, 0xffffe45c, 0xffb79bff, 0xffff6ba6, 0xff7dffe6, 0xffff3d8b };
    const int mood = (processor.value ("drunk") > 0.5f ? 1 : 0) | (processor.value ("stoned") > 0.5f ? 2 : 0) | (processor.value ("spaced") > 0.5f ? 4 : 0);
    ScreenText::draw (g, names[mood], 395, 17, 22, juce::Colour (colours[mood]), ScreenText::centre);
}

void HerdScreen::paintSky (juce::Graphics& g) const
{
    g.setGradientFill ({ juce::Colour (0xff171040), 0, 33, night, 0, 198, false });
    g.fillRect (0, 33, width, 165);
    // Far hills, a moon and a barn
    g.setColour (juce::Colour (0xffffe9a0).withAlpha (0.9f));
    g.fillEllipse (826, 44, 24, 24);
    g.setColour (juce::Colour (0xff171040));
    g.fillEllipse (820, 41, 22, 22);
    juce::Path hills;
    hills.startNewSubPath (0, 118);
    hills.cubicTo (150, 78, 260, 128, 420, 104);
    hills.cubicTo (560, 82, 700, 132, (float) width, 92);
    hills.lineTo ((float) width, 198);
    hills.lineTo (0, 198);
    hills.closeSubPath();
    g.setColour (juce::Colour (0xff1c1448));
    g.fillPath (hills);

    if (moodSpaced > 0.02f)
        for (int j = 0; j < 60; ++j)
        {
            const float size = j % 7 ? 1.6f : 2.6f;
            g.setColour ((j % 5 ? pale : juce::Colours::white).withAlpha (moodSpaced * (0.25f + 0.5f * std::abs (std::sin (time * 0.7f + (float) j)))));
            g.fillRect (std::fmod ((float) j * 137.5f, (float) width), 36.0f + std::fmod ((float) j * 61.8f, 118.0f), size, size);
        }
    if (moodStoned > 0.02f)
        for (int j = 0; j < 7; ++j)
        {
            const float u = std::fmod (time * 0.035f + (float) j * 0.145f, 1.0f), x = -100 + u * (width + 200), y = 78 + (float) (j * 37 % 80) + std::sin (time * 0.4f + (float) j) * 7;
            g.setColour (juce::Colour (0xff8dff6a).withAlpha (moodStoned * 0.12f * std::sin (u * pi)));
            g.fillEllipse (x - 105, y - 15, 210, 30);
        }
}

/** Every food is one shape in a box of `size`. */
void HerdScreen::drawFood (juce::Graphics& g, Food food, juce::Point<float> at, float size, float alpha)
{
    if (food == empty || food >= numFoods || alpha <= 0.01f)
        return;
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (size / 40.0f).translated (at));
    const auto fill = [&] (juce::uint32 c) { g.setColour (juce::Colour (c).withMultipliedAlpha (alpha)); };
    const auto line = [&] (std::initializer_list<float> p, float w)
    {
        juce::Path path; const auto* v = p.begin();
        path.startNewSubPath (v[0], v[1]);
        for (size_t i = 2; i + 1 < p.size(); i += 2) path.lineTo (v[i], v[i + 1]);
        g.strokePath (path, penOf (w));
    };
    const auto curve = [&] (float x0, float y0, float cx, float cy, float x1, float y1, float w)
    { juce::Path path; path.startNewSubPath (x0, y0); path.quadraticTo (cx, cy, x1, y1); g.strokePath (path, penOf (w)); };

    switch (food)
    {
        case hay:
            fill (0xffd9a02e); g.fillRoundedRectangle (-17, -10, 34, 22, 5);
            fill (0xffffe08a); for (int i = 0; i < 6; ++i) line ({ -13.0f + 5.0f * (float) i, -7.0f + (float) (i * 5 % 4), -9.0f + 5.0f * (float) i, 9.0f - (float) (i * 3 % 4) }, 1.8f);
            curve (-14, -10, -18, -15, -20, -17, 1.8f); curve (8, -10, 11, -16, 16, -17, 1.8f); curve (-3, -10, -2, -15, 2, -18, 1.8f);
            fill (0xff8a4f1a); g.fillRect (-9.5f, -10.0f, 3.0f, 22.0f); g.fillRect (6.5f, -10.0f, 3.0f, 22.0f);
            break;
        case apple:
        {
            juce::Path p; p.startNewSubPath (0, -8); p.cubicTo (6, -14, 17, -10, 15, 2); p.cubicTo (14, 12, 6, 17, 0, 13); p.cubicTo (-6, 17, -14, 12, -15, 2); p.cubicTo (-17, -10, -6, -14, 0, -8); p.closeSubPath();
            fill (0xffff3f5a); g.fillPath (p);
            fill (0xffff9fae); g.fillEllipse (-10, -6, 6, 8);
            fill (0xff8a5a2a); curve (0, -8, 0, -13, 3, -17, 2.4f);
            fill (0xff8dff6a); { juce::Path l; l.startNewSubPath (2, -13); l.quadraticTo (9, -21, 15, -15); l.quadraticTo (9, -10, 2, -13); g.fillPath (l); }
            break;
        }
        case pumpkin:
            fill (0xffc95d12); g.fillEllipse (-18, -9, 18, 24); g.fillEllipse (0, -9, 18, 24);
            fill (0xffff8c2a); g.fillEllipse (-12, -10, 24, 26);
            fill (0xffffb566); g.fillEllipse (-5, -10, 10, 26);
            fill (0xff5fae3a); curve (0, -10, -1, -15, 4, -18, 4);
            break;
        case turnip:
        {
            juce::Path p; p.startNewSubPath (-13, -3); p.cubicTo (-15, 8, -4, 10, 0, 20); p.cubicTo (4, 10, 15, 8, 13, -3); p.cubicTo (10, -11, -10, -11, -13, -3); p.closeSubPath();
            fill (0xfff4e9ff); g.fillPath (p);
            { juce::Graphics::ScopedSaveState s (g); g.reduceClipRegion (p); fill (0xffc05cff); g.fillRect (-20, -14, 40, 14); }
            fill (0xff7be35a); curve (-1, -9, -5, -15, -10, -18, 3.6f); curve (0, -9, 0, -15, 1, -20, 3.6f); curve (1, -9, 6, -14, 11, -17, 3.6f);
            break;
        }
        case chili:
        {
            juce::Path p; p.startNewSubPath (-13, -9); p.cubicTo (-6, -15, 2, -11, 3, -3); p.cubicTo (5, 7, 11, 11, 18, 12); p.cubicTo (6, 19, -8, 13, -11, 1); p.closeSubPath();
            fill (0xffff4a1c); g.fillPath (p);
            fill (0xffffb08a); curve (-6, -5, -4, 5, 4, 10, 2.2f);
            fill (0xff6fdc4a); g.fillEllipse (-16, -13, 11, 8); curve (-12, -11, -16, -15, -17, -19, 2.8f);
            break;
        }
        case salt:
        {
            juce::Path top, left, right;
            top.addQuadrilateral (0, -15, 15, -8, 0, 0, -15, -8); left.addQuadrilateral (-15, -8, 0, 0, 0, 16, -15, 8); right.addQuadrilateral (15, -8, 0, 0, 0, 16, 15, 8);
            fill (0xffffffff); g.fillPath (top); fill (0xffbfe9ff); g.fillPath (left); fill (0xff7fc2f0); g.fillPath (right);
            fill (0xffffffff); line ({ -19, -16, -19, -11 }, 1.8f); line ({ -21.5f, -13.5f, -16.5f, -13.5f }, 1.8f); line ({ 19, 9, 19, 14 }, 1.8f); line ({ 16.5f, 11.5f, 21.5f, 11.5f }, 1.8f);
            break;
        }
        case marble:
        {
            juce::ColourGradient c (juce::Colour (0xfff8ffff).withMultipliedAlpha (alpha), -5, -6, juce::Colour (0xff12b5a0).withMultipliedAlpha (alpha), 9, 13, true);
            g.setGradientFill (c); g.fillEllipse (-14, -14, 28, 28);
            fill (0xffff3d8b); curve (-10, 5, -2, -9, 9, -4, 4);
            fill (0xffffe45c); curve (-6, 10, 3, -2, 11, 3, 3);
            fill (0xffffffff); g.fillEllipse (-8, -10, 6, 4);
            break;
        }
        case trough:
        {
            juce::Path p; p.startNewSubPath (-19, -5); p.lineTo (19, -5); p.lineTo (14, 11); p.lineTo (-14, 11); p.closeSubPath();
            fill (0xffffd45a); for (float x : { -11.0f, 0.0f, 11.0f }) g.fillEllipse (x - 7, -13, 14, 14);
            fill (0xffb36a35); g.fillPath (p);
            fill (0xffe39a5a); g.fillRoundedRectangle (-21, -8, 42, 5, 2);
            fill (0xff7a4420); line ({ -11, 11, -14, 17 }, 3); line ({ 11, 11, 14, 17 }, 3);
            break;
        }
        case empty: case numFoods: break;
    }
}

void HerdScreen::drawFoods (juce::Graphics& g, Foods foods, juce::Point<float> at, float size, float alpha)
{
    std::array<Food, 8> all {};
    int n = 0;
    for (int f = hay; f < numFoods; ++f)
        if (has (foods, (Food) f))
            all[(size_t) n++] = (Food) f;
    static constexpr float two[][2] = { { -.36f, -.10f }, { .36f, .14f } }, three[][2] = { { -.42f, .22f }, { .42f, .22f }, { 0, -.26f } }, four[][2] = { { -.38f, -.26f }, { .38f, -.26f }, { -.38f, .27f }, { .38f, .27f } };
    if (n == 1)
        drawFood (g, all[0], at, size, alpha);
    else if (n == 2)
        for (int i = 0; i < 2; ++i) drawFood (g, all[(size_t) i], at + juce::Point<float> (two[i][0], two[i][1]) * size, size * 0.74f, alpha);
    else if (n == 3)
        for (int i = 0; i < 3; ++i) drawFood (g, all[(size_t) i], at + juce::Point<float> (three[i][0], three[i][1]) * size, size * 0.6f, alpha);
    else if (n == 4)
        for (int i = 0; i < 4; ++i) drawFood (g, all[(size_t) i], at + juce::Point<float> (four[i][0], four[i][1]) * size, size * 0.54f, alpha);
    else
        for (int i = 0; i < n; ++i) drawFood (g, all[(size_t) i], at + juce::Point<float> ((float) (i % 4) * 0.36f - 0.54f, i < 4 ? -0.24f : 0.26f) * size, size * 0.42f, alpha);
}

/** The round as it will sound, worked out by the same functions as the music. Steps that were
    already played show what MILK-SHAKE really made of them. */
void HerdScreen::updateRoll()
{
    roll.clear();
    const auto& view = processor.view;
    Herd herd;
    herd.size = view.cows;
    for (size_t i = 0; i < herd.note.size(); ++i)
    {
        herd.note[i] = (uint8_t) view.notes[i].load();
        herd.velocity[i] = 100;
        herd.pressed[i] = (uint8_t) view.pressed[i].load();
    }
    if (herd.size == 0)
        return;
    Treats treats {};
    for (size_t i = 0; i < treats.size(); ++i)
        treats[i] = (Foods) view.treats[i].load();

    const auto s = processor.readSettings();
    auto clean = s;
    clean.wild = clean.marbles = 0;
    clean.drunk = clean.stoned = clean.spaced = false;
    const auto loop = loopOf (s);
    if (current < 0)
        number = 0;
    const auto place = number % loop.length;
    const auto start = number - (place < 0 ? place + loop.length : place);

    Serving serving;
    for (int i = 0; i < loop.length; ++i)
    {
        const auto n = start + i;
        serve (s, loop, herd, treats, n <= number && current >= 0 ? shaken[(size_t) loop.index[(size_t) i]] : Shake {}, n, serving);
        const float x = (float) serving.index + (float) moodShift (s, loop, n) + (i % 2 ? 0.5f * (float) s.swing : 0.0f);
        const bool marble = serving.marble;
        for (int k = 0; k < serving.count; ++k)
        {
            const auto& b = serving.bites[(size_t) k];
            roll.push_back ({ x + (float) b.at, (float) b.length, b.pitch, b.cow, (float) b.velocity / 127.0f, b.echo, marble, false });
        }
        if (marble)
        {
            serve (clean, loop, herd, treats, Shake {}, n, serving);
            for (int k = 0; k < juce::jmin (1, serving.count); ++k)
                roll.push_back ({ x, 0.6f, serving.bites[(size_t) k].pitch, serving.bites[(size_t) k].cow, 1, false, false, true });
        }
    }

    float low = 127, high = 0;
    for (auto& n : roll)
    {
        low = juce::jmin (low, (float) n.pitch);
        high = juce::jmax (high, (float) n.pitch);
    }
    if (low > high)
        return;
    const float middle = (low + high) / 2, half = juce::jmax (7.0f, (high - low) / 2 + 1);
    lowest  = toward (lowest, middle - half, 1.0f / 30, 8);
    highest = toward (highest, middle + half, 1.0f / 30, 8);
}

void HerdScreen::paintRoll (juce::Graphics& g) const
{
    const float right = beltLeft + slotWidth * numSteps, top = rollTop + 4, bottom = rollBottom - 4;
    g.setColour (juce::Colour (0xff0b0822));
    g.fillRect (0.0f, rollTop - 2, (float) width, beltTop - rollTop);
    for (int i = 0; i < numSteps; ++i)
    {
        g.setColour (i % 4 == 0 ? juce::Colour (0xff1b1444) : juce::Colour (0xff130e32));
        g.fillRect (beltLeft + slotWidth * (float) i + 1, rollTop, slotWidth - 2, rollBottom - rollTop);
    }
    if (current >= 0)
    {
        g.setColour (pink.withAlpha (0.20f + 0.25f * flash[(size_t) current]));
        g.fillRect (beltLeft + slotWidth * (float) current + 1, rollTop, slotWidth - 2, rollBottom - rollTop);
    }

    const auto y = [&] (float pitch) { return bottom - (pitch - lowest) / juce::jmax (1.0f, highest - lowest) * (bottom - top); };
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (0, (int) rollTop - 2, width, (int) (rollBottom - rollTop) + 4);

    // A line for every note of the chord, in every octave; names where there is room
    float last = 1000;
    for (int p = (int) lowest; p <= (int) highest + 1; ++p)
        for (int rank = 0; rank < processor.view.cows; ++rank)
            if (processor.view.notes[(size_t) rank].load() % 12 == p % 12)
            {
                const float row = y ((float) p);
                if (row < rollTop || row > rollBottom)
                    break;
                g.setColour (grid.withAlpha (0.55f));
                g.fillRect (beltLeft, row - 0.5f, right - beltLeft, 1.0f);
                if (last - row > 12)
                {
                    ScreenText::draw (g, noteName (p), beltLeft - 5, row, 14, pale.withAlpha (0.9f), ScreenText::right);
                    last = row;
                }
                break;
            }

    const float now = current < 0 ? -1.0f : (float) current;
    for (auto& n : roll)
    {
        const float x = beltLeft + slotWidth * n.x + 2, w = juce::jmax (4.0f, slotWidth * n.length - 3), h = 7, row = y ((float) n.pitch);
        const juce::Rectangle<float> bar (x, row - h / 2, w, h);
        const auto coat = coats[(size_t) n.cow];
        if (n.ghost)
        {
            g.setColour (pale.withAlpha (0.7f));
            g.drawRoundedRectangle (bar, 2, 1);
            continue;
        }
        const bool lit = now >= 0 && n.x >= now - 0.3f && n.x < now + 0.9f && ! n.echo;
        if (n.marble && ! n.echo)
        {
            // A ball that rolls away from where the note was
            for (auto& ghost : roll)
                if (ghost.ghost && std::abs (ghost.x - n.x) < 0.01f)
                {
                    g.setColour (yellow.withAlpha (0.55f));
                    g.fillRect (x + 5, juce::jmin (row, y ((float) ghost.pitch)), 1.5f, std::abs (row - y ((float) ghost.pitch)));
                }
            g.setColour (yellow.withAlpha (0.35f));
            g.fillRoundedRectangle (bar.withHeight (3).withY (row - 1.5f), 1.5f);
            g.setColour (yellow.withAlpha (0.25f));
            g.fillEllipse (juce::Rectangle<float> (18, 18).withCentre ({ x + 6, row }));
            g.setColour (lit ? juce::Colours::white : yellow);
            g.fillEllipse (juce::Rectangle<float> (11, 11).withCentre ({ x + 6, row }));
            g.setColour (juce::Colours::white);
            g.fillEllipse (juce::Rectangle<float> (3, 3).withCentre ({ x + 4, row - 2 }));
            continue;
        }
        if (lit)
        {
            g.setColour (coat.withAlpha (0.35f));
            g.fillRoundedRectangle (bar.expanded (3), 4);
        }
        g.setColour (lit ? coat.interpolatedWith (juce::Colours::white, 0.6f) : coat.withAlpha (n.echo ? 0.12f + 0.4f * n.velocity : 0.45f + 0.55f * n.velocity));
        g.fillRoundedRectangle (bar, 2);
    }
}

void HerdScreen::paintBelt (juce::Graphics& g) const
{
    // Trough fence in front of the herd
    g.setColour (juce::Colour (0xff3a2b78));
    g.fillRect (0.0f, fence + 34, (float) width, 6.0f);
    g.setColour (juce::Colour (0xff5a46a8));
    g.fillRect (0.0f, fence + 34, (float) width, 1.5f);

    // Belt with rollers
    const float x0 = beltLeft - 12, x1 = beltLeft + slotWidth * numSteps + 12;
    g.setColour (juce::Colour (0xff1a1440));
    g.fillRoundedRectangle (x0, beltTop, x1 - x0, beltBottom - beltTop, 12);
    g.setColour (juce::Colour (0xff4a3a92));
    g.drawRoundedRectangle (x0, beltTop, x1 - x0, beltBottom - beltTop, 12, 1.5f);
    for (int i = 0; i < 17; ++i)
    {
        const juce::Point<float> c { beltLeft + slotWidth * (float) i, beltBottom - 1 };
        g.setColour (juce::Colour (0xff2d2260));
        g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (c));
        g.setColour (juce::Colour (0xff6d59bd));
        const auto spoke = c.getPointOnCircumference (4.5f, turning / 6);
        g.drawLine ({ c + (c - spoke), spoke }, 1.5f);
    }

    const bool skipping = processor.value ("skip") > 0.5f;
    for (int i = 0; i < numSteps; ++i)
    {
        const auto n = (size_t) i;
        const auto c = slotCentre (i);
        const auto cell = juce::Rectangle<float> (slotWidth - 4, 36).withCentre ({ c.x, c.y + 1 });
        g.setColour (i % 4 == 0 ? juce::Colour (0xff2c2262) : juce::Colour (0xff211a4e));
        g.fillRoundedRectangle (cell, 5);
        if (i == current || flash[n] > 0)
        {
            g.setColour (pink.withAlpha (juce::jmax (i == current ? 0.35f : 0.0f, 0.75f * flash[n])));
            g.fillRoundedRectangle (cell, 5);
        }
        if (drag == Drag::bucket && moved && slotAt (hand) == i)
        {
            g.setColour (mint);
            g.drawRoundedRectangle (cell, 5, 2);
        }
        const bool changed = swapped[n] >= 0;
        const auto food = changed ? (Foods) swapped[n] : shown[n];
        if (food == 0)
        {
            g.setColour (grid.withAlpha (skipping ? 0.25f : 0.9f));
            g.fillRoundedRectangle (juce::Rectangle<float> (10, 3).withCentre ({ c.x, c.y + 1 }), 1.5f);
            continue;
        }
        // Falls, bounces, is eaten and comes back
        const float t = juce::jlimit (0.0f, 1.0f, 1.0f - drop[n] / 0.42f);
        const float fall = drop[n] <= 0 ? 0.0f : t < 0.55f ? -90.0f * (1.0f - (t / 0.55f) * (t / 0.55f)) : -14.0f * std::sin ((t - 0.55f) / 0.45f * pi);
        const float back1 = juce::jlimit (0.0f, 1.0f, 1.0f - eaten[n] * 1.25f);
        if (drop[n] < 0.42f)
            drawFoods (g, food, { c.x, c.y + fall }, 32.0f * juce::jmax (0.35f, back1), drop[n] > 0 || eaten[n] <= 0 ? 1.0f : 0.25f + 0.75f * back1);
        if (changed)
        {
            g.setColour (yellow.withAlpha (flash[n]));
            g.drawRoundedRectangle (cell, 5, 2);
        }
    }
}

void HerdScreen::paintBuckets (juce::Graphics& g) const
{
    for (int i = 0; i < numFoods; ++i)
    {
        const auto food = (Food) ((i + 1) % numFoods);
        const auto r = bucket (food);
        const bool on = food == chosen;
        g.setColour (on ? key : juce::Colour (0xff161038));
        g.fillRoundedRectangle (r, 5);
        g.setColour (on ? yellow : grid);
        g.drawRoundedRectangle (r.reduced (0.7f), 5, on ? 2.0f : 1.2f);
        if (food == empty)
        {
            g.setColour (rose);
            const auto c = r.getCentre();
            g.drawLine (c.x - 6, c.y - 6, c.x + 6, c.y + 6, 2.4f);
            g.drawLine (c.x - 6, c.y + 6, c.x + 6, c.y - 6, 2.4f);
        }
        else
        {
            drawFood (g, food, r.getTopLeft() + juce::Point<float> (16, 17), 25);
            ScreenText::draw (g, foodNames[(size_t) food], r.getX() + 31, r.getCentreY(), 19, on ? juce::Colours::white : pale);
        }
    }
}

/** Head-on, chewing over the fence. Drawn around the middle of the head. */
void HerdScreen::paintCow (juce::Graphics& g, int rank) const
{
    const auto& c = cows[(size_t) rank];
    const bool asleep = processor.isAsleep (rank);
    const auto coat = coats[rank], skin = plum;
    const float z = c.size, y = headY (rank), phase = (float) rank * 1.7f;
    const auto treat = (Foods) processor.view.treats[(size_t) rank].load();
    const bool bull = z > 0.95f, calf = z < 0.83f;
    const float w = 2.4f / z;

    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (0, 33, width, (int) fence + 1);
    const float alpha = c.there * (asleep ? 0.5f : 1.0f);
    if (alpha < 0.99f)
        g.beginTransparencyLayer (alpha);

    const auto shape = [&] (const juce::Path& p, juce::Colour f) { g.setColour (f); g.fillPath (p); g.setColour (coat); g.strokePath (p, penOf (w)); };
    const auto oval = [&] (float x, float yy, float rx, float ry, juce::Colour f, bool edge) { g.setColour (f); g.fillEllipse (x - rx, yy - ry, 2 * rx, 2 * ry); if (edge) { g.setColour (coat); g.drawEllipse (x - rx, yy - ry, 2 * rx, 2 * ry, w); } };

    if (c.glow > 0)
    {
        juce::ColourGradient halo (coat.withAlpha (0.34f * c.glow), c.x, y, coat.withAlpha (0.0f), c.x + 92 * z, y, true);
        g.setGradientFill (halo);
        g.fillEllipse (c.x - 92 * z, y - 92 * z, 184 * z, 184 * z);
    }

    {   // Shoulders stay where they are, the head moves
        juce::Graphics::ScopedSaveState body (g);
        g.addTransform (juce::AffineTransform::scale (z).translated (c.x, 116.0f + (1.0f - c.there) * 90.0f));
        juce::Path p; p.startNewSubPath (-50, 170); p.cubicTo (-54, 20, -34, -4, 0, -4); p.cubicTo (34, -4, 54, 20, 50, 170); p.closeSubPath();
        shape (p, skin.darker (0.35f));
        juce::Graphics::ScopedSaveState spots (g);
        g.reduceClipRegion (p);
        g.setColour (coat.withAlpha (0.28f));
        g.fillEllipse (-56, 24, 34, 40); g.fillEllipse (22, 34, 40, 34);
        ScreenText::draw (g, noteName (c.note), 0, (184.0f - 116.0f) / z, 19 / z, coat, ScreenText::centre);
    }

    const float sway = moodDrunk * std::sin (time * 1.4f + phase) * 0.17f + (asleep ? 0.06f * std::sin (time * 0.9f + phase) : 0.025f * std::sin (time * 1.1f + phase)) + moodSpaced * 0.08f * std::sin (time * 0.7f + phase);
    const float breathe = std::sin (time * (asleep ? 1.2f : 1.9f) + phase);
    g.addTransform (juce::AffineTransform::rotation (sway).scaled (z).translated (c.x + moodDrunk * 5 * std::sin (time * 0.9f + phase), y + breathe * 1.2f));

    // Ears
    for (float d : { -1.0f, 1.0f })
    {
        juce::Graphics::ScopedSaveState ear (g);
        g.addTransform (juce::AffineTransform::rotation (d * (0.12f + 0.07f * std::sin (time * 1.3f + phase * d) + (asleep ? 0.45f : 0.0f) - 0.2f * c.glow)).translated (d * 25, -12));
        juce::Path p; p.startNewSubPath (0, -6); p.quadraticTo (d * 18, -16, d * 31, -2); p.quadraticTo (d * 18, 10, 0, 7); p.closeSubPath();
        shape (p, skin);
        juce::Path in; in.startNewSubPath (d * 6, -1); in.quadraticTo (d * 16, -7, d * 24, -1); in.quadraticTo (d * 16, 5, d * 6, 3); in.closeSubPath();
        g.setColour (rose.withAlpha (0.6f)); g.fillPath (in);
    }
    // Horns: the lower the note, the bigger
    if (! calf)
        for (float d : { -1.0f, 1.0f })
        {
            const float l = bull ? 1.0f : 0.55f;
            juce::Path p;                    // out to the side, then up
            p.startNewSubPath (d * 13, -33);
            p.cubicTo (d * (13 + 14 * l), -35, d * (13 + 25 * l), -38, d * (13 + 24 * l), -33 - 27 * l);
            p.cubicTo (d * (13 + 38 * l), -33 - 6 * l, d * (13 + 26 * l), -24, d * 22, -22);
            p.closeSubPath();
            g.setColour (cream.withMultipliedBrightness (0.85f)); g.fillPath (p); g.setColour (coat); g.strokePath (p, penOf (w));
        }
    // Head
    juce::Path head;
    head.startNewSubPath (0, -34); head.cubicTo (22, -35, 30, -22, 28, -4); head.cubicTo (27, 14, 24, 26, 22, 34); head.lineTo (-22, 34); head.cubicTo (-24, 26, -27, 14, -28, -4); head.cubicTo (-30, -22, -22, -35, 0, -34); head.closeSubPath();
    g.setColour (has (treat, chili) ? skin.interpolatedWith (juce::Colour (0xffd0202a), 0.6f + 0.2f * std::sin (time * 9)) : skin.interpolatedWith (coat, 0.22f * c.glow));
    g.fillPath (head);
    {
        juce::Graphics::ScopedSaveState patch (g);
        g.reduceClipRegion (head);
        g.setColour (coat.withAlpha (0.75f));
        if (rank % 3 == 0)      g.fillEllipse (3, -40, 34, 46);
        else if (rank % 3 == 1) { juce::Path b; b.addTriangle (-9, -40, 9, -40, 0, 16); g.fillPath (b); }
        else                    { g.fillEllipse (-38, -38, 32, 40); g.fillEllipse (14, 2, 22, 26); }
    }
    g.setColour (coat);
    g.strokePath (head, penOf (w));
    if (! bull)
        for (float d : { -7.0f, 0.0f, 7.0f }) { juce::Path t; t.startNewSubPath (d * 0.6f, -33); t.quadraticTo (d, -42, d * 1.7f, -40 - (std::abs (d) < 1 ? 5.0f : 0.0f)); g.strokePath (t, penOf (w)); }

    // Mouth below the muzzle: open when she sings, chewing in between
    const float chewing = asleep ? 0.0f : c.chew * std::sin (time * (moodStoned > 0.5f ? 3.5f : 8.0f) + phase);
    const float open = c.mouth * c.mouth * 11.0f + (c.mouth < 0.2f ? std::abs (chewing) * 2.2f : 0.0f);
    if (open > 0.6f)
    {
        oval (chewing * 2, 43 + open * 0.5f, 13, 5 + open * 0.75f, juce::Colour (0xff7a1040), true);
        g.setColour (pink); g.fillEllipse (chewing * 2 - 7, 43 + open * 0.75f, 14, open * 0.55f);
    }
    oval (0, 33, 26, 15, rose.interpolatedWith (coat, 0.12f), true);
    for (float d : { -10.0f, 10.0f }) oval (d, 31, 3.2f, 4.2f, ink, false);
    if (open <= 0.6f) { juce::Path m; m.startNewSubPath (-9, 41 + chewing); m.quadraticTo (chewing * 3, 45, 9, 41 - chewing); g.setColour (ink); g.strokePath (m, penOf (1.8f)); }
    if (bull)
    {
        juce::Path r; r.addCentredArc (0, 41, 6.5f, 7.5f, 0, pi * 0.6f, pi * 1.4f, true);
        g.setColour (yellow); g.strokePath (r, penOf (2.8f));
    }

    // Eyes look at the food that is next, or at the one in your hand
    const auto look = drag == Drag::bucket && moved ? hand : juce::Point<float> (current >= 0 ? slotCentre (current).x : c.x + 40 * std::sin (time * 0.4f + phase), slotCentre (0).y);
    const auto towards = look - juce::Point<float> (c.x, y);
    const float far = juce::jmax (1.0f, towards.getDistanceFromOrigin()), ex = calf ? 6.8f : 5.6f, blink = std::fmod (time * 0.6f + phase * 0.77f, 3.4f) < 0.1f ? 1.0f : 0.0f;
    for (float d : { -1.0f, 1.0f })
    {
        const float x = d * 13.5f, yy = -5;
        if (asleep || blink > 0)
        {
            juce::Path lid; lid.startNewSubPath (x - 6, yy); lid.quadraticTo (x, yy + 4.5f, x + 6, yy);
            g.setColour (cream); g.strokePath (lid, penOf (2.2f / z));
            continue;
        }
        const float big = ex + 1.2f * moodSpaced + (has (treat, chili) ? 1.5f : 0.0f);
        oval (x, yy, big, big * 1.1f, juce::Colours::white.interpolatedWith (juce::Colour (0xffff8a9a), moodStoned * 0.8f), false);
        const float pupil = 2.7f - 1.2f * moodSpaced + 0.5f * moodDrunk, reach = big - pupil - 0.6f;
        const float px = x + towards.x / far * reach * (1 - moodDrunk) - d * moodDrunk * reach * 0.9f, py = yy + towards.y / far * reach * (1 - 0.6f * moodDrunk) + moodDrunk * d * 1.6f;
        oval (px, py, pupil, pupil, ink, false);
        if (moodStoned > 0.05f)
        {
            juce::Graphics::ScopedSaveState lid (g);
            juce::Path e; e.addEllipse (x - big - 0.6f, yy - big * 1.1f - 0.6f, 2 * big + 1.2f, 2.2f * big + 1.2f);
            g.reduceClipRegion (e);
            g.setColour (skin.interpolatedWith (coat, 0.4f));
            g.fillRect (x - big - 1, yy - big * 1.1f - 1, 2 * big + 2, big * 1.25f * moodStoned);
        }
    }
    if (moodDrunk > 0.1f)
        for (float d : { -1.0f, 1.0f }) oval (d * 21, 9, 5, 3.4f, pink.withAlpha (0.55f * moodDrunk), false);
    if (moodSpaced > 0.05f)
    {
        g.setColour (mint.withAlpha (0.10f * moodSpaced)); g.fillEllipse (-46, -48, 92, 104);
        g.setColour (juce::Colour (0xffd9fff8).withAlpha (0.85f * moodSpaced)); g.drawEllipse (-46, -48, 92, 104, 2.0f);
        juce::Path shine; shine.addCentredArc (0, 4, 38, 43, 0, -1.25f, -0.55f, true); g.strokePath (shine, penOf (3.4f));
    }

    if (alpha < 0.99f)
        g.endTransparencyLayer();

    // What she got, how high she sings, how deep she sleeps
    if (treat != 0)
        drawFoods (g, treat, { 0, -62 + 3 * std::sin (time * 3) }, 24);
    else if (c.badge > 0)
        ScreenText::draw (g, (c.octave > 0 ? "+" : "") + juce::String (c.octave), 0, -58 - 6 * (1 - c.badge), 22, yellow.withAlpha (juce::jmin (1.0f, c.badge * 2)), ScreenText::centre);
    if (asleep)
        for (int k = 0; k < 3; ++k)
        {
            const float u = std::fmod (time * 0.4f + (float) k / 3 + phase, 1.0f);
            ScreenText::draw (g, "Z", 30 + 14 * u + 4 * std::sin (u * 7), -22 - 30 * u, 16 + 8 * u, pale.withAlpha (std::sin (u * pi)), ScreenText::centre);
        }
}

void HerdScreen::paintList (juce::Graphics& g) const
{
    ScreenText::draw (g, processor.presetName(), 12, 17, 22, yellow);
    ScreenText::draw (g, juce::String (processor.presetIndex() + 1) + "/" + juce::String (presets::total), 300, 17, 20, rose);
    ScreenText::draw (g, "CLOSE", width - 12, 17, 22, mint, ScreenText::right);
    for (int i = 0; i < presets::numBanks; ++i)
    {
        const juce::Rectangle<float> r { 8, (float) listTop + 36.0f * (float) i, listLeft - 16, 32 };
        if (i == bank) { g.setColour (key); g.fillRect (r); }
        ScreenText::draw (g, presets::bankNames[(size_t) i], r.getX() + 7, r.getCentreY(), 20, i == bank ? juce::Colours::white : rose);
    }
    const int first = presets::firstOf (bank);
    for (int index = first; index < presets::firstOf (bank + 1); ++index)
    {
        const int i = index - first;
        const juce::Rectangle<int> r { listLeft + (i % listColumns) * listWidth, listTop + (i / listColumns) * listRow, listWidth - 4, listRow - 2 };
        const bool on = index == processor.presetIndex();
        if (on) { g.setColour (pink); g.fillRect (r); }
        ScreenText::draw (g, juce::String (presets::make (index).name), (float) r.getX() + 5, (float) r.getCentreY(), 17, on ? ink : mint);
    }
}

//============================================================================== mouse
int HerdScreen::cowAt (juce::Point<float> p) const
{
    if (p.y < 36 || p.y > fence + 30)
        return -1;
    int best = -1;
    float distance = 64;
    for (int rank = 0; rank < processor.view.cows; ++rank)
        if (const float d = std::abs (p.x - cows[(size_t) rank].x); d < distance)
        {
            best = rank;
            distance = d;
        }
    return best;
}
int HerdScreen::slotAt (juce::Point<float> p) const
{
    const int i = (int) std::floor ((p.x - beltLeft) / slotWidth);
    return p.y >= beltTop - 4 && p.y < bucketTop - 4 && i >= 0 && i < numSteps ? i : -1;
}
int HerdScreen::bucketAt (juce::Point<float> p) const
{
    for (int f = 0; f < numFoods; ++f)
        if (bucket (f).expanded (2).contains (p))
            return f;
    return -1;
}

void HerdScreen::mouseMove (const juce::MouseEvent& e)
{
    const auto p = e.position;
    juce::String tip;
    if (listOpen)                             tip = {};
    else if (chip (undoChip).contains (e.getPosition()))  tip = "Back to what you had before";
    else if (chip (holdChip).contains (e.getPosition()))  tip = "The chord goes on until you play a new one";
    else if (chip (jamChip).contains (e.getPosition()))   tip = "Without keys the herd plays a chord of its own";
    else if (chip (soundChip).contains (e.getPosition())) tip = processor.isMidiEffect() ? "Plays the instrument that comes after it on this track" : "SOUND: the built-in sound and MIDI. MIDI: notes only";
    else if (chip (clipChip).contains (e.getPosition()))  tip = "Drag four bars into a clip slot";
    else if (chip (restartChip).contains (e.getPosition())) tip = "Every round begins with the first cow. Off: the melody goes on across the bars";
    else if (cowAt (p) >= 0)                  tip = "Drag: other order. Click: sleep or wake up";
    else if (slotAt (p) >= 0)                 tip = chosen == empty ? juce::String ("Click or drag to clear") : "Click or drag to add " + juce::String (foodNames[(size_t) chosen]);
    else if (const int b = bucketAt (p); b >= 0) tip = juce::String (foodHints[(size_t) b]) + ". Drag it onto a cow for a treat";
    setTooltip (tip);
    setMouseCursor (cowAt (p) >= 0 && ! listOpen ? juce::MouseCursor::DraggingHandCursor : juce::MouseCursor::PointingHandCursor);
}

void HerdScreen::clickList (juce::Point<float> p)
{
    if (p.y < 34)
    {
        if (p.x > width - 80) listOpen = false;
        return;
    }
    if (p.x < listLeft - 4)
    {
        bank = juce::jlimit (0, presets::numBanks - 1, (int) ((p.y - listTop) / 36));
        return;
    }
    const int column = ((int) p.x - listLeft) / listWidth, row = ((int) p.y - listTop) / listRow;
    const int index = presets::firstOf (bank) + row * listColumns + column;
    if (column < listColumns && row >= 0 && index < presets::firstOf (bank + 1))
        processor.loadPreset (index);
}

void HerdScreen::lay (int place)
{
    const auto now = processor.foods (place);
    processor.setFoods (place, adding ? with (now, chosen) : without (now, chosen));
}

void HerdScreen::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    const auto pixel = e.getPosition();
    hand = p;
    moved = false;
    drag = Drag::none;
    grabbed = lastSlot = -1;
    if (listOpen)
    {
        clickList (p);
        repaint();
        return;
    }
    if (p.y < 34)
    {
        if (p.x < 28)                                 processor.loadPreset (processor.presetIndex() - 1);
        else if (p.x < 244)                           { bank = presets::bankOf (processor.presetIndex()); listOpen = true; }
        else if (p.x < 262)                           processor.loadPreset (processor.presetIndex() + 1);
        else if (chip (undoChip).contains (pixel))    processor.undo();
        else if (chip (clipChip).contains (pixel))    { drag = Drag::clip; message ("", "INTO A SLOT"); }
        else if (chip (jamChip).contains (pixel))     { processor.jam = ! processor.jam; message ("JAM", processor.jam ? "ON" : "OFF"); }
        else
            for (auto [c, id, title] : { std::tuple { holdChip, "hold", "HOLD" }, { soundChip, "sound", "SOUND" }, { restartChip, "restart", "RESTART" } })
                if (chip (c).contains (pixel) && ! (c == soundChip && processor.isMidiEffect()))
                {
                    const bool on = processor.value (id) < 0.5f;
                    processor.setValue (id, on ? 1.0f : 0.0f);
                    message (title, on ? "ON" : "OFF");
                }
        repaint();
        return;
    }
    if (const int b = bucketAt (p); b >= 0)
    {
        chosen = (Food) b;
        drag = Drag::bucket;
        message ("", foodHints[(size_t) b]);
    }
    else if (const int s = slotAt (p); s >= 0)
    {
        processor.remember();
        drag = Drag::paint;
        adding = chosen == empty || ! has (processor.foods (s), chosen);
        lay (s);
        lastSlot = s;
    }
    else if (const int c = cowAt (p); c >= 0)
    {
        drag = Drag::cow;
        grabbed = c;
    }
    repaint();
}

void HerdScreen::mouseDrag (const juce::MouseEvent& e)
{
    hand = e.position;
    if (! moved && e.getDistanceFromDragStart() > 5)
    {
        moved = true;
        if (drag == Drag::cow)
            processor.remember();
    }
    if (! moved)
        return;

    if (drag == Drag::paint)
    {
        const int s = juce::jlimit (0, numSteps - 1, (int) std::floor ((hand.x - beltLeft) / slotWidth));
        for (int i = lastSlot; i != s;)                  // a fast hand leaves no gaps
        {
            i += s > i ? 1 : -1;
            lay (i);
        }
        lastSlot = s;
    }
    else if (drag == Drag::cow)
    {
        const auto now = processor.herdLine();
        const int size = (int) now.size(), from = (int) (std::find (now.begin(), now.end(), grabbed) - now.begin());
        int to = 0;
        for (int i = 1; i < size; ++i)
            if (std::abs (cowX (i, size) - hand.x) < std::abs (cowX (to, size) - hand.x))
                to = i;
        processor.moveCow (from, to);
    }
    else if (drag == Drag::clip)
    {
        drag = Drag::none;
        if (const auto file = processor.writeMidiClip(); file.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
    }
    repaint();
}

void HerdScreen::mouseUp (const juce::MouseEvent& e)
{
    hand = e.position;
    if (drag == Drag::bucket && moved)
    {
        if (const int s = slotAt (hand); s >= 0)
        {
            processor.remember();
            processor.setFoods (s, with (processor.foods (s), chosen));
        }
        else if (const int c = cowAt (hand); c >= 0)
        {
            processor.treat (c, chosen);
            message ("", chosen == empty ? "NO MORE TREATS" : juce::String (foodNames[(size_t) chosen]) + " FOR " + noteName (cows[(size_t) c].note));
        }
    }
    else if (drag == Drag::cow && ! moved && grabbed >= 0)
    {
        processor.remember();
        processor.toggleSleep (grabbed);
        message (noteName (cows[(size_t) grabbed].note), processor.isAsleep (grabbed) ? "SLEEPS" : "AWAKE");
    }
    drag = Drag::none;
    grabbed = -1;
    moved = false;
    repaint();
}
