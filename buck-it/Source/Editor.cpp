#include "Editor.h"
using namespace cowui;
using namespace buck;

namespace
{
constexpr float pi = MathConstants<float>::pi;
// Eine Farbe je Schaltung
const Colour circuitColour[kCircuits] = { Colour (0xff7dffe6), Colour (0xffffe45c), Colour (0xffff3d8b), Colour (0xffb79bff), Colour (0xffff9d3d), Colour (0xffd8d2c0), Colour (0xff8cff9d), Colour (0xff6fb7ff) };
const char* const circuitTip[kCircuits] = { "A real drum: short and dry, with beater and skin", "The tight knock of the 909", "Folded and clipped, for peak time", "Three oscillators bend each other, from dry thud to clang", "A stretched rubber band, the pitch snaps back and wobbles", "Soft start, a bit of tape and crackle", "The ringing circuit of the 808, long and round", "Drier and harder than MOO, like the second kick in TRI-MOO" };
const Colour dim (0xff8f84c4), frame (0xff5a4f94);
const char* const eqIds[3] = { "eqLow", "eqMid", "eqHigh" }; const char* const eqNames[3] = { "LOW", "MID", "HIGH" };
Point<float> ring (int i, float r) { const float a = degreesToRadians (-105.0f + 30.0f * (float) i); return { 210 + r * std::sin (a), 572 - r * std::cos (a) }; }
String msText (double s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 2) + " S"; }
String dBText (double g) { return (g > .05 ? "+" : "") + String (std::abs (g) < .05 ? 0.0 : g, 1) + " DB"; }
String hzText (float f) { return f < 1000 ? String (roundToInt (f)) + " HZ" : String (f / 1000, 1) + " KHZ"; }
const char* const diceTip[kDice] = { "Anything goes, mostly clean", "Clean and punchy, no overdrive", "Short and tight", "Long and round, more low end", "Like a real drum", "Driven and dirty", "The strange ones", "The kick you have, a little different" };
Point<float> diceLamp (int i) { return { 596 + 84.0f * (float) (i / 4), 752 + 25.0f * (float) (i % 4) }; }
// Namen stehen 12 Pixel neben der Lampe, die beiden oberen darueber
Point<float> circuitName (int i) { const auto a = ring (i, 100); return i == 3 ? Point<float> (202, a.y - 28) : i == 4 ? Point<float> (218, a.y - 28) : a + Point<float> (i > 4 ? 20.0f : -20.0f, i == 2 || i == 5 ? -6.0f : 0.0f); }
float ease (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
}

String BuckEditor::tell (const Settings& s, int k, double note)
{
    const float x = s.v[(size_t) k]; const String off = x < .01f ? "OFF" : String (roundToInt (x * 100)) + "%";
    switch (k)
    {
        case Tune: { const int r = roundToInt (note), c = roundToInt ((note - r) * 100); return MidiMessage::getMidiNoteName (r, true, true, 3) + (c ? (c > 0 ? " +" : " ") + String (c) + " CT" : "") + " " + String (noteHz (note), 1) + " HZ"; }
        case Sweep: return x < .01f ? String ("OFF") : "+" + String (roundToInt (sweepAt (0, sweepSemis (x), 1, 0, s.circuit))) + " SEMI";
        case Decay: return msText (decaySeconds (x, s.circuit)); case Snap: return msText (snapSeconds (x)); case Hold: return x < .02f ? String ("OFF") : msText (holdSeconds (x));
        case Attack: { const int q = roundToInt (x * 200 - 100); return std::abs (q) < 2 ? String ("NEUTRAL") : (q > 0 ? "HARDER " : "SOFTER ") + String (std::abs (q)) + "%"; }
        case Shape: return String (kShapeNames[s.circuit]) + " " + String (roundToInt (x * 100)) + "%"; default: return off;
    }
}

//==============================================================================
// Links stampft die Kuh, in der Mitte steht die Kick mit ihrer Tonhoehe, rechts der EQ
struct BuckEditor::Stage : Screen, SettableTooltipClient
{
    using P = Point<float>; static constexpr float END = 640, EX = 664, EW = 320; static constexpr int N = 480, B = 107;   // Mitte: Welle bis END, rechts der EQ
    Stage (BuckEditor& e) : Screen (e.proc, 250), ed (e), proc (e.proc), fft (12), window (4096, dsp::WindowingFunction<float>::hann) { s = proc.settings(); seen = proc.hits.load(); inside = proc.cow ? 1.0f : 0.0f; layout(); }
    // Ohne Kuh bekommt die Welle den ganzen Platz
    void layout() { GX = 22 + 214 * ease (inside); GW = END - GX; }

