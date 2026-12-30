#include "Editor.h"
using namespace cowui;
using namespace moo;
using MP = MooProcessor;

namespace
{
constexpr float pi = MathConstants<float>::pi, tau = 2 * pi;
const Colour lilac (0xffa79ce0), hoof (0xffffb35c), night1 (0xff231b52), night2 (0xff3b2f78), night3 (0xff1d1645), hide0 (0xff1a1338);
struct Slot { const char* label; float x; int cap; float font; const char* tip; };
const Slot slots[kFaders + kSources] = {
    { "TUNE", 66, 0, 19, "The whole synth higher or lower, one octave each way" }, { "RATIO", 139, 0, 19, "Pitch of the second oscillator. Whole numbers sound clean, 1.41 and 2.76 sound like metal. You hear it once TWIST is up" }, { "TWIST", 212, 0, 19, "The second oscillator bends the first one. Down well behaved, up totally broken" },
    { "FOLD", 303, 1, 19, "Folds the wave over and over. Down a soft sine, up a thick stack of overtones" }, { "SKEW", 376, 1, 19, "Folds one side more than the other. The middle is hollow, the ends are fuller" }, { "ATTACK", 467, 2, 17, "Down: hits at once. Up: swells in slowly" }, { "DECAY", 540, 2, 19, "How long a note rings. All the way down is a dry plop" },
    { "TONE", 613, 2, 19, "How bright a note starts. Down dark and soft, up wide open. Tames heavy folding" }, { "WOOD", 686, 2, 19, "Up: the tone gets darker as it fades, like tapping wood. Down: it only gets quieter" }, { "SPEED", 777, 3, 19, "How fast LOOP repeats and the sequencer runs. SYNC locks it to the song" },
    { "LOOP", 952, 3, 19, "How slow the green cables are. They fall from high to low, again and again. Three quarters up is as fast as SPEED, all the way down 64 times slower" }, { "CHAOS", 1025, 4, 19, "How slow the pink cables are. Up a new surprise with every note, down they drift for many seconds" }, { "KEYS", 1098, 5, 19, "How slow the violet cables are. They follow the note: low keys pull down, high keys push up. Up at once, down they glide after it" }, { "PRESSURE", 1171, 6, 15, "How slow the orange cables are. They follow how high you touch the key plates, velocity, aftertouch and mod wheel. Down they swell and fade for many seconds" } };
const Colour wireLit[kSources] = { Colour (0xff35c46f), Colour (0xffff5fa2), Colour (0xffa77bff), Colour (0xffff8d33) }, wireDark[kSources] = { Colour (0xff12602f), Colour (0xff8d1c4f), Colour (0xff46228f), Colour (0xff8a3d06) };
constexpr float JY = 670, Y0 = 467, YL = 132; float y0 (int i) { return i < kFaders ? Y0 : 515.0f; } float yl (int i) { return i < kFaders ? YL : 84.0f; } float yOf (int i, float v) { return y0 (i) + (1 - v) * yl (i); }   // PATCH ist kuerzer, darueber sitzen die Potis
constexpr float EX = 915, EY = 140, RX = 148, RY = 82, WX = 172, WY = 98;   // Ring im Display, aussen herum das Variationsrad
float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
float mix (float a, float b, float q) { return a + (b - a) * q; }
float hash (int a, int b, int c) { auto h = (uint32) (a + 11) * 374761393u ^ (uint32) (b + 7) * 668265263u ^ (uint32) (c + 3) * 2246822519u; h = (h ^ (h >> 15)) * 2246822519u; h = (h ^ (h >> 13)) * 3266489917u; return (float) ((h ^ (h >> 16)) / 4294967296.0); }
PathStrokeType pen (float w) { return PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded); }
Rectangle<float> dot (float x, float y, float r) { return { x - r, y - r, 2 * r, 2 * r }; }
Path oval (float x, float y, float rx, float ry, float rot = 0) { Path p; p.addEllipse (-rx, -ry, 2 * rx, 2 * ry); p.applyTransform (AffineTransform::rotation (rot).translated (x, y)); return p; }
Path box (float x, float y, float w, float h, float r) { Path p; p.addRoundedRectangle (x, y, w, h, jmin (r, w / 2, h / 2)); return p; }
}

