#include "Editor.h"
#include <BinaryData.h>

using namespace juce;
using graze::kLanes;

namespace
{
constexpr int W = 960, H = 774;
const char* laneNames[] = { "KICK", "SNARE", "HATS", "PERC", "BELL" };
struct KnobSpec { const char* label; float x, y, r; };
const KnobSpec specs[13] = { { "KICK", 96, 482, 54 }, { "SNARE", 222, 482, 54 }, { "HATS", 348, 482, 54 }, { "PERC", 474, 482, 54 }, { "BELL", 600, 482, 54 },
                             { "CHAOS", 84, 624, 29 }, { "SWING", 160, 624, 29 }, { "DRUNK", 634, 624, 40 }, { "STEPS", 236, 624, 29 }, { "HUMAN", 312, 624, 29 },
                             { "RANGE", 722, 624, 29 }, { "SPEED", 800, 624, 29 }, { "LOOP", 872, 624, 29 } };
const int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };
const Colour ink (0xff14110f), cream (0xfff6ecd0), mint (0xff7dffe6), pink (0xffff3d8b), rose (0xffff6ba6), yellow (0xffffe45c), violet (0xff7a5cff), dark (0xff08061a);

Typeface::Ptr timFace()   { static auto t = Typeface::createSystemTypefaceFor (BinaryData::Tim_ttf, BinaryData::Tim_ttfSize); return t; }
Typeface::Ptr pixelFace() { static auto t = Typeface::createSystemTypefaceFor (BinaryData::VT_ttf, BinaryData::VT_ttfSize); return t; }
// Punktgroesse wie im Mockup (CSS px), nicht JUCE-Zeilenhoehe
Font tim (float px)   { return Font (FontOptions (timFace())).withPointHeight (px); }
Font pixel (float px) { return Font (FontOptions (pixelFace())).withPointHeight (px); }

float widthOf (const Font& f, const String& t) { return GlyphArrangement::getStringWidth (f, t); }

void text (Graphics& g, const String& t, float x, float baseline, Colour c, float size, int align = 0)
{
    const auto f = pixel (size); const float w = align ? widthOf (f, t) : 0;
    g.setFont (f); g.setColour (c);
    g.drawSingleLineText (t, roundToInt (align == 1 ? x - w * 0.5f : align == 2 ? x - w : x), roundToInt (baseline));
}

// Handschrift ist duenn, deshalb mit Kontur
void handText (Graphics& g, const String& t, float x, float centreY, float size, int align, Colour c, float stroke = 0.6f)
{
    GlyphArrangement a; a.addLineOfText (tim (size), t, 0, 0);
    Path p; a.createPath (p); const auto b = p.getBounds();
    const float dx = align == 1 ? x - b.getCentreX() : align == 2 ? x - b.getRight() : x - b.getX();
    p.applyTransform (AffineTransform::translation (dx, centreY - b.getCentreY()));
    g.setColour (c); g.fillPath (p); g.strokePath (p, PathStrokeType (stroke));
}

Image picture (const char* data, int size) { return ImageCache::getFromMemory (data, size); }
std::unique_ptr<Drawable> vector (const char* data, int size)
{
    auto xml = parseXML (String::fromUTF8 (data, size)); return xml ? Drawable::createFromSVG (*xml) : nullptr;
}
PropertiesFile::Options prefs()
{
    PropertiesFile::Options o; o.applicationName = "GRAZE"; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o;
}
}

#include "Cow.h"

