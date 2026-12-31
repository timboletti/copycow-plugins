// Oberflaeche: Geraet, Regler, Fusszeile, Preset-Liste. Aus MOO-BIUS uebernommen, ohne Schublade. Masse bei 100 %.
#pragma once
#include <BinaryData.h>
#include <juce_dsp/juce_dsp.h>
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"
#include "userpresets.h"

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
    Image strip; int steps = 0; std::function<void()> next; int snap = 0; float shift = 0, half = 82, slide = 0; };   // slide: kleiner liegender Schieber mit diesem Weg. snap: rastet in so vielen Schritten, mit Shift frei. strip: Schalter mit Nase, 7 x 7 Bilder von links nach rechts. Klick = next, Ziehen rastet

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
    void header (Graphics& g, float right, float room, const String& idle, Colour idleColour)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); text (g, "<", 14, 28, mint, 26); text (g, ">", 42, 28, mint, 26); text (g, n, 68, 28, yellow, 24);   // Pfeile fest nebeneinander, damit man ohne Mausbewegung blaettern kann
        nameEnd = 68 + widthOf (pixel (24), n);
        // Lange Texte werden kleiner, damit sie nicht in den Taster daneben laufen
        if (Time::getMillisecondCounter() < msgUntil) { const float z = 24 * jmin (1.0f, (room - 10) / jmax (1.0f, widthOf (pixel (24), msgA + msgB))); text (g, msgB, right, 28, mint, z, 2); text (g, msgA, right - 10 - widthOf (pixel (z), msgB), 28, rose, z, 2); }
        else text (g, idle, right, 28, idleColour, 22 * jmin (1.0f, room / jmax (1.0f, widthOf (pixel (22), idle))), 2);
    }
    // Rueckgaengig und wieder vor, jeder Pfeil im eigenen Kaestchen, fest ganz rechts oben (Tim, 30.12.2026)
    static Rectangle<float> turnBox (int i) { return { SW - 96 + 40 * (float) i, 7, 36, 24 }; }
    static int turnAt (Point<float> p) { for (int i = 0; i < 2; ++i) if (turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? pale : Colour (0xff3b2f78)) : Colour (0xff3b2f78).withAlpha (0.5f)); g.fillRoundedRectangle (r, 5); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (0.4f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void turns (Graphics& g, int over) { for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? base.history.canRedo() : base.history.canUndo()); }
    void turn (int k) { const auto what = k ? base.history.redo() : base.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); if (getParentComponent()) getParentComponent()->repaint(); }
    static constexpr int cols = 4; static constexpr float rowH = 20, listX = 112, listW = SW - 124; int rows() const { return (h - 46) / (int) rowH; } int pages() const { return bank < 0 ? 1 : (base.bankSize (bank) + rows() * cols - 1) / (rows() * cols); }
    float groupH() const { return (float) (h - 46) / (float) (base.numBanks() + 1); }   // USER steht ganz oben
    void paintBrowser (Graphics& g)
    {
        const String n = base.presetName + (base.dirty ? " *" : ""); const bool own = base.user.active; text (g, n, 14, 28, yellow, 24); if (! own) text (g, String (base.presetIndex + 1) + "/" + String (base.numPresets()), 330, 28, rose, 20); else if (base.user.by.isNotEmpty()) text (g, "BY " + base.user.by, 28 + widthOf (pixel (24), n), 28, pale, 20); text (g, "CLOSE", SW - 18, 28, mint, 22, 2);
        if (pages() > 1) { text (g, "<", 514, 28, mint, 24); text (g, "PAGE " + String (page + 1) + "/" + String (pages()), 574, 28, pale, 20, 1); text (g, ">", 624, 28, mint, 24); }
        if (bank >= 0 && pages() < 2) text (g, "ARROW KEYS BROWSE", 520, 28, pale.withAlpha (0.7f), 18, 1);
        const float bh = groupH();
        for (int i = -1; i < base.numBanks(); ++i) { const float y = 38 + (float) (i + 1) * bh; if (i == bank) { g.setColour (purple); g.fillRect (10.0f, y, listX - 20, bh - 1); } text (g, i < 0 ? String ("USER") : base.bankName (i), 16, y + bh * 0.5f + 5.5f, i == bank ? Colours::white : i < 0 ? yellow : rose, jmin (19.0f, bh)); }
        if (bank < 0) return;   // die eigenen zeichnet userpresets.h
        const float w = listW / cols;
        for (int k = 0; k < rows() * cols; ++k)
        {
            const int q = page * rows() * cols + k; if (q >= base.bankSize (bank)) break; const int i = base.bankStart (bank) + q; const float x = listX + (float) (k % cols) * w, y = 38 + (float) (k / cols) * rowH; const bool on = ! own && i == base.presetIndex;
            if (on) { g.setColour (pink); g.fillRect (x, y, w - 4, rowH - 2); } text (g, base.presetTitle (i), x + 5, y + 14.5f, on ? dark : mint, 19);
        }
    }
    // Pfeiltasten in der offenen Liste: links und rechts ein Preset weiter, hoch und runter eine Zeile, am Rand in die naechste Gruppe.
    // Mit Shift gleich die ganze Gruppe. Gruppe -1 ist USER und wird uebersprungen, solange sie leer ist
    int groupSize (int b) const { return b < 0 ? (int) base.user.entries().size() : base.bankSize (b); }
    int groupCols (int b) const { return b < 0 ? userCols : cols; }
    int chosenIn (int b) const { if (b < 0) return base.user.current(); return ! base.user.active && base.bankOf (base.presetIndex) == b ? base.presetIndex - base.bankStart (b) : -1; }
    void go (int dx, int dy, bool wholeGroup)
    {
        base.user.refresh(); auto beside = [this] (int d) { int b = bank; do { b += d; if (b >= base.numBanks()) b = -1; else if (b < -1) b = base.numBanks() - 1; } while (groupSize (b) == 0); return b; };
        const int d = dx + dy, n = groupSize (bank), c = groupCols (bank); int i = chosenIn (bank), b = bank, to;
        if (wholeGroup || n == 0) { b = beside (d); to = 0; }
        else if (i < 0) to = d > 0 ? 0 : n - 1;                       // Gruppe nur angeklickt, noch nichts daraus geladen
        else if (dx != 0) { to = i + dx; if (to < 0) { b = beside (-1); to = groupSize (b) - 1; } else if (to >= n) { b = beside (1); to = 0; } }
        else if (dy > 0) { to = i + c; if (to >= n) { if (i / c < (n - 1) / c) to = n - 1; else { b = beside (1); to = jmin (i % c, groupCols (b) - 1, groupSize (b) - 1); } } }
        else { to = i - c; if (to < 0) { b = beside (-1); const int m = groupSize (b), w = groupCols (b); to = (m - 1) / w * w + jmin (i % c, w - 1); if (to >= m) to = m - 1; } }
        if (b < 0) { if (base.user.loadEntry (to)) { base.freshUser = false; base.audition(); } } else { load (base.bankStart (b) + to); page = to / (rows() * cols); }
        bank = b; repaint(); if (b < 0 && turnUser) turnUser(); else if (browsing) browsing();
    }
    int userCols = 3; std::function<void()> turnUser, focus;          // USER auf die richtige Seite blaettern, Tasten holen
    void mouseDown (const MouseEvent& e) override { pressed (e); if (browser && focus) focus(); }
    void pressed (const MouseEvent& e)
    {
        const auto p = e.position;
        if (! browser)
        {
            if (p.y < 34 && p.x < nameEnd + 10) { if (p.x < 33) base.stepPreset (-1); else if (p.x < 62) base.stepPreset (1); else { browser = true; page = 0; bank = base.user.active ? -1 : base.bankOf (base.presetIndex); if (bank >= 0) page = (base.presetIndex - base.bankStart (bank)) / (rows() * cols); } repaint(); if (browsing) browsing(); return; }
            clickMain (e); return;
        }
        if (p.y < 36) { if (p.x > SW - 90) browser = false; else if (pages() < 2) {} else if (p.x > 500 && p.x < 540) page = (page + pages() - 1) % pages(); else if (p.x > 610 && p.x < 645) page = (page + 1) % pages(); repaint(); if (browsing) browsing(); return; }
        if (p.x < listX - 6) { bank = jlimit (-1, base.numBanks() - 1, (int) ((p.y - 38) / groupH()) - 1); page = 0; }
        else if (bank >= 0) { const int c = (int) ((p.x - listX) / (listW / cols)), r = (int) ((p.y - 38) / rowH), q = page * rows() * cols + r * cols + c; if (c >= 0 && c < cols && r < rows() && q < base.bankSize (bank)) load (base.bankStart (bank) + q); }
        repaint(); if (browsing) browsing();
    }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (browser && bank >= 0 && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; page = (page + (d.deltaY < 0 ? 1 : pages() - 1)) % pages(); repaint(); } }
    BuckProcessor& base; int h; bool browser = false; int bank = 0, page = 0; std::function<void()> browsing; float nameEnd = 200; uint32 msgUntil = 0, wheelAt = 0; String msgA, msgB;
};

//==============================================================================
class CowEditor : public AudioProcessorEditor, public copycow::PresetDrop, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (BuckProcessor& p, int height, String name, String motto, Pictures pics);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;
    bool keyPressed (const KeyPress&) override;    // nur, wenn die Preset-Liste offen ist. Alles andere geht an die DAW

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
    std::unique_ptr<Device> device; std::unique_ptr<Screen> screen; std::unique_ptr<copycow::UserPresetsUi> userUi; int screenY = 130; Press* badge = nullptr; bool listKeys = false;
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
