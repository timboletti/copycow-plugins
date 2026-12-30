// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste. Aus MOO-BIUS uebernommen, ohne Schublade. Masse bei 100 %.
#pragma once
#include <BinaryData.h>
#include <juce_dsp/juce_dsp.h>
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1160, SW = 1004;   // SW: Breite des Displays, daneben steht das Pegelfenster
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

struct KnobSpec { std::function<String()> label, id; float x, y, r, labelY, font; String mapName, tip;
    Image strip; int steps = 0; std::function<void()> next; int snap = 0; float shift = 0, half = 82; };   // snap: rastet in so vielen Schritten, mit Shift frei. strip: Schalter mit Nase, 7 x 7 Bilder von links nach rechts. Klick = next, Ziehen rastet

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
    Screen (BuckProcessor& p, int height) : base (p), h (height) { setMouseCursor (MouseCursor::PointingHandCursor); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }
    virtual void paintMain (Graphics&) = 0;
    virtual void clickMain (const MouseEvent&) = 0;
    virtual bool tick() { return true; }   // true: neu zeichnen
    void load (int i) { base.loadPreset (i); base.audition(); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, SW - 6, h - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.3f)); for (int y = 3; y < h - 3; y += 3) g.fillRect (3, y, SW - 6, 1);
    }
    void header (Graphics& g, float right, const String& idle)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); text (g, "<", 14, 28, mint, 26); text (g, ">", 42, 28, mint, 26); text (g, n, 68, 28, yellow, 24);   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
        nameEnd = 68 + widthOf (pixel (24), n);
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, right, 28, mint, 24, 2); text (g, msgA, right - 10 - widthOf (pixel (24), msgB), 28, rose, 24, 2); } else text (g, idle, right, 28, pale, 22, 2);
    }
    // Rueckgaengig und wieder vor, fest ganz rechts oben, weg von den Presets (Tim, 30.12.2026)
    static constexpr float turnX = SW - 49;
    static void turnBack (Graphics& g, float x, bool forward, bool lit)
    {
        const float d = forward ? 1.0f : -1.0f; Path p; p.startNewSubPath (x - d * 5, 27); p.cubicTo (x - d * 11, 19, x - d * 3, 14, x + d * 6, 17); Path tip; tip.addTriangle (x + d * 9, 18.5f, x + d * 2.5f, 21.5f, x + d * 4, 12);
        g.setColour ((lit ? mint : pale).withAlpha (lit ? 1.0f : 0.3f)); g.strokePath (p, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded)); g.fillPath (tip);
    }
    static int turnAt (Point<float> p) { return p.y < 36 && p.x >= turnX - 13 && p.x < turnX + 39 ? (p.x < turnX + 13 ? 0 : 1) : -1; }
    void turns (Graphics& g) { for (int i = 0; i < 2; ++i) turnBack (g, turnX + 26 * (float) i, i == 1, i ? base.history.canRedo() : base.history.canUndo()); }
    void turn (int k) { const auto what = k ? base.history.redo() : base.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); if (getParentComponent()) getParentComponent()->repaint(); }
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
            if (p.y < 34 && p.x < nameEnd + 10) { if (p.x < 33) load (base.presetIndex - 1); else if (p.x < 62) load (base.presetIndex + 1); else { browser = true; bank = base.bankOf (base.presetIndex); page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > SW - 90) browser = false; else if (pages() < 2) {} else if (p.x > 625 && p.x < 665) page = (page + pages() - 1) % pages(); else if (p.x > 755) page = (page + 1) % pages(); repaint(); return; }
        if (p.x < listX - 6) { bank = jlimit (0, base.numBanks() - 1, (int) ((p.y - 38) / ((float) (h - 46) / (float) base.numBanks()))); page = 0; }
        else { const int c = (int) ((p.x - listX) / (listW / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) load (base.bankStart (bank) + q); }
        repaint();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    BuckProcessor& base; int h; bool browser = false; int bank = 0, page = 0; float nameEnd = 200; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
};

//==============================================================================
class CowEditor : public AudioProcessorEditor, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (BuckProcessor& p, int height, String name, String motto, Pictures pics);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}
    virtual float knobStep (int) const { return 0.01f; }   // ein Druck auf die Pfeiltaste

    void setScreen (std::unique_ptr<Screen>, int y);
    void addKnob (KnobSpec);
    void place (Component&, Rectangle<int>);       // auf das Geraet
    Press* addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {});
    void finish();                                 // nach allen Reglern aufrufen
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread);
    void tag (Graphics&, const String&, float x, float y);   // schwarzes Schild auf einer Platte
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setLook (int); void stepSize (int); void applySize(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device;
    BuckProcessor& proc; const int H; const String title, motto; Pictures pics; std::vector<KnobSpec> specs; int state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Screen> screen; int screenY = 130; Press* badge = nullptr;
    struct TipLook : LookAndFeel_V4   // Hinweise in Displayfarben, bleiben im Fenster
    {
        static TextLayout layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), Colour (0xff7ffbe0)); TextLayout l; l.createLayout (a, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (Colour (0xff08061a)); g.setColour (Colour (0xff7ffbe0)); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 }; copycow::ArrowKeys arrows;
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = title; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
};
} // namespace cowui
