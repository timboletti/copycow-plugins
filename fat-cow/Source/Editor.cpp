#include "Editor.h"
using namespace cowui;

//==============================================================================
struct FatEditor::Scope : Screen
{
    Scope (FatEditor& e) : Screen (e.fatProc, 220), ed (e), proc (e.fatProc) { demo.prepare (48000); }
    using Settings = fat::Settings;
    static constexpr float left = 14, top = 38, high = 134;
    float wide() const { return proc.cows ? 470.0f : 774.0f; } float bandStep() const { return (wide() + 3) / 3; } float typeStep() const { return (wide() + 4) / 5; }   // ohne Kuehe gehoert das ganze Display der Kurve

    void tick() override
    {
        time += 1.0f / 30; const auto s = proc.liveSettings(); for (int i = 0; i < 5; ++i) kindShown[i] += ((s.band[proc.shownBand()].type == i ? 1.0f : 0.0f) - kindShown[i]) * 0.22f; const float f = s.multi ? (s.band[0].fat + s.band[1].fat + s.band[2].fat) / 3 : s.band[1].fat; fatShown += (f - fatShown) * 0.25f;
        // Ist Stille, zeigt ein stummes Vorschausignal durch denselben Klangkern, was die Einstellung macht
        const int now = proc.engine.tapPos.load(); float top0 = 0; const int first = s.multi ? 0 : 3, last = s.multi ? 2 : 3; for (int b = first; b <= last; ++b) for (int i = 1; i < 2048; i += 5) top0 = jmax (top0, std::abs (proc.engine.dry[b].get (now - i)));
        quiet = now == lastPos || top0 < 0.004f ? jmin (quiet + 1, 20) : 0; lastPos = now; live = quiet < 8;
        if (live) return; auto t = s; t.on = true;
        for (int at = 0; at < 1600; at += 32)
        {
            float l[32], r[32]; for (int i = 0; i < 32; ++i) { phase += 55.0 / 48000; if (phase > 1) phase -= 1; const double p = phase * MathConstants<double>::twoPi; l[i] = r[i] = (float) (0.36 * std::sin (p) + 0.15 * std::sin (2 * p + 0.8) + 0.1 * std::sin (7 * p) * std::sin (p) + 0.06 * std::sin (40 * p)); } demo.process (l, r, 32, t);
        }
    }
    void scope (Graphics& g, int band, Rectangle<float> box, int window, const Settings& s, bool chosen)
    {
        const auto& e = live ? proc.engine : demo; const auto& d = e.dry[band]; const auto& w = e.wet[band]; const int end = e.tapPos.load() - 8, reach = 2600; int start = end - window - reach; float smooth = 0, before = 0, best = 0, peak = 0.02f;
        for (int i = 0; i < reach; ++i)   // steigender Nulldurchgang nach dem groessten Hub, damit das Bild steht
        { smooth += (d.get (end - window - reach + i) - smooth) * 0.08f; if (smooth > 0 && before <= 0) candidate = end - window - reach + i; if (smooth > best * 1.02f && smooth > before) { best = smooth; start = candidate; } before = smooth; }
        start = jlimit (end - window - reach, end - window, start); for (int i = 0; i < window; ++i) peak = jmax (peak, std::abs (d.get (start + i)), std::abs (w.get (start + i)));
        auto& z = zoom[band]; const float want = 0.92f / peak; z += (want - z) * (want < z ? 0.6f : 0.08f); const float mid = box.getCentreY(), amp = box.getHeight() * 0.5f;
        Path grid; for (int k = 0; k <= 4; ++k) grid.addLineSegment ({ box.getX(), box.getY() + box.getHeight() * (float) k / 4, box.getRight(), box.getY() + box.getHeight() * (float) k / 4 }, 1); for (float x = 0; x <= box.getWidth(); x += 45.5f) grid.addLineSegment ({ box.getX() + x, box.getY(), box.getX() + x, box.getBottom() }, 1);
        g.setColour (Colour (0xff3b2f78).withAlpha (0.55f)); g.fillPath (grid);
        Graphics::ScopedSaveState save (g); g.reduceClipRegion (box.toNearestInt());
        auto line = [&] (const cow::Tap& t) { Path p; const int points = (int) box.getWidth(); for (int i = 0; i <= points; ++i) { const int a = start + i * window / points, b = jmax (a + 1, start + (i + 1) * window / points); float v = 0; for (int k = a; k < b; ++k) if (std::abs (t.get (k)) > std::abs (v)) v = t.get (k); const float y = mid - jlimit (-1.0f, 1.0f, v * z) * amp; if (i) p.lineTo (box.getX() + (float) i, y); else p.startNewSubPath (box.getX(), y); } return p; };
        const Path in = line (d), out = line (w); const float dash[] = { 5, 4 }; Path dashed; PathStrokeType (1.4f).createDashedStroke (dashed, in, dash, 2); g.setColour (Colour (0xff9a84ff)); g.fillPath (dashed);
        g.setColour (teal.withAlpha (0.22f)); g.strokePath (out, PathStrokeType (7, PathStrokeType::curved)); g.setColour (mint); g.strokePath (out, PathStrokeType (2.4f, PathStrokeType::curved)); ignoreUnused (s, chosen);
    }
    void paintMain (Graphics& g) override
    {
        const auto s = proc.liveSettings(); const int chosen = proc.shownBand(); header (g, proc.cows ? 484.0f : 496.0f, s.multi ? "BAND " + String (fat::kBandNames[chosen]) : live ? String ("IN / OUT") : String());
        auto tag = [&] (const String& t, float x, float y, Colour c, int align = 0) { const float w = widthOf (pixel (18), t), x0 = align == 2 ? x - w : x; g.setColour (dark.withAlpha (0.82f)); g.fillRect (x0 - 4, y - 14, w + 8, 18.0f); text (g, t, x0, y, c, 18); };
        if (! s.multi) scope (g, 3, { left, top, wide(), high }, 2400, s, false);
        else for (int b = 0; b < 3; ++b)
        {
            const Rectangle<float> box (left + bandStep() * (float) b, top, bandStep() - 3, high); const int window[] = { 1900, 640, 190 }; scope (g, b, box, window[b], s, b == chosen); g.setColour (b == chosen ? pink : Colour (0xff3b2f78)); g.drawRect (box, b == chosen ? 2.5f : 1.0f);
            tag (fat::kBandNames[b], box.getX() + 9, box.getY() + 18, b == chosen ? yellow : pale); tag (String (fat::kTypeNames[s.band[b].type]) + " " + fat::kCowNames[s.band[b].cow] + " " + String (roundToInt (s.band[b].fat * 100)), box.getX() + 9, box.getBottom() - 7, mint);
        }
        if (s.multi) for (int b = 0; b < 2; ++b) { const float f = b ? s.splitHigh : s.splitLow; const String t = f < 1000 ? String (roundToInt (f)) : String (f / 1000, 1) + "K"; const float w = widthOf (pixel (18), t) + 10, x = left + bandStep() * (float) (b + 1) - 1.5f; g.setColour (hoverSplit == b ? purple : night); g.fillRect (x - w / 2, 95.0f, w, 20.0f); g.setColour (violet); g.drawRect (x - w / 2, 95.0f, w, 20.0f, 1.0f); text (g, t, x, 110, mint, 18, 1); }   // zuletzt, damit keine Kurve ueber die Zahl laeuft
        for (int i = 0; i < 5; ++i) { const float x = left + typeStep() * (float) i, tw = typeStep() - 4; const bool on = s.band[chosen].type == i; g.setColour (on ? pink : night); g.fillRect (x, 181.0f, tw, 28.0f); text (g, fat::kTypeNames[i], x + tw / 2, 202, on ? dark : mint, 23, 1); }
        if (proc.cows) { g.setColour (Colour (0xff3b2f78)); g.drawLine (498.5f, 12, 498.5f, 208, 1); paintMeadow (g, s, s.band[chosen].cow); } paintHq (g); paintCows (g);
    }
    // Die Weide zeigt die uebrigen Regler: TILT = Hang, BIAS = die Kuh steht schief, TONE = Mond oder Sonne, SUB KEEP = Erde unter den Hufen, MIX = wie durchsichtig sie ist
    void paintMeadow (Graphics& g, const Settings& s, int kind)
    {
        const float ground = 198, cx = 636, tilt = s.tilt * 2 - 1, bias = s.bias * 2 - 1, tone = s.tone * 2 - 1; Graphics::ScopedSaveState all (g); g.reduceClipRegion (500, 4, 300, 212);
        {
            const float x = 528, y = 62, r = 9 + std::abs (tone) * 5; const float a = 0.35f + 0.65f * jmin (1.0f, std::abs (tone) * 2.5f);
            if (tone >= 0)
            {
                g.setColour (yellow.withAlpha (0.16f * a)); g.fillEllipse (x - r - 7, y - r - 7, 2 * r + 14, 2 * r + 14); g.setColour (yellow.withAlpha (a)); g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
                if (tone > 0.03f) for (int i = 0; i < 8; ++i) { const float q = (float) i * MathConstants<float>::pi / 4 + time * 0.3f, u = r + 4, v = r + 4 + 11 * tone; g.drawLine (x + std::cos (q) * u, y + std::sin (q) * u, x + std::cos (q) * v, y + std::sin (q) * v, 2); }
            }
            else
            {
                Path moon, bite; moon.addEllipse (x - r, y - r, 2 * r, 2 * r); const float off = r * (2.1f + 1.35f * tone); bite.addEllipse (x - r + off, y - r - off * 0.25f, 2 * r, 2 * r);
                Graphics::ScopedSaveState k (g); g.setColour (pale.withAlpha (a)); g.fillPath (moon); g.reduceClipRegion (moon); g.setColour (dark); g.fillPath (bite);
            }
        }
        g.addTransform (AffineTransform::rotation (-tilt * 0.1f, cx, ground));   // nach rechts gedreht geht es bergauf, zu den Hoehen
        if (s.sub >= 0.03f) { const float deep = 3 + s.sub * 15; g.setColour (purple.withAlpha (0.75f)); g.fillRect (484.0f, ground, 330.0f, deep); g.setColour (teal.withAlpha (0.8f)); g.drawLine (484, ground + deep, 814, ground + deep, 1.4f); }
        const float dash[] = { 7, 6 }; g.setColour (violet); g.drawDashedLine ({ 484, ground, 814, ground }, dash, 2, 1.2f);
        const float solid = 0.22f + 0.78f * s.mix; Graphics::ScopedSaveState cow (g); g.addTransform (AffineTransform (1, -bias * 0.2f, bias * 0.2f * ground, 0, 1, 0)); if (solid < 0.995f) g.beginTransparencyLayer (solid); paintCow (g, cx, ground - 1, fatShown, time, kind); if (solid < 0.995f) g.endTransparencyLayer();
    }
    // Jede Art verbiegt sie so, wie sie den Klang verbiegt: FOLD faltet, DIODE schneidet ab, TAPE leiert, OCTAVE verdoppelt, GLUE drueckt zusammen.
    // Alles geht durch bend, beim Umschalten blendet kindShown weich ueber. Ohne FAT bleibt sie, wie sie ist
    struct Bend { float x, cy, rx, ry, ground, a, t, hump; const float* kind; };
    static Point<float> bend (const Bend& b, Point<float> p, bool body)
    {
        const float up = jlimit (0.0f, 1.0f, (b.ground - p.y) / 30), a = b.a, fold = b.kind[0] * a, cut = b.kind[1] * a, tape = b.kind[2] * a, octave = b.kind[3] * a, glue = b.kind[4] * a;
        if (body)
        {
            float dx = p.x - b.x, dy = p.y - b.cy; const float u = jlimit (-1.0f, 1.0f, dx / b.rx);
            dx = jlimit (-b.rx * 1.04f, b.rx * 1.04f, dx * (1 + cut * 0.4f)); const float flat = b.ry * (cut > 0.01f ? 1 - cut * 0.16f : 2); dy = jlimit (-flat, flat, dy * (1 + cut * 0.4f));
            dy *= 1 - octave * (dy < 0 ? b.hump : 0.2f) * std::cos (MathConstants<float>::twoPi * u) * (1 - u * u); p = { b.x + dx, b.cy + dy };
        }
        const float w = (p.x - b.x) / 34 + 100.25f, zig = 4 * std::abs (w - std::floor (w) - 0.5f) - 1; p.y += zig * 10 * fold * up;
        p.x += (std::sin (p.y * 0.065f + b.t * 2.2f) * 11 + std::sin (p.y * 0.21f - b.t * 9) * 2.4f) * tape * up;
        return { b.x + (p.x - b.x) * (1 + glue * 0.13f), b.ground + (p.y - b.ground) * (1 - glue * 0.27f) };
    }
    static Path bent (const Bend& b, const Path& p, const AffineTransform& at, bool body)
    {
        Path q; PathFlatteningIterator i (p, at, 0.4f); bool open = false;
        while (i.next())
        {
            const Point<float> from (i.x1, i.y1), to (i.x2, i.y2); if (! open) { q.startNewSubPath (bend (b, from, body)); open = true; }
            const int n = jmax (1, (int) std::ceil (from.getDistanceFrom (to) / 3)); for (int k = 1; k <= n; ++k) q.lineTo (bend (b, from + (to - from) * ((float) k / (float) n), body));
            if (i.closesSubPath) q.closeSubPath(); if (i.isLastInSubpath()) open = false;
        }
        return q;
    }
    // Drei Tiere fuer drei Haerten: Kalb, Kuh und Bulle. f = FAT, alle drei werden damit dicker
    void paintCow (Graphics& g, float x, float ground, float f, float t, int kind)
    {
        const bool calf = kind == 0, bull = kind == 2; Graphics::ScopedSaveState whole (g); if (calf) g.addTransform (AffineTransform::scale (0.8f, 0.8f, x, ground));
        const float shake = f > 0.85f ? std::sin (t * 60) * (f - 0.85f) * 9 : 0, breath = std::sin (t * (bull ? 3.4f : 2.2f)) * 1.5f, rx = (calf ? 34 : 42) + f * (calf ? 50 : 44) + breath, ry = 24 + f * 40 + breath * 0.7f, leg = (calf ? 30 : bull ? 21 : 24) - f * 11, cy = ground - leg - ry; x += shake;
        const Colour line = bull ? Colour (0xffffa94d) : mint, skin = bull ? Colour (0xff4a1633) : plum; const float hop = calf ? std::abs (std::sin (t * 4)) * 3 * (1 - f) : 0;
        const Bend how { x, cy, rx, ry, ground, jmin (1.0f, f * 1.45f), t, bull ? 0.2f : 0.48f, kindShown }; AffineTransform place; bool inBody = false;
        auto fill = [&] (const Path& p, Colour c) { g.setColour (c); g.fillPath (bent (how, p, place, inBody)); };
        auto stroke = [&] (const Path& raw, Colour c, float w = 3) { const Path p = bent (how, raw, place, inBody); w *= jmax (1.0f, place.mat00); g.setColour (c.withAlpha (0.2f)); g.strokePath (p, PathStrokeType (w + 6, PathStrokeType::curved, PathStrokeType::rounded)); g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
        auto dot = [&] (float cx, float cy2, float a, float b, Colour c) { Path p; p.addEllipse (cx - a, cy2 - b, 2 * a, 2 * b); fill (p, c); };
        g.addTransform (AffineTransform::translation (0, -hop)); const float glue = kindShown[4] * how.a, tape = kindShown[2] * how.a, fold = kindShown[0] * how.a;
        const float at[] = { -0.6f, -0.36f, 0.3f, 0.54f }, lw = bull ? 6.0f : 4.0f; for (int i = 0; i < 4; ++i)
        {   // der Bulle scharrt mit dem Vorderhuf
            const float w = bull && i == 3 ? -jmax (0.0f, std::sin (t * 5)) * 9 : std::sin (t * 3 + (float) i * 2) * 1.5f, lift = bull && i == 3 ? jmax (0.0f, std::cos (t * 5)) * 4 : 0, x0 = x + rx * at[i], y0 = cy + ry * std::sqrt (1 - at[i] * at[i]) - 3 - ry * 0.35f; Path p; p.startNewSubPath (x0 - lw, y0); p.lineTo (x0 - lw + w, ground - lift); p.lineTo (x0 + lw + w, ground - lift); p.lineTo (x0 + lw, y0); stroke (p, line);
        }
        { const float s = std::sin (t * (calf ? 9.0f : 4.0f)) * 9, tl = calf ? 6.0f : 16.0f; Path p; p.startNewSubPath (x - rx + 3, cy - ry * 0.3f); p.quadraticTo (x - rx - 18, cy - ry * 0.4f, x - rx - 14 + s * 0.4f, cy + tl); stroke (p, line); dot (x - rx - 14 + s * 0.4f, cy + tl + 3, 4, 4, line); }
        if (kind == 1) dot (x - rx * 0.12f, cy + ry - 1, 11 + f * 7, 7 + f * 4, rose);
        Path body; if (bull) { body.startNewSubPath (x - rx, cy); body.cubicTo (x - rx, cy - ry * 0.9f, x - rx * 0.4f, cy - ry * 0.95f, x, cy - ry * 1.05f); body.cubicTo (x + rx * 0.35f, cy - ry * 1.5f, x + rx * 1.02f, cy - ry * 1.15f, x + rx, cy); body.cubicTo (x + rx, cy + ry * 1.1f, x + rx * 0.3f, cy + ry, x, cy + ry * 0.97f); body.cubicTo (x - rx * 0.6f, cy + ry * 0.95f, x - rx, cy + ry * 0.7f, x - rx, cy); body.closeSubPath(); } else body.addEllipse (x - rx, cy - ry, 2 * rx, 2 * ry);
        if (glue > 0.02f) for (int i = 0; i < 5; ++i)   // klebrige Faeden vom Bauch zum Boden
        {
            const float at0 = -0.72f + 0.33f * (float) i, sx = x + rx * at0, thin = 2.2f + std::sin (t * 1.7f + (float) i * 1.9f) * 0.8f; Path p; p.startNewSubPath (sx - 8, cy + ry * 0.55f); p.quadraticTo (sx - thin, cy + ry * 0.9f, sx - thin, (cy + ry + ground) / 2); p.quadraticTo (sx - thin, ground, sx - 12, ground); p.lineTo (sx + 12, ground); p.quadraticTo (sx + thin, ground, sx + thin, (cy + ry + ground) / 2); p.quadraticTo (sx + thin, cy + ry * 0.9f, sx + 8, cy + ry * 0.55f); p.closeSubPath(); fill (p, cream.withAlpha (0.85f * jmin (1.0f, glue * 1.6f)));
        }
        inBody = true; if (tape > 0.02f) for (int k = 3; k > 0; --k) { Path ghost (body); ghost.applyTransform (AffineTransform::translation (-9.0f * (float) k * tape, 0)); const Path b = bent (how, ghost, {}, false); g.setColour (line.withAlpha ((0.62f - 0.15f * (float) k) * tape)); g.strokePath (b, PathStrokeType (2)); }   // Bandschlieren
        fill (body, skin);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (bent (how, body, {}, true));
            if (bull) { const float m[2][4] = { { 0.62f, -0.75f, 0.5f, 0.6f }, { -0.8f, 0.5f, 0.35f, 0.5f } }; for (auto& q : m) dot (x + q[0] * rx, cy + q[1] * ry, q[2] * rx, q[3] * ry, Colour (0xff8a1f3f)); }
            else { const float m[4][4] = { { -0.55f, -0.5f, 0.38f, 0.42f }, { 0.12f, 0.1f, 0.3f, 0.36f }, { 0.3f, -0.85f, 0.34f, 0.34f }, { -0.35f, 0.75f, 0.3f, 0.3f } }; for (int i = 0; i < (calf ? 2 : 4); ++i) dot (x + m[i][0] * rx, cy + m[i][1] * ry, m[i][2] * rx, m[i][3] * ry, calf ? rose : pink); }
        }
        if (fold > 0.02f) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (bent (how, body, {}, true)); g.setColour (dark.withAlpha (0.42f * jmin (1.0f, fold * 1.4f))); for (int k = -4; k < 4; ++k) g.fillRect (x + 34 * ((float) k + 0.25f), cy - ry * 2, 17.0f, ry * 4); }   // jede zweite Falte liegt im Schatten
        stroke (body, line); inBody = false;
        if (f > 0.8f) for (int i = 0; i < 6; ++i) { const float a = -2.5f + (float) i * 0.3f, q = 6 + (f - 0.8f) * 45, tall = ry * (bull ? 1.3f : 1.0f); const auto skinAt = bend (how, { x + std::cos (a) * rx, cy + std::sin (a) * tall }, true); g.setColour (yellow); g.drawLine (skinAt.x + std::cos (a) * 7, skinAt.y + std::sin (a) * 7, skinAt.x + std::cos (a) * (q + 1), skinAt.y + std::sin (a) * (q + 1), 2); }

