#include "Editor.h"
#include "Cows.h"
using namespace cowui;
using namespace rump;

namespace
{
constexpr float pi = MathConstants<float>::pi;
const auto& colours = tone; const Colour dim = grey, frame = edge;
const float PX[3] = { 24, 852, 438 }, DX[3] = { 40, 868, 454 }; constexpr float DY = 134, FW = 372, FH = 236, RX = 16, RQ = 310, HX = 432, HY = 34;   // Platten, Displays, Welle, Kopffenster
const int order[3] = { 0, 2, 1 };   // von links nach rechts
const char* const about[4][9] = {
    { "SOFT CLASSIC", "HOUSE CLAP", "SHORT AND DRY", "FAT AND BIG", "DARK TAPE", "BRIGHT TRAP", "ELECTRIC", "PURE AIR", "EIGHT BIT" }, { "DRY CLICK", "HARD KNOCK", "LIGHT TICK", "SIDE STICK", "REAL RIMSHOT", "PURE WOOD", "HOLLOW BLOCK", "COUNT IN", "RINGING RIM" },
    { "SNAPPY CLASSIC", "HOUSE SNARE", "DRY AND SMALL", "FAT AND WARM", "PICCOLO", "OLD RECORD", "BRIGHT CRACK", "SOFT SWISH", "HIGH AND PROUD" }, { "REAL HANDS", "DEEP HOLLOW", "SHARP SLAP", "LIGHT TAPS", "FINGER SNAP", "LEG SLAP", "SOFT WINTER", "UP TO 32", "CLIP CLOP" } };
String msText (double s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 2) + " S"; }
String percent (float x) { return String (roundToInt (x * 100)) + "%"; }
String dBText (float x) { const double g = 48 * std::log10 (x / .75); return x < .001f ? String ("SILENT") : (g > .05 ? "+" : "") + String (std::abs (g) < .05 ? 0.0 : g, 1) + " DB"; }
Point<float> dot (int h, int i) { const float a = degreesToRadians (22.5f * (float) i - 90); return { PX[h] + 76 + std::sin (a) * 51, 500 - std::cos (a) * 51 }; }
}

String RumpEditor::tell (const String& id) const
{
    const float x = proc.value (id); const auto s = proc.settings();
    for (int h = 0; h < 3; ++h) if (id.startsWith (kSoundId[h]))
    {
        const String w = id.substring ((int) std::strlen (kSoundId[h]));
        if (w == "Type") return proc.typeName (h, proc.pick (id)); if (w == "Tune") { const double q = std::round ((x - .5) * 240) / 10; return (q > 0 ? "+" : "") + String (q, 1) + " SEMI"; } if (w == "Decay") return msText (lengthOf (h, s)); if (w == "Late") return x < .008f ? String ("ON THE HIT") : "+" + String (roundToInt (x * 60)) + " MS"; if (w == "Vary") return x < .01f ? String ("NEVER") : percent (x); if (w == "Level") return dBText (x);
        if (w == "Hands") { const int n = handsAt (x, s.type[0]); return String (n) + (n > 1 ? " HANDS" : " HAND"); } if (w == "Sync") return x < .02f ? String ("ALL AT ONCE") : String (roundToInt (gapAt (s.type[0], x) * 1000)) + (CK[s.type[0]][19] > 0 ? " MS CROWD" : " MS APART"); if (w == "Spread") return x < .01f ? String ("MIDDLE") : percent (x) + " WIDE";
        if (w == "Cut") { const double f = hiCutHz (x); return x > .985f ? String ("OFF") : f < 1000 ? String (roundToInt (f)) + " HZ" : String (f / 1000, 1) + " KHZ"; } if (w == "Body") return x < .02f ? String ("ALL STICK") : x > .98f ? String ("ALL WOOD") : percent (x); if (w == "Wires") return x < .02f ? String ("NO WIRES") : percent (x);
    }
    if (id == "dice") return kDiceNames[proc.pick (id)]; if (id == "size") return msText (roomSeconds (x)); if (id == "wide") return x < .01f ? String ("MONO") : percent (x); if (id == "level") return dBText (x); return x < .01f ? String ("OFF") : percent (x);
}

//==============================================================================
// Kopffenster und drei Displays. Jedes Display zeigt seine Kuh, darunter seine Welle, alle auf derselben Zeitachse, rechts den Pegel
struct RumpEditor::Stage : Screen, SettableTooltipClient
{
    using P = Point<float>; using R = Rectangle<float>;
    explicit Stage (RumpEditor& e) : ed (e), proc (e.proc) { for (int h = 0; h < 3; ++h) seen[h] = proc.hits[h].load(); setMouseCursor (MouseCursor::PointingHandCursor); inside = proc.cow ? 1.0f : 0.0f; }
    static R head() { return { HX, HY, 500, 52 }; } static R field (int h) { return { DX[h], DY, FW, FH }; }
    static R dragChip() { return { HX + 284, HY + 29, 94, 19 }; } static R cowChip() { return { HX + 388, HY + 28, 108, 22 }; } static R hqChip() { return { HX + 240, HY + 29, 36, 19 }; } static R typeChip (int h) { return { DX[h] + 10, DY + 8, 104, 26 }; } static R engineChip (int i) { return { DX[0] + 10 + (float) i * 53, DY + 39, 51, 21 }; }
    static R cell (int h, int i) { return { DX[h] + 8 + (float) (i % 3) * 120, DY + 8 + (float) (i / 3) * 62, 114, 56 }; }
    static R clapCell (int i) { return { DX[0] + 6 + (float) (i / 9) * 182, DY + 29 + (float) (i % 9) * 22.6f, 178, 21.4f }; } static R clapDone() { return { DX[0] + FW - 62, DY + 5, 56, 20 }; }   // links SYNTH, rechts HUMAN
    static R done (int h) { return { DX[h] + FW - 118, DY + 202, 110, 26 }; }
    static R bankRow (int i) { return { DX[0] + 6, DY + 5 + (float) (i + 1) * 22.6f, FW - 12, 21.6f }; }   // -1 ist USER, ganz oben
    static R presetRow (int i) { return { DX[2] + 6, DY + 5 + (float) i * 22.6f, FW - 12, 21.6f }; }
    int fieldAt (P p) const { for (int h = 0; h < 3; ++h) if (field (h).contains (p)) return h; return -1; }
    bool hitTest (int x, int y) override { const P p ((float) x, (float) y); return head().contains (p) || fieldAt (p) >= 0; }
    void message (const String& a, const String& b, int f = -1) override { auto& m = says[f + 1]; m.a = a; m.b = b; m.until = Time::getMillisecondCounter() + 1700; }

