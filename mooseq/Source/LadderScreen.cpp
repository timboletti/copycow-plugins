#include "LadderScreen.h"

using namespace copycow;

namespace
{
    const juce::Colour back { 0xff08061a }, headBack { 0xff110c31 }, tileBack { 0xff120d33 }, tileEdge { 0xff2b2260 }, key { 0xff5b2f9c }, chipBack { 0xff1c1550 }, grid { 0xff3b2f78 },
                       pink { 0xffff3d8b }, rose { 0xffff6ba6 }, mint { 0xff7dffe6 }, yellow { 0xffffe45c }, pale { 0xffb3a6ea }, violet { 0xff7a5cff }, orange { 0xffff9a3c }, ink { 0xff120b2c };
    // One colour per cow, so that you can tell them apart
    const juce::Colour coats[] = { juce::Colour (0xffb79bff), juce::Colour (0xff7dffe6), juce::Colour (0xffffc766), juce::Colour (0xffff8fb8), juce::Colour (0xffa8e86a), juce::Colour (0xff8fb6ff) };
    const char* const foodWhat[] = { "REST", "PLAIN", "OCT UP", "OCT DOWN", "LONG", "3 TIMES", "LOUD", "SURPRISE", "WHOLE CHORD" };
    const char* const wayNames[] = { "UP", "DOWN", "DICE" };
    const juce::PathStrokeType penOf (float w) { return { w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded }; }
    float toward (float v, float target, float dt, float speed) { return v + (target - v) * (1.0f - std::exp (-dt * speed)); }
    juce::String noteName (int n) { return juce::MidiMessage::getMidiNoteName (n, true, true, 3); }
    int floorDiv (int a, int b) { return a >= 0 ? a / b : -((b - 1 - a) / b); }
    int wrapped (int a, int b) { return a - floorDiv (a, b) * b; }
    constexpr int listTop = 38, listRow = 22, listLeft = 118, listColumns = 5, listWidth = 152;
    constexpr float partsLeft = 158, partsWidth = 608, waysLeft = 347;

