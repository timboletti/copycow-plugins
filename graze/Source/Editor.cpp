#include "Editor.h"
#include <BinaryData.h>

using namespace juce;
using graze::kLanes;

namespace
{
constexpr int W = 1120, H = 890;
struct KnobSpec { const char* label; float x, y, r; };
const KnobSpec specs[21] = { { "KICK", 150, 573, 27 }, { "SNARE", 230, 573, 27 }, { "LO TOM", 332, 573, 27 }, { "MID TOM", 412, 573, 27 }, { "HI TOM", 492, 573, 27 }, { "RIM", 594, 573, 27 }, { "CLAP", 674, 573, 27 }, { "CL HAT", 776, 573, 27 }, { "OP HAT", 856, 573, 27 }, { "CRASH", 958, 573, 27 }, { "RIDE", 1038, 573, 27 },
                             { "SWING", 62, 735, 25 }, { "STEPS", 122, 735, 25 }, { "RANGE", 346, 735, 25 }, { "SPEED", 405, 735, 25 }, { "LOOP", 464, 735, 25 }, { "SWAY", 533, 735, 25 }, { "LEAP", 592, 735, 25 },
                             { "DRUNK", 680, 735, 29 }, { "STONED", 758, 735, 29 }, { "SPACED OUT", 836, 735, 29 } };
constexpr int kSwing = 11, kSteps = 12, kLoop = 15, kKnobs = 21;   // Reihenfolge wie knobIds, danach kommen dort die elf LEVEL
// Ziel in MILK-SHAKE, das zu diesem Regler gehoert. -1 = keins (LOOP ist eine Auswahl)
int targetOf (int knob)
{
    static constexpr int mid[] = { graze::kSwing, graze::kStepsMod, graze::kRangeMod, graze::kSpeedMod, -1, graze::kSway, graze::kLeap, graze::kTipsy, graze::kStoned, graze::kSpaced };
    return knob < graze::kLanes ? knob : mid[knob - graze::kLanes];
}
const int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };
const Colour ink (0xff14110f), cream (0xfff6ecd0), mint (0xff6fe3ad), pink (0xffff6f91), rose (0xff8fb3ab), yellow (0xffffd566), violet (0xff2f6a66), dark (0xff07131a);   // violet: feine Linien, rose: Nebensachen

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

#include "Field.h"

namespace
{
// Schwarzes Praegeschild, sagt wozu eine Reihe oder Platte da ist (wie bei MOO-BIUS und LACTIC-ACID)
void tag (Graphics& g, const String& t, float x, float y)
{
    const auto f = tim (18); GlyphArrangement a; float at = 0; for (int i = 0; i < t.length(); ++i) { const String c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += widthOf (f, c) + 1.0f; }
    Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (x, y, b.getWidth() + 18, 23);
    g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3); g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f));
}

// Hinweise beim Drueberfahren: was man hoert, nicht wie der Regler heisst
String knobTip (int i)
{
    if (i < graze::kLanes) { const String n (graze::kLaneNames[i]); return "How often " + n + " plays. Right: more hits, left: only the main ones, far left: none."; }
    switch (i)
    {
        case 11: return "Delays every second 16th, the beat starts to swing. 50% is straight.";
        case 12: return "Length of the pattern, 5 to 16 steps. Odd lengths drift against the bar.";
        case 13: return "How far the cow walks, inside the dashed circle. Only works with WANDER on.";
        case 14: return "How fast the cow walks and the beat changes. Only works with WANDER on.";
        case 15: return "Her walk repeats after 1 to 16 bars. Far left it never repeats. Only works with WANDER on.";
        case 16: return "How wobbly the cow walks. Straight on, or zigzag across the fields. Only works with WANDER on.";
        case 17: return "Now and then the cow leaps to a far field for one beat, then back. Works without WANDER too. 0 is off.";
        case 18: return "How drunk the beat is played: hits come early or late, and some stumble twice. The pattern stays. 0 is sober.";
        case 19: return "The beat drags and forgets hits, others in every round. The first kick always stays. 0 is off.";
        case 20: return "Quiet echoes fall into the gaps. 0 is off.";
        default: return {};
    }
}

