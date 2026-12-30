// Alles, was man sieht: Regler, Menue am Punkt, Presets, Display, Geraet
#pragma once
#include <BinaryData.h>
#include "Editor.h"
using namespace juce;
using MP = MowerProcessor; using mower::B; using mower::kPoints;

inline namespace mowui
{
constexpr int W = 960, H = 816, SX = 40, SY = 124, SW = 880, SH = 420;                                   // Geraet, Display
constexpr float XA = 46, XB = 858, TY = 150, TH = 78, FY = 318, LY = 332, LH = 36, pi = MathConstants<float>::pi;   // Achse im Display, Linie mit den Punkten, Boden, Streifen CUT
constexpr int N1 = 240;                                                                                 // Stellen, an denen gezeichnet wird
inline const Colour ac (0xff3fe0d8), white (0xffffffff), dark (0xff08080b), sky (0xff081226), pale (0xff9fb0cc), dim (0xff8fa3c7), milk (0xffeef2f4), edge (0xff2f4575), cow (0xff0b1833);
inline const int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };

inline Typeface::Ptr timFace()   { static auto t = Typeface::createSystemTypefaceFor (BinaryData::Tim_ttf, BinaryData::Tim_ttfSize); return t; }
inline Typeface::Ptr pixelFace() { static auto t = Typeface::createSystemTypefaceFor (BinaryData::VT_ttf, BinaryData::VT_ttfSize); return t; }
inline Font tim (float px)   { return Font (FontOptions (timFace())).withPointHeight (px); }
inline Font pixel (float px) { return Font (FontOptions (pixelFace())).withPointHeight (px); }
inline float widthOf (const Font& f, const String& t) { return GlyphArrangement::getStringWidth (f, t); }
inline void text (Graphics& g, const String& t, float x, float base, Colour c, float size, int align = 0) { const auto f = pixel (size); const float w = align ? widthOf (f, t) : 0; g.setFont (f); g.setColour (c); g.drawSingleLineText (t, roundToInt (align == 1 ? x - w * 0.5f : align == 2 ? x - w : x), roundToInt (base)); }
inline Path handPath (const String& t, float size) { GlyphArrangement a; a.addLineOfText (tim (size), t, 0, 0); Path p; a.createPath (p); return p; }
inline void handText (Graphics& g, const String& t, float x, float cy, float size, int align, Colour c = white) { auto p = handPath (t, size); const auto b = p.getBounds(); p.applyTransform (AffineTransform::translation (align == 1 ? x - b.getCentreX() : align == 2 ? x - b.getRight() : x - b.getX(), cy - b.getCentreY())); g.setColour (c); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f)); }
inline Image picture (const char* d, int n) { return ImageCache::getFromMemory (d, n); }
inline std::unique_ptr<Drawable> vector (const char* d, int n) { auto x = parseXML (String::fromUTF8 (d, n)); return x ? Drawable::createFromSVG (*x) : nullptr; }

inline float xOf (float u) { return XA + u * (XB - XA); } inline float uOf (float x) { return (x - XA) / (XB - XA); }
inline float yOf (float d) { return jlimit (84.0f, FY, 142 + (-14 - d) * 2.9f); }
inline String hzText (float u) { const double f = mower::hzOf (u); return f < 1000 ? String (roundToInt (f)) + " HZ" : String (f / 1000, 1) + " KHZ"; }
inline String percent (float v) { return String (roundToInt (v * 100)) + "%"; }
inline float ss (float a, float b, float x) { const float t = jlimit (0.0f, 1.0f, (x - a) / (b - a)); return t * t * (3 - 2 * t); }
// Wie traege das Bild ist: Kurve hoch, Kurve runter, Schnitt hoch, runter, Kuehe. Der Klang merkt nichts davon
struct Rate { const char* name; float up, down, cutUp, cutDown, cow; float stay, live, lost; const char* say; };
inline const Rate rates[] = { { "SLOW", .022f, .009f, .05f, .008f, .35f, 5, 6, 150, "PICTURE: SLOW AVERAGE, SHOWS WHERE IT KEEPS RINGING" }, { "MID", .08f, .03f, .09f, .03f, .65f, 3, 4, 70, "PICTURE: IN BETWEEN" }, { "FAST", .3f, .09f, .16f, .13f, 1, 1.5f, 2, 20, "PICTURE: EVERY MOVE AS IT HAPPENS" } };
struct KnobSpec { const char* name; float x, r, labelY, font; const char* say; const char* tip; };
inline const KnobSpec knobs[] = {
    { "AMOUNT", 124, 47, 717, 26, "HOW MUCH OF IT GOES AWAY", "How much of every resonance goes away. 0 leaves the sound untouched." },
    { "FOCUS",  260, 34, 714, 22, "LEFT: BROAD AND SOFT. RIGHT: NARROW AND EXACT", "Left: wide, gentle cuts. Right: narrow cuts that hit only the ringing tone." },
    { "SPEED",  372, 34, 714, 22, "HOW FAST IT REACTS AND LETS GO", "How fast it grabs and lets go again. Low is calm, high follows every hit." },
    { "MIX",    484, 34, 714, 22, "THE UNTOUCHED SOUND AGAINST THE TAMED ONE", "Left is the untouched sound, right is the tamed one." } };
inline const char* const qualityName[] = { "SKIM", "WHOLE", "CREAM" }; const char* const qualitySay[] = { "SKIM: ECO, SAVES CPU", "WHOLE: NORMAL SOUND", "CREAM: FINEST, NEEDS MORE CPU" };
inline const char* const qualityTip = "Quality. SKIM saves CPU, WHOLE is the normal sound, CREAM is the finest and needs the most CPU.";
inline const char* const lineTip = "The thin line: click it to add a point, up to three. Pull a point down and it eats more there, pull it up and it leaves that part alone. Hold a point to listen, double-click removes it.";
}

//==============================================================================
struct MowerEditor::Press : Component, SettableTooltipClient
{
    Press (const String& n, const String& tip, std::function<void()> d) : down (std::move (d)) { setTitle (n); setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent& e) override { if (down && ! e.mods.isPopupMenu()) down(); } std::function<void()> down;
};

