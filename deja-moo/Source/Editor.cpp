#include "Editor.h"
#include <map>
using namespace cowui;
using namespace deja;
using DP = DejaProcessor;

namespace
{
// Kurze Erklaerung im Display, solange die Maus darueber steht
String hintFor (const String& n)
{
    static const std::map<String, String> h { { "DEJA MOO", "LEFT NEW, MIDDLE SAME, RIGHT SHUFFLE" }, { "TIME", "TIME BETWEEN THE ECHOES" }, { "SPREAD", "HOW FAR THE PITCHES SCATTER" }, { "NOTES", "ANY NOTE, SCALE, CHORD OR OCTAVES" }, { "GLIDE", "SLIDES FROM NOTE TO NOTE" }, { "LENGTH", "MARBLES IN THE PATTERN, 1 TO 16" }, { "JITTER", "FROM STRAIGHT TO STUMBLING" }, { "BIAS", "MORE LOW OR MORE HIGH ECHOES" }, { "REPEATS", "HOW MANY ECHOES PER SOUND" }, { "TONE", "CRYSTAL CLEAR TO BROKEN BITS" }, { "WIDE", "STEREO WIDTH" }, { "MIX", "DRY AND ECHO" },
        { "KEEP IT", "LOCKS THE PATTERN YOU JUST HEARD" }, { "RANDOM", "ROLLS A WHOLE NEW SOUND" }, { "ON", "EFFECT ON OR OFF" }, { "SYNC", "FOLLOW THE TEMPO OR RUN FREE" }, { "SCALE", "WHICH NOTES ARE ALLOWED" }, { "ROLL ALL", "THROWS ALL MARBLES AGAIN" }, { "NEW", "EVERY ECHO IS A NEW THROW" }, { "SAME", "YOU HAVE HEARD THIS BEFORE" }, { "SHUFFLE", "SAME MARBLES, OTHER ORDER" }, { "MARBLE", "CLICK ROLLS ONLY THIS MARBLE" }, { "EMPTY", "CLICK MAKES THE PATTERN LONGER" } };
    const auto i = h.find (n); return i == h.end() ? String() : i->second;
}
const Colour lilac (0xffc3a6ff), field (0xff2a1a56), legs (0xffa98bff), oak (0xffc38b33), glassColour[8] = { mint, rose, yellow, legs, Colour (0xffffa24d), Colour (0xff9dff6a), Colour (0xff6fbcff), cream };
const char* const zones[3] = { "NEW", "SAME", "SHUFFLE" };
constexpr float pi = MathConstants<float>::pi;
String timeText (const Settings& s) { return s.sync ? String (kNoteNames[noteOf (s.v[Timing])]) : String (roundToInt (seconds (s, 120) * 1000)) + " MS"; }
}