//==============================================================================
// Links die Kuh, deren Flecken sich mit dem Klang falten, rechts die Welle oder der Ring
struct MooEditor::Stage : Screen, SettableTooltipClient, copycow::ArrowTarget
{
    using P = Point<float>;
    Stage (MooEditor& e) : Screen (e.proc, 250), ed (e), proc (e.proc), fur (Image::ARGB, 440, 176, true) { lastMs = Time::getMillisecondCounterHiRes(); refresh(); }
    static Rectangle<float> cowChip() { return { 4, 200, 54, 48 }; } static Rectangle<float> seqKey() { return { 562, 5, 146, 26 }; } Rectangle<float> cowArea() const { return seq ? Rectangle<float> (64, 44, 486, 200) : Rectangle<float> (72, 40, 560, 208); }
    static Rectangle<float> midiChip() { return { 704, 40, 70, 40 }; } static Rectangle<float> scaleChip() { return { 704, 200, 66, 48 }; } static Rectangle<float> wheelChip() { return { 1002, 224, 84, 24 }; }
    // UNDO und REDO fest ganz rechts oben, gespiegelt zu den Presets, jeder im eigenen Kaestchen (Regeln vom 30.12.2026)
    static Rectangle<float> undoChip (int i) { return { 1070 + 40 * (float) i, 6, 36, 24 }; } int undoAt (P p) const { for (int i = 0; i < 2; ++i) if (! browser && undoChip (i).expanded (2, 5).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? lilac : night2) : night2.withAlpha (.45f)); g.fillRoundedRectangle (r, 4); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre()); Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    // Der Sequencer hat oben eine eigene grosse Taste, genau ueber der Stelle, an der er aufgeht
    void paintSeqKey (Graphics& g, bool over) const
    {
        const auto r = seqKey(); const auto ink = seq ? dark : over ? Colours::white : hoof; g.setColour (seq ? hoof : hoof.withAlpha (over ? .35f : .14f)); g.fillRoundedRectangle (r, 5); if (! seq) { g.setColour (hoof); g.drawRoundedRectangle (r.reduced (1), 5, 2); }
        const P c (r.getX() + 17, r.getCentreY()); g.setColour (ink); g.drawEllipse (dot (c.x, c.y, 7), 1.6f); for (int i = 0; i < 5; ++i) { const float a = ((float) i / 5 + (seq ? time * .12f : 0)) * tau - pi / 2; g.fillEllipse (dot (c.x + 7 * std::cos (a), c.y + 7 * std::sin (a), i ? 2.0f : 3.0f)); } text (g, "SEQUENCER", r.getX() + 34, 25, ink, 24);
    } static Rectangle<float> wayTile (int i) { return { 64 + 122 * (float) (i % 4), 42 + 101 * (float) (i / 4), 118, 97 }; }
    // Regler am Ring. Reihenfolge wie die Ziele in MILK-SHAKE nur ueber goal()
    enum Row { RSteps, RStart, RPitch, RStray, RWay, kRows }; static constexpr float rowX = 566, rowW = 124; static Rectangle<float> row (int i) { return { rowX - 6, 42 + (float) i * 40, rowW + 12, 38 }; } static int goal (int i) { static const int t[kRows] = { MP::GSteps, MP::GStart, MP::GPitch, MP::GStray, MP::GWay }; return t[i]; }
    static const char* wayName (int i) { static const char* const w[kWays] = { "FORWARD", "BACK", "PING PONG", "DRUNK", "SKIP", "GRAZE", "GROW", "SPIRAL" }; return w[i]; }
    static const char* rowName (int i) { static const char* const n[kRows] = { "STEPS", "START", "PITCH", "STRAY", "WAY" }; return n[i]; }
    float rowValue (int i) const { return i == RSteps ? (float) (ring.n - 3) / 13 : i == RWay ? (float) proc.way() / (kWays - 1) : proc.raw (i == RStart ? (int) MP::KStart : i == RPitch ? (int) MP::KPitch : (int) MP::KStray); }
    String rowText (int i) const { return i == RSteps ? String (ring.n) : i == RWay ? String (wayName (proc.way())) : i == RStart ? String (proc.startStep() % jmax (1, ring.n) + 1) : i == RPitch ? (proc.degree (rowValue (i), ring.scale) > 0 ? "+" : "") + String (proc.degree (rowValue (i), ring.scale)) : rowValue (i) < .01f ? String ("OFF") : String (roundToInt (rowValue (i) * 100)) + "%"; }
    void setRow (int i, float v) { v = jlimit (0.0f, 1.0f, v); if (i == RWay) v = std::round (v * (kWays - 1)) / (kWays - 1); if (i == RSteps) { const int n = 3 + roundToInt (v * 13); if (n != ring.n) proc.edit ([n] (Ring& r) { r.n = n; }); } else { auto* q = proc.apvts.getParameter (i == RWay ? "way" : MP::knobId (i == RStart ? (int) MP::KStart : i == RPitch ? (int) MP::KPitch : (int) MP::KStray)); if (! approximatelyEqual (v, q->getValue())) { q->beginChangeGesture(); q->setValueNotifyingHost (v); q->endChangeGesture(); proc.dirty = true; } } ring = proc.ring(); message (rowName (i), i == RStart ? proc.tell (MP::KStart) : i == RPitch ? proc.tell (MP::KPitch) : rowText (i)); }
    void mouseDoubleClick (const MouseEvent& e) override { if (browser || ! seq) return; for (int i = 0; i < RWay; ++i) if (row (i).contains (e.position)) setRow (i, i == RSteps ? 1.0f : i == RPitch ? .5f : 0.0f); }
    // --- Variationsrad ---
    static float wreath (P p) { return std::hypot ((p.x - EX) / WX, (p.y - EY) / WY); } static bool inWheel (P p) { return ! inRing (p) && wreath (p) < 1.1f; } static P bead (int i) { const float a = (float) i / (kVariations + 1) * tau - pi / 2; return { EX + std::cos (a) * WX, EY + std::sin (a) * WY }; }
    int wheelNow() const { return proc.variation (proc.raw (MP::KWheel)); }
    void setWheel (int v)
    {
        v = (v + kVariations + 1) % (kVariations + 1); const bool wake = v > 0 && proc.raw (MP::KStray) < .01f; if (wake) proc.setKnob (MP::KStray, .4f);   // ohne STRAY haette das Rad nichts zu tun
        if (v != wheelNow()) { proc.setKnob (MP::KWheel, (float) v / kVariations); proc.dirty = true; } message (wake ? "WHEEL " + proc.tell (MP::KWheel) : String ("WHEEL"), wake ? String ("STRAY 40%") : proc.tell (MP::KWheel));
    }
    void turnTo (P p) { const float a = std::atan2 ((p.y - EY) / WY, (p.x - EX) / WX) + pi / 2; setWheel (roundToInt ((a / tau + 1) * (kVariations + 1)) % (kVariations + 1)); }
    void mouseWheelMove (const MouseEvent& e, const MouseWheelDetails& d) override { if (browser || ! seq || ! (inRing (e.position) || inWheel (e.position))) { Screen::mouseWheelMove (e, d); return; } const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < .02f || now - turnedAt < 110) return; turnedAt = now; setWheel (wheelNow() + (d.deltaY > 0 ? 1 : -1)); }
    void paintWheel (Graphics& g) const
    {
        const bool live = proc.raw (MP::KStray) + proc.liveOffset (MP::GStray) > .01f; const int v = wheelNow(), m = proc.alive() ? proc.variation (proc.raw (MP::KWheel) + proc.liveOffset (MP::GWheel)) : v; g.setColour (night1); g.drawEllipse (EX - WX, EY - WY, 2 * WX, 2 * WY, 13); g.setColour (night2); g.drawEllipse (EX - WX, EY - WY, 2 * WX, 2 * WY, 1);
        for (int i = 0; i <= kVariations; ++i) { const auto c = bead (i); g.setColour (i == 0 ? (live ? teal : lilac) : live ? violet : night2.brighter (.25f)); g.fillEllipse (dot (c.x, c.y, i ? 3.2f : 4.2f)); } if (m != v) { const auto c = bead (m); g.setColour (teal); g.fillEllipse (dot (c.x, c.y, 5.5f)); }
        const auto c = bead (v); g.setColour (dark); g.fillEllipse (dot (c.x, c.y, 10)); g.setColour (live && v ? yellow : cream); g.fillEllipse (dot (c.x, c.y, 7.5f)); g.setColour (dark); g.fillEllipse (dot (c.x, c.y, 2.6f)); const String n = m ? String (m) : String ("FREE"); text (g, n, 1080, 241, mint, 20, 2); text (g, "WHEEL", 1074 - widthOf (pixel (20), n), 241, lilac, 18, 2);
    }
    // --- WAY: alle Wege nebeneinander, jeder als kleine Linie ueber zwei Runden ---
    void paintWays (Graphics& g) const
    {
        g.setColour (dark); g.fillRect (60.0f, 38.0f, 492.0f, 209.0f);
        for (int w = 0; w < kWays; ++w)
        {
            const auto r = wayTile (w).reduced (2); const bool on = w == proc.way(), over = r.contains (getMouseXYRelative().toFloat()); g.setColour (on ? purple : over ? night2 : night1); g.fillRoundedRectangle (r, 6); if (on) { g.setColour (mint); g.drawRoundedRectangle (r, 6, 2); } text (g, wayName (w), r.getX() + 8, r.getY() + 17, on ? cream : mint, 20);
            const int n = 8, all = w == Graze ? 32 : 16; Path p; std::vector<P> dots; for (int t = 0; t < all; ++t) { const int s = Walk::order (w, n, t / n, t % n); const P q (r.getX() + 10 + (float) t / (float) (all - 1) * (r.getWidth() - 20), r.getBottom() - 11 - (float) s / (float) (n - 1) * 50); const bool sounds = w != Grow || t % n <= 2 + 4 * (t / n); if (sounds) dots.push_back (q); if (w == Grow) continue; if (t) p.lineTo (q); else p.startNewSubPath (q); }
            g.setColour (violet.withAlpha (.8f)); g.strokePath (p, pen (1.5f)); g.setColour (on ? yellow : cream); for (auto& q : dots) g.fillEllipse (dot (q.x, q.y, w == Graze ? 1.8f : 2.6f));
        }
    }
    // --- SCALE: alle Tonleitern, die Punkte sind ihre Toene von C bis H ---
    static Rectangle<float> scaleTile (int i) { return { 64 + 122 * (float) (i % 4), 42 + 50.5f * (float) (i / 4), 118, 47 }; }
    void paintScales (Graphics& g) const
    {
        g.setColour (dark); g.fillRect (60.0f, 38.0f, 492.0f, 209.0f); const auto m = getMouseXYRelative().toFloat();
        for (int i = 0; i < kScales; ++i) { const auto r = scaleTile (i).reduced (2); const bool on = i == ring.scale; g.setColour (on ? purple : r.contains (m) ? night2 : night1); g.fillRoundedRectangle (r, 5); if (on) { g.setColour (mint); g.drawRoundedRectangle (r, 5, 2); } text (g, kScale[i].name, r.getX() + 8, r.getY() + 18, on ? cream : mint, 20); for (int t = 0, k = 0; t < 12; ++t) { const bool in = k < kScale[i].n && kScale[i].t[k] == t; k += in; g.setColour (in ? (on ? yellow : cream) : night3.brighter (.15f)); g.fillEllipse (dot (r.getX() + 11 + (float) t * 8.3f, r.getBottom() - 11, in ? 3.0f : 2.2f)); } }
    }
    void paintRows (Graphics& g) const
    {
        for (int i = 0; i < kRows; ++i)
        {
            const float y = row (i).getY(), v = rowValue (i), live = jlimit (0.0f, 1.0f, v + proc.liveOffset (goal (i))); const bool on = mode == 4 && grabbed == i, red = arrowOn && picked == i; text (g, rowName (i), rowX, y + 15, red ? Colour (copycow::ArrowKeys::core) : on ? cream : lilac, 18); text (g, rowText (i), rowX + rowW, y + 15, on ? cream : mint, 20, 2);
            const Rectangle<float> bar (rowX, y + 22, rowW, 7); auto at = [&bar] (float x) { return bar.getX() + 3.5f + x * (bar.getWidth() - 7); }; g.setColour (night2); g.fillRoundedRectangle (bar, 3.5f); const float zero = i == RPitch ? .5f : 0; g.setColour (violet); g.fillRoundedRectangle (jmin (at (zero), at (v)) - 2, bar.getY(), std::abs (at (v) - at (zero)) + 4, 7, 3.5f);
            if (proc.alive() && std::abs (live - v) > .004f) { g.setColour (teal.withAlpha (.35f)); g.fillRoundedRectangle (jmin (at (v), at (live)), bar.getY() + 1, std::abs (at (v) - at (live)), 5, 2.5f); g.setColour (teal); g.fillEllipse (dot (at (live), bar.getCentreY(), 4.5f)); } if (red) { Path l; l.addRoundedRectangle (at (v) - 2.5f, bar.getY() - 3, 5, 13, 2.5f); copycow::ArrowKeys::glow (g, l, 5); } else { g.setColour (cream); g.fillRoundedRectangle (at (v) - 2.5f, bar.getY() - 3, 5, 13, 2.5f); }
        }
    }
    static bool inRing (P p) { return std::pow ((p.x - EX) / (RX + 10), 2) + std::pow ((p.y - EY) / (RY + 7), 2) < 1; }

    void refresh()
    {
        for (int k = 0; k < kFaders; ++k) val[k] = proc.alive() ? proc.live[(size_t) k].load() : proc.raw (k); drunk = proc.raw (MP::KDrunk); stoned = proc.raw (MP::KStoned); spaced = proc.raw (MP::KSpaced); seq = proc.on ("seq"); if (! seq) ways = scales = false; ring = proc.ring(); if (! proc.ringing.load()) across = ring.n; else if (mode != 2) across = jmax (ring.n, proc.stepsNow());
        Sound s; for (int k = 0; k < kFaders; ++k) s.v[(size_t) k] = val[k]; s.stoned = stoned; length = (float) s.length(); const float e = env; vd = (float) s.drive() * (.62f + .5f * e); vi = (float) s.index() * (.45f + .7f * e); vr = (float) s.ratio(); vs = (val[Skew] * 2 - 1) * 1.2f;
    }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, .1, (ms - lastMs) / 1000); lastMs = ms; time += dt * (1 - stoned * .5f); since += dt; env *= std::exp (-dt / (length * .42f));
        { int a, b, c, d; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int i = from; i < from + n; ++i) { const auto& x = proc.shows[(size_t) i]; if (x.step >= 0) { current = x.step; wander = x.echo; wanderS = x.s; continue; } env = jmax (env, x.v); since = 0; if (! x.echo) { note = x.s; played = true; if (x.s >= 0 && x.s < 25) lit[x.s] = .14f; } } }; take (a, b); take (c, d); proc.fifo.finishedRead (b + d); }
        for (auto& x : lit) x = jmax (0.0f, x - dt); down = proc.fallen.load(); flip = jlimit (0.0f, 1.0f, flip + (down ? dt : -dt) * 4); if (! proc.ringing.load()) current = -1; const int ch = proc.chewed.load(); if (ch != chewSeen) { chewSeen = ch; if (proc.on ("chew")) message ("CHEW", ch ? "ROUND " + String (ch) : "SPAT IT OUT"); }
        for (int i = 0; i < 2; ++i) { const float l = proc.peak[(size_t) i].exchange (0); level[i] += (l - level[i]) * (l > level[i] ? .8f : .1f); } refresh();
        const auto m = getMouseXYRelative().toFloat(); setTooltip (browser ? String() : tipAt (m)); setMouseCursor (browser ? MouseCursor::PointingHandCursor : seq && midiChip().contains (m) ? MouseCursor::DraggingHandCursor : seq && inRing (m) ? MouseCursor::CrosshairCursor : cowArea().contains (m) && ! down ? MouseCursor::UpDownLeftRightResizeCursor : MouseCursor::PointingHandCursor);
    }
    String tipAt (P p) const
    {
        if (p.y < 34 && p.x < nameEnd + 10) return p.x < 32 ? "Previous preset" : p.x < 60 ? "Next preset" : "Opens the preset list. A star means you changed something";
        if (const int k = undoAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a cable, a preset or RANDOM too."; if (seq && ways) for (int i = 0; i < kWays; ++i) if (wayTile (i).contains (p)) { static const char* const t[kWays] = { "Straight on, the way you drew it", "From the last step to the first", "There and back again", "Two steps ahead, one back", "Every second step first, then the ones it left out. Two melodies in one", "Stays on four steps, plays them four times, then moves on to the next four", "Starts with one note and adds one more every round until the whole melody is there", "First, last, second, second to last. From the outside in" }; return t[i]; }
        if (cowChip().contains (p)) return "Cow on or off. Off shows the bare waveform. The sound stays the same"; if (seqKey().contains (p)) return seq ? "Sequencer off. Your melody stays where it is" : "Opens the ring sequencer. It runs with the song, keys transpose it while it plays";
        if (seq) { if (midiChip().contains (p)) return "Drag 4 bars of the sequence into your project as MIDI"; { static const char* const t[kRows] = { "How many steps the ring has, 3 to 16. Odd numbers drift against the beat", "Where the ring begins. Same melody, shifted against the beat", "Moves the whole melody up or down, always inside the scale", "Lets notes run away: neighbours in the scale, gaps and double hits. Every fourth round the herd is back as you drew it", "Which way it walks: forward, back, there and back, and five more. Click to see them all, or drag" }; for (int i = 0; i < kRows; ++i) if (row (i).contains (p)) return String (t[i]) + (i == RWay ? "" : ". Drag it, double-click resets"); } if (wheelChip().contains (p) || (inWheel (p) && ! scaleChip().contains (p))) return "Variation wheel. FREE: STRAY changes every round. 1 to 16: each one is a fixed variation that always comes back the same, and some notes jump whole octaves. STRAY sets how many"; if (scaleChip().contains (p)) return "Scale for the sequence. Click to see them all"; if (inRing (p)) return "Drag a dot out for a higher note, in for a lower one. Click a dot to mute it. Draw around the ring to paint a melody"; }
        if (cowArea().contains (p)) return down ? "Click her and the sound is fine again" : "Drag it: sideways twists, up folds. Fling her and the sound wobbles. Too hard and she falls over"; return {};
    }

    //==========================================================================
    P spot (int i, int s) const { const float a = (float) i / (float) across * tau - pi / 2, q = .3f + .7f * (float) s / kTop; return { EX + std::cos (a) * RX * q, EY + std::sin (a) * RY * q }; }
    void ringAt (P p, int& i, int& s) const { const float u = (p.x - EX) / RX, w = (p.y - EY) / RY; i = roundToInt (((std::atan2 (w, u) + pi / 2) / tau + 1) * (float) across) % across; s = ring.snap (roundToInt (jlimit (0.0f, 1.0f, (std::hypot (u, w) - .3f) / .7f) * kTop)); }
    void put (int i, int s) { const auto& q = ring.st[(size_t) i]; if (q.on && q.s == s && selected == i) return; const bool other = ! q.on || ring.snap (q.s) != s; selected = i; proc.edit ([=] (Ring& r) { r.st[(size_t) i] = { s, true }; }); ring = proc.ring(); message ("STEP " + String (i + 1), noteName (s + shift())); if (other && ! proc.hosted.load()) proc.hear (s, .8f); }
    int shift() const { return proc.transposed(); }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; mode = 0; from = p; moved = false; ring = proc.ring();
        picked = -1; if (const int k = undoAt (p); k >= 0) { ed.undo (k == 1); return; } if (ways && ! row (RWay).contains (p)) { for (int i = 0; i < kWays; ++i) if (wayTile (i).contains (p)) { if (i == proc.way()) ways = false; else { setRow (RWay, (float) i / (kWays - 1)); message ("WAY", wayName (i)); } return; } ways = false; if (cowArea().contains (p)) return; }
        if (scales && ! scaleChip().contains (p)) { for (int i = 0; i < kScales; ++i) if (scaleTile (i).contains (p)) { if (i == ring.scale) scales = false; else { proc.edit ([i] (Ring& r) { r.scale = i; }); ring = proc.ring(); message ("SCALE", kScale[i].name); } return; } scales = false; if (cowArea().contains (p)) return; }
        if (cowChip().contains (p)) { ed.showCow (! proc.cow); return; }
        if (seqKey().contains (p)) { const bool on = ! proc.on ("seq"); proc.resetShift(); proc.setParam ("loop", 0); proc.setParam ("chew", 0); proc.setParam ("seq", on ? 1.0f : 0.0f); selected = -1; if (on) proc.taste(); message ("SEQ", ! on ? "OFF" : proc.hosted.load() ? "CLICK OR DRAG A DOT" : "RUNS WITH THE SONG"); return; }
        if (seq)
        {
            if (midiChip().contains (p)) { mode = 3; return; } for (int i = 0; i < kRows; ++i) if (row (i).contains (p)) { picked = i; mode = 4; grabbed = i; tw0 = rowValue (i); return; }
            if (scaleChip().contains (p)) { scales = ! scales; ways = false; return; }
            if (wheelChip().contains (p)) { picked = kRows; setWheel (wheelNow() + 1); return; } if (inWheel (p)) { picked = kRows; mode = 5; turnTo (p); return; }
            if (inRing (p)) { mode = 2; grabbed = -1; float best = 15; for (int i = 0; i < ring.n; ++i) { const float q = spot (i, ring.snap (ring.st[(size_t) i].s)).getDistanceFrom (p); if (q < best) { best = q; grabbed = i; } } if (grabbed < 0) { int i, s; ringAt (p, i, s); put (i, s); } return; }
        }
        if (cowArea().contains (p))
        {
            if (down) { proc.stand(); message ("COW", "BACK ON HER FEET"); return; } mode = 1; tw0 = proc.raw (Twist); fo0 = proc.raw (Fold); vx = 0; lastX = p.x; moveMs = Time::getMillisecondCounterHiRes(); hearMs = moveMs; if (idle()) proc.hear (proc.lastNote(), .9f);
            for (int k : { (int) Twist, (int) Fold }) proc.apvts.getParameter (MP::knobId (k))->beginChangeGesture();
        }
    }
    bool idle() const { return ! proc.hosted.load() && ! proc.looping.load(); }
    void mouseDrag (const MouseEvent& e) override
    {
        const auto p = e.position; if (p.getDistanceFrom (from) > 5) moved = true;
        if (mode == 1)
        {
            const double t = Time::getMillisecondCounterHiRes(); if (t > moveMs) { vx = vx * .4f + (p.x - lastX) / (float) (t - moveMs) * 600; lastX = p.x; moveMs = t; } if (! moved) return;
            set (Twist, tw0 + (p.x - from.x) / 560 * 1.3f); set (Fold, fo0 + (from.y - p.y) / 206 * 1.3f); message ("TWIST " + proc.tell (Twist), "FOLD " + proc.tell (Fold)); if (idle() && t - hearMs > 260) { hearMs = t; proc.hear (proc.lastNote(), .6f); }
        }
        else if (mode == 5) turnTo (p); else if (mode == 4 && (grabbed != RWay || moved)) setRow (grabbed, tw0 + (p.x - from.x + from.y - p.y) / (e.mods.isShiftDown() ? 600.0f : rowW));
        else if (mode == 2 && moved) { int i, s; ringAt (p, i, s); put (grabbed < 0 ? i : grabbed, s); }
        else if (mode == 3 && moved) { mode = 0; const auto f = proc.writeMidi(); if (f.existsAsFile()) { message ("MIDI", "4 BARS"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message ("MIDI", "COULD NOT WRITE THE FILE"); }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (mode == 1)
        {
            if (Time::getMillisecondCounterHiRes() - moveMs < 160) { proc.fling (vx / 260); if (std::abs (vx) > 700) { set (Twist, tw0); set (Fold, fo0); msgUntil = 0; } if (idle()) proc.hear (proc.lastNote(), .8f); }
            for (int k : { (int) Twist, (int) Fold }) proc.apvts.getParameter (MP::knobId (k))->endChangeGesture();
        }
        else if (mode == 2 && grabbed >= 0 && ! moved) { const int i = grabbed; selected = i; proc.edit ([i] (Ring& r) { auto& q = r.st[(size_t) i]; q.on = ! q.on; }); ring = proc.ring(); const auto& q = ring.st[(size_t) i]; message ("STEP " + String (i + 1), q.on ? noteName (ring.snap (q.s) + shift()) : String ("MUTE")); }
        else if (mode == 4 && grabbed == RWay && ! moved) ways = ! ways;
        else if (mode == 3) message ("MIDI", "DRAG IT INTO YOUR PROJECT");
        mode = 0;
    }
    void set (int k, float v) { auto* q = proc.apvts.getParameter (MP::knobId (k)); v = jlimit (0.0f, 1.0f, v); if (! approximatelyEqual (v, q->getValue())) { q->setValueNotifyingHost (v); proc.dirty = true; } }

    //==========================================================================
    void chip (Graphics& g, const String& t, float y, bool on) const { text (g, t, 9, y, on ? cream : lilac, 18); g.setColour (on ? hoof : plum); g.fillRoundedRectangle (9, y + 7, 34, 15, 7.5f); g.setColour (on ? dark : lilac); g.fillEllipse (dot (on ? 35.0f : 17.0f, y + 14.5f, 5)); }
    void paintMain (Graphics& g) override
    {
        const bool cowOn = proc.cow != 0; if (cowOn) { { Graphics::ScopedSaveState s (g); g.reduceClipRegion (60, 3, seq ? 496 : 610, 244); g.addTransform (seq ? AffineTransform::scale (.62f).translated (58, 32) : AffineTransform::scale (.735f).translated (24, 0)); cow (g); } if (! seq) wave (g, 712, 1080, 3.4f); } else wave (g, 64, seq ? 548.0f : 1080.0f, seq ? 4.4f : 7.0f);
        if (seq) { paintWheel (g); paintRing (g); paintRows (g); if (ways) paintWays (g); if (scales) paintScales (g); }
        const auto mouse = getMouseXYRelative().toFloat(); const int over = isMouseOver() ? undoAt (mouse) : -1; const float right = undoChip (0).getX() - 18; for (int i = 0; i < 2; ++i) turnBack (g, undoChip (i), i == 1, over == i, i ? proc.canRedo() : proc.canUndo()); paintSeqKey (g, isMouseOver() && seqKey().contains (mouse));
        chip (g, "COW", 216, cowOn);
        for (int i = 0; i < 2; ++i) { const float n = jlimit (0.0f, 24.0f, (Decibels::gainToDecibels (level[i], -90.0f) + 42) / 42 * 24); for (int j = 0; j < 24; ++j) { g.setColour ((float) j < n ? (j > 21 ? pink : j > 16 ? yellow : mint) : night3); g.fillRect (1098 + (float) i * 26, 210 - (float) j * 7, 21.0f, 4.8f); } }
        const float top = Decibels::gainToDecibels (jmax (level[0], level[1]), -90.0f); text (g, top < -60 ? String ("-INF DB") : String (top, 1) + " DB", 1121, 236, cream, 19, 1);
        if (over >= 0) text (g, over ? "REDO" : "UNDO", right, 28, mint, 24, 2); else if (down) header (g, right, "SHE FELL OVER", "CLICK HER", true); else if (ed.chosen >= 0) header (g, right, slots[kFaders + ed.chosen].label, "NOW CLICK A FADER", true); else if (played) header (g, right, "NOTE", noteName (note), false); else header (g, right, "PLUG A CABLE", "FLING THE COW", false);
    }
    static float fold (float x) { return (float) sine (x * .25); }
    // Die gefaltete Welle selbst, mit derselben Rechnung wie im Klang
    void wave (Graphics& g, float x0, float x1, float n) const
    {
        const float a = 24 + 60 * jlimit (.12f, 1.0f, env * 1.15f), cy = 140, w = x1 - x0; g.setColour (night1); const int cols = roundToInt (w / 73); for (int i = 0; i <= cols; ++i) g.fillRect (x0 + (float) i * w / (float) cols - .5f, 46.0f, 1.0f, 188.0f); for (int i = 0; i < 5; ++i) g.fillRect (x0, 45.5f + (float) i * 47, w, 1.0f);
        const float dim = w / n * .17f * (1 - val[Tone]); auto raw = [&] (float x, float d) { const float p = (x - x0) / w * pi * n + time * .8f; return fold (d * std::sin (p + vi * std::sin (p * vr)) + vs); }; auto at = [&] (float x, float d) { if (dim < 1) return raw (x, d); float q = 0; for (int k = -3; k < 4; ++k) q += raw (x + (float) k * dim, d); return q / 7; };
        Path soft, line, fill; fill.startNewSubPath (x0, cy); for (float x = x0; x <= x1; x += .75f) { const P b (x, cy - at (x, vd) * a); if (x > x0) line.lineTo (b); else line.startNewSubPath (b); fill.lineTo (b); } fill.lineTo (x1, cy); fill.closeSubPath(); for (float x = x0; x <= x1; x += 2) { const P b (x, cy - at (x, .6f) * a); if (x > x0) soft.lineTo (b); else soft.startNewSubPath (b); }
        g.setColour (purple.withAlpha (.55f)); g.fillPath (fill); g.setColour (violet.withAlpha (.8f)); g.strokePath (soft, pen (1.5f)); g.setColour (teal.withAlpha (.22f)); g.strokePath (line, pen (8)); g.setColour (mint); g.strokePath (line, pen (2.6f));
    }
    void paintRing (Graphics& g) const
    {
        for (int s : { 0, 12, 24 }) { const float q = .3f + .7f * (float) s / kTop; g.setColour (s == 12 ? night2 : night1); g.drawEllipse (EX - RX * q, EY - RY * q, 2 * RX * q, 2 * RY * q, 1); }
        const int used = proc.ringing.load() ? proc.stepsNow() : ring.n; for (int i = 0; i < across; ++i) { const bool now = i == current; g.setColour (now ? pink : i >= used ? night1.withAlpha (.5f) : i % 4 ? night3 : night2); g.drawLine ({ spot (i, 0), spot (i, kTop) }, now ? 3.0f : 1.0f); }
        auto at = [this] (int i) { return spot (i, ring.snap (ring.st[(size_t) i].s)); }; Path p; int n = 0; for (int i = 0; i < across; ++i) if (ring.st[(size_t) i].on) { if (n++) p.lineTo (at (i)); else p.startNewSubPath (at (i)); } if (n > 1) { p.closeSubPath(); g.setColour (purple.withAlpha (.45f)); g.fillPath (p); g.setColour (teal.withAlpha (.25f)); g.strokePath (p, pen (7)); g.setColour (mint); g.strokePath (p, pen (2)); }
        for (int i = 0; i < across; ++i) { const auto c = at (i); const bool now = i == current && ! wander, on = ring.st[(size_t) i].on; if (i == selected) { g.setColour (lilac); g.drawEllipse (dot (c.x, c.y, 10), 1.5f); } const float r = on ? (now ? 6.5f + jmin (1.0f, env) * 5 : 6) : 4; g.setColour ((on ? (now ? pink : cream) : dark).withAlpha (i < used ? 1.0f : .35f)); g.fillEllipse (dot (c.x, c.y, r)); g.setColour (on ? dark : Colour (0xff7a6cc4)); g.drawEllipse (dot (c.x, c.y, r), 2); }
        if (const double st = clamp (proc.raw (MP::KStray) + proc.liveOffset (MP::GStray), 0, 1); used > 0) { const int v = proc.variation (proc.raw (MP::KWheel) + proc.liveOffset (MP::GWheel)); for (int i = 0; i < jmin (used, across); ++i) if (const int b = Walk::breakout (ring, used, st, v, i)) { const auto c = at (i), e = spot (i, jlimit (-6, kTop + 4, ring.walk (ring.st[(size_t) i].s, b))); g.setColour (yellow.withAlpha (.45f)); g.drawLine ({ c, e }, 1.5f); g.setColour (yellow); g.fillEllipse (dot (e.x, e.y, 3.5f)); } }   // Rad: wohin die Toene springen
        if (wander && current >= 0 && current < across) { const auto a = at (current), b = spot (current, jlimit (-6, kTop + 4, wanderS)); g.setColour (pink.withAlpha (.5f)); g.drawLine ({ a, b }, 2); g.setColour (pink); g.fillEllipse (dot (b.x, b.y, 6.5f + jmin (1.0f, env) * 5)); g.setColour (dark); g.drawEllipse (dot (b.x, b.y, 6), 2); }   // weggelaufen: der Punkt bleibt, der Ton klingt dort
        text (g, "DRAG", 712, 58, lilac, 18); text (g, "MIDI", 712, 77, mint, 22); g.setColour (mint); for (int i = 0; i < 6; ++i) g.fillRect (762 + i % 2 * 5, 64 + i / 2 * 5, 3, 3);
        text (g, "SCALE", 712, 222, lilac, 18); text (g, kScale[ring.scale].name, 712, 241, mint, 22); if (const int t = shift()) text (g, (t > 0 ? "+" : "") + String (t), EX, EY + 6, yellow, 20, 1);
    }

    //==========================================================================
    // Fell: die gefaltete Welle als Flaeche, jede Faltung teilt die Flecken weiter
    void paintFur()
    {
        const int w = fur.getWidth(), h = fur.getHeight(); const float T = time * .16f, rr = .5f + std::log2 (vr + 1) * .55f, sharp = 900 / (.6f + vd) * (.07f + .93f * val[Tone]); std::array<float, 440> a, b, c; for (int x = 0; x < w; ++x) { a[(size_t) x] = ((float) x * .031f + T) / tau; b[(size_t) x] = ((float) x * .024f * rr - T * .7f) / tau; c[(size_t) x] = std::sin ((float) x * .019f + 2.1f) * .62f; }
        std::array<PixelARGB, 65> tone; for (int i = 0; i < 65; ++i) tone[(size_t) i] = hide0.interpolatedWith (cream, (float) i / 64).getPixelARGB(); Image::BitmapData d (fur, Image::BitmapData::writeOnly);
        for (int y = 0; y < h; ++y) { const float s = std::sin ((float) y * .036f + 1.1f), q = (float) y * .03f * 1.6f / tau; auto* o = (PixelARGB*) d.getLinePointer (y); for (int x = 0; x < w; ++x) { const float u = (float) sine (a[(size_t) x] + vi * .75f / tau * (float) sine (b[(size_t) x] + q)) * .72f + s * c[(size_t) x]; o[x] = tone[(size_t) jlimit (0, 64, (int) ((.12f - fold (vd * u + vs)) * sharp + 32))]; } }
    }
    void cow (Graphics& g)
    {
        const float T = time, st = stoned, dr = drunk, sp = spaced, e = jlimit (0.0f, 1.0f, env), k = std::exp (-since * 9); auto fill = [&g] (const Path& p, Colour c) { g.setColour (c); g.fillPath (p); }; auto line = [&g] (const Path& p, float w, Colour c) { g.setColour (c); g.strokePath (p, pen (w)); };
        // Westkueste: Sonne in Streifen, Horizont, Sterne
        for (int i = 0; i < 34; ++i) { g.setColour ((i % 3 ? cream : violet).withAlpha (jlimit (0.0f, 1.0f, (.15f + sp * .8f) * (.5f + .5f * std::sin (T * 1.4f + (float) i * 2.3f))))); g.fillEllipse (dot (60 + hash (i, 1, 1) * 730, 44 + hash (i, 2, 1) * 120, 1 + hash (i, 3, 1))); }
        { Path clip; for (int i = 0; i < 9; ++i) clip.addRectangle (40.0f, 40 + (float) i * 28, 500.0f, 27 - 1.6f * (float) i); Graphics::ScopedSaveState s (g); g.reduceClipRegion (clip); g.reduceClipRegion (0, 0, 800, 292); fill (oval (214, 292, 176 + k * 4, 176 + k * 4), purple); }
        g.setColour (violet); g.drawLine (56, 292, 800, 292, 2); g.setColour (violet.withAlpha (.45f)); for (int i = 1; i < 5; ++i) { const float s = std::sin (T + (float) i) * 6, w = 150 - (float) i * 22; g.drawLine (214 - w + s, 292 + (float) i * 9, 214 + w + s, 292 + (float) i * 9, 2); }
        const float fl = sp * (14 + 6 * std::sin (T * 1.1f)), over = ease (flip), lean = std::sin (T * 1.2f) * dr * .045f + jlimit (-1.0f, 1.0f, proc.theta.load()) * .24f; float sy = 1 - 2 * over; if (std::abs (sy) < .01f) sy = .01f; g.addTransform (AffineTransform::translation (-400, -mix (292, 88, over)).scaled (1, sy).rotated (lean).translated (400, 292 - fl));
        auto leg = [&] (float x, bool far) { const float s = std::sin (T * 1.2f + x) * (dr * 7 + sp * 8); Path p; p.startNewSubPath (x - 13, 226); p.lineTo (x - 10 + s, 296); p.lineTo (x + 12 + s, 296); p.lineTo (x + 15, 226); p.closeSubPath(); fill (p, far ? Colour (0xff6f6796) : cream); fill (box (x - 13 + s, 288, 28, 14, 3), far ? Colour (0xff2a2160) : hoof); }; leg (276, true); leg (588, true); leg (232, false); leg (546, false);
        // Schwanz: eine Runde je Durchlauf von LOOP
        { float a = std::sin (T * 1.6f) * .25f + k * .5f; if (proc.looping.load()) a = (1 - proc.source[SLoop].load()) * tau; const P q (186 - 40 * std::cos (a - .9f), 128 - 52 * std::sin (a - .9f)); Path p; p.startNewSubPath (192, 124); p.quadraticTo ({ 162, 116 }, q); line (p, 7, cream); fill (oval (q.x, q.y, 9, 14, a), hoof); }
        // Koerper mit gefaltetem Fell
        { Graphics::ScopedSaveState s (g); g.addTransform (AffineTransform::scale (1 + e * .035f, 1 + e * .06f, 400, 172)); Path p; p.startNewSubPath (186, 128); p.cubicTo (188, 100, 214, 92, 246, 94); p.lineTo (570, 88); p.cubicTo (606, 86, 622, 108, 620, 142); p.cubicTo (620, 206, 606, 250, 560, 252); p.lineTo (250, 254); p.cubicTo (196, 254, 184, 200, 186, 128); p.closeSubPath(); paintFur(); { Graphics::ScopedSaveState c (g); g.reduceClipRegion (p); g.setOpacity (1); g.drawImageAt (fur, 182, 84); } line (p, 5, cream); }
        head (g, T, st, dr, sp, e, k, fill, line);
    }
    template <typename F, typename L> void head (Graphics& g, float T, float st, float dr, float sp, float e, float k, F&& fill, L&& line) const
    {
        Graphics::ScopedSaveState s0 (g); g.addTransform (AffineTransform::rotation (std::sin (T * 1.1f) * dr * .14f + st * .06f).translated (664, 104 + k * 5 + std::sin (T * 1.5f) * 1.5f + st * 14 + 44 * flip)); auto both = [&] (const Path& p, Colour c) { fill (p, c); line (p, 4, cream); };
        for (float s : { -1.0f, 1.0f }) { Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::scale (s, 1)); Path h; h.startNewSubPath (22, -42); h.cubicTo (30, -50, 46, -48, 45, -68); h.cubicTo (60, -48, 50, -30, 33, -30); h.closeSubPath(); both (h, hoof); g.addTransform (AffineTransform::rotation (std::sin (T * 2 + s) * .06f + k * .3f + st * .45f).translated (40, -18)); Path o; o.startNewSubPath (-2, -7); o.cubicTo (18, -20, 42, -15, 47, -1); o.cubicTo (38, 14, 16, 13, -2, 8); o.closeSubPath(); both (o, s > 0 ? hide0 : cream); }
        // Das Maul ist das Gate: es geht mit jedem Ton auf und mit DECAY wieder zu
        const float open = e * 26; both (box (-26, 30, 52, 28 + open, 14), cream); fill (box (-20, 34, 40, 14 + open, 10), Colour (0xff7a1238)); if (open > 5) fill (oval (0, 46 + open, 12, jmin (7.0f, open * .4f)), rose);
        { Path f; f.startNewSubPath (-41, -26); f.cubicTo (-38, -54, 38, -54, 41, -26); f.cubicTo (43, 0, 34, 14, 34, 28); f.lineTo (-34, 28); f.cubicTo (-34, 14, -43, 0, -41, -26); f.closeSubPath(); fill (f, cream); { Graphics::ScopedSaveState q (g); g.reduceClipRegion (f); fill (oval (28, -20, 25, 30, .2f), hide0); } line (f, 4, cream); }
        both (oval (0, 28, 38, 19), Colour (0xffff8fb8)); for (float s : { -1.0f, 1.0f }) fill (oval (s * 15, 25, 4, 5.4f, s * .3f), hide0); const bool blink = std::fmod (T, 4.3f) < .12f;
        for (float s : { -1.0f, 1.0f })
        {
            const float x = s * 18, y = -14, R = 10 + sp * 3; const auto eye = oval (x, y, R, R); fill (eye, Colours::white); line (eye, 2.5f, hide0); const float px = x + (dr > .3f ? -s * 4 : -2), py = y + (dr > .3f ? s * 2.5f : 1); fill (oval (px, py, sp > .4f ? 7.0f : 5.0f, sp > .4f ? 7.0f : 5.0f), dark); if (sp > .4f) fill (oval (px, py, 2.6f, 2.6f), mint);
            const float lid = blink ? 1 : jlimit (0.0f, .65f, st * .65f); if (lid > 0) { Graphics::ScopedSaveState q (g); g.reduceClipRegion (oval (x, y, R + 1.4f, R + 1.4f)); g.setColour (s > 0 ? Colour (0xff54479a) : Colour (0xffcbbf9e)); g.fillRect (x - 15, y - R - 2, 30.0f, 2 + 2.2f * R * lid); }
        }
    }

    MooEditor& ed; MooProcessor& proc; Image fur; Ring ring; int across = 16, wanderS = 0; bool wander = false; double lastMs = 0, moveMs = 0, hearMs = 0; float val[kFaders] {}, drunk = 0, stoned = 0, spaced = 0, length = .3f, env = 0, vd = 1, vi = 0, vr = 1, vs = 0, time = 0, since = 9, flip = 0, level[2] {}, lit[25] {}, vx = 0, lastX = 0, tw0 = 0, fo0 = 0; int picked = -1;   // fuer die Pfeiltasten: Reihe am Ring, kRows ist das Rad
    void arrow (int d, bool fine) override { if (! seq || picked < 0) return; if (picked == kRows) setWheel (wheelNow() + d); else { static const float n[kRows] = { kMaxSteps - 3, 15, 0, 0, kWays - 1 }; const float v = rowValue (picked), m = picked == RPitch ? 2.0f * (float) kScale[ring.scale].n : n[picked]; setRow (picked, m > 0 ? (std::round (v * m) + (float) d) / m : v + (float) d * (fine ? .001f : .01f)); } ed.keyed(); refresh(); repaint(); }
    uint32 turnedAt = 0; bool ways = false, scales = false, seq = false, down = false, played = false, moved = false; int note = 0, current = -1, selected = -1, chewSeen = 0, mode = 0, grabbed = -1; P from;
};