        // Kopf, gezeichnet um den Nullpunkt
        const float hx = x + rx * 0.9f + (bull ? 8 : 10), hy = cy - ry * (bull ? 0.25f : 0.42f) + std::sin (t * (bull ? 5.0f : 2.2f)) * (bull ? 3 : 2) - (calf ? 6 : 0); const bool blink = std::fmod (t, 4.3f) < 0.12f; place = AffineTransform::scale (calf ? 1.3f : bull ? 1.12f : 1.0f).translated (hx, hy);
        Path ears; ears.startNewSubPath (-11, -9); ears.lineTo (-23, calf ? -1.0f : -6.0f); ears.lineTo (-12, calf ? 4.0f : -1.0f); stroke (ears, line);
        if (calf) { Path tuft; tuft.startNewSubPath (-4, -15); tuft.lineTo (-6, -21); tuft.startNewSubPath (1, -15); tuft.lineTo (1, -23); tuft.startNewSubPath (6, -15); tuft.lineTo (9, -20); stroke (tuft, line, 2.2f); Path mark; mark.addRoundedRectangle (-23, 0, 8, 9, 2); fill (mark, yellow); }   // Ohrmarke
        else if (bull) { Path horn; horn.startNewSubPath (-7, -13); horn.cubicTo (-22, -14, -25, -26, -17, -35); horn.startNewSubPath (10, -13); horn.cubicTo (25, -14, 29, -26, 22, -35); stroke (horn, cream, 4.5f); }
        else { Path horn; horn.startNewSubPath (-6, -14); horn.lineTo (-11, -25); horn.startNewSubPath (8, -14); horn.lineTo (14, -25); stroke (horn, line); }
        Path headShape; headShape.addRoundedRectangle (-13, -15, 29, 29, 9); fill (headShape, skin); stroke (headShape, line); Path nose; nose.addEllipse (calf ? -5.0f : -8.0f, calf ? 6.0f : 5.0f, calf ? 24.0f : 30.0f, calf ? 14.0f : 18.0f); fill (nose, bull ? Colour (0xffc4506a) : rose); stroke (nose, line, 2.4f); dot (2, 13, 2, 2, dark); dot (12, 13, 2, 2, dark);
        const float eye = calf ? 5.0f + f : f > 0.7f ? 5.5f : 3.6f;
        for (float ex : { -4.0f, 8.0f }) { dot (ex, -4, eye, blink ? 0.8f : eye, bull ? Colour (0xffff5a4a) : calf ? Colours::white : yellow); if (! blink) { dot (ex + 1, -4, calf ? 3.0f : 1.8f, calf ? 3.0f : 1.8f, dark); if (calf) dot (ex + 2.2f, -5.4f, 1.1f, 1.1f, Colours::white); } }
        if (bull)
        {
            Path brow; brow.startNewSubPath (-11, -12); brow.lineTo (0, -6.5f); brow.startNewSubPath (15, -12); brow.lineTo (4, -6.5f); stroke (brow, line, 3); Path ring; ring.addCentredArc (7, 20, 5, 5.5f, 0, -2.4f, 2.4f, true); ring.applyTransform (AffineTransform::rotation (MathConstants<float>::pi, 7, 20)); stroke (ring, yellow, 2.4f);
            for (int k = 0; k < 2; ++k) { const float age = std::fmod (t * 0.9f + (float) k * 0.5f, 1.0f); const float r = 2 + age * 7; dot (22 + age * 18, 13 - age * 9, r, r, Colours::white.withAlpha ((1 - age) * (0.25f + 0.45f * f))); }   // Dampf aus den Nuestern
        }
    }
    int splitAt (Point<float> p) const { if (browser || proc.value ("multi") < 0.5f || p.y < 38 || p.y > 172) return -1; for (int b = 0; b < 2; ++b) if (std::abs (p.x - (left + bandStep() * (float) (b + 1) - 1.5f)) < 16 && p.y > 88 && p.y < 122) return b; return -1; }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; dragSplit = -1; if (clickHq (p) || clickCows (p)) return; dragSplit = splitAt (p);
        if (dragSplit >= 0) { auto* q = proc.apvts.getParameter (dragSplit ? "splitHigh" : "splitLow"); q->beginChangeGesture(); start = q->getValue(); return; }
        if (p.y >= 179 && p.x >= left && p.x < left + wide() + 4) { const int t = jlimit (0, 4, (int) ((p.x - left) / typeStep())); proc.setParam (FatProcessor::bandId ("type", proc.shownBand()), (float) t); proc.dirty = true; message ("TYPE", fat::kTypeNames[t]); return; }
        if (proc.value ("multi") > 0.5f && p.y > 36 && p.y < 174 && p.x < left + wide() + 2) { proc.band = jlimit (0, 2, (int) ((p.x - left) / bandStep())); message ("BAND", fat::kBandNames[proc.band]); ed.redraw(); }
    }
    String hqHint() const override { return "WHOLE is the normal sound. CREAM is the finest, with real circuit and tape models for DIODE and TAPE, and needs more CPU."; }
    String hintAt (Point<float> p) override
    {
        if (p.y >= 179 && p.x >= left && p.x < left + wide() + 4) { const char* const t[] = { "FOLD: loud parts fold back on themselves. Bright, buzzing, almost like a synth.", "DIODE: the classic guitar pedal, from warm to fuzzy.", "TAPE: rounds off peaks and highs, like a tape recorded too hot.", "OCTAVE: adds a second voice one octave up, raw and hollow.", "GLUE: gently presses everything together. Good on drums and whole mixes." }; return t[jlimit (0, 4, (int) ((p.x - left) / typeStep()))]; }
        if (p.x < left + wide() + 2 && p.y > 36 && p.y < 174) return splitAt (p) >= 0 ? "Drag to move the border between two bands." : proc.value ("multi") > 0.5f ? "Click a band to give it its own FAT, effect and cow." : "Your sound: dashed before, solid after.";
        return p.x > 500 && proc.cows ? "She bends like your sound: folded, cut, wobbly, doubled or squashed. FAT fills her up, TILT makes a hill, BIAS makes her lean, TONE brings moon or sun." : "";
    }
    void mouseDrag (const MouseEvent& e) override { if (dragSplit < 0 || browser) return; auto* q = proc.apvts.getParameter (dragSplit ? "splitHigh" : "splitLow"); q->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) / 260.0f)); proc.dirty = true; message (dragSplit ? "SPLIT HIGH" : "SPLIT LOW", String (roundToInt (proc.value (dragSplit ? "splitHigh" : "splitLow"))) + " HZ"); }
    void mouseUp (const MouseEvent&) override { if (dragSplit >= 0) proc.apvts.getParameter (dragSplit ? "splitHigh" : "splitLow")->endChangeGesture(); dragSplit = -1; }
    void moved (Point<float> at) override { const int s = splitAt (at); if (s != hoverSplit) { hoverSplit = s; setMouseCursor (s >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::PointingHandCursor); } }
    FatEditor& ed; FatProcessor& proc; fat::Engine demo; double phase = 0; float time = 0, fatShown = 0.4f, kindShown[5] {}, start = 0; float zoom[4] { 1, 1, 1, 1 }; int quiet = 20, lastPos = 0, candidate = 0, dragSplit = -1, hoverSplit = -1; bool live = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