    void key_ (juce::Graphics& g, juce::Rectangle<float> r, float corner, juce::Colour fill, juce::Colour edge, float width)
    {
        g.setColour (fill);
        g.fillRoundedRectangle (r, corner);
        g.setColour (edge);
        g.drawRoundedRectangle (r, corner, width);
    }
    void button (juce::Graphics& g, juce::Rectangle<float> r, float corner, bool on) { key_ (g, r, corner, on ? key : tileBack, on ? yellow : tileEdge, on ? 2.0f : 1.0f); }
    void polyline (juce::Graphics& g, std::initializer_list<float> p, float w)
    {
        juce::Path path; const auto* v = p.begin();
        path.startNewSubPath (v[0], v[1]);
        for (size_t i = 2; i + 1 < p.size(); i += 2) path.lineTo (v[i], v[i + 1]);
        g.strokePath (path, penOf (w));
    }
    void dot (juce::Graphics& g, float x, float y, float r) { g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
}

LadderScreen::LadderScreen (MooseqProcessor& p) : processor (p)
{
    setTitle ("Ladder");
    setOpaque (true);
    setMouseCursor (juce::MouseCursor::PointingHandCursor);
}

juce::Rectangle<int> LadderScreen::chip (int c)
{
    const int x[] = { 268, 322, 368, 430, 518 }, w[] = { 50, 42, 58, 84, 92 };
    return { x[c], 6, w[c], 23 };
}
/** UNDO and REDO, at the right end: the mirror image of the preset arrows. */
juce::Rectangle<float> LadderScreen::turnKey (int forward) { return { 798 + 40 * (float) forward, 4.5f, 36, 24 }; }
int LadderScreen::turnAt (juce::Point<float> p) const
{
    for (int i = 0; i < 2; ++i)
        if (! listOpen && turnKey (i).expanded (2, 5).contains (p))
            return i;
    return -1;
}
juce::Rectangle<float> LadderScreen::foodKey (int food)
{
    return food == empty ? juce::Rectangle<float> (829, foodTop, 43, 34) : juce::Rectangle<float> (8 + 102.5f * (float) (food - 1), foodTop, 98, 34);
}
juce::Rectangle<float> LadderScreen::partKey (int i) const
{
    const float w = partsWidth / (float) processor.numParts();
    return { partsLeft + w * (float) i + 1.5f, 86, w - 3, 26 };
}
juce::Rectangle<float> LadderScreen::wayKey (bool isHigh, int way) { return { waysLeft + 58 + 63 * (float) way, isHigh ? 90.0f : 132.0f, 59, 34 }; }

float LadderScreen::cowY (int place) const
{
    const float gap = (bottom - top + 6) / (float) juce::jmax (1, herdSize);
    return bottom + 2 - gap * ((float) place + 0.5f);
}
float LadderScreen::rungY (float rung) const { return bottom - 6 - (rung - low + 0.5f) / (high - low + 1) * (bottom - top - 12); }

void LadderScreen::message (const juce::String& what, const juce::String& value)
{
    messageWhat = what;
    messageValue = value;
    messageLife = 1.8f;
    repaint();
}

juce::String LadderScreen::partName (int i) const
{
    const int bar = i / processor.split() + 1, in = i % processor.split() + 1;
    if (processor.numParts() == 1) return {};
    return "PART " + juce::String (processor.split() == 1 ? bar : (bar - 1) * processor.split() + in);
}
void LadderScreen::choosePart (int i)
{
    chosenPart = juce::jlimit (0, processor.numParts() - 1, i);
    message (partName (chosenPart), orderNames[(size_t) processor.figure (chosenPart)]);
}
int LadderScreen::currentBar() const
{
    if (current < 0)
        return part() / processor.split();
    const int length = loopOf (processor.readSettings()).length;
    return wrapped (floorDiv ((int) number, length), processor.bars());
}

//============================================================================== what plays
void LadderScreen::play (const LiveView::Step& s)
{
    number = s.number;
    current = s.index;
    lastStep = s.seconds;
    shaken[(size_t) s.index].offset = s.offset;
    for (int rank = 0; rank < maxCows; ++rank)
        if (s.mouths >> rank & 1)
            sings[(size_t) rank] = juce::jmax (0.09f, s.seconds * juce::jmax (0.45f, 0.8f * processor.value ("gate") * 0.01f));
}

Herd LadderScreen::readHerd() const
{
    const auto& view = processor.view;
    Herd h;
    h.size = view.cows;
    for (size_t i = 0; i < h.note.size(); ++i)
    {
        h.note[i] = (uint8_t) view.notes[i].load();
        h.velocity[i] = 100;
        h.pressed[i] = (uint8_t) view.pressed[i].load();
    }
    return h;
}

void LadderScreen::tick (float dt)
{
    auto& view = processor.view;
    const int before = current;
    const auto numberBefore = number;
    {
        const auto read = view.fifo.read (view.fifo.getNumReady());
        for (int i = 0; i < read.blockSize1; ++i) play (view.steps[(size_t) (read.startIndex1 + i)]);
        for (int i = 0; i < read.blockSize2; ++i) play (view.steps[(size_t) (read.startIndex2 + i)]);
    }
    if (view.playhead < 0)
        current = -1;
    // The light runs evenly, but never further than the step that plays
    position += dt / lastStep;
    if (current < 0)                                                 position = 0;
    else if (before != current || numberBefore != number)            position = juce::jlimit ((float) current, (float) current + 0.5f, position);
    else                                                             position = juce::jlimit ((float) current, (float) current + 0.999f, position);

    herdSize = view.cows;
    line = processor.herdLine();
    chosenPart = juce::jmin (chosenPart, processor.numParts() - 1);
    for (auto& s : sings)
        s = juce::jmax (0.0f, s - dt);

    if (drag == Drag::ladder && ! moved && (held += dt) > 0.19f)
    {
        drag = Drag::stutter;
        processor.stutter (2);
        message ("STUTTER", "2");
    }
    update (dt);
    messageLife = juce::jmax (0.0f, messageLife - dt);
    repaintWhatMoves();
}

/** The notes of the round that plays, worked out like the engine does it. */
void LadderScreen::update (float dt)
{
    shown.clear();
    const auto herd = readHerd();
    const auto s = processor.readSettings();
    if (herd.size > 0)
    {
        Treats treats {};
        for (size_t i = 0; i < treats.size(); ++i)
            treats[i] = (Foods) processor.view.treats[i].load();
        const auto loop = loopOf (s);
        const auto place = number % loop.length;
        const auto start = current < 0 ? (int64_t) currentBar() * loop.length : number - (place < 0 ? place + loop.length : place);

        lowTo = 0;
        highTo = (float) (herd.size * juce::jlimit (1, 4, s.climb) - 1);
        Serving serving;
        for (int i = 0; i < loop.length; ++i)
        {
            const auto n = start + i;
            const auto shake = n <= number && current >= 0 ? shaken[(size_t) loop.index[(size_t) i]] : Shake {};
            serve (s, loop, herd, treats, shake, n, serving);
            if (serving.count == 0)
                continue;
            Event e;
            e.place = serving.index;
            e.x = juce::jmax (0.0f, (float) serving.index + (float) moodShift (s, loop, n, shake) + (i % 2 ? 0.5f * (float) juce::jlimit (0.0, 1.0, s.swing + shake.offset[targetSwing]) : 0.0f));
            e.pass = serving.pass;
            e.drawn = serving.figure == drawn;
            e.anchor = serving.anchor;
            float sum = 0; int count = 0;
            for (int k = 0; k < serving.count; ++k)
            {
                const auto& b = serving.bites[(size_t) k];
                const int at = (int) (std::find (line.begin(), line.end(), b.cow) - line.begin());
                const int octave = floorDiv (b.pitch - (int) herd.note[(size_t) b.cow], 12), rung = at + herd.size * octave;
                e.notes.push_back ({ e.x + (float) b.at, (float) b.length, rung, b.cow, b.pitch, has (serving.foods, salt) && ! b.echo, b.echo, serving.marble });
                if (b.echo)
                    continue;
                sum += (float) rung; ++count;
                e.length = juce::jmax (e.length, (float) b.length);
                lowTo = juce::jmin (lowTo, (float) (octave * herd.size));
                highTo = juce::jmax (highTo, (float) (octave * herd.size + herd.size - 1));
            }
            e.middle = sum / (float) juce::jmax (1, count);
            shown.push_back (std::move (e));
        }
        std::sort (shown.begin(), shown.end(), [] (auto& a, auto& b) { return a.x < b.x; });
    }
    low = toward (low, lowTo, dt, 11);
    high = toward (high, highTo, dt, 11);
}

/** The line of the figure: it stays on a note for a moment, then goes over to the next one. */
juce::Point<float> LadderScreen::lineAt (float x) const
{
    if (shown.empty())
        return { stepX (x), (top + bottom) / 2 };
    const Event *a = nullptr, *b = nullptr;
    for (auto& e : shown)
    {
        if (e.x <= x) a = &e;
        else if (b == nullptr) b = &e;
    }
    const float ax = a != nullptr ? a->x : shown.back().x - 16, bx = b != nullptr ? b->x : shown.front().x + 16;
    const float ay = a != nullptr ? a->middle : shown.back().middle, by = b != nullptr ? b->middle : shown.front().middle;
    const float u = (x - ax) / juce::jmax (0.001f, bx - ax), s = u < 0.35f ? 0.0f : (u - 0.35f) / 0.65f, q = s * s * (3 - 2 * s);
    return { stepX (x), rungY (ay + (by - ay) * q) };
}

//============================================================================== picture
// What the parts of the display that rarely change look like. As long as these stay the same, they aren't drawn again
juce::String LadderScreen::barState() const
{
    juce::String state;
    for (const char* id : { "hold", "sound", "restart" })
        state << (processor.value (id) > 0.5f ? 1 : 0);
    for (const char* id : { "drunk", "stoned", "spaced" })
        state << (processor.value (id) > 0 ? 1 : 0);
    state << (processor.jam ? "j" : "") << (processor.history.canUndo() ? "u" : "") << (processor.history.canRedo() ? "r" : "") << turn << processor.presetName();
    if (messageLife > 0)
        state << "|" << messageWhat << "|" << messageValue;
    return state;
}
juce::String LadderScreen::tileState() const
{
    const int held_ = processor.readSettings().over;
    return juce::String (held_ >= 0 ? held_ : processor.figure (part())) + "/" + juce::String (processor.way (false)) + juce::String (processor.way (true));
}
juce::String LadderScreen::foodState() const
{
    int all = 0;
    for (int f = 0; f < numFoods; ++f)
    {
        bool on = true;
        for (int i = 0; i < numSteps; ++i)
            if (pick >> i & 1)
                on = on && (f == empty ? processor.foods (i) == 0 : has (processor.foods (i), (Food) f));
        all |= on ? 1 << f : 0;
    }
    return juce::String (all) + (cowsOn ? "c" : "");
}

/** Most of the work of a plugin window is drawing. So only what moves is drawn 30 times a second. */
void LadderScreen::repaintWhatMoves()
{
    const auto bar = barState() + (processor.value ("bypass") > 0.5f ? "b" : ""), tiles = tileState(), food = foodState();
    const bool everything = listOpen || drag == Drag::food || bar.endsWithChar ('b') != seenBar.endsWithChar ('b');
    const bool asleep = current < 0 && drag == Drag::none && ! isMouseOver() && std::abs (low - lowTo) + std::abs (high - highTo) < 0.01f && bar == seenBar && tiles == seenTiles && food == seenFood;
    if (everything)
        repaint();
    else if (! asleep || ++nap % 5 == 0)
    {
        repaint (0, 80, width, 263);
        if (bar != seenBar)     repaint (0, 0, width, 36);
        if (tiles != seenTiles) repaint (0, 34, width, 46);
        if (food != seenFood)   repaint (0, 343, width, height - 343);
    }
    seenBar = bar; seenTiles = tiles; seenFood = food;
}

void LadderScreen::paint (juce::Graphics& g)
{
    g.fillAll (back);
    if (listOpen)
        paintList (g);
    else
    {
        cached (g, barLayer, barState(), { 0, 0, width, 33 }, [this] (auto& layer) { paintBar (layer); });

        cached (g, tileLayer, tileState(), { 0, 36, width, 44 }, [this] (auto& layer) { paintTiles (layer); });
        paintParts (g);
        paintLadder (g);
        paintHerd (g);
        paintSteps (g);
        cached (g, foodLayer, foodState(), { 0, 343, width, 41 }, [this] (auto& layer) { paintFood (layer); });
        if (drag == Drag::food && moved)
            drawIcon (g, (Food) grabbed, hand.translated (0, -8), 38);
        if (popover && processor.figure (part()) == split)
            paintWays (g);
        if (processor.value ("bypass") > 0.5f)
        {
            g.setColour (back.withAlpha (0.65f));
            g.fillAll();
        }
    }
    const auto clip = g.getClipBounds();
    g.setColour (juce::Colours::black.withAlpha (0.19f));
    for (int y = clip.getY() / 3 * 3; y < clip.getBottom(); y += 3)
        g.fillRect (clip.getX(), y, clip.getWidth(), 1);
}

void LadderScreen::cached (juce::Graphics& g, Layer& layer, const juce::String& now, juce::Rectangle<int> area, const std::function<void (juce::Graphics&)>& draw) const
{
    if (! g.clipRegionIntersects (area))
        return;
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

void LadderScreen::paintBar (juce::Graphics& g) const
{
    g.setColour (headBack);
    g.fillRect (0, 0, width, 33);
    ScreenText::draw (g, "<", 12, 17, 24, mint);
    ScreenText::draw (g, ">", 34, 17, 24, mint);
    {
        const auto name = processor.presetName();
        const float w = ScreenText::width (name, 22);
        ScreenText::draw (g, name, 60, 17, w > 196 ? 22 * 196 / w : 22, yellow);
    }
    const auto tag = [&g] (int c, const juce::String& text, bool on, juce::Colour colour, float size = 19)
    {
        const auto r = chip (c);
        g.setColour (on ? key : chipBack);
        g.fillRect (r);
        ScreenText::draw (g, text, (float) r.getCentreX(), (float) r.getCentreY(), size, colour, ScreenText::centre);
    };
    const bool hold = processor.value ("hold") > 0.5f, sound = processor.value ("sound") > 0.5f && ! processor.isMidiEffect(), restart = processor.value ("restart") > 0.5f;
    tag (holdChip, "HOLD", hold, hold ? juce::Colours::white : pale);
    tag (jamChip, "JAM", processor.jam, processor.jam ? juce::Colours::white : pale);
    tag (soundChip, sound ? "SOUND" : "MIDI", sound, sound ? juce::Colours::white : rose);
    tag (clipChip, "DRAG MIDI", false, mint);
    tag (restartChip, restart ? "RESTART BAR" : "RESTART LOOP", restart, restart ? juce::Colours::white : pale, 17);
    for (int i = 0; i < 2; ++i)
        drawTurn (g, i, i == turn, i == 1 ? processor.history.canRedo() : processor.history.canUndo());
    if (turn >= 0)
    {
        ScreenText::draw (g, turn == 1 ? "REDO" : "UNDO", turnKey (0).getX() - 14, 17, 20, mint, ScreenText::right);
        return;
    }

    if (messageLife > 0)
    {
        const float x = ScreenText::width (messageValue, 20), what = ScreenText::width (messageWhat, 20);
        const bool both = messageWhat.isNotEmpty() && x + what < 158;
        const float from = 704 - (x + (both ? what + 8 : 0)) / 2;
        if (both)
            ScreenText::draw (g, messageWhat, from, 17, 20, rose);
        ScreenText::draw (g, messageValue, from + (both ? what + 8 : 0), 17, 20, mint);
        return;
    }
    static const char* const names[] = { "SOBER", "DRUNK", "STONED", "CROSSFADED", "SPACED OUT", "LOST IN SPACE", "HIGH ORBIT", "TOTALLY GONE" };
    static const juce::uint32 colours[] = { 0xffa79ae0, 0xffff9d3d, 0xff8dff6a, 0xffffe45c, 0xffb79bff, 0xffff6ba6, 0xff7dffe6, 0xffff3d8b };
    const int mood = (processor.value ("drunk") > 0 ? 1 : 0) | (processor.value ("stoned") > 0 ? 2 : 0) | (processor.value ("spaced") > 0 ? 4 : 0);
    ScreenText::draw (g, names[mood], 704, 17, 22, juce::Colour (colours[mood]), ScreenText::centre);
}

/** A strong bent arrow in a box of its own. Pale: there is nothing to take back. */
void LadderScreen::drawTurn (juce::Graphics& g, int forward, bool hover, bool can) const
{
    const auto r = turnKey (forward);
    g.setColour (can ? (hover ? mint : key) : chipBack);
    g.fillRect (r);
    const auto place = juce::AffineTransform::scale (forward == 1 ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
    juce::Path bow, tip;
    bow.startNewSubPath (-8, 7.5f);
    bow.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f);
    tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
    g.setColour (can ? (hover ? ink : mint) : pale.withAlpha (0.42f));
    g.strokePath (bow, juce::PathStrokeType (3.2f), place);
    g.fillPath (tip, place);
}

/** The way of a figure as a small line, 28 x 18. */
void LadderScreen::drawFigure (juce::Graphics& g, int f, float x, float y, juce::Colour c, float squeeze) const
{
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (squeeze, 1).translated (x, y));
    g.setColour (c);
    const auto arrow = [&g] (float ax, float ay, int way)
    {
        if (way == wayDice) for (int i = 0; i < 3; ++i) dot (g, ax + 2 + 4.5f * (float) i, ay + (i == 1 ? -3.0f : 2.5f), 1.8f);
        else                polyline (g, way == wayDown ? std::initializer_list<float> { ax, ay - 4, ax + 11, ay + 5 } : std::initializer_list<float> { ax, ay + 5, ax + 11, ay - 4 }, 2.2f);
    };
    static constexpr int wander[] = { 1, 2, 1, 0, 1, 2, 3, 2 }, mixed[] = { 2, 0, 3, 1, 1, 3, 0, 2 }, in[] = { 3, 0, 2, 1, 3, 0, 2, 1 }, played[] = { 1, 0, 3, 2, 1, 0, 3, 2 };
    static constexpr int up[] = { 0, 1, 2, 3, 0, 1, 2, 3 }, down_[] = { 3, 2, 1, 0, 3, 2, 1, 0 }, both[] = { 0, 1, 2, 3, 2, 1, 0, 1 }, out[] = { 0, 3, 1, 2, 0, 3, 1, 2 }, pedal[] = { 0, 1, 0, 2, 0, 3, 0, 2 }, stair[] = { 0, 1, 2, 1, 2, 3, 2, 3 };
    const int* points = nullptr;
    switch (f)
    {
        case onward: points = up; break;            case backward: points = down_; break;   case thereAndBack: points = both; break;
        case outIn: points = out; break;            case inOut: points = in; break;         case leader: points = pedal; break;
        case asPlayed: points = played; break;      case stairs: points = stair; break;     case stroll: points = wander; break;
        case shuffle: points = mixed; break;
        case diceOrder: { static constexpr float h[] = { 4, -5, 1, 5, -3 }; for (int i = 0; i < 5; ++i) dot (g, 3 + 6 * (float) i, 7 + h[i], 1.9f); return; }
        case choir: for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) g.fillRoundedRectangle (10 * (float) i, -1 + 6 * (float) j, 7, 3.4f, 1.4f); return;
        case split:
            arrow (0, 10, processor.way (false));
            arrow (17, 1, processor.way (true));
            g.setColour (c.withMultipliedAlpha (0.4f));
            g.fillRect (13.4f, -2.0f, 1.2f, 17.0f);
            return;
        case drawn: { juce::Path p; p.startNewSubPath (0, 14); p.cubicTo (6, -6, 12, 18, 18, 5); g.strokePath (p, penOf (2)); polyline (g, { 18, 5, 27, -3 }, 3.2f); return; }
        default: return;
    }
    juce::Path p;
    for (int i = 0; i < 8; ++i)
    {
        const float px = 4 * (float) i, py = 14 - 4.6f * (float) points[i];
        if (i == 0) p.startNewSubPath (px, py); else p.lineTo (px, py);
    }
    g.strokePath (p, penOf (2));
}

