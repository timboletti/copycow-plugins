// Oberflaeche: Geraet, Regler, Fusszeile, Geruest aus BUCK-IT, ohne Schublade. Masse bei 100 %.
#pragma once
#include <BinaryData.h>
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

namespace cowui
{
using namespace juce;
constexpr int W = 1280;
// Weidegruen (Tim, 31.12.2026): dunkelgruene Platten, helle Schrift. Clap gelb, Snare rosa, Rim orange, alles Gemeinsame rot. Der Rest ist Weiss oder kuehles Grau
const Colour hot (0xffff4636), tone[3] { Colour (0xffe2be24), Colour (0xffff8a2c), Colour (0xffff7ab8) };   // 0 Clap, 1 Rim, 2 Snare
const Colour black (0xff111111), cream (0xfff4efe2), sand (0xffc3c8b6), white (0xfff2f5f2), grey (0xff96a19a), dark (0xff060908), edge (0xff4e5a53), slate (0xff323c37), deep (0xff101613), unlit (0xff18201c);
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
    Image strip; int steps = 0; std::function<void()> next; int snap = 0; float shift = 0, half = 82; int field = -1; };   // field: in welchem Display der Wert erscheint
      // snap: rastet in so vielen Schritten, mit Shift frei. strip: Schalter mit Nase, 7 x 7 Bilder von links nach rechts. Klick = next, Ziehen rastet

class CowEditor;

struct Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d, std::function<void()> u = {}) : down (std::move (d)), up (std::move (u)) { setTitle (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); }
    void mouseUp (const MouseEvent&) override { if (up) up(); }
    std::function<void()> down, up;
};

//==============================================================================
// Alle Fenster des Geraets zusammen. field: 0 Clap, 1 Rim, 2 Snare, -1 das Kopffenster
struct Screen : Component { virtual void message (const String& a, const String& b, int field = -1) = 0; virtual void tick() = 0; };

//==============================================================================
class CowEditor : public AudioProcessorEditor, public copycow::PresetDrop, protected Timer
{
public:
    struct Pictures { Image metal, wood, fur, lit; };
    CowEditor (RumpProcessor& p, int height, String name, String motto, Pictures pics);
    ~CowEditor() override;
    void paint (Graphics& g) override { g.fillAll (Colour (0xff1d1e20)); }
    void resized() override;

    virtual void paintPanel (Graphics&) = 0;       // Beschriftung und Lichter auf der Platte
    virtual int lights() const = 0;                // aendert sich der Wert, wird neu gezeichnet
    virtual String knobText (int index) const = 0;
    virtual void tickPanel() {}
    virtual void touched (const String&) {}        // ein Regler wurde von Hand bewegt
    virtual void released (int) {}                 // ein Regler wurde losgelassen
    virtual void keyed (int) {}                    // ein Regler wurde mit den Pfeiltasten bewegt
    virtual float knobStep (int) const { return 0.01f; }   // ein Druck auf die Pfeiltaste

    void setScreen (std::unique_ptr<Screen>, Rectangle<int>);
    void addKnob (KnobSpec);
    void place (Component&, Rectangle<int>);       // auf das Geraet
    Press* addPress (Rectangle<int>, const String& name, std::function<void()>, const String& tip = {}, std::function<void()> up = {});
    void finish();                                 // nach allen Reglern aufrufen
    void attachLamp (copycow::UpdateLamp&, const String& folder);   // zuletzt im Konstruktor
    void attachHood (copycow::Hood&);
    void light (Graphics&, Rectangle<float>, float amount, bool round, float spread, Colour = hot);
    void tag (Graphics&, const String&, float x, float y);   // schwarzes Schild auf einer Platte
    void say (const String& a, const String& b) { screen->message (a, b); }
    void setLook (int); void stepSize (int); void applySize(); void redraw(); void redraw (Rectangle<int>);

    struct Knob; struct Device;
    RumpProcessor& proc; const int H; const String title, motto; Pictures pics; std::vector<KnobSpec> specs; int state = -1, flash = 0;
    std::unique_ptr<Device> device; std::unique_ptr<Screen> screen; Press* badge = nullptr;
    struct TipLook : LookAndFeel_V4   // Hinweise in Displayfarben, bleiben im Fenster
    {
        static TextLayout layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), Colour (0xfff2f5f2)); TextLayout l; l.createLayout (a, w); return l; }
        Rectangle<int> getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) override { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
        void drawTooltip (Graphics& g, const String& t, int w, int h) override { g.fillAll (Colour (0xff060908)); g.setColour (Colour (0xfff2f5f2)); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
    } tipLook;
    TooltipWindow tooltips { this, 700 }; copycow::ArrowKeys arrows;
protected:
    void timerCallback() override;
    PropertiesFile::Options prefs() const { PropertiesFile::Options o; o.applicationName = title; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
};
} // namespace cowui