struct MowerEditor::Knob : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Knob (MowerEditor& e, int k) : ed (e), spec (knobs[k]), param (*e.proc.apvts.getParameter (MP::knobId (k))) { setTitle (spec.name); setTooltip (spec.tip); setMouseCursor (MouseCursor::UpDownResizeCursor); }
    bool hitTest (int x, int y) override { return Point<int> (x, y).toFloat().getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec.r; }
    void paint (Graphics& g) override
    {
        const auto c = getLocalBounds().toFloat().getCentre(); const float r = spec.r, w = jmax (4.0f, r * 0.12f); Path p; p.addRoundedRectangle (-w / 2, -0.65f * r, w, 0.36f * r, w / 2); p.applyTransform (AffineTransform::rotation (degreesToRadians (-135 + 270 * param.getValue())).translated (c));
        if (arrowOn) { copycow::ArrowKeys::glowRing (g, c, r); copycow::ArrowKeys::glow (g, p, w); return; } for (int i = 6; i > 0; --i) { g.setColour (ac.withAlpha (0.055f)); g.strokePath (p, PathStrokeType ((float) i * 2.2f, PathStrokeType::curved, PathStrokeType::rounded)); } g.setColour (ac); g.fillPath (p);
    }
    void tell() { ed.say (String (spec.name) + " " + percent (param.getValue()) + "   " + (String (spec.name) == "AMOUNT" && ed.proc.flag ("ruffle") ? "HOW FAR THEY GET PULLED UP" : spec.say)); }
    void set (float v) { param.setValueNotifyingHost (jlimit (0.0f, 1.0f, v)); ed.changed(); tell(); repaint(); }
    void mouseDown (const MouseEvent& e) override { held = ! e.mods.isPopupMenu(); if (! held) return; start = param.getValue(); param.beginChangeGesture(); tell(); }
    void mouseDrag (const MouseEvent& e) override { if (held) set (start + ((float) -e.getDistanceFromDragStartY() + 0.5f * (float) e.getDistanceFromDragStartX()) / (e.mods.isShiftDown() ? 900.0f : 190.0f)); }
    void mouseUp (const MouseEvent&) override { if (held) param.endChangeGesture(); held = false; }
    void once (float v) { param.beginChangeGesture(); set (v); param.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { once (param.getDefaultValue()); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { once (param.getValue() + d.deltaY * 0.25f); }
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param, d, fine)); } RangedAudioParameter* arrowParameter() override { return &param; }
    void tick() { if (! approximatelyEqual (last, param.getValue())) { last = param.getValue(); repaint(); } }
    MowerEditor& ed; const KnobSpec& spec; RangedAudioParameter& param; float start = 0, last = -1; bool held = false;
};

//==============================================================================
// Menue am Punkt: drei Drehraeder, zuhoeren, weg damit. Blendet weich ein und aus
struct MowerEditor::Dial : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Dial (MowerEditor& e, Menu& m, int w) : ed (e), menu (m), what (w) { static const char* const tip[] = { "Where the point sits.", "How much it eats there. The middle is normal, left leaves it alone, right is up to three times as much. Double-click sets it back.", "How wide the point is. Right is narrower. Double-click sets it back." }; setTitle (name()); setTooltip (tip[w]); setMouseCursor (MouseCursor::UpDownResizeCursor); }
    const char* name() const { static const char* const n[] = { "FREQ", "EAT", "Q" }; return n[what]; }
    RangedAudioParameter& param() const; String shown() const;
    void paint (Graphics& g) override
    {
        const Point<float> c (28, 28); const float v = param().getValue(), from = what == 1 ? 0.5f : 0; auto rad = [] (float x) { return degreesToRadians (-135 + 270 * x); }; auto arc = [&] (float a, float b, float w, Colour q) { Path p; p.addCentredArc (c.x, c.y, 23, 23, 0, rad (jmin (a, b)), rad (jmax (a, b)), true); g.setColour (q); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
        arc (0, 1, 2, Colour (0xff2b426f)); if (std::abs (v - from) > 0.004f) arc (from, v, 2.4f, ac); const auto a = c.getPointOnCircumference (9, rad (v)), b = c.getPointOnCircumference (16, rad (v));
        if (arrowOn) { Path p; p.addLineSegment ({ a, b }, 2.6f); copycow::ArrowKeys::glow (g, p, 2.6f); } else { g.setColour (white); Path p; p.startNewSubPath (a); p.lineTo (b); g.strokePath (p, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded)); }
        text (g, shown(), 28, 65, white, 19, 1); text (g, name(), 28, 80, dim, 15, 1);
    }
    void set (float v); void mouseDown (const MouseEvent& e) override { held = ! e.mods.isPopupMenu() ? &param() : nullptr; if (held) { start = held->getValue(); held->beginChangeGesture(); } }
    void mouseDrag (const MouseEvent& e) override { if (held) set (start + (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()) * (what == 0 ? 0.0016f : 0.005f) * (e.mods.isShiftDown() ? 0.2f : 1.0f)); }
    void mouseUp (const MouseEvent&) override { if (held) held->endChangeGesture(); held = nullptr; }
    void once (float v) { auto& q = param(); q.beginChangeGesture(); set (v); q.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { if (what) once (param().getDefaultValue()); } void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { once (param().getValue() + d.deltaY * 0.2f); }
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param(), d, fine)); } RangedAudioParameter* arrowParameter() override { return &param(); }
    MowerEditor& ed; Menu& menu; int what; RangedAudioParameter* held = nullptr; float start = 0;
};
struct MowerEditor::Menu : Component
{
    Menu (MowerEditor& e, std::function<void()> hear, std::function<void()> gone) : listen ("Listen", "Listen to this place only. Click again for everything.", std::move (hear)), remove ("Remove point", "Remove this point.", std::move (gone))
    {
        for (int i = 0; i < 3; ++i) { dials.add (new Dial (e, *this, i)); addAndMakeVisible (dials.getLast()); dials.getLast()->setBounds (10 + i * 68, 8, 56, 84); } addAndMakeVisible (listen); addAndMakeVisible (remove); listen.setBounds (218, 10, 36, 38); remove.setBounds (218, 52, 36, 38); setSize (262, 100); setVisible (false); setMouseCursor (MouseCursor::NormalCursor);
    }
    void paint (Graphics& g) override
    {
        g.setColour (Colour (0xff0c1b3c).withAlpha (0.93f)); g.fillRoundedRectangle (getLocalBounds().toFloat(), 16); g.setColour (white.withAlpha (0.06f)); g.drawRoundedRectangle (getLocalBounds().toFloat().reduced (0.5f), 15.5f, 1);
        Path p; p.startNewSubPath (3, 14); p.lineTo (3, 11); p.addCentredArc (11, 11, 8, 8, 0, -pi / 2, pi / 2); p.lineTo (19, 14); p.addRoundedRectangle (3, 13, 3.2f, 6, 1.4f); p.addRoundedRectangle (15.8f, 13, 3.2f, 6, 1.4f); p.applyTransform (AffineTransform::translation (225, 18)); g.setColour (hearing ? ac : dim); g.strokePath (p, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded));
        g.setColour (dim); Path x; x.startNewSubPath (231, 66); x.lineTo (241, 76); x.startNewSubPath (241, 66); x.lineTo (231, 76); g.strokePath (x, PathStrokeType (1.7f, PathStrokeType::curved, PathStrokeType::rounded));
    }
    int point = 0; bool hearing = false; float fade = 0; OwnedArray<Dial> dials; Press listen, remove;
};
inline RangedAudioParameter& MowerEditor::Dial::param() const { static const char* const n[] = { "Freq", "Eat", "Q" }; return *ed.proc.apvts.getParameter (MP::pointId (menu.point, n[what])); }
inline String MowerEditor::Dial::shown() const
{
    const float v = ed.proc.value (MP::pointId (menu.point, what == 0 ? "Freq" : what == 1 ? "Eat" : "Q")); if (what == 0) { const double f = mower::hzOf (v); return f < 1000 ? String (roundToInt (f)) : String (f / 1000, 1) + "K"; } if (what == 1) { const float m = mower::times (v); return m < 0.03f ? String ("NONE") : "X" + String (m, 1); } return String (MP::qOf (MP::widthOf (v)), 1);
}
inline void MowerEditor::Dial::set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == 1 && held && std::abs (v - 0.5f) < 0.012f) v = 0.5f; param().setValueNotifyingHost (v); ed.changed(); repaint(); }

