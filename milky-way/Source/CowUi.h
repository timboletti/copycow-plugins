// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste, MILK-SHAKE. Aus COW-RUS 1.4.0 uebernommen.
// Masse bei 100 %, 1264 breit. Die Schublade klappt rechts auf und ist genau so hoch wie das Geraet.
#pragma once
#include <BinaryData.h>
#include "CowCore.h"
#include "arrowkeys.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1264, MW = 424, MH = 899, gap = 6;   // MW x MH: Schublade
const Colour ink (0xff14110f), black (0xff111111), cream (0xfff6ecd0), mint (0xff7dffe6), teal (0xff2df5d0), pink (0xffff3d8b), rose (0xffff6ba6), yellow (0xffffe45c), violet (0xff7a5cff), dark (0xff08061a), pale (0xffb3a6ea), plum (0xff33205f), purple (0xff5b2f9c), night (0xff1b1546);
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
inline Image picture (const char* data, int size) { return ImageCache::getFromMemory (data, size); }
inline std::unique_ptr<Drawable> vector (const char* data, int size) { auto xml = parseXML (String::fromUTF8 (data, size)); return xml ? Drawable::createFromSVG (*xml) : nullptr; }

inline Colour inkFor (int look) { return look == 2 ? Colours::white : black; }   // dunkles Holz: weisse Schrift
struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; int target; String mapName, tip; float labelX = 0, hw = 0; };   // hw > 0: Schieber, fuer MAP ein Rechteck, gezeichnet wird er vom Geraet selbst

class CowEditor;