void LadderScreen::paintTiles (juce::Graphics& g) const
{
    const auto s = processor.readSettings();
    const int lit = s.over >= 0 ? s.over : processor.figure (part());
    for (int i = 0; i < (int) figures.size(); ++i)
    {
        const int f = figures[(size_t) i];
        const auto r = tile (i);
        const bool on = f == lit;
        button (g, r, 6, on);
        drawFigure (g, f, r.getCentreX() - 14, r.getY() + 7, on ? yellow : mint);
        ScreenText::draw (g, orderNames[(size_t) f], r.getCentreX(), r.getY() + 31, 16, on ? juce::Colours::white : pale, ScreenText::centre);
    }
}

void LadderScreen::paintParts (juce::Graphics& g) const
{
    ScreenText::draw (g, "BARS", 10, 99, 19, pale);
    for (int i = 1; i <= maxBars; ++i)
    {
        const bool on = i == processor.bars();
        button (g, barKey (i), 5, on);
        ScreenText::draw (g, juce::String (i), barKey (i).getCentreX(), 99, 20, on ? juce::Colours::white : pale, ScreenText::centre);
    }
    const int n = processor.numParts(), splitIn = processor.split();
    const float at = current < 0 ? -1.0f : (float) (currentBar() * splitIn) + position / 16 * (float) splitIn;
    for (int i = 0; i < n; ++i)
    {
        const auto r = partKey (i);
        const bool on = i == part() && n > 1, live = i == (int) std::floor (at);
        key_ (g, r, 5, live ? juce::Colour (0xff4a1a50) : juce::Colour (0xff1a1244), on ? yellow : live ? pink : grid, on ? 2.2f : 1.0f);
        const bool wide = r.getWidth() > 97;
        const int f = processor.figure (i);
        drawFigure (g, f, wide ? r.getX() + 11 : r.getCentreX() - 14 * juce::jmin (1.0f, (r.getWidth() - 5) / 32), 92, on ? yellow : mint, juce::jmin (1.0f, (r.getWidth() - 5) / 32));
        if (wide)
            ScreenText::draw (g, orderNames[(size_t) f], r.getX() + 47, 99, 17, on ? juce::Colours::white : pale);
        if (live)
        {
            g.setColour (pink);
            g.fillRect (r.getX() + 3, 108.5f, (r.getWidth() - 6) * (at - (float) i), 2.0f);
        }
    }
    g.setColour (pale);
    for (int i = 1; i < processor.bars(); ++i)
        g.fillRect (partsLeft + partsWidth / (float) processor.bars() * (float) i - 1, 83.0f, 2.0f, 32.0f);
    static const char* const names[] = { "1", "1/2", "1/4" };
    for (int i = 0; i < 3; ++i)
    {
        const bool on = splitIn == 1 << i;
        button (g, splitKey (i), 5, on);
        ScreenText::draw (g, names[i], splitKey (i).getCentreX(), 99, 18, on ? juce::Colours::white : pale, ScreenText::centre);
    }
}

