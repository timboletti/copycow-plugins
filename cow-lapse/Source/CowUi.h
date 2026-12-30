// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste, MILK-SHAKE. Aus DEJA-MOO uebernommen. Neu hier: dunkle Gehaeuse mit weisser Schrift, pinke Taster und Schieber (box) neben den Drehreglern. Masse bei 100 %.
#pragma once
#include <BinaryData.h>
#include "arrowkeys.h"
#include "CowCore.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1064, DW = W, SW = 880, MW = 424, MH = 934, gap = 6;   // SW: Breite des grossen Displays, MW x MH: Schublade rechts
const Colour ink (0xffffffff), neon (0xffff2d8e), black (0xff111111), cream (0xfff6ecd0), mint (0xff7dffe6), teal (0xff2df5d0), pink (0xffff3d8b), rose (0xffff6ba6), yellow (0xffffe45c), violet (0xffff2d8e), dark (0xff060608), pale (0xffb3a6ea), plum (0xff34142a), purple (0xff8f1d55), night (0xff1b1546);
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
    GlyphArrangement a; a.addLineOfText (tim (size), t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds();
    p.applyTransform (AffineTransform::translation (align == 1 ? x - b.getCentreX() : align == 2 ? x - b.getRight() : x - b.getX(), centreY - b.getCentreY()));
    g.setColour (c); g.fillPath (p); g.strokePath (p, PathStrokeType (stroke));
}
// Auf den hellen Platten: weiche dunkle Kante, damit weisse Schrift lesbar bleibt
inline void plateText (Graphics& g, const String& t, float x, float y, float size, int align, Colour c, float stroke = 0.6f) { handText (g, t, x + 0.8f, y + 1.2f, size, align, Colours::black.withAlpha (0.55f), stroke + 0.4f); handText (g, t, x, y, size, align, c, stroke); }
inline Image picture (const char* data, int size) { return ImageCache::getFromMemory (data, size); }
// Display und Schublade malen ihr Feld ganz zu. Darunter muss das Gehaeuse nicht 30-mal pro Sekunde neu gerechnet werden
constexpr int covered = 4, inner = 6;   // so weit innen ist ein Feld sicher bedeckt, so weit innen wird es laufend neu gezeichnet
// Alles, was am Gehaeuse steht, einmal in der Aufloesung des Bildschirms. Danach wird nur noch kopiert
struct Backdrop
{
    void clear() { image = {}; }
    template <class Draw> void paint (Graphics& g, int w, int h, Draw draw)
    {
        const float sc = jlimit (0.25f, 4.0f, g.getInternalContext().getPhysicalPixelScaleFactor());
        if (! image.isValid() || std::abs (sc - scale) > 1.0e-4f) { scale = sc; image = Image (Image::RGB, (int) std::ceil ((float) w * sc), (int) std::ceil ((float) h * sc), true); Graphics q (image); q.addTransform (AffineTransform::scale (sc)); draw (q); }
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); g.drawImageTransformed (image, AffineTransform::scale (1 / scale));
    }
    Image image; float scale = 0;
};
inline std::unique_ptr<Drawable> vector (const char* data, int size) { auto xml = parseXML (String::fromUTF8 (data, size)); return xml ? Drawable::createFromSVG (*xml) : nullptr; }

struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; int target; String mapName; Rectangle<float> box {}; Colour tint { 0xffff2d8e }; String name; };

class CowEditor;

