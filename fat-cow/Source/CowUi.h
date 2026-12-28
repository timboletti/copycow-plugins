// Gemeinsame Oberflaeche von FAT-COW und MAD-COW: Geraet, Regler, Fusszeile, Preset-Liste, MILK-SHAKE. Masse bei 100 %, 960 breit.
#pragma once
#include <BinaryData.h>
#include "CowCore.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 960, MW = 424, MH = 885, gap = 6, SW = 804;   // SW: Breite des Displays, rechts daneben der Pegel.   // MW, MH: Schublade rechts, wird auf die Hoehe des Geraets gebracht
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

struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; int target; String mapName; std::function<String()> tip = {}; };

class CowEditor;

struct Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d) : down (std::move (d)) { setTitle (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    std::function<void()> down;
};

//==============================================================================
// Display mit Kopfzeile und Preset-Liste
struct Screen : Component, TooltipClient
{
    Screen (CowProcessor& p, int height) : base (p), h (height) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }
    virtual void paintMain (Graphics&) = 0;
    virtual void clickMain (const MouseEvent&) = 0;
    virtual void tick() {}
    virtual String hintAt (Point<float>) { return {}; }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); if (browser) return p.x < listX - 6 && p.y > 36 ? "Kinds of presets." : ""; if (p.y < 34 && p.x < 52) return p.x < 28 ? "Previous preset." : "Next preset."; if (p.y < 34 && p.x < nameEnd) return "Click to see all presets.";
        if (hqBox().expanded (6).contains (p)) return hqHint(); if (cowBox().expanded (4).contains (p)) return "Shows or hides the cows. The curves keep running, the sound stays the same."; return hintAt (p);
    }
    virtual String hqHint() const { return {}; }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, SW - 6, h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3, y, SW - 6, 1);
    }
    void header (Graphics& g, float right, const String& idle)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); text (g, "<", 14, 28, mint, 24); text (g, ">", 35, 28, mint, 24); text (g, n, 56, 28, yellow, 24);   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
        nameEnd = 58 + widthOf (pixel (24), n);
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, right, 28, mint, 24, 2); text (g, msgA, right - 10 - widthOf (pixel (24), msgB), 28, rose, 24, 2); } else text (g, idle, right, 28, pale, 22, 2);
    }
    // HQ oben rechts im Display: rosa = an
    static Rectangle<float> hqBox() { return { 750, 11, 42, 23 }; }
    void paintHq (Graphics& g) { const bool on = base.value ("hq") > 0.5f; g.setColour (on ? pink : night); g.fillRect (hqBox()); g.setColour (on ? pink : violet); g.drawRect (hqBox(), 1.0f); text (g, "HQ", hqBox().getCentreX(), 29, on ? dark : mint, 21, 1); }
    bool clickHq (Point<float> p) { if (! hqBox().expanded (6).contains (p)) return false; const bool on = base.value ("hq") < 0.5f; base.setParam ("hq", on ? 1.0f : 0.0f); message ("HQ", on ? "ON" : "OFF"); return true; }
    // COWS: kleiner Schieber neben HQ. Aus = nur noch die Kurven
    static Rectangle<float> cowBox() { return { 666, 11, 76, 23 }; }
    void paintCows (Graphics& g) { const bool on = base.cows != 0; text (g, "COWS", 668, 28, on ? mint : pale, 18); const Rectangle<float> r (708, 15, 30, 15); g.setColour (on ? teal.withAlpha (0.45f) : night); g.fillRoundedRectangle (r, 7.5f); g.setColour (on ? mint : Colour (0xff6a58c4)); g.drawRoundedRectangle (r, 7.5f, 1.3f); g.setColour (on ? mint : pale); g.fillEllipse (on ? 725.5f : 710.5f, 17.5f, 10, 10); }
    bool clickCows (Point<float> p) { if (! cowBox().expanded (4).contains (p)) return false; if (setCows) setCows (base.cows == 0); message ("COWS", base.cows ? "ON" : "OFF"); return true; }
    std::function<void (bool)> setCows;
    static constexpr int cols = 4; static constexpr float rowH = 22, listX = 112; int rows() const { return (h - 46) / (int) rowH; } int pages() const { return jmax (1, (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols)); }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName, 14, 28, yellow, 24); text (g, String (base.presetIndex + 1) + "/" + String (base.numPresets()), 330, 28, rose, 20); text (g, "CLOSE", 786, 28, mint, 22, 2);
        if (pages() > 1) { text (g, "<", 564, 28, mint, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), 636, 28, pale, 20, 1); text (g, ">", 698, 28, mint, 24); }
        const float bh = (float) (h - 46) / (float) base.numBanks();
        for (int i = 0; i < base.numBanks(); ++i) { const float y = 38 + (float) i * bh; if (i == bank) { g.setColour (purple); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, base.bankName (i), 16, y + bh * 0.5f + 5.5f, i == bank ? Colours::white : rose, jmin (19.0f, bh)); }
        const float w = 680.0f / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= base.bankSize (bank)) break; const int i = base.bankStart (bank) + q; const float x = listX + (float) (k % cols) * w, y = 38 + (float) (k / cols) * rowH; const bool on = i == base.presetIndex;
            if (on) { g.setColour (pink); g.fillRect (x, y, w - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 15.5f, on ? dark : mint, 19);
        }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < nameEnd + 8) { if (p.x < 28) base.loadPreset (base.presetIndex - 1); else if (p.x < 52) base.loadPreset (base.presetIndex + 1); else { browser = true; bank = base.bankOf (base.presetIndex); page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > 724) browser = false; else if (p.x > 549 && p.x < 589) page = (page + pages() - 1) % pages(); else if (p.x > 679) page = (page + 1) % pages(); repaint(); return; }
        if (p.x < listX - 6) { bank = jlimit (0, base.numBanks() - 1, (int) ((p.y - 38) / ((float) (h - 46) / (float) base.numBanks()))); page = 0; }
        else { const int c = (int) ((p.x - listX) / (680.0f / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) base.loadPreset (base.bankStart (bank) + q); }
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

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {});
    void finish();                                 // nach allen Reglern aufrufen
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void toggle (const String& id, const String& name) { const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); if (id != "on") proc.dirty = true; say (name, on ? "OFF" : "ON"); }
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setMapping (int slot); void assign (int target, bool add);
    void setLook (int); void setCows (bool); void tag (Graphics&, const String&, float x, float y); int widthFor (bool open) const { return W + (open ? gap + roundToInt ((float) MW * (float) H / (float) MH) : 0); }
    void stepSize (int); void applySize(); void toggleDrawer(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device; struct Drawer; struct MapLayer; struct Meter;
    CowProcessor& proc; const int H; const String title, motto, prefsName; Pictures pics, drawerPics; std::vector<KnobSpec> specs; int mapping = -1, closedSize = 0, autoSize = 0, state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Drawer> drawer; std::unique_ptr<MapLayer> mapLayer; std::unique_ptr<Screen> screen; std::unique_ptr<Meter> meter; int screenY = 130;
    struct TipLook : LookAndFeel_V4
    {
        static TextLayout layout (const String& t, float w) { AttributedString s; s.append (t, pixel (17), Colour (0xff7ffbe0)); s.setWordWrap (AttributedString::byWord); TextLayout l; l.createLayout (s, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> at, Rectangle<int> area) override { const auto l = layout (t, 300); const int w = (int) std::ceil (l.getWidth()) + 20, h = (int) std::ceil (l.getHeight()) + 11; return Rectangle<int> (at.x > area.getCentreX() ? at.x - w - 12 : at.x + 18, at.y > area.getCentreY() ? at.y - h - 8 : at.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (Colour (0xff08061a)); g.setColour (Colour (0xff7ffbe0)); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 };
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = prefsName; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
public:
    copycow::UpdateLamp updates;                   // letztes Member, damit es zuerst abgebaut wird
};
} // namespace cowui