struct TipLook : LookAndFeel_V4
{
    static TextLayout lay (const String& t) { AttributedString a; a.setWordWrap (AttributedString::byWord); a.setLineSpacing (1); a.append (t, pixel (17), mint); TextLayout l; l.createLayoutWithBalancedLineLengths (a, 300); return l; }
    Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override
    {
        const auto l = lay (t); const int w = (int) std::ceil (l.getWidth()) + 22, h = (int) std::ceil (l.getHeight()) + 14;
        return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 20, p.y > area.getCentreY() ? p.y - h - 8 : p.y + 16, w, h).constrainedWithin (area);
    }
    void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (dark); g.setColour (mint); g.drawRect (0, 0, w, h, 2); lay (t).draw (g, { 11, 7, (float) w - 22, (float) h - 14 }); }
};
TipLook tipLook;
}

//==============================================================================
struct GrazeEditor::Knob : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Knob (GrazeEditor& e, int i) : ed (e), index (i), param (*e.proc.apvts.getParameter (GrazeProcessor::knobIds[i])) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (specs[i].label); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= specs[index].r; }
    void paint (Graphics& g) override
    {
        const float r = specs[index].r, w = r < 18 ? 2.6f : jmax (3.6f, r * 0.12f); const auto mid = getLocalBounds().toFloat().getCentre();
        if (modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
        {
            const float a = param.getValue(), b = jlimit (0.0f, 1.0f, a + shown), R = r * 0.98f; auto rad = [] (float v) { return degreesToRadians (-135.0f + 270.0f * v); };
            Path arc; arc.addCentredArc (mid.x, mid.y, R, R, 0, rad (jmin (a, b)), rad (jmax (a, b)), true); g.setColour (Colour (0xff2df5d0).withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (r < 18 ? 2.4f : 3.2f, PathStrokeType::curved, PathStrokeType::rounded));
            const auto tip = mid.getPointOnCircumference (R, rad (b)); g.setColour (mint.withAlpha (0.3f)); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (tip.x - 3.2f, tip.y - 3.2f, 6.4f, 6.4f);
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f);
        p.applyTransform (AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (mid));
        if (arrowOn) { copycow::ArrowKeys::glowRing (g, mid, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (cream); g.fillPath (p); }
    }
    void mouseDown (const MouseEvent&) override { start = param.getValue(); param.beginChangeGesture(); show(); }
    void mouseDrag (const MouseEvent& e) override { set (start + (float) -e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 180.0f)); }
    void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { param.beginChangeGesture(); set (param.getDefaultValue()); param.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    {
        const float delta = index == kSteps || index == kLoop ? (d.deltaY > 0 ? 1.0f : -1.0f) / (index == kSteps ? 11.0f : 5.0f) : d.deltaY * 0.25f;
        param.beginChangeGesture(); set (param.getValue() + delta); param.endChangeGesture();
    }
    void set (float v) { param.setValueNotifyingHost (param.convertTo0to1 (param.convertFrom0to1 (jlimit (0.0f, 1.0f, v)))); ed.proc.dirty = true; show(); repaint(); }
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param, d, fine)); } RangedAudioParameter* arrowParameter() override { return &param; }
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

#include "Screen.h"

