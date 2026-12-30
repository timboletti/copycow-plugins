#include "Editor.h"
#include "Monitors.h"
#include <map>
#include <tuple>
using namespace cowui;
using namespace deja;
using DP = DejaProcessor;

namespace
{
// Hinweis beim Drueberfahren: was man hoert, dazu die versteckte Bedienung
String tipFor (const String& n)
{
    static const std::map<String, String> h {
        { "TIME", "Time from one echo to the next. In notes with SYNC, in milliseconds without." }, { "REPEATS", "How many echoes every sound gets, 1 to 14." }, { "JITTER", "0 is right on the beat, further up the echoes stumble early and late." },
        { "RATTLE", "Some echoes burst into two, three or four fast ones. The further up, the more of them. 0 is off." }, { "DEJA MOO", "Left: every echo is a new throw. Middle: the same pattern again and again. Right: same echoes, mixed-up order." },
        { "LENGTH", "How many echoes until the pattern starts over, 1 to 16. Each one gets its own screen." }, { "HOLES", "Some echoes stay silent. The further up, the more gaps. 0 plays them all." }, { "NOTES", "Which pitches are allowed: any, only the scale, only a chord or only octaves." },
        { "SPREAD", "How far the pitches scatter. At 0 every echo keeps the original pitch." }, { "BIAS", "Left makes the echoes lower, right higher. The middle is even." }, { "GLIDE", "Echoes slide in from the note before. Further up they take longer. 0 is off." }, { "TONE", "0 is crystal clear. Further up the echoes break into fewer and fewer bits." },
        { "WIDE", "How far the echoes spread to the left and right. 0 is mono." }, { "MIX", "Your dry sound against the echoes." }, { "NEW", "Every echo is a new throw, nothing repeats." }, { "SAME", "The pattern on the screens repeats." }, { "SHUFFLE", "The same echoes in another order." },
        { "KEEP IT", "Holds the pattern you just heard. Click again to let it go." }, { "TONES", "Keeps the pitches while the rhythm keeps rolling. RANDOM and ROLL ALL respect it too." }, { "BEAT", "Keeps the rhythm, holes and bursts while the pitches keep rolling. RANDOM and ROLL ALL respect it too." },
        { "RANDOM", "Rolls a whole new sound. TONES and BEAT stay if they are lit." }, { "ON", "Effect on or off." }, { "SYNC", "On: TIME follows the tempo of the song. Off: TIME runs free." }, { "SCALE", "Which notes are allowed. Click for the next scale." }, { "ROLL ALL", "Rolls every marble again." },
        { "MARBLE", "Drag up or down to tune this echo, sideways to push it early or late. A click rolls it again." }, { "NUMBER", "Click to make a hole: this echo stays silent." }, { "HOLE", "This echo is silent. Click to bring it back." }, { "UNDO", "Undo: takes back the last change you made, a preset, RANDOM or a marble too." }, { "REDO", "Redo: brings back what you just took back." }, { "COW", "Off shows only the notes as calm bars. The sound stays the same." } };
    const auto i = h.find (n); return i == h.end() ? String() : i->second;
}
const Colour bright (0xffc3a6ff), bar (0xff120e30), offKey (0xff2b2060), word (0xffd9d0ff);
const char* const zones[3] = { "NEW", "SAME", "SHUFFLE" }; const Point<float> zoneLamp[3] = { { 596, 524 }, { 672, 484 }, { 748, 524 } }, zoneName[3] = { { 582, 501 }, { 672, 463 }, { 770, 501 } };
constexpr float pi = MathConstants<float>::pi;
String timeText (const Settings& s) { return s.sync ? String (kNoteNames[noteOf (s.v[Timing])]) : String (roundToInt (seconds (s, 120) * 1000)) + " MS"; }
String signedText (float s) { const int n = roundToInt (s); return (n > 0 ? "+" : "") + String (n); }
}

//==============================================================================
// Die Monitorwand: ein Bildschirm je Murmel. Die Hoehe ist der Ton, die Farbe die Seite. Kommt ihr Echo, laeuft im Bild ihre Kuh vorbei
struct DejaEditor::Stage : Screen
{
    Stage (DejaEditor& e) : Screen (e.dejaProc, 270, 972), ed (e), proc (e.dejaProc), en (proc.engine)
    {
        seen = en.numHits.load(); lastNow = en.now.load(); lastMs = Time::getMillisecondCounterHiRes(); live = proc.liveSettings();
        Random r (5); for (auto& n : noise) { n = Image (Image::ARGB, 48, 60, true); for (int y = 0; y < 60; ++y) for (int x = 0; x < 48; ++x) n.setPixelAt (x, y, Colour (0xffcdc3ff).withAlpha (r.nextFloat() * 0.42f)); }
    }
    using P = Point<float>; struct Echo { float t, g, s, p; int k, part, parts; bool hole; }; struct Throw { float t, z; std::vector<Echo> e; }; struct Last { Echo e; float age, level; Colour c; };
    struct Fly { P a, b; float u, hop, level; Colour c; };
    struct Box { Rectangle<float> r, glass; float perSemi; };

