// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste, MILK-SHAKE. Aus MOO-BIUS uebernommen, Hinweise aus TRI-MOO.
// Das Geraet ist 960 x 903, die Schublade klappt rechts auf und ist genau so hoch. KnobSpec kann statt eines Parameters eigene Funktionen bedienen (Klangregler fuer eine oder alle Kannen).
#pragma once
#include <BinaryData.h>
#include "CowCore.h"
#include "updatelamp.h"
#include "arrowkeys.h"
#include "hood.h"

namespace cowui
{
using namespace juce;
constexpr int W = 960, DW = 960, MW = 424, MH = 903, gap = 6, foot = 27; constexpr float shrink = 1.0f;   // DW: Geraet bei 100 %, MW x MH: Schublade, foot: Fusszeile von unten
const Colour ink (0xfff3ecfb), black (0xff111111), cream (0xfff6ecd0), mint (0xff7dffe6), teal (0xff2df5d0), pink (0xffff3d8b), rose (0xffff6ba6), roseLight (0xffffa3c8), yellow (0xffffe45c), violet (0xff7a5cff), dark (0xff08061a), pale (0xffc6bbf5), plum (0xff33205f), purple (0xff5b2f9c), night (0xff1b1546);
const int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };

inline Typeface::Ptr timFace()   { static auto t = Typeface::createSystemTypefaceFor (BinaryData::Tim_ttf, BinaryData::Tim_ttfSize); return t; }
inline Typeface::Ptr pixelFace() { static auto t = Typeface::createSystemTypefaceFor (BinaryData::VT_ttf, BinaryData::VT_ttfSize); return t; }
inline Font tim (float px)   { return Font (FontOptions (timFace())).withPointHeight (px); }
inline Font pixel (float px) { return Font (FontOptions (pixelFace())).withPointHeight (px); }
inline float widthOf (const Font& f, const String& t) { return GlyphArrangement::getStringWidth (f, t); }

inline void text (Graphics& g, const String& t, float x, float baseline, Colour c, float size, int align = 0)
{
    const auto f = pixel (size); const float w = align ? widthOf (f, t) : 0; g.setFont (f); g.setColour (c);
    g.drawSingleLineText (t, roundToInt (align == 1 ? x - w * 0.5f : align == 2 ? x - w : x), roundToInt (baseline));
}
// Handschrift ist duenn, deshalb mit Kontur. Mittig zur sichtbaren Schrift
inline void handText (Graphics& g, const String& t, float x, float centreY, float size, int align, Colour c, float stroke = 0.6f)
{
    if (const float w = size * .8f * (float) t.length() + 8; ! g.getClipBounds().toFloat().intersects (Rectangle<float> { align == 1 ? x - w * .5f : align == 2 ? x - w : x, centreY - size, w, 2 * size })) return;   // gemalt wird oft nur ein kleines Stueck
    GlyphArrangement a; a.addLineOfText (tim (size), t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds();
    p.applyTransform (AffineTransform::translation (align == 1 ? x - b.getCentreX() : align == 2 ? x - b.getRight() : x - b.getX(), centreY - b.getCentreY()));
    g.setColour (c); g.fillPath (p); g.strokePath (p, PathStrokeType (stroke));
}
inline Image picture (const char* data, int size) { return ImageCache::getFromMemory (data, size); }
inline std::unique_ptr<Drawable> vector (const char* data, int size) { auto xml = parseXML (String::fromUTF8 (data, size)); return xml ? Drawable::createFromSVG (*xml) : nullptr; }

struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; int target; String mapName, tip; float labelX = 0, hw = 0; std::function<float()> get; std::function<void (float)> put; std::function<void (bool)> hold; std::function<void()> reset; int steps = 0; std::function<void (int, bool)> step; std::function<void()> tap; std::function<Colour()> tint; std::function<String()> who; };   // step: Pfeiltaste. tap: Klick ohne Ziehen. tint: Farbe des Zeigers. who: Name in der Meldung, wenn er sich aendern kann. hw > 0: Schieber, fuer MAP ein Rechteck, gezeichnet wird er vom Geraet selbst

class CowEditor;