FatEditor::FatEditor (FatProcessor& p) : CowEditor (p, 804, "FAT-COW", "FULL FAT DISTORTION", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "FAT-COW"), fatProc (p)
{
    setScreen (std::make_unique<Scope> (*this), 130);
    auto add = [this] (const char* label, std::function<String()> id, float x, float y, float r, float ly, float font, int target, const char* tip) { addKnob ({ [label] { return String (label); }, std::move (id), x, y, r, ly, font, target, label, [tip] { return String (tip); } }); };
    auto fix = [] (const char* id) { return [id] { return String (id); }; };
    add ("FAT", [&p] { return FatProcessor::bandId ("fat", p.shownBand()); }, 126, 544, 92, 676, 44, 0, "How much distortion. With 3 BANDS on, it turns the band you picked in the display.");
    add ("TILT", fix ("tilt"), 430, 464, 40, 532, 25, 1, "What gets distorted more: left the bass, right the highs. In the middle both the same."); add ("BIAS", fix ("bias"), 522, 464, 40, 532, 25, 2, "Pushes the sound off centre: hollow and uneven, up to spluttering. In the middle it is even."); add ("TONE", fix ("tone"), 614, 464, 40, 532, 25, 3, "Darker to the left, brighter to the right, after the distortion.");
    add ("SUB KEEP", fix ("sub"), 456, 648, 40, 716, 22, 4, "Everything below this pitch stays clean, so the low end stays solid. All the way left is off."); add ("MIX", fix ("mix"), 564, 648, 40, 716, 22, 5, "Left only the clean sound, right only the distorted one."); add ("OUT", fix ("out"), 666, 648, 40, 716, 22, 6, "How loud it comes out. In the middle nothing changes.");
    const char* cows[] = { "Gentle: soft and round.", "Normal: a bit of everything.", "Brutal: hard and mean." };
    for (int i = 0; i < 3; ++i) addPress ({ 228, 450 + 68 * i, 122, 52 }, fat::kCowNames[i], [this, i] { proc.setParam (FatProcessor::bandId ("cow", fatProc.shownBand()), (float) i); proc.dirty = true; say ("COW", fat::kCowNames[i]); }, cows[i]);
    addPress ({ 706, 420, 72, 90 }, "3 Bands", [this] { toggle ("multi", "3 BANDS"); }, "Splits the sound into low, mid and high. Each gets its own FAT, effect and cow. Pick them in the display."); addPress ({ 742, 604, 72, 90 }, "Auto Gain", [this] { toggle ("auto", "AUTO GAIN"); }, "Keeps the loudness the same, however far you turn FAT.");
    addPress ({ 840, 426, 76, 76 }, "Random", [this] { proc.randomise(); flash = 6; screen->browser = false; }, "Rolls a new sound."); addPress ({ 842, 610, 76, 76 }, "On", [this] { toggle ("on", "FAT-COW"); }, "Effect on or off."); addPress ({ 156, 394, 160, 24 }, "Level", {}, "How hard the effect is working right now.");
    finish();
}
int FatEditor::lights() const { auto b = [this] (const char* id) { return proc.value (id) > 0.5f ? 1 : 0; }; return b ("auto") | b ("multi") << 1 | b ("on") << 2 | roundToInt (proc.value (FatProcessor::bandId ("cow", fatProc.shownBand()))) << 3 | fatProc.shownBand() << 5; }
String FatEditor::knobText (int i) const
{
    const auto s = fatProc.settings(); auto pc = [] (float v) { return String (roundToInt (v * 100)) + "%"; }; auto pm = [] (float v) { const int n = roundToInt ((v - 0.5f) * 200); return (n > 0 ? "+" : "") + String (n); };
    switch (i) { case 0: return pc (s.band[fatProc.shownBand()].fat); case 1: return pm (s.tilt); case 2: return pm (s.bias); case 3: return pm (s.tone); case 4: return s.sub < 0.03f ? String ("OFF") : String (roundToInt (fat::subHz (s.sub))) + " HZ"; case 5: return pc (s.mix); default: return String ((s.out - 0.5f) * 24, 1) + " DB"; }
}
void FatEditor::paintPanel (Graphics& g)
{
    const int cow = roundToInt (proc.value (FatProcessor::bandId ("cow", fatProc.shownBand())));
    tag (g, "DRIVE", 34, 385); tag (g, "SHAPE", 378, 385); tag (g, "SPLIT", 686, 385); tag (g, "LUCK", 822, 385); tag (g, "OUTPUT", 378, 569);
    for (int i = 0; i < 3; ++i) { handText (g, fat::kCowNames[i], 281, 476 + 68 * (float) i, 27, 0, ink); if (i == cow) light (g, { 234, 458 + 68 * (float) i, 36, 36 }, 1, true, 9); }
    for (int i = 0; i < 5; ++i) light (g, { 158 + 34 * (float) i, 396, 20, 20 }, led[i], true, 9);
    if (proc.value ("multi") > 0.5f) light (g, { 707, 414, 70, 100 }, 1, false, 0); if (proc.value ("auto") > 0.5f) { light (g, { 744, 598, 68, 100 }, 1, false, 0); light (g, { 723, 603, 18, 18 }, 1, true, 8); }
    if (flash > 0) light (g, { 844, 430, 68, 68 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 846, 614, 68, 68 }, 1, true, 12);
    handText (g, "3 BANDS", 743, 532, 20, 1, ink); handText (g, "RANDOM", 879, 532, 20, 1, ink); handText (g, "AUTO GAIN", 778, 716, 22, 1, ink); handText (g, "ON", 880, 716, 22, 1, ink);
}
void FatEditor::tickPanel()
{
    const float z = fatProc.engine.level.load(), want = proc.value ("on") > 0.5f && z > 0.01f ? jlimit (0.0f, 1.0f, 0.2f + 0.8f * std::log2 (jmax (z, 0.5f) * 2) / 6) : 0; glow += (want - glow) * (want > glow ? 0.7f : 0.2f);
    bool changed = false; for (int i = 0; i < 5; ++i) { const float v = jlimit (0.0f, 1.0f, glow * 5 - (float) i); if (std::abs (v - led[i]) > 0.03f || (v == 0 && led[i] != 0)) { led[i] = v; changed = true; } } if (changed) redraw ({ 146, 384, 180, 44 });
}