//==============================================================================
// LEVEL: kleiner Schieber im Display, einer je Trommel. Liegt ueber dem Screen
struct GrazeEditor::Fader : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Fader (GrazeEditor& e, int l) : ed (e), lane (l), param (*e.proc.apvts.getParameter ("level" + String (l + 1)))
    {
        const String n (graze::kLaneNames[l]); setTitle (n + " LEVEL"); setMouseCursor (MouseCursor::LeftRightResizeCursor); setTooltip ("How loud " + n + " is. Middle is normal, far left is off. MIDI notes get louder and softer too. Double-click: back to normal.");
    }
    static constexpr float inset = 6; float span() const { return (float) getWidth() - 2 * inset; }
    void paint (Graphics& g) override
    {
        const bool live = ed.proc.currentSettings().lane[lane]; const float y = (float) getHeight() * 0.5f, x = inset + span() * param.getValue(); const Colour off (0xff3b5e5e);
        g.setColour (field::line); g.fillRoundedRectangle (inset, y - 1.5f, span(), 3, 1.5f); g.setColour (live ? mint : off); g.fillRoundedRectangle (inset, y - 1.5f, x - inset, 3, 1.5f); g.setColour (off); g.fillRect (inset + span() * 0.5f - 0.5f, y + 3, 1.0f, 2.0f);
        if (modulated) { const float b = inset + span() * jlimit (0.0f, 1.0f, param.getValue() + shown); g.setColour (Colour (0xff2df5d0)); g.fillEllipse (b - 2, y - 2, 4, 4); }
        if (arrowOn) { Path p; p.addEllipse (x - 3, y - 3, 6, 6); copycow::ArrowKeys::glow (g, p, 3); } else { g.setColour (live ? field::milk : off.brighter (0.3f)); g.fillEllipse (x - 3, y - 3, 6, 6); }
    }
    void mouseDown (const MouseEvent& e) override { param.beginChangeGesture(); start = param.getValue(); const float x = inset + span() * start; if (std::abs (e.position.x - x) > 5) { set ((e.position.x - inset) / span()); start = param.getValue(); } show(); }
    void mouseDrag (const MouseEvent& e) override { set (start + (float) e.getDistanceFromDragStartX() / (e.mods.isShiftDown() ? 400.0f : 90.0f)); }
    void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { set (param.getDefaultValue()); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { param.beginChangeGesture(); set (param.getValue() + d.deltaY * 0.25f); param.endChangeGesture(); }
    void set (float v) { param.setValueNotifyingHost (jlimit (0.0f, 1.0f, v)); ed.proc.dirty = true; show(); repaint(); }
    void show();
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param, d, fine)); } RangedAudioParameter* arrowParameter() override { return &param; }
    GrazeEditor& ed; int lane; RangedAudioParameter& param; float start = 0, last = -1, shown = 0; bool modulated = false;
};

//==============================================================================
// Kleines Pegel-Display rechts: 1,8 dB je Block, der oberste erst kurz vor Vollausschlag. Bei MIDI und TR-8S die Staerke der Noten
struct GrazeEditor::Meter : Component, SettableTooltipClient
{
    static constexpr int blocks = 26;
    explicit Meter (GrazeProcessor& p) : proc (p) { setTitle ("Level"); setTooltip ("How loud the drums are. Pink on top is very loud: turn some LEVELs down. With MIDI or TR-8S: how hard the notes hit."); }
    static int count (float v) { return v < 0.004f ? 0 : jlimit (0, blocks, blocks + (int) std::ceil (20.0f * std::log10 (v * 0.9f) / 1.8f)); }
    void tick()
    {
        const float now = proc.peak.exchange (0); shown = jmax (now, shown * 0.88f); if (shown >= top) { top = shown; hold = 30; } else if (hold > 0) --hold; else top *= 0.93f;
        const int a = count (shown), b = count (top), o = proc.output(); if (a != lit || b != peak || o != out) { lit = a; peak = b; out = o; repaint(); }
    }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, 38, getHeight() - 6);
        for (int i = 0; i < blocks; ++i) { const bool on = i < lit || (peak > 0 && i == peak - 1); g.setColour ((i == blocks - 1 ? pink : i > blocks - 7 ? yellow : field::grassy).withAlpha (on ? 1.0f : 0.13f)); g.fillRect (9, 322 - i * 12, 26, 8); }
        text (g, out == 0 ? "OUT" : "MIDI", 22, 351, rose, 18, 1); g.setColour (Colours::black.withAlpha (0.26f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (3, y, 38, 1);
    }
    GrazeProcessor& proc; float shown = 0, top = 0; int lit = 0, peak = 0, hold = 0, out = -1;
};

