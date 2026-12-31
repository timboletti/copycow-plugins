// Das Display: drei Kuehe mit ihrem Klangbild, Tasten und Klangwahl. Masse 1200 x 296
#pragma once
#include "Editor.h"
#include "Icons.h"

using namespace juce;
struct TriEditor::Stage : cowui::Screen, juce::FileDragAndDropTarget
{
    using Settings = trimoo::Settings; using CowSettings = trimoo::CowSettings;
    static constexpr int panelX[3] = { 8, 415, 822 }, PW = 370;
    enum View { Main, Sounds };

    explicit Stage (TriEditor& e) : Screen (e.tri, 296), ed (e), proc (e.tri)
    {
        if (proc.moves < 0) { ApplicationProperties a; a.setStorageParameters (ed.prefs()); proc.moves = a.getUserSettings()->getBoolValue ("moves", true) ? 1 : 0; }
        demo.prepare (48000); for (int i = 0; i < 24; ++i) { iconLine[i] = Drawable::parseSVGPath (kIcons[i][0]); if (kIcons[i][1][0]) iconFill[i] = Drawable::parseSVGPath (kIcons[i][1]); } for (int c = 0; c < 3; ++c) seen[c] = proc.engine.hits[(size_t) c];
    }
    static Colour col (int c) { return c == 0 ? cowui::mint : c == 1 ? Colour (0xffb79bff) : cowui::yellow; }
    static Colour skin (int c) { return c == 0 ? Colour (0xff12403f) : c == 1 ? cowui::plum : Colour (0xff453b12); }