struct Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d) : down (std::move (d)) { setTitle (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    std::function<void()> down;
};

//==============================================================================
// Display mit Kopfzeile und Preset-Liste
struct Screen : Component
{
    Screen (CowProcessor& p, int height) : base (p), h (height) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }
    virtual void paintMain (Graphics&) = 0;
    virtual void clickMain (const MouseEvent&) = 0;
    virtual void tick() {}
    virtual int64 look() { return ++frames; }       // gleiche Zahl: am Bild hat sich nichts geaendert
    int64 frames = 0, seenLook = -1;
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, SW - 6, h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3, y, SW - 6, 1);
    }
    void header (Graphics& g, float right, const String& idle)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); text (g, "<", 14, 28, mint, 24); text (g, n, 34, 28, yellow, 24); text (g, ">", 44 + widthOf (pixel (24), n), 28, mint, 24);
        nameEnd = 40 + widthOf (pixel (24), n);
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, right, 28, mint, 24, 2); text (g, msgA, right - 10 - widthOf (pixel (24), msgB), 28, rose, 24, 2); } else text (g, idle, right, 28, pale, 22, 2);
    }
    static constexpr int cols = 4; static constexpr float rowH = 20, listX = 112, listW = SW - 124; int rows() const { return (h - 46) / (int) rowH; } int pages() const { return (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols); }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName, 14, 28, yellow, 24); text (g, String (base.presetIndex + 1) + "/" + String (base.numPresets()), 330, 28, rose, 20); text (g, "CLOSE", SW - 18, 28, mint, 22, 2);
        if (pages() > 1) { text (g, "<", 640, 28, mint, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), 712, 28, pale, 20, 1); text (g, ">", 774, 28, mint, 24); }
        const float bh = (float) (h - 46) / (float) base.numBanks();
        for (int i = 0; i < base.numBanks(); ++i) { const float y = 38 + (float) i * bh; if (i == bank) { g.setColour (purple); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, base.bankName (i), 16, y + bh * 0.5f + 5.5f, i == bank ? Colours::white : rose, jmin (19.0f, bh)); }
        const float w = listW / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= base.bankSize (bank)) break; const int i = base.bankStart (bank) + q; const float x = listX + (float) (k % cols) * w, y = 38 + (float) (k / cols) * rowH; const bool on = i == base.presetIndex;
            if (on) { g.setColour (pink); g.fillRect (x, y, w - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 14.5f, on ? dark : mint, 19);
        }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < nameEnd + 24) { if (p.x < 28) base.loadPreset (base.presetIndex - 1); else if (p.x > nameEnd) base.loadPreset (base.presetIndex + 1); else { browser = true; bank = base.bankOf (base.presetIndex); page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > SW - 90) browser = false; else if (pages() < 2) {} else if (p.x > 625 && p.x < 665) page = (page + pages() - 1) % pages(); else if (p.x > 755) page = (page + 1) % pages(); repaint(); return; }
        if (p.x < listX - 6) { bank = jlimit (0, base.numBanks() - 1, (int) ((p.y - 38) / ((float) (h - 46) / (float) base.numBanks()))); page = 0; }
        else { const int c = (int) ((p.x - listX) / (listW / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) base.loadPreset (base.bankStart (bank) + q); }
        repaint();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    CowProcessor& base; int h; bool browser = false; int bank = 0, page = 0; float nameEnd = 200; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
};

//==============================================================================
class CowEditor : public AudioProcessorEditor, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (CowProcessor& p, int height, String name, String motto, Pictures pics, Pictures drawerPics, String prefsName);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;
    bool keyPressed (const KeyPress& k) override { if (mapping >= 0 && k == KeyPress::escapeKey) { setMapping (-1); return true; } return false; }

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}
    virtual float knobStep (int) const { return 0.01f; }   // Schritt der Pfeiltasten, 0 bis 1

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {}); void place (Component&, Rectangle<int>);
    void finish();                                 // nach allen Reglern aufrufen
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void toggle (const String& id, const String& name) { const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); if (id != "on") proc.dirty = true; say (name, on ? "OFF" : "ON"); }
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setMapping (int slot); void assign (int target, bool add); void clearSlot (int);
    void tag (Graphics&, const String&, float x, float y); void setLook (int); void stepSize (int); void applySize(); void toggleDrawer(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device; struct Drawer; struct MapLayer;
    CowProcessor& proc; const int H; const String title, motto, prefsName; Pictures pics, drawerPics; std::vector<KnobSpec> specs; int mapping = -1, closedSize = 0, autoSize = 0, fitting = 0, state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Drawer> drawer; std::unique_ptr<MapLayer> mapLayer; std::unique_ptr<Screen> screen; std::vector<Component*> covers; int screenY = 130; Press* badge = nullptr;
    struct TipLook : LookAndFeel_V4   // Hinweise in Displayfarben, bleiben im Fenster
    {
        static TextLayout layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), Colour (0xffeef2ff)); TextLayout l; l.createLayout (a, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (dark); g.setColour (neon); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 };
    copycow::ArrowKeys arrows;
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = prefsName; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
};
} // namespace cowui
