#include "Editor.h"
#include <BinaryData.h>

using namespace juce;
using graze::kLanes;

namespace
{
constexpr int W = 1120, H = 925;
struct KnobSpec { const char* label; float x, y, r; };
const KnobSpec specs[30] = { { "KICK", 150, 571, 27 }, { "SNARE", 230, 571, 27 }, { "LO TOM", 332, 571, 27 }, { "MID TOM", 412, 571, 27 }, { "HI TOM", 492, 571, 27 }, { "RIM", 594, 571, 27 }, { "CLAP", 674, 571, 27 }, { "CL HAT", 776, 571, 27 }, { "OP HAT", 856, 571, 27 }, { "CRASH", 958, 571, 27 }, { "RIDE", 1038, 571, 27 },
                             { "SWING", 61, 767, 24 }, { "STEPS", 118, 767, 24 }, { "RANGE", 411, 767, 24 }, { "SPEED", 468, 767, 24 }, { "LOOP", 523, 767, 24 },
                             { "DRUNK", 604, 767, 29 }, { "STONED", 678, 767, 29 }, { "SPACED OUT", 767, 767, 29 },
                             { "KICK LEVEL", 150, 654, 15 }, { "SNARE LEVEL", 230, 654, 15 }, { "LO TOM LEVEL", 332, 654, 15 }, { "MID TOM LEVEL", 412, 654, 15 }, { "HI TOM LEVEL", 492, 654, 15 }, { "RIM LEVEL", 594, 654, 15 }, { "CLAP LEVEL", 674, 654, 15 }, { "CL HAT LEVEL", 776, 654, 15 }, { "OP HAT LEVEL", 856, 654, 15 }, { "CRASH LEVEL", 958, 654, 15 }, { "RIDE LEVEL", 1038, 654, 15 } };
constexpr int kSwing = 11, kSteps = 12, kLoop = 15, kLevel = 19, kKnobs = 30;   // Reihenfolge wie knobIds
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

namespace
{
// Schwarzes Praegeschild, sagt wozu eine Reihe oder Platte da ist (wie bei MOO-BIUS und LACTIC-ACID)
void tag (Graphics& g, const String& t, float x, float y)
{
    const auto f = tim (18); GlyphArrangement a; float at = 0; for (int i = 0; i < t.length(); ++i) { const String c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += widthOf (f, c) + 1.5f; }
    Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (x, y, b.getWidth() + 22, 23);
    g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3); g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f));
}