//==============================================================================
// Schieber mit Lampe im Schlitz: sie zeigt, wohin die Kabel den Regler gerade ziehen
struct MooEditor::Slider : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Slider (MooEditor& e, int i) : ed (e), index (i), knob (i < kFaders ? i : i - kFaders + (int) MP::KTLoop), caps (picture (BinaryData::kappen_png, BinaryData::kappen_pngSize)) { setTitle (e.proc.knobName (knob)); setTooltip (slots[i].tip); setMouseCursor (MouseCursor::UpDownResizeCursor); }
    static constexpr int top = 434; static Rectangle<int> area (int i) { const int d = i < kFaders ? 0 : 54; return { (int) slots[i].x - 30, top + d, 60, 190 - d }; }
    RangedAudioParameter& param() const { return *ed.proc.apvts.getParameter (MP::knobId (knob)); }
    void paint (Graphics& g) override
    {
        const float v = param().getValue(), y = yOf (index, v) - (float) getY(); if (index < kFaders) { if (std::abs (drawn - v) > .01f) lamp (g, y, yOf (index, drawn) - (float) getY(), colour(), true); } else if (drawn > .01f) lamp (g, yOf (index, 0) - (float) getY(), yOf (index, drawn) - (float) getY(), wireLit[index - kFaders], false);
        if (index < kFaders && ed.chosen >= 0) { g.setColour (wireLit[ed.chosen].withAlpha (.35f)); g.drawRoundedRectangle (9, y - 14, 42, 28, 5, 6); g.setColour (wireLit[ed.chosen]); g.drawRoundedRectangle (9, y - 14, 42, 28, 5, 2); }
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (caps, 0, roundToInt (y) - 28, 60, 60, slots[index].cap * 240, 0, 240, 240); if (arrowOn) { Path l; l.addRoundedRectangle (18, y - 1.4f, 24, 2.8f, 1.4f); copycow::ArrowKeys::glow (g, l, 2.8f); }
    }
    Colour colour() const { const int s = ed.proc.cable (index); return s < 0 ? yellow : wireLit[s]; }
    static void lamp (Graphics& g, float a, float b, Colour c, bool mark) { for (auto& q : { std::pair<float, float> { 9.0f, .3f }, { 4.0f, 1.0f } }) { g.setColour (c.withAlpha (q.second)); g.fillRoundedRectangle (30 - q.first / 2, jmin (a, b) - q.first / 2, q.first, std::abs (a - b) + q.first, q.first / 2); } if (mark) { g.setColour (c.withAlpha (.35f)); g.fillRoundedRectangle (12, b - 5.5f, 36, 11, 5.5f); g.setColour (Colours::white); g.fillRoundedRectangle (15, b - 2, 30, 4, 2); } }
    void mouseDown (const MouseEvent& e) override
    {
        held = false; if (index < kFaders && ed.chosen >= 0) { ed.plug (ed.chosen, index); return; } held = true; param().beginChangeGesture(); if (std::abs (e.position.y + (float) getY() - yOf (index, param().getValue())) > 16) set (1 - (e.position.y + (float) getY() - y0 (index)) / yl (index)); value = param().getValue(); lastY = e.position.y; tell();
    }
    void mouseDrag (const MouseEvent& e) override { if (! held) return; value += (lastY - e.position.y) / yl (index) / (e.mods.isShiftDown() ? 5.0f : 1.0f); lastY = e.position.y; set (value); }
    void mouseUp (const MouseEvent&) override { if (held) param().endChangeGesture(); held = false; }
    void mouseDoubleClick (const MouseEvent&) override { auto& p = param(); p.beginChangeGesture(); set (p.getDefaultValue()); p.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { auto& p = param(); if (index == Speed && ed.proc.on ("sync")) { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < .02f || now - wheelAt < 90) return; wheelAt = now; p.beginChangeGesture(); set ((std::round (p.getValue() * 9) + (d.deltaY > 0 ? 1.0f : -1.0f)) / 9); } else { p.beginChangeGesture(); set (p.getValue() + d.deltaY * .25f); } p.endChangeGesture(); }
    void set (float v) { v = jlimit (0.0f, 1.0f, v); if (! approximatelyEqual (v, param().getValue())) { param().setValueNotifyingHost (v); ed.proc.dirty = true; } tell(); repaint(); }
    void arrow (int d, bool fine) override { const int n = index == Speed && ed.proc.on ("sync") ? 9 : index == Ratio ? 11 : knob == MP::KTLoop ? 8 : 0; set (n ? (std::round (param().getValue() * (float) n) + (float) d) / (float) n : copycow::ArrowKeys::next (param(), d, fine)); ed.keyed(); }
    RangedAudioParameter* arrowParameter() override { return &param(); }
    void tell() { ed.say (index < kFaders ? slots[index].label : MP::knobName (knob), ed.proc.tell (knob)); }
    void tick()
    {
        const float v = param().getValue(); float want; if (index < kFaders) { want = ed.proc.alive() ? ed.proc.live[(size_t) index].load() : v; } else want = jmin (1.0f, std::abs (ed.proc.source[(size_t) (index - kFaders)].load()) * ed.proc.raw (MP::AmtLoop + index - kFaders));
        if (std::abs (want - drawn) > .004f || std::abs (v - shown) > .0005f || ed.chosen != chosen) { drawn = want; shown = v; chosen = ed.chosen; repaint(); }
    }
    MooEditor& ed; int index, knob, chosen = -1; Image caps; float drawn = 0, shown = -1, value = 0, lastY = 0; bool held = false; uint32 wheelAt = 0;
};