//==============================================================================
struct GrazeEditor::Device : Component
{
    explicit Device (GrazeEditor& e) : ed (e), screen (e), meter (e.proc)
    {
        setOpaque (true);
        shots[0] = picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize); shots[1] = picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize); shots[2] = picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize);
        lit = picture (BinaryData::an_jpg, BinaryData::an_jpgSize);
        title = vector (BinaryData::tb_svg, BinaryData::tb_svgSize); titleWhite = vector (BinaryData::tb_svg, BinaryData::tb_svgSize); if (titleWhite) titleWhite->replaceColour (Colour (0xff111111), Colours::white); minis = vector (BinaryData::mi_svg, BinaryData::mi_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        addAndMakeVisible (screen); screen.setBounds (40, 122, Screen::width, Screen::height); addAndMakeVisible (meter); meter.setBounds (1036, 122, 44, Screen::height);
        for (int i = 0; i < kKnobs; ++i) { auto* k = knobs.add (new Knob (e, i)); addAndMakeVisible (k); const auto& s = specs[i]; k->setTooltip (knobTip (i)); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
        for (int l = 0; l < graze::kLanes; ++l) { auto* f = faders.add (new Fader (e, l)); addAndMakeVisible (f); screen.faders.push_back (f); f->setBounds (40 + 612, 122 + roundToInt (Screen::baseY (l)) - 13, 44, 18); }
        auto& p = e.proc;
        auto toggle = [&p, this] (const char* id, const char* name) { return [&p, this, id, name] { const bool on = p.apvts.getRawParameterValue (id)->load() > 0.5f; p.setParam (id, on ? 0.0f : 1.0f); if (String (id) != "on") p.dirty = true; screen.message (name, on ? "OFF" : "ON"); }; };
        add ({ 240, 701, 68, 68 }, "Wander", "Lets the cow walk by herself, so the beat keeps changing.", toggle ("drunk", "WANDER"));
        add ({ 148, 688, 72, 88 }, "Euclid", "Down: every sound spreads its hits evenly over the bar. Up: patterns from the fields.", [this, &p] { screen.menu = -1; const bool on = p.currentSettings().euclid; p.setParam ("euclid", on ? 0.0f : 1.0f); p.dirty = true; screen.message ("EUCLID", on ? "OFF" : "ON"); });
        for (int i = 0; i < graze::kLanes; ++i) add ({ (int) specs[i].x - 13, 517, 26, 26 }, String (graze::kLaneNames[i]) + " on/off", "Click: " + String (graze::kLaneNames[i]) + " on or off. The light flashes with every hit.", [this, i] { screen.toggleLane (i); });
        add ({ 903, 704, 62, 62 }, "Random", "Rolls new genres, a new field and new knob settings. Levels stay.", [this, &p] { p.randomise(); rnd = 6; screen.openBrowser (false); screen.menu = -1; screen.repaint(); });
        add ({ 973, 706, 58, 58 }, "Fill", "Hold it: many more hits for as long as you press.", [&p] { p.setParam ("fill", 1); }, [&p] { p.setParam ("fill", 0); });
        add ({ 1031, 706, 58, 58 }, "On", "Off stops all drums and all MIDI notes.", toggle ("on", "GRAZE"));
        add ({ 30, 843, 60, 34 }, "90 %", "Back to normal size.", [this] { ed.proc.sizePercent = 90; ed.applySize(); screen.message ("SIZE", "90%"); });
        add ({ 92, 843, 32, 34 }, "Smaller", "Smaller window.", [this] { ed.stepSize (-1); }); add ({ 124, 843, 32, 34 }, "Bigger", "Bigger window.", [this] { ed.stepSize (1); });
        add ({ 850, 26, 230, 66 }, "COPYCOW", {}, {}); badge = presses.getLast();
        add ({ 1028, 834, 64, 52 }, "MILK-SHAKE", "Opens MILK-SHAKE on the right: eight modulators that move the knobs for you.", [this] { ed.toggleDrawer(); });
        const char* looks[] = { "Metal", "Wood", "Cowhide" };
        for (int i = 0; i < 3; ++i) add ({ 547 + 32 * i, 843, 32, 34 }, looks[i], looks[i], [this, i] { ed.setLook (i + 1); });
    }
    void add (Rectangle<int> r, const String& name, const String& tip, std::function<void()> d, std::function<void()> u = {})
    {
        auto* b = presses.add (new Press (name, std::move (d), std::move (u))); b->setTooltip (tip); b->setBounds (r); addAndMakeVisible (b);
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
        g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (30, 500, 1060, 330));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        const Rectangle<float> all (0, 0, W, H);
        g.drawImage (shots[ed.proc.look - 1], all);
        if (auto& t = ed.proc.look < 2 ? titleWhite : title) t->draw (g, 1.0f); if (minis) for (int part = 0; part < 2; ++part)   // Zeichen auf den kleinen Tastern: SIZE links, LOOKS in der Mitte
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (part ? Rectangle<int> (540, 833, 200, 50) : Rectangle<int> (80, 833, 120, 50)); minis->draw (g, 1.0f, AffineTransform::translation (part ? 80.0f : 0.0f, 127.0f));
        }
        const Colour black = ed.proc.look < 2 ? Colours::white : ink;   // Schrift auf dem Gehaeuse: weiss auf Petrol, schwarz auf Holz und Fell
        handText (g, "LET THE BEAT WANDER", 40, 84, 27, 0, black);
        if (logo) logo->drawWithin (g, { 878, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        auto on = [this] (const char* id) { return ed.proc.apvts.getRawParameterValue (id)->load() > 0.5f; };
        // Hebel vor der Schrift zeichnen, sonst verdeckt er sie
        if (on ("euclid")) light (g, { 148, 688, 72, 88 }, 1, false, 0);
        for (int i = 0; i < kKnobs; ++i) { const auto& k = specs[i]; handText (g, k.label, k.x + (i == kKnobs - 1 ? 2.0f : i == kKnobs - 2 ? -3.0f : 0.0f), i < graze::kLanes ? 621.0f : 786.0f, i < graze::kLanes ? 18.0f : i >= kKnobs - 3 ? 16.5f : 18.0f, 1, ink, 0.5f); }
        handText (g, "EUCLID", 184, 786, 18, 1, ink, 0.5f); handText (g, "WANDER", 274, 786, 18, 1, ink, 0.5f); handText (g, "RANDOM", 934, 786, 18, 1, ink, 0.5f); handText (g, "FILL", 1002, 786, 18, 1, ink, 0.5f); handText (g, "ON", 1060, 786, 18, 1, ink, 0.5f);
        handText (g, "HITS", 58, 573, 18, 0, ink, 0.5f);
        tag (g, "DRUMS", 34, 515); tag (g, "BEAT", 34, 659); tag (g, "COW WALK", 244, 659); tag (g, "GROOVE", 650, 659); tag (g, "PLAY", 906, 659);
        handText (g, "SIZE", 88, 860, 22, 2, black, 0.5f); handText (g, "LOOKS", 543, 860, 22, 2, black, 0.5f); handText (g, "MOD", 1028, 860, 22, 2, black, 0.5f);
        {   // Hebel liegt quer: links zu, rechts auf, wie die Schublade. Beide Bilder im Uhrzeigersinn gedreht, damit das Licht von oben bleibt
            const auto& i = ed.proc.modOpen ? leverUp : leverDown; const float k = 56.0f / (float) i.getWidth(); g.setOpacity (1.0f); g.drawImageTransformed (i, AffineTransform::translation (-0.5f * (float) i.getWidth(), -0.5f * (float) i.getHeight()).scaled (k).rotated (MathConstants<float>::halfPi).translated (1060, 860));
        }

        light (g, { 906, 707, 56, 56 }, rnd > 0 ? 1.0f : 0.0f, true, 9); light (g, { 977, 710, 50, 50 }, on ("fill") ? 1.0f : 0.0f, true, 9); light (g, { 1035, 710, 50, 50 }, on ("on") ? 1.0f : 0.0f, true, 9);
        if (on ("drunk")) light (g, { 244, 705, 60, 60 }, ed.pulse, true, 16);   // WANDER pulsiert, solange die Kuh laeuft
        const auto now = ed.proc.currentSettings();
        for (int l = 0; l < graze::kLanes; ++l) if (now.lane[l]) light (g, { specs[l].x - 9, 521, 18, 18 }, 0.3f + 0.7f * ed.glow[l], true, 9);   // an = glimmt, Schlag = hell
    }
    GrazeEditor& ed; Screen screen; Meter meter; OwnedArray<Knob> knobs; OwnedArray<Fader> faders; OwnedArray<Press> presses; Press* badge = nullptr;
    Image shots[3], lit, leverUp = picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize), leverDown = picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize); std::unique_ptr<Drawable> title, titleWhite, minis, logo; int rnd = 0; int state = -1;
};