//==============================================================================
// Die Kuh wirft bei jedem Anschlag eine Murmel. Sie huepft genau dann von Platz zu Platz, wenn das Echo klingt
struct DejaEditor::Stage : Screen
{
    Stage (DejaEditor& e) : Screen (e.dejaProc, 260), ed (e), proc (e.dejaProc), en (proc.engine)
    {
        Random q (42); for (auto& s : stars) s = { q.nextFloat(), q.nextFloat(), q.nextFloat() }; seen = en.numHits.load(); lastNow = en.now.load(); lastMs = Time::getMillisecondCounterHiRes(); live = proc.liveSettings();
    }
    using P = Point<float>; struct Star { float a, b, c; }; struct Echo { float t, g, s, p; int k; }; struct Throw { float t, z; std::vector<Echo> e; }; struct Ping { P p; float age, level; int k; };
    static constexpr float middle = 128, perSemi = 2.9f; static constexpr int cell0 = 211, cellW = 34;

    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); time += (float) jlimit (0.0, 0.2, (ms - lastMs) / 1000); lastMs = ms; live = proc.liveSettings(); const int64_t now = en.now.load(); awake = now != lastNow ? 10 : jmax (0, awake - 1); lastNow = now; const bool was = running; running = awake > 0; if (was != running) throws.clear();
        const int total = en.numHits.load (std::memory_order_acquire); if (total - seen > Engine::kHits / 2 || total < seen) seen = jmax (0, total - 4);
        for (; seen < total; ++seen) { const auto& h = en.hits[(size_t) (seen % Engine::kHits)]; Throw t { time - (float) ((double) (now - h.at.load()) / en.rate()), h.size.load(), {} }; for (int i = 0; i < jmin (kEchoes, h.count.load()); ++i) { const auto& z = h.echo[(size_t) i]; t.e.push_back ({ z.t.load(), z.g.load(), z.s.load(), z.p.load(), z.k.load() }); } add (std::move (t)); }
        if (! running && time > nextDemo) demo();
        throws.erase (std::remove_if (throws.begin(), throws.end(), [this] (const Throw& t) { return t.e.empty() || time - t.t > t.e.back().t + 1.5f; }), throws.end());
        lit.fill (0); pings.clear(); for (auto& t : throws) for (auto& e : t.e) { const float a = time - t.t - e.t; if (a >= 0 && a < 1.4f) { const float level = std::sqrt (e.g) * t.z, glow = std::exp (-a * 4.5f) * jmin (1.0f, 0.35f + level); lit[(size_t) e.k] = jmax (lit[(size_t) e.k], glow); pings.push_back ({ place (e.s, e.p, e.k), a, level, e.k }); } }
        for (int k = 0; k < kMarbles; ++k) { const auto m = en.marble (k); const auto to = place (pitchOf (live, m), panOf (live, m), k); auto& q = at[(size_t) k]; if (q.x == 0) q = to; q += (to - q) * 0.25f; size[(size_t) k] = 11 + 8 * m.d; turn[(size_t) k] = m.b * 6; }
        String want; if (isMouseOver (true) || ed.isMouseOver (true)) want = ed.hoverHint(); if (want != hint) hint = want;
    }
    void add (Throw t) { std::sort (t.e.begin(), t.e.end(), [] (const Echo& a, const Echo& b) { return a.t < b.t; }); if (time - t.t < 0.4f) lastThrow = t.t; throws.push_back (std::move (t)); if (throws.size() > 5) throws.erase (throws.begin()); }
    void demo()   // ohne laufenden Ton zeigt das Display trotzdem, was passiert. An den Murmeln selbst aendert sich dabei nichts
    {
        Throw t { time, 0.85f, {} }; const double T = seconds (live, proc.bpmNow.load()); const int n = lengthOf (live), r = jmin (repeatsOf (live), (int) (9 / T) + 1); for (int i = 1; i <= r; ++i) { const int k = (demoAt++) % n; const auto m = en.marble (k); t.e.push_back ({ (float) jmax (0.05, i * T + (m.b * 2 - 1) * live.v[Jitter] * 0.62 * T), std::pow (0.07f, (float) i / ((float) r + 1.5f)) * (0.55f + 0.55f * m.d), pitchOf (live, m), panOf (live, m), k }); }
        nextDemo = time + t.e.back().t + 1.2f; add (std::move (t));
    }
    P place (float semis, float pan, int k) const { return { jlimit (226.0f, 822.0f, 524 + pan * 290 + ((float) k - (float) (lengthOf (live) - 1) / 2) * 13 * (1 - live.v[Wide])), jlimit (62.0f, 194.0f, middle - semis * perSemi) }; }

    //==========================================================================
    static void dot (Graphics& g, float x, float y, float r, Colour c) { g.setColour (c); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    static void circle (Graphics& g, P p, float r, float w, Colour c) { g.setColour (c); g.drawEllipse (p.x - r, p.y - r, 2 * r, 2 * r, w); }
    // Glasmurmel mit Farbband und Lichtpunkt
    static void glass (Graphics& g, P p, float r, Colour c, float lit, float rot)
    {
        if (lit > 0.03f) dot (g, p.x, p.y, r * 2.1f, c.withAlpha (jmin (1.0f, lit * 0.32f))); dot (g, p.x, p.y, r, c.withAlpha (jmin (1.0f, 0.34f + lit * 0.5f)));
        const auto t = AffineTransform::scale (r).rotated (rot).translated (p); Path b; b.startNewSubPath (-1, -0.1f); b.cubicTo (-0.4f, -0.9f, 0.4f, 0.5f, 1, -0.15f); b.cubicTo (0.4f, 0.95f, -0.4f, -0.3f, -1, 0.25f); b.closeSubPath(); g.setColour (c.withAlpha (jmin (1.0f, 0.75f + lit * 0.25f))); g.fillPath (b, t);
        Path s; s.startNewSubPath (-0.95f, 0); s.cubicTo (-0.4f, -0.6f, 0.4f, 0.7f, 0.95f, 0); s.applyTransform (t); g.setColour (Colours::white.withAlpha (0.45f)); g.strokePath (s, PathStrokeType (1)); circle (g, p, r, 1.6f, c.withAlpha (jmin (1.0f, 0.55f + lit * 0.45f)));
        Path h; h.addEllipse (-0.24f, -0.15f, 0.48f, 0.3f); g.setColour (Colours::white.withAlpha (0.9f)); g.fillPath (h, AffineTransform::rotation (-0.7f).translated (-0.38f, -0.42f).scaled (r).translated (p));
    }
    static Path poly (std::initializer_list<P> l) { Path p; bool first = true; for (auto& q : l) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } p.closeSubPath(); return p; }
    // Grafische Kuh im Profil: flache Grundformen, ihre Flecken sind Murmeln und leuchten mit den Echos. Fuesse bei 0,0
    void cow (Graphics& g, float x, float y, float s, float nod, P look, bool wink) const
    {
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (s).translated (x, y)); const float w = std::sin (time * 1.4f);
        { Path t; t.startNewSubPath (-48, -72); t.lineTo (-60 - w * 2, -72); t.lineTo (-60 - w * 3, -34); g.setColour (cream); g.strokePath (t, PathStrokeType (4)); g.fillRect (-65 - w * 3, -36.0f, 10.0f, 12.0f); }
        const float lx[] = { -50, -32, 14, 32 }; for (int i = 0; i < 4; ++i) { g.setColour (i % 3 ? legs : cream); g.fillRect (lx[i], -32.0f, 12.0f, 32.0f); } { Path u; u.addPieSegment (-19, -43, 22, 22, pi / 2, 3 * pi / 2, 0); g.setColour (rose); g.fillPath (u); }
        Path b; b.startNewSubPath (-50, -30); b.lineTo (-50, -62); b.addCentredArc (-24, -62, 26, 26, 0, -pi / 2, 0); b.lineTo (44, -88); b.lineTo (44, -30); b.closeSubPath(); g.setColour (cream); g.fillPath (b);
        {
            Graphics::ScopedSaveState q (g); g.reduceClipRegion (b); const float spot[6][3] = { { -28, -64, 15 }, { 2, -80, 13 }, { 4, -47, 11 }, { -10, -32, 7 }, { 31, -40, 7 }, { -48, -38, 8 } };
            for (int i = 0; i < 6; ++i) { float a = 0; int k = i; for (int n = i; n < kMarbles; n += 6) if (lit[(size_t) n] > a) { a = lit[(size_t) n]; k = n; } dot (g, spot[i][0], spot[i][1], spot[i][2], plum); if (a > 0.03f) dot (g, spot[i][0], spot[i][1], spot[i][2], glassColour[k % 8].withAlpha (jmin (1.0f, a * 1.4f))); }
        }
        g.addTransform (AffineTransform::rotation (nod).translated (36, -76)); { Path h; h.addCentredArc (17, -41, 13, 13, 0, pi / 2 - 0.25f, 3 * pi / 2 + 0.25f, true); g.setColour (yellow); g.strokePath (h, PathStrokeType (5)); }
        g.setColour (cream); g.fillPath (poly ({ { -14, -12 }, { 6, -30 }, { 32, -30 }, { 62, -4 }, { 62, 14 }, { 36, 14 }, { 8, 34 } })); g.setColour (legs); g.fillPath (poly ({ { 62, -4 }, { 62, 14 }, { 44, 14 }, { 44, -19.6f } })); g.setColour (dark); g.fillRect (54, 0, 4, 4);
        { Path e; e.addPieSegment (-20, -38, 28, 28, pi / 2, 3 * pi / 2, 0); g.setColour (plum); g.fillPath (e); } if (wink) { g.setColour (dark); g.fillRect (22, -15, 13, 3); } else { dot (g, 28, -14, 6.5f, dark); dot (g, 28 + look.x, -14 + look.y, 2.6f, mint); }
    }

    void scene (Graphics& g)
    {
        const int L = lengthOf (live), zone = zoneOf (live); g.fillAll (dark); for (auto& q : stars) { g.setColour ((q.c > 0.7f ? lilac : Colours::white).withAlpha (0.25f + q.c * 0.4f)); const float w = 1 + q.c * 1.4f; g.fillRect (q.a * 880, 40 + q.b * 150, w, w); }
        for (int s : { -24, -12, 0, 12, 24 }) { const float y = middle - (float) s * perSemi; const float d[] = { s ? 2.0f : 6.0f, s ? 6.0f : 5.0f }; g.setColour (s ? Colour (0xff3b2f78) : violet); g.drawDashedLine ({ 196, y, 846, y }, d, 2, 1); if (std::abs (s) < 24) text (g, s > 0 ? "+12" : s ? "-12" : "0", 874, y + 5, Colour (0xff8f7fd0), 18, 2); }
        { Path m; m.startNewSubPath (-6, 206); m.cubicTo (120, 196, 240, 212, 400, 214); m.cubicTo (560, 216, 720, 206, 890, 212); m.lineTo (890, 236); m.lineTo (-6, 236); m.closeSubPath(); g.setColour (field); g.fillPath (m); g.setColour (violet); g.strokePath (m, PathStrokeType (2)); }
        for (int k = 0; k < L; ++k)
        {
            const auto p = at[(size_t) k]; const float a = lit[(size_t) k], r = size[(size_t) k]; g.setColour (zone == Same ? oak : Colour (0xff6d5a9e)); const Line<float> shelf (p.x - r - 4, p.y + r + 3, p.x + r + 4, p.y + r + 3); const float d[] = { 4, 4 }; if (zone == New) g.drawDashedLine (shelf, d, 2, 3); else g.drawLine (shelf, 3); glass (g, { p.x, p.y - a * 5 }, r * (1 + a * 0.18f), glassColour[k % 8], a, turn[(size_t) k] + a * 1.5f);
        }
        for (auto& p : pings) { const float u = p.age / 0.7f; if (at[(size_t) p.k].getDistanceFrom (p.p) > 12) { const float a = std::exp (-p.age * 4.5f) * jmin (1.0f, 0.35f + p.level); if (a > 0.05f) dot (g, p.p.x, p.p.y, 8 * (1 + p.age), glassColour[p.k % 8].withAlpha (a * 0.7f)); } if (u < 1) circle (g, p.p, 14 + u * 26 * (0.4f + p.level), 2, glassColour[p.k % 8].withAlpha (jlimit (0.0f, 1.0f, (1 - u) * (0.3f + p.level * 0.7f)))); }
        P eye (3, 0); bool flying = false; float up = 0;
        for (auto& t : throws)
        {
            const float a = time - t.t; P from (184, 142); float t0 = 0;
            for (auto& e : t.e)
            {
                const P to = place (e.s, e.p, e.k); if (a >= t0 && a < e.t)
                {
                    const float u = (a - t0) / jmax (0.02f, e.t - t0), hop = jlimit (22.0f, 56.0f, 20 + (e.t - t0) * 70), level = std::sqrt (e.g) * t.z; auto way = [&] (float x) { return P (from.x + (to.x - from.x) * x, jmax (46.0f, from.y + (to.y - from.y) * x - std::sin (x * pi) * hop)); }; const Colour c = glassColour[e.k % 8];
                    for (int i = 7; i > 0; --i) { const float x = u - (float) i * 0.035f; if (x < 0) continue; const auto q = way (x); dot (g, q.x, q.y, 3 + 5 * level, c.withAlpha (0.32f * (1 - (float) i / 8))); } const auto q = way (u); glass (g, q, 5 + 9 * level, c, 0.8f, u * 7); const float angle = std::atan2 (q.y - middle, q.x - 140); eye = { 3 * std::cos (angle), 3 * std::sin (angle) }; up = jlimit (-0.2f, 0.3f, (132 - q.y) / 200); flying = true; break;
                }
                from = to; t0 = e.t;
            }
        }
        const float since = time - lastThrow, nod = since < 1 ? std::exp (-since * 6) : 0; cow (g, 80, 217, 1.04f, nod * 0.2f - (flying ? up * 0.55f : 0), eye, (zone == Same && since > 0.5f && since < 0.85f) || std::fmod (time, 4.7f) < 0.13f);
    }

    void paintMain (Graphics& g) override
    {
        const float grit = live.v[Tone], real = jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const bool pixels = grit > 0.3f; const float res = pixels ? jmin (real, 1 / (1.5f + (grit - 0.3f) * 6)) : real; const int w = jmax (8, roundToInt (874 * res)), h_ = jmax (4, roundToInt (192 * res));
        if (canvas.getWidth() != w || canvas.getHeight() != h_) canvas = Image (Image::RGB, w, h_, false); { Graphics q (canvas); q.addTransform (AffineTransform::translation (-3, -36).scaled ((float) w / 874, (float) h_ / 192)); scene (q); }
        { Graphics::ScopedSaveState save (g); g.setOpacity (1); g.setImageResamplingQuality (pixels ? Graphics::lowResamplingQuality : Graphics::mediumResamplingQuality); g.drawImage (canvas, Rectangle<float> (3, 36, 874, 192)); }
        const Colour bar (0xff120e30), off (0xff241a52), word (0xffd9d0ff); const int zone = zoneOf (live), L = lengthOf (live); g.setColour (bar); g.fillRect (3, 3, SW - 6, 33); g.fillRect (3, 228, SW - 6, 29); header (g, 866, hint.isNotEmpty() ? hint : hintFor (zones[zone]));
        for (int i = 0; i < 3; ++i) { const float x = 290 + 74 * (float) i; g.setColour (i == zone ? pink : off); g.fillRect (x, 6.0f, 70.0f, 26.0f); text (g, zones[i], x + 35, 26, i == zone ? dark : word, 22, 1); }
        auto key = [&] (const String& n, bool on, int x, int kw) { g.setColour (on ? lilac : off); g.fillRect (x, 232, kw, 23); text (g, n, (float) x + (float) kw / 2, 250, on ? dark : word, 22, 1); }; const int kind = kindOf (live); key ("SYNC", live.sync, 14, 52); key ("SCALE " + String (kScaleNames[live.scale]), kind == Scale || kind == Chord, 72, 122); key ("ROLL ALL", false, 784, 82);
        for (int k = 0; k < kMarbles; ++k) { const float x = (float) (cell0 + 15 + k * cellW); g.setColour (k < L ? off : Colour (0xff171038)); g.fillRect (x - 15, 232.0f, 30.0f, 23.0f); if (k < L) glass (g, { x, 243.5f }, 8 + lit[(size_t) k] * 2, glassColour[k % 8], lit[(size_t) k] * 0.6f, turn[(size_t) k]); else dot (g, x, 243.5f, 2.5f, Colour (0xff4a3f80)); }
    }
    int cellAt (P p) const { const int k = (int) std::floor ((p.x - cell0) / cellW); return p.y >= 228 && p.x >= cell0 && k < kMarbles ? k : -1; }
    static int zoneAt (P p) { const int i = (int) std::floor ((p.x - 290) / 74); return p.y < 36 && p.x >= 290 && i < 3 ? i : -1; }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; if (const int z = zoneAt (p); z >= 0) { if (z != Same) proc.letGo = z == New ? 0.1f : 0.8f; proc.setParam ("dejaMoo", z == New ? 0.0f : z == Same ? 0.5f : 1.0f); proc.dirty = true; return; } if (p.y < 228) return;
        if (p.x >= 14 && p.x < 66) ed.toggle ("sync", "SYNC"); else if (p.x >= 72 && p.x < 194) { const int s = (roundToInt (proc.value ("scale")) + 1) % kScales, kind = kindOf (proc.settings()); proc.setParam ("scale", (float) s); if (kind != Scale && kind != Chord) proc.setParam ("notes", 0.375f); proc.dirty = true; message ("SCALE", kScaleNames[s]); }
        else if (p.x >= 784 && p.x < 866) ed.rollAll(); else if (const int k = cellAt (p); k >= 0) ed.roll (k);
    }
    String hintAt (P p) const { if (browser) return {}; if (const int z = zoneAt (p); z >= 0) return hintFor (zones[z]); if (p.y < 228) return {}; if (p.x >= 14 && p.x < 66) return hintFor ("SYNC"); if (p.x >= 72 && p.x < 194) return hintFor ("SCALE"); if (p.x >= 784 && p.x < 866) return hintFor ("ROLL ALL"); const int k = cellAt (p); return k < 0 ? String() : hintFor (k < lengthOf (live) ? "MARBLE" : "EMPTY"); }

    DejaEditor& ed; DejaProcessor& proc; Engine& en; Settings live; std::array<Star, 60> stars; std::vector<Throw> throws; std::vector<Ping> pings; std::array<P, kMarbles> at {}; std::array<float, kMarbles> lit {}, size {}, turn {}; Image canvas; String hint; double lastMs = 0; int64_t lastNow = 0;
    float time = 100, lastThrow = -99, nextDemo = 100.4f; int seen = 0, awake = 0, demoAt = 0; bool running = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