//==============================================================================
// Alle Presets auf einen Blick, je Spalte eine Gruppe
struct MowerEditor::List : Component, TooltipClient
{
    explicit List (MowerEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("Presets"); }
    static constexpr float x0 = 20, colW = 141, y0 = 84, rowH = 35;
    int at (Point<float> p) const { const int c = (int) std::floor ((p.x - x0) / colW), r = (int) std::floor ((p.y - y0) / rowH); return c < 0 || c >= MP::kBanks || r < 0 || r >= MP::kPerBank ? -1 : c * MP::kPerBank + r; }
    void paint (Graphics& g) override
    {
        g.fillAll (sky); text (g, "CLOSE", SW - 20, 30, ac, 22, 2); text (g, "PRESETS", x0 + 6, 30, pale, 22);
        for (int b = 0; b < MP::kBanks; ++b) { const float x = x0 + (float) b * colW; text (g, MP::bankName (b), x + 6, 70, dim, 18); for (int k = 0; k < MP::kPerBank; ++k) { const int i = b * MP::kPerBank + k; const float y = y0 + (float) k * rowH; const bool on = i == ed.proc.presetIndex; if (on || i == over) { g.setColour (on ? ac : Colour (0xff16274a)); g.fillRoundedRectangle (x, y + 2, colW - 6, rowH - 5, 4); } text (g, MP::preset (i).name, x + 6, y + 22, on ? dark : milk, 19); } }
    }
    String getTooltip() override { return {}; }
    void mouseMove (const MouseEvent& e) override { const int i = at (e.position); if (i != over) { over = i; repaint(); } } void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override { if (e.position.y < 44) { ed.showList (false); return; } if (const int i = at (e.position); i >= 0) { ed.proc.loadPreset (i); ed.showList (false); } }
    MowerEditor& ed; int over = -1;
};

//==============================================================================
struct MowerEditor::Stage : Component, TooltipClient
{
    using P = Point<float>; using Curve = std::array<float, N1>; using Bands = std::array<float, B>;
    struct Cow { int q = 0; float x = 0, y = 0, cut = 0, show = 0, up = 0, lost = 0, ph = 0; double born = 0, seen = 0; bool gone = false, placed = false; };
    struct Key { String name, label, tip; Rectangle<float> r; std::function<void()> go; };

    explicit Stage (MowerEditor& e) : ed (e), proc (e.proc), menu (e, [this] { hear (menu.point, proc.solo != menu.point); }, [this] { kill (menu.point); })
    {
        setOpaque (true); setTitle ("Spectrum"); for (int i = 0; i < N1; ++i) xs[(size_t) i] = XA + (XB - XA) * (float) i / (N1 - 1); level.fill (-90); addChildComponent (menu); layoutKeys(); last = Time::getMillisecondCounterHiRes();
    }
    void layoutKeys()
    {
        keys.clear(); keys.push_back ({ "COW", "COW", "One cow per resonance pops up behind it and eats it. Off shows just the curves. The sound stays the same.", { 16, 8, 44, 28 }, [this] { ed.setCows (proc.cows == 0); } });
        float x = 72; for (int i = 0; i < 3; ++i) { const float w = widthOf (pixel (20), rates[i].name) + 14; keys.push_back ({ rates[i].name, rates[i].name, "How fast the picture moves. The sound stays the same.", { x, 8, w, 28 }, [this, i] { proc.rate = i; ed.hostChanged(); say (rates[i].say); } }); x += w + 1; } legend = x + 10;
        keys.push_back ({ "UNDO", "", "Undo: takes back the last change you made, a preset too.", { 480, 8, 30, 28 }, [this] { const auto w = proc.history.undo(); say (w.isEmpty() ? String ("NOTHING TO UNDO") : "UNDO   " + w); } });
        keys.push_back ({ "REDO", "", "Redo: brings back what you just took back.", { 512, 8, 30, 28 }, [this] { const auto w = proc.history.redo(); say (w.isEmpty() ? String ("NOTHING TO REDO") : "REDO   " + w); } });
        keys.push_back ({ "LIVE", "LIVE", "No delay at all, for playing and recording. It grabs a touch later than usual. Off: 1024 samples of delay, which your DAW lines up by itself.", { 806, 394, 52, 24 }, [this] { ed.setLive (! proc.live); } });
    }
    void say (const String& t) { hint = t; hintUntil = time + 3.5; awake = 1; }