struct Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d, std::function<void()> u = {}) : down (std::move (d)), up (std::move (u)) { setTitle (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    void mouseUp (const MouseEvent&) override { if (up) up(); }
    std::function<void()> down, up;
};

inline void scanlines (Graphics& g, float w, float h, float dim) { RectangleList<float> all; for (float y = 3; y < h - 3; y += 3) all.addWithoutMerging ({ 3.0f, y, w - 6, 1.0f }); g.setColour (Colours::black.withAlpha (dim)); g.fillRectList (all); }

//==============================================================================
// Haelt ein Bild fertig in der Groesse des Bildschirms bereit. Das Geraetefoto bei jedem Bild neu zu verkleinern, hat fast einen ganzen Kern gekostet
struct Ready
{
    void stale (Rectangle<int> r) { old.add (r); }
    template <typename Draw> void paint (Graphics& g, int w, int h, Draw&& draw)
    {
        const float z = jmax (0.1f, g.getInternalContext().getPhysicalPixelScaleFactor()); const int iw = (int) std::ceil ((float) w * z), ih = (int) std::ceil ((float) h * z);
        if (! image.isValid() || iw != image.getWidth() || ih != image.getHeight() || std::abs (z - scale) > 1.0e-4f) { image = Image (Image::RGB, iw, ih, true); scale = z; old = Rectangle<int> (w, h); }
        if (! old.isEmpty()) { Graphics q (image); q.addTransform (AffineTransform::scale (z)); q.reduceClipRegion (old); draw (q); old.clear(); }
        g.setImageResamplingQuality (Graphics::lowResamplingQuality); g.setOpacity (1.0f); g.drawImageTransformed (image, AffineTransform::scale (1 / scale));
    }
    Image image; float scale = 0; RectangleList<int> old;
};

//==============================================================================
// Display mit Kopfzeile und Preset-Liste
struct Screen : Component, TooltipClient
{
    Screen (CowProcessor& p, int height, int width = 880) : base (p), h (height), w ((float) width) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }
    virtual void paintMain (Graphics&) = 0;
    virtual void paintGround (Graphics&) {}        // was sich nie bewegt, wird nur einmal gezeichnet
    virtual int groundKey() const { return 0; }    // anderer Wert: neu zeichnen
    virtual void clickMain (const MouseEvent&) = 0;
    virtual void tick() {}
    virtual int pace() const { return 1; }         // jedes wievielte Bild neu gezeichnet wird. Wo sich wenig bewegt, reichen weniger
    void refresh() { repaint (getLocalBounds().reduced (3)); }
    virtual String tipMain (Point<float>) { return {}; }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat();
        if (browser) return p.y < 36 ? (p.x > w - 90 ? "Back to the cow." : "") : p.x < listX - 6 ? "Pick a group." : "Click a preset to load it.";
        if (p.y < 34 && p.x < nameEnd + 5) return p.x < 26 ? "Previous preset." : p.x < 50 ? "Next preset." : "Opens the preset list. A star means you changed something.";
        return tipMain (p);
    }
    void paint (Graphics& g) override
    {
        g.reduceClipRegion (3, 3, (int) w - 6, h - 6); if (const int key = browser ? -1 : groundKey(); key != groundWas) { groundWas = key; ground.stale (getLocalBounds()); } ground.paint (g, (int) w, h, [this] (Graphics& q) { q.fillAll (dark); if (! browser) paintGround (q); }); if (browser) paintBrowser (g); else paintMain (g);
        scanlines (g, w, (float) h, browser ? 0.2f : 0.3f);
    }
    void header (Graphics& g, float right, const String& idle, Colour c)
    {
        const String n = base.presetName + (base.dirty ? "*" : ""); text (g, "<", 10, 27, mint, 26); text (g, ">", 32, 27, mint, 26); text (g, n, 54, 27, yellow, 24); nameEnd = 54 + widthOf (pixel (24), n);   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, right, 27, mint, 24, 2); text (g, msgA, right - 10 - widthOf (pixel (24), msgB), 27, rose, 24, 2); } else text (g, idle, right, 27, c, 20, 2);
    }
    static constexpr int cols = 4; static constexpr float rowH = 20, listX = 112; float listW() const { return w - 124; } int rows() const { return (h - 46) / (int) rowH; } int pages() const { return (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols); }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName, 14, 28, yellow, 24); text (g, (base.isPreset (base.presetIndex) ? String (base.presetIndex + 1) + "/" : String()) + String (base.numPresets()), 330, 28, rose, 20); text (g, "CLOSE", w - 18, 28, mint, 22, 2);
        if (pages() > 1) { text (g, "<", w - 240, 28, mint, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), w - 168, 28, pale, 20, 1); text (g, ">", w - 106, 28, mint, 24); }
        const float bh = (float) (h - 46) / (float) base.numBanks();
        for (int i = 0; i < base.numBanks(); ++i) { const float y = 38 + (float) i * bh; if (i == bank) { g.setColour (purple); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, base.bankName (i), 16, y + bh * 0.5f + 5.5f, i == bank ? Colours::white : rose, jmin (19.0f, bh)); }
        const float cw = listW() / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= base.bankSize (bank)) break; const int i = base.bankStart (bank) + q; const float x = listX + (float) (k % cols) * cw, y = 38 + (float) (k / cols) * rowH; const bool on = base.isPreset (i);
            if (on) { g.setColour (pink); g.fillRect (x, y, cw - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 14.5f, on ? dark : mint, 19);
        }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < nameEnd + 5) { if (p.x < 26) base.loadPreset (base.presetIndex - 1); else if (p.x < 50) base.loadPreset (base.presetIndex + 1); else { browser = true; bank = base.bankOf (base.presetIndex); page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > w - 90) browser = false; else if (pages() < 2) {} else if (p.x > w - 255 && p.x < w - 215) page = (page + pages() - 1) % pages(); else if (p.x > w - 125) page = (page + 1) % pages(); repaint(); return; }
        if (p.x < listX - 6) { bank = jlimit (0, base.numBanks() - 1, (int) ((p.y - 38) / ((float) (h - 46) / (float) base.numBanks()))); page = 0; }
        else { const int c = (int) ((p.x - listX) / (listW() / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) base.loadPreset (base.bankStart (bank) + q); }
        repaint();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    Ready ground; int groundWas = -2; CowProcessor& base; int h; float w; bool browser = false; int bank = 0, page = 0; float nameEnd = 200; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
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

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void place (Component&, Rectangle<int>);      // eigene Teile auf dem Geraet
    Press* addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {}, std::function<void()> up = {});
    void finish();                                 // nach allen Reglern aufrufen
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void say (const String& a, const String& b) { screen->message (a, b); }   // kurze Meldung
    void toggle (const String& id, const String& name) { const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); if (id != "on") proc.dirty = true; say (name, on ? "OFF" : "ON"); }
    void setMapping (int slot); void assign (int target, bool add); void clearSlot (int slot);
    void setLook (int); void setCows (bool); void tag (Graphics&, const String&, float x, float y); void stepSize (int); void applySize(); void toggleDrawer(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device; struct Drawer; struct MapLayer;
    CowProcessor& proc; const int H; const String title, motto, prefsName; Pictures pics, drawerPics; std::vector<KnobSpec> specs; int mapping = -1, closedSize = 0, autoSize = 0, fitting = 0, state = -1, flash = 0, frame = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Drawer> drawer; std::unique_ptr<MapLayer> mapLayer; std::unique_ptr<Screen> screen; int screenY = 130; Press* badge = nullptr;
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