#include "Drawer.h"

//==============================================================================
struct GrazeEditor::MapLayer : Component
{
    explicit MapLayer (GrazeEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); }
    static constexpr int lineX = 43, lineY = 125;   // die Zeile oben im Display
    Path zone (int t) const
    {
        Path p; for (int k = 0; k < kKnobs; ++k) if (targetOf (k) == t) { const auto& s = specs[k]; const float r = s.r + 3; p.addEllipse (s.x - r, s.y - r, 2 * r, 2 * r); return p; }
        if (t >= graze::kLevels && t < graze::kSway) p.addRoundedRectangle (ed.device->faders[t - graze::kLevels]->getBounds().toFloat().reduced (0, 0.5f), 5);
        else if (t == graze::kCowX || t == graze::kCowY) { const auto a = field::at (0, t == graze::kCowY ? 0.1f : 4.1f), b = field::at (8, t == graze::kCowY ? 0.1f : 4.1f), c = field::at (8, t == graze::kCowY ? 3.9f : 7.9f), d = field::at (0, t == graze::kCowY ? 3.9f : 7.9f); p.addQuadrilateral (a.x + 40, a.y + 122, b.x + 40, b.y + 122, c.x + 40, c.y + 122, d.x + 40, d.y + 122); }
        return p;
    }
    int find (Point<float> q) const { for (int t = 0; t < graze::kOwnTargets; ++t) if (zone (t).contains (q)) return t; return -1; }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return; const auto m = ed.proc.modSettings(); const auto& slot = m.slot[ed.mapping];
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (0, 0, W, H); for (int t = 0; t < graze::kOwnTargets; ++t) if ((t < graze::kLevels || t >= graze::kSway) && t != graze::kCowX && t != graze::kCowY) shade.addPath (zone (t)); shade.addRectangle (40, 122, Screen::width, Screen::height);
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade);
        for (int t = 0; t < graze::kOwnTargets; ++t)   // weiss: bewegt er schon. Tuerkis und duenner: koennte er
        {
            const auto p = zone (t); if (p.isEmpty()) continue; const bool mine = std::abs (milkshake::amount (slot, t)) > 0.004f, small = t >= graze::kLevels && t < graze::kSway; const Colour c = mine ? Colours::white : Colour (0xff2df5d0); const float k = small ? 0.5f : 1.0f;
            if (mine || t == over) { g.setColour (c.withAlpha (mine ? 0.3f : 0.2f)); g.fillPath (p); } g.setColour (c.withAlpha (mine ? 0.5f : 0.2f)); g.strokePath (p, PathStrokeType ((mine ? 11.0f : 6.0f) * k)); g.setColour (c.withAlpha (mine || t == over ? 1.0f : 0.75f)); g.strokePath (p, PathStrokeType ((mine ? 4.5f : t == over ? 4.0f : 2.0f) * k));
            if (t == graze::kCowX || t == graze::kCowY) { const auto b = p.getBounds(); g.setColour (dark.withAlpha (0.85f)); g.fillRoundedRectangle (b.getCentreX() - 38, b.getCentreY() - 13, 76.0f, 25.0f, 4); text (g, graze::kTargetNames[t], b.getCentreX(), b.getCentreY() + 6, c, 22, 1); }
        }
        g.setColour (Colour (0xff12323a)); g.fillRect ((float) lineX, (float) lineY, (float) Screen::width - 6, 36.0f); const float y = lineY + 24; const String n = "MOD " + String (ed.mapping + 1); text (g, n, lineX + 14, y, Colours::white, 22);
        String has; int count = 0; for (int t = 0; t < graze::kTargets; ++t) if (std::abs (milkshake::amount (slot, t)) > 0.004f && ++count <= 3) has << (has.isEmpty() ? "MOVES " : ", ") << graze::kTargetNames[t]; if (count > 3) has << " +" << (count - 3);
        const bool taken = over >= 0 && std::abs (milkshake::amount (slot, over)) > 0.004f; text (g, over >= 0 ? String (graze::kTargetNames[over]) + (taken ? ", CLICK TO LET GO" : "") : count ? has : String ("CLICK WHAT IT SHOULD MOVE"), lineX + 28 + widthOf (pixel (22), n), y, taken || (over < 0 && count) ? Colours::white : mint, 22);
        float right = lineX + Screen::width - 20; if (count) { const auto c = clearArea(); g.setColour (overClear ? Colours::white : rose); g.fillRoundedRectangle (c, 4); text (g, "CLEAR", c.getCentreX(), y, dark, 20, 1); right = c.getX() - 14; } text (g, "SHIFT ADDS   ESC CANCELS", right, y, rose, 20, 2);
    }
    static Rectangle<float> clearArea() { return { lineX + Screen::width - 82, lineY + 6, 66, 24 }; }
    bool onClear (Point<float> p) const { return clearArea().expanded (4).contains (p) && Drawer::Panel::active (ed.proc.modSettings().slot[ed.mapping]); }
    void mouseMove (const MouseEvent& e) override { const bool c = onClear (e.position); const int t = c ? -1 : find (e.position); if (t != over || c != overClear) { over = t; overClear = c; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override { if (onClear (e.position)) { overClear = false; ed.clearSlot (ed.mapping); return; } const int t = find (e.position); if (t < 0) ed.setMapping (-1); else ed.assign (t, e.mods.isShiftDown()); }
    GrazeEditor& ed; int over = -1; bool overClear = false;
};

void GrazeEditor::setMapping (int slot)
{
    mapping = slot; mapLayer->over = -1; mapLayer->setVisible (slot >= 0); if (slot >= 0) { mapLayer->toFront (false); if (isShowing()) grabKeyboardFocus(); }
    mapLayer->repaint(); drawer->repaint();
}

void GrazeEditor::assign (int target, bool add)
{
    const int s = mapping; if (s < 0) return; const auto q = proc.modSettings().slot[s]; const String id = "mod" + String (s + 1);
    if (std::abs (milkshake::amount (q, target)) > 0.004f)   // noch einmal geklickt: wieder loslassen
    {
        if (target == q.target) proc.setParam (id + "Depth", 0); proc.setParam (GrazeProcessor::cellId (s, target), 0); proc.dirty = true; say (graze::kTargetNames[target], "LET GO"); mapLayer->repaint(); drawer->repaint(); return;
    }
    if (add && Drawer::Panel::active (q)) { if (target != q.target) proc.setParam (GrazeProcessor::cellId (s, target), 0.4f); }
    else { proc.setParam (GrazeProcessor::cellId (s, target), 0); proc.setParam (id + "Target", (float) target); if (std::abs (q.depth) < 0.004f) proc.setParam (id + "Depth", 0.4f); }
    proc.setParam (id + "On", 1); proc.dirty = true; say ("MOD " + String (s + 1), graze::kTargetNames[target]);
    if (add) { mapLayer->repaint(); drawer->repaint(); } else setMapping (-1);
}

void GrazeEditor::clearSlot (int s) { proc.clearMod (s); proc.dirty = true; say ("MOD " + String (s + 1), "CLEARED"); mapLayer->repaint(); drawer->repaint(); }
void GrazeEditor::Fader::show() { ed.device->screen.message (String (graze::kLaneNames[lane]) + " LEVEL", GrazeProcessor::levelText (param.getValue())); }

bool GrazeEditor::keyPressed (const KeyPress& k) { if (mapping >= 0 && k == KeyPress::escapeKey) { setMapping (-1); return true; } return false; }

void GrazeEditor::Knob::show()
{
    const auto s = ed.proc.liveSettings(); const graze::Pos p { ed.proc.cowX.load(), ed.proc.cowY.load() };
    String t = String (roundToInt (param.getValue() * 100)) + "%";
    if (index == kLoop) t = s.loop ? String (graze::kLoopBars[s.loop]) + (s.loop == 1 ? " BAR" : " BARS") : String ("OFF");
    else if (index == kSteps) t = String (s.steps) + "/16"; else if (index == kSwing) t = String (roundToInt (50 + s.swing * 25)) + "%";
    else if (s.euclid && index < graze::kLanes) t = String (graze::euclidHits (s, p, index)) + "/" + String (graze::laneLength (s, p, index));
    ed.device->screen.message (specs[index].label, t);
}

//==============================================================================
GrazeEditor::GrazeEditor (GrazeProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    if (proc.look == 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.look = jlimit (1, 3, a.getUserSettings()->getIntValue ("look", 1)); }
    if (proc.cows < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cows = a.getUserSettings()->getBoolValue ("cows", true) ? 1 : 0; }
    tooltips.setLookAndFeel (&tipLook);
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H);
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (W + gap, 0, MW, MH); drawer->setVisible (proc.modOpen);
    mapLayer = std::make_unique<MapLayer> (*this); addChildComponent (*mapLayer); mapLayer->setBounds (0, 0, W, H);
    setResizable (false, false); applySize(); arrows.attach (*this); startTimerHz (30);
    updates.attach (*device, *device->badge, { 43, 125, Screen::width - 6, Screen::height - 6 }, pixelFace(), "graze", "GRAZE", JucePlugin_VersionString);
    hood.attach (*device, *device->badge, pixelFace(), "GRAZE", JucePlugin_VersionString, proc.hood, [this] (const String& a, const String& b) { say (a, b); proc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
GrazeEditor::~GrazeEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void GrazeEditor::resized() { const auto t = AffineTransform::scale ((float) proc.sizePercent / 100.0f); if (device) device->setTransform (t); if (drawer) drawer->setTransform (t); if (mapLayer) mapLayer->setTransform (t); }
void GrazeEditor::applySize() { setSize (roundToInt ((W + (proc.modOpen ? gap + MW : 0)) * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); resized(); }
void GrazeEditor::say (const String& a, const String& b) { device->screen.message (a, b); }

void GrazeEditor::toggleDrawer()
{
    if (mapping >= 0) setMapping (-1);
    proc.modOpen = ! proc.modOpen;
    if (proc.modOpen)   // offen ist das Geraet breit: wenn noetig auf den Bildschirm einpassen, beim Schliessen zurueck
    {
        closedSize = 0; int room = 0; if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) room = d->userArea.getWidth() - 20;
        int fit = sizes[0]; for (int s : sizes) if ((W + gap + MW) * s / 100 <= room) fit = s;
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
void GrazeEditor::setCows (bool on)
{
    proc.cows = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on); a.saveIfNeeded(); say ("COW", on ? "ON" : "OFF");
}
void GrazeEditor::setLook (int l)
{
    proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); drawer->repaint();
}

void GrazeEditor::timerCallback()
{
    for (int l = 0; l < graze::kLanes; ++l)
    {
        const float f = proc.flash[(size_t) l].exchange (0.0f), old = glow[l]; glow[l] = jmax (f, glow[l] * 0.78f); if (glow[l] < 0.02f) glow[l] = 0;
        if (std::abs (glow[l] - old) > 0.01f) device->repaint ((int) specs[l].x - 22, 508, 44, 44);
    }
    {
        const bool walking = proc.apvts.getRawParameterValue ("drunk")->load() > 0.5f, moving = walking && proc.playing.load();
        const float p = moving ? 0.8f + 0.2f * std::sin ((float) Time::getMillisecondCounter() / 160.0f) : 0.85f; if (walking && std::abs (p - pulse) > 0.01f) { pulse = p; device->repaint (219, 680, 110, 110); }
    }
    auto bit = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load() > 0.5f ? 1 : 0; };
    if (device->rnd > 0) --device->rnd;
    int st = bit ("drunk") | bit ("euclid") << 1 | bit ("fill") << 2 | bit ("on") << 3 | (device->rnd > 0 ? 16 : 0);
    for (int l = 0; l < graze::kLanes; ++l) st |= bit (("lane" + String (l + 1)).toRawUTF8()) << (6 + l);
    if (st != device->state) { device->state = st; device->repaint (20, 500, 1080, 340); device->screen.setAlpha (bit ("on") ? 1.0f : 0.35f); device->meter.setAlpha (bit ("on") ? 1.0f : 0.35f); for (auto* f : device->faders) { f->setAlpha (bit ("on") ? 1.0f : 0.35f); f->repaint(); } }
    for (auto* k : device->knobs) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
    for (auto* k : device->faders) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
    const auto m = proc.modSettings();
    auto moved = [&] (int t) { for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], t)) > 0.004f) return true; return false; };
    for (auto* k : device->faders) { const int t = graze::kLevels + k->lane; const bool on = moved (t); const float o = proc.liveOffset (t); if (on != k->modulated || (on && std::abs (o - k->shown) > 0.004f)) { k->modulated = on; k->shown = o; k->repaint(); } }
    for (int i = 0; i < kKnobs; ++i)
    {
        const int t = targetOf (i); if (t < 0) continue; const bool on = moved (t);
        auto* k = device->knobs[i]; const float o = proc.liveOffset (t); if (on != k->modulated || (on && std::abs (o - k->shown) > 0.002f)) { k->modulated = on; k->shown = o; k->repaint(); }
    }
    drawer->tick(); device->screen.repaint(); device->meter.tick();
}