void LadderScreen::paintLadder (juce::Graphics& g) const
{
    for (int i = 0; i < numSteps; ++i)
    {
        g.setColour (juce::Colour (i == current ? 0xff3a1547 : i % 4 ? 0xff0e0a28 : 0xff151040));
        g.fillRect (stepX ((float) i) + 1, top - 6, step - 2, bottom - top + 10);
    }
    if (herdSize == 0)
    {
        const float middle = left + step * 8;
        ScreenText::draw (g, "YOUR CHORD IS THE LADDER", middle, 186, 30, yellow, ScreenText::centre);
        ScreenText::draw (g, "HOLD SOME KEYS, EVERY NOTE BRINGS A COW", middle, 214, 22, mint, ScreenText::centre);
        return;
    }
    juce::Graphics::ScopedSaveState state (g);
    g.reduceClipRegion (juce::Rectangle<float> (left - 8, top - 10, step * 16 + 16, bottom - top + 16).getSmallestIntegerContainer());

    // Rungs. With many of them only the first of every octave shines
    const int first = juce::roundToInt (lowTo), last = juce::roundToInt (highTo);
    for (int r = first; r <= last; ++r)
    {
        const float y = rungY ((float) r);
        const int place = wrapped (r, herdSize), cow = place < (int) line.size() ? line[(size_t) place] : 0;
        const float alpha = processor.isAsleep (cow) ? 0.08f : last - first > 9 ? (place == 0 ? 0.5f : 0.1f) : 0.42f;
        g.setColour (coats[cow].withAlpha (alpha));
        const float w = cowsOn ? 2.4f : 1.6f;
        g.fillRect (left - 6, y - w / 2, step * 16 + 6, w);
        if (place == 0 && r > first)
        {
            g.setColour (juce::Colours::white.withAlpha (0.08f));
            g.fillRect (left, (y + rungY ((float) r - 1)) / 2 - 0.5f, step * 16, 1.0f);
        }
    }
    g.setColour (yellow.withAlpha (0.4f));
    for (int i = 1; i < processor.split(); ++i)
        g.fillRect (stepX (16.0f / (float) processor.split() * (float) i) - 0.75f, top - 6, 1.5f, bottom - top + 10);

    // The line of the figure, brighter behind the light
    const auto path = [this] (float a, float b)
    {
        juce::Path p;
        p.startNewSubPath (lineAt (a));
        for (float x = a + 0.1f; x < b; x += 0.1f)
            p.lineTo (lineAt (x));
        p.lineTo (lineAt (b));
        return p;
    };
    if (! shown.empty())
    {
        g.setColour (violet.withAlpha (0.33f));
        g.strokePath (path (0, 16), penOf (2.5f));
        if (current >= 0)
        {
            const float tail = juce::jmax (0.0f, position - 4.5f);
            for (int i = 0; i < 6; ++i)
            {
                g.setColour (mint.withAlpha (0.08f + 0.14f * (float) i));
                g.strokePath (path (tail + (position - tail) * (float) i / 6, tail + (position - tail) * (float) (i + 1) / 6), penOf (3.2f));
            }
        }
    }

    const float squeeze = juce::jmin (1.0f, (rungY (0) - rungY (1)) / 13);
    for (auto& e : shown)
    {
        const bool now = e.place == current, past = current >= 0 && e.x <= position;
        float highest = 1.0e6f, lowest = -1.0e6f;
        for (auto& n : e.notes)
            if (! n.echo)
            {
                highest = juce::jmin (highest, rungY ((float) n.rung));
                lowest = juce::jmax (lowest, rungY ((float) n.rung));
            }
        if (lowest - highest > 4)
        {
            g.setColour (juce::Colours::white.withAlpha (0.19f));
            g.fillRect (stepX (e.x) + 3.5f, highest, 5.0f, lowest - highest);
        }
        for (auto& n : e.notes)
        {
            const float y = rungY ((float) n.rung), x = stepX (n.x) + 2, h = (n.loud ? 15.0f : 10.0f) * squeeze, w = juce::jmax (8.0f, n.length * step - 6);
            const juce::Rectangle<float> r (x, y - h / 2, n.echo ? juce::jmin (w, 16.0f) : w, h);
            const auto colour = coats[n.cow];
            if (n.echo)
            {
                g.setColour (colour.withAlpha (0.2f));
                g.fillRoundedRectangle (r, h / 2);
                continue;
            }
            if (now)
                for (int k = 3; k > 0; --k)
                {
                    g.setColour (colour.withAlpha (0.14f));
                    g.fillRoundedRectangle (r.expanded (4.0f * (float) k), h / 2 + 4.0f * (float) k);
                }
            g.setColour (now ? juce::Colours::white : colour.withAlpha (past ? 1.0f : 0.62f));
            g.fillRoundedRectangle (r, h / 2);
            if (n.loud && ! now)
            {
                g.setColour (colour);
                g.drawRoundedRectangle (r.expanded (3), h / 2 + 3, 1.3f);
            }
            if (n.marble)
            {
                g.setColour (now ? pink : ink);
                dot (g, r.getX() + juce::jmin (6.0f, r.getWidth() / 2), y, juce::jmax (1.5f, h * 0.24f));
            }
        }
    }
    if (current >= 0 && ! shown.empty())
    {
        const auto p = lineAt (position);
        juce::ColourGradient light (juce::Colours::white, p.x, p.y, yellow.withAlpha (0.0f), p.x + 17, p.y, true);
        light.addColour (0.3, yellow);
        g.setGradientFill (light);
        dot (g, p.x, p.y, 17);
    }
}