    //==========================================================================
    float tx (double t) const { return GX + GW * (float) std::pow (jlimit (0.0, 1.0, t / 2), .45); }          // Zeitachse gestaucht, damit der Anschlag Platz hat
    double xt (float x) const { return 2 * std::pow (jmax (0.0, (double) (x - GX) / GW), 1 / .45); }
    static float ny (double n) { return 200 - (float) (n - 24) * 1.75f; }
    static float fx (double f) { return EX + EW * (float) (std::log (f / 30) / std::log (16000.0 / 30)); }
    static double xf (float x) { return 30 * std::pow (16000.0 / 30, (double) (x - EX) / EW); }
    static float ey (double d) { return 122 - (float) d * 4.6f; }
    double semis (double t) const { return note + (real() ? realSemis (t) : sweepAt (t, sweepSemis (s.v[Sweep]), snapSeconds (s.v[Snap]), s.v[Shape], s.circuit)); }
    // Gemessene Kurve, mit denselben Umrechnungen wie im Klang
    const Curve* real() const { return curveOf (s); }
    double realSemis (double t) const { const auto& q = *real(); int i = 0; return follow (q.p, q.np, t * 1000 * snapSeconds (q.snap) / snapSeconds (s.v[Snap]), i) * sweepSemis (s.v[Sweep]) / sweepSemis (q.sweep); }
    double ends() const { return jmin (1.85, holdSeconds (s.v[Hold]) + decaySeconds (s.v[Decay], s.circuit) * (s.circuit == Moo ? .62 : .8)); }
    P handle (int i) const { const double t = i ? ends() : jlimit (.0012, .04, snapSeconds (s.v[Snap]) * .14); return { tx (t), jmax (44.0f, ny (semis (t))) }; }
    P eqHandle (int i) const { return { fx (i == 0 ? 46 : i == 1 ? s.midHz : 9500), ey (i == 0 ? s.low : i == 1 ? s.mid : s.high) }; }
    Colour col() const { return circuitColour[s.circuit]; }
    static constexpr float chipY = 221;
    static Rectangle<float> veloChip() { return { 306, chipY, 54, 23 }; } static Rectangle<float> keysChip() { return { 372, chipY, 54, 23 }; } static Rectangle<float> dragChip() { return { 440, chipY, 88, 23 }; } static Rectangle<float> hqChip() { return { END - 106, 9, 106, 23 }; } static Rectangle<float> cowChip() { return { 8, 219, 76, 26 }; } static Rectangle<float> eqChip() { return { EX, 9, 40, 23 }; }