//==============================================================================
// Tastenplatten: 25 ab C1. Wie hoch man sie beruehrt, ist der Druck
struct MooEditor::Plates : Component, SettableTooltipClient
{
    explicit Plates (MooEditor& e) : ed (e) { setTitle ("Key plates"); setTooltip ("Touch them higher up for more pressure and volume, slide to the next one. While SEQUENCER plays they transpose it, C2 is normal"); setMouseCursor (MouseCursor::PointingHandCursor); int w = 0; for (int s = 0; s < 25; ++s) { const int k = s % 12; const bool b = k == 1 || k == 3 || k == 6 || k == 8 || k == 10; plate[s] = b ? Rectangle<float> ((float) w * 39.8f - 14.4f, 0, 26, 56) : Rectangle<float> ((float) w++ * 39.8f, 0, 36.6f, 112); black_[s] = b; } }
    void paint (Graphics& g) override
    {
        for (int pass = 0; pass < 2; ++pass) for (int s = 0; s < 25; ++s)
        {
            if (black_[s] != (pass == 1)) continue; const auto r = plate[s].translated (4, 4); const bool on = lit[s]; g.setColour (Colours::black.withAlpha (.3f)); g.fillRoundedRectangle (r.translated (2, 3).expanded (1), 4); g.setColour (pass ? Colour (0xff8f8f8c) : Colour (0xff5a4636)); g.fillRoundedRectangle (r.expanded (1.5f), 4.5f);
            if (on) g.setGradientFill (ColourGradient (Colour (0xffd9fff8), 0, r.getY(), teal, 0, r.getBottom(), false)); else if (pass) { ColourGradient q (Colour (0xff5a5560), r.getX(), r.getY(), Colour (0xff2d2a32), r.getX() + 18, r.getBottom(), false); q.addColour (.6, Colour (0xff1c1a20)); g.setGradientFill (q); } else { ColourGradient q (Colour (0xffffe0ae), r.getX(), r.getY(), Colour (0xffc4873a), r.getX() + 34, r.getBottom(), false); q.addColour (.4, Colour (0xffd49a4c)); q.addColour (.6, Colour (0xfff0c27c)); g.setGradientFill (q); }
            g.fillRoundedRectangle (r, 3); g.setColour (Colours::white.withAlpha (.5f)); g.fillRect (r.getX() + 3, r.getY() + .5f, r.getWidth() - 6, 1.2f); if (s % 12 == 0) handText (g, "C" + String (1 + s / 12), r.getCentreX(), r.getBottom() - 14, 16, 1, ink, .4f);
        }
    }
    int keyAt (Point<float> p, float& press) const { p -= Point<float> (4, 4); if (p.y < -40 || p.y > 150) return -1; for (int pass = 0; pass < 2; ++pass) for (int s = 0; s < 25; ++s) if (black_[s] == (pass == 0)) { auto r = plate[s]; if (pass) r.setWidth (39.8f); if (p.x >= r.getX() && p.x < r.getRight() && (pass || p.y < 56)) { press = jlimit (0.0f, 1.0f, 1 - p.y / r.getHeight()); return s; } } return -1; }
    void mouseDown (const MouseEvent& e) override { now = -1; touch (e); } void mouseDrag (const MouseEvent& e) override { touch (e); } void mouseUp (const MouseEvent&) override { ed.proc.press = -1; now = -1; }
    void touch (const MouseEvent& e) { float p = 0; const int s = keyAt (e.position, p); if (s < 0) return; ed.proc.press = p; if (s == now) return; now = s; ed.proc.strike (s, .5f + p * .5f); if (ed.proc.on ("seq") && ed.proc.hosted.load()) ed.say ("TRANSPOSE", (s > 12 ? "+" : "") + String (s - 12) + " SEMI"); }
    void tick (const float* q) { for (int s = 0; s < 25; ++s) if (lit[s] != (q[s] > 0)) { lit[s] = q[s] > 0; repaint (plate[s].translated (4, 4).expanded (4).toNearestInt()); } }
    MooEditor& ed; Rectangle<float> plate[25]; bool black_[25] {}, lit[25] {}; int now = -1;
};

