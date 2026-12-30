#include "Editor.h"
#include <tuple>
using namespace cowui;

//==============================================================================
// Die Kuh ist so lang, wie der Klang breit ist. DEPTH laeuft als Welle durch sie, TWINS stellt zwei verschobene Kuehe dazu.
// Ohne COWS steht dort ein Faecher: unten Bass, oben Hoehen, nach links und rechts, was dort wirklich zu hoeren ist
struct RusEditor::Stage : Screen
{
    explicit Stage (RusEditor& e) : Screen (e.rusProc, 250), ed (e), proc (e.rusProc) { for (auto& q : stars) for (auto& v : q) v = 0; Random sr (11); for (auto& q : stars) for (auto& v : q) v = sr.nextFloat(); for (int i = 0; i < fftSize; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / fftSize); Random r (7); for (auto& m : moths) for (auto& v : m) v = r.nextFloat(); }
    using Wave = std::function<float (float)>;
    static constexpr float z = 0.72f, ground = 222;
    static Rectangle<float> safeBox() { return { 718, 146, 52, 23 }; }
    static Rectangle<float> cowBox() { return { 318, 225, 84, 21 }; }
    // UNDO und REDO im Kaestchen, fest am rechten Ende der Preset-Zeile
    static Rectangle<float> turnBox (int i) { return { 624 + 40 * (float) i, 7, 36, 24 }; }
    static int turnAt (Point<float> p) { for (int i = 0; i < 2; ++i) if (turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }

    void tick() override
    {
        const float dt = 1.0f / 30; time += dt; const auto s = proc.liveSettings(); auto& e = proc.engine; const auto R = std::memory_order_relaxed; const bool both = s.one && s.two;
        const int now = e.tapPos.load (R); float top = 0; for (int i = 1; i < 2048; i += 7) top = jmax (top, std::abs (e.outL.get (now - i)), std::abs (e.outR.get (now - i))); running = now != last; quiet = ! running || top < 0.002f ? jmin (quiet + 1, 30) : 0; last = now; live = quiet < 10;
        phase += dt * 6.2832f * (float) ((both ? 2.4 : s.two ? 0.863 : 0.513) * rus::rateOf (s.rate)); if (running && ! both) phase = e.wave.load (R);   // beide zusammen waere als Bild zu hektisch
        auto go = [] (float& v, float w, float k) { v += (w - v) * k; }; const float hit = running ? e.hitNow.load (R) : 0, brake = running ? e.brake.load (R) : 1; if (running) bounce = e.spring.load (R); else go (bounce, s.boing ? 0.0f : 1.0f, 0.3f); go (tuck, hit, hit > tuck ? 0.8f : 0.3f);
        go (length, s.mono ? 0 : jmin (1.15f, s.width * brake * jmax (0.0f, bounce)), s.boing || std::abs (bounce - 1) > 0.01f ? 0.85f : 0.28f); go (front, s.mono ? 1 : 0, 0.3f); go (amp, s.one || s.two ? (both ? 7.0f : 34.0f) * s.sway * jmin (1.0f, s.mix * 1.7f) : 0, 0.2f); go (waves, both ? 0.045f : s.two ? 0.0205f : 0.0112f, 0.2f);
        go (twin, s.twins ? jlimit (0.0f, 0.95f, 0.25f + s.mix * 1.1f) : 0, 0.25f); go (apart, 12 + s.delay * 62, 0.25f); go (lift, 5 + s.detune * 44, 0.25f); go (tipsy, s.on && s.drunk ? s.drunkBy : 0, 0.2f); go (stoned, s.on && s.stoned ? s.stonedBy : 0, 0.12f); go (spaced, s.on && s.spaced ? s.spacedBy : 0, 0.12f); go (sag, stoned * (running ? 0.45f + 0.75f * e.sagNow.load (R) : 0.8f), 0.2f); go (dust, s.dust, 0.3f); go (tilt, tipsy * (running ? e.tipsyL.load (R) * 0.3f + std::sin (time * 0.8f) * 0.13f : std::sin (time * 0.8f) * 0.2f) - stoned * 0.16f, 0.2f);
        if (proc.cows == 0) listen();
    }
    // Fuer den Faecher: wie laut und auf welcher Seite, in 48 Baendern
    void listen()
    {
        const double sr = jmax (8000.0, proc.getSampleRate()); auto& e = proc.engine; if (live) { const int now = e.tapPos.load() - fftSize; for (int c = 0; c < 2; ++c) { auto& b = spec[c]; std::fill (b.begin(), b.end(), 0.0f); for (int i = 0; i < fftSize; ++i) b[(size_t) i] = (c ? e.outR : e.outL).get (now + i) * window[(size_t) i]; fft.performFrequencyOnlyForwardTransform (b.data(), true); } }
        for (int i = 0; i < bands; ++i)
        {
            float loud = 0, turn = 0; if (live) { const double f = bandHz (i) * fftSize / sr; const int k0 = jlimit (1, fftSize / 2 - 1, (int) f), k1 = jlimit (k0 + 1, fftSize / 2, (int) std::ceil (f * 1.14)); float l = 0, r = 0; for (int k = k0; k < k1; ++k) { l = jmax (l, spec[0][(size_t) k]); r = jmax (r, spec[1][(size_t) k]); } l = Decibels::gainToDecibels (l * 4 / fftSize, -120.0f); r = Decibels::gainToDecibels (r * 4 / fftSize, -120.0f); loud = jlimit (0.0f, 1.0f, (jmax (l, r) + 74 + (float) i * 0.35f) / 58); turn = jlimit (-1.0f, 1.0f, (r - l) / 14); }
            level[(size_t) i] = jmax (loud, level[(size_t) i] - 0.045f); lean[(size_t) i] += (turn - lean[(size_t) i]) * 0.3f;
        }
    }
    static double bandHz (int i) { return 30 * std::pow (500.0, (double) i / bands); }
    static Path sample (float h, const Wave& y)   // Rumpf
    {
        const float r = jmin (h, 62.0f); const int n = 48; Path p; auto pt = [&] (int i, float s) { const float x = -h + 2 * h * (0.5f - 0.5f * std::cos (MathConstants<float>::pi * (float) i / n)), d = h - std::abs (x), f = d < r ? std::sqrt (jmax (0.0f, 1 - square (1 - d / r))) : 1; return Point<float> (x, 146 + s * 66 * f + y (x)); };
        p.startNewSubPath (pt (0, -1)); for (int i = 1; i <= n; ++i) p.lineTo (pt (i, -1)); for (int i = n; i >= 0; --i) p.lineTo (pt (i, 1)); p.closeSubPath(); return p;
    }
    static void shape (Graphics& g, const Path& p, Colour fill, Colour line, float w) { g.setColour (fill); g.fillPath (p); g.setColour (line); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    static void dot (Graphics& g, float x, float y, float a, float b, Colour c) { g.setColour (c); g.fillEllipse (x - a, y - b, 2 * a, 2 * b); }

    void paintHead (Graphics& g, Colour fill, Colour line, float w, bool face, bool blink)
    {
        { Path p; p.startNewSubPath (262, 141); p.quadraticTo (236, 152, 201, 153); p.quadraticTo (204, 164, 236, 166); p.quadraticTo (272, 164, 284, 140); p.closeSubPath(); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (286, 78); p.cubicTo (264, 66, 240, 72, 228, 88); p.lineTo (192, 116); p.cubicTo (176, 128, 178, 150, 196, 153); p.lineTo (242, 151); p.cubicTo (272, 150, 292, 132, 296, 110); p.closeSubPath(); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (258, 72); p.quadraticTo (246, 56, 252, 44); p.quadraticTo (262, 58, 272, 71); shape (g, p, fill, line, w); }
        { Path p; p.startNewSubPath (280, 80); p.quadraticTo (306, 62, 322, 72); p.quadraticTo (312, 92, 287, 92); shape (g, p, fill, line, w); }
        if (! face) return;
        if (blink) { g.setColour (yellow); g.fillRect (240.0f, 101.0f, 15.0f, 2.5f); } else { dot (g, 247, 102, 8, 8, yellow); const float a = tipsy > 0.03f ? 0.35f + tipsy * 0.65f : 0; dot (g, 247 + std::cos (time * 1.6f) * 4 * a - 2 * (1 - a), 102 + std::sin (time * 1.6f) * 4 * a, 2.8f, 2.8f, dark);
            if (stoned > 0.04f) { const float lid = 94 + stoned * 11; g.setColour (fill); g.fillRect (236.0f, 90.0f, 22.0f, lid - 90); g.setColour (line); g.drawLine (237, lid, 257, lid, w * 0.8f); } }
        dot (g, 190, 131, 3, 4.5f, rose);
    }
    void paintCow (Graphics& g, float h, const Wave& y, Colour line, bool main, bool blink, float w)
    {
        const Colour fill = main ? Colour (0xff0c1430) : Colours::transparentBlack; const float legs[] = { h > 80 ? -h + 46 : -h * 0.55f, h > 80 ? -h + 84 : -h * 0.15f, h > 80 ? h - 84 : h * 0.2f, h > 80 ? h - 44 : h * 0.6f }, sw = std::sin (time * 1.1f) * 7, ty = y (h);
        { Path p; p.startNewSubPath (h - 8, 108 + ty); p.cubicTo (h + 24, 102 + ty, h + 22 + sw * 0.4f, 146, h + 18 + sw, 190); g.setColour (line); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); Path t; t.startNewSubPath (-3, -3); t.quadraticTo (-10, 14, 0, 26); t.quadraticTo (10, 14, 3, -3); t.closeSubPath(); t.applyTransform (AffineTransform::rotation (-sw * 0.03f).translated (h + 18 + sw, 190)); shape (g, t, fill, line, w); }
        for (float x : legs) { const float q = 196 + y (x); Path p; p.startNewSubPath (x - 11, q); p.lineTo (x - 7, 262); p.lineTo (x + 9, 262); p.lineTo (x + 13, q); shape (g, p, fill, line, w); if (main) { g.setColour (proc.value ("sub") < 0.02f ? line : yellow); g.fillRect (x - 6, 254.0f, 14.0f, 7.0f); } }
        if (main && h > 110) { const float x = h - 130, u = y (x); Path p; p.startNewSubPath (x - 26, 204 + u); p.quadraticTo (x - 26, 238 + u, x, 238 + u); p.quadraticTo (x + 26, 238 + u, x + 26, 204 + u); shape (g, p, Colour (0xff3a1838), rose, w); for (float o : { -9.0f, 9.0f }) g.drawLine (x + o, 236 + u, x + o, 244 + u, w); }
        const float hy = y (-h); { Path p; p.startNewSubPath (276, 78); p.quadraticTo (304, 88, 350, 92); p.lineTo (334, 172); p.quadraticTo (296, 166, 268, 146); p.applyTransform (AffineTransform::translation (-h - 318, hy)); shape (g, p, fill, line, w); }
        const Path b = sample (h, y); g.setColour (fill); g.fillPath (b);
        if (main) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (b); const float m[5][4] = { { -0.72f, -34, 34, 26 }, { -0.3f, 22, 48, 28 }, { 0.12f, -30, 58, 30 }, { 0.5f, 26, 44, 26 }, { 0.86f, -18, 36, 40 } }, k = jlimit (0.35f, 1.7f, h / 190); for (auto& q : m) dot (g, q[0] * h, 146 + q[1] + y (q[0] * h), q[2] * k, q[3], violet.withAlpha (0.28f)); }
        g.setColour (line); g.strokePath (b, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (tilt, 290, 116).translated (-h - 318, hy)); paintHead (g, fill, line, w, main, blink);
    }
    void paintFront (Graphics& g, bool blink)
    {
        const Colour fill (0xff0c1430); const float w = 3.4f; for (float x : { -30.0f, 16.0f }) { Path p; p.startNewSubPath (x - 4, 190); p.lineTo (x, 262); p.lineTo (x + 16, 262); p.lineTo (x + 19, 190); shape (g, p, fill, mint, w); g.fillRect (x + 1, 254.0f, 14.0f, 7.0f); }
        { Path p; p.addEllipse (-50, 86, 100, 128); shape (g, p, fill, mint, w); }
        for (float s : { -1.0f, 1.0f }) { Path e; e.startNewSubPath (s * 26, 62); e.quadraticTo (s * 66, 44, s * 78, 66); e.quadraticTo (s * 58, 88, s * 28, 80); shape (g, e, fill, mint, w); Path h; h.startNewSubPath (s * 12, 50); h.quadraticTo (s * 34, 38, s * 30, 18); h.quadraticTo (s * 44, 40, s * 27, 60); shape (g, h, fill, mint, w); }
        { Path p; p.startNewSubPath (-28, 54); p.quadraticTo (0, 42, 28, 54); p.cubicTo (36, 84, 26, 104, 25, 124); p.lineTo (-25, 124); p.cubicTo (-26, 104, -36, 84, -28, 54); p.closeSubPath(); shape (g, p, fill, mint, w); }
        { Path p; p.addEllipse (-34, 110, 68, 40); shape (g, p, Colour (0xff3a1838), rose, w); } for (float x : { -12.0f, 12.0f }) dot (g, x, 126, 4, 5.5f, rose);
        for (float x : { -15.0f, 15.0f }) if (blink) { g.setColour (yellow); g.fillRect (x - 7, 82.0f, 14.0f, 2.5f); } else { dot (g, x, 83, 7.5f, 7.5f, yellow); dot (g, x, 84, 2.8f, 2.8f, dark); }
    }
    void paintFan (Graphics& g, const rus::Settings& s)
    {
        const float x0 = 353, low = 216, high = 48; const bool both = s.one && s.two; const double sub = rus::subHz (s.sub); const float kk = both ? 0.9f : s.two ? 0.24f : 0.13f, swing = amp / 34 * 30 * (1 - tuck);
        auto yOf = [&] (float i) { return jmap (i / (bands - 1), low, high); }; auto open = [&] (int i) { return sub > 0 ? (float) (1 / (1 + std::pow (sub / bandHz (i), 4.0))) : 1.0f; };
        auto mid = [&] (int i) { return x0 + tipsy * 46 * std::sin (time * 0.8f + (float) i * 0.055f) * (float) i / bands; };
        auto half = [&] (int i) { return 4 + (1 - front) * open (i) * jmax (0.0f, length * 268 * (1 - sag * 0.3f * (float) i / bands) + swing * std::sin (phase - (float) i * kk) * (0.3f + length)); };
        auto edge = [&] (int sideOf, float away, float up, Colour c, float w) { for (int k : { -1, 1 }) { if (sideOf && k != sideOf) continue; Path p; for (int i = 0; i < bands; ++i) { const Point<float> q (mid (i) + (float) k * (half (i) + away * (1 - front) * open (i)), yOf ((float) i) - up); if (i) p.lineTo (q); else p.startNewSubPath (q); } g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); } };
        g.setColour (Colour (0xff3b2f78)); g.fillRect (x0 - 0.5f, 40.0f, 1.0f, 180.0f);
        { Path p; p.startNewSubPath (mid (0) - half (0), yOf (0)); for (int i = 1; i < bands; ++i) p.lineTo (mid (i) - half (i), yOf ((float) i)); for (int i = bands; --i >= 0;) p.lineTo (mid (i) + half (i), yOf ((float) i)); p.closeSubPath(); g.setColour (violet.withAlpha (0.14f)); g.fillPath (p); }
        for (int i = 0; i < bands; ++i)
        {
            const float h = half (i), k = jmax (0.05f, level[(size_t) i]), d = lean[(size_t) i], x = mid (i), l = jmin (h, h * k * jlimit (0.1f, 1.3f, 1 - d * 0.6f)), r = jmin (h, h * k * jlimit (0.1f, 1.3f, 1 + d * 0.6f));
            g.setColour ((bandHz (i) < sub ? yellow : mint).withAlpha (0.3f + 0.7f * k)); g.fillRect (x - l, yOf ((float) i) - 1, l + r, 2.0f);
        }
        if (spaced > 0.02f) for (int q = 1; q < 4; ++q) edge (0, (float) q * 17, (float) q * 5 + 3 * std::sin (time + (float) q), violet.withAlpha (jmin (1.0f, spaced * 1.3f) * (1.1f - (float) q * 0.27f)), 1.6f);
        if (twin > 0.02f) { const float away = (7 + (apart - 12) / 62 * 30) * (1 - tuck), up = (lift - 5) * 0.5f; edge (-1, away, up, rose.withAlpha (twin), 2.4f); edge (1, away, -up * 0.4f, Colour (0xff5a9bff).withAlpha (twin), 2.4f); }
        edge (0, 0, 0, mint, 2.4f); for (auto& q : { std::pair<const char*, double> { "100", 100 }, { "1K", 1000 }, { "10K", 10000 } }) text (g, q.first, 14, yOf ((float) (std::log (q.second / 30) / std::log (500.0) * bands)) + 5, violet, 16);
    }
    void paintMain (Graphics& g) override
    {
        const auto s = proc.liveSettings(); const bool cows = proc.cows != 0; g.setColour (Colour (0xff3b2f78).withAlpha (0.45f)); for (int x = 35; x < 700; x += 40) g.fillRect ((float) x, 38.0f, 1.0f, 184.0f); for (int y = 62; y < 222; y += 40) g.fillRect (10.0f, (float) y, 690.0f, 1.0f);
        const bool blink = std::fmod (time, 4.7f) < 0.13f; const float dash[] = { 6, 5 }; const float h = jmap (length, 46.0f, 250.0f) / z, cx = 355 + 37 * jmin (1.0f, length * 2);
        {
            Graphics::ScopedSaveState clip (g); g.reduceClipRegion (3, 3, 701, 244); g.setColour (violet); g.drawDashedLine ({ 10, ground, 700, ground }, dash, 2, 1.5f); text (g, "L", 14, 215, violet, 30); text (g, "R", 696, 215, violet, 30, 2);
            if (! cows) paintFan (g, s);
            else
            {
                if (spaced > 0.01f) for (int i = 0; i < 60; ++i) { auto& q = stars[(size_t) i]; const float w = i % 7 ? 1.6f : 3.0f; g.setColour ((i % 5 ? Colour (0xffd9d0ff) : yellow).withAlpha (jmin (1.0f, spaced * 1.6f) * (0.35f + 0.65f * std::abs (std::sin (time * (0.5f + q[2]) + (float) i))))); g.fillRect (8 + std::fmod (q[0] * 690 - time * (3 + q[2] * 7) + 69000, 690.0f), 38 + q[1] * 180, w, w); }
                const Wave y = [this, h] (float x) { return amp * (1 - tuck) * std::sin (phase - x * waves) + sag * 20 * std::cos (jmin (1.0f, std::abs (x) / h) * MathConstants<float>::halfPi); };
                Graphics::ScopedSaveState place (g); const float up = spaced * (30 + 6 * std::sin (time * 0.9f)); g.addTransform (AffineTransform::translation (0, -262).rotated (tipsy * 0.07f * std::sin (time * 0.8f + 0.6f)).scaled (z).translated (cx, ground - up * z));
                if (front < 0.8f)
                {
                    if (spaced > 0.02f) for (int n : { 2, 1 }) for (float k : { -1.0f, 1.0f }) { Graphics::ScopedSaveState one (g); g.addTransform (AffineTransform::translation (k * (float) n * (46 + 6 * std::sin (time + (float) n)), (float) -n * 20)); paintCow (g, h, y, violet.withAlpha (jmin (1.0f, spaced * (n == 1 ? 0.95f : 0.5f)) * (1 - front)), false, false, 2.4f); }
                    if (twin > 0.02f) for (int k = 0; k < 2; ++k)   // PUNCH holt die Zwillinge beim Anschlag kurz heran
                    {
                        const float d = (k ? 1.25f : -1.0f) * apart * (1 - tuck) + (running ? (k ? proc.engine.tipsyR : proc.engine.tipsyL).load() * 14 : 0); Graphics::ScopedSaveState one (g); g.reduceClipRegion (-900, -400, 1800, 662); g.addTransform (AffineTransform::translation (d, (k ? 1.0f : -1.0f) * lift * (1 - tuck))); paintCow (g, h, y, (k ? Colour (0xff5a9bff) : rose).withAlpha (twin * (1 - front)), false, false, 2.6f);
                    }
                    paintCow (g, h, y, mint, true, blink, 3.4f);
                }
                else paintFront (g, blink);
            }
        }
        if (s.mono) { const String t ("MONO? NO WAY!"); const float w = widthOf (pixel (28), t) + 22; Path p; p.addRectangle (440.0f, 66.0f, w, 34.0f); if (cows) p.addTriangle (446, 96, 424, 116, 464, 98); g.setColour (yellow); g.fillPath (p); text (g, t, 451, 91, dark, 28); }
        if (cows) for (int i = 0, n = roundToInt (dust * 26); i < n; ++i) { auto& m = moths[(size_t) i]; const float q = std::fmod (m[2] + time * (0.03f + m[1] * 0.04f), 1.0f), w = 2.0f + (float) (i % 3); g.setColour (Colour (0xffd9d0ff).withAlpha (std::sin (q * 3.14f) * 0.9f * (1 - front))); g.fillRect (cx + (m[0] - 0.5f) * 2 * h * z + std::sin (time + (float) i) * 7, jmap (q, 86.0f, 40.0f) + m[1] * 14, w, w); }

        // Stereobild
        g.setColour (Colour (0xff120e30)); g.fillRect (710, 3, 167, 244); const float X = 793, Y = 107, R = 58; Path frame; frame.addPolygon ({ X, Y }, 4, R, 0); frame.startNewSubPath (X, Y - R); frame.lineTo (X, Y + R); frame.startNewSubPath (X - R, Y); frame.lineTo (X + R, Y); g.setColour (Colour (0xff3b2f78)); g.strokePath (frame, PathStrokeType (1.2f)); text (g, "L", X - R + 6, Y - R * 0.55f, pale, 18, 1); text (g, "R", X + R - 6, Y - R * 0.55f, pale, 18, 1);
        auto& e = proc.engine; if (live) { const int now = e.tapPos.load() - 4; Path pts; for (int i = 0; i < 320; ++i) { const float a = e.outL.get (now - i * 4), b = e.outR.get (now - i * 4); float x = (b - a) * R * 1.1f, y = (a + b) * R * 0.7f; const float q = std::abs (x) + std::abs (y); if (q > R) { x *= R / q; y *= R / q; } pts.addRectangle (X + x - 0.9f, Y - y - 0.9f, 1.8f, 1.8f); } g.setColour (mint.withAlpha (0.75f)); g.fillPath (pts); } else { g.setColour (mint); g.fillRect (X - 1.5f, Y - 1.5f, 3.0f, 3.0f); }
        const float k = e.together.load(); const Colour c = ! live ? pale : k > 0.5f ? mint : k > 0 ? yellow : pink; text (g, "IN MONO", 720, 192, rose, 20); text (g, ! live ? "---" : k > 0.5f ? "SOLID" : k > 0 ? "FINE" : "THIN", 866, 192, c, 20, 2);
        g.setColour (Colour (0xff1f1848)); g.fillRect (720, 201, 146, 12); g.setColour (Colour (0xff3b2f78)); g.fillRect (792.0f, 198.0f, 1.5f, 18.0f); if (live) { g.setColour (c); g.fillRect (jlimit (722.0f, 864.0f, 793 + k * 73) - 3, 198.0f, 6.0f, 18.0f); } text (g, "-1", 720, 235, pale, 18); text (g, "0", 793, 235, pale, 18, 1); text (g, "+1", 866, 235, pale, 18, 2);
        const bool braking = s.safe && running && e.brake.load() < 0.93f; g.setColour (s.safe ? (braking ? yellow : pink) : night); g.fillRect (safeBox()); g.setColour (s.safe ? (braking ? yellow : pink) : violet); g.drawRect (safeBox(), 1.0f); text (g, "SAFE", safeBox().getCentreX(), safeBox().getY() + 18, s.safe ? dark : mint, 21, 1); paintHq (g);
        const bool can[] = { proc.history.canUndo(), proc.history.canRedo() }; for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, can[i]); if (over >= 0) text (g, over ? "REDO" : "UNDO", turnBox (0).getX() - 18, 27, can[over] ? mint : pale.withAlpha (0.45f), 20, 2);

        { const auto b = cowBox(); g.setColour (cows ? Colour (0xff14504f) : Colour (0xff120e30)); g.fillRoundedRectangle (b.getX() + 1, 229, 30, 14, 7); g.setColour (cows ? mint : violet); g.drawRoundedRectangle (b.getX() + 1, 229, 30, 14, 7, 1.4f); dot (g, b.getX() + (cows ? 24.0f : 8.0f), 236, 4.6f, 4.6f, cows ? yellow : pale); text (g, "COWS", b.getX() + 38, 242, cows ? mint : pale, 19); }
        StringArray high; if (s.drunkBy > 0.004f) high.add ("DRUNK"); if (s.stonedBy > 0.004f) high.add ("STONED"); if (s.spacedBy > 0.004f) high.add ("SPACED OUT"); header (g); readout (g, 868, 150, high.isEmpty() ? String ("SOBER") : high.joinIntoString (" + "), high.isEmpty() ? pale : rose); const double f = rus::subHz (s.sub); text (g, f > 0 ? "MONO BELOW " + String (roundToInt (f)) + " HZ" : String ("MONO SUB OFF"), 14, 242, yellow, 19);
        StringArray m; if (s.one) m.add ("I"); if (s.two) m.add ("II"); if (s.twins) m.add ("TWINS"); text (g, ! s.on ? String ("BYPASS") : m.isEmpty() ? String ("PRESS I, II OR TWINS") : m.joinIntoString (" + "), 700, 242, pale, 19, 2);
    }
    // Gebogener Pfeil, links zurueck, rechts wieder vor
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        const Colour key (0xff2a2168); g.setColour (can ? (hover ? mint : key) : key.withAlpha (0.55f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void mouseMove (const MouseEvent& e) override { const int now = browser ? -1 : turnAt (e.position); if (now != over) { over = now; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void clickMain (const MouseEvent& e) override
    {
        held = false; if (const int k = turnAt (e.position); k >= 0) { const auto what = k ? proc.history.redo() : proc.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); ed.redraw(); return; } if (cowBox().expanded (4, 3).contains (e.position)) { const bool on = proc.cows == 0; ed.setCows (on); message ("COWS", on ? "BACK ON THE PASTURE" : "JUST THE SOUND"); return; } if (clickHq (e.position)) return; if (safeBox().expanded (6).contains (e.position)) { ed.toggle ("safe", "SAFE"); return; }
        if (e.position.x < 706 && e.position.y > 36) { held = true; side = e.position.x < 355 ? -1.0f : 1.0f; auto* p = proc.apvts.getParameter ("width"); start = p->getValue(); p->beginChangeGesture(); }
    }
    void mouseDrag (const MouseEvent& e) override { if (! held || browser) return; auto* p = proc.apvts.getParameter ("width"); p->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (float) e.getDistanceFromDragStartX() * side / 260)); proc.dirty = true; message ("WIDTH", String (roundToInt (p->getValue() * 200)) + "%"); }
    void mouseUp (const MouseEvent&) override { if (held) proc.apvts.getParameter ("width")->endChangeGesture(); held = false; }
    String tipMain (Point<float> p) override
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (cowBox().expanded (4, 3).contains (p)) return "Cow or clean view. Switches only the picture, never the sound."; if (safeBox().expanded (6).contains (p)) return "Keeps the sound from getting thin in mono by narrowing it a little. Yellow means it is working right now."; if (hqBox().contains (p)) return "Quality. WHOLE is the normal sound, CREAM is the finest and needs a bit more CPU.";
        if (p.x > 706) return p.y > 172 ? "How well the sound survives in mono. Left of 0 parts of it disappear." : "What comes out: a line up and down is mono, a wide cloud is stereo."; if (p.y > 36 && p.y < 224) return proc.cows ? "Pull the cow longer or shorter to set WIDTH." : "Bass at the bottom, highs at the top. Pull left or right to set WIDTH."; return {};
    }
    static constexpr int bands = 48, fftSize = 2048; dsp::FFT fft { 11 }; std::array<float, fftSize> window {}; std::array<float, fftSize * 2> spec[2]; std::array<float, bands> level {}, lean {}; float stars[60][3], stoned = 0, spaced = 0, sag = 0;
    RusEditor& ed; RusProcessor& proc; float moths[26][3] {}; float time = 0, phase = 0, length = 0.5f, front = 0, amp = 0, waves = 0.0112f, twin = 0, apart = 30, lift = 20, tipsy = 0, tilt = 0, dust = 0, tuck = 0, start = 0, side = 1; int last = 0, quiet = 30, over = -1; bool live = false, running = false, held = false; float bounce = 1;
};