    //==========================================================================
    bool tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(), dt = jlimit (0.0, .1, (ms - lastMs) / 1000); lastMs = ms; time += (float) dt; age += dt; s = proc.settings(); note = proc.shownNote(); const float want = proc.cow ? 1.0f : 0.0f; if (std::abs (inside - want) > .001f) { inside = want > inside ? jmin (want, inside + (float) dt * 2.4f) : jmax (want, inside - (float) dt * 2.4f); layout(); }
        if (const int h = proc.hits.load(); h != seen) { seen = h; age = 0; } String sig; for (auto v : s.v) sig << String (v, 4) << ","; sig << s.circuit << "," << String (note, 2);
        if (sig != drawnFor && ms - waveMs > 60) { waveMs = ms; drawnFor = sig; wave(); } spectrum();
        const auto m = getMouseXYRelative().toFloat(); setTooltip (browser ? String() : tipAt (m)); setMouseCursor (dragChip().contains (m) ? MouseCursor::DraggingHandCursor : MouseCursor::PointingHandCursor); over = browser ? -1 : isMouseOver() ? turnAt (m) : -1;
        // Nur neu zeichnen, wenn sich etwas bewegt: nach einem Schlag jedes Bild, die ruhig stehende Kuh halb so oft, sonst nur bei Aenderungen
        bool move = age < 2.6 || (proc.cow && age < 4) || std::abs (inside - want) > .0001f || Time::getMillisecondCounter() < msgUntil + 100 || grab >= 0; for (auto b : bars) move = move || b > 0;
        String key; key << sig << s.low << "," << s.mid << "," << s.midHz << "," << s.high << (s.eq ? "e" : "") << (s.hq ? "h" : "") << (proc.keysOn() ? "k" : "") << (proc.veloOn() ? "v" : "") << over << (proc.history.canUndo() ? "u" : "") << (proc.history.canRedo() ? "r" : "") << proc.presetName << (proc.dirty ? "*" : "") << (browser ? "b" : "") << waveMs; if (key != painted) { painted = key; move = true; }
        return move || (proc.cow && ! browser && (++frames & 1) == 0);
    }
    String tipAt (P p) const
    {
        if (veloChip().contains (p)) return "Velocity. On: soft notes are quieter and cleaner. Off: every note hits at full strength";
        if (keysChip().contains (p)) return "Your notes set the pitch, overlapping notes glide. Off: every note plays TUNE"; if (dragChip().contains (p)) return "Drag this kick into your project as a 24 bit WAV"; if (hqChip().contains (p)) return "Quality. WHOLE is the normal sound, CREAM has the finest highs and needs more CPU. WAV files are always finer than both"; if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (eqChip().contains (p)) return "Equalizer on or off";
        if (cowChip().contains (p)) return "Sends the cow out, or back in. The wave gets the space"; if (p.y < 36) return {}; if (proc.cow && p.x < 222) return "Kick it"; if (p.x > GX && p.x < END && p.y < 214) return p.getDistanceFrom (handle (0)) < p.getDistanceFrom (handle (1)) ? "Drag the left point: SNAP and SWEEP. Click to kick" : "Drag the right point: DECAY and TUNE. Click to kick"; if (p.x > EX) return "Drag the points, double click resets"; return {};
    }
    void wave()
    {
        const double sr = 24000; const auto x = proc.renderKick (sr, 2, 2.05, true); const int n = (int) x.size();
        auto at = [sr] (int i) { return (int) (2 * std::pow ((double) i / N, 1 / .45) * sr); }; for (int i = 0; i <= N; ++i) { const int a = at (i), b = jmax (a + 1, at (i + 1)); float lo = 0, hi = 0; for (int k = a; k < b && k < n; ++k) { lo = jmin (lo, x[(size_t) k]); hi = jmax (hi, x[(size_t) k]); } low[i] = lo; high[i] = hi; }
    }
    void spectrum()
    {
        const int at = proc.scopeAt.load(); float top = 0; for (int i = 0; i < 4096; ++i) { const float v = proc.scope[(size_t) ((at + i) & 4095)].load (std::memory_order_relaxed); data[i] = v; top = jmax (top, std::abs (v)); } if (at == scopeSeen || top < 1.0e-4f) { for (auto& b : bars) b = jmax (0.0f, b - 6.0f); scopeSeen = at; return; } scopeSeen = at;
        window.multiplyWithWindowingTable (data, 4096); std::fill (data + 4096, data + 8192, 0.0f); fft.performFrequencyOnlyForwardTransform (data); const double bin = proc.rate.load() / 4096;
        for (int i = 0; i < B; ++i) { const double f = xf (EX + (float) i * 3), b = f / bin; const int j = jlimit (0, 2046, (int) b); const double m = data[j] + (data[j + 1] - data[j]) * (b - j), g = 20 * std::log10 (m / 1024 + 1.0e-7) + std::log2 (f / 60) * 3; const float want = jlimit (0.0f, 166.0f, (float) (g + 66) * 2.3f); bars[i] = want > bars[i] ? bars[i] + (want - bars[i]) * .6f : bars[i] + (want - bars[i]) * .2f; }
    }

    //==========================================================================
    void chip (Graphics& g, Rectangle<float> r, const String& t, bool on, Colour off, float size) const { if (on) { g.setColour (col()); g.fillRoundedRectangle (r, 5); } else { g.setColour (frame); g.drawRoundedRectangle (r.reduced (1), 5, 2); } text (g, t, r.getCentreX(), r.getY() + 17.5f, on ? dark : off, size, 1); }
    void dot (Graphics& g, P p) const { g.setColour (dark); g.fillEllipse (Rectangle<float> (14, 14).withCentre (p)); g.setColour (cream); g.drawEllipse (Rectangle<float> (14, 14).withCentre (p), 3.5f); }
    static void line (Graphics& g, const Path& p, float w) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    void paintMain (Graphics& g) override
    {
        if (inside > .001f) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (3, 34, (int) (GX - 3), 213); g.addTransform (AffineTransform::translation (-(1 - ease (inside)) * 236, 0)); cow (g); } const Colour c = col();
        // Kleiner Schalter fuer Leute ohne Humor
        { const auto k = cowChip(); g.setColour (dark); g.fillRoundedRectangle (k, 6); const Rectangle<float> t (k.getX() + 2, k.getY() + 5, 30, 16); if (proc.cow) { g.setColour (c); g.fillRoundedRectangle (t, 8); } else { g.setColour (frame); g.drawRoundedRectangle (t.reduced (1), 7, 2); } g.setColour (proc.cow ? dark : dim); g.fillEllipse (Rectangle<float> (10, 10).withCentre ({ t.getX() + 8 + 14 * ease (inside), t.getCentreY() })); text (g, "COW", t.getRight() + 6, 238, proc.cow ? cream : dim, 19); }
        // Kick: Wellenform als Flaeche, Tonhoehe als Linie
        Path area; for (int i = 0; i <= N; ++i) { const P q (GX + GW * (float) i / N, 122 - high[i] * 74); if (i) area.lineTo (q); else area.startNewSubPath (q); } for (int i = N; i >= 0; --i) area.lineTo (GX + GW * (float) i / N, 122 - low[i] * 74); area.closeSubPath(); g.setColour (c.withAlpha (.26f)); g.fillPath (area);
        if (age < 2) { Graphics::ScopedSaveState save (g); g.reduceClipRegion ((int) GX, 34, jmax (0, (int) (tx (age) - GX)), 186); g.setColour (c.withAlpha (.45f * jlimit (0.0f, 1.0f, 1.4f - (float) age * 1.6f))); g.fillPath (area); }
        const double end = ends(); { Path p; bool first = true; for (float x = GX; x <= tx (end); x += 1.5f) { const P q (x, jmax (38.0f, ny (semis (xt (x))))); if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } g.setColour (cream); line (g, p, 3.5f); } for (int i = 0; i < 2; ++i) dot (g, handle (i));
        text (g, msText (end), END, 238, dim, 19, 2); chip (g, veloChip(), "VELO", proc.veloOn(), dim, 20); chip (g, keysChip(), "KEYS", proc.keysOn(), dim, 20); chip (g, dragChip(), "DRAG WAV", false, cream, 19); { const bool fine = proc.value ("hq") > .5f; const auto k = hqChip(); text (g, "QUALITY", k.getX(), 27, dim, 17); text (g, fine ? "CREAM" : "WHOLE", k.getRight(), 28, fine ? c : cream, 22, 2); }
        // EQ
        g.setColour (Colour (0xff3b2f78)); g.fillRect (EX, 121.0f, EW, 2.0f); { Path p; p.startNewSubPath (EX, 206); for (int i = 0; i < B; ++i) p.lineTo (EX + (float) i * 3, 206 - bars[i]); p.lineTo (EX + EW, 206); p.closeSubPath(); g.setColour (c.withAlpha (.22f)); g.fillPath (p); }
        { Tone t; t.set (s, 384000); Path p; for (int i = 0; i <= (int) EW / 2; ++i) { const float x = EX + (float) i * 2; const P q (x, jlimit (38.0f, 206.0f, ey (t.dB (xf (x), 384000)))); if (i) p.lineTo (q); else p.startNewSubPath (q); } g.setColour (s.eq ? c : frame); line (g, p, 3.5f); }
        const float gains[3] = { s.low, s.mid, s.high }; for (int i = 0; i < 3; ++i) { const auto p = eqHandle (i); if (s.eq) dot (g, p); else { g.setColour (cream.withAlpha (.45f)); g.drawEllipse (Rectangle<float> (14, 14).withCentre (p), 3.5f); } text (g, eqNames[i], p.x, 238, s.eq && std::abs (gains[i]) > .05f ? cream : dim, 19, 1); }
        chip (g, eqChip(), "EQ", s.eq, dim, 20); const float right = turnBox (0).getX() - 18; header (g, right, right - EX - 48, over < 0 ? "TUNE " + tell (s, Tune, note) : over ? String ("REDO") : String ("UNDO"), over < 0 ? pale : mint); turns (g, over);
    }

    // Kuh von der Seite, nur ein Ausschnitt: Bauch, Vorderbein und das Hinterbein, das auf jeden Schlag nach unten tritt.
    // SWEEP = wie hoch der Huf kommt, TUNE = Groesse, SHAPE = Spitze, DRIVE = zackige Sohle, COMP = platt, BOOM = Ringe im Boden, RUMBLE = der Boden rollt
    void cow (Graphics& g) const
    {
        const float GY = 205, t = (float) age, T = time; const bool idle = t > 3; const Colour c = col(); const auto& v = s.v; const float hit = idle ? 0 : std::exp (-t * 14), am = idle ? 0 : (float) levelAt (t, holdSeconds (v[Hold]), decaySeconds (v[Decay], s.circuit), s.circuit), du = 1 - .85f * (t < 3 ? std::exp (-t / .13f) : 0);
        const float h = 20 + v[Sweep] * 40, rest = 20 + std::sin (T * 1.7f) * 2, lift = idle ? rest : t < .55f ? h * ease ((t - .09f) / .2f) : h + (rest - h) * ease ((t - .55f) / .8f), by = hit * 4; g.reduceClipRegion (3, 34, 229, 213);
        auto tint = [&] (const Path& p, float a, const AffineTransform& m = {}) { g.setColour (dark); g.fillPath (p, m); g.setColour (c.withAlpha (a)); g.fillPath (p, m); }; auto stroke = [&] (const Path& p, float w = 4, const AffineTransform& m = {}) { g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded), m); };
        { Path p; for (float x = 6; x <= 226; x += 3) { const P q (x, GY + 2 + v[Rumble] * du * 8 * jmin (1.0f, (x - 4) / 30, (226 - x) / 30) * std::sin (x * .1f - T * 7)); if (x < 7) p.startNewSubPath (q); else p.lineTo (q); } stroke (p); }
        if (v[Boom] > .01f && ! idle) for (int i = 0; i < 3; ++i) { const float q = (t - (float) i * .09f) / (.35f + v[Boom] * .5f); if (q <= 0 || q >= 1) continue; Path p; p.addCentredArc (88, GY + 6, 22 + q * (30 + v[Boom] * 40), 6 + q * 32, 0, pi / 2 + .15f, pi * 1.5f - .15f, true); g.setColour (c.withAlpha ((1 - q) * jmin (1.0f, .3f + v[Boom]))); line (g, p, 3); }
        // Hinterteil, Schwanz und Bauch mit Fleck, federt beim Tritt
        const float sw = std::sin (T * 1.9f) * 3 + hit * 10; auto belly = [&] (Path& p, bool join) { if (join) p.lineTo (88, 101 + by); else p.startNewSubPath (88, 101 + by); p.cubicTo (128, 112 + by, 158, 110 + by, 184, 100 + by); p.cubicTo (204, 94 + by, 222, 88 + by, 244, 84 + by); }; auto back = [&] (Path& p) { p.startNewSubPath (58, 24 + by); p.cubicTo (46, 32 + by, 41, 48 + by, 43, 70 + by); };
        { Path p; back (p); belly (p, true); p.lineTo (244, 20); p.closeSubPath(); g.setColour (c.withAlpha (.13f)); g.fillPath (p); Path q; q.startNewSubPath (124, 28); q.cubicTo (116, 54, 124, 80, 142, 76); q.cubicTo (153, 73, 156, 88, 168, 79); q.cubicTo (180, 68, 178, 44, 172, 28); q.closeSubPath(); g.setColour (c.withAlpha (.4f)); g.fillPath (q); }
        { Path p; p.startNewSubPath (47, 44 + by); p.cubicTo (24 - sw * .4f, 50 + by, 28 - sw, 88, 22 - sw, 112); stroke (p); Path q; q.addEllipse (-5, -11, 10, 22); g.fillPath (q, AffineTransform::rotation (.12f + sw * .02f).translated (21 - sw * 1.1f, 121)); Path o; back (o); belly (o, false); stroke (o); }
        // Bein: Mittellinie durch die Gelenke, die Dicke laeuft mit
        auto leg = [&] (std::vector<P> pt, const std::vector<float>& w, float a, int s0)
        {
            const int n = (int) pt.size() - 1; pt.insert (pt.begin(), pt[0] * 2.0f - pt[1]); pt.push_back (pt[(size_t) n + 1] * 2.0f - pt[(size_t) n]); auto at = [&] (float u) { const int i = jmin (n - 1, (int) (u * (float) n)); const float k = u * (float) n - (float) i; const P A = pt[(size_t) i], B = pt[(size_t) i + 1], C = pt[(size_t) i + 2], D = pt[(size_t) i + 3]; return (B * 2.0f + (C - A) * k + (A * 2.0f - B * 5.0f + C * 4.0f - D) * (k * k) + (B * 3.0f - A - C * 3.0f + D) * (k * k * k)) * .5f; };
            P L[31], R[31]; for (int i = 0; i <= 30; ++i) { const float u = (float) i / 30; const P p = at (u), d = at (jmin (1.0f, u + .01f)) - at (jmax (0.0f, u - .01f)); const float l = jmax (.001f, d.getDistanceFromOrigin()), q = u * (float) (w.size() - 1); const size_t k = jmin (w.size() - 2, (size_t) q); const float ww = w[k] + (w[k + 1] - w[k]) * ease (q - (float) k); L[i] = p + P (-d.y, d.x) * (ww / l); R[i] = p + P (d.y, -d.x) * (ww / l); }
            Path f; f.startNewSubPath (L[4]); for (int i = 5; i <= 30; ++i) f.lineTo (L[i]); for (int i = 30; i >= 4; --i) f.lineTo (R[i]); f.closeSubPath(); tint (f, a); Path e; e.startNewSubPath (L[6]); for (int i = 7; i <= 30; ++i) e.lineTo (L[i]); e.startNewSubPath (R[s0]); for (int i = s0 + 1; i <= 30; ++i) e.lineTo (R[i]); stroke (e);
        };
        // Huf von der Seite, Spitze nach rechts, dahinter schaut die zweite Klaue vor
        auto shoe = [&] (float x, float y, float k, float rot, float a, float z, float sq, float toe)
        {
            const auto m = AffineTransform::scale (k * (2 - sq), k * sq).rotated (rot).translated (x, y); const float H = 25; auto claw = [&] (float o, float jag) { Path p; p.startNewSubPath (-10 + o, -1); p.cubicTo (-3 + o, 2, 4 + o, 1, 9 + o, -3); p.cubicTo (13 + o, 6, 18 + o + toe * .6f, 14, 22 + o + toe, H); const float x1 = 22 + o + toe, x0 = -14 + o; for (int i = 1; i <= 6; ++i) p.lineTo (x1 + (x0 - x1) * (float) i / 6, H - (i < 6 && i % 2 ? jag : 0)); p.cubicTo (-15 + o, 16, -13 + o, 8, -10 + o, -1); p.closeSubPath(); return p; };
            const auto b = claw (8, 0), f = claw (0, z); tint (b, .12f, m); stroke (b, 4, m); tint (f, a, m); stroke (f, 4, m); Path d; d.addEllipse (-3.4f, -5, 6.8f, 10); g.setColour (c); g.fillPath (d, AffineTransform::rotation (.5f).translated (-13, -7).followedBy (m));
        };
        leg ({ { 192, 62 + by }, { 194, 108 + by * .6f }, { 191, 146 + by * .3f }, { 193, 184 } }, { 22, 20, 11, 9.5f, 6.5f, 6.5f, 8.5f }, .13f, 6); shoe (194, 181, .92f, 0, .18f, 0, 1, 0);
        // Hinterbein: das Sprunggelenk knickt beim Heben nach hinten, der Huf kommt unter den Bauch
        const float k = 1.32f - v[Tune] * .34f, sq = 1 - hit * (.12f + v[Comp] * .2f) - v[Comp] * .1f, u = jlimit (0.0f, 1.0f, lift / 60); const P F (88 + u * 16, GY - 25 * k * sq - lift), Hp (80, 60 + by); const float a1 = 63; const P dd = F - Hp; const float d = jmin (125.0f, dd.getDistanceFromOrigin()), mm = std::sqrt (jmax (0.0f, a1 * a1 - d * d / 4)); const P K = (Hp + F) * .5f + P (-dd.y, dd.x) * (mm / d) + P (0, 6);
        std::vector<float> w { 35, 30, 15, 10.5f, 7.5f, 7, 9.5f }; for (auto& x : w) x *= .8f + k * .18f; leg ({ Hp, K, F }, w, .13f, 1); shoe (F.x, F.y + 1, k, -u * .28f, .2f + .8f * jmax (am, 0.0f), v[Drive] * v[Drive] * 9, sq, v[Shape] * 9);
        // CLICK: Funken neben dem Huf
        if (v[Click] > .02f && t < .14f) { const float q = t / .14f; Path p; for (int e = 0; e < 2; ++e) for (float a : { .12f, .6f, 1.08f }) { const float x = e ? 88 - 22 * k : 88 + 46 * k, r0 = 4 + q * 14, r1 = r0 + 5 + v[Click] * 15, q1 = e ? -1.0f : 1.0f; p.startNewSubPath (x + q1 * std::cos (a) * r0, GY - 5 - std::sin (a) * r0); p.lineTo (x + q1 * std::cos (a) * r1, GY - 5 - std::sin (a) * r1); } g.setColour (cream.withAlpha (1 - q)); line (g, p, 3.5f); }
        // Der Ausschnitt laeuft weich aus
        auto fade = [&] (float x0, float y0, float x1, float y1, Rectangle<float> r) { g.setGradientFill (ColourGradient (dark, x0, y0, dark.withAlpha (0.0f), x1, y1, false)); g.fillRect (r); }; fade (0, 36, 0, 62, { 0, 30, 232, 34 }); fade (231, 0, 196, 0, { 194, 30, 40, 172 }); fade (2, 0, 20, 0, { 0, 30, 22, 172 });
    }

    //==========================================================================
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; grab = -1; if (const int k = turnAt (p); k >= 0) { turn (k); return; } if (veloChip().contains (p)) { ed.toggle ("velo", "VELO", "ON", "FULL FORCE"); return; } if (keysChip().contains (p)) { ed.toggle ("keys", "KEYS", "ON", "OFF"); return; } if (cowChip().contains (p)) { ed.showCow (! proc.cow); return; } if (hqChip().contains (p)) { ed.toggle ("hq", proc.value ("hq") < .5f ? "CREAM" : "WHOLE", "FINEST, MORE CPU", "NORMAL SOUND"); return; } if (eqChip().contains (p)) { ed.toggle ("eqOn", "EQ", "ON", "OFF"); return; } if (dragChip().contains (p)) { grab = 9; message ("DRAG WAV", "TO A TRACK"); return; }
        moved = false; if (p.y < 36) return; if (proc.cow && p.x < 220) { proc.hit(); return; }
        if (p.x > EX - 16) { if (! s.eq) { proc.setParam ("eqOn", 1); s.eq = true; } int b = 0; auto gap = [&] (int i) { const auto q = eqHandle (i); return std::hypot (q.x - p.x, (q.y - p.y) * .5f); }; for (int i = 1; i < 3; ++i) if (gap (i) < gap (b)) b = i; grab = 2 + b; begin (0, eqIds[b]); if (b == 1) begin (1, "eqMidHz"); from = s; sayEq (b); return; }
        if (p.x > GX - 10 && p.x < END + 8 && p.y < 216) { auto gap = [&] (int i) { const auto q = handle (i); return std::hypot (q.x - p.x, (q.y - p.y) * .6f); }; grab = gap (0) < gap (1) ? 0 : 1; begin (0, grab ? "decay" : "snap"); begin (1, grab ? "tune" : "sweep"); from = s; }
    }
    void begin (int i, const char* id) { held[i] = proc.apvts.getParameter (id); held[i]->beginChangeGesture(); }
    void move (int i, float v) { held[i]->setValueNotifyingHost (held[i]->convertTo0to1 (v)); proc.dirty = true; }
    void sayEq (int b) { const auto q = proc.settings(); message (eqNames[b], dBText (b == 0 ? q.low : b == 1 ? q.mid : q.high) + (b == 1 ? " " + hzText (q.midHz) : String())); }
    void mouseDown (const MouseEvent& e) override { grab = -1; Screen::mouseDown (e); }
    void mouseDrag (const MouseEvent& e) override
    {
        const auto d = e.getOffsetFromDragStart().toFloat(); if (browser || grab < 0) return; if (std::abs (d.x) + std::abs (d.y) > 3) moved = true; if (! moved) return;
        if (grab == 9) { if (std::abs (d.x) + std::abs (d.y) > 6) { grab = -1; const auto f = proc.writeWav(); if (f.existsAsFile()) { message ("WAV", "IN MUSIC FOLDER"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); } else message ("WAV", "COULD NOT BE SAVED"); } return; }
        if (grab > 1) { const int b = grab - 2; float g0 = (b == 0 ? from.low : b == 1 ? from.mid : from.high) - d.y / 4.6f; if (std::abs (g0) < .35f) g0 = 0; move (0, jlimit (-15.0f, 15.0f, g0)); if (b == 1) move (1, jlimit (120.0f, 7500.0f, from.midHz * (float) std::pow (16000.0 / 30, d.x / EW))); sayEq (b); return; }
        const bool side = std::abs (d.x) > std::abs (d.y); int k; if (grab) { move (0, jlimit (0.0f, 1.0f, from.v[Decay] + d.x / 240)); const float q = jlimit (0.0f, 1.0f, from.v[Tune] - d.y / 42); move (1, e.mods.isShiftDown() ? q : std::round (q * kTuneRange) / kTuneRange); k = side ? Decay : Tune; } else { move (0, jlimit (0.0f, 1.0f, from.v[Snap] + d.x / 125)); move (1, jlimit (0.0f, 1.0f, from.v[Sweep] - d.y / 130)); k = side ? Snap : Sweep; }
        static const char* const n[] = { "TUNE", "SWEEP", "DECAY", "SNAP" }; message (n[k], tell (proc.settings(), k, proc.tuneNote()));
    }
    void mouseUp (const MouseEvent&) override { for (auto*& h : held) { if (h) h->endChangeGesture(); h = nullptr; } if (grab == 0 || grab == 1) { if (moved) proc.audition(); else proc.hit(); } grab = -1; }
    void mouseDoubleClick (const MouseEvent& e) override { if (browser || e.position.x < EX - 16 || e.position.y < 40) return; int b = 0; for (int i = 1; i < 3; ++i) if (std::abs (eqHandle (i).x - e.position.x) < std::abs (eqHandle (b).x - e.position.x)) b = i; proc.setParam (eqIds[b], 0); proc.dirty = true; sayEq (b); }

    BuckEditor& ed; BuckProcessor& proc; Settings s, from; double note = 31, lastMs = 0, waveMs = 0, age = 9; float time = 0; int over = -1; uint32 frames = 0; String painted; int seen = 0, grab = -1, scopeSeen = -1; String drawnFor; RangedAudioParameter* held[2] {};
    float GX = 236, GW = 404, inside = 1; bool moved = false; float low[N + 1] {}, high[N + 1] {}, bars[B] {}, data[8192] {}; dsp::FFT fft; dsp::WindowingFunction<float> window;
};