    //==========================================================================
    void tick()
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - last) / 1000); last = ms; advance (dt); if (awake > 0 || moving) repaint(); awake = jmax (0.0f, awake - dt);
    }
    void advance (float dt)
    {
        time += dt; const float f = dt * 60; const auto& R = rates[proc.rate]; auto a = [f] (float q) { return 1 - std::pow (1 - q, f); }; const float ru = a (R.up), rd = a (R.down), gu = a (R.cutUp), gd = a (R.cutDown); s = proc.settings(); const float act = s.bypass ? 0 : s.mix;
        const int h = proc.engine.hops.load (std::memory_order_acquire); if (h != hops) { hops = h; idle = 0; } else idle += dt; const bool running = idle < 0.3f; float most = 0, stir = 0;
        for (size_t i = 0; i < B; ++i)
        {
            const float l = running ? proc.engine.levNow[i].load (std::memory_order_relaxed) : -90, g = running ? proc.engine.gainNowDb[i].load (std::memory_order_relaxed) : 0; level[i] += (l - level[i]) * (l > level[i] ? ru : rd); cut[i] += (g - cut[i]) * (std::abs (g) > std::abs (cut[i]) ? gu : gd); most = jmax (most, std::abs (cut[i])); stir = jmax (stir, level[i]);
        }
        deepest = most * act; const float fall = std::pow (0.92f, f), pk[] = { proc.engine.peakIn.exchange (0), proc.engine.peakOut.exchange (0) }; for (int k = 0; k < 2; ++k) meter[k] = jmax (running ? pk[k] : 0.0f, meter[k] * fall);
        Curve l, g; for (size_t i = 0; i < N1; ++i) { const float p = jlimit (0.0f, B - 1.001f, (float) i / (N1 - 1) * (B - 1)); const int k = (int) p; const float t = p - (float) k; auto mix = [&] (const Bands& b) { return b[(size_t) k] + (b[(size_t) k + 1] - b[(size_t) k]) * t; }; l[i] = mix (level) + ((float) i / N1 - 0.5f) * 26; g[i] = mix (cut) * act; }
        lev = soft (l, 1); dif = soft (g, 1); for (size_t i = 0; i < N1; ++i) { yi[i] = yOf (lev[i]); yo[i] = yOf (lev[i] + dif[i]); }
        herd (dt);
        // Menue am Punkt. Verschwindet, sobald die Maus weg ist, bleibt aber beim Drehen und beim Zuhoeren stehen
        if (sel >= 0 && ! s.pts[(size_t) sel].on) sel = -1; if (grab == Grab::Point && ! listening && ! movedFar && time - pressed > 0.38) { listening = true; proc.solo = held; pointHint (held); } bool turning = false; for (auto* d : menu.dials) turning |= d->held != nullptr;
        if (sel >= 0 && grab == Grab::None && ! turning && ! menu.isMouseOver (true) && hover != sel && proc.solo < 0) { if ((away += dt) > 0.26f) sel = -1; } else away = 0;
        const bool show = sel >= 0 && grab == Grab::None; if (show) { menu.point = sel; if (! turning) { const auto c = pointAt (sel); const bool up = c.y > 150; menu.setTopLeftPosition (roundToInt (jlimit (8.0f, SW - 270.0f, c.x - 131)), roundToInt (up ? c.y - 118 : c.y + 18)); } }
        menu.hearing = proc.solo == menu.point; const float was = menu.fade; menu.fade = jlimit (0.0f, 1.0f, menu.fade + (show ? dt : -dt) / 0.3f); if (! approximatelyEqual (was, menu.fade)) { const float e = ss (0, 1, menu.fade); menu.setVisible (menu.fade > 0); menu.setAlpha (e); menu.setInterceptsMouseClicks (show, show); } if (menu.isVisible()) menu.repaint();
        moving = stir > -85 || most > 0.02f || ! cows.empty() || menu.fade > 0 || jmax (meter[0], meter[1]) > 1.0e-4f || time < hintUntil + 0.1;
        const int64 now = hashNow(); if (now != seen) { seen = now; awake = 0.1f; }
    }
    int64 hashNow() const { String h; for (auto* p : proc.getParameters()) h << p->getValue() << ","; h << proc.cows << proc.rate << proc.quality.load() << (int) proc.live.load() << proc.presetName << (int) proc.history.canUndo() << (int) proc.history.canRedo() << hover << (int) hoverLine << overKey; return h.hashCode64(); }
    static Curve soft (const Curve& a, int w) { Curve q = a; for (int k = 0; k < 3; ++k) { Curve o; for (int i = 0; i < N1; ++i) { float m = 0; for (int j = -w; j <= w; ++j) m += q[(size_t) jlimit (0, N1 - 1, i + j)]; o[(size_t) i] = m / (float) (2 * w + 1); } q = o; } return q; }

    // Eine Kuh je Resonanz: taucht hinter der Spitze auf, bleibt und kaut
    void herd (float dt)
    {
        const auto& R = rates[proc.rate]; const float k = jmin (dt, 0.05f) * 60; const bool on = ! s.ruffle && ! s.bypass; auto eat = [this] (int i) { return -dif[(size_t) jlimit (0, N1 - 1, i)]; };
        auto snap = [this] (int i) { int q = i; for (int j = -7; j <= 7; ++j) { const int n = jlimit (0, N1 - 1, i + j); if (lev[(size_t) n] > lev[(size_t) q]) q = n; } return std::abs (q - i) < 7 ? q : i; };
        if (time > nextLook)
        {
            nextLook = time + 0.2; const float m = proc.rate == 0 ? 0.16f : proc.rate == 1 ? 0.25f : 0.4f; for (int i = 0; i < N1; ++i) smooth[(size_t) i] += (eat (i) - smooth[(size_t) i]) * m; std::vector<std::pair<float, int>> peaks, best; auto at = [this] (int i) { return smooth[(size_t) i]; };
            if (on) for (int i = 3; i < N1 - 3; ++i) if (at (i) > 1.2f && at (i) >= at (i - 1) && at (i) > at (i + 1) && at (i) >= at (i - 3) && at (i) >= at (i + 3)) peaks.push_back ({ at (i), i }); std::sort (peaks.begin(), peaks.end(), [] (auto& x, auto& y) { return x.first > y.first; });
            for (auto& [v, i] : peaks) { const int q = snap (i); bool free = best.size() < 4; for (auto& o : best) free &= std::abs (o.second - q) > 30; if (free) best.push_back ({ v, q }); }
            std::vector<Cow*> free; for (auto& c : cows) if (! c.gone) free.push_back (&c); std::vector<Cow> born;
            for (auto& [v, i] : best) { Cow* c = nullptr; int d = 20; for (auto* o : free) if (std::abs (o->q - i) < d) { d = std::abs (o->q - i); c = o; } if (c) { free.erase (std::find (free.begin(), free.end(), c)); c->q = i; c->cut = v; c->seen = time; continue; } bool room = true; for (auto& o : cows) room &= std::abs (o.x - xs[(size_t) i]) >= 98; if (room) { Cow n; n.born = n.seen = time; n.q = i; n.x = xs[(size_t) i]; n.cut = n.show = v; n.ph = (float) i * 1.7f; born.push_back (n); } }
            for (auto* c : free) if (! on || (time - c->seen > R.stay && time - c->born > R.live)) c->gone = true; cows.insert (cows.end(), born.begin(), born.end());
            for (auto& c : cows) if (! c.gone) { c.q = snap (c.q); for (auto& o : cows) if (&o != &c && ! o.gone && std::abs (xs[(size_t) o.q] - xs[(size_t) c.q]) < 84 && (o.cut < c.cut || (approximatelyEqual (o.cut, c.cut) && o.q > c.q))) o.gone = true; }
        }
        cows.erase (std::remove_if (cows.begin(), cows.end(), [] (const Cow& c) { return c.gone && c.up <= 0; }), cows.end());
        for (auto& c : cows) { float m = 0; for (int j = -4; j <= 4; ++j) m = jmax (m, eat (c.q + j)); c.lost = m < jmax (0.6f, c.cut * 0.5f) ? c.lost + k : 0; if (c.lost > R.lost && time - c.born > R.live) c.gone = true; c.up = jlimit (0.0f, 1.0f, c.up + (c.gone ? -0.022f : 0.016f) * k * (proc.rate == 2 ? 2 : 1)); const float x = xs[(size_t) c.q], y = yi[(size_t) c.q]; if (! c.placed) { c.y = y; c.placed = true; } c.x += (x - c.x) * jmin (1.0f, 0.11f * R.cow * k); c.y += (y - c.y) * jmin (1.0f, 0.13f * R.cow * k); c.show += (c.cut - c.show) * jmin (1.0f, 0.05f * R.cow * k); }
    }

    //==========================================================================
    template <class F> void trace (Path& p, F f, bool first) const { for (int i = 0; i < N1; ++i) if (i == 0 && first) p.startNewSubPath (xs[0], f (0)); else p.lineTo (xs[(size_t) i], f (i)); }
    void stroke (Graphics& g, const Path& p, float w, Colour c) const { g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    void paint (Graphics& g) override
    {
        g.fillAll (sky); g.setColour (Colour (0xff13213f)); for (double f : { 50., 100., 200., 500., 1000., 2000., 5000., 10000. }) g.fillRect (xOf ((float) mower::posOf (f)) - 0.5f, 44.0f, 1.0f, LY + LH - 44); for (int q = 0; q < 5; ++q) g.fillRect (XA, 141.5f + (float) q * 34.8f, XB - XA, 1.0f);
        for (int q = 0; q < 5; ++q) text (g, q ? "-" + String (q * 12) : String ("0"), XA - 7, 147 + (float) q * 34.8f, Colour (0xff7f91b3), 16, 2);
        aurora (g); if (proc.cows != 0) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (XA, 40, XB - XA, 278).toNearestInt()); for (auto& c : cows) paintCow (g, c); }
        // Grau kam herein, weiss geht hinaus, das Blaugruene dazwischen ist weg
        { Path p; trace (p, [this] (int i) { return yo[(size_t) i]; }, true); p.lineTo (XB, FY); p.lineTo (XA, FY); p.closeSubPath(); g.setGradientFill (ColourGradient (Colour (0xff1d3767), 0, 110, Colour (0xff0a1630), 0, FY, false)); g.fillPath (p); }
        { Path p; trace (p, [this] (int i) { return jmin (yi[(size_t) i], yo[(size_t) i]); }, true); for (int i = N1 - 1; i >= 0; --i) p.lineTo (xs[(size_t) i], jmax (yi[(size_t) i], yo[(size_t) i])); p.closeSubPath(); g.setColour (ac.withAlpha (0.8f)); g.fillPath (p); }
        { Path p; trace (p, [this] (int i) { return yi[(size_t) i]; }, true); stroke (g, p, 1.2f, dim); } { Path p; trace (p, [this] (int i) { return yo[(size_t) i]; }, true); stroke (g, p, 2.2f, white); }
        for (auto& c : cows) paintTag (g, c);
        if (s.hard && ! s.ruffle)
        {
            const float y = yOf (s.line); Path p; p.startNewSubPath (XA, y); p.lineTo (XB, y); Path d; const float dash[] = { 3, 6 }; PathStrokeType (1.5f, PathStrokeType::curved, PathStrokeType::rounded).createDashedStroke (d, p, dash, 2); g.setColour (ac); g.fillPath (d); g.fillRoundedRectangle (XB - 62, y - 12, 50, 24, 5);
            text (g, String (roundToInt (s.line + 14)), XB - 43, y + 6, dark, 18, 1); g.setColour (dark); for (float o : { -4.0f, 0.0f, 4.0f }) g.fillRect (XB - 25, y + o - 0.7f, 7.0f, 1.4f);
        }
        {   // die Linie mit den Punkten
            bool on = false; for (auto& q : s.pts) on |= q.on; auto ty = [this] (int i) { return TY + mower::taste (s.pts, (float) i / (N1 - 1)) * TH; }; if (on) { Path p; p.startNewSubPath (XA, TY); trace (p, ty, false); p.lineTo (XB, TY); p.closeSubPath(); g.setColour (white.withAlpha (0.07f)); g.fillPath (p); }
            Path p; trace (p, ty, true); stroke (g, p, 1.3f, white.withAlpha (on || hoverLine ? 0.75f : 0.28f));
            for (int i = 0; i < kPoints; ++i) if (s.pts[(size_t) i].on) { const auto c = pointAt (i); const bool hot = held == i || sel == i; if (proc.solo == i) { const float hw = s.pts[(size_t) i].w * 1.18f * (XB - XA) * 0.5f, l = jmax (XA, c.x - hw); g.setColour (white.withAlpha (0.1f)); g.fillRect (l, 44.0f, jmin (XB, c.x + hw) - l, FY - 44); } const float r = hot ? 10.0f : 8.0f; const Rectangle<float> b (c.x - r, c.y - r, 2 * r, 2 * r); g.setColour (hot ? white : cow); g.fillEllipse (b); g.setColour (white); g.drawEllipse (b, 2); }
        }
        {   // wie viel, Band fuer Band
            g.setColour (Colour (0xff0b1731)); g.fillRect (XA, LY, XB - XA, LH); const float z = s.ruffle ? LY + LH / 2 : LY, r = s.ruffle ? LH / 2 : LH; auto cv = [&] (int i) { const float v = dif[(size_t) i]; return z - r * (v < 0 ? -1.0f : 1.0f) * jmin (1.0f, std::pow (std::abs (v) / 20, 0.7f)); };
            Path p; p.startNewSubPath (XA, z); trace (p, cv, false); p.lineTo (XB, z); p.closeSubPath(); g.setColour (ac.withAlpha (0.35f)); g.fillPath (p); Path q; trace (q, cv, true); stroke (g, q, 1.6f, ac); text (g, "CUT", XA - 7, LY + 14, Colour (0xff7f91b3), 16, 2);
        }
        const float lo = xOf (s.lo), hi = xOf (s.hi); g.setColour (Colour (0xbd040916)); g.fillRect (XA - 2, 40.0f, lo - XA + 2, LY + LH - 40); g.fillRect (hi, 40.0f, XB - hi + 2, LY + LH - 40);
        for (float x : { lo, hi }) { g.setColour (milk); g.fillRect (x - 0.75f, 46.0f, 1.5f, LY + LH - 46); Path p; p.addTriangle (x - 7, 40, x + 7, 40, x, 51); g.fillPath (p); }
        const std::pair<double, const char*> marks[] = { { 50, "50" }, { 100, "100" }, { 200, "200" }, { 500, "500" }, { 1000, "1K" }, { 2000, "2K" }, { 5000, "5K" }, { 10000, "10K" } }; for (auto& [f, t] : marks) text (g, t, xOf ((float) mower::posOf (f)), 387, pale, 18, 1);
        const float same = Decibels::gainToDecibels (proc.engine.sameNow.load()); text (g, time < hintUntil ? hint : s.bypass ? "BYPASS. THE ORIGINAL, MATCHED " + String (same > 0 ? "+" : "") + String (same, 1) + " DB" : s.delta ? String ("DELTA. YOU HEAR ONLY THE BLUE-GREEN PART") : s.ruffle ? String ("RUFFLE. RESONANCES GET PULLED UP") : anyPoint() ? String() : String ("PULL THE THIN LINE: DOWN EATS MORE, UP LEAVES IT ALONE"), 440, 411, Colour (0xffc3c8cc), 19, 1);
        paintHeader (g);
    }
    void paintHeader (Graphics& g)
    {
        for (auto& k : keys)
        {
            const bool over = overKey == k.name; const auto r = k.r;
            if (k.name == "COW") { const bool on = proc.cows != 0; g.setColour (on ? ac : edge); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1); text (g, "COW", r.getCentreX(), 28, on ? ac : Colour (0xffb4c2da), 20, 1); }
            else if (k.name == "UNDO" || k.name == "REDO") { const bool back = k.name == "UNDO", can = back ? proc.history.canUndo() : proc.history.canRedo(); Path p; p.addCentredArc (0, 1, 6.5f, 6.5f, 0, -pi / 2, pi * 0.72f, true); Path tip; tip.startNewSubPath (-10, -2.5f); tip.lineTo (-6.5f, 1.8f); tip.lineTo (-2.6f, -2.2f); p.addPath (tip); p.applyTransform (AffineTransform::scale (back ? 1.0f : -1.0f, 1).translated (r.getCentreX(), r.getCentreY())); stroke (g, p, 1.8f, can ? (over ? white : milk) : Colour (0xff3a4d78)); }
            else if (k.name == "LIVE") { const bool on = proc.live; if (on) { g.setColour (ac); g.fillRoundedRectangle (r, 4); } else { g.setColour (edge); g.drawRoundedRectangle (r.reduced (0.5f), 4, 1); } text (g, "LIVE", r.getCentreX(), r.getY() + 18, on ? dark : Colour (0xffb4c2da), 19, 1); }
            else { const bool on = k.name == rates[proc.rate].name; if (on) { g.setColour (Colour (0xff1d3767)); g.fillRoundedRectangle (r, 3); } text (g, k.label, r.getCentreX(), 28, on ? white : dim, 20, 1); }
        }
        float x = legend; for (auto& [t, c] : { std::pair<const char*, Colour> { "IN", dim }, { "CUT", ac }, { "OUT", white } }) { text (g, t, x, 28, c, 20); x += widthOf (pixel (20), t) + 7; } x += 12; const String a = hzText (s.lo); text (g, a, x, 28, milk, 20); x += widthOf (pixel (20), a + " "); text (g, "TO", x, 28, pale, 20); text (g, hzText (s.hi), x + widthOf (pixel (20), "TO "), 28, milk, 20);
        for (int j = 0; j < 2; ++j) { const int n = roundToInt (jlimit (0.0f, 1.0f, (20 * std::log10 (meter[j] + 1.0e-4f) + 42) / 42) * 24); const float y = 11 + (float) j * 13; text (g, j ? "OUT" : "IN", 566, y + 9, pale, 16); for (int q = 0; q < 24; ++q) { g.setColour (q < n ? (q > 21 ? Colour (0xffff4b3a) : j ? ac : Colour (0xffd6dbdf)) : Colour (0xff1a2a4d)); g.fillRect (600 + (float) q * 6.5f, y, 4.5f, 8.0f); } }
        text (g, (deepest < 0.5f ? String() : s.ruffle ? String (CharPointer_UTF8 ("\xc2\xb1")) : String ("-")) + String (roundToInt (deepest)) + " DB", 858, 29, ac, 24, 2);
    }
    // Weicher Schleier am Himmel ueber jeder Resonanz. Klein gerechnet und gross gezeichnet, das spart
    void aurora (Graphics& g)
    {
        constexpr int w = N1 / 2, h = 68; if (! veil.isValid()) veil = Image (Image::ARGB, w, h, true, SoftwareImageType()); Curve a; bool any = false; for (size_t i = 0; i < N1; ++i) { a[i] = jmin (1.0f, std::pow (std::abs (dif[i]) / 5, 0.8f)); any |= a[i] > 0.03f; } if (! any) return; a = soft (a, 4); const float t = (float) time; veil.clear (veil.getBounds());
        {
            Image::BitmapData d (veil, Image::BitmapData::readWrite);
            for (int x = 0; x < w; ++x)
            {
                const auto i = (size_t) x * 2; const float k = a[i], q = (float) i; if (k < 0.01f) continue; const float sw = 0.82f + 0.18f * std::sin (q * 0.19f + t * 0.5f) * std::sin (q * 0.07f - t * 0.31f), top = 44 + 60 * (1 - k) + 7 * std::sin (q * 0.11f + t * 0.4f), bottom = yi[i];
                for (int y = 0; y < h; ++y) { const float p = (44 + (float) y * (FY - 44) / (h - 1) - top) / jmax (1.0f, bottom - top); if (p <= 0 || p > 1) continue; const float v = p < 0.6f ? p / 0.6f * 0.24f : 0.24f + (p - 0.6f) / 0.4f * 0.3f; *reinterpret_cast<PixelARGB*> (d.getPixelPointer (x, y)) = ac.withAlpha (jlimit (0.0f, 1.0f, v * k * sw)).getPixelARGB(); }
            }
        }
        RectangleList<int> area; for (int x = 0; x < w; ++x) if (a[(size_t) x * 2] >= 0.01f) area.add ((int) (XA + (float) x * (XB - XA) / w) - 4, 44, 15, jmax (1, (int) yi[(size_t) x * 2] - 38)); Graphics::ScopedSaveState save (g); g.reduceClipRegion (area);   // nur wo etwas leuchtet
        g.setImageResamplingQuality (Graphics::mediumResamplingQuality); g.setOpacity (1); g.drawImage (veil, Rectangle<float> (XA, 44, XB - XA, FY - 44));
    }
    void paintTag (Graphics& g, const Cow& c) const
    {
        const float e = ss (0.5f, 1, c.up) * (c.gone ? 0.5f : 1.0f); if (e <= 0.01f) return; const double f = mower::hzOf (uOf (c.x)); text (g, "-" + (c.show < 9.95f ? String (c.show, 1) : String (roundToInt (c.show))) + " DB", c.x, 74, ac.withAlpha (e), 18, 1); text (g, f < 1000 ? String (roundToInt (f / 10) * 10) + " HZ" : String (f / 1000, 1) + " KHZ", c.x, 60, Colour (0xffc4d0e6).withAlpha (e), 16, 1);
    }
    void paintCow (Graphics& g, const Cow& c) const
    {
        const float e = ss (0, 1, c.up), ch = c.up >= 1 && ! c.gone ? std::sin ((float) time * (1.6f + s.speed * 1.6f) + c.ph) : 0; const auto at = AffineTransform::scale (1.6f).translated (c.x, c.y - 19 + (1 - e) * 100); const Colour line (0xffeef4f5);
        auto draw = [&] (Path p, bool fill, float w = 1.25f) { p.applyTransform (at); if (fill) { g.setColour (cow); g.fillPath (p); } g.setColour (line); g.strokePath (p, PathStrokeType (w * 1.6f, PathStrokeType::curved, PathStrokeType::rounded)); }; auto solid = [&] (Path p) { p.applyTransform (at); g.setColour (line); g.fillPath (p); };
        { Path p; p.startNewSubPath (-23, 300); p.lineTo (-23, 6); p.quadraticTo (-23, -9, -9, -9); p.lineTo (9, -9); p.quadraticTo (23, -9, 23, 6); p.lineTo (23, 300); draw (p, true); }
        for (float d : { 1.0f, -1.0f }) { Path h; h.startNewSubPath (d * 6, -22); h.quadraticTo (d * 13, -23, d * 12, -32); draw (h, false); Path o; o.startNewSubPath (d * 11, -17); o.lineTo (d * 24, -20); o.quadraticTo (d * 24, -11, d * 11, -11); o.closeSubPath(); draw (o, true); }
        { Path p; p.startNewSubPath (-11, -22); p.lineTo (11, -22); p.lineTo (9, 1); p.lineTo (-9, 1); p.closeSubPath(); draw (p, true); }
        { const float m = std::sin (c.ph * 7) > 0 ? 1.0f : -1.0f; Path p; for (float a : { 2.0f, 5.0f, 8.0f }) { p.startNewSubPath (m * a, -22); p.lineTo (m * (a - (a - 1) * 0.12f), -14); } draw (p, false, 0.9f); }
        for (float d : { 1.0f, -1.0f }) { Path p; p.startNewSubPath (d * 3, -11); p.lineTo (d * 7.5f, -11); draw (p, false); Path q; q.addPieSegment (d * 5.2f - 1.7f, -12.7f, 3.4f, 3.4f, pi / 2, pi * 1.5f, 0); solid (q); }
        { Path p; p.addRoundedRectangle (-12 + ch * 1.5f, -1, 24, 13 + std::abs (ch) * 0.8f, 6); draw (p, true); for (float d : { 1.0f, -1.0f }) { Path q; q.addEllipse (d * 4.5f + ch * 1.5f - 1.1f, 3.4f, 2.2f, 2.2f); solid (q); } }
    }

    //==========================================================================
    bool anyPoint() const { for (auto& q : s.pts) if (q.on) return true; return false; }
    P pointAt (int i) const { const auto& q = s.pts[(size_t) i]; return { xOf (q.u), TY + mower::taste (s.pts, q.u) * TH }; }
    int pointNear (P p, float r) const { int best = -1; for (int i = 0; i < kPoints; ++i) if (s.pts[(size_t) i].on) if (const float d = p.getDistanceFrom (pointAt (i)); d < r) { r = d; best = i; } return best; }
    float edgeNear (P p) const { return jmin (std::abs (p.x - xOf (s.lo)), std::abs (p.x - xOf (s.hi))); }
    bool onLine (P p, float r) const { return p.x > XA - 4 && p.x < XB + 4 && std::abs (p.y - TY - mower::taste (s.pts, jlimit (0.0f, 1.0f, uOf (p.x))) * TH) < r; }
    bool onThreshold (P p) const { return s.hard && ! s.ruffle && std::abs (p.y - yOf (s.line)) < (p.x > XB - 66 ? 14 : 9) && edgeNear (p) > (p.x > XB - 66 ? 5 : 18); }
    const Key* keyAt (P p) const { for (auto& k : keys) if (k.r.expanded (1, 3).contains (p)) return &k; return nullptr; }
    void hear (int i, bool on) { proc.solo = on ? i : -1; if (on) pointHint (i); else say ("BACK TO EVERYTHING"); }
    void kill (int i) { proc.solo = -1; proc.setParam (MP::pointId (i, "On"), 0); ed.changed(); sel = held = hover = -1; grab = Grab::None; s = proc.settings(); say ("POINT GONE"); }
    void pointHint (int i)
    {
        const auto& q = s.pts[(size_t) i]; const float m = mower::times (q.g); say (hzText (q.u) + (proc.solo == i ? String ("   YOU HEAR ONLY THIS PLACE") : m > 1.02f ? "   EATS " + String (m, 1) + " TIMES AS MUCH" : m < 0.03f ? String ("   LEFT ALONE") : m < 0.98f ? "   EATS ONLY " + String (roundToInt (m * 100)) + "%" : String ("   AS USUAL. DOWN: MORE, UP: LESS, HOLD: LISTEN")));
    }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); if (grab != Grab::None) return {}; if (auto* k = keyAt (p)) return k->tip; if (p.y < 38) return p.x > 560 && p.x < 762 ? String ("How loud it comes in and goes out.") : p.x > 762 ? String ("The deepest cut right now.") : p.x > legend + 90 && p.x < 475 ? String ("It only works between these two edges. Drag the arrows in the picture.") : String();
        if (pointNear (p, 24) >= 0) return {}; if (onThreshold (p)) return "What rises above this line gets pressed. Drag it, double-click fits it to the sound."; if (edgeNear (p) < 10 && p.y < LY + LH) return "Drag: it only works between the two edges."; if (onLine (p, 10)) return lineTip; if (p.y > LY && p.y < LY + LH) return "How much is taken away, from low to high."; return {};
    }
    void mouseMove (const MouseEvent& e) override
    {
        const auto p = e.position; const auto* k = keyAt (p); overKey = k ? k->name : String(); hover = k ? -1 : pointNear (p, 22); if (hover >= 0) { if (proc.solo >= 0 && proc.solo != hover) proc.solo = -1; sel = hover; away = 0; } const bool line = onThreshold (p), side = p.y > 34 && p.y < LY + LH && edgeNear (p) < 10; hoverLine = ! k && ! line && ! side && onLine (p, 14);
        setMouseCursor (k ? MouseCursor::PointingHandCursor : hover >= 0 ? MouseCursor::DraggingHandCursor : line ? MouseCursor::UpDownResizeCursor : side ? MouseCursor::LeftRightResizeCursor : hoverLine ? MouseCursor::CrosshairCursor : MouseCursor::NormalCursor);
    }
    void mouseExit (const MouseEvent&) override { hover = -1; hoverLine = false; overKey = {}; }
    RangedAudioParameter& par (const String& id) const { return *proc.apvts.getParameter (id); }
    void put (const String& id, float v) { auto& q = par (id); q.setValueNotifyingHost (q.convertTo0to1 (v)); ed.changed(); s = proc.settings(); }
    void mouseDown (const MouseEvent& e) override
    {
        if (e.mods.isPopupMenu()) return; s = proc.settings(); const auto p = e.position; if (auto* k = keyAt (p)) { k->go(); return; } if (p.y < 36) return; const bool twice = e.getNumberOfClicks() > 1 && e.getNumberOfClicks() % 2 == 0;
        int i = pointNear (p, 24);
        if (i < 0 && onThreshold (p)) { if (twice) { ed.changed(); say (proc.fitLine() ? "LINE SET TO FIT THE SOUND" : "PLAY SOMETHING FIRST, THEN IT CAN FIT THE LINE"); return; } grab = Grab::Line; from = p; g0 = s.line; par ("line").beginChangeGesture(); return; }
        if (i >= 0 && twice) { kill (i); return; }
        if (i < 0) { proc.solo = -1; sel = -1; if (edgeNear (p) > 14 && onLine (p, 16)) { for (int k = 0; k < kPoints && i < 0; ++k) if (! s.pts[(size_t) k].on) i = k; if (i < 0) { say ("THREE POINTS ARE ENOUGH. DOUBLE-CLICK ONE TO REMOVE IT"); return; } proc.setParam (MP::pointId (i, "Freq"), jlimit (0.0f, 1.0f, uOf (p.x))); proc.setParam (MP::pointId (i, "Eat"), 0); proc.setParam (MP::pointId (i, "Q"), 0.406f); proc.setParam (MP::pointId (i, "On"), 1); ed.changed(); s = proc.settings(); } }
        if (i >= 0) { grab = Grab::Point; held = i; from = p; g0 = s.pts[(size_t) i].g; u0 = s.pts[(size_t) i].u; movedFar = listening = false; pressed = time; sel = -1; par (MP::pointId (i, "Freq")).beginChangeGesture(); par (MP::pointId (i, "Eat")).beginChangeGesture(); pointHint (i); return; }
        if (edgeNear (p) > 20 || p.y > LY + LH) return; grab = Grab::Edge; low = std::abs (p.x - xOf (s.lo)) < std::abs (p.x - xOf (s.hi)); if (std::abs (s.hi - s.lo) < 0.001f) low = p.x < xOf (s.lo); par (low ? "low" : "high").beginChangeGesture(); mouseDrag (e);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        const auto p = e.position;
        if (grab == Grab::Line) { put ("line", jlimit (-62.0f, 0.0f, g0 - (p.y - from.y) / 2.9f * (e.mods.isShiftDown() ? 0.2f : 1.0f))); say ("LINE " + String (roundToInt (s.line + 14)) + " DB   WHAT RISES ABOVE GETS PRESSED. DOUBLE-CLICK: FIT TO SOUND"); }
        else if (grab == Grab::Edge) { const float u = uOf (p.x); put (low ? "low" : "high", low ? jlimit (0.0f, jmax (0.0f, s.hi - 0.08f), u) : jlimit (jmin (1.0f, s.lo + 0.08f), 1.0f, u)); say ((low ? "LOW " : "HIGH ") + hzText (low ? s.lo : s.hi) + "   IT ONLY WORKS BETWEEN THE TWO EDGES"); }
        else if (grab == Grab::Point) { movedFar |= p.getDistanceFrom (from) > 4.5f; if (! movedFar) return; const float fine = e.mods.isShiftDown() ? 0.2f : 1.0f; put (MP::pointId (held, "Freq"), jlimit (0.0f, 1.0f, u0 + (p.x - from.x) / (XB - XA) * fine)); if (! listening) { const float g = jlimit (-1.0f, 1.0f, g0 + (p.y - from.y) / TH * fine); put (MP::pointId (held, "Eat"), std::abs (g) < 0.05f ? 0.0f : g); } pointHint (held); }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (grab == Grab::Line) par ("line").endChangeGesture(); if (grab == Grab::Edge) par (low ? "low" : "high").endChangeGesture();
        if (grab == Grab::Point) { par (MP::pointId (held, "Freq")).endChangeGesture(); par (MP::pointId (held, "Eat")).endChangeGesture(); if (listening) proc.solo = -1; sel = hover = held; held = -1; listening = false; } grab = Grab::None;
    }

    enum class Grab { None, Line, Point, Edge }; Grab grab = Grab::None; MowerEditor& ed; MP& proc; Menu menu; std::vector<Key> keys; mower::Settings s; Bands level {}, cut {}; Curve xs {}, lev {}, dif {}, yi {}, yo {}, smooth {}; std::vector<Cow> cows; Image veil; String hint, overKey;
    double time = 0, last = 0, hintUntil = -1, nextLook = 0, pressed = 0; float meter[2] {}, deepest = 0, idle = 9, awake = 1, away = 0, g0 = 0, u0 = 0, legend = 220; P from; int hops = 0, sel = -1, held = -1, hover = -1; int64 seen = 0; bool low = false, movedFar = false, listening = false, hoverLine = false, moving = true;
};