    //==========================================================================
    void closeAll() override { browser = false; view = Main; }
    void openSounds (int cow) { view = Sounds; which = cow; repaint(); }
    void spin (int cow, int ms) { ribbonCow = cow; ribbonUntil = Time::getMillisecondCounter() + (uint32) ms; view = Main; }
    // Schieber oben rechts: aus blendet die Kuehe und ihre Deko aus. Welle, Tasten und Pegel laufen weiter
    static bool onSlider (Point<float> p) { return p.y < 36 && p.x > 996 && p.x < 1106; }
    void slide() { proc.moves = proc.moves ? 0 : 1; ApplicationProperties a; a.setStorageParameters (ed.prefs()); a.getUserSettings()->setValue ("moves", proc.moves != 0); a.saveIfNeeded(); repaint(); }
    void paintSlider (Graphics& g) { const bool on = proc.moves != 0; const Colour c = on ? cowui::mint : Colour (0xff6a58c4); const Rectangle<float> r (1062, 12.5f, 36, 16); g.setColour (on ? Colour (0xff12403f) : cowui::night); g.fillRoundedRectangle (r, 8); g.setColour (c); g.drawRoundedRectangle (r, 8, 1.5f); g.fillEllipse (on ? r.getRight() - 13.0f : r.getX() + 3.0f, r.getY() + 3, 10, 10); }
    void tick() override
    {
        const float dt = 1.0f / 30; if (proc.moves) t += dt; else t = 1; const auto s = proc.settings();
        for (int c = 0; c < 3; ++c)
        {
            const auto k = (size_t) c; const int h = proc.engine.hits[k]; glow[c] = jmax (0.0f, glow[c] - dt * (1.6f + (1 - s.cow[c].v[trimoo::Decay]) * 3)); duck[c] = jmax (0.0f, duck[c] - dt * 4); echo[c] = jmax (proc.engine.echoing[k].load(), echo[c] - dt * 2.5f);
            if (h != seen[c]) { seen[c] = h; if (s.cow[c].on) { glow[c] = proc.engine.strength[k] > 0.8f ? 1.0f : 0.7f; if (c == 0) for (int k : { 1, 2 }) duck[k] = s.cow[k].chase; } }
        }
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
    struct Pose { float jump = 0, duck = 0, mouth = 0, lean = 0, bell = 0; bool chew = false; float drunk = 0, stoned = 0, spaced = 0; };
    float mood (int k) const { return jlimit (0.0f, 1.0f, proc.value (trimoo::kMoodIds[k]) + proc.liveOffset (trimoo::kMoodTarget + k)); }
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
            const float ey = i == 0 ? 3.2f : i == 1 ? 3.6f : 5.2f; const bool blink = std::fmod (t * 0.7f + (float) i * 1.3f, 3.0f) < 0.1f || alpha < 1; const Pen th { g, line, 2 }; if (blink) { th.line ({ -5, -3, 0, -3 }); th.line ({ 7, -3, 12, -3 }); } else for (float ex : { -2.0f, 9.0f })
            {   // DRUNK laesst die Augen kullern, SPACED OUT reisst sie auf, STONED macht sie rot und halb zu
                const float r = ey * (1 + 0.35f * o.spaced), roll = o.drunk > 0.01f ? t * 5 + (ex > 0 ? 2.0f : 0.0f) : 0, far = r * 0.5f * o.drunk, pr = ey * (0.5f - 0.2f * o.spaced); th.dot (ex, -3, r, r, Colours::white.interpolatedWith (Colour (0xffff7a7a), o.stoned)); th.dot (ex + (1 - o.drunk) + std::cos (roll) * far, -3 + (o.drunk > 0.01f ? std::sin (roll) * far : 0.0f), pr, pr, cowui::dark);
                if (o.stoned > 0.02f) { const float lid = -3 - r + r * 1.1f * o.stoned; g.setColour (dk); g.fillRect (ex - r - 1, -4 - r, 2 * r + 2, lid + 4 + r); th.line ({ ex - r, lid, ex + r, lid }); }
            }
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
        using namespace cowui; const int e = trimoo::kEngineOf[sound]; const float X = (float) panelX[c], cx = X + 160, gy = 160, mid = 103, ring = glow[c], gl = proc.moves ? ring : 0.0f, sz = 1;   // ring: Klang, gl: Deko
        ignoreUnused (sz); const Colour cl = col (c);
        std::array<float, 4> v; for (int k = 0; k < 3; ++k) { v[(size_t) k] = jlimit (0.0f, 1.0f, s.v[(size_t) (k + 1)] + proc.liveOffset (c * 8 + 1 + k)); } v[3] = jlimit (0.0f, 1.0f, s.v[trimoo::Aux] + proc.liveOffset (c * 8 + trimoo::Aux)); const float h = v[0], tm = v[1], m = v[2];
        const auto& w = wave (c, sound, v); const float amp = (0.35f + 0.65f * ring) * (0.25f + s.v[trimoo::Level] * 0.75f); Graphics::ScopedSaveState clip (g); g.reduceClipRegion (panelX[c], 42, PW, 150); g.setColour (Colour (0xff0f0b2a)); g.fillRect (panelX[c], 42, PW, 150); g.addTransform (AffineTransform::translation (0, 26));   // die Szene steht unter den Namen
        auto waveLine = [&] (float y, float a, float x0, float x1, int from) { Path p; for (int k = 0; k < 256; k += 2) { const float px = mix (x0, x1, (float) k / 254), py = y - w[(size_t) ((k + from) & 255)] * a; if (k) p.lineTo (px, py); else p.startNewSubPath (px, py); } return p; };
        // dahinter
        if (e == 5) for (int r = 6; r >= 0; --r)
        {
            Path p; p.startNewSubPath (X - 6, 168); for (int k = -6; k <= PW + 6; k += 6) p.lineTo (X + (float) k, 146 - (float) r * 10 - (std::sin ((float) k * 0.035f * (1 + h) + (float) r * 0.9f + t * 0.4f) * std::cos ((float) k * 0.02f + (float) r * m * 2) + 1) * 9 * (0.4f + tm) * (0.7f + 0.5f * ring)); p.lineTo (X + PW + 6, 168); g.setColour (Colour (0xff0f0b2a)); g.fillPath (p); g.setColour ((r % 2 ? purple : cl).withAlpha (1 - (float) r * 0.1f)); g.strokePath (p, PathStrokeType (1.6f));
        }
        else if (e == 13) for (int r = 7; r >= 0; --r) { const bool near = std::abs ((float) r / 7 - tm) < 0.08f; g.setColour (near ? cl : Colour (0xff5b46b0)); g.strokePath (waveLine (136 - (float) r * 9, (near ? 16.0f : 9.0f) * amp * 1.3f, X + 10 + (float) r * 6, X + PW - 46 + (float) r * 6, r * 9), PathStrokeType (near ? 3.0f : 1.4f)); }
        else if (e == 12) for (int k = 0; k < 13; ++k) { const float a = std::exp (-std::pow (((float) k - tm * 9) / (1 + h * 5), 2.0f)) / (1 + m * (float) k * 0.2f), hh = 6 + a * 92 * (0.4f + 0.6f * ring), x = X + 10 + (float) k * 27.2f; g.setColour (k % 2 ? purple : Colour (0xff7d49cf)); g.fillRect (x, gy - hh, 21.0f, hh); g.setColour (cl); g.fillRect (x, gy - hh, 21.0f, 2.5f); }
        else if ((e == 6 || e == 19) && proc.moves)   // Saiten und Zaun gehoeren zu den Kuehen, sonst die normale Welle
        {
            for (int k = 0; k < (e == 6 ? 6 : 3); ++k) { const float y = e == 6 ? 71 + (float) k * 13 : 96 + (float) k * 19; Path p; for (int q = 0; q <= 60; ++q) { const float py = y + std::sin ((float) q / 60 * 3.14159f) * std::sin ((float) q / 60 * 3.14159f * (float) (k + 1) * 2 + t * 38) * gl * 9 * (0.4f + tm); if (q) p.lineTo (X + (float) q * PW / 60, py); else p.startNewSubPath (X, py); } g.setColour (k % 2 ? Colour (0xff8f7be0) : cl); g.strokePath (p, PathStrokeType (1.8f)); }
            if (e == 19) { g.setColour (Colour (0xff8a5a34)); for (float k : { 14.0f, 98.0f, 214.0f, 280.0f, 346.0f }) g.fillRect (X + k, 84.0f, 9.0f, 78.0f); }
        }
        else { const Path p = waveLine (mid, 38 * amp, X, X + PW, 0); g.setColour (cl.withAlpha (0.2f)); g.strokePath (p, PathStrokeType (8)); g.setColour (cl.withAlpha (0.9f)); g.strokePath (p, PathStrokeType (2.2f)); }
        if (e == 20 || e == 21 || e == 11) for (int k = 0; k < 3; ++k)
        {
            const float a = jlimit (0.0f, 1.0f, 1 - gl + (float) k * 0.22f), r = 16 + a * 95; Path p; if (e == 21) p.addEllipse (cx - r * 1.3f, gy - r * 0.28f, r * 2.6f, r * 0.56f); else if (e == 20) p.addEllipse (cx + 36 - r, 116 - r, 2 * r, 2 * r); else p.addCentredArc (cx + 36, 116, r, r, 0, 0.87f, 2.27f, true); g.setColour ((e == 20 ? Colour (0xffffb13d) : cl).withAlpha ((1 - a) * 0.9f)); g.strokePath (p, PathStrokeType (3));
        }
        g.setColour (violet); g.fillRect (X, gy, (float) PW, 1.5f);
        if (! proc.moves) return;   // COWS aus: nur Welle, Boden und Tasten
        const float hop = gl > 0.5f ? std::sin ((1 - gl) * 6.28318f) : 0; Pose o; o.jump = jmax (0.0f, hop) * (e == 21 ? 22.0f : 11.0f); o.duck = proc.moves ? duck[c] : 0.0f; o.mouth = gl * (e == 15 ? 1.4f : 0.8f); o.lean = e == 17 ? -0.09f - 0.05f * std::sin (t * 3) : 0; o.bell = e == 20 ? std::sin (t * 16) * gl * 0.7f + 0.001f : 0;
        const float dr = o.drunk = s.on ? mood (0) : 0.0f, st = o.stoned = s.on ? mood (1) : 0.0f, sp = o.spaced = s.on ? mood (2) : 0.0f; o.lean += dr * 0.26f * std::sin (t * (1.7f + 0.4f * (float) c) + (float) c * 2.2f + 1); o.duck += st * 0.25f; o.chew = st > 0.3f; if (sp > 0) { o.jump += sp * (26 + 7 * std::sin (t * 1.3f + (float) c * 1.9f)); g.setColour (cl.withAlpha (0.25f * sp)); g.fillEllipse (cx - 30, gy - 4, 60, 6); }
        const float sail = 26 * dr * std::sin (t * 1.1f + (float) c * 1.7f), ghost = jmin (1.0f, echo[c] * 1.6f); if (ghost > 0.05f && s.on) { Pose q = o; q.jump += 16 + 14 * (1 - ghost); q.lean = -o.lean; paintCow (g, c, cx + (c % 2 ? 46.0f : -46.0f), gy, q, 0.35f * ghost); }   // Echo von SPACED OUT
        if (! s.on)
        {
            Pose z; z.duck = 0.55f + 0.05f * std::sin (t * 1.5f); paintCow (g, c, cx, gy, z, 0.35f); for (int k = 0; k < 3; ++k) text (g, "Z", cx + 58 + (float) k * 13, 112 - (float) k * 14 - std::sin (t * 2 + (float) k) * 3, cl, 20 + (float) k * 6); return;
        }
        if (e == 7) { Image small (Image::ARGB, 60, 44, true); { Graphics q (small); q.addTransform (AffineTransform::scale (0.36f)); paintCow (q, c, 78, 118, o); } g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.drawImage (small, Rectangle<float> (cx - 78, gy - 118, 60 / 0.36f, 44 / 0.36f)); g.setImageResamplingQuality (Graphics::highResamplingQuality); }
        else { if (e == 16 || e == 8) { paintCow (g, c, cx - 10 * (0.4f + h), gy, o, 0.25f); paintCow (g, c, cx + 10 * (0.4f + h), gy, o, 0.25f); } paintCow (g, c, cx + sail, gy, o); }
        // davor
        const Pen p { g, cl, 2 };
        if ((e > 1 && e < 5) || e == 10) for (int k = 0, n = e == 10 ? 2 : 6; k < n; ++k)
        { const float R = 46 + (float) (k >> 1) * 13 * (0.6f + tm), a = t * (1.2f + (float) (k % 2) * (1 + std::round (h * 3))) + (float) k * 2.1f; if (k % 2 == 0) { g.setColour (Colour (0xff6a58c4)); g.drawEllipse (cx + 6 - R * 1.35f, 104 - R * 0.55f, R * 2.7f, R * 1.1f, 1); } const float r = 5 + gl * 3; p.dot (cx + 6 + std::cos (a) * R * 1.35f, 104 + std::sin (a) * R * 0.55f, r, r, k % 2 ? pink : cl); }
        if (e == 14) { Graphics::ScopedSaveState ride (g); g.addTransform (AffineTransform::rotation (o.lean).scaled (1 + o.duck * 0.12f, 1 - o.duck * 0.3f).translated (cx + sail, gy - o.jump)); g.addTransform (AffineTransform::translation (-cx, -gy)); for (int k = 0; k < 4; ++k) { static const Colour q[] = { rose, yellow, mint, Colour (0xffff9d3d) }; const float top[] = { 82, 88, 100 }, x = cx - 34 + (float) k * 17, y = top[c] - (k == 1 ? h : (float) k * 0.4f) * 8 - (gl > 0.1f ? std::abs (std::sin (t * 14 + (float) k)) * 9 * gl : 0); p.dot (x, y, 6, 6, q[k]); Path b; b.addTriangle (x + 5, y - 2, x + 12, y, x + 5, y + 3); g.fillPath (b); g.setColour (dark); g.fillRect (x + 1, y - 3, 2.4f, 2.4f); } }   // die Voegel sitzen auf der Kuh und gehen mit
        if (e == 15 && gl > 0.06f) { const String q = "M" + String::repeatedString ("O", 2 + roundToInt (s.v[trimoo::Decay] * 5)); const float wd = widthOf (pixel (26), q), x = X + 14, al = jmin (1.0f, gl * 2); g.setColour (cream.withAlpha (al)); g.fillRoundedRectangle (x, 80, wd + 14, 27, 6); Path b; b.startNewSubPath (x + wd - 6, 104); b.lineTo (x + wd + 16, 110); b.lineTo (x + wd + 6, 96); g.fillPath (b); text (g, q, x + 7, 101, dark.withAlpha (al), 26); }
        if (e == 16) for (int k = 0; k < 14; ++k) { const float a = t * (float) (2 + k % 3) + (float) k * 2.4f, x = cx + 10 + std::cos (a) * (float) (30 + k * 6), y = 98 + std::sin (a * 1.7f + (float) k) * (18 + h * 26); g.setColour (cream); g.fillRect (x, y, 3.0f, 3.0f); g.setColour (Colour (0xffb79bff).withAlpha (0.8f)); g.fillRect (x - 2, y - 2, 3.0f, 1.5f); g.fillRect (x + 2, y - 2, 3.0f, 1.5f); }
        if (e == 17) for (int k = 0; k < 9; ++k) { const float x = X + PW + 40 - std::fmod (t * (90 + tm * 160) + (float) k * 77, (float) PW + 80), y = 54 + (float) k * 11; Path q; q.startNewSubPath (x, y); q.quadraticTo (x + 20, y - 6, x + 44, y); g.setColour (Colour (0xffd9d0ff).withAlpha (0.3f + gl * 0.6f)); g.strokePath (q, PathStrokeType (2)); }
        if (e == 18) for (int k = 0; k < 12 + (int) (h * 22); ++k) { const float q = std::fmod (t * (1.1f + (float) (k % 3) * 0.2f) + (float) k * 0.37f, 1.3f), x = X + (float) (k * 67 % PW), y = q < 1 ? 44 + q * 114 : 158 - std::sin ((q - 1) / 0.3f * 3.14159f) * 14, r = 2 + tm * 2.5f; p.dot (x, y, r, r, k % 3 ? Colour (0xffe9e2ff) : cl); }
        if (e == 21 && gl > 0.1f) for (int k = 0; k < 10; ++k) { const float q = 1 - gl, sd = k < 5 ? -1.0f : 1.0f; p.dot (cx + sd * (34 + q * 50 + (float) (k % 5) * 6), gy - std::sin (q * 3) * (float) (8 + k % 5 * 5), 4, 4, Colour (0xffd9b48a).withAlpha (gl * 0.8f)); }
        if (e == 22) { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (gl * 0.8f * std::sin (t * 30)).translated (X + 46, gy - std::sin ((1 - gl) * 3.14159f) * 26)); const Pen q { g, Colour (0xffe8edf5), 2 }; Path b; b.addQuadrilateral (-15, -28, 15, -28, 11, 0, -11, 0); q.fill (b, Colour (0xff8f98a8)); q.dot (0, -28, 15, 4, cream, true); Path hd; hd.addCentredArc (0, -28, 15, 15, 0, -1.5708f, 1.5708f, true); q.path (hd); }
        if (e == 23) { g.setColour (Colour (0xffd9a03a)); g.fillRect (X + 16, gy - 30, 52.0f, 30.0f); const Pen q { g, Colour (0xffffe9a0), 1.5f }; for (int k = 0; k < 8; ++k) q.line ({ X + 19 + (float) k * 6, gy - 26 + (float) (k % 3) * 4, X + 24 + (float) k * 6, gy - 6 - (float) (k % 2) * 6 }); const Pen f { g, Colour (0xffffe9a0).withAlpha (gl), 1.5f }; for (int k = 0; k < 9; ++k) { const float a = (float) k * 0.7f + 3.3f, r = (1 - gl) * 46; f.line ({ X + 42 + std::cos (a) * r, gy - 34 + std::sin (a) * r, X + 42 + std::cos (a) * (r + 9), gy - 34 + std::sin (a) * (r + 9) }); } }
    }

    //==========================================================================
    void paintPanelOf (Graphics& g, int c, const Settings& all)
    {
        using namespace cowui; const auto& s = all.cow[c]; const int live = proc.moved (trimoo::kSoundTarget + c) ? proc.engine.heard[(size_t) c].load() : -1, sound = live >= 0 && ! (ribbonCow == c && Time::getMillisecondCounter() < ribbonUntil) ? live : s.sound; const float X = (float) panelX[c]; const Colour cl = col (c); const bool ribbon = ribbonCow == c && Time::getMillisecondCounter() < ribbonUntil;
        paintScene (g, c, s, sound);
        { const String n = trimoo::kSoundNames[sound]; const float w = widthOf (pixel (24), n) + 62; nameW[c] = w; g.setColour (night); g.fillRect (X + 5, 47.0f, w, 25.0f); g.setColour (Colour (0xff6a58c4)); g.drawRect (X + 5, 47.0f, w, 25.0f, 1.0f); icon (g, sound, X + 20, 59.5f, 0.72f, cl, false); text (g, n, X + 38, 67, Colours::white, 24); Path tr; tr.addTriangle (X + w - 14, 56, X + w - 2, 56, X + w - 8, 64); g.setColour (cl); g.fillPath (tr); }
        auto tag = [&] (const String& n, float y, bool on, float x = PW - 52, float w = 47) { g.setColour (on ? cl : night.withAlpha (0.92f)); g.fillRect (X + x, y, w, 19.0f); text (g, n, X + x + w / 2, y + 15, on ? dark : Colour (0xffd0c7f7), 19, 1); };
        text (g, trimoo::kCowNames[c], X + PW - 10, 64, cl, 20, 2);
        tag ("LOCK", 72, s.lock);
        if (ribbon) { paintRibbon (g, c, sound); paintSteps (g, c); return; }
        // Tasten: zwei Oktaven je Kuh. Es leuchtet, was diese Kuh gerade spielt
        const int note = s.on ? proc.engine.playing[(size_t) c].load() : -1, lit = note < 0 ? -1 : note % 24; g.setColour (Colour (0xff0f0b2a)); g.fillRect (X, 197.0f, (float) PW, 90.0f);
        for (int k = 0; k < 14; ++k) { g.setColour (lit == white (k) ? cl : Colour (0xffcfc8ee).withMultipliedAlpha (s.on ? 1.0f : 0.35f)); g.fillRect (keyX (X, k), 206.0f, 16.5f, 48.0f); } for (int k = 0; k < 14; ++k) if (hasBlack (k)) { g.setColour (lit == white (k) + 1 ? pink : dark); g.fillRect (keyX (X, k) + 12, 206.0f, 10.5f, 29.0f); }
        paintSteps (g, c);
        static const char* const area[] = { "LOW KEYS, UP TO B1", "MIDDLE KEYS, C2 TO B3", "HIGH KEYS, FROM C4" }; text (g, ! s.on ? "ASLEEP" : all.mode == trimoo::Stack ? "PLAYS EVERY KEY" : all.mode == trimoo::Pass ? "TAKES TURNS" : area[c], X + PW / 2.0f, 276, cl, 18, 1);
    }
    void paintSteps (Graphics& g, int c)
    {
        using namespace cowui; const float X = (float) panelX[c]; const Colour cl = col (c);
        for (int k = 0; k < 2; ++k)   // links und rechts der Tasten: voriger und naechster Klang. Bleiben auch neben dem Klangband stehen
        {
            const float x = X + stepX (k), d = k ? 1.0f : -1.0f; const bool hot = stepOver == c * 2 + k; g.setColour (hot ? Colour (0xff3a2a80) : night); g.fillRect (x - 13, 206.0f, 26.0f, 48.0f); g.setColour (hot ? cl : Colour (0xff6a58c4)); g.drawRect (x - 13, 206.0f, 26.0f, 48.0f, 1.0f);
            Path a; a.startNewSubPath (x - d * 3.5f, 222); a.lineTo (x + d * 3.5f, 230); a.lineTo (x - d * 3.5f, 238); g.setColour (cl); g.strokePath (a, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded));
        }
    }
    static float stepX (int k) { return k ? PW - 30.0f : 30.0f; } int stepOver = -1;
    int stepAt (Point<float> p) const { if (view != Main || browser || p.y < 200 || p.y > 260) return -1; for (int c = 0; c < 3; ++c) for (int k = 0; k < 2; ++k) if (std::abs (p.x - (float) panelX[c] - stepX (k)) < 19) return c * 2 + k; return -1; }
    void step (int c, int d) { setSound (c, (soundOf (c) + d + trimoo::kSounds) % trimoo::kSounds); spin (c, 1100); repaint(); }   // mit Klangband, wie beim Drehen am Rad
    static int white (int k) { const int n[] = { 0, 2, 4, 5, 7, 9, 11 }; return n[k % 7] + 12 * (k / 7); } static bool hasBlack (int k) { return k % 7 != 2 && k % 7 != 6; } static float keyX (float X, int k) { return X + (PW - 14 * 18) / 2.0f + (float) k * 18; }
    void paintRibbon (Graphics& g, int c, int sound)
    {
        using namespace cowui; const float X = (float) panelX[c]; ribbonAt = ribbonShown == c ? ribbonAt + ((float) sound - ribbonAt) * 0.4f : (float) sound; ribbonShown = c; Graphics::ScopedSaveState save (g); g.reduceClipRegion (panelX[c], 172, PW, 119); g.fillAll (Colour (0xff0b0820)); g.reduceClipRegion (panelX[c] + 48, 172, PW - 96, 119); g.setColour (pink); g.fillRect (X + PW / 2.0f - 46, 174.0f, 92.0f, 113.0f);
        for (int k = 0; k < 24; ++k) { const float d = (float) k - ribbonAt, x = X + PW / 2.0f + d * 90; if (std::abs (d) > 2.8f) continue; const bool on = k == sound; icon (g, k, x, 220, on ? 1.7f : 1.2f, col (c), on); text (g, trimoo::kSoundNames[k], x, 274, on ? dark : Colour (0xffd9d0ff), 18, 1); }
    }
    // UNDO und REDO, fest ganz rechts oben, weit weg von den Presets, jeder Pfeil im eigenen Kaestchen (Tim, 30.12.2026)
    static Rectangle<float> turnBox (int i) { return { 1116 + 40 * (float) i, 7, 36, 24 }; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        using namespace cowui; const Colour key (0xff3a2f86); g.setColour (can ? (hover ? pale : key) : key.withAlpha (0.4f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    int over = -1; int turnAt (Point<float> p) const { for (int i = 0; i < 2; ++i) if (! browser && view == Main && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    void mouseMove (const MouseEvent& e) override { const int now = browser || view != Main ? -1 : turnAt (e.position); if (const int at = stepAt (e.position); now != over || at != stepOver) { over = now; stepOver = at; repaint(); } } void mouseExit (const MouseEvent&) override { over = stepOver = -1; repaint(); }
    int dxBank() const { const int e = trimoo::kEngineOf[soundOf (which)]; return e >= 2 && e <= 4 ? e - 2 : -1; }
    int soundOf (int c) const { return proc.settings().cow[c].sound; }
    void paintSounds (Graphics& g)
    {
        using namespace cowui; const int cur = soundOf (which); text (g, "SOUND FOR " + String (trimoo::kCowNames[which]), 14, 28, yellow, 24); text (g, "CLOSE", 1182, 28, mint, 22, 2);
        for (int r = 0; r < 4; ++r) { const float y = 42 + (float) r * 61.5f; text (g, trimoo::kGroupNames[r], 14, y + 37, col (which), 23); for (int k = 0; k < 6; ++k) { const int i = r * 6 + k; const float x = 90 + (float) k * 184; const bool on = i == cur; g.setColour (on ? pink : night); g.fillRect (x, y + 2, 180.0f, 57.0f); icon (g, i, x + 32, y + 30.5f, 1.25f, col (which), on); text (g, trimoo::kSoundNames[i], x + 66, y + 38, on ? dark : Colours::white, 23); } }
        if (dxBank() >= 0) { g.setColour (purple); g.fillRect (930.0f, 9.0f, 170.0f, 26.0f); text (g, "LOAD DX7 BANK", 1015, 28, Colours::white, 21, 1); }
    }
    void paintMain (Graphics& g) override
    {
        using namespace cowui; if (view == Sounds) { paintSounds (g); return; }
        const auto s = proc.settings(); for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.history.canRedo() : proc.history.canUndo());
        if (over < 0) { header (g, 1052, "COWS"); paintSlider (g); } else { const float x = turnBox (0).getX() - 18; header (g, x, {}); if (Time::getMillisecondCounter() >= msgUntil) text (g, over ? "REDO" : "UNDO", x, 28, (over ? proc.history.canRedo() : proc.history.canUndo()) ? mint : pale.withAlpha (0.45f), 24, 2); }   // unter der Maus macht der Schalter dem Wort Platz
        const char* what[] = { "ALL TOGETHER", "EACH ITS OWN KEYS", "ONE BY ONE" }; const String m = trimoo::kModeNames[s.mode], w = what[s.mode]; const float wo = widthOf (pixel (22), "MODE"), wm = widthOf (pixel (24), m), x0 = 600 - (wo + wm + widthOf (pixel (22), w) + 24) * 0.5f;   // alles zusammen genau in der Mitte
        text (g, "MODE", x0, 28, pale, 22); text (g, m, x0 + wo + 12, 28, rose, 24); text (g, w, x0 + wo + wm + 24, 28, pale, 22); for (int c = 0; c < 3; ++c) paintPanelOf (g, c, s);
        if (dropping) { g.setColour (dark.withAlpha (0.85f)); g.fillRect (3, 38, 1194, 254); text (g, "DROP YOUR DX7 BANK", 600, 170, yellow, 40, 1); }
    }

    //==========================================================================
    void toggle (int c, const char* id, const String& name, const String& on = "ON", const String& off = "OFF") { const auto q = TriProcessor::cid (c, id); const bool was = proc.value (q) > 0.5f; proc.setParam (q, was ? 0.0f : 1.0f); proc.dirty = true; message (String (trimoo::kCowNames[c]) + " " + name, was ? off : on); }
    void setSound (int c, int sound) { proc.setParam (TriProcessor::soundId (c), (float) sound); proc.dirty = true; proc.hear (c); message (trimoo::kCowNames[c], trimoo::kSoundNames[sound]); }
    String tipMain (Point<float> p) override   // gleiche Flaechen wie clickMain
    {
        if (view == Sounds)
        {
            if (p.y < 38) return p.x > 925 && p.x < 1104 && dxBank() >= 0 ? "Loads your own DX7 bank, a .syx file with 32 voices. It is saved with the song." : p.x > 1110 ? "Back to the cows." : "";
            const int r = (int) ((p.y - 42) / 61.5f), k = (int) std::floor ((p.x - 90) / 184); return r >= 0 && r < 4 && k >= 0 && k < 6 ? tips::sound[r * 6 + k].what : "";
        }
        if (onSlider (p)) return "Shows or hides the cows. The sound stays the same."; if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (p.y < 36) return {}; int c = -1; for (int i = 0; i < 3; ++i) if (p.x >= (float) panelX[i] && p.x < (float) (panelX[i] + PW)) c = i; if (c < 0) return {}; const float u = p.x - (float) panelX[c];
        if (p.y < 193) return u >= PW - 54 && p.y > 70 && p.y < 93 ? "Protects this cow from RANDOM." : "Click here for the list of sounds.";
        if (const int k = stepAt (p); k >= 0) return k % 2 ? "Next sound." : "Previous sound.";
        return "Click to play a note. Your MIDI keyboard works too. The keys light up for what this cow plays.";
    }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; mouseUp (e);
        if (view == Sounds)
        {
            if (p.y < 38) { if (p.x > 925 && p.x < 1104 && dxBank() >= 0) chooseBank(); else if (p.x > 1110) view = Main; repaint(); return; }
            const int r = (int) ((p.y - 42) / 61.5f), k = (int) std::floor ((p.x - 90) / 184); if (r >= 0 && r < 4 && k >= 0 && k < 6) { const int i = r * 6 + k; if (i == soundOf (which)) view = Main; else { setSound (which, i); if (trimoo::kEngineOf[i] < 2 || trimoo::kEngineOf[i] > 4) view = Main; } } repaint(); return;
        }
        if (onSlider (p)) { slide(); return; } if (const int k = turnAt (p); k >= 0) { const auto what = k ? proc.history.redo() : proc.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); return; } if (p.y < 36) return;
        int c = -1; for (int i = 0; i < 3; ++i) if (p.x >= (float) panelX[i] && p.x < (float) (panelX[i] + PW)) c = i; if (c < 0) return; const float u = p.x - (float) panelX[c];
        if (p.y < 193) { if (u >= PW - 54 && p.y > 70 && p.y < 93) toggle (c, "Lock", "LOCK"); else openSounds (c); return; }
        if (const int at = stepAt (p); at >= 0) { step (at / 2, at % 2 ? 1 : -1); return; }
        const float a = p.x - keyX ((float) panelX[c], 0); const int k = (int) (a / 18); if (a < 0 || k > 13 || p.y < 206 || p.y > 254) return; int n = white (k); if (p.y < 235) { const float in = a - (float) k * 18; if (in > 11.5f && hasBlack (k)) ++n; else if (in < 4.5f && k > 0 && hasBlack (k - 1)) --n; }
        keyNote = 24 + 24 * c + n; proc.keyboard.noteOn (1, keyNote, 0.8f); repaint();   // die Lage, die bei SPLIT dieser Kuh gehoert
    }
    void mouseUp (const MouseEvent&) override { if (keyNote >= 0) { proc.keyboard.noteOff (1, keyNote, 0); keyNote = -1; repaint(); } }

    //==========================================================================
    void load (int bank, const File& f) { MemoryBlock b; if (f.getSize() < 200000 && f.loadFileAsData (b) && proc.loadDx7 (bank, b)) message ("DX7 BANK", f.getFileNameWithoutExtension().toUpperCase().substring (0, 24)); else message ("DX7 BANK", "NEEDS A .SYX WITH 32 VOICES"); }
    void chooseBank() { const int b = dxBank(); chooser = std::make_unique<FileChooser> ("DX7 bank (.syx, 32 voices)", File(), "*.syx"); Component::SafePointer<Stage> safe (this); chooser->launchAsync (FileBrowserComponent::openMode | FileBrowserComponent::canSelectFiles, [safe, b] (const FileChooser& f) { if (safe && f.getResult().existsAsFile()) { safe->load (b, f.getResult()); safe->proc.hear (safe->which); } }); }
    bool isInterestedInFileDrag (const StringArray& f) override { return f.size() == 1 && f[0].endsWithIgnoreCase (".syx"); }
    void fileDragEnter (const StringArray&, int, int) override { dropping = true; } void fileDragExit (const StringArray&) override { dropping = false; }
    void filesDropped (const StringArray& f, int x, int) override { dropping = false; for (int c = 0; c < 3; ++c) if (x < panelX[c] + PW) { which = c; break; } if (dxBank() < 0) setSound (which, 7); load (jmax (0, dxBank()), File (f[0])); proc.hear (which); }

    TriEditor& ed; TriProcessor& proc; trimoo::PlaitsVoice demo; struct { int key = -1; std::array<float, 256> y {}; } waves[3]; Path iconLine[24], iconFill[24]; float t = 0, glow[3] {}, echo[3] {}, duck[3] {}, nameW[3] {}, ribbonAt = 0; int seen[3] {}, which = 0, ribbonCow = -1, ribbonShown = -1; View view = Main; uint32 ribbonUntil = 0; int keyNote = -1; bool dropping = false; std::unique_ptr<FileChooser> chooser;
};
