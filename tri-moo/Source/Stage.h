// Das Display: drei Kuehe mit ihrem Klangbild, Schritte, Klangwahl und Tonleiter. Masse 1200 x 296
#pragma once
#include "Editor.h"
#include "Icons.h"

using namespace juce;
struct TriEditor::Stage : cowui::Screen, juce::FileDragAndDropTarget
{
    using Settings = trimoo::Settings; using CowSettings = trimoo::CowSettings; using Cell = trimoo::Cell;
    static constexpr int panelX[3] = { 8, 415, 822 }, PW = 370; static constexpr float stepW = PW / 8.0f, stepTop = 173, stepGap = 59, stepH = 55;
    enum View { Main, Sounds, Scales };

    explicit Stage (TriEditor& e) : Screen (e.tri, 296), ed (e), proc (e.tri)
    {
        demo.prepare (48000); for (int i = 0; i < 24; ++i) { iconLine[i] = Drawable::parseSVGPath (kIcons[i][0]); if (kIcons[i][1][0]) iconFill[i] = Drawable::parseSVGPath (kIcons[i][1]); } for (int c = 0; c < 3; ++c) seen[c] = proc.engine.hits[(size_t) c];
    }
    static Colour col (int c) { return c == 0 ? cowui::mint : c == 1 ? Colour (0xffb79bff) : cowui::yellow; }
    static Colour skin (int c) { return c == 0 ? Colour (0xff12403f) : c == 1 ? cowui::plum : Colour (0xff453b12); }

    //==========================================================================
    void closeAll() override { browser = false; view = Main; }
    void openSounds (int cow) { view = Sounds; which = cow; repaint(); }
    void spin (int cow, int ms) { ribbonCow = cow; ribbonUntil = Time::getMillisecondCounter() + (uint32) ms; view = Main; }
    void tick() override
    {
        const float dt = 1.0f / 30; t += dt; const auto s = proc.settings();
        for (int c = 0; c < 3; ++c)
        {
            const auto k = (size_t) c; const int h = proc.engine.hits[k]; glow[c] = jmax (0.0f, glow[c] - dt * (1.6f + (1 - s.cow[c].v[trimoo::Decay]) * 3)); duck[c] = jmax (0.0f, duck[c] - dt * 4);
            if (h != seen[c]) { seen[c] = h; if (s.cow[c].on) { glow[c] = proc.engine.strength[k] > 0.8f ? 1.0f : 0.7f; if (c == 0) duck[1] = duck[2] = s.chase; } }
        }
        if (downAt != 0 && ! held && ! moved && Time::getMillisecondCounter() - downAt > 380)   // gehalten: dieser Schritt bekommt eigene Werte
        {
            held = true; Cell a = proc.engine.pattern.get (downCow, downStep); a.on = true; proc.engine.pattern.set (downCow, downStep, a); proc.patternTouched(); ed.stepCow = downCow; ed.step = downStep; message ("STEP " + String (downStep + 1), "TURN HARMO TIMBRE MORPH"); ed.redraw();
        }
        const int tr = proc.engine.transposed; if (tr != lastKey) { lastKey = tr; }
    }

    //==========================================================================
    // Werkzeuge zum Zeichnen
    struct Pen
    {
        Graphics& g; Colour c; float w = 2.6f;
        void line (std::initializer_list<float> v) const { Path p; auto i = v.begin(); p.startNewSubPath (i[0], i[1]); for (size_t k = 2; k + 1 < v.size(); k += 2) p.lineTo (i[k], i[k + 1]); path (p); }
        void path (const Path& p) const { g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
        void fill (const Path& p, Colour f, bool outline = true) const { g.setColour (f); g.fillPath (p); if (outline) path (p); }
        void dot (float x, float y, float rx, float ry, Colour f, bool outline = false) const { g.setColour (f); g.fillEllipse (x - rx, y - ry, 2 * rx, 2 * ry); if (outline) { g.setColour (c); g.drawEllipse (x - rx, y - ry, 2 * rx, 2 * ry, w); } }
    };
    static Path box (float x, float y, float w, float h, float r) { Path p; p.addRoundedRectangle (x, y, w, h, r); return p; }
    static float mix (float a, float b, float k) { return a + (b - a) * k; }
    void icon (Graphics& g, int i, float x, float y, float k, Colour c, bool darkOne) const
    {
        const auto a = AffineTransform::scale (k).translated (x, y); if (! iconFill[i].isEmpty()) { g.setColour (darkOne ? cowui::dark : cowui::rose); g.fillPath (iconFill[i], a); } g.setColour (darkOne ? cowui::dark : c); g.strokePath (iconLine[i], PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded), a);
    }

    // Stehende Welle aus dem echten Klangkern, nur neu gerechnet, wenn sich etwas aendert
    const std::array<float, 256>& wave (int c, int sound, const std::array<float, 4>& v)
    {
        auto& w = waves[c]; const int key = ((((sound * 101) + roundToInt (v[0] * 100)) * 101 + roundToInt (v[1] * 100)) * 101 + roundToInt (v[2] * 100)) * 11 + roundToInt (v[3] * 10); if (key == w.key) return w.y; w.key = key;
        trimoo::VoiceControls q; q.engine = trimoo::kEngineOf[sound]; q.note = 61; q.harmonics = v[0]; q.timbre = v[1]; q.morph = v[2]; q.aux = v[3]; std::array<float, 512> buf; demo.picture (q, buf.data(), 512); float top = 1.0e-4f; for (auto y : buf) top = jmax (top, std::abs (y));
        for (size_t i = 0; i < 256; ++i) w.y[i] = buf[i * 2] / top; return w.y;
    }