    void tick() override
    {
        showUser(); const double ms = Time::getMillisecondCounterHiRes(), dt = jlimit (0.0, .1, (ms - lastMs) / 1000); lastMs = ms; time += (float) dt; s = proc.settings();
        for (int h = 0; h < 3; ++h) { age[h] += (float) dt; if (const int n = proc.hits[h].load(); n != seen[h]) { seen[h] = n; vel[h] = .4f + .6f * proc.force[h].load(); age[h] = 0; if (s.late[h] < .01) side[h] = ! side[h]; else flip[h] = true; } const float k = age[h] - (float) (s.late[h] * kLate); if (flip[h] && k >= 0) { flip[h] = false; side[h] = ! side[h]; } }
        for (int i = 0; i < 2; ++i) { const float l = proc.peak[i].exchange (0); lv[i] += (l - lv[i]) * (l > lv[i] ? .8f : .14f); } for (int i = 0; i < 6; ++i) vl[i] = jmax (vl[i] * std::exp ((float) -dt * 9), proc.voicePeak[i].exchange (0));
        const float want = proc.cow ? 1.0f : 0.0f; inside += jlimit ((float) -dt * 5, (float) dt * 5, want - inside); String sig; for (int h = 0; h < 3; ++h) for (double v : { (double) s.type[h], s.tune[h], s.decay[h], s.body[h], s.edge[h], s.level[h], s.late[h], (double) s.on[h] }) sig << String (v, 3) << ","; for (double v : { s.spread, s.hicut, s.snap, s.drive, s.comp, s.room, s.size, s.wide, s.trim, s.out }) sig << String (v, 3) << ",";
        if (sig != drawnFor && ms - waveMs > 90) { waveMs = ms; drawnFor = sig; wave(); }
        const auto m = getMouseXYRelative().toFloat(); setTooltip (grab >= 0 ? String() : tipAt (m)); over = grab < 0 && isMouseOver() ? undoAt (m) : -1; setMouseCursor (dragChip().contains (m) ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor);
    }
    String tipAt (P p) const
    {
        if (dragChip().contains (p)) return "Drag the hit into your project as a stereo 24 bit WAV"; if (hqChip().contains (p)) return "4 times oversampling for the cleanest highs, 2 times when off to save CPU. Bouncing and WAV files always get HQ"; if (cowChip().contains (p)) return "Cows on or off. Off shows the three waves in big. The sound stays the same"; if (undoAt (p) >= 0) return undoAt (p) ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (head().contains (p)) return p.x < HX + 410 && p.y < HY + 26 ? "The arrows step through the presets, the name opens all " + String (proc.numPresets()) + " and your own" : String();
        const int h = fieldAt (p); if (h < 0 || browser || menu >= 0) return {}; const String n = String (kSoundName[h]).toLowerCase(), key = MidiMessage::getMidiNoteName (kSoundKey[h], true, true, 3); if (typeChip (h).contains (p)) return "Pick the type of " + n;
        if (h == 0 && engineChip (0).contains (p)) return "Synth engine: tight electronic claps, like the classic drum machines"; if (h == 0 && engineChip (1).contains (p)) return "Human engine: every hand is its own person, with its own size, force and timing"; if (P (DX[h] + 330, DY + 20).getDistanceFrom (p) < 44 && p.y < DY + 36) return key + " plays only the " + n + ". C1 is the clap, D1 the snare, E1 the rim. All other keys play all three";
        if (overWave (p)) return "Drag sideways to let the " + n + " come a few milliseconds later, up and down for its level. Click to hear it alone"; return "Click to hear the " + n + " alone. On the keyboard it is " + key;
    }
    int over = -1; static R turnBox (int i) { return { HX + 418 + 40 * (float) i, HY + 2, 36, 24 }; } int undoAt (P p) const { for (int i = 0; i < 2; ++i) if (turnBox (i).expanded (2, 0).contains (p)) return i; return -1; }
    // UNDO und REDO: offener Bogen im eigenen Kaestchen, blass heisst, es gibt gerade nichts
    static void turnBack (Graphics& g, R r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? grey : slate) : Colour (0xff1f2823)); g.fillRoundedRectangle (r, 4); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f); g.setColour (can ? (hover ? dark : white) : grey.withAlpha (.45f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    bool overWave (P p) const { return p.y > (proc.cow ? 312.0f : 176.0f) && p.y < (proc.cow ? 366.0f : 326.0f); }
    // Dieselbe Rechnung wie im Ton: jeder Sound allein, ohne Raum
    void wave()
    {
        const double sr = 24000; auto q = s; q.room = 0; q.hq = false; for (auto& y : q.vary) y = 0; if (grab < 0) { double l = .05; for (int h = 0; h < 3; ++h) if (s.on[h]) l = jmax (l, lengthOf (h, s) * .55 + s.late[h] * kLate); span = (float) jlimit (.14, .8, l + (s.room > .02 ? .06 + .1 * s.size : 0)); }
        for (int h = 0; h < 3; ++h) { const auto b = proc.render (q, sr, span, h); const int n = b.getNumSamples(); for (int x = 0; x < (int) RQ; ++x) { float lo = 0, hi = 0; const int i1 = jmax (1, (int) ((float) (x + 1) / RQ * (float) n)); for (int i = jmin (i1 - 1, (int) ((float) x / RQ * (float) n)); i < i1; ++i) { const float y = (b.getSample (0, i) + b.getSample (1, i)) * .5f; lo = jmin (lo, y); hi = jmax (hi, y); } low[h][x] = lo; high[h][x] = hi; } }
    }

    //==========================================================================
    static void ring (Graphics& g, R r, Colour c, float w, float round) { g.setColour (c); g.drawRoundedRectangle (r.reduced (w * .5f), round, w); }
    static void lines (Graphics& g, R r) { g.setColour (Colours::black.withAlpha (.16f)); for (float y = r.getY(); y < r.getBottom(); y += 3) g.fillRect (r.getX(), y, r.getWidth(), 1.0f); }
    bool fresh (int i) const { return Time::getMillisecondCounter() < says[i].until; }
    void paint (Graphics& g) override
    {
        { Graphics::ScopedSaveState save (g); g.reduceClipRegion (head().toNearestInt()); g.setColour (dark); g.fillRect (head()); paintHead (g); lines (g, head()); }
        for (int h = 0; h < 3; ++h) { const auto r = field (h); if (! g.getClipBounds().toFloat().intersects (r)) continue; Graphics::ScopedSaveState save (g); g.reduceClipRegion (r.toNearestInt()); g.setColour (dark); g.fillRect (r); if (browser) paintBrowser (g, h); else if (menu == h) paintMenu (g, h); else { g.addTransform (AffineTransform::translation (DX[h], DY)); paintField (g, h); g.addTransform (AffineTransform::translation (-DX[h], -DY)); } lines (g, r); }
    }
    void paintHead (Graphics& g)
    {
        text (g, "<", HX + 10, HY + 20, dim, 24); text (g, ">", HX + 32, HY + 20, dim, 24); if (fresh (0)) { text (g, says[0].a, HX + 54, HY + 20, dim, 24); text (g, says[0].b, HX + 54 + (says[0].a.isEmpty() ? 0 : 10 + widthOf (pixel (24), says[0].a)), HY + 20, white, 24); } else text (g, proc.presetName + (proc.dirty ? "*" : ""), HX + 54, HY + 20, cream, 24);
        if (over >= 0) text (g, over ? "REDO" : "UNDO", HX + 400, HY + 20, white, 22, 2); for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.canRedo() : proc.canUndo());
        for (int i = 0; i < 2; ++i) { const float db = Decibels::gainToDecibels (lv[i], -100.0f), y = HY + 28 + (float) i * 11; text (g, i ? "R" : "L", HX + 10, y + 8, dim, 14); for (int j = 0; j < 28; ++j) { g.setColour (db > ((float) j - 28) * 1.6f ? (j > 20 ? hot : white) : unlit); g.fillRect (HX + 22 + (float) j * 7.4f, y, 5.8f, 8.0f); } }
        ring (g, dragChip(), frame, 1.6f, 5); text (g, "DRAG WAV", dragChip().getCentreX(), HY + 44, cream, 18, 1); if (s.hq) { g.setColour (hot); g.fillRoundedRectangle (hqChip(), 5); } else ring (g, hqChip(), frame, 1.6f, 5); text (g, "HQ", hqChip().getCentreX(), HY + 44, s.hq ? dark : dim, 18, 1);
        text (g, "COWS", HX + 392, HY + 44, cream, 20); const R k (HX + 450, HY + 31, 40, 16); g.setColour (proc.cow ? hot : slate); g.fillRoundedRectangle (k, 8); g.setColour (proc.cow ? dark : dim); g.fillEllipse (R (12, 12).withCentre ({ k.getX() + 8 + 24 * inside, k.getCentreY() }));
    }
    void paintField (Graphics& g, int h)   // Ursprung oben links im Display
    {
        const bool on = s.on[h], cow = proc.cow != 0; const Colour col = colours[h]; const float y = cow ? 201 : 118, zoom = cow ? 60 : 170, mx = cow ? 24 : 70, late = (float) (s.late[h] * kLate), x0 = RX + late / span * RQ, a = age[h] - late;
        if (cow) { cows::Now n; n.T = time; n.on = on || a < 1; n.vel = vel[h]; n.side = side[h]; n.age = a >= 0 ? a : 9; n.next = a < 0 ? -a : 9; cows::act (g, h, s, n, col); }
        static const float steps[] = { .01f, .02f, .05f, .1f, .2f }; float st = .2f; for (float q : steps) if (span / q <= 6) { st = q; break; } for (float t = 0; t < span; t += st) { const float x = RX + t / span * RQ; g.setColour (t > 0 ? Colour (0xff1f2823) : frame); g.fillRect (x - .8f, y - mx - 2, 1.6f, mx * 2 + 4); if (! cow && x < RX + RQ - 20) text (g, t > 0 ? String (roundToInt (t * 1000)) : "0 MS", x, 216, dim, 18, t > 0 ? 1 : 0); }
        g.setColour (on ? slate : Colour (0xff1f2823)); g.fillRect (RX, y - 1, RQ, 2.0f);
        Path p; p.startNewSubPath (RX, y); for (int x = 0; x < (int) RQ; ++x) p.lineTo (RX + (float) x, y - jmin (mx, high[h][x] * zoom)); for (int x = (int) RQ - 1; x >= 0; --x) p.lineTo (RX + (float) x, y - jmax (-mx, low[h][x] * zoom)); p.closeSubPath(); g.setColour (on ? col.withAlpha (.5f) : frame.withAlpha (.22f)); g.fillPath (p);
        if (a >= 0 && age[h] < span) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (RX, y - mx - 4, age[h] / span * RQ, mx * 2 + 8).toNearestInt()); g.setColour (col); g.fillPath (p); }
        g.setColour (dark); g.fillEllipse (R (14, 14).withCentre ({ x0, y })); g.setColour (on ? cream : edge); g.drawEllipse (R (14, 14).withCentre ({ x0, y }), 3.5f);
        // Stereo-Pegel dieses Sounds, hinter LEVEL gemessen
        g.setColour (dark); g.fillRect (334, 36, 38, 200); for (int i = 0; i < 2; ++i) { const float db = Decibels::gainToDecibels (vl[h * 2 + i], -100.0f); for (int j = 0; j < 25; ++j) { g.setColour (db > -46 + (float) j * 1.9f ? (j > 22 ? white : col) : unlit); g.fillRect (341 + (float) i * 12, 219 - (float) j * 7.3f, 9.0f, 5.0f); } }
        // Typ links, Taste und Name rechts, dazwischen kurz der Wert, den man gerade dreht
        const R t (10, 8, 104, 26); g.setColour (deep); g.fillRoundedRectangle (t, 4); ring (g, t, on ? col : frame, 1.8f, 4); text (g, proc.typeName (h, s.type[h] % 9), 20, 28, on ? cream : dim, 25); { Path k; k.addTriangle (94, 17, 106, 17, 100, 25); g.setColour (on ? col : dim); g.fillPath (k); }
        if (h == 0) for (int i = 0; i < 2; ++i) { const R r (10 + (float) i * 53, 39, 51, 21); const bool me = (s.type[0] >= kSynth) == (i == 1); g.setColour (me && on ? col : deep); g.fillRoundedRectangle (r, 4); if (! me) ring (g, r, slate, 1.4f, 4); text (g, i ? "HUMAN" : "SYNTH", r.getCentreX() + .5f, 55, me && on ? dark : dim, 19, 1); }
        text (g, kSoundName[h], 362, 28, on ? col : dim, 25, 2); text (g, MidiMessage::getMidiNoteName (kSoundKey[h], true, true, 3), 354 - widthOf (pixel (25), kSoundName[h]), 28, dim, 20, 2); if (fresh (h + 1)) text (g, says[h + 1].a + (says[h + 1].a.isEmpty() ? "" : " ") + says[h + 1].b, 206, 28, cream, 21, 1);
    }
    void paintMenu (Graphics& g, int h)
    {
        const Colour c = colours[h];
        if (h == 0)
        {
            for (int k = 0; k < 2; ++k) text (g, k ? "HUMAN" : "SYNTH", DX[0] + 14 + (float) k * 182, DY + 22, c, 22); g.setColour (c); g.fillRoundedRectangle (clapDone(), 4); text (g, "DONE", clapDone().getCentreX(), DY + 21, dark, 18, 1);
            for (int i = 0; i < 18; ++i) { const auto r = clapCell (i); const bool on = i == s.type[0]; g.setColour (on ? c : deep); g.fillRoundedRectangle (r, 4); text (g, kTypeNames[i < 9 ? 0 : 3][i % 9], r.getX() + 8, r.getY() + 17, on ? dark : cream, 22); text (g, about[i < 9 ? 0 : 3][i % 9], r.getRight() - 7, r.getY() + 16, on ? dark : grey, 15, 2); } return;
        }
        ring (g, field (h), c, 2, 5); for (int i = 0; i < 9; ++i) { const auto r = cell (h, i); const bool on = i == s.type[h] % 9; g.setColour (on ? c : deep); g.fillRoundedRectangle (r, 5); text (g, proc.typeName (h, i), r.getCentreX(), r.getY() + 25, on ? dark : cream, 25, 1); text (g, about[h == 0 && s.type[0] >= kSynth ? 3 : h][i], r.getCentreX(), r.getY() + 44, on ? dark : grey, 16, 1); }
        text (g, String (h ? kSoundName[h] : s.type[0] >= kSynth ? "HUMAN" : "SYNTH") + " TYPE", DX[h] + 12, DY + 221, c, 21); g.setColour (c); g.fillRoundedRectangle (done (h), 5); text (g, "DONE", done (h).getCentreX(), DY + 221, dark, 21, 1);
    }
    // Preset-Liste ueber alle drei Displays: links die Gruppen, in der Mitte die Presets, rechts, was drinsteckt
    void paintBrowser (Graphics& g, int h)
    {
        const bool own = proc.user.active;
        if (h == 0) for (int i = -1; i < proc.numBanks(); ++i) { const auto r = bankRow (i); if (i == bank) { g.setColour (slate); g.fillRoundedRectangle (r, 4); } text (g, i < 0 ? String ("USER") : proc.bankName (i), r.getX() + 8, r.getY() + 17, i == bank ? Colours::white : i < 0 ? cream : grey, 22); text (g, String (groupSize (i)), r.getRight() - 8, r.getY() + 17, dim, 20, 2); }
        else if (h == 2) { if (bank >= 0) for (int i = 0; i < proc.bankSize (bank); ++i) { const auto r = presetRow (i); const int k = proc.bankStart (bank) + i; const bool on = ! own && k == proc.presetIndex; if (on) { g.setColour (hot); g.fillRoundedRectangle (r, 4); } text (g, proc.presetTitle (k), r.getX() + 8, r.getY() + 17, on ? dark : white, 22); } }   // die eigenen zeichnet userpresets.h
        else
        {
            text (g, proc.presetName + (proc.dirty ? "*" : ""), DX[1] + 12, DY + 26, cream, 25); text (g, ! own ? String (proc.presetIndex + 1) + "/" + String (proc.numPresets()) : proc.user.by.isEmpty() ? String ("YOURS") : "BY " + proc.user.by, DX[1] + 12, DY + 46, dim, 20);
            for (int i = 0; i < 3; ++i) { const int k = order[i]; const float y = DY + 80 + (float) i * 27; text (g, kSoundName[k], DX[1] + 12, y, s.on[k] ? colours[k] : frame, 24); text (g, s.on[k] ? proc.typeName (k, s.type[k] % 9) : "ASLEEP", DX[1] + 96, y, s.on[k] ? cream : frame, 24); }
            text (g, "ARROW KEYS BROWSE", DX[1] + 12, DY + 220, dim.withAlpha (.7f), 18); g.setColour (hot); g.fillRoundedRectangle (done (1), 5); text (g, "DONE", done (1).getCentreX(), DY + 221, dark, 21, 1);
        }
    }

    //==========================================================================
    void load (int i) { proc.loadPreset (i); proc.audition(); bank = proc.bankOf (proc.presetIndex); for (auto& m : says) m.until = 0; }
    int groupSize (int b) const { return b < 0 ? (int) proc.user.entries().size() : proc.bankSize (b); }
    int chosenIn (int b) const { if (b < 0) return proc.user.current(); return ! proc.user.active && proc.bankOf (proc.presetIndex) == b ? proc.presetIndex - proc.bankStart (b) : -1; }
    void listAt() { bank = proc.user.active ? -1 : proc.bankOf (proc.presetIndex); }
    void step (int d) { proc.stepPreset (d); listAt(); for (auto& m : says) m.until = 0; }
    void showUser() { if (ed.userUi) ed.userUi->show (browser, bank < 0); }
    // Pfeiltasten in der offenen Liste. Eine Spalte: jeder Pfeil ein Preset weiter, am Rand in die naechste Gruppe, mit Shift gleich die ganze Gruppe. USER wird uebersprungen, solange es leer ist
    void go (int d, bool wholeGroup)
    {
        proc.user.refresh(); auto beside = [this] (int q) { int b = bank; do { b += q; if (b >= proc.numBanks()) b = -1; else if (b < -1) b = proc.numBanks() - 1; } while (groupSize (b) == 0); return b; };
        const int n = groupSize (bank), i = chosenIn (bank); int b = bank, to; if (wholeGroup || n == 0) { b = beside (d); to = 0; } else if (i < 0) to = d > 0 ? 0 : n - 1; else { to = i + d; if (to < 0) { b = beside (-1); to = groupSize (b) - 1; } else if (to >= n) { b = beside (1); to = 0; } }
        if (b < 0) { if (proc.user.loadEntry (to)) { proc.freshUser = false; proc.audition(); } if (ed.userUi) ed.userUi->show (true, false); } else load (proc.bankStart (b) + to); bank = b; showUser(); proc.settle();   // beim Betreten schlaegt der Baustein die richtige Seite auf
    }
    void mouseDown (const MouseEvent& e) override { pressed (e); showUser(); if (browser) ed.takeKeys(); }
    void pressed (const MouseEvent& e)
    {
        const auto p = e.position; grab = -1; moved = 0;
        if (head().contains (p)) { if (dragChip().contains (p)) { grab = 9; message ("DRAG WAV", "TO A TRACK"); } else if (hqChip().contains (p)) ed.toggle ("hq", "HQ", "4X", "2X"); else if (cowChip().contains (p)) ed.showCow (! proc.cow); else if (undoAt (p) >= 0) ed.undo (undoAt (p) == 1); else if (p.y < HY + 27) { if (p.x < HX + 27) step (-1); else if (p.x < HX + 50) step (1); else { browser = ! browser; menu = -1; listAt(); } } return; }
        const int h = fieldAt (p); if (h < 0) return;
        if (browser) { if (h == 0) { for (int i = -1; i < proc.numBanks(); ++i) if (bankRow (i).contains (p)) bank = i; } else if (h == 2 && bank >= 0) { for (int i = 0; i < proc.bankSize (bank); ++i) if (presetRow (i).contains (p)) load (proc.bankStart (bank) + i); } else if (h == 1 && done (1).expanded (4).contains (p)) browser = false; return; }
        if (menu == 0 && h == 0) { if (clapDone().expanded (4).contains (p)) menu = -1; else for (int i = 0; i < 18; ++i) if (clapCell (i).contains (p)) ed.setClap (i); return; }
        if (menu == h) { if (done (h).expanded (4).contains (p)) menu = -1; else for (int i = 0; i < 9; ++i) if (cell (h, i).contains (p)) ed.setType (h, i); return; } menu = -1;
        if (typeChip (h).contains (p)) { menu = h; return; } if (h == 0) for (int i = 0; i < 2; ++i) if (engineChip (i).contains (p)) { ed.setEngine (i); return; } if (! overWave (p)) { proc.hit (h); return; }
        grab = h; from[0] = proc.value (RumpProcessor::id (h, "Late")); from[1] = proc.value (RumpProcessor::id (h, "Level"));
    }
    // Punkt in der Welle ziehen: seitlich LATE, hoch und runter LEVEL
    void mouseDrag (const MouseEvent& e) override
    {
        const auto d = e.getOffsetFromDragStart().toFloat(); if (grab < 0) return; const float way = std::hypot (d.x, d.y);
        if (grab == 9) { if (way > 6) { grab = -1; const auto f = proc.writeWav(); if (f.existsAsFile()) { message ("WAV", "IN YOUR MUSIC FOLDER"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message ("WAV", "COULD NOT BE SAVED"); } return; }
        if (moved == 0) { if (way < 4) return; moved = std::abs (d.x) > std::abs (d.y) ? 1 : 2; held = proc.apvts.getParameter (RumpProcessor::id (grab, moved == 1 ? "Late" : "Level")); held->beginChangeGesture(); }
        held->setValueNotifyingHost (jlimit (0.0f, 1.0f, moved == 1 ? from[0] + d.x / RQ * span / (float) kLate : from[1] - d.y / 90)); proc.dirty = true; message (moved == 1 ? "LATE" : "LEVEL", ed.tell (RumpProcessor::id (grab, moved == 1 ? "Late" : "Level")), grab);
    }
    void mouseUp (const MouseEvent&) override { if (held) held->endChangeGesture(); held = nullptr; if (grab >= 0 && grab < 3) { if (moved) proc.audition(); else proc.hit (grab); drawnFor.clear(); } grab = -1; }

    RumpEditor& ed; RumpProcessor& proc; Settings s; struct Said { String a, b; uint32 until = 0; } says[4]; double lastMs = 0, waveMs = 0; float time = 0, span = .4f, inside = 1, age[3] { 9, 9, 9 }, vel[3] { 1, 1, 1 }, lv[2] {}, vl[6] {}, from[2] {}, low[3][(int) RQ] {}, high[3][(int) RQ] {}; int seen[3] {}, grab = -1, moved = 0, menu = -1, bank = 0; bool side[3] {}, flip[3] {}, browser = false; String drawnFor; RangedAudioParameter* held = nullptr;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
RumpEditor::RumpEditor (RumpProcessor& p) : CowEditor (p, 844, "RUMP-SHOT", "KISS MY BACKBEAT", { PIC (metall), PIC (holz), PIC (fell), PIC (an) })
{
    if (proc.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), { 0, 0, W, 380 });
    {   // Eigene Presets: Namen und Formular im mittleren Display, SAVE, FOLDER und DELETE im rechten
        userUi = std::make_unique<copycow::UserPresetsUi> (proc.user, pixelFace()); auto& u = *userUi; place (u, { 40, 134, 1200, 236 }); u.list = { DX[2] - 40 + 6, 5, FW - 12, 226 }; u.columns = 1; u.barRight = DX[1] - 40 + 12 + 256; u.barY = 164; u.dropArea = { DX[2] - 40, 0, FW, FH }; u.noteArea = { DX[1] - 40, 0, FW, FH };
        u.dark = dark; u.night = Colour (0xff1c2520); u.plum = Colour (0xff1a221e); u.purple = slate; u.violet = edge; u.mint = white; u.pink = u.rose = hot; u.yellow = Colours::white; u.pale = grey; u.coloured(); u.resized(); dropTo = &u;
        u.isDirty = [this] { return proc.dirty; }; u.openUser = [this] { stage->browser = true; stage->menu = -1; stage->bank = -1; stage->showUser(); };
        u.changed = [this] { proc.settle(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); if (std::exchange (proc.freshUser, false)) proc.audition(); stage->repaint(); if (stage->browser && ! userUi->formOpen()) takeKeys(); };
    }
    auto put = [this] (const String& id, const char* label, float kx, float ky, float r, float font, const String& tip, int field = -1) { addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, r, ky + (r > 25 ? 43.0f : 41.0f), font, field >= 0 || id != "dice" ? label : "RANDOM WHAT", tip }); specs.back().field = field; };
    for (int h : order)
    {
        const float q = PX[h]; const String n = String (kSoundName[h]).toLowerCase(); auto one = [&] (const char* what, const char* label, float dx, float y, const String& tip) { put (RumpProcessor::id (h, what), label, q + dx, y, 24, String (label) == "SPREAD" ? 16.0f : 18.0f, tip, h); };
        addKnob ({ [] { return String(); }, [h] { return RumpProcessor::id (h, "Type"); }, q + 76, 500, 42, 562, 18, String (kSoundName[h]) + " TYPE", "Type of " + n + ". Turn it or click for the next one. Click its name in the display to see all " + (h ? "nine" : "eighteen") }); { auto& z = specs.back(); z.strip = ImageCache::getFromMemory (BinaryData::nase_png, BinaryData::nase_pngSize); z.steps = 9; z.half = 42; z.field = h; z.next = [this, h] { setType (h, (proc.pick (RumpProcessor::id (h, "Type")) + 1) % 9); }; }
        one ("Tune", "TUNE", 176, 452, "Pitch of the " + n + ". The middle is the original tuning"); one ("Decay", "DECAY", 236, 452, "How long the " + n + " rings");
        one (RumpProcessor::bodyId (h), h == 0 ? "HANDS" : h == 1 ? "BODY" : "WIRES", 296, 452, h == 0 ? "How many hands clap, from one to eight. The CROWD goes up to 32" : h == 1 ? "Left: thin, mostly stick. Right: full and woody" : "Left: only the skin of the drum. Right: lots of snare wires");
        one (RumpProcessor::edgeId (h), h == 0 ? "LOOSE" : h == 1 ? "CLICK" : "CRACK", 356, 452, h == 0 ? "How loose the hands clap. Far left all of them hit at once, to the right they fall apart" : h == 1 ? "How hard the stick hits" : "How hard the stick hits the skin");
        one ("Vary", "VARY", 176, 552, h ? "Every hit comes out a little different. 0 is always the same" : "Every clap comes from slightly different hands: other timing, size and force. 0 is always the same clap");
        if (h == 0) one ("Spread", "SPREAD", 236, 552, "Places the hands in the stereo field, some left, some right. 0 is all in the middle. Nothing gets lost in mono"); else if (h == 1) one ("Late", "LATE", 236, 552, "Moves the whole rim a few milliseconds behind the others. Far left is right on the hit"); else one ("Cut", "HI CUT", 236, 552, "Takes the highs off the snare, from bright on the right to dark and dull on the left. Far right is off");
        one ("Level", "LEVEL", 296, 552, "How loud the " + n + " is"); addPress (Rectangle<int> (58, 58).withCentre ({ (int) q + 356, 552 }), String (kSoundName[h]) + " ON", [this, h] { mute (h); }, "Wakes the " + n + " up or sends it to sleep");
    }
    put ("snap", "SNAP", 76, 706, 28, 21, "Sharpens the very start, so the hit cuts through. 0 is off"); put ("drive", "DRIVE", 161, 706, 28, 21, "Overdrives all three together, that melts them into one sound. 0 is clean"); put ("comp", "COMP", 246, 706, 28, 21, "Glues the stack and pulls up what comes after the hit. 0 is off");
    put ("room", "ROOM", 358, 706, 28, 21, "How much room you hear around the hit. 0 is dry"); put ("size", "SIZE", 441, 706, 28, 21, "From a small tiled milking parlour to a huge barn"); put ("wide", "WIDE", 614, 706, 28, 21, "Adds a second, slightly different hit: one left, one right. The clap gets the widest, the rim stays close to the middle. Stays intact in mono");
    put ("dice", "WHAT", 744, 706, 28, 21, "What RANDOM is aiming for: ANY, CLEAN, TIGHT, BIG, DIRTY, ODD or SIMILAR to what you have now"); specs.back().snap = kDice - 1; put ("level", "LEVEL", 1040, 706, 28, 21, "Final volume. Presets and RANDOM leave it alone");
    addPress ({ 490, 656, 76, 90 }, "GATE", [this] { toggle ("gate", "GATE"); proc.dirty = true; proc.audition(); }, "On: the room slams shut right after the hit, like on eighties records. Off: it fades out naturally");
    addPress ({ 859, 675, 62, 62 }, "RANDOM", [this] { proc.randomise(); flash = 7; stage->browser = false; stage->menu = -1; proc.audition(); }, "A new hit every time. WHAT sets the direction");
    addPress ({ 1134, 668, 76, 76 }, "HIT", [this] { held = true; proc.hit(); }, "Plays the hit, all three together", [this] { held = false; });
    finish(); attachLamp (updates, "rump-shot"); attachHood (hood); updates.useHood (hood); addMouseListener (this, true); proc.rest();
}
RumpEditor::~RumpEditor() { removeMouseListener (this); }
void RumpEditor::takeKeys() { listKeys = true; if (isShowing() && ! userUi->formOpen() && ! hasKeyboardFocus (false)) grabKeyboardFocus(); }
bool RumpEditor::keyPressed (const KeyPress& k)
{
    if (stage == nullptr || ! stage->browser || userUi->formOpen() || arrows.selected() != nullptr) return false;   // ein gewaehlter Regler geht vor
    const auto m = k.getModifiers(); if (m.isCommandDown() || m.isCtrlDown() || m.isAltDown()) return false; auto is = [&k] (int code) { return k.isKeyCode (code); };
    const int d = is (KeyPress::rightKey) || is (KeyPress::downKey) ? 1 : is (KeyPress::leftKey) || is (KeyPress::upKey) ? -1 : 0; const bool shut = is (KeyPress::escapeKey) || is (KeyPress::returnKey);
    if (d == 0 && ! shut) return false; if (userUi->asking()) { if (is (KeyPress::escapeKey)) userUi->press (copycow::UserPresetsUi::keep); return true; }   // DELETE fragt gerade
    if (shut) { stage->browser = false; stage->showUser(); } else stage->go (d, m.isShiftDown()); return true;
}
void RumpEditor::setType (int h, int i) { proc.setParam (RumpProcessor::id (h, "Type"), (float) i); proc.setParam (RumpProcessor::id (h, "On"), 1); proc.dirty = true; stage->message ({}, proc.typeName (h, i), h); proc.audition (h); }
void RumpEditor::setEngine (int human) { if (human == (proc.on ("clapEngine") ? 1 : 0)) return; proc.setParam ("clapEngine", (float) human); proc.setParam ("clapOn", 1); proc.dirty = true; stage->message ({}, human ? "HUMAN" : "SYNTH", 0); proc.audition (0); }
void RumpEditor::setClap (int i) { proc.setParam ("clapEngine", i < 9 ? 0.0f : 1.0f); setType (0, i % 9); }
void RumpEditor::mute (int h) { const auto id = RumpProcessor::id (h, "On"); const bool now = ! proc.on (id); proc.setParam (id, now ? 1.0f : 0.0f); proc.dirty = true; stage->message ({}, now ? "AWAKE" : "ASLEEP", h); if (now) proc.audition (h); }
void RumpEditor::showCow (bool on) { proc.cow = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", proc.cow); a.saveIfNeeded(); say ("COWS", on ? "ARE BACK" : "ARE OUT"); }
void RumpEditor::toggle (const String& id, const String& name, const String& on, const String& off) { const bool now = ! proc.on (id); proc.setParam (id, now ? 1.0f : 0.0f); say (name, now ? on : off); }
void RumpEditor::undo (bool redo) { if (wheelAt != 0) proc.settle(); wheelAt = 0; const bool ok = proc.undo (redo); if (stage->browser) stage->listAt(); say (redo ? "REDO" : "UNDO", ok ? "DONE" : "NOTHING LEFT"); }
String RumpEditor::knobText (int i) const { return tell (specs[(size_t) i].id()); }
// Nach dem Loslassen eine Kostprobe, bei WHAT und LEVEL nicht
void RumpEditor::released (int i) { const auto id = specs[(size_t) i].id(); if (id == "dice" || id == "level") return; const int f = specs[(size_t) i].field; proc.audition (specs[(size_t) i].steps > 0 ? f : -1); }
// Pfeiltasten: schnelles Tippen ist ein Schritt im UNDO, danach eine Kostprobe. TUNE geht in Halbtoenen, mit Shift in Zehnteln
void RumpEditor::keyed (int i) { wheelAt = Time::getMillisecondCounter(); lastKeyed = i; }
float RumpEditor::knobStep (int i) const { return specs[(size_t) i].id().endsWith ("Tune") ? 1.0f / 24 : 0.01f; }
int RumpEditor::lights() const { int n = 0; for (int h = 0; h < 3; ++h) n = n * 18 + proc.pick (RumpProcessor::id (h, "Type")) * 2 + (proc.on (RumpProcessor::id (h, "On")) ? 1 : 0); return n * 2 + (proc.on ("gate") ? 1 : 0); }
void RumpEditor::paintPanel (Graphics& g)
{
    auto at = [] (float x, float y, float r) { return Rectangle<float> (2 * r, 2 * r).withCentre ({ x, y }); };
    for (int h = 0; h < 3; ++h)
    {
        handText (g, kSoundName[h], PX[h] + 14, 417, 26, 0, colours[h], .6f); handText (g, "TYPE", PX[h] + 76, 562, 18, 1, cream); handText (g, "ON", PX[h] + 356, 593, 18, 1, cream); const bool on = proc.on (RumpProcessor::id (h, "On")); if (on) light (g, at (PX[h] + 356, 552, 29), 1, true, 12, colours[h]);
        for (int i = 0; i < 9; ++i) { const auto d = dot (h, i); const bool me = i == proc.pick (RumpProcessor::id (h, "Type")); if (me && on) { ColourGradient q (colours[h].withAlpha (.6f), d, colours[h].withAlpha (0.0f), d.translated (11, 0), true); g.setGradientFill (q); g.fillEllipse (at (d.x, d.y, 11)); } g.setColour (me ? (on ? colours[h] : colours[h].withMultipliedBrightness (.4f)) : Colour (0xff0b100d)); g.fillEllipse (at (d.x, d.y, 3.5f)); }
    }
    if (proc.on ("gate")) light (g, { 490, 652, 76, 100 }, 1, false, 0);
    struct Sign { const char* t; float x; }; for (auto& t : { Sign { "PUNCH", 38 }, { "ROOM", 322 }, { "LUCK", 688 }, { "OUTPUT", 988 } }) tag (g, t.t, t.x, 654); for (auto& t : { Sign { "GATE", 528 }, { "RANDOM", 890 }, { "HIT", 1172 } }) handText (g, t.t, t.x, t.x > 1100 ? 754.0f : 749.0f, 21, 1, cream);
    if (flash > 0) light (g, at (890, 706, 31), 1, true, 12); light (g, at (1172, 706, 38), glow, true, 14);
}
void RumpEditor::tickPanel()
{
    if (listKeys && ! stage->browser) { listKeys = false; if (arrows.selected() == nullptr && hasKeyboardFocus (false)) { giveAwayKeyboardFocus(); unfocusAllComponents(); } }   // Liste zu: Tasten wieder an die DAW
    if (const int n = proc.struck.load(); n != struckSeen) { struckSeen = n; glow = 1; } else glow = held ? 1 : jmax (0.0f, glow - .17f); if (std::abs (glow - glowSeen) > .01f) { glowSeen = glow; redraw ({ 1110, 645, 124, 124 }); }
    if (busy && ! ModifierKeys::currentModifiers.isAnyMouseButtonDown() && ! ModifierKeys::getCurrentModifiersRealtime().isAnyMouseButtonDown()) { busy = false; proc.settle(); } if (wheelAt != 0 && Time::getMillisecondCounter() - wheelAt > 600) { wheelAt = 0; proc.settle(); if (lastKeyed >= 0) released (lastKeyed); lastKeyed = -1; } if (! busy && wheelAt == 0) proc.rest();
}
