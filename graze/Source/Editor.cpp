#include "Editor.h"
#include <BinaryData.h>

using namespace juce;
using graze::kLanes;

namespace
{
constexpr int W = 960, H = 856;
struct KnobSpec { const char* label; float x, y, r; };
const KnobSpec specs[19] = { { "KICK", 70, 576, 24 }, { "SNARE", 125, 576, 24 }, { "LO TOM", 194, 576, 24 }, { "MID TOM", 249, 576, 24 }, { "HI TOM", 304, 576, 24 }, { "RIM", 373, 576, 24 }, { "CLAP", 428, 576, 24 }, { "CL HAT", 497, 576, 24 }, { "OP HAT", 552, 576, 24 }, { "CRASH", 621, 576, 24 }, { "RIDE", 676, 576, 24 },
                             { "CHAOS", 84, 706, 28 }, { "SWING", 156, 706, 28 }, { "DRUNK", 660, 706, 38 }, { "STEPS", 228, 706, 28 }, { "HUMAN", 300, 706, 28 },
                             { "RANGE", 744, 706, 28 }, { "SPEED", 812, 706, 28 }, { "LOOP", 880, 706, 28 } };
constexpr int kSteps = 14, kLoop = 18, kKnobs = 19;   // Reihenfolge wie knobIds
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
        if (index <= graze::kSwing && modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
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
struct GrazeEditor::Device : Component
{
    explicit Device (GrazeEditor& e) : ed (e), screen (e)
    {
        setOpaque (true);
        shots[0] = picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize); shots[1] = picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize); shots[2] = picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize);
        lit = picture (BinaryData::an_jpg, BinaryData::an_jpgSize);
        title = vector (BinaryData::tb_svg, BinaryData::tb_svgSize); minis = vector (BinaryData::mi_svg, BinaryData::mi_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        addAndMakeVisible (screen); screen.setBounds (40, 122, 880, Screen::height);
        for (int i = 0; i < kKnobs; ++i) { auto* k = knobs.add (new Knob (e, i)); addAndMakeVisible (k); const auto& s = specs[i]; k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
        auto& p = e.proc;
        auto toggle = [&p, this] (const char* id, const char* name) { return [&p, this, id, name] { const bool on = p.apvts.getRawParameterValue (id)->load() > 0.5f; p.setParam (id, on ? 0.0f : 1.0f); if (String (id) != "on") p.dirty = true; screen.message (name, on ? "OFF" : "ON"); }; };
        add ({ 538, 668, 72, 72 }, "Wander", toggle ("drunk", "WANDER")); add ({ 342, 666, 72, 88 }, "Euclid", [this, &p] { screen.menu = -1; const bool on = p.currentSettings().euclid; p.setParam ("euclid", on ? 0.0f : 1.0f); p.dirty = true; screen.message ("EUCLID", on ? "OFF" : "ON"); });
        add ({ 420, 666, 72, 88 }, "808 / 909 for all channels", [this, &p] { const bool nine = p.kitsOn909() * 2 > graze::kLanes; for (int l = 0; l < graze::kLanes; ++l) p.setParam ("kit" + String (l + 1), nine ? 0.0f : 1.0f); p.dirty = true; screen.message ("KIT", nine ? "808" : "909"); });
        for (int i = 0; i < graze::kLanes; ++i) add ({ (int) specs[i].x - 14, 516, 28, 28 }, String (graze::kLaneNames[i]) + " on/off", [this, i] { screen.toggleLane (i); });
        add ({ 717, 541, 66, 66 }, "Random", [this, &p] { p.randomise(); rnd = 6; screen.browser = false; screen.menu = -1; screen.repaint(); });
        add ({ 785, 541, 66, 66 }, "Fill", [&p] { p.setParam ("fill", 1); }, [&p] { p.setParam ("fill", 0); });
        add ({ 853, 541, 66, 66 }, "On", toggle ("on", "GRAZE"));
        add ({ 30, 806, 60, 34 }, "90 %", [this] { ed.proc.sizePercent = 90; ed.applySize(); screen.message ("SIZE", "90%"); });
        add ({ 92, 806, 32, 34 }, "Smaller", [this] { ed.stepSize (-1); }); add ({ 124, 806, 32, 34 }, "Bigger", [this] { ed.stepSize (1); });
        add ({ 690, 26, 230, 66 }, "GRAZE " JucePlugin_VersionString, {}); badge = presses.getLast();
        add ({ 872, 790, 56, 66 }, "MILK-SHAKE", [this] { ed.toggleDrawer(); });
        const char* looks[] = { "Metal", "Wood", "Cowhide" };
        for (int i = 0; i < 3; ++i) add ({ 467 + 32 * i, 806, 32, 34 }, looks[i], [this, i] { ed.setLook (i + 1); });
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
        g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (30, 500, 900, 300));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality);
        const Rectangle<float> all (0, 0, W, H);
        g.drawImage (shots[ed.proc.look - 1], all);
        if (title) title->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f, AffineTransform::translation (0, 90));
        const Colour black (0xff111111);
        handText (g, "LET THE BEAT WANDER", 40, 84, 27, 0, black);
        if (logo) logo->drawWithin (g, { 718, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        auto on = [this] (const char* id) { return ed.proc.apvts.getRawParameterValue (id)->load() > 0.5f; };
        // Hebel vor der Schrift zeichnen, sonst verdeckt er sie
        if (on ("euclid")) light (g, { 342, 666, 72, 88 }, 1, false, 0);
        if (ed.proc.kitsOn909() * 2 > graze::kLanes) light (g, { 420, 666, 72, 88 }, 1, false, 0);
        for (int i = 0; i < kKnobs; ++i) { const auto& k = specs[i]; handText (g, k.label, k.x, i < graze::kLanes ? 623.0f : k.r > 35 ? 764.0f : 757.0f, i < graze::kLanes ? 15.0f : k.r > 35 ? 23.0f : 20.0f, 1, ink, i < graze::kLanes ? 0.45f : 0.6f); }
        handText (g, "RANDOM", 750, 627, 19, 1, ink); handText (g, "FILL", 818, 627, 19, 1, ink); handText (g, "ON", 886, 627, 19, 1, ink); handText (g, "EUCLID", 378, 766, 17, 1, ink, 0.5f); handText (g, "808/909", 449, 766, 15, 1, ink, 0.45f); handText (g, "WANDER", 574, 757, 19, 1, ink);
        handText (g, "SIZE", 88, 823, 22, 2, black, 0.5f); handText (g, "LOOKS", 463, 823, 22, 2, black, 0.5f); handText (g, "MOD", 868, 823, 22, 2, black, 0.5f);
        g.setOpacity (1.0f); g.drawImage (ed.proc.modOpen ? leverDown : leverUp, Rectangle<float> (872, 790, 56, 66));

        light (g, { 721, 545, 58, 58 }, rnd > 0 ? 1.0f : 0.0f, true, 11); light (g, { 789, 545, 58, 58 }, on ("fill") ? 1.0f : 0.0f, true, 11); light (g, { 857, 545, 58, 58 }, on ("on") ? 1.0f : 0.0f, true, 11);
        if (on ("drunk")) light (g, { 542, 672, 64, 64 }, ed.pulse, true, 18);   // WANDER pulsiert, solange die Kuh laeuft
        const auto now = ed.proc.currentSettings();
        for (int l = 0; l < graze::kLanes; ++l) if (now.lane[l]) light (g, { specs[l].x - 9, 521, 18, 18 }, 0.3f + 0.7f * ed.glow[l], true, 9);   // an = glimmt, Schlag = hell
    }
    GrazeEditor& ed; Screen screen; OwnedArray<Knob> knobs; OwnedArray<Press> presses; Press* badge = nullptr;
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
        if (t <= graze::kSwing) { const auto& s = specs[t]; const float r = s.r + 2; p.addEllipse (s.x - r, s.y - r, 2 * r, 2 * r); }
        else if (t == graze::kCowX) p.addRoundedRectangle (58, 321, 382, 129, 5);
        else p.addRoundedRectangle (58, 188, 382, 129, 5);
        return p;
    }
    int find (Point<float> q) const
    {
        for (int t = 0; t <= graze::kSwing; ++t) if (q.getDistanceFrom ({ specs[t].x, specs[t].y }) <= specs[t].r + 4) return t;
        for (int t = graze::kCowX; t <= graze::kCowY; ++t) if (zone (t).contains (q)) return t;
        return -1;
    }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return;
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (0, 0, W, H); for (int t = 0; t <= graze::kSwing; ++t) shade.addPath (zone (t)); shade.addRectangle (40, 122, 880, Screen::height);
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade);
        const auto m = ed.proc.modSettings();
        for (int t = 0; t < graze::kOwnTargets; ++t)
        {
            const auto p = zone (t); const Colour c = std::abs (milkshake::amount (m.slot[ed.mapping], t)) > 0.004f ? yellow : Colour (0xff2df5d0);
            if (t == over) { g.setColour (c.withAlpha (0.2f)); g.fillPath (p); }
            g.setColour (c.withAlpha (0.3f)); g.strokePath (p, PathStrokeType (8)); g.setColour (c); g.strokePath (p, PathStrokeType (t == over ? 4.0f : 2.5f));
            if (t > graze::kSwing) { const auto b = p.getBounds(); g.setColour (dark.withAlpha (0.85f)); g.fillRect (b.getCentreX() - 34, b.getCentreY() - 13, 68.0f, 24.0f); text (g, graze::kTargetNames[t], b.getCentreX(), b.getCentreY() + 6, c, 22, 1); }
        }
        g.setColour (Colour (0xff33205f)); g.fillRect (448, 456, 468, 26);
        const String n = "MOD " + String (ed.mapping + 1); text (g, n, 456, 475, yellow, 19);
        text (g, over < 0 ? "KNOB OR MEADOW" : graze::kTargetNames[over], 464 + widthOf (pixel (19), n), 475, mint, 19); text (g, "SHIFT ADDS   ESC CANCELS", 910, 475, rose, 18, 2);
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
    if (index == kLoop) t = s.loop ? String (graze::kLoopBars[s.loop]) + (s.loop == 1 ? " BAR" : " BARS") : String ("OFF");
    else if (index == kSteps) t = String (s.steps) + "/16"; else if (index == graze::kSwing) t = String (roundToInt (50 + s.swing * 25)) + "%";
    else if (s.euclid && index < graze::kLanes) t = String (graze::euclidHits (s, p, index)) + "/" + String (graze::laneLength (s, p, index));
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
    updates.attach (*device, *device->badge, { 43, 125, 874, Screen::height - 6 }, pixelFace(), "graze", "GRAZE", JucePlugin_VersionString);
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
    for (int l = 0; l < graze::kLanes; ++l)
    {
        const float f = proc.flash[(size_t) l].exchange (0.0f), old = glow[l]; glow[l] = jmax (f, glow[l] * 0.78f); if (glow[l] < 0.02f) glow[l] = 0;
        if (std::abs (glow[l] - old) > 0.01f) device->repaint ((int) specs[l].x - 22, 508, 44, 44);
    }
    {
        const bool walking = proc.apvts.getRawParameterValue ("drunk")->load() > 0.5f, moving = walking && proc.playing.load();
        const float p = moving ? 0.8f + 0.2f * std::sin ((float) Time::getMillisecondCounter() / 160.0f) : 0.85f; if (walking && std::abs (p - pulse) > 0.01f) { pulse = p; device->repaint (520, 650, 108, 108); }
    }
    auto bit = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load() > 0.5f ? 1 : 0; };
    if (device->rnd > 0) --device->rnd;
    int st = bit ("drunk") | bit ("euclid") << 1 | bit ("fill") << 2 | bit ("on") << 3 | (device->rnd > 0 ? 16 : 0) | (proc.kitsOn909() * 2 > graze::kLanes ? 32 : 0);
    for (int l = 0; l < graze::kLanes; ++l) st |= bit (("lane" + String (l + 1)).toRawUTF8()) << (6 + l);
    if (st != device->state) { device->state = st; device->repaint (20, 500, 920, 294); device->screen.setAlpha (bit ("on") ? 1.0f : 0.35f); }
    for (auto* k : device->knobs) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
    const auto m = proc.modSettings();
    for (int i = 0; i <= graze::kSwing; ++i)
    {
        bool on = false; for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], i)) > 0.004f) on = true;
        auto* k = device->knobs[i]; const float o = proc.liveOffset (i); if (on != k->modulated || std::abs (o - k->shown) > 0.002f) { k->modulated = on; k->shown = o; k->repaint(); }
    }
    drawer->tick(); device->screen.repaint();
}
