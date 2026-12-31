// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste. Geruest aus BUCK-IT, ohne Schublade. Masse bei 100 %.
#pragma once
#include <BinaryData.h>
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1280, SW = 1200;   // SW: Breite des Displays
// Graublau, dazu zwei Farben: orange ist die offene Hat und alles, was an ist, yellow die geschlossene
const Colour ink (0xff16212e), cream (0xffeef3f7), orange (0xffff9142), yellow (0xffffe04d), coral (0xffff7d5e), rose (0xffff9a80), dark (0xff080d14), pale (0xffa9bdd0), slate (0xff2c3e50);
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

struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; String mapName, tip;
    Image strip; int steps = 0; std::function<void()> next; int snap = 0; float shift = 0, half = 82; };   // snap: rastet in so vielen Schritten, mit Shift frei. strip: Schalter mit Nase, 7 x 7 Bilder von links nach rechts. Klick = next, Ziehen rastet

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
struct Screen : Component
{
    Screen (HayProcessor& p, int height) : base (p), h (height) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }
    virtual void paintMain (Graphics&) = 0;
    virtual void clickMain (const MouseEvent&) = 0;
    virtual void tick() {}
    void load (int i) { base.loadPreset (i); base.audition(); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, SW - 6, h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3, y, SW - 6, 1);
    }
    void header (Graphics& g, float right, const String& idle, const String& instead = {})
    {
        const String n = base.presetName + (base.dirty ? "*" : ""); text (g, "<", 14, 27, pale, 26); text (g, ">", 40, 27, pale, 26); text (g, n, 62, 27, cream, 24);   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
        nameEnd = 62 + widthOf (pixel (24), n); if (instead.isNotEmpty()) { text (g, instead, right, 27, orange, 24, 2); return; }
        const bool fresh = Time::getMillisecondCounter() < msgUntil; const String a = fresh ? msgA : "SWING", b = fresh ? msgB : idle; text (g, b, right, 27, orange, 24, 2); text (g, a, right - 10 - widthOf (pixel (24), b), 27, pale, 24, 2);
    }
    static constexpr int cols = 4; static constexpr float rowH = 20, listX = 112, listW = SW - 124; int rows() const { return (h - 46) / (int) rowH; } int pages() const { return (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols); }
    void paintBrowser (Graphics& g)
    {
        text (g, base.presetName, 14, 28, cream, 24); text (g, String (base.presetIndex + 1) + "/" + String (base.numPresets()), 330, 28, pale, 20); text (g, "CLOSE", SW - 18, 28, cream, 22, 2);
        if (pages() > 1) { text (g, "<", 640, 28, orange, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), 712, 28, pale, 20, 1); text (g, ">", 774, 28, orange, 24); }
        if (pages() < 2) text (g, "ARROW KEYS BROWSE", 712, 28, pale.withAlpha (0.7f), 18, 1);
        const float bh = (float) (h - 46) / (float) base.numBanks();
        for (int i = 0; i < base.numBanks(); ++i) { const float y = 38 + (float) i * bh; if (i == bank) { g.setColour (slate); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, base.bankName (i), 16, y + bh * 0.5f + 5.5f, i == bank ? Colours::white : pale, jmin (19.0f, bh)); }
        const float w = listW / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= base.bankSize (bank)) break; const int i = base.bankStart (bank) + q; const float x = listX + (float) (k % cols) * w, y = 38 + (float) (k / cols) * rowH; const bool on = i == base.presetIndex;
            if (on) { g.setColour (orange); g.fillRect (x, y, w - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 14.5f, on ? dark : cream, 19);
        }
    }
    // Pfeiltasten in der offenen Liste: links und rechts ein Preset weiter, hoch und runter eine Zeile, am Rand in die naechste Gruppe. Mit Shift gleich die ganze Gruppe
    void go (int dx, int dy, bool wholeGroup)
    {
        auto beside = [this] (int d) { return (bank + d + base.numBanks()) % base.numBanks(); }; const int d = dx + dy, n = base.bankSize (bank), i = base.bankOf (base.presetIndex) == bank ? base.presetIndex - base.bankStart (bank) : -1; int b = bank, to = 0;
        if (wholeGroup) b = beside (d);
        else if (i < 0) to = d > 0 ? 0 : n - 1;                       // Gruppe nur angeklickt, noch nichts daraus geladen
        else if (dx != 0) { to = i + dx; if (to < 0) { b = beside (-1); to = base.bankSize (b) - 1; } else if (to >= n) { b = beside (1); to = 0; } }
        else if (dy > 0) { to = i + cols; if (to >= n) { if (i / cols < (n - 1) / cols) to = n - 1; else { b = beside (1); to = jmin (i % cols, base.bankSize (b) - 1); } } }
        else { to = i - cols; if (to < 0) { b = beside (-1); const int m = base.bankSize (b); to = jmin ((m - 1) / cols * cols + i % cols, m - 1); } }
        load (base.bankStart (b) + to); bank = b; page = to / (rows() * cols); repaint();
    }
    std::function<void()> focus;                                     // Tasten holen, solange die Liste offen ist
    void mouseDown (const MouseEvent& e) override { pressed (e); if (browser && focus) focus(); }
    void pressed (const MouseEvent& e)
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < jmin (286.0f, nameEnd + 10)) { if (p.x < 32) load (base.presetIndex - 1); else if (p.x < 60) load (base.presetIndex + 1); else { browser = true; bank = base.bankOf (base.presetIndex); page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > SW - 90) browser = false; else if (pages() < 2) {} else if (p.x > 625 && p.x < 665) page = (page + pages() - 1) % pages(); else if (p.x > 755) page = (page + 1) % pages(); repaint(); return; }
        if (p.x < listX - 6) { bank = jlimit (0, base.numBanks() - 1, (int) ((p.y - 38) / ((float) (h - 46) / (float) base.numBanks()))); page = 0; }
        else { const int c = (int) ((p.x - listX) / (listW / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) load (base.bankStart (bank) + q); }
        repaint();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    HayProcessor& base; int h; bool browser = false; int bank = 0, page = 0; float nameEnd = 200; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
};

//==============================================================================
class CowEditor : public AudioProcessorEditor, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (HayProcessor& p, int height, String name, String motto, Pictures pics);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;
    bool keyPressed (const KeyPress&) override;

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}
    virtual void nudged() {}                      // Pfeiltaste, zaehlt fuer UNDO wie das Mausrad
    virtual void touched (const String&) {}        // ein Regler wurde von Hand bewegt

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void place (Component&, Rectangle<int>);       // auf das Geraet
    Press* addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {}, std::function<void()> up = {});
    void finish();                                 // nach allen Reglern aufrufen
    void attachHood (copycow::Hood&);
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void tag (Graphics&, const String&, float x, float y);   // schwarzes Schild auf einer Platte
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setLook (int); void stepSize (int); void applySize(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device;
    HayProcessor& proc; const int H; const String title, motto; Pictures pics; std::vector<KnobSpec> specs; int state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Screen> screen; int screenY = 130; Press* badge = nullptr; bool listKeys = false;
    struct TipLook : LookAndFeel_V4   // Hinweise in Displayfarben, bleiben im Fenster
    {
        static TextLayout layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), cream); TextLayout l; l.createLayout (a, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (dark); g.setColour (cream); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 }; copycow::ArrowKeys arrows;
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = title; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
};
} // namespace cowui