void LadderScreen::drawCow (juce::Graphics& g, juce::Point<float> at, float size, juce::Colour c, bool singing, bool asleep, bool horns) const
{
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (size).translated (at));
    const float alpha = asleep ? 0.2f : singing ? 1.0f : 0.72f;
    const auto coat = c.interpolatedWith (back, 1 - alpha), dark = back;
    for (const float m : { -1.0f, 1.0f })
    {
        juce::Graphics::ScopedSaveState side (g);
        g.addTransform (juce::AffineTransform::scale (m, 1));
        g.setColour (coat);
        if (horns) { juce::Path p; p.startNewSubPath (11, -17); p.quadraticTo (21, -19, 20, -31); g.strokePath (p, penOf (5)); }
        juce::Path ear; ear.startNewSubPath (13, -15); ear.quadraticTo (24, -19, 34, -10); ear.quadraticTo (26, -2, 14, -6); ear.closeSubPath();
        g.fillPath (ear);
    }
    juce::Path head; head.startNewSubPath (-15, -19); head.quadraticTo (0, -23, 15, -19); head.quadraticTo (17, -6, 13, 10); head.lineTo (-13, 10); head.quadraticTo (-17, -6, -15, -19); head.closeSubPath();
    g.fillPath (head);
    g.setColour (dark);
    if (asleep) { polyline (g, { -11, -6, -5, -6 }, 2.6f); polyline (g, { 5, -6, 11, -6 }, 2.6f); }
    else        { g.fillEllipse (-11.3f, -10.5f, 6.6f, 7); g.fillEllipse (4.7f, -10.5f, 6.6f, 7); }
    const float h = singing ? 14.0f : 10.0f, y = 12 + (singing ? 3.0f : 0.0f);
    g.fillEllipse (-20, y - h - 2.5f, 40, 2 * h + 5);
    g.setColour ((singing ? juce::Colours::white : juce::Colour (0xffe9e2ff)).interpolatedWith (back, 1 - alpha));
    g.fillEllipse (-18.5f, y - h, 37, 2 * h);
    g.setColour (dark);
    g.fillEllipse (-9.3f, 6.2f, 4.6f, 5.6f);
    g.fillEllipse (4.7f, 6.2f, 4.6f, 5.6f);
    if (singing)
        g.fillEllipse (-7, 14.5f, 14, 11);
}

/** Who sings: one cow or one field per note, tied to her rung. */
void LadderScreen::paintHerd (juce::Graphics& g) const
{
    const int n = (int) line.size();
    const float gap = (bottom - top + 6) / (float) juce::jmax (1, n);
    for (int place = 0; place < n; ++place)
    {
        const int cow = line[(size_t) place];
        const auto c = coats[cow];
        const bool asleep = processor.isAsleep (cow), singing = sings[(size_t) cow] > 0 && ! asleep;
        const float rung = rungY ((float) place);
        float y = cowY (place);
        if (drag == Drag::cow && moved && grabbed == cow)
            y = juce::jlimit (top, bottom, hand.y);
        juce::Path tie;
        tie.startNewSubPath (left - 38, y); tie.lineTo (left - 22, y); tie.lineTo (left - 14, rung); tie.lineTo (left - 6, rung);
        g.setColour (c.withAlpha (asleep ? 0.19f : 0.56f));
        g.strokePath (tie, penOf (1.6f));
        const auto name = noteName (processor.view.notes[(size_t) cow].load());
        if (cowsOn)
        {
            const float size = n > 3 ? juce::jmin (0.88f, gap * 2 / 84) : juce::jmin (1.0f, gap / 64), x = n > 3 ? (place % 2 ? 84.0f : 36.0f) : 56.0f;
            drawCow (g, { x, y + 2 }, size, c, singing, asleep, processor.view.notes[(size_t) cow].load() < processor.view.notes[(size_t) (n / 2)].load());
            ScreenText::draw (g, name, left - 42, y - 11, 19, asleep ? c.withAlpha (0.38f) : c, ScreenText::right);
        }
        else
        {
            const juce::Rectangle<float> r (10, y - juce::jmin (13.0f, gap / 2 - 1), 134, juce::jmin (26.0f, gap - 2));
            key_ (g, r, r.getHeight() / 2, singing ? c : tileBack, c.withAlpha (asleep ? 0.25f : 0.69f), 1.5f);
            ScreenText::draw (g, name, 26, y, 22, singing ? ink : asleep ? c.withAlpha (0.38f) : c);
            ScreenText::draw (g, asleep ? juce::String ("MUTED") : juce::String (place + 1), 132, y, 18, singing ? ink : asleep ? juce::Colour (0xff6a5fa0) : pale, ScreenText::right);
        }
    }
    // COWS on or off
    const juce::Rectangle<float> pill (12, 309, 30, 15);
    key_ (g, pill, 7.5f, cowsOn ? juce::Colour (0xff14504f) : juce::Colour (0xff120e30), cowsOn ? mint : violet, 1.5f);
    g.setColour (cowsOn ? yellow : pale);
    dot (g, cowsOn ? 34.0f : 20.0f, 316.5f, 4.6f);
    ScreenText::draw (g, "COWS", 49, 317, 19, cowsOn ? mint : pale);
}

/** Without cows every food is a sign that says what it does. */
void LadderScreen::drawIcon (juce::Graphics& g, Food f, juce::Point<float> at, float size) const
{
    if (cowsOn)
        return drawFood (g, f, at, size);
    static const juce::Colour colours[] = { pale, pale, mint, juce::Colour (0xff8fb6ff), juce::Colour (0xffa8e86a), juce::Colour (0xffffc766), rose, yellow, orange };
    juce::Graphics::ScopedSaveState state (g);
    g.addTransform (juce::AffineTransform::scale (size / 34).translated (at));
    g.setColour (colours[f]);
    const auto bar = [&g] (float x, float y, float w, float h, float r = 2) { g.fillRoundedRectangle (x, y, w, h, r); };
    juce::Path p;
    switch (f)
    {
        case hay:     bar (-8, -3, 16, 6); break;
        case apple:   p.addTriangle (0, -11, 10, 2, -10, 2); g.fillPath (p); bar (-9, 6, 18, 4, 1); break;
        case pumpkin: p.addTriangle (0, 11, 10, -2, -10, -2); g.fillPath (p); bar (-9, -10, 18, 4, 1); break;
        case turnip:  bar (-17, -3, 34, 6); break;
        case chili:   for (const float x : { -13.0f, -3.5f, 6.0f }) bar (x, -3, 7, 6, 1); break;
        case salt:    bar (-10, 2, 5, 9, 1); bar (-2.5f, -4, 5, 15, 1); bar (5, -11, 5, 22, 1); break;
        case marble:  g.drawEllipse (-9, -9, 18, 18, 2.5f); dot (g, 0, 0, 2.6f); break;
        case trough:  for (const float y : { -11.0f, -4.5f, 2.0f, 8.5f }) bar (-10, y, 20, 4, 1); break;
        case empty: case numFoods: break;
    }
}
void LadderScreen::drawIcons (juce::Graphics& g, Foods foods, juce::Point<float> at, float size) const
{
    std::array<Food, 8> all {};
    int n = 0;
    for (int f = hay; f < numFoods; ++f)
        if (has (foods, (Food) f))
            all[(size_t) n++] = (Food) f;
    static constexpr float two[][2] = { { -.31f, -.2f }, { .31f, .2f } }, three[][2] = { { -.33f, .25f }, { .33f, .25f }, { 0, -.3f } }, four[][2] = { { -.32f, -.3f }, { .32f, -.3f }, { -.32f, .3f }, { .32f, .3f } };
    for (int i = 0; i < n; ++i)
    {
        const auto* p = n == 1 ? nullptr : n == 2 ? two[i] : n == 3 ? three[i] : four[i % 4];
        const float shift = n > 4 ? (i < 4 ? -0.14f : 0.14f) : 0.0f, scale = n == 1 ? 1.0f : n == 2 ? 0.69f : n == 3 ? 0.56f : n == 4 ? 0.52f : 0.4f;
        drawIcon (g, all[(size_t) i], p == nullptr ? at : at + juce::Point<float> (p[0], p[1] + shift) * size, size * scale);
    }
}