//==============================================================================
// Kabel liegen ueber allem, nehmen aber nur die Maus auf den Buchsen
struct MooEditor::Cables : Component, SettableTooltipClient
{
    explicit Cables (MooEditor& e) : ed (e) { setTitle ("Patch cables"); setMouseCursor (MouseCursor::PointingHandCursor); }
    static int jackAt (Point<float> p) { for (int i = 0; i < kFaders + kSources; ++i) if (p.getDistanceFrom ({ slots[i].x, JY }) < 19) return i; return -1; }
    bool hitTest (int x, int y) override { return hand >= 0 || jackAt ({ (float) x, (float) y }) >= 0; }
    String getTooltip() override { const int j = jackAt (getMouseXYRelative().toFloat()); if (j < 0) return {}; if (j >= kFaders) return "Drag a cable from here to a fader, as many as you like. Or click here, then click a fader"; return ed.proc.cable (j) >= 0 ? "Drag the plug away to unplug it or move it to another fader" : "Drop a cable here and it moves " + String (slots[j].label) + " for you"; }
    void paint (Graphics& g) override
    {
        for (int s = 0; s < kSources; ++s) { const auto r = dot (slots[kFaders + s].x, JY, 19); if (ed.chosen == s) { g.setColour (wireLit[s].withAlpha (.35f)); g.drawEllipse (r, 12); } g.setColour (wireLit[s]); g.drawEllipse (r, 4); } if (ed.chosen >= 0 || hand >= 0) { const int s = hand >= 0 ? hand : ed.chosen; for (int i = 0; i < kFaders; ++i) { g.setColour (wireLit[s].withAlpha (.35f)); g.drawEllipse (dot (slots[i].x, JY, 17), 7); g.setColour (wireLit[s]); g.drawEllipse (dot (slots[i].x, JY, 16), 3); } }
        for (int t = 0; t < kFaders; ++t) if (const int s = ed.proc.cable (t); s >= 0) { const Point<float> a (slots[kFaders + s].x, JY), b (slots[t].x, JY); draw (g, a, { (a.x + b.x) / 2, JY + 2 * (24 + std::abs (a.x - b.x) * .055f + sag[s]) }, b, s); }
        if (hand >= 0) { const Point<float> a (slots[kFaders + hand].x, JY); const int t = ed.targetAt (free); const auto b = t >= 0 ? Point<float> (slots[t].x, JY) : free; draw (g, a, { (a.x + b.x) / 2, jmax (a.y, b.y) + 80 }, b, hand); }
    }
    static void draw (Graphics& g, Point<float> a, Point<float> m, Point<float> b, int s)
    {
        Path p; p.startNewSubPath (a); p.quadraticTo (m, b); g.setColour (Colours::black.withAlpha (.3f)); g.strokePath (p, pen (9), AffineTransform::translation (5, 9)); g.setColour (wireDark[s]); g.strokePath (p, pen (9)); g.setColour (wireLit[s]); g.strokePath (p, pen (6)); g.setColour (Colours::white.withAlpha (.45f)); g.strokePath (p, pen (1.5f), AffineTransform::translation (-1, -1.5f));
        for (auto& c : { a, b }) { g.setColour (wireDark[s]); g.fillEllipse (dot (c.x, c.y, 12)); g.setColour (wireLit[s]); g.fillEllipse (dot (c.x, c.y, 10)); g.setColour (Colours::white.withAlpha (.55f)); g.fillEllipse (dot (c.x - 3, c.y - 3, 3.4f)); }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const int j = jackAt (e.position); from = -1; moved = false; if (j < 0) return; free = e.position;
        if (j >= kFaders) hand = j - kFaders; else if (ed.chosen >= 0) { ed.plug (ed.chosen, j); return; } else if (const int s = ed.proc.cable (j); s >= 0) { from = j; ed.proc.unplug (j); hand = s; } else { ed.say ("FIRST", "PICK A PATCH COLOUR"); return; } repaint();
    }
    void mouseDrag (const MouseEvent& e) override { if (hand < 0) return; free = e.position; if (e.getDistanceFromDragStart() > 6) moved = true; repaint(); }
    void mouseUp (const MouseEvent& e) override
    {
        if (hand < 0) return; const int s = hand; hand = -1; const int t = ed.targetAt (e.position);
        if (moved) { if (t >= 0) ed.plug (s, t); else { if (from >= 0) ed.say ("UNPLUGGED", slots[from].label); ed.choose (-1); } } else if (from >= 0) ed.plug (s, from); else ed.choose (ed.chosen == s ? -1 : s); repaint();
    }
    void tick()
    {
        String k; for (int t = 0; t < kFaders; ++t) k << ed.proc.cable (t); k << ed.chosen; bool go = k != seen; seen = k; for (int s = 0; s < kSources; ++s) { bool used = false; for (int t = 0; t < kFaders; ++t) used |= ed.proc.cable (t) == s; const float w = used ? std::round (ed.proc.source[(size_t) s].load() * ed.proc.raw (MP::AmtLoop + s) * 5 * 2) / 2 : 0; if (std::abs (w - sag[s]) > .4f) { sag[s] = w; go = true; } } if (go) repaint (40, 645, 1160, 175);
    }
    MooEditor& ed; int hand = -1, from = -1; bool moved = false; Point<float> free; float sag[kSources] {}; String seen;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
MooEditor::MooEditor (MooProcessor& p) : CowEditor (p, 924, "MOOCHLA", "MOO FROM THE WEST COAST", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) })
{
    if (proc.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); plates = std::make_unique<Plates> (*this); place (*plates, { 50, 744, 608, 122 });
    for (int i = 0; i < kFaders + kSources; ++i) { sliders.push_back (std::make_unique<Slider> (*this, i)); place (*sliders.back(), Slider::area (i)); }
    auto put = [this] (int k, const char* label, float kx, float font, const char* tip) { const String id = MP::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, 790, 28, 838, font, MP::knobName (k), tip }); specs.back().target = k; };
    static const char* const more[kSources] = { "How much the green cables move things", "How much the pink cables move things", "How much the violet cables move things", "How much the orange cables move things" }; for (int s = 0; s < kSources; ++s) { const String id = MP::knobId (MP::AmtLoop + s); addKnob ({ [] { return String(); }, [id] { return id; }, slots[kFaders + s].x, 472, 14, 0, 10, String (slots[kFaders + s].label) + " AMOUNT", more[s] }); specs.back().target = MP::AmtLoop + s; }
    put (MP::KDrunk, "DRUNK", 724, 18, "Every note misses a little: timing, pitch and folding. 0 is sober"); put (MP::KStoned, "STONED", 804, 18, "Notes slide into each other, softer and longer. 0 is off"); put (MP::KSpaced, "SPACED OUT", 884, 14.5f, "Notes float off as echoes, one octave higher each time. 0 is off"); put (MP::KRoom, "ROOM", 1106, 18, "Puts it in a big wooden barn. 0 is dry"); put (MP::KLevel, "LEVEL", 1174, 18, "Final volume. Presets and RANDOM leave it alone");
    addPress (Rectangle<int> (62, 62).withCentre ({ 848, 508 }), "LOOP", [this] { const bool on = ! proc.on ("loop"); proc.setParam ("chew", 0); proc.setParam ("loop", on ? 1.0f : 0.0f); if (on) proc.startLoop(); say ("LOOP", on ? "ON" : "OFF"); }, "Repeats the last note at SPEED. From a keyboard it repeats as long as you hold a key");
    addPress (Rectangle<int> (62, 62).withCentre ({ 848, 610 }), "CHEW", [this] { const bool on = ! proc.on ("chew"); proc.setParam ("chew", on ? 1.0f : 0.0f); if (on && ! proc.on ("seq") && ! proc.on ("loop")) { proc.setParam ("loop", 1); proc.startLoop(); } say ("CHEW", on ? "ON" : "OFF"); }, "Every round gets chewed a bit more: more folds, shorter. After nine rounds she spits it out and starts over");
    addPress ({ 806, 668, 90, 32 }, "SYNC", [this] { const bool on = ! proc.on ("sync"); proc.setParam ("sync", on ? 1.0f : 0.0f); say ("SPEED " + proc.tell (Speed), on ? "SYNC" : "FREE"); }, "On: SPEED is locked to the song. Off: it runs free, from one bubble every two seconds up to a buzz");
    addPress (Rectangle<int> (70, 70).withCentre ({ 1000, 786 }), "RANDOM", [this] { proc.randomise(); flash = 7; screen->browser = false; proc.taste(); }, "Rolls the dice: sound, cables and sequence. The volume stays even");
    for (int i = 0; i < kFaders + kSources; ++i) { const int k = sliders[(size_t) i]->knob; const int t = MP::goalOf (k); goals.push_back ({ { slots[i].x - 24, i < kFaders ? 448.0f : 496.0f, 48, i < kFaders ? 172.0f : 124.0f }, t, proc.targets[t] }); } for (int i = 0; i < Stage::kRows; ++i) goals.push_back ({ Stage::row (i).translated (40, 130).reduced (4, 3), Stage::goal (i), proc.targets[Stage::goal (i)], false, [this] { return proc.on ("seq"); } }); goals.push_back ({ Stage::wheelChip().translated (40, 130), MP::GWheel, proc.targets[MP::GWheel], false, [this] { return proc.on ("seq"); } });
    finish(); cables = std::make_unique<Cables> (*this); place (*cables, { 0, 0, W, H }); attachLamp (updates, "moochla"); attachHood (hood); updates.useHood (hood); addMouseListener (this, true); proc.rest();
}
MooEditor::~MooEditor() { proc.press = -1; }
int MooEditor::targetAt (Point<float> p) const { if (p.y < 430 || p.y > 705) return -1; int b = -1; float d = 40; for (int i = 0; i < kFaders; ++i) { const float q = std::abs (slots[i].x - p.x); if (q < d) { d = q; b = i; } } return b; }
void MooEditor::plug (int s, int t) { proc.plug (s, t); chosen = -1; say (slots[kFaders + s].label, "> " + String (slots[t].label)); }
void MooEditor::choose (int s) { chosen = s; }
void MooEditor::showCow (bool on) { proc.cow = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", proc.cow); a.saveIfNeeded(); say ("COW", on ? "IS BACK" : "IS OUT"); }
String MooEditor::knobText (int i) const { const String id = specs[(size_t) i].id(); for (int k = 0; k < MP::kKnobs; ++k) if (id == MP::knobId (k)) return proc.tell (k); return {}; }
int MooEditor::lights() const { return (proc.on ("loop") ? 1 + roundToInt (glow * 12) : 0) * 4 + (proc.on ("chew") ? 2 : 0) + (proc.on ("sync") ? 1 : 0); }
void MooEditor::undo (bool redo) { if (wheelAt != 0) proc.settle(); wheelAt = 0; const bool ok = proc.undo (redo); say (redo ? "REDO" : "UNDO", ok ? "DONE" : "NOTHING LEFT"); }
void MooEditor::tickPanel()
{
    // Zwischen zwei Bedienungen laeuft der gemerkte Stand mit. So landet Automation der DAW nicht im UNDO
    if (busy && ! ModifierKeys::currentModifiers.isAnyMouseButtonDown() && ! ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) { busy = false; proc.settle(); } if (wheelAt != 0 && Time::getMillisecondCounter() - wheelAt > 400) { wheelAt = 0; proc.settle(); } if (! busy && wheelAt == 0) proc.rest();
    glow = .45f + .55f * jlimit (0.0f, 1.0f, stage->env * 1.3f); for (auto& s : sliders) s->tick(); if (plates) plates->tick (stage->lit); if (cables) cables->tick(); }
void MooEditor::paintLabels (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "SOURCE", 34, 417 }, { "FOLDER", 271, 417 }, { "GATE", 435, 417 }, { "BUBBLE", 745, 417 }, { "PATCH", 920, 417 }, { "KEYS", 34, 719 }, { "MOOD", 686, 719 }, { "LUCK", 949, 719 }, { "OUTPUT", 1078, 719 } }) tag (g, t.text, t.x, t.y);
    for (auto& s : slots) handText (g, s.label, s.x, 637, s.font, 1, ink, s.font < 16 ? .4f : .5f); handText (g, "AMOUNT", 1061.5f, 443, 15, 1, ink, .4f); handText (g, "FAST", 1061.5f, 517, 13, 1, ink, .35f); handText (g, "SLOW", 1061.5f, 612, 13, 1, ink, .35f); handText (g, "LOOP", 848, 554, 18, 1, ink, .5f); handText (g, "CHEW", 848, 657, 18, 1, ink, .5f); handText (g, "SYNC", 853, 686, 16, 0, ink, .45f); handText (g, "RANDOM", 1000, 841, 18, 1, ink, .5f);
}
void MooEditor::paintPanel (Graphics& g)
{
    if (proc.on ("loop")) light (g, dot (848, 508, 28), glow, true, 9); if (proc.on ("chew")) light (g, dot (848, 610, 28), 1, true, 9); if (flash > 0) light (g, dot (1000, 786, 32), 1, true, 9);
    const bool on = proc.on ("sync"); g.setColour (Colours::white.withAlpha (.4f)); g.fillRoundedRectangle (813, 679, 36, 16, 8); g.setColour (Colour (0xff161518)); g.fillRoundedRectangle (812, 678, 36, 16, 8); g.setColour (on ? mint : Colour (0xff8b8696)); g.fillRoundedRectangle (on ? 831.0f : 815.0f, 680, 14, 12, 5);
}
