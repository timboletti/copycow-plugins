#include "Editor.h"
using namespace cowui;
using namespace dub;

namespace
{
constexpr float pi = MathConstants<float>::pi; constexpr float gridX = 206, gridP = 31; constexpr float rowY[3] = { 736, 780, 824 };
const Colour dim (0xff8f84c4), frame (0xff5a4f94), blue (0xff5b7dff), lilac (0xffff9cf0);
const char* const moveNames[3] = { "THROW", "OLE", "STAMPEDE" };
const char* const moveTips[3] = { "Tosses whatever plays into the echo, then the tail rings out. Click to switch, hold for a quick throw.", "The dry sound is gone, only the echo stays. Click to switch, hold for a moment.", "The echo gets twice as fast on every beat, up to a gallop. Click to switch, hold for a moment." };
Point<float> lamp (int i) { const float a = (float) i / 7 * 2.36f; return { 363 + 90 * std::sin (a), 528 - 90 * std::cos (a) }; }
Rectangle<float> pad (int row, int i) { return { gridX + gridP * (float) i, rowY[row] - 19, 28, 38 }; }
float unit (float v) { return jlimit (0.0f, 1.0f, v); }
}

//==============================================================================
// Ein Klang verlaesst den Bullen und laeuft nach aussen, ein Umriss je Echo. Quer ziehen dreht HORNS, hoch und runter TIME
struct DubEditor::Stage : Screen, TooltipClient
{
    Stage (DubEditor& e) : Screen (e.proc, 250), ed (e), proc (e.proc), en (e.proc.engine) { s = proc.settings(); horn = (float) horns (s); inside = proc.bull != 0 ? 1.0f : 0.0f; }
    static Rectangle<float> chip() { return { 6, 219, 92, 27 }; }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); if (browser) return p.y < 36 ? (p.x > SW - 90 ? "Back to the bull." : "") : p.x < listX - 6 ? "Pick a group." : "Click a preset to load it.";
        if (p.y < 34 && p.x < nameEnd + 10) return p.x < 33 ? "Previous preset." : p.x < 62 ? "Next preset." : "Opens the preset list. A star means you changed something."; if (chip().contains (p)) return "Sends the bull away for a clean view: one bar per echo.";
        return p.y > 34 ? "Drag sideways for HORNS, up and down for TIME. Let go and TIME springs back to the beat." : "";
    }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; time += dt; s = proc.settings(); moves = en.moves.load(); beat = en.beatNow.load(); auto to = [dt] (float& a, float b, float speed) { a += (b - a) * (1 - std::exp (-dt * speed)); };
        to (horn, (float) horns (s), 12); to (toss, moves & 1 ? 1.0f : 0.0f, 18); to (cloth, moves & 2 ? 1.0f : 0.0f, 9); to (run, moves & 4 ? 1.0f : 0.0f, 12); to (inside, proc.bull != 0 ? 1.0f : 0.0f, 12); to (bend, jlimit (-1.6f, 1.4f, en.bend.load()), 25); for (int i = 0; i < 3; ++i) to (md[i], s.on ? s.v[(size_t) (Drunk + i)] : 0.0f, 12);
    }
    float past (double sec) const { const int n = (int) std::lround (sec * 100); return n >= Engine::histSize ? 0.0f : en.history[(size_t) ((en.histAt.load() - n) & (Engine::histSize - 1))].load (std::memory_order_relaxed); }
    // h: -1 die Hoerner haengen schwer herunter, 1 sie stehen duenn auf
    static void head (Path& p, float h, float jaw)
    {
        const float y1 = -52 - h * 8, ty = -62 - h * 42, tx = 112 - jmax (0.0f, h) * 34, dn = jmin (0.0f, h);
        for (float d : { -1.0f, 1.0f }) { p.startNewSubPath (d * 30, -42); p.cubicTo (d * 70, y1 + 18, d * (tx + 10), y1 + 26 - dn * 14, d * tx, ty); p.cubicTo (d * (tx - 6), y1 + 4 - dn * 10, d * 66, y1 - 8, d * 26, -60); }
        p.startNewSubPath (-28, -60); p.quadraticTo (0, -70, 28, -60); p.lineTo (36, -34); p.lineTo (27, 20); p.quadraticTo (37, 28, 35, 44 + jaw); p.quadraticTo (33, 62 + jaw, 14, 62 + jaw); p.lineTo (-14, 62 + jaw); p.quadraticTo (-33, 62 + jaw, -35, 44 + jaw); p.quadraticTo (-37, 28, -27, 20); p.lineTo (-36, -34); p.closeSubPath();
        for (float d : { -1.0f, 1.0f }) { p.startNewSubPath (d * 36, -34); p.quadraticTo (d * 64, -42, d * 76, -24); p.quadraticTo (d * 56, -14, d * 34, -24); }
    }
    static void line (Graphics& g, const Path& p, float w, const AffineTransform& m = {}) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded), m); }
    void paintMain (Graphics& g) override
    {
        const float w = SW, cx = w / 2, cy = (float) h / 2 + 20, D = en.delay.load() / (float) (1 << en.stage.load()), fb = jlimit (0.2f, 0.97f, en.feedback.load()), in = en.inLevel.load(), tail = s.on ? s.v[Tail] * std::sin (pi * beat) : 0, chew = 1 - (s.on ? s.v[Chew] : 0) * 0.8f * (0.5f - 0.5f * std::cos (2 * pi * beat * 3)); const bool open = s.on && horns (s) != 0;
        g.setColour (Colour (0x663b2f78)); for (float x = std::fmod (cx, 40.0f); x < w; x += 40) g.fillRect (x, 34.0f, 1.0f, (float) h - 64); for (float y = 50; y < (float) h - 30; y += 40) g.fillRect (3.0f, y, w - 6, 1.0f);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (3, 34, SW - 6, h - 62);
            if (md[2] > 0.02f) for (int i = 0; i < 50; ++i) { const int z = 1 + i % 3; g.setColour ((i % 6 ? Colour (0xffd9d0ff) : yellow).withAlpha (unit (md[2] * (0.35f + 0.4f * std::sin (time * 1.4f + (float) i))))); g.fillRect (std::fmod ((float) i * 97.3f + time * (float) z * 5, w), 36 + std::fmod ((float) i * 53.7f, (float) h - 70), (float) z, (float) z); }
            if (inside > 0.02f) bull (g, cx, cy, D, fb, in, tail, chew, open); if (inside < 0.98f) bars (g, D, fb, in, tail, chew);
        }
        header (g, w - 14, s.on ? "HORNS " + String (horns (s) == 0 ? "OFF" : (horns (s) < 0 ? "DARK " : "THIN ") + String (roundToInt (std::abs (horns (s)) * 100))) : "BYPASS");
        { const auto k = chip(); const bool on = proc.bull != 0; g.setColour (on ? mint : frame); g.fillRect (12, h - 21, 28, 14); g.setColour (dark); g.fillRect (14, h - 19, 24, 10); g.setColour (on ? yellow : pale); g.fillRect (15 + 12 * inside, (float) h - 18, 10.0f, 8.0f); text (g, "BULL", 46, (float) h - 9, on ? mint : pale, 18); juce::ignoreUnused (k); }
        text (g, ed.timeText(), w - 14, (float) h - 9, pale, 18, 2); if (const String m = moves & 4 ? "STAMPEDE X" + String (1 << en.stage.load()) : moves & 1 ? "THROW" : moves & 2 ? "OLE!" : ""; m.isNotEmpty()) text (g, m, cx, (float) h - 9, pink, 22, 1);
    }
    void bull (Graphics& g, float cx, float cy, float D, float fb, float in, float tail, float chew, bool open) const
    {
        const float z0 = 0.86f, gap = 0.3f * jlimit (0.22f, 2.0f, std::pow (D / 0.375f, 0.55f)), chewing = s.on ? s.v[Chew] : 0, jaw = (s.on ? s.v[Moo] : 0) * en.mouth.load() * 18 + chewing * (3 + 3 * std::sin (2 * pi * beat * 3));
        for (int i = 9; i > 0; --i)
        {
            const float l = past (i * D) * std::pow (fb, (float) i - 1), a = unit ((open || (moves & 1) ? 0.1f * std::pow (0.8f, (float) i) : 0.04f) + l * 2.4f * chew) * inside; if (a < 0.02f) continue; const float z = z0 * (1 + (float) i * gap), dr = md[0] * std::sin (time * 2.1f + (float) i * 0.8f), n = (float) i;
            Path p; head (p, horn, jaw * 0.5f); g.setColour ((i % 2 ? mint : horn < 0 ? blue : lilac).withAlpha (a)); line (g, p, 1.3f + l * 5, AffineTransform::rotation (dr * 0.09f * jmin (n, 4.0f)).scaled (z).translated (cx + tail * n * 22 + dr * n * 5, cy + md[1] * n * n * 1.1f - n * 2));
        }
        const auto m = AffineTransform::rotation (toss * -0.3f + md[0] * 0.16f * std::sin (time * 1.7f)).scaled (z0 * (1 + bend * 0.28f), z0 * (1 - bend * 0.24f)).translated (cx + run * std::sin (time * 46) * 3 - cloth * 26, cy - toss * 14 + in * 3); const float alpha = inside * (1 - cloth * 0.65f);
        Path p; head (p, horn, jaw); g.setColour (dark.withAlpha (inside)); g.fillPath (p, m); g.setColour (cream.withAlpha (alpha)); line (g, p, jlimit (2.0f, 4.6f, 3.4f - horn * 1.2f), m); auto ink = [&] (const Path& q, float t = 2.6f) { line (g, q, t, m); };
        // Gesicht, nur Linien
        const float st = md[1], ey = -14; Path f; for (float d : { -1.0f, 1.0f }) { f.startNewSubPath (d * 28, ey - 12 - st * 2); f.lineTo (d * 8, ey - 4 + (1 - st) * 3); f.addEllipse (d * 13 - 4.5f, 30, 9, 6); if (md[2] > 0.5f) f.addEllipse (d * 17 - 5, ey - 1, 10, 10); }
        if (jaw > 5) f.addEllipse (std::sin (3 * pi * beat) * chewing * 5 - 9, 50 + jaw * 0.03f, 18, jaw * 0.84f); else { f.startNewSubPath (-14, 50); f.quadraticTo (0, 54, 14, 50); }
        f.startNewSubPath (-9, -62); f.quadraticTo (-4, -46, -9, -38); f.startNewSubPath (0, -64); f.quadraticTo (5, -46, 0, -34); f.startNewSubPath (9, -62); f.quadraticTo (13, -50, 8, -40); ink (f);
        if (md[2] <= 0.5f) { Path e; for (float d : { -1.0f, 1.0f }) e.addEllipse (d * 17 - 4, ey + 4 + md[0] * d * 3 - 4 * (1 - st * 0.65f), 8, 8 * (1 - st * 0.65f)); g.setColour ((st > 0.3f ? rose : moves & 5 ? pink : cream).withAlpha (alpha)); g.fillPath (e, m); }
        if (const float sm = unit (in * (0.3f + (s.on ? s.v[Dirt] : 0) + toss)); sm > 0.08f) { g.setColour (pale.withAlpha (alpha * sm)); Path q; for (float d : { -1.0f, 1.0f }) for (float j : { 0.0f, 1.0f }) { q.startNewSubPath (d * (20 + j * 3), 36 + j * 7); q.quadraticTo (d * (38 + j * 4), 34 + j * 9, d * (44 + sm * 22), 42 + j * 11); } ink (q, 2.2f); }
        if (cloth > 0.02f) { const float x = SW + 20 - cloth * (SW / 2.0f - 78), y = cy - 60; Path c; c.startNewSubPath (x, y); c.lineTo (x + 92, y + 6); for (int j = 0; j <= 10; ++j) c.lineTo (x + 92 - (float) j * 9.2f + std::sin (time * 4 + (float) j * 0.7f) * 4, y + 104 + std::sin (time * 3 + (float) j) * 6); c.closeSubPath(); g.setColour (pink.withAlpha (0.22f * cloth * inside)); g.fillPath (c); g.setColour (pink.withAlpha (cloth * inside)); line (g, c, 3); }
    }
    // Saubere Ansicht: links der Eingang, dann ein Balken je Echo. Hoehe ist der Pegel, die Lage nach oben oder unten das Panorama
    void bars (Graphics& g, float D, float fb, float in, float tail, float chew) const
    {
        const float a = 1 - inside, x0 = 50, st = (SW - 100) / 10.0f, mid = (float) h / 2 + 2; { Path p; p.startNewSubPath (20, mid); p.lineTo (SW - 20.0f, mid); const float dash[] = { 4, 6 }; PathStrokeType (1.5f).createDashedStroke (p, p, dash, 2); g.setColour (violet.withAlpha (a)); g.fillPath (p); }
        for (float d : { -1.0f, 1.0f }) { Path p; for (int i = 0; i <= 40; ++i) { const float q = (float) i / 4, y = mid + d * 78 * std::pow (fb, q); if (i) p.lineTo (x0 + q * st, y); else p.startNewSubPath (x0, y); } g.setColour (frame.withAlpha (0.5f * a)); line (g, p, 1.5f); }
        for (int i = 0; i <= 10; ++i) { const float l = i ? past (i * D) * std::pow (fb, (float) i - 1) * chew : in * (1 - cloth), ht = 4 + unit (l) * 76, wd = jlimit (4.0f, 14.0f, 9 - horn * 5), x = x0 + (float) i * st + md[0] * std::sin (time * 2.1f + (float) i) * 7, y = mid + tail * (float) i * 4; g.setColour ((i == 0 ? cream : i % 2 ? mint : horn < 0 ? blue : lilac).withAlpha (a * (i ? 0.35f + 0.65f * jmin (1.0f, l * 3) : 1.0f))); g.fillRoundedRectangle (x - wd / 2, y - ht - wd / 2, wd, 2 * ht + wd, wd / 2); }
    }
    void clickMain (const MouseEvent& e) override
    {
        dragging = false; if (chip().contains (e.position)) { ed.showBull (proc.bull == 0); return; } if (e.position.y < 36) return; dragging = true; a0 = proc.value ("horns"); b0 = proc.value ("time"); held[0] = proc.apvts.getParameter ("horns"); held[1] = proc.apvts.getParameter ("time"); for (auto* p : held) p->beginChangeGesture(); proc.grab.store (true);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! dragging) return; const float dx = (float) e.getDistanceFromDragStartX(), dy = (float) e.getDistanceFromDragStartY(); float q = unit (a0 + dx / 600); if (std::abs (q - 0.5f) < 0.02f) q = 0.5f; auto set = [this] (RangedAudioParameter* p, float v) { if (! approximatelyEqual (p->getValue(), v)) { p->setValueNotifyingHost (v); proc.dirty = true; } }; set (held[0], q); set (held[1], unit (b0 - dy / 210));
        if (std::abs (dy) > std::abs (dx)) message ("TIME", ed.timeText()); else message ("HORNS", proc.apvts.getParameter ("horns")->getCurrentValueAsText().toUpperCase());
    }
    void mouseUp (const MouseEvent&) override { if (! dragging) return; dragging = false; for (auto* p : held) p->endChangeGesture(); proc.letGo(); }
    DubEditor& ed; DubProcessor& proc; Engine& en; Settings s; int moves = 0; float horn = 0, toss = 0, run = 0, cloth = 0, inside = 1, bend = 0, md[3] {}, beat = 0, time = 0, a0 = 0, b0 = 0; double lastMs = Time::getMillisecondCounterHiRes(); bool dragging = false; RangedAudioParameter* held[2] {};
};