//==============================================================================
struct MowerEditor::Device : Component
{
    explicit Device (MowerEditor& e) : ed (e)
    {
        setOpaque (true); looks[0] = picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize); looks[1] = picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize); looks[2] = picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize); lit = picture (BinaryData::an_png, BinaryData::an_pngSize);
        title = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); minisDark = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); if (minisDark) minisDark->replaceColour (white, dark); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
    }
    Press* press (Rectangle<int> r, const String& n, const String& tip, std::function<void()> f) { auto* b = presses.add (new Press (n, tip, std::move (f))); b->setBounds (r); addAndMakeVisible (b); return b; }
    void segment (Graphics& g, Rectangle<float> r, const char* t, bool on, float size) const { if (on) { for (int i = 5; i > 0; --i) { g.setColour (ac.withAlpha (0.05f)); g.fillRoundedRectangle (r.expanded ((float) i * 1.8f), 5 + (float) i); } g.setColour (ac); g.fillRoundedRectangle (r, 5); } else { g.setColour (Colour (0xff0b1731)); g.fillRoundedRectangle (r, 5); g.setColour (edge); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1); } text (g, t, r.getCentreX(), r.getCentreY() + size * 0.31f, on ? dark : Colour (0xffc4d0e6), size, 1); }
    void paint (Graphics& g) override
    {
        const auto& proc = ed.proc; g.setImageResamplingQuality (Graphics::highResamplingQuality); const int look = jlimit (1, 3, proc.look); g.drawImage (looks[look - 1], getLocalBounds().toFloat());
        if (title) title->draw (g, 1); { auto p = handPath ("MOWS WHAT STICKS UP", 27); const auto b = p.getBounds(); const float k = 299.0f / b.getWidth(); p.applyTransform (AffineTransform::translation (-b.getX(), -b.getCentreY()).scaled (k).translated (41.5f, 85)); g.setColour (white); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f)); } if (logo) logo->drawWithin (g, { 718, 36, 174, 46 }, RectanglePlacement::centred, 1);
        { const Rectangle<float> r (424, 38, 200, 42); g.setColour (Colour (0xff1a2647)); g.fillRoundedRectangle (r, 6); g.setColour (Colour (0xff060d1d)); g.fillRoundedRectangle (r.reduced (2), 4.5f); text (g, "<", 440, 67, ac, 24, 1); text (g, ">", 608, 67, ac, 24, 1); text (g, proc.presetName + (proc.dirty ? " *" : ""), 524, 65, milk, 21, 1); }
        for (auto& k : knobs) handText (g, k.name, k.x, k.labelY, k.font, 1); segment (g, { 536, 616, 66, 32 }, "SOFT", ! proc.flag ("mode"), 21); segment (g, { 536, 653, 66, 32 }, "HARD", proc.flag ("mode"), 21); handText (g, "MODE", 569, 714, 22, 1);
        const std::tuple<const char*, float, const char*> taps[] = { { "ruffle", 652, "RUFFLE" }, { "delta", 760, "DELTA" }, { "bypass", 868, "BYPASS" } }; for (auto& [id, x, n] : taps) { if (proc.flag (id)) { ColourGradient q (ac.withAlpha (0.4f), x, 650, ac.withAlpha (0.0f), x + 62, 650, true); g.setGradientFill (q); g.fillEllipse (x - 62, 588, 124, 124); g.setOpacity (1); g.drawImage (lit, Rectangle<float> (x - 34.5f, 615.5f, 69, 69)); } handText (g, n, x, 714, 22, 1); }
        handText (g, "SIZE", 88, 787, 22, 2); handText (g, "LOOKS", 463, 787, 22, 2); if (minis) minis->draw (g, 1); if (minisDark) { Graphics::ScopedSaveState save (g); g.reduceClipRegion (467 + 32 * (look - 1), 770, 32, 34); minisDark->draw (g, 1); }
        handText (g, "QUALITY", 722, 787, 22, 2); for (int i = 0; i < 3; ++i) segment (g, qualityBox (i).toFloat(), qualityName[i], proc.quality == i, 20);
    }
    static Rectangle<int> qualityBox (int i) { static const int x[] = { 734, 790, 854 }, w[] = { 52, 60, 60 }; return { x[i], 772, w[i], 30 }; }
    MowerEditor& ed; Image looks[3], lit; std::unique_ptr<Drawable> title, minis, minisDark, logo; OwnedArray<Knob> dials; OwnedArray<Press> presses; std::unique_ptr<Stage> stage; std::unique_ptr<List> list;
};