void LadderScreen::paintSteps (juce::Graphics& g) const
{
    int first = -1, last = -1;
    for (int i = 0; i < numSteps; ++i)
        if (pick >> i & 1) { if (first < 0) first = i; last = i; }
    ScreenText::draw (g, first == last ? "STEP " + juce::String (first + 1) : "STEPS " + juce::String (first + 1) + "-" + juce::String (last + 1), left - 10, 317, 19, yellow, ScreenText::right);

    // LENGTH: one bar for each time the figure plays
    if (processor.value ("length") > 0.5f && ! shown.empty())
    {
        size_t i = 0;
        while (i < shown.size())
        {
            size_t j = i;
            while (j + 1 < shown.size() && shown[j + 1].pass == shown[i].pass && shown[j + 1].drawn == shown[i].drawn && shown[j + 1].place > shown[j].place
                   && shown[j + 1].place * processor.split() / 16 == shown[i].place * processor.split() / 16)
                ++j;
            if (! shown[i].drawn)
            {
                const float x = stepX ((float) shown[i].place) + 3;
                g.setColour (shown[i].pass % 2 ? violet : mint);
                g.fillRoundedRectangle (x, 285, stepX ((float) shown[j].place + 1) - 3 - x, 3.5f, 1.7f);
            }
            i = j + 1;
        }
    }
    bool chance = false;
    for (const char* id : { "wild", "marbles", "drunk", "stoned", "spaced" })
        chance = chance || processor.value (id) > 0;
    if (chance)
        for (auto& e : shown)
            if (e.anchor)
            {
                const float x = stepX ((float) e.place) + step / 2;
                juce::Path p; p.addTriangle (x - 5, top - 10, x + 5, top - 10, x, top - 3);
                g.setColour (yellow);
                g.fillPath (p);
            }

    for (int i = 0; i < numSteps; ++i)
    {
        const auto r = stepKey (i);
        const auto foods = processor.foods (i);
        const bool now = i == current, on = (pick >> i & 1) != 0 || dropAt == i;
        if (on)
        {
            g.setColour (yellow.withAlpha (0.19f));
            g.fillRoundedRectangle (r.expanded (3), 8);
        }
        key_ (g, r, 6, juce::Colour (now ? 0xff5a1f5c : foods != 0 ? 0xff1d1548 : 0xff0e0a28), on ? yellow : now ? pink : juce::Colour (foods != 0 ? 0xff4a3a9a : 0xff241c55), on ? 2.6f : now ? 2.0f : 1.0f);
        if (foods == 0)
        {
            g.setColour (juce::Colour (0xff4a3c8c));
            g.fillRect (r.getCentreX() - 4, r.getCentreY() - 1, 8.0f, 2.0f);
        }
        drawIcons (g, foods, r.getCentre(), 29);
    }
}

void LadderScreen::paintFood (juce::Graphics& g) const
{
    for (int f = 0; f < numFoods; ++f)
    {
        bool on = true;
        for (int i = 0; i < numSteps; ++i)
            if (pick >> i & 1)
                on = on && (f == empty ? processor.foods (i) == 0 : has (processor.foods (i), (Food) f));
        const auto r = foodKey (f);
        button (g, r, 6, on);
        const float x = r.getX(), y = r.getCentreY();
        const auto text = on ? juce::Colours::white : pale;
        if (f == empty)
        {
            g.setColour (rose);
            polyline (g, { r.getCentreX() - 6.5f, y - 6.5f, r.getCentreX() + 6.5f, y + 6.5f }, 2.5f);
            polyline (g, { r.getCentreX() + 6.5f, y - 6.5f, r.getCentreX() - 6.5f, y + 6.5f }, 2.5f);
            continue;
        }
        drawIcon (g, (Food) f, { x + 18, y }, 24);
        const juce::String what (foodWhat[f]);
        if (cowsOn)
        {
            ScreenText::draw (g, foodNames[(size_t) f], x + 36, y - 7, 17, text);
            ScreenText::draw (g, what, x + (f == trough ? 34 : 36), y + 8, f == trough ? 13.0f : 14.0f, on ? yellow : mint);
        }
        else if (what.length() > 7 && what.containsChar (' '))
        {
            ScreenText::draw (g, what.upToFirstOccurrenceOf (" ", false, false), x + 36, y - 7, 16, text);
            ScreenText::draw (g, what.fromFirstOccurrenceOf (" ", false, false), x + 36, y + 8, 16, text);
        }
        else
            ScreenText::draw (g, what, x + 36, y, 18, text);
    }
}

void LadderScreen::paintWays (juce::Graphics& g) const
{
    key_ (g, { waysLeft, 82, 254, 92 }, 8, juce::Colour (0xff1a1244), yellow, 2);
    for (const bool isHigh : { true, false })
    {
        ScreenText::draw (g, isHigh ? "HIGH" : "LOW", waysLeft + 12, wayKey (isHigh, 0).getCentreY(), 20, yellow);
        for (int i = 0; i < numWays; ++i)
        {
            const bool on = processor.way (isHigh) == i;
            const auto r = wayKey (isHigh, i);
            button (g, r, 6, on);
            ScreenText::draw (g, wayNames[i], r.getCentreX(), r.getCentreY(), 19, on ? juce::Colours::white : pale, ScreenText::centre);
        }
    }
}

void LadderScreen::drawFood (juce::Graphics& g, Food food, juce::Point<float> at, float size, float alpha)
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

void LadderScreen::paintList (juce::Graphics& g) const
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

void LadderScreen::clickList (juce::Point<float> p)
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

//============================================================================== mouse
int LadderScreen::stepAt (juce::Point<float> p, float from, float to) const
{
    const int i = (int) std::floor ((p.x - left) / step);
    return p.y >= from && p.y < to && i >= 0 && i < numSteps ? i : -1;
}
int LadderScreen::cowAt (juce::Point<float> p) const
{
    if (line.empty() || p.x >= left - 8 || p.y < top - 8 || p.y > bottom + 6)
        return -1;
    size_t best = 0;
    for (size_t i = 1; i < line.size(); ++i)
        if (std::abs (cowY ((int) i) - p.y) < std::abs (cowY ((int) best) - p.y))
            best = i;
    return line[best];
}