//==============================================================================
struct GrazeEditor::Knob : Component, SettableTooltipClient
{
    Knob (GrazeEditor& e, int i) : ed (e), index (i), param (*e.proc.apvts.getParameter (GrazeProcessor::knobIds[i])) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (specs[i].label); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= specs[index].r; }
    void paint (Graphics& g) override
    {
        const float r = specs[index].r, w = jmax (3.6f, r * 0.12f); const auto mid = getLocalBounds().toFloat().getCentre();
        if (index < 7 && modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
        {
            const float a = param.getValue(), b = jlimit (0.0f, 1.0f, a + shown), R = r * 0.98f; auto rad = [] (float v) { return degreesToRadians (-135.0f + 270.0f * v); };
            Path arc; arc.addCentredArc (mid.x, mid.y, R, R, 0, rad (jmin (a, b)), rad (jmax (a, b)), true); g.setColour (Colour (0xff2df5d0).withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
            const auto tip = mid.getPointOnCircumference (R, rad (b)); g.setColour (mint.withAlpha (0.3f)); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (tip.x - 3.2f, tip.y - 3.2f, 6.4f, 6.4f);
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f);
        g.setColour (cream);
        g.fillPath (p, AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (getLocalBounds().toFloat().getCentre()));
    }
    void mouseDown (const MouseEvent&) override { start = param.getValue(); param.beginChangeGesture(); show(); }
    void mouseDrag (const MouseEvent& e) override { set (start + (float) -e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 180.0f)); }
    void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { param.beginChangeGesture(); set (param.getDefaultValue()); param.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    {
        const float delta = index == 8 || index == 12 ? (d.deltaY > 0 ? 1.0f : -1.0f) / (index == 8 ? 11.0f : 5.0f) : d.deltaY * 0.25f;
        param.beginChangeGesture(); set (param.getValue() + delta); param.endChangeGesture();
    }
    void set (float v) { param.setValueNotifyingHost (param.convertTo0to1 (param.convertFrom0to1 (jlimit (0.0f, 1.0f, v)))); ed.proc.dirty = true; show(); repaint(); }
    void show();
    GrazeEditor& ed; int index; RangedAudioParameter& param; float start = 0, last = -1, shown = 0; bool modulated = false;
};

//==============================================================================
struct GrazeEditor::Press : Component, SettableTooltipClient
{
    Press (const String& name, std::function<void()> d, std::function<void()> u = {}) : down (std::move (d)), up (std::move (u)) { setTitle (name); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    void mouseUp (const MouseEvent&) override { if (up) up(); }
    std::function<void()> down, up;
};

//==============================================================================
struct GrazeEditor::Screen : Component
{
    explicit Screen (GrazeEditor& e) : ed (e), proc (e.proc) { setMouseCursor (MouseCursor::PointingHandCursor); }

    static constexpr float mx = 36, my = 44, mw = 244, mh = 180, gx = 346, gy = 44, gw = 516, gh = 190;

    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }

    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, 874, 244);
        if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.32f));
        for (int y = 3; y < 247; y += 3) g.fillRect (3, y, 874, 1);
    }

    void chip (Graphics& g, float x, float w, const String& t, bool lit = true)
    {
        g.setColour (violet.withAlpha (lit ? 1.0f : 0.6f)); g.drawRect (x, 13.0f, w, 24.0f, 1.0f); text (g, t, x + w * 0.5f, 31, lit ? mint : Colour (0xff9a8fd0), 20, 1);
    }

    void paintMain (Graphics& g)
    {
        const auto s = proc.liveSettings();
        const bool run = proc.playing.load();
        const graze::Pos cow { proc.cowX.load(), proc.cowY.load() };
        const auto step = proc.playStep.load();
        const auto now = Time::getMillisecondCounter();

        text (g, "<", 18, 30, mint, 24); text (g, ">", 280, 30, mint, 24, 2);
        text (g, proc.presetName + (proc.dirty ? " *" : ""), 149, 30, yellow, 22, 1);

        if (now < msgUntil) { text (g, msgA, gx, 30, rose, 22); text (g, msgB, gx + 10 + widthOf (pixel (22), msgA), 30, mint, 22); }
        else if (s.euclid)
        {
            String t ("EUCLID"); for (int l = 0; l < kLanes; ++l) t << "  " << graze::euclidHits (s, cow, l) << "/" << graze::laneLength (s, cow, l);
            text (g, t, gx, 30, mint, 20);
        }
        else
        {
            int n[4]; float w[4]; graze::weights (cow, n, w);
            int a = 0, b = 1; for (int i = 1; i < 4; ++i) if (w[i] > w[a]) a = i;
            b = a == 0 ? 1 : 0; for (int i = 0; i < 4; ++i) if (i != a && w[i] > w[b]) b = i;
            String t; t << graze::kSpots[n[a]].name << " " << roundToInt (w[a] * 100) << "%"; if (w[b] > 0.12f) t << "  " << graze::kSpots[n[b]].name << " " << roundToInt (w[b] * 100) << "%";
            text (g, t, gx, 30, mint, 20);
        }
        if (now >= msgUntil && hoverLane >= 0) { g.setColour (dark); g.fillRect (gx - 2, 12.0f, 318.0f, 25.0f); text (g, "DRAG = SHIFT   CLICK = LOCK", gx, 30, rose, 20); }
        const bool snd = proc.apvts.getRawParameterValue ("sound")->load() > 0.5f;
        chip (g, 668, 86, snd ? "SOUND" : "MIDI", snd); chip (g, 764, 98, "DRAG MIDI");

        paintMeadow (g, s, cow, now, step, run);

        const float sw = gw / 16, lh = gh / 5;
        for (int l = 0; l < kLanes; ++l)
        {
            const int n = graze::laneLength (s, cow, l), cur = graze::wrap (step, n);
            const auto loop = (int64) std::floor ((double) step / s.steps);
            const auto top = gy + (float) l * lh;
            const bool live = s.lane[l]; const float faint = live ? 1.0f : 0.3f;
            text (g, laneNames[l], gx - 10, top + 20, live ? rose : Colour (0xff77708f), 19, 2);
            if (! live) { const float nw = widthOf (pixel (19), laneNames[l]); g.setColour (Colour (0xff77708f)); g.fillRect (gx - 11 - nw, top + 13, nw + 2, 2.0f); }
            text (g, proc.noteName (l), gx - 10, top + 34, Colour (0xff9a8fd0), 15, 2);
            const int sh = s.shift[l]; const bool near = l == hoverLane;   // Versatz, immer sichtbar
            text (g, "<" + shiftText (sh) + ">", gx - 34, top + 34, near ? Colours::white : sh ? mint : Colour (0xff6a5bb0), 15, 2);
            if (near) { g.setColour (mint.withAlpha (0.10f)); g.fillRect (gx, top + 1, gw, lh - 2); }
            for (int t = 0; t < 16; ++t)
            {
                const auto o = graze::cellAt (s, cow, l, t, run ? loop : 0);
                Rectangle<float> r (gx + (float) t * sw + 2, top + 3, sw - 4, lh - 6);
                const bool act = run && t == cur, in = t < n; const float al = (in ? 1.0f : 0.25f) * faint;
                g.setColour ((act ? Colour (0xff2b1f5c) : t % 4 ? Colour (0xff120e30) : Colour (0xff1b1546)).withMultipliedAlpha (al)); g.fillRect (r);
                auto bar = r.withTop (r.getBottom() - jlimit (0.12f, 1.0f, o.v / 9.0f) * r.getHeight());
                if (o.hit && in) { g.setColour ((act && live ? pink : Colour (0xff7d49cf)).withMultipliedAlpha (al)); g.fillRect (bar); g.setColour ((act && live ? Colours::white : mint).withMultipliedAlpha (al)); g.fillRect (bar.withHeight (2)); }
                else if (o.v > 0.6f) { g.setColour (Colour (0xff4c3b96).withMultipliedAlpha (al)); g.drawRect (bar, 1.0f); }
                if (const int k = s.lock[l][t]) { g.setColour (yellow.withMultipliedAlpha (al)); g.drawRect (r, 2.0f); if (k == 2) g.drawLine ({ r.reduced (6).getTopLeft(), r.reduced (6).getBottomRight() }, 2.0f); }
            }
        }
    }

    void paintMeadow (Graphics& g, const graze::Settings& s, graze::Pos cow, uint32 now, int64 step, bool run)
    {
        constexpr float cw = mw / 25, ch = mh / 18;
        const int ci = jmin (24, (int) (cow.x * 25)), cj = jmin (17, (int) (cow.y * 18)); eaten[ci][cj] = now;
        for (int i = 0; i < 25; ++i) for (int j = 0; j < 18; ++j)
        {
            const float e = eaten[i][j] == 0 ? 0.0f : jlimit (0.0f, 1.0f, 1.0f - (float) (now - eaten[i][j]) / 9000.0f);
            const float lv = s.euclid ? 0.1f : 0.2f + 0.8f * (float) j / 17.0f * (0.8f + 0.2f * std::sin ((float) i * 0.5f));   // unten dichter
            g.setColour (Colour ((uint8) (34 + lv * 50), (uint8) (22 + lv * 24), (uint8) (74 + lv * 66)).withAlpha (1.0f - e * 0.8f));
            g.fillRect (mx + (float) i * cw + 0.5f, my + (float) j * ch + 0.5f, cw - 1, ch - 1);
            const int h = (i * 73 + j * 151 + i * j * 7) % 11;
            if (! s.euclid && h < 3 && e < 0.3f)
            {
                const float x = mx + (float) i * cw + 5, y = my + (float) j * ch + 9; g.setColour (Colour (0x8c2df5d0));
                g.drawLine (x, y, x - 2.5f, y - 5, 1.2f); g.drawLine (x, y, x, y - 7, 1.2f); g.drawLine (x, y, x + 2.5f, y - 5, 1.2f);
            }
        }
        const Colour pale (0xffe9e2ff);
        if (s.euclid)
        {
            const float ox = mx + mw / 2, oy = my + mh / 2;
            for (int l = 0; l < kLanes; ++l)
            {
                const int n = graze::laneLength (s, cow, l); const float R = 84.0f - (float) l * 14.0f;
                g.setColour (Colour (0xff4c3b96)); g.drawEllipse (ox - R, oy - R, 2 * R, 2 * R, 1.0f);
                for (int t = 0; t < n; ++t)
                {
                    const auto o = graze::cellAt (s, cow, l, t, run ? (int64) std::floor ((double) step / s.steps) : 0);
                    const float an = (float) t / (float) n * MathConstants<float>::twoPi - MathConstants<float>::halfPi; const bool act = run && t == graze::wrap (step, n);
                    const float d = o.hit ? (act ? 5.5f : 4.0f) : 2.2f;
                    g.setColour ((act && s.lane[l] ? pink : o.hit ? mint : Colour (0xff33205f)).withMultipliedAlpha (s.lane[l] ? 1.0f : 0.25f)); g.fillEllipse (ox + std::cos (an) * R - d, oy + std::sin (an) * R - d, 2 * d, 2 * d);
                }
            }
        }
        else
        {
            auto tag = [&] (const String& t, int col, float y, Colour c, float size)
            {
                const float w = widthOf (pixel (size), t), x = col == 0 ? mx + 6 : col == 1 ? mx + (mw - w) * 0.5f : mx + mw - 6 - w;
                g.setColour (dark.withAlpha (0.78f)); g.fillRect (x - 3, y - 13, w + 6, 17.0f); text (g, t, x, y, c, size);
            };
            for (int n = 0; n < 6; ++n) tag (graze::kSpots[n].name, n % 3, n < 3 ? my + 16 : my + mh - 6, pale, 17);
        }
        axis (g, s.euclid);
        if (s.drunk)
        {
            const auto dry = proc.currentSettings(); auto at = [&] (graze::Pos q) { return Point<float> (mx + jlimit (0.14f, 0.85f, q.x) * mw, my + jlimit (0.16f, 0.83f, q.y) * mh); };
            // Auslauf um den Ausgangspunkt, dazu der Weg der naechsten Takte
            const auto home = at ({ dry.x, dry.y }); const float rx = jmax (6.0f, dry.range * 0.6f * mw * (1.4f + 0.6f * dry.roam)), ry = jmax (6.0f, dry.range * 0.6f * mh * (1.4f + 0.6f * dry.roam));
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (mx, my, mw, mh).toNearestInt());
            Path zone; zone.addEllipse (home.x - rx, home.y - ry, 2 * rx, 2 * ry); g.setColour (yellow.withAlpha (0.08f)); g.fillPath (zone);
            const float dash[] = { 4, 4 }; Path dashed; PathStrokeType (1.4f).createDashedStroke (dashed, zone, dash, 2); g.setColour (yellow.withAlpha (0.75f)); g.fillPath (dashed);
            g.drawLine (home.x - 4, home.y, home.x + 4, home.y, 1.6f); g.drawLine (home.x, home.y - 4, home.x, home.y + 4, 1.6f);
            const double rate = graze::wanderRate (s), from = run ? proc.cowPhase.load() : 0.0, q0 = run ? proc.cowPpq.load() : 0.0; Point<float> last;
            for (int i = 0; i <= 96; ++i)
            {
                const double q = i * 16.0 / 96.0; const auto p = at (graze::cowAt (s, s.loop > 0 ? graze::loopPpq (s, q0 + q) * rate : from + q * rate));
                if (i) { g.setColour (pink.withAlpha (0.85f * (1.0f - (float) i / 110.0f))); g.drawLine ({ last, p }, 1.8f); } last = p;
            }
        }
        paintCow (g, s, cow, now, run);
    }

    // Laeuft, wenn sie sich bewegt, und frisst, wenn sie steht. Bei jeder Kick geht das Maul auf.
    void paintCow (Graphics& g, const graze::Settings& s, graze::Pos cow, uint32 now, bool run)
    {
        auto& w = walker; const float kx = mx + jlimit (0.14f, 0.85f, cow.x) * mw, ky = my + jlimit (0.16f, 0.83f, cow.y) * mh;
        const float dt = w.last == 0 ? 0.0f : jlimit (0.0f, 0.1f, (float) (now - w.last) / 1000.0f); w.last = now;
        if (w.x < 0) { w.x = kx; w.y = ky; }
        const float dx = kx - w.x, dy = ky - w.y, speed = dt > 0 ? std::sqrt (dx * dx + dy * dy) / dt : 0.0f; w.x = kx; w.y = ky;
        const bool moving = speed > 1.5f; auto glide = [dt] (float& v, float to, float seconds) { v += (to - v) * jmin (1.0f, dt / seconds); };
        glide (w.walk, moving ? jlimit (0.35f, 1.0f, speed / 40.0f) : 0.0f, 0.15f); glide (w.graze, moving || draggingCow || s.drunk ? 0.0f : 1.0f, 0.35f);
        if (std::abs (dx) > 0.12f) w.face = dx > 0 ? 1.0f : -1.0f; w.step += dt * jlimit (4.0f, 16.0f, 4 + speed * 0.12f) * (moving ? 1.0f : 0.0f);

        const float t = (float) (now % 1000000) / 1000.0f, z = s.euclid ? 0.42f : 0.56f, foot = ky + 38 * z; const bool tipsy = s.drunk && s.roam > 0.3f;
        const float lean = s.drunk && run ? std::sin (t * 2.3f) * 0.2f * s.roam : 0.0f;
        // Schatten und Bodenring: pink = WANDER ist an
        const float rx = 46 * z, ry = 11 * z; g.setColour (dark.withAlpha (0.55f)); g.fillEllipse (kx - rx * 1.15f, foot - ry * 1.3f, rx * 2.3f, ry * 2.6f);
        g.setColour (s.drunk ? pink : Colour (0xff9a8fd0)); g.drawEllipse (kx - rx, foot - ry, rx * 2, ry * 2, 1.8f);
        CowPose o; o.time = t; o.step = w.step; o.walk = w.walk; o.graze = w.graze; o.sing = run ? jmin (1.0f, ed.glow[0] * 1.2f) : 0.0f; o.tipsy = tipsy; o.blink = std::fmod (t * 0.7f, 3.0f) < 0.1f; o.col = Colour (0xffc9b3ff); o.fill = Colour (0xff2a1a55);
        { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (lean).scaled (w.face * z, z).translated (kx - w.face * 5 * z, foot)); drawCow (g, o); }
        if (tipsy && run && std::fmod (t, 7.0f) < 0.9f)   // Schluckauf
        {
            const float X = jlimit (mx + 20, mx + mw - 20, kx + w.face * 44 * z), Y = jmax (my + 16, foot - 84 * z); g.setColour (cream); g.fillRoundedRectangle (X - 17, Y - 13, 34, 17, 5); text (g, "HIC", X, Y, dark, 17, 1);
        }
    }

    // Achsen aussen an der Weide: unten links/rechts, links oben/unten
    void axis (Graphics& g, bool euclid)
    {
        const Colour c (0xffb3a6ea); const auto f = pixel (16);
        auto line = [&] (const String& a, const String& b, float length)
        {
            const float wa = widthOf (f, a), wb = widthOf (f, b);
            text (g, a, 0, 12, c, 16); text (g, b, length, 12, c, 16, 2);
            g.setColour (c.withAlpha (0.7f)); g.drawArrow ({ wa + 8, 7.5f, length - wb - 8, 7.5f }, 1.2f, 7, 7);
        };
        { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::translation (mx, my + mh + 3)); if (euclid) line ("IN LINE", "ROTATED", mw); else line ("STRAIGHT", "BROKEN", mw); }
        { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (-MathConstants<float>::halfPi).translated (mx - 19, my + mh));
          // von unten nach oben gelesen, Pfeil zeigt nach unten zu "mehr"
          const String low = euclid ? "SHORTER" : "BUSY", top = euclid ? "EQUAL" : "SPARSE"; const float wl = widthOf (f, low), wt = widthOf (f, top);
          text (g, low, 0, 12, c, 16); text (g, top, mh, 12, c, 16, 2); g.setColour (c.withAlpha (0.7f)); g.drawArrow ({ mh - wt - 8, 7.5f, wl + 8, 7.5f }, 1.2f, 7, 7); }
    }

    void toggleLane (int l) { const bool on = proc.currentSettings().lane[l]; proc.setParam ("lane" + String (l + 1), on ? 0.0f : 1.0f); message (laneNames[l], on ? "OFF" : "ON"); }

    void paintBrowser (Graphics& g)
    {
        text (g, proc.presetName + (proc.dirty ? " *" : ""), 18, 30, yellow, 22); text (g, String (proc.presetIndex + 1) + "/" + String (graze::kNumPresets), 340, 30, rose, 20);
        chip (g, 764, 98, "CLOSE");
        for (int i = 0; i < graze::kNumBanks; ++i)
        {
            const float y = 42.0f + (float) i * 24; if (i == bank) { g.setColour (Colour (0xff5b2f9c)); g.fillRect (12.0f, y + 1, 100.0f, 22.0f); }
            text (g, graze::kBanks[i], 18, y + 18, i == bank ? Colours::white : rose, 19);
        }
        const int cols = graze::kBankCols[bank]; const float w = 744.0f / (float) cols;
        for (int q = 0; q < 10; ++q) for (int k = 0; k < cols; ++k)
        {
            const int i = graze::kBankStart[bank] + q * cols + k; const float x = 122 + (float) k * w, y = 42 + (float) q * 19.6f; const bool on = i == proc.presetIndex;
            if (on) { g.setColour (pink); g.fillRect (x, y + 1, w - 3, 18.0f); }
            text (g, graze::kPresets[i].name, x + 3, y + 15, on ? dark : mint, cols > 5 ? 16.0f : 18.0f);
        }
    }

    void moveCow (Point<float> p) { proc.apvts.getParameter ("x")->setValueNotifyingHost (jlimit (0.0f, 1.0f, (p.x - mx) / mw)); proc.apvts.getParameter ("y")->setValueNotifyingHost (jlimit (0.0f, 1.0f, (p.y - my) / mh)); proc.dirty = true; }

    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; draggingCow = dragMidi = false;
        if (browser)
        {
            if (p.y < 40) { if (p.x > 740) browser = false; repaint(); return; }
            if (p.x < 116) bank = jlimit (0, graze::kNumBanks - 1, (int) ((p.y - 42) / 24));
            else
            {
                const int cols = graze::kBankCols[bank], c = (int) ((p.x - 122) / (744.0f / (float) cols)), q = (int) ((p.y - 42) / 19.6f);
                if (p.x >= 122 && c < cols && q >= 0 && q < 10) proc.loadPreset (graze::kBankStart[bank] + q * cols + c);
            }
            repaint(); return;
        }
        if (p.y < 40)
        {
            if (p.x < 46) proc.loadPreset (proc.presetIndex - 1);
            else if (p.x < 252) { bank = graze::kPresets[proc.presetIndex].bank; browser = true; }
            else if (p.x < 300) proc.loadPreset (proc.presetIndex + 1);
            else if (p.x >= 668 && p.x < 756) { const bool on = proc.apvts.getRawParameterValue ("sound")->load() > 0.5f; proc.setParam ("sound", on ? 0.0f : 1.0f); message ("SOUND", on ? "OFF, MIDI ONLY" : "ON"); }
            else if (p.x >= 764) { dragMidi = true; message ("DRAG MIDI", "INTO A CLIP SLOT"); }
            repaint(); return;
        }
        if (p.x < mx + mw + 8)
        {
            draggingCow = true; proc.apvts.getParameter ("x")->beginChangeGesture(); proc.apvts.getParameter ("y")->beginChangeGesture(); moveCow (p); return;
        }
        const int l = (int) ((p.y - gy) / (gh / 5));
        if (l < 0 || l >= kLanes) return;
        if (p.x < gx - 4)
        {
            if (p.y - gy - (float) l * gh / 5 < 23) toggleLane (l);
            else if (p.x < gx - 33) setShift (l, shiftOf (l) + (p.x < gx - 46 ? -1 : 1));
            else chooseNote (l);
            return;
        }
        const int t = (int) ((p.x - gx) / (gw / 16));
        // erst beim Loslassen entscheiden: kurz geklickt = Schritt festhalten, gezogen = Spur verschieben
        if (p.x >= gx && t < 16) { pressLane = l; pressStep = t; shiftStart = shiftOf (l); shifting = false; }
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (draggingCow) moveCow (e.position);
        else if (pressLane >= 0)
        {
            const float dx = e.position.x - e.mouseDownPosition.x; auto* p = proc.apvts.getParameter ("shift" + String (pressLane + 1));
            if (! shifting && std::abs (dx) > 8) { shifting = true; p->beginChangeGesture(); }
            if (shifting) { p->setValueNotifyingHost (p->convertTo0to1 ((float) jlimit (-8, 8, shiftStart + roundToInt (dx / (gw / 16))))); proc.dirty = true; tellShift (pressLane); }
        }
        else if (dragMidi && e.getDistanceFromDragStart() > 6)
        {
            dragMidi = false; const auto f = proc.writeMidiClip();
            if (f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
        }
    }
    int shiftOf (int l) const { return proc.currentSettings().shift[l]; }
    static String shiftText (int n) { return (n > 0 ? "+" : "") + String (n); }
    void tellShift (int l) { message (String (laneNames[l]) + " SHIFT", shiftText (shiftOf (l))); }
    void setShift (int l, int n) { proc.setParam ("shift" + String (l + 1), (float) jlimit (-8, 8, n)); proc.dirty = true; tellShift (l); }
    int laneAt (Point<float> p) const { const int l = (int) std::floor ((p.y - gy) / (gh / 5)); return ! browser && p.x >= gx && p.x < gx + gw && l >= 0 && l < kLanes ? l : -1; }
    void mouseMove (const MouseEvent& e) override { const int l = laneAt (e.position); if (l != hoverLane) { hoverLane = l; setMouseCursor (l >= 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::PointingHandCursor); repaint(); } }
    void mouseExit (const MouseEvent&) override { hoverLane = -1; repaint(); }
    void mouseDoubleClick (const MouseEvent& e) override
    {
        const int l = (int) std::floor ((e.position.y - gy) / (gh / 5));
        if (! browser && l >= 0 && l < kLanes && e.position.x >= gx - 62 && e.position.x < gx - 33 && e.position.y - gy - (float) l * gh / 5 >= 23) setShift (l, 0);
    }
    void mouseUp (const MouseEvent&) override
    {
        if (pressLane >= 0)
        {
            const int l = pressLane, t = pressStep; pressLane = -1;
            if (shifting) proc.apvts.getParameter ("shift" + String (l + 1))->endChangeGesture();
            else { proc.cycleLock (l, t); const char* n[] = { "AUTO", "LOCK ON", "LOCK OFF" }; message (String (laneNames[l]) + " " + String (t + 1), n[proc.getLock (l, t)]); }
            shifting = false; repaint(); return;
        }
        if (draggingCow) { proc.apvts.getParameter ("x")->endChangeGesture(); proc.apvts.getParameter ("y")->endChangeGesture(); draggingCow = false; }
    }

    void chooseNote (int lane)
    {
        PopupMenu m; m.addSectionHeader (String (laneNames[lane]) + " NOTE"); const int cur = roundToInt (proc.apvts.getRawParameterValue ("note" + String (lane + 1))->load());
        for (int oct = 0; oct < 11; ++oct)
        {
            PopupMenu sub; for (int n = oct * 12; n < jmin (128, oct * 12 + 12); ++n) sub.addItem (n + 1, MidiMessage::getMidiNoteName (n, true, true, 3) + "  (" + String (n) + ")", true, n == cur);
            m.addSubMenu ("C" + String (oct - 2) + (oct * 12 == 36 ? "  (Drum Rack)" : ""), sub, true, nullptr, cur / 12 == oct);
        }
        m.showMenuAsync (PopupMenu::Options().withTargetComponent (this).withParentComponent (&ed), [safe = SafePointer<Screen> (this), lane] (int r) { if (safe && r > 0) { safe->proc.setParam ("note" + String (lane + 1), (float) (r - 1)); safe->repaint(); } });
    }

    GrazeEditor& ed; GrazeProcessor& proc;
    struct { float x = -1, y = 0, face = 1, walk = 0, graze = 1, step = 0; uint32 last = 0; } walker;   // Kuh im Display
    uint32 eaten[25][18] {}; uint32 msgUntil = 0; String msgA, msgB; int bank = 3; bool browser = false, draggingCow = false, dragMidi = false, shifting = false; int hoverLane = -1, pressLane = -1, pressStep = 0, shiftStart = 0;
};