// Pegel im eigenen Fenster wie bei MOO-BIUS, die Spitze bleibt kurz stehen
struct BuckEditor::Meter : Component
{
    Meter() { setInterceptsMouseClicks (false, false); setTitle ("Level"); } static constexpr int count = 26;
    void tick (float a) { const float want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (a, -60.0f) + 42) / 42); level += (want - level) * (want > level ? .8f : .16f); peak = jmax (level, peak - .006f); const int l = roundToInt (level * count), p = roundToInt (peak * count); if (l != shown || p != top) { shown = l; top = p; repaint(); } }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4); for (int i = 0; i < count; ++i) { const bool lit = i < shown || i == top - 1; g.setColour ((i > 23 ? pink : i > 18 ? yellow : mint).withAlpha (lit ? 1.0f : .16f)); g.fillRect (8.0f, 215 - (float) i * 8, 24.0f, 5.5f); }
        text (g, "OUT", 20, 240, pale, 17, 1); g.setColour (Colours::black.withAlpha (.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    float level = 0, peak = 0; int shown = 0, top = 0;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
BuckEditor::BuckEditor (BuckProcessor& p) : CowEditor (p, 925, "BUCK-IT", "LOW END TO DIE FOR", { PIC (metall), PIC (holz), PIC (fell), PIC (an) })
{
    if (proc.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); meter = std::make_unique<Meter>(); place (*meter, { 1080, 130, 40, 250 });
    auto put = [this] (int k, const char* label, float kx, float ky, float radius, float ly, float font, const char* tip) { const String id = BuckProcessor::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, radius, ly, font, label, tip }); };
    // Fuenf Platten nach dem Weg des Klangs, der Ausgang ganz rechts unten
    put (Tune, "TUNE", 571, 476, 54, 558, 28, "The note of the kick. Hold Shift for fine tuning"); specs.back().snap = kTuneRange; put (Sweep, "SWEEP", 771, 476, 54, 558, 28, "How far the pitch falls. Left is a soft thud, right a laser. 0 is off"); put (Decay, "DECAY", 971, 476, 54, 558, 28, "How long the kick rings");
    put (Snap, "SNAP", 507, 613, 29, 666, 22, "How fast the pitch falls: left knocks, right goes peow"); put (Hold, "HOLD", 639, 613, 29, 666, 22, "Keeps the kick at full level before it fades. More punch and weight. 0 is off"); put (Click, "CLICK", 771, 613, 29, 666, 22, "The beater. Helps the kick cut through on small speakers. 0 is off"); put (Attack, "ATTACK", 903, 613, 29, 666, 22, "Left softens the first hit, right makes it harder. The middle does nothing"); put (Shape, "SHAPE", 1035, 613, 29, 666, 22, "The character of the circuit, something else in each one. Left is clean");
    put (Drive, "DRIVE", 96, 789, 40, 855, 25, "Two transistor stages, from warm to broken. 0 is off"); put (Boom, "BOOM", 206, 789, 40, 855, 25, "A low resonance on the note of the kick, always in phase. 0 is off"); put (Comp, "COMP", 316, 789, 40, 855, 25, "Squeezes a copy of the kick and adds it. More is denser and louder. 0 is off");
    put (Rumble, "RUMBLE", 406, 789, 29, 855, 22, "Techno rumble between the kicks, ducks out of the way. 0 is off"); put (Vary, "VARY", 793, 789, 29, 855, 22, "Every hit sounds a little different. 0 is off");
    addKnob ({ [] { return String(); }, [] { return String ("mix"); }, 276, 721, 8, 721, 20, "DRY/WET", "Mixes DRIVE, BOOM, COMP and RUMBLE with the plain kick. Right is all of it" }); specs.back().slide = 100;
    addKnob ({ [] { return String ("LEVEL"); }, [] { return String ("level"); }, 1004, 789, 40, 855, 25, "LEVEL", "How loud BUCK-IT is. Presets and RANDOM leave it alone. Double click for 0 dB" });
    addKnob ({ [] { return String(); }, [] { return String ("circuit"); }, 210, 572, 64, 638, 26, "CIRCUIT", "Eight kick drums in one. Click for the next, or drag" }); specs.back().strip = PIC (nase); specs.back().steps = kCircuits; specs.back().next = [this] { setCircuit ((circuit() + 1) % kCircuits); };
    addKnob ({ [] { return String(); }, [] { return String ("dice"); }, 530, 790, 40, 783, 21, "RANDOM", "What RANDOM may come up with. Click for the next, or drag" }); specs.back().strip = PIC (nase2); specs.back().steps = kDice; specs.back().half = 51; specs.back().next = [this] { setDice ((dice() + 1) % kDice); };
    for (int i = 0; i < kCircuits; ++i) { const auto a = ring (i, 100), t = circuitName (i); const bool right = i > 3; auto r = Rectangle<float> (right ? t.x : t.x - 66, t.y - 13, 66, 26); addPress (r.getUnion (Rectangle<float> (24, 24).withCentre (a)).toNearestInt(), kCircuitNames[i], [this, i] { setCircuit (i); }, circuitTip[i]); }
    for (int i = 0; i < kDice; ++i) { const auto a = diceLamp (i); addPress (Rectangle<float> (a.x - 10, a.y - 12, 84, 24).toNearestInt(), kDiceNames[i], [this, i] { setDice (i); }, diceTip[i]); }
    addPress (Rectangle<int> (70, 70).withCentre ({ 872, 789 }), "RANDOM", [this] { proc.randomise(); flash = 7; screen->browser = false; proc.audition(); }, "Rolls a new kick of the kind the wheel points at");
    addPress (Rectangle<int> (70, 70).withCentre ({ 1094, 789 }), "ON", [this] { const bool now = proc.value ("on") < .5f; proc.setParam ("on", now ? 1.0f : 0.0f); say ("BUCK-IT", now ? "ON" : "OFF"); }, "Switches BUCK-IT on and off. Off is silence");
    finish(); attachLamp (updates, "buck-it");
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "BUCK-IT", JucePlugin_VersionString, proc.hood, [this] (const String& a, const String& b) { say (a, b); proc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
BuckEditor::~BuckEditor() {}
void BuckEditor::setCircuit (int c) { proc.setParam ("circuit", (float) c); proc.dirty = true; say ("CIRCUIT", kCircuitNames[c]); proc.audition(); }
void BuckEditor::setDice (int d) { proc.setParam ("dice", (float) d); say ("RANDOM", kDiceNames[d]); }
void BuckEditor::showCow (bool on) { proc.cow = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", proc.cow); a.saveIfNeeded(); say ("COW", on ? "IS BACK" : "IS OUT"); }
void BuckEditor::toggle (const String& id, const String& name, const String& on, const String& off) { const bool now = proc.value (id) < .5f; proc.setParam (id, now ? 1.0f : 0.0f); if (id == "eqOn") proc.dirty = true; say (name, now ? on : off); }
String BuckEditor::knobText (int i) const { const String id = specs[(size_t) i].id(); if (id == "circuit") return kCircuitNames[circuit()]; if (id == "dice") return kDiceNames[dice()]; if (id == "mix") { const int w = roundToInt (proc.value ("mix") * 100); return w == 100 ? String ("ALL WET") : w == 0 ? String ("DRY") : String (w) + "% WET"; } if (id == "level") { const float x = proc.value ("level"); return x < .001f ? String ("SILENT") : dBText (20 * std::log10 (gainOf (x))); } for (int k = 0; k < kKnobs; ++k) if (id == BuckProcessor::knobId (k)) return tell (proc.settings(), k, proc.tuneNote()); return {}; }
void BuckEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "CIRCUIT", 34, 409 }, { "BODY", 416, 409 }, { "WEIGHT", 34, 709 }, { "LUCK", 476, 709 }, { "OUTPUT", 940, 709 } }) tag (g, t.text, t.x, t.y);
    handText (g, "DRY", 210, 721, 20, 2, ink, .5f); handText (g, "WET", 342, 721, 20, 0, ink, .5f);
    for (int i = 0; i < kCircuits; ++i) { if (i == circuit()) light (g, Rectangle<float> (18, 18).withCentre (ring (i, 100)), 1, true, 9); const auto t = circuitName (i); handText (g, kCircuitNames[i], t.x, t.y, 21, i > 3 ? 0 : 2, ink); }
    for (int i = 0; i < kDice; ++i) { const auto a = diceLamp (i); if (i == dice()) light (g, Rectangle<float> (14, 14).withCentre (a), 1, true, 7); handText (g, kDiceNames[i], a.x + 16, a.y, 17, 0, ink, .5f); }
    if (flash > 0) light (g, Rectangle<float> (54, 54).withCentre ({ 872, 789 }), 1, true, 9); if (proc.value ("on") > .5f) light (g, Rectangle<float> (54, 54).withCentre ({ 1094, 789 }), 1, true, 9); handText (g, "RANDOM", 872, 855, 22, 1, ink); handText (g, "ON", 1094, 855, 25, 1, ink);
}
float BuckEditor::knobStep (int i) const { return specs[(size_t) i].snap > 0 ? 1.0f / (float) specs[(size_t) i].snap : 0.01f; }   // TUNE: ein Halbton, mit Shift ein Zehntel
void BuckEditor::tickPanel() { if (meter) meter->tick (proc.peak.exchange (0)); }