juce::String LadderScreen::getTooltip()
{
    return isMouseButtonDown() ? juce::String() : tipAt (getMouseXYRelative().toFloat());
}
juce::String LadderScreen::tipAt (juce::Point<float> p) const
{
    static const char* const ways[] = {
        "Plays your chord from the lowest to the highest note.", "Plays your chord from the highest to the lowest note.", "Goes up and comes back down.", "Lowest, highest, then on to the middle.", "Highest, lowest, then on to the middle.",
        "The lowest note comes back before every other one.", "In the order you played the keys.", "Any note of the chord, rolled anew.", "All notes at once.", "Three up, then one step back: 1 2 3, 2 3 4.",
        "First the low half of the chord, then the high one. Click again to choose their directions.", "Wanders up and down, one note at a time.", "Mixes the chord. Every note once, then it mixes again.", "Plays what you draw. Drag across the ladder." };
    static const char* const foods[] = {
        "Empties the chosen steps: a rest.", "A plain note.", "One octave higher.", "One octave lower.", "A long note that rings into the next step.", "Three fast notes in one step.", "As loud as it gets.", "Any note of your chord, up to an octave higher.", "The whole chord at once." };
    if (listOpen)
        return p.y < 34 ? (p.x > width - 90 ? "Back to the ladder." : "") : p.x < listLeft - 4 ? "Pick a style." : "Click a preset to load it.";
    if (p.y < 34)
    {
        const auto at = [&p] (int c) { return chip (c).toFloat().contains (p); };
        if (p.x < 26)  return "Previous preset.";
        if (p.x < 50)  return "Next preset.";
        if (p.x < 258) return "Opens the preset list. A star means you changed something.";
        if (const int t = turnAt (p); t >= 0)
            return t == 1 ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too.";
        if (at (holdChip))    return "The chord goes on after you let go, until you play a new one.";
        if (at (jamChip))     return "Without any key it plays a chord of its own. The first key you play switches it off.";
        if (at (soundChip))   return processor.isMidiEffect() ? "Plays the instrument that comes after it on this track." : "SOUND: the built-in sound and MIDI. MIDI: only notes, for another instrument.";
        if (at (clipChip))    return "Drag it onto a track: four bars of what you hear, as a MIDI clip.";
        if (at (restartChip)) return "BAR: every bar and part begins from the start. LOOP: the figure runs on across them.";
        return {};
    }
    if (popover && processor.figure (part()) == split && juce::Rectangle<float> (waysLeft, 82, 254, 92).contains (p))
        return p.y < 128 ? "How the high half of the chord is played." : "How the low half of the chord is played.";
    if (p.y < 81)
    {
        const int i = (int) ((p.x - 8) / tileWidth);
        return i >= 0 && i < (int) figures.size() ? juce::String (ways[figures[(size_t) i]]) + " Hold it down to hear it for a moment only." : juce::String();
    }
    if (p.y < 118)
    {
        if (p.x < partsLeft - 4)              return "How many bars it takes until the pattern repeats.";
        if (p.x > partsLeft + partsWidth)     return "Cuts every bar into one, two or four parts. Each part gets its own figure.";
        return processor.numParts() > 1 ? "Click a part, then choose its figure above." : "One figure for the whole bar. Choose more BARS or a smaller part to combine several.";
    }
    if (cowsKey().contains (p))               return "Cows and food, or plain fields and signs. Changes only the look.";
    if (cowAt (p) >= 0)                       return "One note of your chord. Click to mute it, drag it up or down to change the order.";
    if (p.y < 284 && p.x >= left)             return "Drag to draw your own melody. Press and hold to repeat the last steps, move sideways for one to four of them.";
    if (stepAt (p, 284, 343) >= 0)            return "Click a step or drag across several, then choose below what they do. Double-click switches a step off or on.";
    if (p.y >= 343)
        for (int f = 0; f < numFoods; ++f)
            if (foodKey (f).contains (p))
                return juce::String (foods[f]) + (f == empty ? "" : " Goes to the chosen steps, click again to take it away.");
    return {};
}

void LadderScreen::clickBar (juce::Point<float> p)
{
    const auto at = [&p] (int c) { return chip (c).toFloat().contains (p); };
    if (p.x < 26)              processor.loadPreset (processor.presetIndex() - 1);
    else if (p.x < 50)         processor.loadPreset (processor.presetIndex() + 1);
    else if (p.x < 258)        { bank = presets::bankOf (processor.presetIndex()); listOpen = true; popover = false; }
    else if (const int t = turnAt (p); t >= 0)
    {
        const auto what = t == 1 ? processor.history.redo() : processor.history.undo();
        turn = -1;                              // so that the display can say what it was
        message (t == 1 ? "REDO" : "UNDO", what.isEmpty() ? juce::String ("NOTHING LEFT") : what == "SETTING" ? juce::String ("PATTERN") : what);
    }
    else if (at (clipChip))    { drag = Drag::clip; message ("", "INTO A SLOT"); }
    else if (at (jamChip))     { processor.jam = ! processor.jam; message ("JAM", processor.jam ? "ON" : "OFF"); }
    else if (at (restartChip))
    {
        const bool bar = processor.value ("restart") < 0.5f;
        processor.setValue ("restart", bar ? 1.0f : 0.0f);
        message ("", bar ? "NEW IN EVERY BAR" : "RUNS ACROSS BARS");
    }
    else
        for (auto [c, id, title] : { std::tuple { holdChip, "hold", "HOLD" }, { soundChip, "sound", "SOUND" } })
            if (at (c) && ! (c == soundChip && processor.isMidiEffect()))
            {
                const bool on = processor.value (id) < 0.5f;
                processor.setValue (id, on ? 1.0f : 0.0f);
                message (title, on ? "ON" : "OFF");
            }
}

void LadderScreen::chooseFigure (int f)
{
    if (f == drawn)
    {
        if (processor.figure (part()) != drawn)
            makeDrawn (part());
    }
    else
        processor.setFigure (part(), f);
    message (partName (part()), orderNames[(size_t) f]);
}

/** DRAW takes over the melody of the figure that was there. */
void LadderScreen::makeDrawn (int i)
{
    const auto s = processor.readSettings();
    const auto loop = loopOf (s);
    const int bar = i / s.split, in = i % s.split, size = juce::jmax (1, herdSize);
    for (int at = 0; at < loop.length; ++at)
    {
        const int place = loop.index[(size_t) at];
        if (place * s.split / numSteps != in)
            continue;
        // The round that plays now, or the first one with this bar
        const int64_t round = current >= 0 && currentBar() == bar ? floorDiv ((int) number, loop.length) : bar;
        processor.draw (bar, place, juce::jmax (0, rungAt (s, loop, size, round * loop.length + at)));
    }
    processor.setFigure (i, drawn);
}

void LadderScreen::beginDrawing()
{
    const int bar = currentBar();
    processor.holdHistory (true, bar == 0);
    processor.repeatBar (true);
    for (int i = 0; i < processor.split(); ++i)
        if (processor.figure (bar * processor.split() + i) != drawn)
            makeDrawn (bar * processor.split() + i);
    drawnAt = down;
}

void LadderScreen::drawTo (juce::Point<float> p)
{
    const int bar = currentBar(), size = juce::jmax (1, herdSize), climb = juce::jlimit (1, 4, juce::roundToInt (processor.value ("climb")));
    const int from = juce::jlimit (0, numSteps - 1, (int) std::floor ((drawnAt.x - left) / step)), to = juce::jlimit (0, numSteps - 1, (int) std::floor ((p.x - left) / step));
    const int count = juce::jmax (1, std::abs (to - from));
    for (int k = 0; k <= count; ++k)            // a fast hand leaves no gaps
    {
        const float u = (float) k / (float) count, y = drawnAt.y + (p.y - drawnAt.y) * u;
        const int place = juce::roundToInt ((float) from + (float) (to - from) * u);
        if (processor.foods (place) == 0)
            processor.setFoods (place, bit (hay));
        const auto f = processor.foods (place);
        const int octave = (has (f, apple) ? 1 : 0) - (has (f, pumpkin) ? 1 : 0);
        const int rung = juce::roundToInt (low - 0.5f + (bottom - 6 - y) / (bottom - top - 12) * (high - low + 1)) - octave * size;
        processor.draw (bar, place, juce::jlimit (0, size * climb - 1, rung));
    }
    drawnAt = p;
    message ("", "DRAW");
}