//==============================================================================
struct GrazeEditor::Device : Component
{
    explicit Device (GrazeEditor& e) : ed (e), screen (e)
    {
        setOpaque (true);
        shots[0] = picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize); shots[1] = picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize); shots[2] = picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize);
        lit = picture (BinaryData::an_jpg, BinaryData::an_jpgSize);
        title = vector (BinaryData::tb_svg, BinaryData::tb_svgSize); minis = vector (BinaryData::mi_svg, BinaryData::mi_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        addAndMakeVisible (screen); screen.setBounds (40, 130, 880, 250);
        for (int i = 0; i < 13; ++i) { auto* k = knobs.add (new Knob (e, i)); addAndMakeVisible (k); const auto& s = specs[i]; k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
        auto& p = e.proc;
        auto toggle = [&p, this] (const char* id, const char* name) { return [&p, this, id, name] { const bool on = p.apvts.getRawParameterValue (id)->load() > 0.5f; p.setParam (id, on ? 0.0f : 1.0f); if (String (id) != "on") p.dirty = true; screen.message (name, on ? "OFF" : "ON"); }; };
        add ({ 494, 584, 76, 76 }, "Wander", toggle ("drunk", "WANDER")); add ({ 350, 588, 66, 82 }, "Euclid", toggle ("euclid", "EUCLID"));
        for (int i = 0; i < 5; ++i) add ({ 129 + 126 * i, 421, 30, 30 }, String (laneNames[i]) + " on/off", [this, i] { screen.toggleLane (i); });
        add ({ 680, 442, 76, 76 }, "Random", [this, &p] { p.randomise(); rnd = 6; screen.browser = false; screen.repaint(); });
        add ({ 763, 442, 76, 76 }, "Fill", [&p] { p.setParam ("fill", 1); }, [&p] { p.setParam ("fill", 0); });
        add ({ 846, 442, 76, 76 }, "On", toggle ("on", "GRAZE"));
        add ({ 30, 724, 60, 34 }, "90 %", [this] { ed.proc.sizePercent = 90; ed.applySize(); screen.message ("SIZE", "90%"); });
        add ({ 92, 724, 32, 34 }, "Smaller", [this] { ed.stepSize (-1); }); add ({ 124, 724, 32, 34 }, "Bigger", [this] { ed.stepSize (1); });
        add ({ 690, 26, 230, 66 }, "GRAZE " JucePlugin_VersionString, {}); presses.getLast()->setMouseCursor (MouseCursor::NormalCursor);
        add ({ 872, 708, 56, 66 }, "MILK-SHAKE", [this] { ed.toggleDrawer(); });
        const char* looks[] = { "Metal", "Wood", "Cowhide" };
        for (int i = 0; i < 3; ++i) add ({ 467 + 32 * i, 724, 32, 34 }, looks[i], [this, i] { ed.setLook (i + 1); });
    }
    void add (Rectangle<int> r, const String& name, std::function<void()> d, std::function<void()> u = {})
    {
        auto* b = presses.add (new Press (name, std::move (d), std::move (u))); b->setTooltip (name); b->setBounds (r); addAndMakeVisible (b);
    }
    void light (Graphics& g, Rectangle<float> r, float amount, bool round, float spread)
    {
        if (amount < 0.02f) return;
        Graphics::ScopedSaveState save (g);
        if (spread > 0)
        {
            const auto c = r.getCentre(); const float R = r.getWidth() * 0.5f + spread;
            ColourGradient glowing (Colour (255, 40, 20).withAlpha (0.45f * amount), c, Colour (255, 40, 20).withAlpha (0.0f), c.translated (R, 0), true); glowing.addColour (0.55, Colour (255, 40, 20).withAlpha (0.4f * amount));
            g.setGradientFill (glowing); g.fillEllipse (r.expanded (spread));
        }
        Path clip; if (round) clip.addEllipse (r); else clip.addRectangle (r); g.reduceClipRegion (clip);
        g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (30, 405, 900, 310));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        const Rectangle<float> all (0, 0, W, H);
        g.drawImage (shots[ed.proc.look - 1], all);
        if (title) title->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f, AffineTransform::translation (0, 8));
        const Colour black (0xff111111);
        handText (g, "LET THE BEAT WANDER", 40, 84, 27, 0, black);
        if (logo) logo->drawWithin (g, { 718, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        auto on = [this] (const char* id) { return ed.proc.apvts.getRawParameterValue (id)->load() > 0.5f; };
        // Hebel vor der Schrift zeichnen, sonst verdeckt er sie
        if (on ("euclid")) light (g, { 346, 582, 76, 92 }, 1, false, 0);
        for (auto& s : specs) handText (g, s.label, s.x, s.y < 500 ? 550.0f : s.x < 440 ? 669.0f : 682.0f, s.r > 50 ? 26.0f : s.r > 35 ? 25.0f : 21.0f, 1, ink);
        handText (g, "RANDOM", 718, 538, 21, 1, ink); handText (g, "FILL", 801, 538, 21, 1, ink); handText (g, "ON", 884, 538, 21, 1, ink); handText (g, "EUCLID", 376, 687, 18, 1, ink); handText (g, "WANDER", 532, 682, 24, 1, ink);
        handText (g, "SIZE", 88, 741, 22, 2, black, 0.5f); handText (g, "LOOKS", 463, 741, 22, 2, black, 0.5f); handText (g, "MOD", 868, 741, 22, 2, black, 0.5f);
        g.setOpacity (1.0f); g.drawImage (ed.proc.modOpen ? leverDown : leverUp, Rectangle<float> (872, 708, 56, 66));

        light (g, { 684, 446, 68, 68 }, rnd > 0 ? 1.0f : 0.0f, true, 12); light (g, { 767, 446, 68, 68 }, on ("fill") ? 1.0f : 0.0f, true, 12); light (g, { 850, 446, 68, 68 }, on ("on") ? 1.0f : 0.0f, true, 12);
        if (on ("drunk")) light (g, { 498, 588, 68, 68 }, ed.pulse, true, 20);   // WANDER pulsiert, solange die Kuh laeuft
        const auto now = ed.proc.currentSettings();
        for (int l = 0; l < 5; ++l) if (now.lane[l]) light (g, { 132.0f + 126.0f * (float) l, 424, 24, 24 }, 0.3f + 0.7f * ed.glow[l], true, 10);   // an = glimmt, Schlag = hell
    }
    GrazeEditor& ed; Screen screen; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
    Image shots[3], lit, leverUp = picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize), leverDown = picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize); std::unique_ptr<Drawable> title, minis, logo; int rnd = 0; int state = -1;
};