    bool cows() const { return proc.cows != 0; }
    Box box (int k) const
    {
        const int L = lengthOf (live), rows = L > 8 ? 2 : 1, n = (L + rows - 1) / rows, row = k / n; const float gap_ = 7, wide = jmin (rows > 1 ? 118.0f : L < 5 ? 200.0f : 170.0f, (948 - gap_ * (float) (n - 1)) / (float) n); const int here = row ? L - n : n;
        static constexpr float wobble[8] = { 0, 6, -3, 5, 1, 7, -2, 4 }; const float x = (972 - (float) here * wide - (float) (here - 1) * gap_) / 2 + (float) (k - row * n) * (wide + gap_), h_ = rows > 1 ? (cows() ? 85.0f : 93.0f) : cows() ? 126.0f : 178.0f, y = 44 + (float) row * (h_ + 7) + wobble[k % 8] * (rows > 1 ? 0.4f : cows() ? 1.0f : 0.7f);
        const Rectangle<float> r (x, y, wide, h_), glass (x + 7, y + 7, wide - 14, h_ - 24); return { r, glass, (glass.getHeight() / 2 - 11) / 17 };
    }
    P place (int k, float beat, float semis, bool hole) const { const auto b = box (k); return { b.r.getCentreX() + (beat * 2 - 1) * live.v[Jitter] * b.r.getWidth() * 0.28f, b.glass.getCentreY() - (hole ? 0 : jlimit (-17.0f, 17.0f, semis) * b.perSemi) }; }

    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); time += (float) jlimit (0.0, 0.2, (ms - lastMs) / 1000); lastMs = ms; live = proc.liveSettings(); const int L = lengthOf (live); const int64_t now = en.now.load(); awake = now != lastNow ? 10 : jmax (0, awake - 1); lastNow = now; const bool was = running; running = awake > 0; if (was != running) throws.clear();
        const int total = en.numHits.load (std::memory_order_acquire); if (total - seen > Engine::kHits / 2 || total < seen) seen = jmax (0, total - 4);
        for (; seen < total; ++seen) { const auto& h = en.hits[(size_t) (seen % Engine::kHits)]; Throw t { time - (float) ((double) (now - h.at.load()) / en.rate()), h.size.load(), {} }; for (int i = 0; i < jmin (Engine::kShown, h.count.load()); ++i) { const auto& z = h.echo[(size_t) i]; t.e.push_back ({ z.t.load(), z.g.load(), z.s.load(), z.p.load(), z.k.load(), z.part.load(), z.parts.load(), z.hole.load() }); } add (std::move (t)); }
        if (! running && time > nextDemo) demo();
        throws.erase (std::remove_if (throws.begin(), throws.end(), [this] (const Throw& t) { return t.e.empty() || time - t.t > t.e.back().t + 1.6f; }), throws.end());
        lit.fill (0); for (auto& q : last) q.age = -1; flies.clear(); const P start = cows() ? P (272, 196) : P (box (0).r.getX() - 6, 120);
        for (auto& t : throws)
        {
            P from = start; float since = 0; const float a = time - t.t;
            for (auto& e : t.e)
            {
                if (e.k >= L) continue; const auto m = en.marble (e.k); const float level = std::sqrt (e.g) * t.z, h = a - e.t; const Colour c = wall::hue (e.p); auto to = place (e.k, m.b, e.s, e.hole); if (e.parts > 1) to.x += ((float) e.part - (float) (e.parts - 1) / 2) * 13;
                if (h >= 0 && h < 1.6f) { const float g = std::exp (-h * (e.hole ? 9.0f : 3.6f)) * jmin (1.0f, 0.4f + level); if (g > lit[(size_t) e.k]) { lit[(size_t) e.k] = g; last[(size_t) e.k] = { e, h, level, c }; } }
                if (a >= since && a < e.t) flies.push_back ({ from, to, (a - since) / jmax (0.02f, e.t - since), jlimit (18.0f, 50.0f, 16 + (e.t - since) * 60) * (live.v[Glide] > 0.01f ? 0.35f : 1.0f), e.hole ? 0.35f : level, c }); from = to; since = e.t;
            }
        }
        const float wanted = flies.empty() ? 0.0f : jlimit (-5.0f, 7.0f, (path (flies.back(), flies.back().u).x - 272) / 90); look += (wanted - look) * 0.15f; float twitch = 0; for (float g : lit) twitch = jmax (twitch, g); ears += (twitch * 0.16f - ears) * 0.5f;
        const int now_ = L * 2 + (cows() ? 1 : 0); for (int k = 0; k < L; ++k) { const auto m = en.marble (k); const auto to = place (k, m.b, pitchOf (live, m), isHole (live.v[Holes], m)); auto& q = at[(size_t) k]; if (now_ != laid) q = to; q += (to - q) * 0.3f; } laid = now_;
        level = 0; for (auto& q : last) if (q.age >= 0 && ! q.e.hole) level = jmax (level, std::exp (-q.age * 4) * q.level);
    }
    void add (Throw t) { std::sort (t.e.begin(), t.e.end(), [] (const Echo& a, const Echo& b) { return a.t < b.t; }); throws.push_back (std::move (t)); if (throws.size() > 5) throws.erase (throws.begin()); }
    void demo()   // ohne laufenden Ton zeigt das Display trotzdem, was passiert. An den Murmeln selbst aendert sich dabei nichts
    {
        Throw t { time, 0.85f, {} }; const double T = seconds (live, proc.bpmNow.load()); const int n = lengthOf (live), r = jmin (repeatsOf (live), (int) (9 / T) + 1);
        for (int i = 1; i <= r; ++i) { const int k = (demoAt++) % n; const auto m = en.marble (k); const bool hole = isHole (live.v[Holes], m); const int parts = hole ? 1 : bitsOf (live.v[Rattle], m); const double begin = jmax (0.05, i * T + (m.b * 2 - 1) * live.v[Jitter] * 0.62 * T); for (int q = 0; q < parts; ++q) t.e.push_back ({ (float) (begin + q * T / parts), hole ? 0.0f : std::pow (0.07f, (float) i / ((float) r + 1.5f)) * (0.55f + 0.55f * m.d) * std::pow (0.78f, (float) q), pitchOf (live, m), panOf (live, m), k, q, parts, hole }); }
        nextDemo = time + t.e.back().t + 1.2f; add (std::move (t));
    }
    P path (const Fly& f, float u) const { const float gl = live.v[Glide] > 0.01f ? 0.35f + live.v[Glide] * 0.65f : 0.0f, e = u + (u * u * (3 - 2 * u) - u) * gl; return { f.a.x + (f.b.x - f.a.x) * u, jmax (44.0f, f.a.y + (f.b.y - f.a.y) * e - std::sin (u * pi) * f.hop) }; }

    //==========================================================================
    // Was sich nicht bewegt: Wand, Kabel, Gehaeuse, Pult
    void still (Graphics& g)
    {
        const bool c = cows(); const int L = lengthOf (live); g.setGradientFill (ColourGradient (Colour (0xff0b0820), 0, 34, Colour (0xff1a1040), 0, 240, false)); g.fillRect (0, 0, 972, 270);
        if (c) for (int k = 0; k < 9; ++k) { const float x = (float) k; Path p; p.startNewSubPath (60 + x * 110, 240); p.cubicTo (40 + x * 112, 200, 120 + x * 104, 190, 70 + x * 110, 34); g.setColour (Colour (0xff241a4e)); g.strokePath (p, PathStrokeType (3)); }
        for (int k = 0; k < L; ++k) wall::cabinet (g, box (k).r); if (! c || L > 8) return;
        Path d; d.startNewSubPath (90, 240); d.lineTo (130, 202); d.lineTo (842, 202); d.lineTo (882, 240); d.closeSubPath(); g.setGradientFill (ColourGradient (Colour (0xff3a2d66), 0, 196, Colour (0xff150e2c), 0, 240, false)); g.fillPath (d); g.setColour (violet); g.strokePath (d, PathStrokeType (1.5f));
        g.setColour (cream); g.fillRoundedRectangle (374, 204, 18, 22, 3); { Path q; q.addCentredArc (393, 214, 6, 6, 0, 0.2f, pi - 0.2f, true); g.strokePath (q, PathStrokeType (3)); } wall::oval (g, 383, 205, 8, 2.5f, 0, Colour (0xff3b2416));
    }
    void scene (Graphics& g, float scale)
    {
        const bool c = cows(); const int L = lengthOf (live), key = L * 4 + (c ? 1 : 0); if (key != backKey || std::abs (scale - backScale) > 0.01f) { backKey = key; backScale = scale; back = Image (Image::RGB, roundToInt (972 * scale), roundToInt (270 * scale), false); Graphics q (back); q.addTransform (AffineTransform::scale (scale)); still (q); }
        g.setOpacity (1.0f); g.drawImage (back, Rectangle<float> (0, 0, 972, 270)); for (int k = 0; k < L; ++k) monitor (g, k); const float glide = live.v[Glide] > 0.01f ? 0.35f + live.v[Glide] * 0.65f : 0.0f;
        if (glide > 0) for (int k = 0; k + 1 < L; ++k)   // GLIDE: Rutschen von Schirm zu Schirm
        {
            if (hole (k) || hole (k + 1) || (L > 8 && k == (L + 1) / 2 - 1)) continue; const P a = at[(size_t) k].translated (0, size (k) + 3), b = at[(size_t) k + 1].translated (0, size (k + 1) + 3); const float m = (a.x + b.x) / 2; for (int d = 3; d >= 0; d -= 3) { const float y = (float) d; Path p; p.startNewSubPath (a.x, a.y + y); p.cubicTo (m, a.y + y, m, b.y + y, b.x, b.y + y); g.setColour ((d ? Colour (0xff8a5f1f) : wall::gold).withAlpha (glide * 0.8f)); g.strokePath (p, PathStrokeType (2.2f)); }
        }
        if (c)
        {
            if (L <= 8) { for (int k = 0; k < 16; ++k) { const bool on = k < L && ! hole (k); g.setColour (on ? wall::mix (wall::hue (panOf (live, en.marble (k))), Colours::white, lit[(size_t) k] * 0.8f).withAlpha (0.55f + lit[(size_t) k] * 0.45f) : Colour (0xff3b2f6b)); g.fillRoundedRectangle (430 + (float) (k % 8) * 48, k > 7 ? 221.0f : 209.0f, 34, 7, 2); }
                for (int i = 0; i < 3; ++i) { const float u = std::fmod (time * 0.5f + (float) i / 3, 1.0f), x = 383 + std::sin (u * 9 + (float) i) * 4, y = 200 - u * 20; g.setColour (Colours::white.withAlpha (0.22f * std::sin (u * pi))); g.drawEllipse (x - 3, y - 3, 6, 6, 1.6f); } }
            for (int k = 0; k < L; ++k) if (behind (k)) label (g, k); wall::guard (g, 272, 246, L > 8 ? 0.5f : 0.66f, look, ears);
        }
        for (auto& f : flies)
        {
            const P p = path (f, f.u); if (! c) { wall::dot (g, p.x, p.y, 4, Colours::white); continue; }
            for (int i = 8; i > 0; --i) { const float u = f.u - (float) i * 0.035f; if (u < 0) continue; const P q = path (f, u); wall::dot (g, q.x, q.y, 2.5f + 5 * f.level, f.c.withAlpha (0.3f * (1 - (float) i / 9))); } wall::marble (g, p, 5 + 7 * f.level, f.c, 0.8f, f.u * 7);
        }
    }
    bool hole (int k) const { return isHole (live.v[Holes], en.marble (k)); }
    float size (int k) const { const auto b = box (k); return jmin (12 + 9 * en.marble (k).d, b.glass.getWidth() * 0.27f, b.glass.getHeight() * 0.21f); }
    // Die Mattscheibe ohne Kuh und Kugel aendert sich nur beim Aufleuchten. Ihr Verlauf ist teuer, also merken
    struct Pane { Image image; std::array<float, 10> key {}; };
    void pane (Graphics& g, int k, Rectangle<float> s, Colour col, float light, bool gone, int parts, float perSemi)
    {
        light = std::round (light * 40) / 40; const auto area = s.expanded (3).transformedBy (toCanvas).getSmallestIntegerContainer(); auto& q = panes[(size_t) k]; const std::array<float, 10> key { s.getX(), s.getY(), s.getWidth(), s.getHeight(), (float) (col.getARGB() >> 12), (float) (col.getARGB() & 0xfff), light, gone ? 0.0f : (float) parts, toCanvas.mat00, toCanvas.mat11 };
        if (q.key != key || q.image.isNull())
        {
            q.key = key; if (q.image.getWidth() != area.getWidth() || q.image.getHeight() != area.getHeight()) q.image = Image (Image::RGB, jmax (1, area.getWidth()), jmax (1, area.getHeight()), false);
            Graphics p (q.image); p.addTransform (toCanvas.translated (-area.getPosition().toFloat())); const float X = s.getX(), Y = s.getY(), GW = s.getWidth(), GH = s.getHeight(); p.setGradientFill (ColourGradient (wall::mix (col, wall::glassBlack, gone ? 0.92f : 0.72f - light * 0.35f), s.getCentreX(), s.getCentreY(), wall::glassBlack, s.getCentreX() + jmax (GW, GH) * 0.75f, s.getCentreY(), true)); p.fillRect (s.expanded (5));
            if (! gone) { for (int n : { -12, 0, 12 }) { p.setColour (col.withAlpha (n ? 0.16f : 0.42f)); p.fillRect (X, s.getCentreY() - (float) n * perSemi - 0.5f, GW, 1.0f); } p.setColour (Colour (0xff05030c)); for (int i = 1; i < parts; ++i) p.fillRect (X + GW * (float) i / (float) parts - 1, Y, 2.0f, GH); }   // RATTLE teilt das Bild
        }
        g.setOpacity (1.0f); g.drawImageTransformed (q.image, AffineTransform::translation (area.getPosition().toFloat()).followedBy (toCanvas.inverted()));
    }
    void monitor (Graphics& g, int k)
    {
        const auto m = en.marble (k); const auto b = box (k); const auto s = b.glass; const bool c = cows(), gone = hole (k); const float light = lit[(size_t) k], X = s.getX(), Y = s.getY(), GW = s.getWidth(), GH = s.getHeight(), lean = (m.b * 2 - 1) * live.v[Jitter], r = size (k); const Colour col = wall::hue (panOf (live, m)); const P p = at[(size_t) k]; const int parts = bitsOf (live.v[Rattle], m); const auto& q = last[(size_t) k];
        if (light > 0.04f && ! gone) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (0, 34, 972, 204); g.excludeClipRegion (b.r.reduced (3).toNearestInt()); wall::glow (g, b.r.getCentre(), b.r.getWidth() * 0.35f, b.r.getWidth() * 0.95f, col.withAlpha (0.5f * light)); g.setColour (wall::mix (col, Colours::white, 0.4f).withAlpha (jmin (1.0f, light * 1.4f))); g.drawRoundedRectangle (b.r, 9, 2); }
        const auto tube = wall::tube (s);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (tube); pane (g, k, s, col, light, gone, gone ? 1 : parts, b.perSemi);
            if (gone) { g.setOpacity (c ? 0.85f : 0.4f); { Graphics::ScopedSaveState low (g); g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImage (noise[(size_t) ((c ? (int) (time * 14) : 0) + k) & 3], s); } if (GW > 70) { g.setColour (Colours::black); g.fillRect (s.getCentreX() - 27, s.getCentreY() - 10, 54.0f, 18.0f); text (g, "NO COW", s.getCentreX(), s.getCentreY() + 5, Colours::white, 17, 1); } }
            else
            {
                if (c && q.age >= 0 && ! q.e.hole) if (const float a = jlimit (0.0f, 1.0f, q.age / 0.06f) * std::exp (-q.age * 2.4f); a > 0.03f)
                {
                    const float z = jmin (GH / 118, GW / 150), cx = s.getCentreX() - 12 * z - 10 + q.age * 26, cy = Y + GH - 7; const int id = 1 + (int) (m.q * 900); if (std::abs (lean) > 0.12f) { wall::cow (g, cx - lean * 9, cy, z, wall::hot, id, a * 0.5f, true); wall::cow (g, cx + lean * 9, cy, z, wall::cold, id, a * 0.5f, true); } else wall::cow (g, cx, cy, z, wall::mix (col, Colours::white, 0.35f), id, a * 0.9f, std::sin (q.age * 16) > 0);
                }
                const float bob = c && q.age >= 0 ? std::sin (jmin (1.0f, q.age * 5) * pi) * 5 * q.level : 0;
                if (! c) { const float w_ = jmin (26.0f, GW * 0.4f) * (parts > 1 ? 1.5f : 1.0f), one = w_ / (float) parts, y0 = s.getCentreY(); for (int j = 0; j < parts; ++j) { const float x = p.x - w_ / 2 + (float) j * one, thin = one - (parts > 1 ? 2.0f : 0.0f); g.setColour (col.withAlpha (0.3f + light * 0.5f)); g.fillRect (x, jmin (y0, p.y), thin, jmax (2.0f, std::abs (y0 - p.y))); g.setColour (light > 0.3f ? Colours::white : col); g.fillRect (x, p.y - 2, thin, 4.0f); } }
                else
                {
                    if (std::abs (lean) > 0.06f && parts < 2) { wall::marble (g, p.translated (-lean * 11, 0), r, wall::hot, 0, m.b * 6, 0.4f); wall::marble (g, p.translated (lean * 11, 0), r, wall::cold, 0, m.b * 6, 0.4f); }
                    if (parts < 2) wall::marble (g, p.translated (0, -bob), r * (1 + light * 0.16f), col, light, m.b * 6 + light * 2); else for (int j = 0; j < parts; ++j) wall::marble (g, p.translated (((float) j - (float) (parts - 1) / 2) * r * 0.98f, -(float) (j % 2) * r * 0.5f - light * 3), r * 0.58f, col, light * 0.7f, m.b * 6 + (float) j * 2);
                    g.setColour (Colours::white.withAlpha (0.045f)); g.fillRect (X, Y + std::fmod (time * 38 + (float) k * 37, GH + 50) - 25, GW, 16.0f);
                }
            }
            ColourGradient shine (Colours::white.withAlpha (0.24f), X, Y, Colours::white.withAlpha (0.0f), X + GW * 0.7f, Y + GH * 0.8f, false); shine.addColour (0.32, Colours::white.withAlpha (0.05f)); shine.addColour (0.33, Colours::white.withAlpha (0.0f)); g.setGradientFill (shine); { const float u = GW * 0.7f, v = GH * 0.8f, d = (u * u + v * v) * 0.335f; Path lit_; lit_.addTriangle (X - 6 - 6 * v / u, Y - 6 - 6 * u / v, X + d / u + 6 * v / u, Y - 6, X - 6, Y + d / v + 6 * u / v); g.fillPath (lit_); }   // dahinter ist er durchsichtig
        }
        g.setColour (Colour (0xff05030c)); g.strokePath (tube, PathStrokeType (2.5f)); wall::dot (g, b.r.getRight() - 11, b.r.getBottom() - 9, 3, light > 0.12f ? wall::hot : Colour (0xff5a1c3c)); if (held == k && dragged) { g.setColour (Colours::white); g.drawEllipse (p.x - r - 5, p.y - r - 5, 2 * r + 10, 2 * r + 10, 1.5f); }
    }
    bool behind (int k) const { const auto r = box (k).r; return cows() && r.getX() < 316 && r.getX() + 83 > 222 && r.getBottom() > (lengthOf (live) > 8 ? 200 : 160); }   // Schrift hinter der Waechterkuh
    void label (Graphics& g, int k) { const auto b = box (k).r; text (g, hole (k) ? String (k + 1) + " x" : b.getWidth() > 74 ? "CAM " + String (k + 1) + " " + signedText (pitchOf (live, en.marble (k))) : String (k + 1), b.getX() + 9, b.getBottom() - 5, lit[(size_t) k] > 0.1f ? Colours::white : Colour (0xffb7a9ea), 16); }
    void paintMain (Graphics& g) override
    {
        const float grit = live.v[Tone], real = jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const bool pixels = grit > 0.3f && cows(); const float res = pixels ? jmin (real, 1 / (1.2f + (grit - 0.3f) * 1.8f)) : real; const int w_ = roundToInt (966 * res), h_ = roundToInt (204 * res), L = lengthOf (live), zone = zoneOf (live), kind = kindOf (live);
        if (canvas.getWidth() != w_ || canvas.getHeight() != h_) canvas = Image (Image::RGB, w_, h_, false); { Graphics q (canvas); toCanvas = AffineTransform::translation (-3, -34).scaled ((float) w_ / 966, (float) h_ / 204); q.addTransform (toCanvas); scene (q, real); }
        { Graphics::ScopedSaveState save (g); g.setOpacity (1.0f); g.setImageResamplingQuality (pixels ? Graphics::lowResamplingQuality : Graphics::mediumResamplingQuality); g.drawImage (canvas, Rectangle<float> (3, 34, 966, 204)); }
        for (int k = 0; k < L; ++k) if (! behind (k)) label (g, k);
        g.setColour (bar); g.fillRect (3, 3, 966, 31); g.fillRect (3, 238, 966, 29); static const char* const says[3] = { "EVERY ECHO IS A NEW THROW", "YOU HAVE HEARD THIS BEFORE", "SAME MARBLES, OTHER ORDER" }; header (g, turnBox (0).getX() - 18, over < 0 ? says[zone] : over ? "REDO" : "UNDO", over < 0 ? bright : mint); for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.history.canRedo() : proc.history.canUndo());
        auto button = [&] (const String& n, bool on, Rectangle<float> r) { g.setColour (on ? wall::lilac : offKey); g.fillRect (r); text (g, n, r.getCentreX(), 258, on ? dark : word, 21, 1); }; button ("SYNC", live.sync, keySync); button (notesText (live), kind == Scale || kind == Chord, keyScale); button ("ROLL ALL", false, keyRoll);
        text (g, "DRAG A MARBLE TO TUNE IT. CLICK ROLLS IT. ITS NUMBER MAKES A HOLE", 290, 258, Colour (0xffa99be0), 19);
        const bool c = cows(); text (g, "COW", 910, 258, bright, 21, 2); g.setColour (c ? Colour (0xff1d5a58) : bar); g.fillRoundedRectangle (918, 244.5f, 38, 16, 8); g.setColour (c ? mint : Colour (0xff6d5a9e)); g.drawRoundedRectangle (918, 244.5f, 38, 16, 8, 1.6f); wall::dot (g, c ? 948.0f : 926.0f, 252.5f, 5, c ? mint : Colour (0xff8f7fd0));
    }
    // Rueckgaengig und wieder vor, fest ganz rechts oben, gespiegelt zu den Presets (Regel vom 30.12.2026)
    int over = -1; static Rectangle<float> turnBox (int i) { return { 886 + 40 * (float) i, 7, 36, 24 }; } int turnAt (P p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? wall::lilac : offKey.brighter (0.15f)) : offKey.withAlpha (0.7f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());   // Taste wie unten, Pfeil als offener Bogen
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : word.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void mouseMove (const MouseEvent& e) override { over = turnAt (e.position); } void mouseExit (const MouseEvent&) override { over = -1; }
    static String notesText (const Settings& s) { const String n (kScaleNames[s.scale]); switch (kindOf (s)) { case Free: return "ANY NOTE"; case Scale: return n + " SCALE"; case Chord: return n + " CHORD"; default: return "OCTAVES"; } }

    //==========================================================================
    int screenAt (P p) const { for (int k = 0; k < lengthOf (live); ++k) if (box (k).r.contains (p)) return k; return -1; }
    bool onNumber (int k, P p) const { return p.y > box (k).r.getBottom() - 18; }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; if (const int t = turnAt (p); t >= 0) { const auto what = t ? proc.history.redo() : proc.history.undo(); message (t ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what == "SETTING" ? String ("MARBLES") : what); ed.redraw(); return; } if (keySync.contains (p)) ed.toggle ("sync", "SYNC"); else if (keyScale.contains (p)) { const int s = (roundToInt (proc.value ("scale")) + 1) % kScales, kind = kindOf (proc.settings()); proc.setParam ("scale", (float) s); if (kind != Scale && kind != Chord) proc.setParam ("notes", 0.375f); proc.dirty = true; message ("SCALE", kScaleNames[s]); }
        else if (keyRoll.contains (p)) ed.rollAll(); else if (keyCow.contains (p)) { const bool on = ! cows(); ed.setCows (on); message ("COW", on ? "BACK ON THE NIGHT SHIFT" : "OUT TO GRAZE"); }
        else if (const int k = screenAt (p); k >= 0) { if (onNumber (k, p) || hole (k)) ed.hole (k); else { held = k; dragged = false; first = en.marble (k); firstPitch = pitchOf (proc.settings(), first); } }
    }
    void mouseDown (const MouseEvent& e) override { held = -1; Screen::mouseDown (e); }
    // Hoch und runter stimmt die Murmel, seitlich kommt sie frueher oder spaeter
    void mouseDrag (const MouseEvent& e) override
    {
        if (held < 0 || browser) return; const auto d = e.getOffsetFromDragStart().toFloat(); if (! dragged) { if (std::abs (d.x) + std::abs (d.y) < 5) return; dragged = true; side = std::abs (d.x) > std::abs (d.y) * 1.3f; } const auto s = proc.settings(); auto m = first; const auto b = box (held); const String name = "MARBLE " + String (held + 1);
        if (side) { if (s.v[Jitter] < 0.02f) { message ("JITTER IS 0", "TURN IT UP FIRST"); return; } m.b = jlimit (0.0f, 1.0f, first.b + d.x / (b.r.getWidth() * s.v[Jitter] * 0.56f)); message (name, m.b < 0.47f ? "EARLY" : m.b > 0.53f ? "LATE" : "ON THE BEAT"); }
        else { if (s.v[Spread] < 0.02f) { message ("SPREAD IS 0", "TURN IT UP FIRST"); return; } const float q = (firstPitch - d.y / b.perSemi - (s.v[Bias] - 0.5f) * 24) / (s.v[Spread] * 24); m.a = jlimit (0.0f, 1.0f, 0.5f + std::copysign (std::pow (std::abs (q), 1 / 1.2f), q) / 2); message (name, std::abs (q) > 1.02f ? String ("MORE SPREAD FOR MORE") : signedText (pitchOf (s, m)) + " SEMI"); }
        en.setMarble (held, m); en.keep(); proc.dirty = true;
    }
    void mouseUp (const MouseEvent&) override { const int k = held; held = -1; if (k >= 0) { if (dragged) proc.history.poke(); else ed.roll (k); } }
    String tipMain (P p) override { if (const int t = turnAt (p); t >= 0) return tipFor (t ? "REDO" : "UNDO"); if (keySync.contains (p)) return tipFor ("SYNC"); if (keyScale.contains (p)) return tipFor ("SCALE"); if (keyRoll.contains (p)) return tipFor ("ROLL ALL"); if (keyCow.contains (p)) return tipFor ("COW"); const int k = p.y > 34 && p.y < 238 ? screenAt (p) : -1; return k < 0 ? String() : tipFor (hole (k) ? "HOLE" : onNumber (k, p) ? "NUMBER" : "MARBLE"); }

    const Rectangle<float> keySync { 14, 241, 52, 23 }, keyScale { 72, 241, 118, 23 }, keyRoll { 196, 241, 82, 23 }, keyCow { 874, 238, 90, 29 };
    DejaEditor& ed; DejaProcessor& proc; Engine& en; Settings live; std::vector<Throw> throws; std::vector<Fly> flies; std::array<P, kMarbles> at {}; std::array<float, kMarbles> lit {}; std::array<Last, kMarbles> last {}; std::array<Image, 4> noise; Image canvas, back; std::array<Pane, kMarbles> panes; AffineTransform toCanvas; int backKey = -1, laid = -1; float backScale = 0;
    double lastMs = 0; int64_t lastNow = 0; float time = 100, nextDemo = 100.4f, look = 0, ears = 0, level = 0; int seen = 0, awake = 0, demoAt = 0, held = -1; bool running = false, dragged = false, side = false; Marble first; float firstPitch = 0;
};