struct Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d, std::function<void()> u = {}) : down (std::move (d)), up (std::move (u)) { setTitle (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    void mouseUp (const MouseEvent&) override { if (up) up(); }
    std::function<void()> down, up;
};

//==============================================================================
// Display mit Kopfzeile und Preset-Liste
struct Screen : Component, TooltipClient
{
    Screen (CowProcessor& p, int height, int width) : base (p), h (height), w ((float) width) { setMouseCursor (MouseCursor::PointingHandCursor); }
    virtual void paintMain (Graphics&) = 0;
    virtual void clickMain (const MouseEvent&) = 0;
    virtual void tick() {}
    virtual String tipMain (Point<float>) { return {}; }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat();
        if (browser) return p.x > w - 78 && p.y < 38 ? "Back to the beat." : tab (0).contains (p) ? "Your own presets and the ones from friends." : tab (1).contains (p) ? "The presets that come with the cow, sorted by vibe." : bank >= 0 && presetAt (p) >= 0 ? "Click a preset to load it." : "";
        if (p.y < 34 && p.x < nameEnd + 5) return p.x < 26 ? "Previous preset." : p.x < 50 ? "Next preset." : "Opens the preset list. A star means you changed something.";
        return tipMain (p);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff030208)); g.setColour (dark); g.fillRect (3.0f, 3.0f, w - 6, (float) h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3.0f, (float) y, w - 6, 1.0f);
    }
    void header (Graphics& g)
    {
        const String n = base.presetName + (base.dirty ? "*" : ""); text (g, "<", 10, 27, mint, 26); text (g, ">", 32, 27, mint, 26); const float px = jmin (24.0f, 24 * 186 / widthOf (pixel (24), n)); text (g, n, 54, 27, yellow, px); nameEnd = 54 + widthOf (pixel (px), n);   // lange eigene Namen werden kleiner, daneben steht A B C D   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
    }
    // Alle mitgelieferten auf einen Blick, je Bank ein Block. Daneben USER: die eigenen, die zeichnet userpresets.h
    static constexpr int cols = 4; static constexpr float rowH = 19.5f; static Rectangle<float> tab (int i) { return { i ? 300.0f : 236.0f, 8, i ? 62.0f : 58.0f, 26 }; }
    Rectangle<float> cell (int b, int k) const { const float w = (this->w - 24) / cols; return { 14 + (float) (b % cols) * w, 62 + (float) (b / cols) * 164 + (float) k * rowH, w - 8, rowH - 2 }; }   // k -1 ist die Ueberschrift
    int presetAt (Point<float> p) const { for (int b = 0; b < base.numBanks(); ++b) for (int k = 0; k < base.bankSize (b); ++k) if (cell (b, k).expanded (0, 1).contains (p)) return base.bankStart (b) + k; return -1; }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName + (base.dirty ? "*" : ""), 14, 28, yellow, 24); text (g, "CLOSE", w - 16, 28, mint, 22, 2); for (int i = 0; i < 2; ++i) { const auto t = tab (i); const bool on = (bank < 0) == (i == 0); g.setColour (on ? purple : night); g.fillRoundedRectangle (t, 5); text (g, i ? "VIBES" : "USER", t.getCentreX(), 27, on ? Colours::white : i ? rose : yellow, 21, 1); }
        if (bank < 0) return; const int now = base.user.active ? -1 : base.presetIndex;
        for (int b = 0; b < base.numBanks(); ++b)
        {
            text (g, base.bankName (b), cell (b, -1).getX() + 5, cell (b, -1).getBottom() - 3, rose, 21); for (int k = 0; k < base.bankSize (b); ++k) { const auto r = cell (b, k); const int i = base.bankStart (b) + k; const bool on = i == now && base.presetTitle (i) == base.presetName; if (on) { g.setColour (pink); g.fillRect (r); } text (g, base.presetTitle (i), r.getX() + 5, r.getBottom() - 3, on ? dark : mint, 19); }
        }
    }
    // Pfeiltasten in der offenen Liste: hoch und runter ein Preset, links und rechts der Nachbarblock auf derselben Zeile, mit Shift ein ganzer Block.
    // USER liegt zwischen dem letzten und dem ersten und wird uebersprungen, solange es leer ist. In USER laufen die Pfeile durch dessen Zeilen und Spalten
    void go (int dx, int dy, bool whole)
    {
        base.user.refresh(); const int mine = (int) base.user.entries().size(), all = base.numPresets(), d = dx + dy;
        auto user = [&] (int i) { base.watch(); if (! base.user.loadEntry (i)) return; base.watched(); bank = -1; if (turnUser) turnUser(); }; auto ours = [&] (int i) { base.loadPreset (i); bank = 0; if (browsing) browsing(); };
        if (bank < 0)
        {
            const int me = base.user.current(); if (mine == 0) ours (d > 0 ? 0 : all - 1); else if (me < 0) user (d > 0 ? 0 : mine - 1); else { const int to = whole ? (d > 0 ? mine : -1) : me + dx + dy * userCols; if (to >= mine) ours (0); else if (to < 0) ours (all - 1); else user (to); }
        }
        else if (base.user.active) ours (d > 0 ? 0 : all - 1);
        else
        {
            const int i = base.presetIndex, b = base.bankOf (i), n = base.numBanks(); if (dy != 0 && ! whole) { if (i + dy < 0 || i + dy >= all) { if (mine) user (dy < 0 ? mine - 1 : 0); else ours (dy < 0 ? all - 1 : 0); } else ours (i + dy); }
            else { const int to = b + d; if (to < 0 || to >= n) { if (mine) user (to < 0 ? mine - 1 : 0); else ours (base.bankStart (to < 0 ? n - 1 : 0) + (whole ? 0 : i - base.bankStart (b))); } else ours (base.bankStart (to) + (whole ? 0 : jmin (i - base.bankStart (b), base.bankSize (to) - 1))); }
        }
        repaint();
    }
    int userCols = 4; std::function<void()> turnUser, focus;
    void mouseDown (const MouseEvent& e) override { pressedAt (e); if (browser && focus) focus(); }
    void pressedAt (const MouseEvent& e)
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < nameEnd + 5) { if (p.x < 26) base.stepPreset (-1); else if (p.x < 50) base.stepPreset (1); else { browser = true; bank = base.user.active ? -1 : 0; } repaint(); if (browsing) browsing(); return; }
            clickMain (e); return;
        }
        if (p.x > w - 78 && p.y < 38) browser = false; else if (tab (0).expanded (2, 6).contains (p)) bank = -1; else if (tab (1).expanded (2, 6).contains (p)) bank = 0; else if (bank >= 0) if (const int i = presetAt (p); i >= 0) base.loadPreset (i);
        repaint(); if (browsing) browsing();
    }
    CowProcessor& base; int h; float w; bool browser = false; int bank = 0; std::function<void()> browsing; float nameEnd = 200;   // bank -1: USER
};