#include "Drawer.h"

//==============================================================================
struct GrazeEditor::MapLayer : Component
{
    explicit MapLayer (GrazeEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); }
    Path zone (int t) const
    {
        Path p;
        if (t < 7) { const auto& s = specs[t]; const float r = s.r + 6; p.addEllipse (s.x - r, s.y - r, 2 * r, 2 * r); }
        else if (t == 7) p.addRoundedRectangle (76, 268, 246, 104, 5);
        else p.addRoundedRectangle (58, 174, 264, 90, 5);
        return p;
    }
    int find (Point<float> q) const
    {
        for (int t = 0; t < 7; ++t) if (q.getDistanceFrom ({ specs[t].x, specs[t].y }) <= specs[t].r + 9) return t;
        for (int t = 7; t < 9; ++t) if (zone (t).contains (q)) return t;
        return -1;
    }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return;
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (0, 0, W, H); for (int t = 0; t < 7; ++t) shade.addPath (zone (t)); shade.addRectangle (40, 130, 880, 250);
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade);
        const auto m = ed.proc.modSettings();
        for (int t = 0; t < graze::kOwnTargets; ++t)
        {
            const auto p = zone (t); const Colour c = std::abs (milkshake::amount (m.slot[ed.mapping], t)) > 0.004f ? yellow : Colour (0xff2df5d0);
            if (t == over) { g.setColour (c.withAlpha (0.2f)); g.fillPath (p); }
            g.setColour (c.withAlpha (0.3f)); g.strokePath (p, PathStrokeType (8)); g.setColour (c); g.strokePath (p, PathStrokeType (t == over ? 4.0f : 2.5f));
            if (t > 6) { const auto b = p.getBounds(); g.setColour (dark.withAlpha (0.85f)); g.fillRect (b.getCentreX() - 34, b.getCentreY() - 13, 68.0f, 24.0f); text (g, graze::kTargetNames[t], b.getCentreX(), b.getCentreY() + 6, c, 22, 1); }
        }
        g.setColour (Colour (0xff33205f)); g.fillRect (346, 350, 571, 26);
        const String n = "MOD " + String (ed.mapping + 1); text (g, n, 356, 369, yellow, 20);
        text (g, over < 0 ? "CLICK A KNOB OR THE MEADOW" : graze::kTargetNames[over], 366 + widthOf (pixel (20), n), 369, mint, 20); text (g, "SHIFT ADDS   ESC CANCELS", 907, 369, rose, 20, 2);
    }
    void mouseMove (const MouseEvent& e) override { const int t = find (e.position); if (t != over) { over = t; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override { const int t = find (e.position); if (t < 0) ed.setMapping (-1); else ed.assign (t, e.mods.isShiftDown()); }
    GrazeEditor& ed; int over = -1;
};

void GrazeEditor::setMapping (int slot)
{
    mapping = slot; mapLayer->over = -1; mapLayer->setVisible (slot >= 0); if (slot >= 0) { mapLayer->toFront (false); setWantsKeyboardFocus (true); grabKeyboardFocus(); }
    mapLayer->repaint(); drawer->repaint();
}

void GrazeEditor::assign (int target, bool add)
{
    const int s = mapping; if (s < 0) return; const auto q = proc.modSettings().slot[s]; const String id = "mod" + String (s + 1);
    if (add && Drawer::Panel::active (q)) { if (target != q.target) proc.setParam (GrazeProcessor::cellId (s, target), 0.4f); }
    else { proc.setParam (GrazeProcessor::cellId (s, target), 0); proc.setParam (id + "Target", (float) target); if (std::abs (q.depth) < 0.004f) proc.setParam (id + "Depth", 0.4f); }
    proc.setParam (id + "On", 1); proc.dirty = true; say ("MOD " + String (s + 1), graze::kTargetNames[target]);
    if (add) { mapLayer->repaint(); drawer->repaint(); } else setMapping (-1);
}

bool GrazeEditor::keyPressed (const KeyPress& k) { if (mapping >= 0 && k == KeyPress::escapeKey) { setMapping (-1); return true; } return false; }

void GrazeEditor::Knob::show()
{
    const auto s = ed.proc.liveSettings(); const graze::Pos p { ed.proc.cowX.load(), ed.proc.cowY.load() };
    String t = String (roundToInt (param.getValue() * 100)) + "%";
    if (index == 12) t = s.loop ? String (graze::kLoopBars[s.loop]) + (s.loop == 1 ? " BAR" : " BARS") : String ("OFF");
    else if (index == 8) t = String (s.steps) + "/16"; else if (index == 6) t = String (roundToInt (50 + s.swing * 25)) + "%";
    else if (s.euclid && index < 5) t = String (graze::euclidHits (s, p, index)) + "/" + String (graze::laneLength (s, p, index));
    ed.device->screen.message (specs[index].label, t);
}

//==============================================================================
GrazeEditor::GrazeEditor (GrazeProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    if (proc.look == 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.look = jlimit (1, 3, a.getUserSettings()->getIntValue ("look", 1)); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H);
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (0, H + 8, W, Drawer::height); drawer->setVisible (proc.modOpen);
    mapLayer = std::make_unique<MapLayer> (*this); addChildComponent (*mapLayer); mapLayer->setBounds (0, 0, W, H);
    setResizable (false, false); applySize(); startTimerHz (30);
}
GrazeEditor::~GrazeEditor() { stopTimer(); }
void GrazeEditor::resized() { const auto t = AffineTransform::scale ((float) proc.sizePercent / 100.0f); if (device) device->setTransform (t); if (drawer) drawer->setTransform (t); if (mapLayer) mapLayer->setTransform (t); }
void GrazeEditor::applySize() { const int h = H + (proc.modOpen ? 8 + Drawer::height : 0); setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (h * proc.sizePercent / 100.0)); resized(); }
void GrazeEditor::say (const String& a, const String& b) { device->screen.message (a, b); }