// Pegel im eigenen Fenster: was links und rechts herauskommt
struct RusEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (RusProcessor& p) : en (p.engine) { setTitle ("Level"); setTooltip ("How loud it comes out, left and right. Pink is close to the limit."); }
    static constexpr int count = 26;
    void tick()
    {
        const int now = en.tapPos.load(); const bool runs = now != last; last = now; float top[2] {}; if (runs) for (int i = 1; i < 2048; ++i) { top[0] = jmax (top[0], std::abs (en.outL.get (now - i))); top[1] = jmax (top[1], std::abs (en.outR.get (now - i))); }
        for (int k = 0; k < 2; ++k) { const float want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (top[k], -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        std::array<int, 4> next { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (next != shown) { shown = next; repaint(); }
    }
    static int bars (float v) { return roundToInt (v * count); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 24.0f : 7.0f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1; g.setColour ((i > 23 ? pink : i > 18 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, 215 - (float) i * 8, 13.0f, 5.5f); }
            text (g, k ? "R" : "L", x + 6.5f, 241, pale, 18, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    rus::Engine& en; float level[2] {}, peak[2] {}; std::array<int, 4> shown {}; int last = 0;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
namespace
{
constexpr float top = 498, low = 724, topName = 574, lowName = 800;   // Mitte der Regler und ihrer Schrift, obere und untere Reihe
struct Tap { const char *id, *name; float x, y, r, font; }; const Tap taps[] = { { "one", "I", 66, top, 28, 28 }, { "two", "II", 136, top, 28, 28 }, { "twins", "TWINS", 493, top, 32, 24 }, { "boing", "BOING", 812, top, 40, 28 }, { "", "RANDOM", 963, top, 32, 22 }, { "mono", "MONO", 878, 598, 12, 17 }, { "on", "ON", 974, low, 32, 24 } };
struct Mood { int knob; const char *name, *says; }; const Mood moodies[] = { { RusProcessor::DrunkBy, "DRUNK", "HICCUP" }, { RusProcessor::StonedBy, "STONED", "WAIT WHAT" }, { RusProcessor::SpacedBy, "SPACED OUT", "BYE BYE EARTH" } };
}
RusEditor::RusEditor (RusProcessor& p) : CowEditor (p, 899, "COW-RUS", "SAY NO TO MONO", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COW-RUS"), rusProc (p)
{
    setScreen (std::make_unique<Stage> (*this), 130); meter = std::make_unique<Meter> (p); place (*meter, { 956, 130, 44, 250 });
    // in der Reihenfolge der Parameter, damit knobText passt
    struct K { float x, y, r, font; const char* tip; }; static const K k[RusProcessor::count] = {
        { 84, low, 50, 28, "How wide everything gets. 100% leaves it as it is, 0% is mono, 200% is huge." }, { 228, top, 50, 28, "How far the chorus sways. 50% is the classic. Needs I or II." }, { 592, top, 50, 28, "One twin goes up, the other one down, up to 60 cents. Needs TWINS." }, { 888, low, 36, 24, "How much chorus and twins you hear next to your dry sound." },
        { 326, top, 36, 24, "Speed of the chorus. X1.00 is the classic. Needs I or II." }, { 695, top, 36, 24, "How late the twins arrive, up to 40 ms. Needs TWINS." }, { 407, low, 42, 26, "Pitch and timing stagger around, only in the effect. Fully left is off." }, { 186, low, 36, 22, "Everything below this note stays in the middle, stereo bass too. Fully left is off." },
        { 402, top, 28, 22, "An old worn chip: duller, warmer, with a bit of hiss while you play. 0 is off." }, { 270, low, 28, 22, "Hits stay dry and in the middle, only what comes after gets wide. 0 is off." },
        { 578, low, 42, 26, "Slow and dull. The pitch sags and the chorus gets stuck. Fully left is off." }, { 749, low, 42, 26, "Echoes jump from side to side in time and climb a little. Fully left is off." } };
    for (int i = 0; i < RusProcessor::count; ++i) { const String id (RusProcessor::ids[i]), label = RusProcessor::own()[i]; addKnob ({ [label] { return label; }, [id] { return id; }, k[i].x, k[i].y, k[i].r, k[i].y < 600 ? topName : lowName, k[i].font, i, label, String (k[i].tip) + " Double-click resets it." }); }
    auto tap = [this] (int i, std::function<void()> f, const String& tip, std::function<void()> up = {}) { const auto& t = taps[i]; addPress (Rectangle<float> (2 * t.r + 8, 2 * t.r + 8).withCentre ({ t.x, t.y }).toNearestInt(), t.name, std::move (f), tip, std::move (up)); };
    tap (0, [this] { mode ("one", "I", "SLOW WAVE"); }, "Slow, warm chorus like an old Juno. Press I and II together for a fast shiver."); tap (1, [this] { mode ("two", "II", "QUICK WAVE"); }, "Faster chorus. Press I and II together for a fast shiver."); tap (2, [this] { mode ("twins", "TWINS", "ONE UP ONE DOWN"); }, "Two copies of your sound, one tuned up on the left, one down on the right.");
    tap (3, [this] { proc.setParam ("boing", 1); say ("BOING", "HOLD IT"); }, "Hold: everything shrinks to mono. Let go: it springs wide open and wobbles back.", [this] { proc.setParam ("boing", 0); say ("BOING", "BOING BOING"); }); tap (4, [this] { proc.randomise(); flash = 6; screen->browser = false; }, "Rolls a whole new sound.");
    tap (5, [this] { const bool on = proc.value ("mono") > 0.5f; proc.setParam ("mono", on ? 0.0f : 1.0f); say ("MONO CHECK", on ? "OFF" : "ON"); }, "Listen in mono to check your mix. Switch it off again afterwards."); tap (6, [this] { toggle ("on", "COW-RUS"); }, "Effect on or off, to compare with your original sound.");
    finish(); attachLamp (updates, hood, p.hood, [this] { rusProc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }, "cow-rus");
}
RusEditor::~RusEditor() = default;
void RusEditor::mode (const char* id, const char* name, const char* what) { const bool on = proc.value (id) < 0.5f; proc.setParam (id, on ? 1.0f : 0.0f); proc.dirty = true; say (name, ! on ? "OFF" : String (id) != "twins" && proc.value ("one") > 0.5f && proc.value ("two") > 0.5f ? "FAST SHIVER" : what); }
int RusEditor::lights() const { int v = 0, k = 0; for (auto* id : { "one", "two", "twins", "mono", "on", "boing" }) v |= (proc.value (id) > 0.5f ? 1 : 0) << k++; return v; }
String RusEditor::knobText (int i) const
{
    const float v = proc.value (RusProcessor::ids[i]); const String pc = String (roundToInt (v * 100)) + "%";
    // Ohne passenden roten Knopf tut der Regler nichts, dann das sagen statt eines Werts
    if ((i == RusProcessor::Detune || i == RusProcessor::Delay) && proc.value ("twins") < 0.5f) return "NEEDS TWINS";
    if ((i == RusProcessor::Sway || i == RusProcessor::Rate) && proc.value ("one") < 0.5f && proc.value ("two") < 0.5f) return "NEEDS I OR II";
    for (auto& m : moodies) if (i == m.knob) return v < 0.005f ? String ("OFF") : proc.value ("one") + proc.value ("two") + proc.value ("twins") < 0.5f ? String ("NEEDS I, II OR TWINS") : pc + "  " + m.says;
    switch (i)
    {
        case RusProcessor::Width: return String (roundToInt (v * 200)) + "%"; case RusProcessor::Detune: return "+-" + String (rus::centsOf (v), 1) + " CENT"; case RusProcessor::Rate: return "X" + String (rus::rateOf (v), 2); case RusProcessor::Delay: return String (rus::delayMs (v), 1) + " MS";
        case RusProcessor::Sub: return v < 0.02f ? String ("OFF") : String (roundToInt (rus::subHz (v))) + " HZ"; case RusProcessor::Dust: case RusProcessor::Punch: return v < 0.005f ? String ("OFF") : pc; default: return pc;
    }
}
void RusEditor::paintPanel (Graphics& g)
{
    for (auto& t : { std::tuple<const char*, float, float> { "CHORUS", 34, 409 }, { "VOICES", 460, 409 }, { "SQUEEZE", 760, 409 }, { "LUCK", 914, 409 }, { "STEREO", 34, 635 }, { "MOOD", 332, 635 }, { "OUTPUT", 854, 635 } }) tag (g, std::get<0> (t), std::get<1> (t), std::get<2> (t));
    for (auto& t : taps) { const bool lit = t.id[0] ? proc.value (t.id) > 0.5f : flash > 0; if (lit) light (g, { t.x - t.r, t.y - t.r, 2 * t.r, 2 * t.r }, 1, true, 11); const bool tiny = t.r < 20; handText (g, t.name, tiny ? t.x - 42 : t.x, tiny ? t.y : t.y < 600 ? topName : lowName, t.font, 1, ink); }   // MONO klein in der Ecke, Schrift daneben
}
void RusEditor::tickPanel() { meter->setAlpha (proc.value ("on") > 0.5f ? 1.0f : 0.35f); meter->tick(); }