// Hinweise beim Drueberfahren: was man hoert, nicht wie der Regler heisst
String knobTip (int i)
{
    if (i < graze::kLanes) { const String n (graze::kLaneNames[i]); return "How often " + n + " plays. Right: more hits, left: only the main ones, far left: none."; }
    if (i >= kLevel) { const String n (graze::kLaneNames[i - kLevel]); return "How loud " + n + " is. Middle is normal, far left is off. MIDI notes get louder and softer too."; }
    switch (i)
    {
        case 11: return "Delays every second 16th, the beat starts to swing. 50% is straight.";
        case 12: return "Length of the pattern, 5 to 16 steps. Odd lengths drift against the bar.";
        case 13: return "How far the cow walks, inside the dashed circle. Only works with WANDER on.";
        case 14: return "How fast the cow walks and the beat changes. Only works with WANDER on.";
        case 15: return "Her walk repeats after 1 to 16 bars. Far left it never repeats. Only works with WANDER on.";
        case 16: return "The beat staggers: hits come early or late, and some stumble twice. 0 is sober.";
        case 17: return "The beat drags and forgets hits, others in every round. The first kick always stays. 0 is off.";
        case 18: return "Quiet echoes fall into the gaps, and now and then the beat jumps to a far field. 0 is off.";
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
struct GrazeEditor::Knob : Component, SettableTooltipClient
{
    Knob (GrazeEditor& e, int i) : ed (e), index (i), param (*e.proc.apvts.getParameter (GrazeProcessor::knobIds[i])) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (specs[i].label); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= specs[index].r; }
    void paint (Graphics& g) override
    {
        const float r = specs[index].r, w = r < 18 ? 2.6f : jmax (3.6f, r * 0.12f); const auto mid = getLocalBounds().toFloat().getCentre();
        if (index < graze::kLanes && modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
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
        const float delta = index == kSteps || index == kLoop ? (d.deltaY > 0 ? 1.0f : -1.0f) / (index == kSteps ? 11.0f : 5.0f) : d.deltaY * 0.25f;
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

#include "Screen.h"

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
        for (int i = 0; i < blocks; ++i) { const bool on = i < lit || (peak > 0 && i == peak - 1); g.setColour ((i == blocks - 1 ? pink : i > blocks - 7 ? yellow : mint).withAlpha (on ? 1.0f : 0.13f)); g.fillRect (9, 322 - i * 12, 26, 8); }
        text (g, out == 0 ? "OUT" : "MIDI", 22, 351, Colour (0xffb3a6ea), 18, 1); g.setColour (Colours::black.withAlpha (0.26f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (3, y, 38, 1);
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
        title = vector (BinaryData::tb_svg, BinaryData::tb_svgSize); minis = vector (BinaryData::mi_svg, BinaryData::mi_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        addAndMakeVisible (screen); screen.setBounds (40, 122, Screen::width, Screen::height); addAndMakeVisible (meter); meter.setBounds (1036, 122, 44, Screen::height);
        for (int i = 0; i < kKnobs; ++i) { auto* k = knobs.add (new Knob (e, i)); addAndMakeVisible (k); const auto& s = specs[i]; k->setTooltip (knobTip (i)); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
        auto& p = e.proc;
        auto toggle = [&p, this] (const char* id, const char* name) { return [&p, this, id, name] { const bool on = p.apvts.getRawParameterValue (id)->load() > 0.5f; p.setParam (id, on ? 0.0f : 1.0f); if (String (id) != "on") p.dirty = true; screen.message (name, on ? "OFF" : "ON"); }; };
        add ({ 312, 735, 64, 64 }, "Wander", "Lets the cow walk by herself, so the beat keeps changing.", toggle ("drunk", "WANDER"));
        add ({ 148, 720, 66, 88 }, "Euclid", "Down: every sound spreads its hits evenly over the bar. Up: patterns from the meadow.", [this, &p] { screen.menu = -1; const bool on = p.currentSettings().euclid; p.setParam ("euclid", on ? 0.0f : 1.0f); p.dirty = true; screen.message ("EUCLID", on ? "OFF" : "ON"); });
        add ({ 214, 720, 66, 88 }, "808 / 909 for all channels", "Up: all sounds 808, deep and round. Down: all 909, hard and bright.", [this, &p] { const bool nine = p.kitsOn909() * 2 > graze::kLanes; for (int l = 0; l < graze::kLanes; ++l) p.setParam ("kit" + String (l + 1), nine ? 0.0f : 1.0f); p.dirty = true; screen.message ("KIT", nine ? "808" : "909"); });
        for (int i = 0; i < graze::kLanes; ++i) add ({ (int) specs[i].x - 13, 514, 26, 26 }, String (graze::kLaneNames[i]) + " on/off", "Click: " + String (graze::kLaneNames[i]) + " on or off. The light flashes with every hit.", [this, i] { screen.toggleLane (i); });
        add ({ 860, 737, 60, 60 }, "Random", "Rolls new genres, a new spot on the meadow and new knob settings. Levels stay.", [this, &p] { p.randomise(); rnd = 6; screen.browser = false; screen.menu = -1; screen.repaint(); });
        add ({ 960, 737, 60, 60 }, "Fill", "Hold it: many more hits for as long as you press.", [&p] { p.setParam ("fill", 1); }, [&p] { p.setParam ("fill", 0); });
        add ({ 1028, 737, 60, 60 }, "On", "Off stops all drums and all MIDI notes.", toggle ("on", "GRAZE"));
        add ({ 30, 878, 60, 34 }, "90 %", "Back to normal size.", [this] { ed.proc.sizePercent = 90; ed.applySize(); screen.message ("SIZE", "90%"); });
        add ({ 92, 878, 32, 34 }, "Smaller", "Smaller window.", [this] { ed.stepSize (-1); }); add ({ 124, 878, 32, 34 }, "Bigger", "Bigger window.", [this] { ed.stepSize (1); });
        add ({ 850, 26, 230, 66 }, "GRAZE " JucePlugin_VersionString, "GRAZE " JucePlugin_VersionString, {}); badge = presses.getLast();
        const char* looks[] = { "Metal", "Wood", "Cowhide" };
        for (int i = 0; i < 3; ++i) add ({ 547 + 32 * i, 878, 32, 34 }, looks[i], looks[i], [this, i] { ed.setLook (i + 1); });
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
        g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (30, 500, 1060, 360));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        const Rectangle<float> all (0, 0, W, H);
        g.drawImage (shots[ed.proc.look - 1], all);
        if (title) title->draw (g, 1.0f); if (minis) for (int part = 0; part < 2; ++part)   // Zeichen auf den kleinen Tastern: SIZE links, LOOKS in der Mitte
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (part ? Rectangle<int> (540, 868, 200, 50) : Rectangle<int> (80, 868, 120, 50)); minis->draw (g, 1.0f, AffineTransform::translation (part ? 80.0f : 0.0f, 162.0f));
        }
        const Colour black (0xff111111);
        handText (g, "LET THE BEAT WANDER", 40, 84, 27, 0, black);
        if (logo) logo->drawWithin (g, { 878, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        auto on = [this] (const char* id) { return ed.proc.apvts.getRawParameterValue (id)->load() > 0.5f; };
        // Hebel vor der Schrift zeichnen, sonst verdeckt er sie
        if (on ("euclid")) light (g, { 148, 720, 66, 88 }, 1, false, 0);
        if (ed.proc.kitsOn909() * 2 > graze::kLanes) light (g, { 214, 720, 66, 88 }, 1, false, 0);
        for (int i = 0; i < kLevel; ++i) { const auto& k = specs[i]; handText (g, k.label, k.x, i < graze::kLanes ? 614.0f : 827.0f, i <= kLoop || i == kLevel - 1 ? 18.0f : 19.0f, 1, ink, 0.5f); }
        handText (g, "EUCLID", 181, 827, 18, 1, ink, 0.5f); handText (g, "808/909", 247, 827, 17, 1, ink, 0.45f); handText (g, "WANDER", 344, 827, 18, 1, ink, 0.5f); handText (g, "RANDOM", 890, 827, 19, 1, ink, 0.5f); handText (g, "FILL", 990, 827, 19, 1, ink, 0.5f); handText (g, "ON", 1058, 827, 19, 1, ink, 0.5f);
        handText (g, "HITS", 58, 571, 18, 0, ink, 0.5f); handText (g, "LEVEL", 58, 654, 18, 0, ink, 0.5f);
        tag (g, "DRUMS", 34, 515); tag (g, "BEAT", 34, 696); tag (g, "COW WALK", 310, 696); tag (g, "MOOD", 578, 696); tag (g, "LUCK", 844, 696); tag (g, "PLAY", 966, 696);
        handText (g, "SIZE", 88, 895, 22, 2, black, 0.5f); handText (g, "LOOKS", 543, 895, 22, 2, black, 0.5f);

        light (g, { 864, 741, 52, 52 }, rnd > 0 ? 1.0f : 0.0f, true, 9); light (g, { 964, 741, 52, 52 }, on ("fill") ? 1.0f : 0.0f, true, 9); light (g, { 1032, 741, 52, 52 }, on ("on") ? 1.0f : 0.0f, true, 9);
        if (on ("drunk")) light (g, { 316, 739, 56, 56 }, ed.pulse, true, 16);   // WANDER pulsiert, solange die Kuh laeuft
        const auto now = ed.proc.currentSettings();
        for (int l = 0; l < graze::kLanes; ++l) if (now.lane[l]) light (g, { specs[l].x - 9, 519, 18, 18 }, 0.3f + 0.7f * ed.glow[l], true, 9);   // an = glimmt, Schlag = hell
    }
    GrazeEditor& ed; Screen screen; Meter meter; OwnedArray<Knob> knobs; OwnedArray<Press> presses; Press* badge = nullptr;
    Image shots[3], lit; std::unique_ptr<Drawable> title, minis, logo; int rnd = 0; int state = -1;
};

void GrazeEditor::Knob::show()
{
    const auto s = ed.proc.liveSettings(); const graze::Pos p { ed.proc.cowX.load(), ed.proc.cowY.load() };
    String t = String (roundToInt (param.getValue() * 100)) + "%";
    if (index >= kLevel) t = GrazeProcessor::levelText (param.getValue());
    else if (index == kLoop) t = s.loop ? String (graze::kLoopBars[s.loop]) + (s.loop == 1 ? " BAR" : " BARS") : String ("OFF");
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
    setResizable (false, false); applySize(); startTimerHz (30);
    updates.attach (*device, *device->badge, { 43, 125, Screen::width - 6, Screen::height - 6 }, pixelFace(), "graze", "GRAZE", JucePlugin_VersionString);
}
GrazeEditor::~GrazeEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void GrazeEditor::resized() { const auto t = AffineTransform::scale ((float) proc.sizePercent / 100.0f); if (device) device->setTransform (t); }
void GrazeEditor::applySize() { setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); resized(); }
void GrazeEditor::say (const String& a, const String& b) { device->screen.message (a, b); }

void GrazeEditor::stepSize (int dir)
{
    int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i;
    proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + dir)]; applySize();
    device->screen.message ("SIZE", String (proc.sizePercent) + "%");
}
void GrazeEditor::setCows (bool on)
{
    proc.cows = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on); a.saveIfNeeded(); say ("VIEW", on ? "COW" : "HAY");
}
void GrazeEditor::setLook (int l)
{
    proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint();
}

void GrazeEditor::timerCallback()
{
    for (int l = 0; l < graze::kLanes; ++l)
    {
        const float f = proc.flash[(size_t) l].exchange (0.0f), old = glow[l]; glow[l] = jmax (f, glow[l] * 0.78f); if (glow[l] < 0.02f) glow[l] = 0;
        if (std::abs (glow[l] - old) > 0.01f) device->repaint ((int) specs[l].x - 22, 506, 44, 44);
    }
    {
        const bool walking = proc.apvts.getRawParameterValue ("drunk")->load() > 0.5f, moving = walking && proc.playing.load();
        const float p = moving ? 0.8f + 0.2f * std::sin ((float) Time::getMillisecondCounter() / 160.0f) : 0.85f; if (walking && std::abs (p - pulse) > 0.01f) { pulse = p; device->repaint (290, 713, 108, 108); }
    }
    auto bit = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load() > 0.5f ? 1 : 0; };
    if (device->rnd > 0) --device->rnd;
    int st = bit ("drunk") | bit ("euclid") << 1 | bit ("fill") << 2 | bit ("on") << 3 | (device->rnd > 0 ? 16 : 0) | (proc.kitsOn909() * 2 > graze::kLanes ? 32 : 0);
    for (int l = 0; l < graze::kLanes; ++l) st |= bit (("lane" + String (l + 1)).toRawUTF8()) << (6 + l);
    if (st != device->state) { device->state = st; device->repaint (20, 500, 1080, 370); device->screen.setAlpha (bit ("on") ? 1.0f : 0.35f); device->meter.setAlpha (bit ("on") ? 1.0f : 0.35f); }
    for (auto* k : device->knobs) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
    const auto m = proc.modSettings();
    for (int i = 0; i < graze::kLanes; ++i)
    {
        bool on = false; for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], i)) > 0.004f) on = true;
        auto* k = device->knobs[i]; const float o = proc.liveOffset (i); if (on != k->modulated || std::abs (o - k->shown) > 0.002f) { k->modulated = on; k->shown = o; k->repaint(); }
    }
    device->screen.repaint(); device->meter.tick();
}