void LadderScreen::feed (Food f, bool onlyAdd)
{
    bool all = true;
    for (int i = 0; i < numSteps; ++i)
        if (pick >> i & 1)
            all = all && has (processor.foods (i), f);
    for (int i = 0; i < numSteps; ++i)
        if (pick >> i & 1)
            processor.setFoods (i, f == empty ? Foods (0) : all && ! onlyAdd ? without (processor.foods (i), f) : with (processor.foods (i), f));
    message ("", juce::String (foodWhat[f]) + (f != empty && all && ! onlyAdd ? " OFF" : ""));
}

void LadderScreen::mouseDown (const juce::MouseEvent& e)
{
    const auto p = hand = down = e.position;
    moved = false;
    drag = Drag::none;
    grabbed = dropAt = -1;
    downTime = juce::Time::getMillisecondCounter();
    if (listOpen)
    {
        clickList (p);
        repaint();
        return;
    }
    if (popover)
    {
        if (juce::Rectangle<float> (waysLeft, 82, 254, 92).contains (p))
        {
            for (const bool isHigh : { true, false })
                for (int i = 0; i < numWays; ++i)
                    if (wayKey (isHigh, i).contains (p))
                    {
                        processor.setWay (isHigh, i);
                        message (isHigh ? "HIGH" : "LOW", wayNames[i]);
                    }
            return;
        }
        popover = false;
        if (p.y >= 81)
        {
            repaint();
            return;
        }
    }
    if (p.y < 34)
        clickBar (p);
    else if (p.y < 81)
    {
        grabbed = figures[(size_t) juce::jlimit (0, (int) figures.size() - 1, (int) ((p.x - 8) / tileWidth))];
        drag = Drag::figure;
        if (grabbed != drawn)
            processor.holdFigure (grabbed);
        message ("", orderNames[(size_t) grabbed]);
    }
    else if (p.y < 118)
    {
        if (p.x < partsLeft - 4)
        {
            const int n = juce::jlimit (1, maxBars, (int) ((p.x - 42) / 27) + 1);
            processor.setBars (n);
            chosenPart = part();
            message ("", juce::String (n) + (n > 1 ? " BARS" : " BAR"));
        }
        else if (p.x > partsLeft + partsWidth)
        {
            const int n = 1 << juce::jlimit (0, 2, (int) ((p.x - 772) / 33)), before = processor.split();
            chosenPart = part() * n / before;
            processor.setSplit (n);
            message ("", n == 1 ? "WHOLE BARS" : n == 2 ? "HALF BARS" : "QUARTER BARS");
        }
        else
            choosePart ((int) ((p.x - partsLeft) / partsWidth * (float) processor.numParts()));
    }
    else if (cowsKey().contains (p))
    {
        cowsOn = ! cowsOn;
        if (onCows)
            onCows (cowsOn);
    }
    else if (const int c = cowAt (p); c >= 0)
    {
        drag = Drag::cow;
        grabbed = c;
    }
    else if (p.y < 284 && p.x >= left - 8)
    {
        if (herdSize > 0)
            drag = Drag::ladder;
        held = 0;
    }
    else if (const int s = stepAt (p, 284, 343); s >= 0)
    {
        const auto now = juce::Time::getMillisecondCounter();
        if (lastTap == s && now - lastTapTime < 350)
        {
            processor.setFoods (s, processor.foods (s) != 0 ? Foods (0) : bit (hay));
            lastTap = -1;
        }
        else
        {
            lastTap = s;
            lastTapTime = now;
        }
        pick = 1u << s;
        drag = Drag::steps;
        grabbed = s;
    }
    else if (p.y >= 343)
        for (int f = 0; f < numFoods; ++f)
            if (foodKey (f).expanded (2).contains (p))
            {
                drag = Drag::food;
                grabbed = f;
                break;
            }
    repaint();
}

void LadderScreen::mouseDrag (const juce::MouseEvent& e)
{
    hand = e.position;
    if (! moved && hand.getDistanceFrom (down) > 6)
    {
        moved = true;
        if (drag == Drag::cow)
            processor.holdHistory (true);
        if (drag == Drag::ladder)
        {
            drag = Drag::drawing;
            beginDrawing();
        }
    }
    if (drag == Drag::stutter)
    {
        const int n = juce::jlimit (1, 4, 2 + juce::roundToInt ((hand.x - down.x) / 34));
        processor.stutter (n);
        message ("STUTTER", juce::String (n));
        return;
    }
    if (! moved)
        return;

    if (drag == Drag::drawing)
        drawTo (hand);
    else if (drag == Drag::steps)
    {
        const int s = juce::jlimit (0, numSteps - 1, (int) std::floor ((hand.x - left) / step));
        pick = 0;
        for (int i = juce::jmin (s, grabbed); i <= juce::jmax (s, grabbed); ++i)
            pick |= 1u << i;
    }
    else if (drag == Drag::food)
        dropAt = stepAt (hand, 200, 343);
    else if (drag == Drag::cow)
    {
        const int from = (int) (std::find (line.begin(), line.end(), grabbed) - line.begin());
        const int over = cowAt ({ 60, juce::jlimit (top, bottom, hand.y) });
        const int to = (int) (std::find (line.begin(), line.end(), over) - line.begin());
        processor.moveCow (from, to);
        line = processor.herdLine();
    }
    else if (drag == Drag::clip)
    {
        drag = Drag::none;
        if (const auto file = processor.writeMidiClip(); file.existsAsFile())
            juce::DragAndDropContainer::performExternalDragDropOfFiles ({ file.getFullPathName() }, false, this);
    }
    repaint();
}

void LadderScreen::mouseMove (const juce::MouseEvent& e)
{
    turn = turnAt (e.position);
}

void LadderScreen::mouseUp (const juce::MouseEvent& e)
{
    hand = e.position;
    switch (drag)
    {
        case Drag::figure:
            processor.holdFigure (-1);
            if (juce::Time::getMillisecondCounter() - downTime < 300)
            {
                chooseFigure (grabbed);
                popover = grabbed == split;      // its directions
            }
            break;
        case Drag::stutter: processor.stutter (0); break;
        case Drag::drawing: processor.repeatBar (false); processor.holdHistory (false); break;
        case Drag::food:
            if (const int s = moved ? stepAt (hand, 200, 343) : -1; s >= 0)
            {
                pick = 1u << s;
                feed ((Food) grabbed, true);
            }
            else if (const int c = moved ? cowAt (hand) : -1; c >= 0)
            {
                processor.treat (c, (Food) grabbed);
                message ("", grabbed == empty ? "NO MORE TREATS" : juce::String (foodNames[(size_t) grabbed]) + " FOR " + noteName (processor.view.notes[(size_t) c].load()));
            }
            else if (foodKey (grabbed).expanded (2).contains (hand))
                feed ((Food) grabbed, false);
            break;
        case Drag::cow:
            if (! moved)
            {
                processor.toggleSleep (grabbed);
                message (noteName (processor.view.notes[(size_t) grabbed].load()), processor.isAsleep (grabbed) ? "MUTED" : "SINGS");
            }
            else
                processor.holdHistory (false);
            break;
        case Drag::none: case Drag::ladder: case Drag::steps: case Drag::clip: break;
    }
    drag = Drag::none;
    grabbed = dropAt = -1;
    moved = false;
    repaint();
}
