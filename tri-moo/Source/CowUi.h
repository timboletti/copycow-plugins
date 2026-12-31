// Geraet, Regler, Fusszeile, Preset-Liste, MILK-SHAKE. Stammt aus FAT-COW, hier 1280 breit.
#pragma once
#include <BinaryData.h>
#include "CowCore.h"
#include "Tips.h"
#include "arrowkeys.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1280, MW = 424, MH = 924, gap = 6;   // MW x MH: Schublade, klappt rechts auf und ist so hoch wie das Geraet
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

struct KnobSpec
{
    std::function<String()> label, id; float x, y, r, labelY, font; int target; String mapName;
    float labelX = 0;                                      // Versatz der Beschriftung
    std::function<void()> changed, clicked, dropped;       // gedreht, nur angetippt, losgelassen
    std::function<float()> lockGet; std::function<void (float)> lockSet; std::function<String()> tip = {};   // Klang nur fuer den gewaehlten Schritt, unter 0 = keiner gewaehlt
};
inline Colour inkFor (int look) { return look == 2 ? Colours::white : black; }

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
    virtual String tipMain (Point<float>) { return {}; }
    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat();
        if (browser) return p.y < 36 ? (p.x > 1120 ? "Back to the cows." : "") : p.x < listX - 6 ? (p.y < 38 + groupH() ? "Your own presets, and those from friends." : "Pick a style.") : "Click a preset to load it.";
        if (const int k = headAt (p); k >= 0) return k == 0 ? "Previous preset." : k == 1 ? "Next preset." : "Opens the preset list. A star means you changed something.";
        return tipMain (p);
    }
    virtual void closeAll() { browser = false; }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, 1194, h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3, y, 1194, 1);
    }
    // < und > stehen als festes Paar vor dem Namen. So springt beim Durchschalten nichts
    int headAt (Point<float> p) const { return p.y >= 34 || p.x >= nameEnd + 10 ? -1 : p.x < 32 ? 0 : p.x < 60 ? 1 : p.x >= nameX - 6 ? 2 : -1; }
    void header (Graphics& g, float right, const String& idle)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); text (g, "<", 14, 28, mint, 24); text (g, ">", 40, 28, mint, 24); text (g, n, nameX, 28, yellow, 24);
        nameEnd = nameX + widthOf (pixel (24), n);
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, right, 28, mint, 24, 2); text (g, msgA, right - 10 - widthOf (pixel (24), msgB), 28, rose, 24, 2); } else text (g, idle, right, 28, pale, 22, 2);
    }
    static constexpr int cols = 5; static constexpr float rowH = 20.8f, listX = 122; int rows() const { return (h - 46) / (int) rowH; } int pages() const { return jmax (1, (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols)); }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName + (base.dirty ? " *" : ""), 14, 28, yellow, 24); const int listed = base.user.active ? -1 : base.findPreset (base.presetName), size = base.bankSize (bank), first = base.bankStart (bank); if (listed >= 0) text (g, String (listed + 1) + "/" + String (base.numPresets()), 360, 28, rose, 20); text (g, "CLOSE", 1182, 28, mint, 22, 2);
        if (bank >= 0 && pages() > 1) { text (g, "<", 716, 28, mint, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), 784, 28, pale, 20, 1); text (g, ">", 842, 28, mint, 24); }
        if (base.user.active && base.user.by.isNotEmpty()) text (g, "BY " + base.user.by, 28 + widthOf (pixel (24), base.presetName + (base.dirty ? " *" : "")), 28, pale, 20); const float bh = groupH(); auto group = [&] (int b, const String& n, Colour c) { const float y = 38 + (float) (b + 1) * bh; if (b == bank) { g.setColour (purple); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, n, 16, y + bh * 0.5f + 5.5f, b == bank ? Colours::white : c, jmin (19.0f, bh)); }; group (-1, "USER", yellow);
        for (int i = 0; i < base.numBanks(); ++i) group (i, base.bankName (i), rose);
        const float w = 1066.0f / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= size) break; const int i = first + q; const float x = listX + (float) (k % cols) * w, y = 38 + (float) (k / cols) * rowH; const bool on = i == listed;
            if (on) { g.setColour (pink); g.fillRect (x, y, w - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 15, on ? dark : mint, 19);
        }
    }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position;
        if (! browser)
        {
            if (const int k = headAt (p); k >= 0) { if (k < 2) base.stepPreset (k ? 1 : -1); else { browser = true; page = 0; bank = base.user.active ? -1 : base.bankOf (base.presetIndex); if (bank >= 0) page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); if (browsing) browsing(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > 1120) browser = false; else if (bank >= 0 && p.x > 685 && p.x < 725) page = (page + pages() - 1) % pages(); else if (bank >= 0 && p.x > 815 && p.x < 855) page = (page + 1) % pages(); repaint(); if (browsing) browsing(); return; }
        if (p.x < listX - 6) { bank = jlimit (-1, base.numBanks() - 1, (int) ((p.y - 38) / groupH()) - 1); page = 0; }
        else if (bank >= 0) { const int c = (int) ((p.x - listX) / (1066.0f / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) base.loadPreset (base.bankStart (bank) + q); }
        repaint(); if (browsing) browsing();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && bank >= 0 && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    CowProcessor& base; int h; bool browser = false; int bank = 0, page = 0; std::function<void()> browsing;   // bank -1: USER, die eigenen zeichnet userpresets.h
    float groupH() const { return (float) (h - 46) / (float) (base.numBanks() + 1); } float nameEnd = 200; static constexpr float nameX = 66; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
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
    bool keyPressed (const KeyPress& k) override { if (mapping >= 0 && k == KeyPress::escapeKey) { setMapping (-1); return true; } return false; }

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {});
    void finish();                                 // nach allen Reglern aufrufen
    static void tag (Graphics&, const String&, float x, float y);   // Schild auf einer Platte
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void toggle (const String& id, const String& name) { const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); if (id != "on") proc.dirty = true; say (name, on ? "OFF" : "ON"); }
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setMapping (int slot); void assign (int target, bool add); void clearSlot (int slot);
    void setLook (int); void stepSize (int); void applySize(); void toggleDrawer(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device; struct Drawer; struct MapLayer;
    CowProcessor& proc; const int H; const String title, motto, prefsName; Pictures pics, drawerPics; std::vector<KnobSpec> specs; int mapping = -1, closedSize = 0, autoSize = 0, fitting = 0, state = -1, flash = 0;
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