void GrazeEditor::toggleDrawer()
{
    if (mapping >= 0) setMapping (-1);
    proc.modOpen = ! proc.modOpen;
    if (proc.modOpen)   // offen ist das Geraet hoch: wenn noetig auf den Bildschirm einpassen, beim Schliessen zurueck
    {
        closedSize = 0; int room = 0; if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) room = d->userArea.getHeight() - 60;
        int fit = sizes[0]; for (int s : sizes) if ((H + 8 + Drawer::height) * s / 100 <= room) fit = s;
        if (room > 300 && proc.sizePercent > fit) { closedSize = proc.sizePercent; proc.sizePercent = autoSize = fit; }
    }
    else if (closedSize > 0 && proc.sizePercent == autoSize) proc.sizePercent = closedSize;
    drawer->setVisible (proc.modOpen); applySize(); device->repaint();
}

void GrazeEditor::stepSize (int dir)
{
    int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i;
    proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + dir)]; applySize();
    device->screen.message ("SIZE", String (proc.sizePercent) + "%");
}
void GrazeEditor::setLook (int l)
{
    proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); drawer->repaint();
}

void GrazeEditor::timerCallback()
{
    for (int l = 0; l < 5; ++l)
    {
        const float f = proc.flash[(size_t) l].exchange (0.0f), old = glow[l]; glow[l] = jmax (f, glow[l] * 0.78f); if (glow[l] < 0.02f) glow[l] = 0;
        if (std::abs (glow[l] - old) > 0.01f) device->repaint (120 + 126 * l, 412, 48, 48);
    }
    {
        const bool walking = proc.apvts.getRawParameterValue ("drunk")->load() > 0.5f, moving = walking && proc.playing.load();
        const float p = moving ? 0.8f + 0.2f * std::sin ((float) Time::getMillisecondCounter() / 160.0f) : 0.85f; if (walking && std::abs (p - pulse) > 0.01f) { pulse = p; device->repaint (470, 560, 124, 124); }
    }
    auto bit = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load() > 0.5f ? 1 : 0; };
    if (device->rnd > 0) --device->rnd;
    const int st = bit ("drunk") | bit ("euclid") << 1 | bit ("fill") << 2 | bit ("on") << 3 | (device->rnd > 0 ? 16 : 0)
                 | bit ("lane1") << 5 | bit ("lane2") << 6 | bit ("lane3") << 7 | bit ("lane4") << 8 | bit ("lane5") << 9;
    if (st != device->state) { device->state = st; device->repaint (20, 408, 920, 304); device->screen.setAlpha (bit ("on") ? 1.0f : 0.35f); }
    for (auto* k : device->knobs) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
    const auto m = proc.modSettings();
    for (int i = 0; i < 7; ++i)
    {
        bool on = false; for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], i)) > 0.004f) on = true;
        auto* k = device->knobs[i]; const float o = proc.liveOffset (i); if (on != k->modulated || std::abs (o - k->shown) > 0.002f) { k->modulated = on; k->shown = o; k->repaint(); }
    }
    drawer->tick(); device->screen.repaint();
}