// Pegel des Echos neben dem Display, die Spitze bleibt kurz stehen
struct DubEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (Engine& e) : en (e) { setTooltip ("How loud the echo is, left and right."); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, 34, 244); for (int k = 0; k < 2; ++k) { const float x = k ? 22.0f : 6.0f; const int q = roundToInt (level[k] * 25), top = roundToInt (peak[k]) - 1; for (int i = 0; i < 25; ++i) { g.setColour ((i > 21 ? pink : i > 16 ? yellow : mint).withAlpha (i < q || i == top ? 1.0f : 0.16f)); g.fillRect (x, 212 - (float) i * 8, 12.0f, 5.5f); } text (g, k ? "R" : "L", x + 6, 238, pale, 16, 1); }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < 247; y += 3) g.fillRect (3, y, 34, 1);
    }
    void tick() { for (int k = 0; k < 2; ++k) { level[k] = unit (std::pow ((k ? en.wetR : en.wetL).load(), 0.6f)); peak[k] = jmax (level[k] * 25, peak[k] - 0.3f); } repaint(); }
    Engine& en; float level[2] {}, peak[2] {};
};
struct DubEditor::Lever : Component, SettableTooltipClient
{
    Lever (DubEditor& e, int m) : ed (e), move (m) { setTitle (moveNames[m]); setTooltip (moveTips[m]); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { ed.press (move); } void mouseUp (const MouseEvent&) override { ed.release (move); } DubEditor& ed; int move;
};
// Drei Reihen zum Anklicken und Durchmalen
struct DubEditor::Grid : Component, TooltipClient
{
    explicit Grid (DubEditor& e) : ed (e) { setTitle ("STEPS"); setMouseCursor (MouseCursor::PointingHandCursor); }
    static int column (float x) { return jlimit (0, kSteps - 1, (int) std::floor ((x + 1.5f) / gridP)); }
    String getTooltip() override { const int r = jlimit (0, 2, getMouseXYRelative().y / 44); return String (moveNames[r]) + ": click or paint steps. A lit step flips the switch in time, while your song plays."; }
    void mouseDown (const MouseEvent& e) override { row = jlimit (0, 2, e.y / 44); last = column (e.position.x); on = ! (ed.proc.pattern (row) >> last & 1); put (last); if (on && ed.proc.value ("seq") < 0.5f) ed.proc.setParam ("seq", 1); ed.say (moveNames[row], "STEP " + String (last + 1)); }
    void mouseDrag (const MouseEvent& e) override { const int c = column (e.position.x); if (c == last) return; for (int i = jmin (c, last); i <= jmax (c, last); ++i) put (i); last = c; ed.say (moveNames[row], "STEP " + String (c + 1)); }
    void put (int i) { const int b = ed.proc.pattern (row); ed.proc.setPattern (row, on ? b | 1 << i : b & ~(1 << i)); ed.proc.dirty = true; }
    DubEditor& ed; int row = 0, last = 0; bool on = true;
};

//==============================================================================
DubEditor::DubEditor (DubProcessor& p) : CowEditor (p, 925, "DUB-BULL", "CHARGE AND REPEAT", { picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize), picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize), picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize), picture (BinaryData::an_jpg, BinaryData::an_jpgSize) })
{
    if (proc.bull < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.bull = a.getUserSettings()->getIntValue ("bull", 1) ? 1 : 0; }
    setScreen (std::make_unique<Stage> (*this), 130); digits = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); meter = std::make_unique<Meter> (proc.engine); place (*meter, { 880, 130, 40, 250 });
    auto knob = [this] (int k, const char* label, const char* map, float x, float y, float r, float labelY, float font, const char* tip) { const String id = DubProcessor::knobId (k), l = label; addKnob ({ [l] { return l; }, [id] { return id; }, x, y, r, labelY, font, map, tip }); };
    knob (Swing, "TIME", "TIME", 118, 528, 65, 616, 27, "Grab it and swing: the echo pitches up and down like tape. Let go and it springs onto the next note value."); specs.back().snap = 12; specs.back().travel = 230; specs.back().grab = [this] (bool on) { if (on) proc.grab.store (true); else proc.letGo(); };
    knob (Horns, "HORNS", "HORNS", 363, 528, 65, 616, 27, "The echo itself. Middle is off. Left gets dark and heavy, right thin and hissy. The further, the longer it lasts."); specs.back().travel = 250; specs.back().detent = 0.02f;
    knob (Dirt, "DIRT", "DIRT", 230, 470, 22, 507, 22, "Every repeat comes back dirtier. 0 is clean.");
    knob (Moo, "MOO", "MOO", 606, 445, 27, 491, 22, "Sends the echoes through a cow throat. The mouth opens once per echo. 0 is off."); knob (Chew, "CHEW", "CHEW", 738, 445, 27, 491, 22, "Chews the echoes in triplets, so they stutter. 0 is off."); knob (Tail, "TAIL", "TAIL", 870, 445, 27, 491, 22, "Swishes the echoes left and right, one swing every two beats. 0 is off.");
    knob (Drunk, "DRUNK", "DRUNK", 606, 580, 27, 626, 22, "Echoes stagger behind the beat and wobble in pitch. 0 is sober."); knob (Stoned, "STONED", "STONED", 738, 580, 27, 626, 22, "Echoes get dull, late and slowly sink in pitch. 0 is off."); knob (Spaced, "SPACED OUT", "SPACED OUT", 870, 580, 27, 626, 20, "Echoes jump sides and smear into a cloud. 0 is off.");
    for (int m = 0; m < kMoves; ++m) { auto* l = levers.add (new Lever (*this, m)); place (*l, { 50, (int) rowY[m] - 22, 148, 44 }); } grid = std::make_unique<Grid> (*this); place (*grid, { (int) gridX, 714, (int) gridP * kSteps, 132 });
    auto at = [] (float x, float y, float wd, float ht) { return Rectangle<float> (wd, ht).withCentre ({ x, y }).toNearestInt(); };
    addPress (at (230, 572, 60, 56), "FREE", [this] { toggle ("free", "FREE"); if (proc.value ("free") < 0.5f) proc.letGo(); }, "TIME stays exactly where you let go, out of sync. Off: it springs back to the beat."); addPress (at (340, 694, 76, 28), "SEQ", [this] { toggle ("seq", "SEQ"); proc.dirty = true; }, "Runs the steps while your song plays. Lit steps flip the switches for you.");
    for (int i = 0; i < 3; ++i) addPress (at (462.0f + 32 * (float) i, 694, 30, 28), "BARS " + String (1 << i), [this, i] { proc.setParam ("bars", (float) i); proc.dirty = true; say ("BARS", String (1 << i)); }, i == 0 ? "16 steps last one bar." : i == 1 ? "16 steps last two bars." : "16 steps last four bars."); addPress (at (630, 694, 88, 28), "CLEAR", [this] { for (int m = 0; m < kMoves; ++m) proc.setPattern (m, 0); proc.dirty = true; say ("STEPS", "EMPTY"); }, "Empties all three rows.");
    addPress (at (775, 757, 66, 66), "RANDOM", [this] { proc.randomise(); flash = 7; screen->browser = false; }, "Rolls a new bull, steps included."); addPress (at (887, 757, 66, 66), "ON", [this] { toggle ("on", "DUB-BULL"); }, "Effect on or off.");
    finish(); attachLamp (updates, "dub-bull");
}
DubEditor::~DubEditor() { proc.grab.store (false); }
void DubEditor::showBull (bool on) { proc.bull = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("bull", proc.bull); a.saveIfNeeded(); say ("BULL", on ? "IS BACK" : "OUT TO GRAZE"); }
void DubEditor::toggle (const String& id, const String& name) { const bool now = proc.value (id) < 0.5f; proc.setParam (id, now ? 1.0f : 0.0f); say (name, now ? "ON" : "OFF"); }
void DubEditor::press (int m) { const String id = DubProcessor::moveId (m); const bool now = proc.value (id) < 0.5f; pressedAt[(size_t) m] = now ? Time::getMillisecondCounter() : 0; proc.setParam (id, now ? 1.0f : 0.0f); say (moveNames[m], now ? "ON" : "OFF"); }
void DubEditor::release (int m) { auto& t = pressedAt[(size_t) m]; if (t != 0 && Time::getMillisecondCounter() - t > 300) { proc.setParam (DubProcessor::moveId (m), 0); say (moveNames[m], "OFF"); } t = 0; }
String DubEditor::timeText() const { const auto s = proc.settings(); const String ms = String (roundToInt (secondsOf (s, proc.tempo()) * 1000)) + " MS"; return (s.free || s.grab ? "~" : "") + String (kNotes[noteIndex (s)].name) + "  " + ms; }
String DubEditor::knobText (int i) const { const String id = specs[(size_t) i].id(); if (id == "time") return timeText(); if (id == "horns") return proc.apvts.getParameter (id)->getCurrentValueAsText().toUpperCase(); const float v = proc.value (id); return v < 0.01f ? String ("OFF") : String (roundToInt (v * 100)) + "%"; }
int DubEditor::lights() const
{
    const auto s = proc.settings(); int64 k = roundToInt (horns (s) * 7); auto add = [&k] (int v) { k = k * 1000003 + v; }; add (noteIndex (s)); add (s.bars); for (int m = 0; m < kMoves; ++m) { add (s.steps[(size_t) m]); add (s.move[(size_t) m]); } add (s.seq * 4 + s.free * 2 + s.on); return (int) ((k ^ (k >> 32)) & 0x3fffffff);
}
void DubEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "ECHO", 34, 409 }, { "FARM", 490, 409 }, { "MOOD", 490, 544 }, { "MOVES", 34, 679 }, { "LUCK", 726, 679 }, { "OUT", 846, 679 } }) tag (g, t.text, t.x, t.y); const auto s = proc.settings();
    for (int i = 0; i < 13; ++i) { const float a = ((float) i / 6 - 1) * 2.36f; const Point<float> c (118 + 77 * std::sin (a), 528 - 77 * std::cos (a)); g.setColour (Colours::white.withAlpha (0.6f)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c.translated (0, 1))); if (i == noteIndex (s)) { g.setColour (Colour (0x55ff3219)); g.fillEllipse (Rectangle<float> (15, 15).withCentre (c)); g.setColour (Colour (0xffe02a14)); } else g.setColour (Colour (0xff3a383d)); g.fillEllipse (Rectangle<float> (7, 7).withCentre (c)); }
    struct Side { const char* t; float x; }; for (auto& t : { Side { "SHORT", 54 }, { "LONG", 180 }, { "DARK", 298 }, { "THIN", 427 } }) handText (g, t.t, t.x, 618, 17, 1, ink, 0.45f);
    struct Sub { const char* t; float x, y; }; for (auto& t : { Sub { "VOWEL", 606, 514 }, { "CHOP", 738, 514 }, { "PAN", 870, 514 }, { "WOBBLE", 606, 649 }, { "SAG", 738, 649 }, { "SMEAR", 870, 649 } }) handText (g, t.t, t.x, t.y, 15, 1, ink, 0.4f);
    const float a = (float) horns (s) * 7, level = s.on ? (float) glow / 12 : 0; for (int i = -7; i <= 7; ++i) { const bool on = i == 0 ? s.on && horns (s) == 0 : (i > 0) == (a > 0) && std::abs ((float) i) <= std::abs (a) + 0.4f; if (on) light (g, Rectangle<float> (18, 18).withCentre (lamp (i)), i == 0 ? 0.9f : level, true, 8); }
    auto mini = [&] (float x, float y, bool on) { if (on) light (g, Rectangle<float> (25, 25).withCentre ({ x, y }), 1, true, 5); }; mini (230, 560, s.free); mini (362, 694, s.seq); for (int i = 0; i < 3; ++i) mini (462 + 32 * (float) i, 694, s.bars == 1 << i); if (digits) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (448, 682, 92, 24); digits->draw (g, 1.0f); }   // Ziffern noch einmal ueber das Licht
    handText (g, "FREE", 230, 588, 22, 1, ink); handText (g, "SEQ", 342, 694, 22, 2, ink); handText (g, "BARS", 442, 694, 22, 2, ink); handText (g, "CLEAR", 640, 694, 22, 2, ink);
    for (int m = 0; m < kMoves; ++m)
    {
        if (s.move[(size_t) m]) light (g, Rectangle<float> (40, 44).withCentre ({ 74, rowY[m] }), 1, false, 0); handText (g, moveNames[m], 100, rowY[m], 21, 0, movesShown >> m & 1 ? Colour (0xffc4160a) : ink);
        for (int i = 0; i < kSteps; ++i) { const auto r = pad (m, i); const bool on = s.steps[(size_t) m] >> i & 1, here = i == stepShown; if (on) { Path c; c.addRoundedRectangle (r.reduced (0.5f), 4); if (here) { g.setColour (Colour (0x66ff3c1e)); g.fillRoundedRectangle (r.expanded (4), 7); } Graphics::ScopedSaveState save (g); g.reduceClipRegion (c); g.setOpacity (s.seq ? 1.0f : 0.55f); g.drawImage (pics.lit, Rectangle<float> (0, 0, (float) W, (float) H)); } if (here) { g.setColour (Colours::white.withAlpha (on ? 0.95f : 0.8f)); g.drawRoundedRectangle (r.reduced (1.5f), 4, 2.2f); } }
    }
    if (flash > 0) light (g, Rectangle<float> (50, 50).withCentre ({ 775, 757 }), 1, true, 9); if (s.on) light (g, Rectangle<float> (50, 50).withCentre ({ 887, 757 }), 1, true, 9); handText (g, "RANDOM", 775, 811, 22, 1, ink); handText (g, "ON", 887, 811, 22, 1, ink);
}
void DubEditor::tickPanel()
{
    meter->tick(); auto& e = proc.engine; const int now = roundToInt (12 * unit (0.35f + (e.wetL.load() + e.wetR.load()) * 1.2f)), st = e.step.load(), mv = e.moves.load(); if (now != glow) { glow = now; redraw ({ 254, 418, 218, 196 }); } if (st != stepShown || mv != movesShown) { stepShown = st; movesShown = mv; redraw ({ 96, 712, 612, 136 }); }
}