DejaEditor::DejaEditor (DejaProcessor& p) : CowEditor (p, 773, "DEJA-MOO", "HEARD THIS BULL BEFORE", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "DEJA-MOO"), dejaProc (p)
{
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); const int big[4] = { DejaMoo, Timing, Spread, Notes }, small[8] = { Length, Jitter, Bias, Glide, Repeats, Tone, Wide, Mix };
    auto put = [this] (int k, float kx, float ky, float r, float ly, float font) { const char* label = kKnobNames[k]; const String id = DP::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, r, ly, font, k, label }); };
    for (int i = 0; i < 4; ++i) put (big[i], 110 + 135 * (float) i, 500, 54, 573, 28); for (int i = 0; i < 8; ++i) put (small[i], 102 + 108 * (float) i, 636, 34, 689, 22);
    button ({ 614, 462, 92, 92 }, "KEEP IT", [this] { keepIt(); }); button ({ 740, 470, 76, 76 }, "RANDOM", [this] { proc.randomise(); flash = 6; screen->browser = false; }); button ({ 840, 470, 76, 76 }, "ON", [this] { toggle ("on", "DEJA-MOO"); });
    finish(); attachLamp (updates, "deja-moo");
}
void DejaEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { areas.push_back ({ r, n }); addPress (r, n, std::move (f)); }
String DejaEditor::hoverHint() const
{
    const auto p = screen->getMouseXYRelative(); if (screen->getLocalBounds().contains (p)) return stage->hintAt (p.toFloat()); const auto q = p + Point<int> (40, screenY); for (auto& s : specs) if (q.toFloat().getDistanceFrom ({ s.x, s.y }) <= s.r) return hintFor (s.mapName); for (auto& a : areas) if (a.first.contains (q)) return hintFor (a.second); return {};
}
void DejaEditor::keepIt()
{
    const bool kept = zoneOf (dejaProc.settings()) == Same; if (! kept) { dejaProc.letGo = proc.value ("dejaMoo"); dejaProc.engine.keep(); } proc.setParam ("dejaMoo", kept ? dejaProc.letGo : 0.5f); proc.dirty = true; say ("KEEP IT", kept ? "LET GO" : "GOT IT");
}
void DejaEditor::roll (int k)
{
    proc.dirty = true; if (k < lengthOf (dejaProc.settings())) { dejaProc.engine.setMarble (k, dejaProc.roll()); dejaProc.engine.keep(); say ("MARBLE " + String (k + 1), "ROLLED"); } else { proc.setParam ("length", (float) k / 15); say ("LENGTH", String (k + 1) + " MARBLES"); }
}
void DejaEditor::rollAll() { for (int k = 0; k < kMarbles; ++k) dejaProc.engine.setMarble (k, dejaProc.roll()); dejaProc.engine.keep(); proc.dirty = true; say ("ROLL ALL", String (lengthOf (dejaProc.settings())) + " NEW"); }
int DejaEditor::lights() const { return (zoneOf (dejaProc.settings()) == Same ? 1 : 0) | (proc.value ("on") > 0.5f ? 2 : 0); }
String DejaEditor::knobText (int i) const
{
    const auto s = dejaProc.settings(); const int k = specs[(size_t) i].target; const float v = s.v[(size_t) k]; const String pc = String (roundToInt (v * 100)) + "%";
    switch (k)
    {
        case Timing: return timeText (s); case Spread: return v < 0.01f ? String ("NO PITCH") : "+/- " + String (roundToInt (v * 24)) + " SEMI"; case Notes: { const int q = kindOf (s); return q == Free ? String ("ANY NOTE") : q == Scale ? String (kScaleNames[s.scale]) + " SCALE" : q == Chord ? String (kScaleNames[s.scale]) + " CHORD" : String ("OCTAVES"); }
        case Glide: { const double t = glideOf (s, dejaProc.bpmNow.load()); return t <= 0 ? String ("OFF") : String (roundToInt (t * 1000)) + " MS"; }
        case DejaMoo: { const int z = zoneOf (s); return z == Same ? String ("SAME AGAIN") : z == New ? "NEW " + String (roundToInt (freshness (s) * 100)) + "%" : "SHUFFLE " + String (roundToInt (shuffling (s) * 100)) + "%"; } case Length: { const int n = lengthOf (s); return String (n) + (n > 1 ? " MARBLES" : " MARBLE"); }
        case Bias: return std::abs (v - 0.5f) < 0.02f ? String ("EVEN") : String (v < 0.5f ? "LOW -" : "HIGH +") + String (roundToInt (std::abs (v - 0.5f) * 24)); case Repeats: return String (repeatsOf (s)) + (repeatsOf (s) > 1 ? " ECHOES" : " ECHO"); case Tone: return v < 0.01f ? String ("CRYSTAL") : String (roundToInt (16 - v * 11.5f)) + " BIT"; default: return v < 0.01f ? String ("OFF") : pc;
    }
}
void DejaEditor::paintPanel (Graphics& g)
{
    const int l = lights(); for (int i = 0; i < 8; ++i) light (g, { 692 + 24 * (float) i, 438, 16, 16 }, led[i], true, 7);
    if (l & 1) light (g, { 620, 468, 80, 80 }, 1, true, 14); if (flash > 0) light (g, { 746, 476, 64, 64 }, 1, true, 12); if (l & 2) light (g, { 846, 476, 64, 64 }, 1, true, 12);
    handText (g, "KEEP IT", 660, 573, 25, 1, ink); handText (g, "RANDOM", 778, 573, 22, 1, ink); handText (g, "ON", 878, 573, 22, 1, ink);
}
void DejaEditor::tickPanel()
{
    if (stage == nullptr) return; float level = 0; if (stage->live.on) { if (stage->running) level = jlimit (0.0f, 1.0f, std::sqrt (dejaProc.engine.wetLevel.load()) * 1.35f); else for (auto& p : stage->pings) level = jmax (level, std::exp (-p.age * 4) * p.level); } meter += (level - meter) * (level > meter ? 0.6f : 0.2f);
    bool change = false; for (int i = 0; i < 8; ++i) { const float w = jlimit (0.0f, 1.0f, meter * 8.6f - (float) i); if (std::abs (w - led[i]) > 0.03f || (w == 0 && led[i] != 0)) { led[i] = w; change = true; } } if (change) redraw ({ 678, 424, 200, 44 });
}