    //==========================================================================
    struct Pose { float jump = 0, duck = 0, mouth = 0, lean = 0, bell = 0; bool chew = false; };
    void paintCow (Graphics& g0, int i, float x, float ground, const Pose& o, float alpha = 1)
    {
        Graphics::ScopedSaveState whole (g0); if (alpha < 1) g0.beginTransparencyLayer (alpha);
        {
            Graphics& g = g0; Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (o.lean).scaled (1 + o.duck * 0.12f, 1 - o.duck * 0.3f).translated (x, ground - o.jump));
            const float rx = i == 0 ? 40 : i == 1 ? 35 : 21, ry = i == 0 ? 25 : i == 1 ? 20 : 13, leg = i == 0 ? 19 : i == 1 ? 21 : 24, cy = -leg - ry; const Colour line = col (i), dk = skin (i); const Pen p { g, line };
            const float legs[] = { -0.68f, -0.42f, 0.4f, 0.64f }; for (int j = 0; j < 4; ++j) { const float s = o.jump > 2 ? (j < 2 ? -5.0f : 5.0f) : std::sin (t * 5 + (float) j * 2) * 1.2f, a = rx * legs[j], b = cy + ry * 0.72f; Path q; q.startNewSubPath (a - 4, b); q.lineTo (a - 3 + s, 0); q.lineTo (a + 4 + s, 0); q.lineTo (a + 4, b); p.fill (q, dk); }
            { const float w = std::sin (t * 4 + (float) i) * 7; Path q; q.startNewSubPath (-rx + 2, cy - ry * 0.3f); q.quadraticTo (-rx - 14, cy - 6, -rx - 10 + w * 0.5f, cy + 14); p.path (q); p.dot (-rx - 10 + w * 0.5f, cy + 17, 3.5f, 5, line); }
            if (i == 1) { p.dot (-4, cy + ry, 9, 6, cowui::rose); g.fillRect (-9.0f, cy + ry + 3, 3.0f, 6.0f); g.fillRect (-2.0f, cy + ry + 3, 3.0f, 6.0f); }
            Path body = box (-rx, cy - ry, rx * 2, ry * 2, ry * 0.85f); if (i == 0) { Path hump; hump.addEllipse (rx * 0.42f - 21, cy - ry * 0.55f - 16, 42, 32); p.fill (hump, dk); }
            g.setColour (dk); g.fillPath (body); { Graphics::ScopedSaveState cl (g); g.reduceClipRegion (body); const float m[3][4] = { { -0.6f, -0.4f, 0.3f, 0.5f }, { 0.05f, 0.35f, 0.28f, 0.5f }, { 0.45f, -0.6f, 0.25f, 0.45f } }; for (auto& q : m) p.dot (q[0] * rx, cy + q[1] * ry, q[2] * rx, q[3] * ry, line.withAlpha (0.75f)); } p.path (body);

            const float z = i == 0 ? 1.12f : i == 1 ? 1.0f : 0.96f; g.addTransform (AffineTransform::scale (z).translated (rx + 5, cy - ry * 0.55f + std::sin (t * 2.4f + (float) i) * 1.5f));
            if (i == 0) { Path q; q.startNewSubPath (-8, -10); q.quadraticTo (-22, -14, -19, -29); q.startNewSubPath (8, -10); q.quadraticTo (24, -14, 21, -29); Pen { g, cowui::cream, 4 }.path (q); }
            if (i == 1) { p.line ({ -6, -12, -9, -20 }); p.line ({ 7, -12, 11, -20 }); }
            { const float er = i == 2 ? 14.0f : 10.0f; Path q; q.startNewSubPath (-10, -7); q.quadraticTo (-13 - er, -14, -10 - er, 0); q.quadraticTo (-14, 3, -10, 0); p.fill (q, dk); }
            if (i == 2) { g.setColour (cowui::pink); g.fillRect (-22, -2, 7, 8); }
            p.fill (box (-12, -13, 27, 27, 9), dk); const float ch = o.chew ? std::sin (t * 9) * 2.5f : 0, mo = o.mouth * 7 + (o.chew ? (std::sin (t * 9) + 1) * 1.6f : 0); if (mo > 0.5f) p.dot (6 + ch, 17 + mo * 0.5f, 9, 3 + mo * 0.7f, cowui::pink, true);
            p.dot (6, 12, 13, 7.5f, cowui::rose, true); p.dot (1, 11, 1.7f, 1.7f, cowui::dark); p.dot (11, 11, 1.7f, 1.7f, cowui::dark);
            if (i == 0) { Path q; q.addCentredArc (6, 18, 5, 5, 0, 1.77f, 4.52f, true); Pen { g, cowui::yellow, 2 }.path (q); }
            if (o.chew) { const Pen q { g, Colour (0xff8dff6a), 2 }; q.line ({ 16 + ch, 14, 25 + ch, 10, 29 + ch, 13 }); }
            const float ey = i == 0 ? 3.2f : i == 1 ? 3.6f : 5.2f; const bool blink = std::fmod (t * 0.7f + (float) i * 1.3f, 3.0f) < 0.1f || alpha < 1; const Pen th { g, line, 2 }; if (blink) { th.line ({ -5, -3, 0, -3 }); th.line ({ 7, -3, 12, -3 }); } else for (float ex : { -2.0f, 9.0f }) { th.dot (ex, -3, ey, ey, Colours::white); th.dot (ex + 1, -3, ey * 0.5f, ey * 0.5f, cowui::dark); }
            if (i == 0) { const Pen b { g, line, 3 }; b.line ({ -6, -9, 1, -6 }); b.line ({ 13, -9, 7, -6 }); } if (i == 1) { const Pen b { g, line, 1.5f }; b.line ({ -5, -6, -8, -9 }); b.line ({ 12, -6, 15, -9 }); }
        }
        if (o.bell != 0)
        {
            const float rx = i == 0 ? 40 : i == 1 ? 35 : 21, ry = i == 0 ? 25 : i == 1 ? 20 : 13, leg = i == 0 ? 19 : i == 1 ? 21 : 24; Graphics::ScopedSaveState save (g0); g0.addTransform (AffineTransform::rotation (o.bell).translated (x + rx - 3, ground - o.jump - leg - ry + ry * 0.4f));
            Path q; q.startNewSubPath (-6, 0); q.lineTo (6, 0); q.lineTo (11, 18); q.lineTo (-11, 18); q.closeSubPath(); g0.setColour (Colour (0xffffb13d)); g0.fillPath (q); g0.setColour (cowui::cream); g0.fillEllipse (-3.5f, 16.5f, 7, 7);
        }
        if (alpha < 1) g0.endTransparencyLayer();
    }

    // Jeder Klang hat seine eigene Szene. e = Nummer im Plaits-Kern
    void paintScene (Graphics& g, int c, const CowSettings& s, int sound)
    {
        using namespace cowui; const int e = trimoo::kEngineOf[sound]; const float X = (float) panelX[c], cx = X + 160, gy = 160, mid = 84, gl = glow[c], sz = 1; ignoreUnused (sz); const Colour cl = col (c);
        std::array<float, 4> v; const int lk = proc.engine.lockShown[(size_t) c]; for (int k = 0; k < 3; ++k) { const float base = lk >> k & 1 ? proc.engine.lockValue[(size_t) c][(size_t) k].load() : s.v[(size_t) (k + 1)]; v[(size_t) k] = jlimit (0.0f, 1.0f, base + proc.liveOffset (c * 8 + 1 + k)); } v[3] = jlimit (0.0f, 1.0f, s.v[trimoo::Aux] + proc.liveOffset (c * 8 + trimoo::Aux)); const float h = v[0], tm = v[1], m = v[2];
        const auto& w = wave (c, sound, v); const float amp = (0.35f + 0.65f * gl) * (0.25f + s.v[trimoo::Level] * 0.75f); Graphics::ScopedSaveState clip (g); g.reduceClipRegion (panelX[c], 42, PW, 124); g.setColour (Colour (0xff0f0b2a)); g.fillRect (panelX[c], 42, PW, 124);
        auto waveLine = [&] (float y, float a, float x0, float x1, int from) { Path p; for (int k = 0; k < 256; k += 2) { const float px = mix (x0, x1, (float) k / 254), py = y - w[(size_t) ((k + from) & 255)] * a; if (k) p.lineTo (px, py); else p.startNewSubPath (px, py); } return p; };
        // dahinter
        if (e == 5) for (int r = 6; r >= 0; --r)
        {
            Path p; p.startNewSubPath (X, 168); for (int k = 0; k <= PW + 6; k += 6) p.lineTo (X + (float) k, 142 - (float) r * 14 - (std::sin ((float) k * 0.035f * (1 + h) + (float) r * 0.9f + t * 0.4f) * std::cos ((float) k * 0.02f + (float) r * m * 2) + 1) * 13 * (0.4f + tm) * (0.7f + 0.5f * gl)); p.lineTo (X + PW + 6, 168); g.setColour (Colour (0xff0f0b2a)); g.fillPath (p); g.setColour ((r % 2 ? purple : cl).withAlpha (1 - (float) r * 0.1f)); g.strokePath (p, PathStrokeType (1.6f));
        }
        else if (e == 13) for (int r = 7; r >= 0; --r) { const bool near = std::abs ((float) r / 7 - tm) < 0.08f; g.setColour (near ? cl : Colour (0xff5b46b0)); g.strokePath (waveLine (128 - (float) r * 10, (near ? 16.0f : 9.0f) * amp * 1.3f, X + 10 + (float) r * 6, X + PW - 46 + (float) r * 6, r * 9), PathStrokeType (near ? 3.0f : 1.4f)); }
        else if (e == 12) for (int k = 0; k < 13; ++k) { const float a = std::exp (-std::pow (((float) k - tm * 9) / (1 + h * 5), 2.0f)) / (1 + m * (float) k * 0.2f), hh = 6 + a * 92 * (0.4f + 0.6f * gl), x = X + 10 + (float) k * 27.2f; g.setColour (k % 2 ? purple : Colour (0xff7d49cf)); g.fillRect (x, gy - hh, 21.0f, hh); g.setColour (cl); g.fillRect (x, gy - hh, 21.0f, 2.5f); }
        else if (e == 6 || e == 19)
        {
            for (int k = 0; k < (e == 6 ? 6 : 3); ++k) { const float y = e == 6 ? 56 + (float) k * 13 : 96 + (float) k * 19; Path p; for (int q = 0; q <= 60; ++q) { const float py = y + std::sin ((float) q / 60 * 3.14159f) * std::sin ((float) q / 60 * 3.14159f * (float) (k + 1) * 2 + t * 38) * gl * 9 * (0.4f + tm); if (q) p.lineTo (X + (float) q * PW / 60, py); else p.startNewSubPath (X, py); } g.setColour (k % 2 ? Colour (0xff8f7be0) : cl); g.strokePath (p, PathStrokeType (1.8f)); }
            if (e == 19) { g.setColour (Colour (0xff8a5a34)); for (float k : { 14.0f, 98.0f, 214.0f, 280.0f, 346.0f }) g.fillRect (X + k, 84.0f, 9.0f, 78.0f); }
        }
        else { const Path p = waveLine (mid, 38 * amp, X, X + PW, 0); g.setColour (cl.withAlpha (0.2f)); g.strokePath (p, PathStrokeType (8)); g.setColour (cl.withAlpha (0.9f)); g.strokePath (p, PathStrokeType (2.2f)); }
        if (e == 20 || e == 21 || e == 11) for (int k = 0; k < 3; ++k)
        {
            const float a = jlimit (0.0f, 1.0f, 1 - gl + (float) k * 0.22f), r = 16 + a * 95; Path p; if (e == 21) p.addEllipse (cx - r * 1.3f, gy - r * 0.28f, r * 2.6f, r * 0.56f); else if (e == 20) p.addEllipse (cx + 36 - r, 116 - r, 2 * r, 2 * r); else p.addCentredArc (cx + 36, 116, r, r, 0, 0.87f, 2.27f, true); g.setColour ((e == 20 ? Colour (0xffffb13d) : cl).withAlpha ((1 - a) * 0.9f)); g.strokePath (p, PathStrokeType (3));
        }
        g.setColour (violet); g.fillRect (X, gy, (float) PW, 1.5f);
        const float hop = gl > 0.5f ? std::sin ((1 - gl) * 6.28318f) : 0; Pose o; o.jump = jmax (0.0f, hop) * (e == 21 ? 22.0f : 11.0f); o.duck = duck[c]; o.mouth = gl * (e == 15 ? 1.4f : 0.8f); o.chew = s.cud && ! s.lock && s.on; o.lean = e == 17 ? -0.09f - 0.05f * std::sin (t * 3) : 0; o.bell = e == 20 ? std::sin (t * 16) * gl * 0.7f + 0.001f : 0;
        if (! s.on)
        {
            Pose z; z.duck = 0.55f + 0.05f * std::sin (t * 1.5f); paintCow (g, c, cx, gy, z, 0.35f); for (int k = 0; k < 3; ++k) text (g, "Z", cx + 58 + (float) k * 13, 112 - (float) k * 14 - std::sin (t * 2 + (float) k) * 3, cl, 20 + (float) k * 6); return;
        }
        if (e == 7) { Image small (Image::ARGB, 60, 44, true); { Graphics q (small); q.addTransform (AffineTransform::scale (0.36f)); paintCow (q, c, 78, 118, o); } g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImage (small, Rectangle<float> (cx - 78, gy - 118, 60 / 0.36f, 44 / 0.36f)); g.setImageResamplingQuality (Graphics::highResamplingQuality); }
        else { if (e == 16 || e == 8) { paintCow (g, c, cx - 10 * (0.4f + h), gy, o, 0.25f); paintCow (g, c, cx + 10 * (0.4f + h), gy, o, 0.25f); } paintCow (g, c, cx, gy, o); }
        // davor
        const Pen p { g, cl, 2 };
        if ((e > 1 && e < 5) || e == 10) for (int k = 0, n = e == 10 ? 2 : 6; k < n; ++k)
        { const float R = 46 + (float) (k >> 1) * 13 * (0.6f + tm), a = t * (1.2f + (float) (k % 2) * (1 + std::round (h * 3))) + (float) k * 2.1f; if (k % 2 == 0) { g.setColour (Colour (0xff6a58c4)); g.drawEllipse (cx + 6 - R * 1.35f, 104 - R * 0.55f, R * 2.7f, R * 1.1f, 1); } const float r = 5 + gl * 3; p.dot (cx + 6 + std::cos (a) * R * 1.35f, 104 + std::sin (a) * R * 0.55f, r, r, k % 2 ? pink : cl); }
        if (e == 14) for (int k = 0; k < 4; ++k) { static const Colour q[] = { rose, yellow, mint, Colour (0xffff9d3d) }; const float top[] = { 82, 88, 100 }, x = cx - 34 + (float) k * 17, y = top[c] - (k == 1 ? h : (float) k * 0.4f) * 8 - (gl > 0.1f ? std::abs (std::sin (t * 14 + (float) k)) * 9 * gl : 0); p.dot (x, y, 6, 6, q[k]); Path b; b.addTriangle (x + 5, y - 2, x + 12, y, x + 5, y + 3); g.fillPath (b); g.setColour (dark); g.fillRect (x + 1, y - 3, 2.4f, 2.4f); }
        if (e == 15 && gl > 0.06f) { const String q = "M" + String::repeatedString ("O", 2 + roundToInt (s.v[trimoo::Decay] * 5)); const float wd = widthOf (pixel (26), q), x = X + 14, al = jmin (1.0f, gl * 2); g.setColour (cream.withAlpha (al)); g.fillRoundedRectangle (x, 80, wd + 14, 27, 6); Path b; b.startNewSubPath (x + wd - 6, 104); b.lineTo (x + wd + 16, 110); b.lineTo (x + wd + 6, 96); g.fillPath (b); text (g, q, x + 7, 101, dark.withAlpha (al), 26); }
        if (e == 16) for (int k = 0; k < 14; ++k) { const float a = t * (float) (2 + k % 3) + (float) k * 2.4f, x = cx + 10 + std::cos (a) * (float) (30 + k * 6), y = 98 + std::sin (a * 1.7f + (float) k) * (18 + h * 26); g.setColour (cream); g.fillRect (x, y, 3.0f, 3.0f); g.setColour (Colour (0xffb79bff).withAlpha (0.8f)); g.fillRect (x - 2, y - 2, 3.0f, 1.5f); g.fillRect (x + 2, y - 2, 3.0f, 1.5f); }
        if (e == 17) for (int k = 0; k < 9; ++k) { const float x = X + PW + 40 - std::fmod (t * (90 + tm * 160) + (float) k * 77, (float) PW + 80), y = 54 + (float) k * 11; Path q; q.startNewSubPath (x, y); q.quadraticTo (x + 20, y - 6, x + 44, y); g.setColour (Colour (0xffd9d0ff).withAlpha (0.3f + gl * 0.6f)); g.strokePath (q, PathStrokeType (2)); }
        if (e == 18) for (int k = 0; k < 12 + (int) (h * 22); ++k) { const float q = std::fmod (t * (1.1f + (float) (k % 3) * 0.2f) + (float) k * 0.37f, 1.3f), x = X + (float) (k * 67 % PW), y = q < 1 ? 44 + q * 114 : 158 - std::sin ((q - 1) / 0.3f * 3.14159f) * 14, r = 2 + tm * 2.5f; p.dot (x, y, r, r, k % 3 ? Colour (0xffe9e2ff) : cl); }
        if (e == 21 && gl > 0.1f) for (int k = 0; k < 10; ++k) { const float q = 1 - gl, sd = k < 5 ? -1.0f : 1.0f; p.dot (cx + sd * (34 + q * 50 + (float) (k % 5) * 6), gy - std::sin (q * 3) * (float) (8 + k % 5 * 5), 4, 4, Colour (0xffd9b48a).withAlpha (gl * 0.8f)); }
        if (e == 22) { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (gl * 0.8f * std::sin (t * 30)).translated (X + 46, gy - std::sin ((1 - gl) * 3.14159f) * 26)); const Pen q { g, Colour (0xffe8edf5), 2 }; Path b; b.addQuadrilateral (-15, -28, 15, -28, 11, 0, -11, 0); q.fill (b, Colour (0xff8f98a8)); q.dot (0, -28, 15, 4, cream, true); Path hd; hd.addCentredArc (0, -28, 15, 15, 0, -1.5708f, 1.5708f, true); q.path (hd); }
        if (e == 23) { g.setColour (Colour (0xffd9a03a)); g.fillRect (X + 16, gy - 30, 52.0f, 30.0f); const Pen q { g, Colour (0xffffe9a0), 1.5f }; for (int k = 0; k < 8; ++k) q.line ({ X + 19 + (float) k * 6, gy - 26 + (float) (k % 3) * 4, X + 24 + (float) k * 6, gy - 6 - (float) (k % 2) * 6 }); const Pen f { g, Colour (0xffffe9a0).withAlpha (gl), 1.5f }; for (int k = 0; k < 9; ++k) { const float a = (float) k * 0.7f + 3.3f, r = (1 - gl) * 46; f.line ({ X + 42 + std::cos (a) * r, gy - 34 + std::sin (a) * r, X + 42 + std::cos (a) * (r + 9), gy - 34 + std::sin (a) * (r + 9) }); } }
    }

    //==========================================================================
    static String shortDir (int d) { const char* n[] = { ">>>", "<<<", "> <", "DRUNK" }; return n[d]; }
    static String shortSpeed (int d) { const char* n[] = { "X1/2", "X1", "X2", "TRIP" }; return n[d]; }
    void paintPanelOf (Graphics& g, int c, const Settings& all)
    {
        using namespace cowui; const auto& s = all.cow[c]; const auto k0 = (size_t) c; const int sound = s.sound; const float X = (float) panelX[c]; const Colour cl = col (c); const bool ribbon = ribbonCow == c && Time::getMillisecondCounter() < ribbonUntil;
        paintScene (g, c, s, sound);
        { const String n = trimoo::kSoundNames[sound]; const float w = widthOf (pixel (24), n) + 62; nameW[c] = w; g.setColour (night); g.fillRect (X + 5, 47.0f, w, 25.0f); g.setColour (Colour (0xff6a58c4)); g.drawRect (X + 5, 47.0f, w, 25.0f, 1.0f); icon (g, sound, X + 20, 59.5f, 0.72f, cl, false); text (g, n, X + 38, 67, Colours::white, 24); Path tr; tr.addTriangle (X + w - 14, 56, X + w - 2, 56, X + w - 8, 64); g.setColour (cl); g.fillPath (tr); }
        auto tag = [&] (const String& n, float y, bool on, float x = PW - 52, float w = 47) { g.setColour (on ? cl : night.withAlpha (0.92f)); g.fillRect (X + x, y, w, 19.0f); text (g, n, X + x + w / 2, y + 15, on ? dark : Colour (0xffd0c7f7), 19, 1); };
        text (g, trimoo::kCowNames[c], X + PW - 10, 64, cl, 20, 2);
        if (s.seq)
        {
            tag ("CUD", 72, s.cud); tag ("LOCK", 94, s.lock); tag (shortDir (s.dir), 72, s.dir > 0, PW - 103); tag (shortSpeed (s.speed), 94, s.speed != 1, PW - 103); if (all.mode == trimoo::Split) tag (trimoo::kEarNames[s.ear], 116, s.ear > 0, PW - 103, 98);
            g.setColour (night.withAlpha (0.92f)); g.fillRect (X + PW - 75, 141.0f, 70.0f, 20.0f); text (g, "-", X + PW - 66, 156, cl, 21, 1); text (g, String (s.length), X + PW - 40, 156, Colours::white, 20, 1); text (g, "+", X + PW - 14, 156, cl, 21, 1); if (ed.stepCow == c) tag ("CLEAR STEP", 141, false, 6, 96);
        }
        else tag ("LOCK", 72, s.lock);
        if (ribbon) { paintRibbon (g, c, sound); return; }
        if (! s.seq)
        {
            g.setColour (Colour (0xff0f0b2a)); g.fillRect (X, 173.0f, (float) PW, 114.0f); auto down = [&] (int n) { for (int o = 0; o < 11; ++o) if (proc.keyboard.isNoteOnForChannels (0xffff, o * 12 + n) && (n < 12 || o == mouseOctave)) return true; return false; };
            for (int k = 0; k < 14; ++k) { g.setColour (down (white (k)) ? cl : Colour (0xffcfc8ee)); g.fillRect (keyX (X, k), 180.0f, 22.0f, 76.0f); } for (int k = 0; k < 14; ++k) if (hasBlack (k)) { g.setColour (down (white (k) + 1) ? pink : dark); g.fillRect (keyX (X, k) + 16, 180.0f, 14.0f, 46.0f); } text (g, "PLAYS FROM YOUR KEYS, TAP HERE FOR SEQ", X + PW / 2.0f, 278, cl, 19, 1); return;
        }
        // Schritte
        int lead = -1; for (int i = 2; i >= 0; --i) if (all.cow[i].on && all.cow[i].seq) lead = i; const bool follows = all.mode == trimoo::Stack && s.on && lead >= 0 && lead != c; const int now = proc.engine.position[k0];
        for (int k = 0; k < 16; ++k)
        {
            const Cell a = proc.engine.pattern.get (c, k); const float x = X + (float) (k % 8) * stepW + 1, y = stepTop + (float) (k / 8) * stepGap, w = stepW - 2, al = k < s.length ? (follows ? 0.4f : 1.0f) : 0.16f, hh = 5 + (float) a.note / (trimoo::kNotes - 1) * (stepH - 9); const bool act = k == now;
            g.setColour ((act ? Colour (0xff4a2a70) : k % 4 ? Colour (0xff120e30) : Colour (0xff1d164a)).withMultipliedAlpha (al)); g.fillRect (x, y, w, stepH);
            if (a.on) { g.setColour ((act ? pink : cl).withMultipliedAlpha (al * (act ? 1.0f : a.accent ? 0.95f : 0.38f))); g.fillRect (x + 2, y + stepH - hh, w - 4, hh); g.setColour ((act ? Colours::white : cl).withMultipliedAlpha (al)); g.fillRect (x + 2, y + stepH - hh, w - 4, 3.0f); if (a.accent) { Path q; q.addTriangle (x + w / 2 - 7, y + stepH - 3, x + w / 2, y + stepH - 12, x + w / 2 + 7, y + stepH - 3); g.setColour (Colours::white.withMultipliedAlpha (al)); g.fillPath (q); } }
            else { g.setColour (Colour (0xff4c3b96).withMultipliedAlpha (al)); g.fillRect (x + w / 2 - 4, y + stepH - 6, 8.0f, 2.0f); }
            g.setColour (Colour (0xffff9d3d)); for (int q = 0; q < 3; ++q) if (a.lock >> q & 1) g.fillRect (x + 3 + (float) q * 8, y + 2, 6.0f, 5.0f); if (ed.stepCow == c && ed.step == k) { g.setColour (Colours::white); g.drawRect (x, y, w, stepH, 2.5f); }
        }
        if (follows) { g.setColour (dark.withAlpha (0.85f)); g.fillRect (X + PW / 2.0f - 65, 189.0f, 130.0f, 22.0f); text (g, "FOLLOWS " + String (trimoo::kCowNames[lead]), X + PW / 2.0f, 206, cl, 20, 1); }
    }
    static int white (int k) { const int n[] = { 0, 2, 4, 5, 7, 9, 11 }; return n[k % 7] + 12 * (k / 7); } static bool hasBlack (int k) { return k % 7 != 2 && k % 7 != 6; } static float keyX (float X, int k) { return X + (PW - 14 * 24) / 2.0f + (float) k * 24; }
    void paintRibbon (Graphics& g, int c, int sound)
    {
        using namespace cowui; const float X = (float) panelX[c]; ribbonAt = ribbonShown == c ? ribbonAt + ((float) sound - ribbonAt) * 0.4f : (float) sound; ribbonShown = c; Graphics::ScopedSaveState save (g); g.reduceClipRegion (panelX[c], 172, PW, 119); g.fillAll (Colour (0xff0b0820)); g.setColour (pink); g.fillRect (X + PW / 2.0f - 46, 174.0f, 92.0f, 113.0f);
        for (int k = 0; k < 24; ++k) { const float d = (float) k - ribbonAt, x = X + PW / 2.0f + d * 90; if (std::abs (d) > 2.8f) continue; const bool on = k == sound; icon (g, k, x, 220, on ? 1.7f : 1.2f, col (c), on); text (g, trimoo::kSoundNames[k], x, 274, on ? dark : Colour (0xffd9d0ff), 18, 1); }
    }
    int dxBank() const { const int e = trimoo::kEngineOf[soundOf (which)]; return e >= 2 && e <= 4 ? e - 2 : -1; }
    int soundOf (int c) const { return proc.settings().cow[c].sound; }
    void paintSounds (Graphics& g)
    {
        using namespace cowui; const int cur = soundOf (which); text (g, "SOUND FOR " + String (trimoo::kCowNames[which]), 14, 28, yellow, 24); text (g, "CLOSE", 1182, 28, mint, 22, 2);
        for (int r = 0; r < 4; ++r) { const float y = 42 + (float) r * 61.5f; text (g, trimoo::kGroupNames[r], 14, y + 37, col (which), 23); for (int k = 0; k < 6; ++k) { const int i = r * 6 + k; const float x = 90 + (float) k * 184; const bool on = i == cur; g.setColour (on ? pink : night); g.fillRect (x, y + 2, 180.0f, 57.0f); icon (g, i, x + 32, y + 30.5f, 1.25f, col (which), on); text (g, trimoo::kSoundNames[i], x + 66, y + 38, on ? dark : Colours::white, 23); } }
        if (dxBank() >= 0) { g.setColour (purple); g.fillRect (930.0f, 9.0f, 170.0f, 26.0f); text (g, "LOAD DX7 BANK", 1015, 28, Colours::white, 21, 1); }
    }
    void paintScales (Graphics& g)
    {
        using namespace cowui; const auto s = proc.settings(); text (g, "KEY AND SCALE", 14, 28, yellow, 24); text (g, "CLOSE", 1182, 28, mint, 22, 2);
        for (int k = 0; k < 12; ++k) { const float x = 14 + (float) k * 98; const bool on = k == s.root; g.setColour (on ? pink : night); g.fillRect (x, 48.0f, 94.0f, 62.0f); text (g, trimoo::kRootNames[k], x + 47, 87, on ? dark : mint, 30, 1); }
        for (int k = 0; k < trimoo::kScales; ++k) { const float x = 14 + (float) (k % 5) * 235, y = 124 + (float) (k / 5) * 80; const bool on = k == s.scale; g.setColour (on ? pink : night); g.fillRect (x, y, 231.0f, 74.0f); text (g, trimoo::kScale[k].name, x + 115, y + 32, on ? dark : Colours::white, 24, 1); for (int q = 0; q < 12; ++q) { bool in = false; for (int z = 0; z < trimoo::kScale[k].size; ++z) in = in || trimoo::kScale[k].step[z] == q; g.setColour (in ? (on ? dark : mint) : (on ? dark : violet).withAlpha (0.25f)); g.fillRect (x + 27 + (float) q * 15, y + 46, 12.0f, 14.0f); } }
    }
    void paintMain (Graphics& g) override
    {
        using namespace cowui; if (view == Sounds) { paintSounds (g); return; } if (view == Scales) { paintScales (g); return; }
        const auto s = proc.settings(); const int tr = proc.engine.transposed; header (g, 1182, String (trimoo::kRootNames[s.root]) + " " + trimoo::kScale[s.scale].name + (tr ? "  " + String (tr > 0 ? "+" : "") + String (tr) : String()));
        const char* what[] = { "ALL TOGETHER", "EACH ITS OWN", "ONE BY ONE" }; text (g, trimoo::kModeNames[s.mode], 594, 28, rose, 24, 2); text (g, what[s.mode], 606, 28, pale, 22); for (int c = 0; c < 3; ++c) paintPanelOf (g, c, s);
        if (dropping) { g.setColour (dark.withAlpha (0.85f)); g.fillRect (3, 38, 1194, 254); text (g, "DROP YOUR DX7 BANK", 600, 170, yellow, 40, 1); }
    }

    //==========================================================================
    void toggle (int c, const char* id, const String& name, const String& on = "ON", const String& off = "OFF") { const auto q = TriProcessor::cid (c, id); const bool was = proc.value (q) > 0.5f; proc.setParam (q, was ? 0.0f : 1.0f); proc.dirty = true; message (String (trimoo::kCowNames[c]) + " " + name, was ? off : on); }
    void toggleSeq (int c) { proc.switchSeq (c); message (String (trimoo::kCowNames[c]) + " SEQ", proc.seqOn (c) ? "ON" : "OFF, PLAY YOUR KEYS"); }
    void setSound (int c, int sound) { proc.setParam (TriProcessor::soundId (c), (float) sound); proc.dirty = true; proc.hear (c); message (trimoo::kCowNames[c], trimoo::kSoundNames[sound]); }
    void clearStep() { ed.stepCow = ed.step = -1; ed.redraw(); }
    String tipMain (Point<float> p) override   // gleiche Flaechen wie clickMain
    {
        const auto s = proc.settings();
        if (view == Sounds)
        {
            if (p.y < 38) return p.x > 925 && p.x < 1104 && dxBank() >= 0 ? "Loads your own DX7 bank, a .syx file with 32 voices. It is saved with the song." : p.x > 1110 ? "Back to the cows." : "";
            const int r = (int) ((p.y - 42) / 61.5f), k = (int) std::floor ((p.x - 90) / 184); return r >= 0 && r < 4 && k >= 0 && k < 6 ? tips::sound[r * 6 + k].what : "";
        }
        if (view == Scales) return p.y < 38 ? (p.x > 1100 ? "Back to the cows." : "") : p.y < 114 ? "Root note of the sequencers." : "Scale of the sequencers. Steps can only land on its notes.";
        if (p.y < 36) return p.x > 880 ? "Root note and scale of the sequencers. Click to change them." : ""; int c = -1; for (int i = 0; i < 3; ++i) if (p.x >= (float) panelX[i] && p.x < (float) (panelX[i] + PW)) c = i; if (c < 0) return {}; const float u = p.x - (float) panelX[c]; const auto& q = s.cow[c];
        if (p.y < 168)
        {
            const bool L = u > PW - 105 && u < PW - 54, R = u >= PW - 54; const char* lock = "Protects this cow from RANDOM and CUD.";
            if ((L || R) && p.y > 70)
            {
                if (! q.seq) return R && p.y < 93 ? lock : "";
                static const char* const dir[] = { "Steps run forward.", "Steps run backward.", "Steps run back and forth.", "Steps stagger around at random." }; static const char* const speed[] = { "Half speed.", "Normal speed.", "Double speed.", "Triplets." };
                static const char* const ear[] = { "Plays its steps no matter what.", "Only plays when the others rest.", "Plays right after the others." };
                if (p.y < 93) return R ? "Slowly chews the steps into something new while it runs." : String (dir[q.dir]) + " Click for the next way."; if (p.y < 115) return R ? String (lock) : String (speed[q.speed]) + " Click for the next one.";
                if (p.y < 138) return s.mode == trimoo::Split ? String (ear[q.ear]) + " Click to change how it listens." : String(); return u > PW - 78 ? "Number of steps, 1 to 16. Different lengths drift against each other." : "";
            }
            if (ed.stepCow == c && p.y > 138 && u < 106) return "Clears the HARMO, TIMBRE and MORPH values of this step."; return "Click the cow for the list of sounds.";
        }
        if (! q.seq) return p.y > 258 ? "Turns the sequencer on for this cow." : "Click to play a note. Your MIDI keyboard works too."; if (p.y < stepTop) return {};
        return s.mode == trimoo::Stack && c != leader (s) ? "In STACK this cow follows the steps of the first cow that is awake." : "Click: on, accent, off. Drag up or down for the note. Hold to give this step its own HARMO, TIMBRE and MORPH.";
    }
    static int leader (const trimoo::Settings& s) { for (int i = 0; i < 3; ++i) if (s.cow[i].on && s.cow[i].seq) return i; return 0; }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; const auto s = proc.settings(); downAt = 0; keyNote = -1;
        if (view == Sounds)
        {
            if (p.y < 38) { if (p.x > 925 && p.x < 1104 && dxBank() >= 0) chooseBank(); else if (p.x > 1110) view = Main; repaint(); return; }
            const int r = (int) ((p.y - 42) / 61.5f), k = (int) std::floor ((p.x - 90) / 184); if (r >= 0 && r < 4 && k >= 0 && k < 6) { const int i = r * 6 + k; if (i == soundOf (which)) view = Main; else { setSound (which, i); if (trimoo::kEngineOf[i] < 2 || trimoo::kEngineOf[i] > 4) view = Main; } } repaint(); return;
        }
        if (view == Scales)
        {
            if (p.y < 38) { if (p.x > 1100) view = Main; } else if (p.y < 114) { proc.setParam ("root", (float) jlimit (0, 11, (int) ((p.x - 14) / 98))); proc.dirty = true; } else if (const int k = (int) ((p.x - 14) / 235) + 5 * (int) ((p.y - 124) / 80); p.x > 14 && k >= 0 && k < trimoo::kScales) { proc.setParam ("scale", (float) k); proc.dirty = true; } repaint(); return;
        }
        if (p.y < 36) { if (p.x > 880) view = Scales; repaint(); return; }
        int c = -1; for (int i = 0; i < 3; ++i) if (p.x >= (float) panelX[i] && p.x < (float) (panelX[i] + PW)) c = i; if (c < 0) return; const float u = p.x - (float) panelX[c]; const auto& q = s.cow[c]; const String name = trimoo::kCowNames[c];
        if (p.y < 168)
        {
            const bool L = u > PW - 105 && u < PW - 54, R = u >= PW - 54;
            if ((L || R) && p.y > 70)
            {
                if (! q.seq) { if (R && p.y < 93) toggle (c, "Lock", "LOCK"); return; }
                if (p.y < 93) { if (R) toggle (c, "Cud", "CUD", "CHEWING"); else { const int d = (q.dir + 1) % 4; proc.setParam (TriProcessor::cid (c, "Dir"), (float) d); message (name + " WALKS", trimoo::kDirNames[d]); } }
                else if (p.y < 115) { if (R) toggle (c, "Lock", "LOCK"); else { const int d = (q.speed + 1) % 4; proc.setParam (TriProcessor::cid (c, "Speed"), (float) d); message (name + " SPEED", trimoo::kSpeedNames[d]); } }
                else if (p.y < 138) { if (s.mode == trimoo::Split) { const int d = (q.ear + 1) % 3; proc.setParam (TriProcessor::cid (c, "Ear"), (float) d); const char* n[] = { "PLAYS FREELY", "ONLY WHEN OTHERS REST", "RIGHT AFTER THE OTHERS" }; message (name, n[d]); } }
                else if (u > PW - 78) { const int d = jlimit (1, 16, q.length + (u < PW - 40 ? -1 : 1)); proc.setParam (TriProcessor::cid (c, "Steps"), (float) d); message (name + " STEPS", String (d)); }
                proc.dirty = true; return;
            }
            if (ed.stepCow == c && p.y > 138 && u < 106) { Cell a = proc.engine.pattern.get (c, ed.step); a.lock = 0; proc.engine.pattern.set (c, ed.step, a); proc.patternTouched(); message ("STEP " + String (ed.step + 1), "CLEARED"); clearStep(); return; }
            openSounds (c); return;
        }
        if (! q.seq)
        {
            if (p.y > 258) { toggleSeq (c); ed.redraw(); return; } const float a = p.x - keyX ((float) panelX[c], 0); const int k = (int) (a / 24); if (a < 0 || k > 13) return; int n = white (k); if (p.y < 226) { const float in = a - (float) k * 24; if (in > 15 && hasBlack (k)) ++n; else if (in < 6 && k > 0 && hasBlack (k - 1)) --n; }
            mouseOctave = 4; keyNote = 48 + n; proc.keyboard.noteOn (1, keyNote, 0.8f); return;
        }
        if (p.y < stepTop) return; const int row = p.y < stepTop + stepGap ? 0 : 1, k = row * 8 + jlimit (0, 7, (int) (u / stepW)); const float ly = p.y - (stepTop + (float) row * stepGap); if (ly > stepH) return; Cell a = proc.engine.pattern.get (c, k);
        downAt = Time::getMillisecondCounter(); if (downAt == 0) downAt = 1; downCow = c; downStep = k; downNote = a.note; moved = held = false;
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (downAt == 0 || held || browser) return; const int d = roundToInt (-(float) e.getDistanceFromDragStartY() / 6.0f); if (d == 0 && ! moved) return; moved = true; Cell a = proc.engine.pattern.get (downCow, downStep); a.on = true; a.note = jlimit (0, trimoo::kNotes - 1, downNote + d); proc.engine.pattern.set (downCow, downStep, a); proc.patternTouched();
        const auto s = proc.settings(); const int n = 36 + 12 * downCow + s.root + trimoo::degree (s.scale, a.note) + roundToInt (trimoo::semis (s.cow[downCow].v[trimoo::Tune])); message ("STEP " + String (downStep + 1), String (trimoo::kRootNames[((n % 12) + 12) % 12]) + String (n / 12 - 2)); repaint();
    }
    void mouseUp (const MouseEvent&) override
    {
        if (keyNote >= 0) { proc.keyboard.noteOff (1, keyNote, 0); keyNote = -1; } if (downAt == 0) return; downAt = 0; if (moved || held) return;
        if (ed.step >= 0) { const bool same = ed.stepCow == downCow && ed.step == downStep; clearStep(); if (same) return; }
        Cell a = proc.engine.pattern.get (downCow, downStep); if (! a.on) { a.on = true; a.accent = false; } else if (! a.accent) a.accent = true; else a.on = a.accent = false; proc.engine.pattern.set (downCow, downStep, a); proc.patternTouched(); message ("STEP " + String (downStep + 1), a.accent ? "ACCENT" : a.on ? "ON" : "OFF"); repaint();
    }

    //==========================================================================
    void load (int bank, const File& f) { MemoryBlock b; if (f.getSize() < 200000 && f.loadFileAsData (b) && proc.loadDx7 (bank, b)) message ("DX7 BANK", f.getFileNameWithoutExtension().toUpperCase().substring (0, 24)); else message ("DX7 BANK", "NEEDS A .SYX WITH 32 VOICES"); }
    void chooseBank() { const int b = dxBank(); chooser = std::make_unique<FileChooser> ("DX7 bank (.syx, 32 voices)", File(), "*.syx"); Component::SafePointer<Stage> safe (this); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe, b] (const FileChooser& f) { if (safe && f.getResult().existsAsFile()) { safe->load (b, f.getResult()); safe->proc.hear (safe->which); } }); }
    bool isInterestedInFileDrag (const StringArray& f) override { return f.size() == 1 && f[0].endsWithIgnoreCase (".syx"); }
    void fileDragEnter (const StringArray&, int, int) override { dropping = true; } void fileDragExit (const StringArray&) override { dropping = false; }
    void filesDropped (const StringArray& f, int x, int) override { dropping = false; for (int c = 0; c < 3; ++c) if (x < panelX[c] + PW) { which = c; break; } if (dxBank() < 0) setSound (which, 7); load (jmax (0, dxBank()), File (f[0])); proc.hear (which); }

    TriEditor& ed; TriProcessor& proc; trimoo::PlaitsVoice demo; struct { int key = -1; std::array<float, 256> y {}; } waves[3]; Path iconLine[24], iconFill[24]; float t = 0, glow[3] {}, duck[3] {}, nameW[3] {}, ribbonAt = 0; int seen[3] {}, which = 0, ribbonCow = -1, ribbonShown = -1, lastKey = 0; View view = Main; uint32 ribbonUntil = 0, downAt = 0; int downCow = 0, downStep = 0, downNote = 0, keyNote = -1, mouseOctave = 4; bool moved = false, held = false, dropping = false; std::unique_ptr<FileChooser> chooser;
};