//==============================================================================
class CowEditor : public AudioProcessorEditor, public copycow::PresetDrop, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (CowProcessor& p, int height, String name, String motto, Pictures pics, Pictures drawerPics, String prefsName);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;
    bool keyPressed (const KeyPress& k) override; bool listKeys = false;

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}
    virtual void presetChanged() {}                 // ein eigenes Preset wurde geladen, gespeichert oder geloescht
    virtual int screenTarget (Point<float>) const { return -1; }   // bei MAP: worauf ein Klick ins Display zeigt
    virtual std::vector<Rectangle<float>> screenAreas (int) const { return {}; }   // und wo dieses Ziel im Display liegt

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void place (Component&, Rectangle<int>);      // eigene Teile auf dem Geraet
    Press* addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {}, std::function<void()> up = {});
    void finish();                                 // nach allen Reglern aufrufen
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    virtual void say (const String& a, const String& b) = 0;   // kurze Meldung
    void toggle (const String& id, const String& name) { const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); proc.dirty = true; say (name, on ? "OFF" : "ON"); }
    void setMapping (int slot); void assign (int target, bool add); void clearSlot (int slot);
    void setCows (bool); void setLook (int); void stepSize (int); void applySize(); void toggleDrawer(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device; struct Drawer; struct MapLayer;
    CowProcessor& proc; const int H; const String title, motto, prefsName; Pictures pics, drawerPics; std::vector<KnobSpec> specs; int mapping = -1, turning = -1, closedSize = 0, autoSize = 0, fitting = 0, state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Drawer> drawer; std::unique_ptr<MapLayer> mapLayer; std::unique_ptr<Screen> screen; std::unique_ptr<copycow::UserPresetsUi> userUi; int screenY = 130; Press* badge = nullptr;
    struct TipLook : LookAndFeel_V4   // Hinweise in Displayfarben, bleiben im Fenster
    {
        static TextLayout layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), Colour (0xff7ffbe0)); TextLayout l; l.createLayout (a, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (Colour (0xff08061a)); g.setColour (Colour (0xff7ffbe0)); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 }; copycow::ArrowKeys arrows;
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = prefsName; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
};
} // namespace cowui