// Pegel im eigenen Fenster: links was hineingeht, rechts die Echos. Die Spitze bleibt kurz stehen
struct DejaEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (DejaProcessor& p) : en (p.engine) { setTooltip ("How loud it is: IN is what comes in, FX is the echoes alone. Pink is close to clipping."); setTitle ("Level"); }
    static constexpr int count = 28;
    void tick (bool on, float show)   // show: Vorschau, solange nichts laeuft
    {
        for (int k = 0; k < 2; ++k) { const float a = k ? (on ? en.wetLevel.load() : 0.0f) : en.inLevel.load(), want = show >= 0 ? (k && on ? jlimit (0.0f, 1.0f, show) * 0.8f : 0.0f) : jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (a, -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        std::array<int, 4> now { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (now != shown) { shown = now; repaint(); }
    }
    static int bars (float v) { return roundToInt (v * count); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 22.0f : 6.0f; for (int i = 0; i < count; ++i) { const bool on = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1; g.setColour ((i > 24 ? pink : i > 19 ? yellow : mint).withAlpha (on ? 1.0f : 0.16f)); g.fillRect (x, 233 - (float) i * 8, 12.0f, 5.5f); }
            text (g, k ? "FX" : "IN", x + 6, 259, pale, 16, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    Engine& en; float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
DejaEditor::DejaEditor (DejaProcessor& p) : CowEditor (p, 912, "DEJA-MOO", "HEARD THIS BULL BEFORE", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "DEJA-MOO"), dejaProc (p)
{
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130); meter = std::make_unique<Meter> (dejaProc); place (*meter, { 1048, 130, 40, 270 });
    auto put = [this] (int k, float kx, float ky, float r, float ly, float font) { const char* label = kKnobNames[k]; const String id = DP::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, r, ly, font, k, label, tipFor (label) }); };
    put (Timing, 100, 552, 54, 633, 28); put (Repeats, 238, 552, 54, 633, 28); put (Jitter, 358, 552, 37, 633, 25); put (Rattle, 462, 552, 37, 633, 25); put (DejaMoo, 672, 560, 54, 633, 28); put (Length, 836, 560, 37, 633, 25); put (Holes, 940, 560, 37, 633, 25);
    for (auto& k : { std::pair<int, float> { Notes, 88 }, { Spread, 206 }, { Bias, 324 }, { Glide, 442 }, { Tone, 570 }, { Wide, 674 }, { Mix, 944 } }) put (k.first, k.second, 754, 37, 818, 25);
    auto round = [] (int cx, int cy, int r) { return Rectangle<int> (2 * r, 2 * r).withCentre ({ cx, cy }); }; for (int i = 0; i < 3; ++i) button (Rectangle<float> (zoneLamp[i], zoneName[i]).expanded (20, 13).toNearestInt(), zones[i], [this, i] { setZone (i); });
    button (round (1042, 502, 34), "KEEP IT", [this] { keepIt(); }); button (round (1012, 592, 20), "TONES", [this] { hold (true); }); button (round (1072, 592, 20), "BEAT", [this] { hold (false); }); button (round (808, 754, 36), "RANDOM", [this] { proc.randomise(); flash = 6; screen->browser = false; }); button (round (1046, 754, 36), "ON", [this] { toggle ("on", "DEJA-MOO"); });
    finish(); attachLamp (updates, "deja-moo");
    hood.attach (content(), *badge, pixelFace(), "DEJA-MOO", JucePlugin_VersionString, dejaProc.hood, [this] (const String& a, const String& b) { say (a, b); dejaProc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
DejaEditor::~DejaEditor() { stopTimer(); }
void DejaEditor::tickStage() { stage->tick(); }
Rectangle<float> DejaEditor::monitorAt (int k, bool glass) const { const auto b = stage->box (k); return glass ? b.glass : b.r; }
void DejaEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { addPress (r, n, std::move (f), tipFor (n)); }
// TIME geht in SYNC von Note zu Note, was zaehlt oder rastet eine Stufe weiter
float DejaEditor::knobStep (int i) const { switch (specs[(size_t) i].target) { case Timing: return proc.value ("sync") > 0.5f ? 1.0f / (kNotes - 1) : 0.01f; case Length: return 1.0f / (kMarbles - 1); case Repeats: return 1.0f / (kEchoes - 1); case Notes: return 1.0f / 3; default: return 0.01f; } }
void DejaEditor::setZone (int z) { if (z != Same) dejaProc.letGo = z == New ? 0.1f : 0.8f; else if (zoneOf (dejaProc.settings()) != Same) dejaProc.engine.keep(); proc.setParam ("dejaMoo", (float) z / 2); changed(); say ("DEJA MOO", zones[z]); }
void DejaEditor::hold (bool tones) { toggle (tones ? "keepTones" : "keepBeat", tones ? "KEEP TONES" : "KEEP BEAT"); }
void DejaEditor::keepIt()
{
    const bool kept = zoneOf (dejaProc.settings()) == Same; if (! kept) { dejaProc.letGo = proc.value ("dejaMoo"); dejaProc.engine.keep(); } proc.setParam ("dejaMoo", kept ? dejaProc.letGo : 0.5f); changed(); say ("KEEP IT", kept ? "LET GO" : "GOT IT");
}
void DejaEditor::roll (int k)
{
    const auto s = dejaProc.settings(); if (s.keepTones && s.keepBeat) { say ("TONES AND BEAT", "BOTH KEPT"); return; } changed(); dejaProc.engine.setMarble (k, Engine::fresh (s, dejaProc.engine.marble (k), dejaProc.roll())); dejaProc.engine.keep(); say ("MARBLE " + String (k + 1), "ROLLED");
}
void DejaEditor::rollAll()
{
    const auto s = dejaProc.settings(); if (s.keepTones && s.keepBeat) { say ("TONES AND BEAT", "BOTH KEPT"); return; } for (int k = 0; k < kMarbles; ++k) dejaProc.engine.setMarble (k, Engine::fresh (s, dejaProc.engine.marble (k), dejaProc.roll())); dejaProc.engine.keep(); changed(); say ("ROLL ALL", s.keepTones ? String ("NEW BEAT") : s.keepBeat ? String ("NEW TONES") : String (lengthOf (s)) + " NEW");
}
void DejaEditor::hole (int k) { auto m = dejaProc.engine.marble (k); const bool gone = isHole (dejaProc.settings().v[Holes], m); m.hole = gone ? 0.0f : 1.0f; dejaProc.engine.setMarble (k, m); dejaProc.engine.keep(); changed(); say ("MARBLE " + String (k + 1), gone ? "BACK" : "HOLE"); }
int DejaEditor::lights() const { int l = zoneOf (dejaProc.settings()); for (auto* id : { "on", "keepTones", "keepBeat" }) l = l * 2 + (proc.value (id) > 0.5f ? 1 : 0); return l; }
String DejaEditor::knobText (int i) const
{
    const auto s = dejaProc.settings(); const int k = specs[(size_t) i].target; const float v = s.v[(size_t) k]; const String pc = String (roundToInt (v * 100)) + "%";
    switch (k)
    {
        case Timing: return timeText (s); case Spread: return v < 0.01f ? String ("NO PITCH") : "+/- " + String (roundToInt (v * 24)) + " SEMI"; case Notes: { const int q = kindOf (s); return q == Free ? String ("ANY NOTE") : q == Scale ? String (kScaleNames[s.scale]) + " SCALE" : q == Chord ? String (kScaleNames[s.scale]) + " CHORD" : String ("OCTAVES"); }
        case Glide: { const double t = glideOf (s, dejaProc.bpmNow.load()); return t <= 0 ? String ("OFF") : String (roundToInt (t * 1000)) + " MS"; }
        case Rattle: return v < 0.01f ? String ("OFF") : String (roundToInt (v * 75)) + "% BURST"; case Holes: return v < 0.01f ? String ("NO HOLES") : String (roundToInt (v * 85)) + "% SILENT";
        case DejaMoo: { const int z = zoneOf (s); return z == Same ? String ("SAME AGAIN") : z == New ? "NEW " + String (roundToInt (freshness (s) * 100)) + "%" : "SHUFFLE " + String (roundToInt (shuffling (s) * 100)) + "%"; } case Length: { const int n = lengthOf (s); return String (n) + (n > 1 ? " MARBLES" : " MARBLE"); }
        case Bias: return std::abs (v - 0.5f) < 0.02f ? String ("EVEN") : String (v < 0.5f ? "LOW -" : "HIGH +") + String (roundToInt (std::abs (v - 0.5f) * 24)); case Repeats: return String (repeatsOf (s)) + (repeatsOf (s) > 1 ? " ECHOES" : " ECHO"); case Tone: return v < 0.01f ? String ("CRYSTAL") : String (roundToInt (16 - v * 11.5f)) + " BIT"; default: return v < 0.01f ? String ("OFF") : pc;
    }
}
void DejaEditor::paintPanel (Graphics& g)
{
    for (auto& t : { std::tuple<const char*, float, float> { "ECHO", 34, 431 }, { "MEMORY", 544, 431 }, { "PITCH", 34, 679 }, { "SOUND", 524, 679 }, { "LUCK", 750, 679 }, { "OUTPUT", 896, 679 } }) tag (g, std::get<0> (t), std::get<1> (t), std::get<2> (t));
    const int zone = zoneOf (dejaProc.settings()); for (int i = 0; i < 3; ++i) { light (g, Rectangle<float> (18, 18).withCentre (zoneLamp[i]), i == zone ? 1.0f : 0.0f, true, 9); handText (g, zones[i], zoneName[i].x, zoneName[i].y, 21, 1, ink); }
    struct Tap { const char* name; float x, y, r, label, font; bool on; }; for (auto& t : { Tap { "KEEP IT", 1042, 502, 28, 550, 24, zone == Same }, { "TONES", 1012, 590, 13, 626, 18, proc.value ("keepTones") > 0.5f }, { "BEAT", 1072, 590, 13, 626, 18, proc.value ("keepBeat") > 0.5f }, { "RANDOM", 808, 754, 29, 818, 25, flash > 0 }, { "ON", 1046, 754, 29, 818, 25, proc.value ("on") > 0.5f } })
    { if (t.on) light (g, Rectangle<float> (2 * t.r, 2 * t.r).withCentre ({ t.x, t.y }), 1, true, t.r > 20 ? 12.0f : 8.0f); handText (g, t.name, t.x, t.label, t.font, 1, ink); }
}
void DejaEditor::tickPanel() { if (stage == nullptr) return; const bool on = stage->live.on; meter->setAlpha (on ? 1.0f : 0.35f); meter->tick (on, stage->running ? -1.0f : stage->level); }
