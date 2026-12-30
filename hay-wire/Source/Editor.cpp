#include "Editor.h"
#include <BinaryData.h>
using namespace juce;

namespace
{
constexpr int W = 1120, H = 910, SW = 1040, SH = 270;
const int sizes[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 };
const Colour ink (0xff14110f), cream (0xfff6ecd0), mint (0xff7dffe6), pink (0xffff3d8b), rose (0xffff6ba6), yellow (0xffffe45c), violet (0xff7a5cff), lilac (0xffb79bff), dark (0xff08061a), pale (0xffb3a6ea), night (0xff1d164a), plum (0xff33205f), hayCol (0xffeeb244);
Typeface::Ptr timFace()   { static auto t = Typeface::createSystemTypefaceFor (BinaryData::Tim_ttf, BinaryData::Tim_ttfSize); return t; }
Typeface::Ptr pixelFace() { static auto t = Typeface::createSystemTypefaceFor (BinaryData::VT_ttf, BinaryData::VT_ttfSize); return t; }
Font tim (float px)   { return Font (FontOptions (timFace())).withPointHeight (px); }
Font pixel (float px) { return Font (FontOptions (pixelFace())).withPointHeight (px); }
float widthOf (const Font& f, const String& t) { return GlyphArrangement::getStringWidth (f, t); }
void text (Graphics& g, const String& t, float x, float baseline, Colour c, float size, int align = 0)
{
    const auto f = pixel (size); const float w = align ? widthOf (f, t) : 0; g.setFont (f); g.setColour (c); g.drawSingleLineText (t, roundToInt (align == 1 ? x - w * 0.5f : align == 2 ? x - w : x), roundToInt (baseline));
}
// Handschrift ist duenn, deshalb mit Kontur
void handText (Graphics& g, const String& t, float x, float centreY, float size, int align, Colour c, float stroke = 0.6f)
{
    if (! g.clipRegionIntersects (Rectangle<float> (x - 260, centreY - size, 520, size * 2).toNearestInt())) return;
    GlyphArrangement a; a.addLineOfText (tim (size), t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds();
    p.applyTransform (AffineTransform::translation (align == 1 ? x - b.getCentreX() : align == 2 ? x - b.getRight() : x - b.getX(), centreY - b.getCentreY())); g.setColour (c); g.fillPath (p); g.strokePath (p, PathStrokeType (stroke));
}
Image picture (const char* d, int n) { return ImageCache::getFromMemory (d, n); }
std::unique_ptr<Drawable> vector (const char* d, int n) { auto x = parseXML (String::fromUTF8 (d, n)); return x ? Drawable::createFromSVG (*x) : nullptr; }
PropertiesFile::Options prefs() { PropertiesFile::Options o; o.applicationName = "HAY-WIRE"; o.folderName = "COPYCOW"; o.filenameSuffix = ".settings"; o.osxLibrarySubFolder = "Application Support"; return o; }
Colour inkFor (int look) { return look == 1 ? Colours::white : Colour (0xff111111); }
String count (int n, const char* one, const char* many) { return String (n) + (n == 1 ? one : many); }

const char* moodNames[] = { "SOBER", "DRUNK", "STONED", "CROSSFADED", "SPACED OUT", "LOST IN SPACE", "HIGH ORBIT", "TOTALLY GONE" };
const uint32 moodColours[] = { 0xffa79ae0, 0xffff9d3d, 0xff8dff6a, 0xffffe45c, 0xffb79bff, 0xffff6ba6, 0xff7dffe6, 0xffff3d8b };
struct Lever { const char *id, *label; int x; const char* on; float font; const char* tip; };
const Lever levers[] = { { "run", "RUN", 863, "ON", 20, "Down it plays along with the song, up it stays silent." } };
float smooth (float x) { return x * x * (3 - 2 * x); }
constexpr float ground = 239, bale = 15.0f; float colX (int k) { return 72.0f + 128.0f * (float) k; } float topY (float n) { return ground - (n + 1) * bale; }
}

//==============================================================================
struct HayEditor::Knob : Component, TooltipClient, copycow::ArrowTarget
{
    struct Spec { String id, name, label; float x, y, r, labelY, font; const char* tip; };
    String getTooltip() override { return isMouseButtonDown() ? String() : String (spec.tip); }
    Knob (HayEditor& e, Spec s) : ed (e), spec (s), param (*e.proc.apvts.getParameter (s.id)) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (s.name); setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (4).toNearestInt()); }
    bool hitTest (int x, int y) override { return Point<int> (x, y).toFloat().getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec.r; }
    void paint (Graphics& g) override
    {
        const float r = spec.r, w = jmax (3.6f, r * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f);
        const auto mid = getLocalBounds().toFloat().getCentre(); p.applyTransform (AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (mid));
        if (arrowOn) { copycow::ArrowKeys::glowRing (g, mid, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (cream); g.fillPath (p); }
    }
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param, d, fine)); }
    RangedAudioParameter* arrowParameter() override { return &param; }
    int stops() const { return param.isDiscrete() ? param.getNumSteps() - 1 : 0; }
    void mouseDown (const MouseEvent&) override { start = param.getValue(); param.beginChangeGesture(); tell(); }
    void mouseDrag (const MouseEvent& e) override { const float way = stops() ? jmax (90.0f, (float) stops() * 13.0f) : 180.0f; set (start + (float) -e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? way * 5 : way)); }
    void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
    void mouseDoubleClick (const MouseEvent&) override { param.beginChangeGesture(); set (param.getDefaultValue()); param.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    {
        float by = d.deltaY * 0.25f; if (stops()) { wheel += d.deltaY; if (std::abs (wheel) < 0.08f) return; by = (wheel > 0 ? 1.0f : -1.0f) / (float) stops(); wheel = 0; } param.beginChangeGesture(); set (param.getValue() + by); param.endChangeGesture();
    }
    void set (float v) { v = param.convertTo0to1 (param.convertFrom0to1 (jlimit (0.0f, 1.0f, v))); if (! approximatelyEqual (v, param.getValue())) { param.setValueNotifyingHost (v); if (spec.id != "master") ed.proc.dirty = true; } tell(); repaint(); }
    void tell();
    HayEditor& ed; Spec spec; RangedAudioParameter& param; float start = 0, last = -1, wheel = 0;
};
struct HayEditor::Press : Component, SettableTooltipClient
{
    Press (const String& n, std::function<void()> d) : down (std::move (d)) { setTitle (n); setTooltip (n); setMouseCursor (MouseCursor::PointingHandCursor); }
    void mouseDown (const MouseEvent&) override { if (down) down(); } std::function<void()> down;
};

//==============================================================================
struct HayEditor::Screen : Component, TooltipClient
{
    explicit Screen (HayEditor& e) : ed (e), proc (e.proc) { setMouseCursor (MouseCursor::PointingHandCursor); const auto s = proc.settings(); for (int k = 0; k < 8; ++k) lift[k] = (float) s.stack[k].note; }
    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }

    // ---------------------------------------------------------------- Bewegung
    void land (const HayProcessor::Step& e)
    {
        const auto& h = e.hop; const int k = h.stack;
        if (k != cow.at || h.fresh) { cow.from = cow.at; cow.fromHop = cow.hop; cow.y0 = lift[cow.at]; cow.far = std::abs (k - cow.at) > 2; if (k != cow.at) cow.face = k > cow.at ? 1.0f : -1.0f; cow.at = k; cow.walk = 0; cow.walkTime = jmin (0.16f, e.seconds * 0.7f); } else { cow.jump = 0; cow.jumpTime = jmin (0.3f, e.seconds * 0.85f); }
        cow.hop = h.hop; cow.slip = h.sounds ? h.slip : 0; cow.next = h.next; cow.wild = h.wildNext; cow.soft = h.silent; if (h.say) { cow.say = h.say; cow.sayTime = 1; } if (h.cameWild) cow.crazy = 1; squash[k] = h.silent ? 0.35f : 1.0f; flash = 1;
        if (! h.sounds) return; glow[k] = 1; fade[k] = h.tie > 1 ? 1.0f / ((float) h.tie * e.seconds) : 3.2f; const float top = topY (lift[k]);
        for (int j = 0; j < (h.cameWild ? 14 : h.loud ? 8 : 4); ++j) if (straw.size() < 80) { const float up = h.cameWild || h.loud ? 1.6f : 1.0f; straw.push_back ({ colX (k) + rnd (-30, 30), top, rnd (-50, 50), rnd (-70, -20) * up, 1, rnd (0, 3) }); }
        if (h.spaced) for (int j = 1; j < 4; ++j) if (ghosts.size() < 40) ghosts.push_back ({ k, topY (lift[k]), -0.22f * (float) j, j });
    }
    void tick (float dt)
    {
        time += dt; int a, n, b, m; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, n, b, m); for (int i = 0; i < n; ++i) land (proc.steps[(size_t) (a + i)]); for (int i = 0; i < m; ++i) land (proc.steps[(size_t) (b + i)]); proc.fifo.finishedRead (n + m);
        const auto s = proc.settings();
        for (int k = 0; k < 8; ++k) { lift[k] += ((float) s.stack[k].note - lift[k]) * (1 - std::exp (-dt * 18)); glow[k] = jmax (0.0f, glow[k] - dt * fade[k]); squash[k] = jmax (0.0f, squash[k] - dt * 7); }
        cow.walk = jmin (1.0f, cow.walk + dt / cow.walkTime); cow.jump = jmin (1.0f, cow.jump + dt / cow.jumpTime); cow.crazy = jmax (0.0f, cow.crazy - dt * 1.4f); cow.sayTime = jmax (0.0f, cow.sayTime - dt * 0.9f); flash = jmax (0.0f, flash - dt * 5);
        for (auto& q : straw) { q.life -= dt * 1.7f; q.x += q.vx * dt; q.vy += 190 * dt; q.y += q.vy * dt; } straw.erase (std::remove_if (straw.begin(), straw.end(), [] (auto& q) { return q.life <= 0; }), straw.end());
        for (auto& q : ghosts) q.life += dt * 0.62f; ghosts.erase (std::remove_if (ghosts.begin(), ghosts.end(), [] (auto& q) { return q.life >= 1; }), ghosts.end()); repaint();
    }
    float rnd (float a, float b) { return a + dice.nextFloat() * (b - a); }

    // ---------------------------------------------------------------- Bild
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, SW - 6, SH - 6); if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.18f : 0.24f)); for (int y = 3; y < SH - 3; y += 3) g.fillRect (3, y, SW - 6, 1);
    }
    static constexpr float turnX = 954, viewX = 883, talkX = 871;      // UNDO und REDO, Ansicht, Text links davon
    static int turnAt (Point<float> p) { return p.y >= 34 || p.x < turnX - 4 ? -1 : p.x < turnX + 38 ? 0 : 1; }
    void chip (Graphics& g, float x, float w, const String& t, Colour c = mint) { g.setColour (night); g.fillRect (x, 8.0f, w, 23.0f); text (g, t, x + w * 0.5f, 25, c, 20, 1); }
    // Ansicht: Kuhkopf oder Notenbloecke, das Gewaehlte leuchtet
    void paintView (Graphics& g)
    {
        static const char* cow[] = { ".1.......1.", ".11.....11.", "11111111111", "..1.111.1..", "..1111111..", "...11111...", "..2222222..", "..22.2.22..", "...22222..." };
        for (int i = 0; i < 2; ++i)
        {
            const bool on = (i == 0) == (proc.cows != 0); const float x = viewX + 27.0f * (float) i; g.setColour (on ? Colour (0xff5b2f9c) : night); g.fillRect (x, 8.0f, 26.0f, 23.0f); const Colour a = on ? Colours::white : Colour (0xff9d8fdc), b = on ? rose : a;
            if (i == 0) { for (int r = 0; r < 9; ++r) for (int c = 0; c < 11; ++c) if (const char z = cow[r][c]; z != '.') { g.setColour (z == '2' ? b : a); g.fillRect (x + 3.65f + (float) c * 1.7f, 11.9f + (float) r * 1.7f, 1.75f, 1.75f); } }
            else { g.setColour (a); g.fillRect (x + 4, 21.0f, 5.0f, 3.5f); g.fillRect (x + 10.5f, 13.0f, 5.0f, 3.5f); g.fillRect (x + 17, 17.0f, 5.0f, 3.5f); g.setOpacity (0.35f); g.fillRect (x + 4, 24.5f, 5.0f, 2.5f); g.fillRect (x + 10.5f, 16.5f, 5.0f, 10.5f); g.fillRect (x + 17, 20.5f, 5.0f, 6.5f); }
        }
    }
    // UNDO und REDO als gebogene Pfeile im Kaestchen, ganz rechts
    static void bow (Graphics& g, float x, bool right, bool can, bool over)
    {
        const Rectangle<float> r (x, 7.5f, 36, 24); g.setColour (can ? (over ? Colour (0xff3a2f86) : night) : Colour (0xff120e30)); g.fillRect (r); g.setColour (can ? mint : Colour (0xff4a4180)); g.drawRect (r, 1.2f);
        Path p; p.startNewSubPath (-6, -3); p.lineTo (2, -3); p.cubicTo (9, -3, 9, 7, 2, 7); p.lineTo (-3, 7); Path a; a.addTriangle (-9.5f, -3, -3.5f, -8, -3.5f, 2); const auto t = AffineTransform::scale (right ? -1.0f : 1.0f, 1).translated (x + 18, 19.0f); g.strokePath (p, PathStrokeType (2.4f), t); g.fillPath (a, t);
    }
    static String loopText (const hay::Settings& s)
    {
        const int n = s.total(), ticks = n * hay::kSpeedTicks[s.speed], bars = ticks / 96, rest = ticks % 96; String t ("LOOP "); if (n == 0) return "ALL SKIPPED";
        if (rest % 6 != 0) return t + String ((double) ticks / 96.0, 2) + " BARS"; if (bars) t << count (bars, " BAR", " BARS"); if (rest) t << (bars ? " + " : "") << rest / 6 << "/16"; return t;
    }
    void paintMain (Graphics& g)
    {
        const auto s = proc.settings(); const bool play = proc.playing.load(); const int mood = (s.drunk ? 1 : 0) | (s.stoned ? 2 : 0) | (s.spaced ? 4 : 0); const float t = time;
        const String name = proc.presetName + (proc.dirty ? " *" : ""); text (g, "<", 14, 26, mint, 24); text (g, ">", 34, 26, mint, 24); text (g, name, 56, 26, yellow, 22); nameEnd = 62 + widthOf (pixel (22), name);
        text (g, moodNames[mood], 296, 26, Colour (moodColours[mood]), 22, 1); chip (g, 358, 38, hay::kKeys[s.key]); chip (g, 400, 44, (s.octave > 0 ? "+" : "") + String (s.octave)); chip (g, 448, 84, hay::kScaleNames[s.scale]);
        const bool snd = proc.value ("sound") > 0.5f; chip (g, 540, 84, snd ? hay::kToneNames[tone()] : "MIDI", snd ? mint : rose); text (g, "<", 545, 25, lilac, 20); text (g, ">", 619, 25, lilac, 20, 2); chip (g, 632, 84, "DRAG MIDI"); paintView (g); const int over = isMouseOver() ? turnAt (getMouseXYRelative().toFloat()) : -1; for (int i = 0; i < 2; ++i) bow (g, turnX + 40.0f * (float) i, i == 1, i ? proc.history.canRedo() : proc.history.canUndo(), over == i);
        if (Time::getMillisecondCounter() < msgUntil) { text (g, msgB, talkX, 26, mint, 20, 2); text (g, msgA, talkX - 8 - widthOf (pixel (20), msgB), 26, rose, 20, 2); } else if (over >= 0) text (g, over ? "REDO" : "UNDO", talkX, 26, mint, 20, 2); else if (const int up = proc.transpose.load()) text (g, "KEYS " + String (up > 0 ? "+" : "") + String (up), talkX, 26, yellow, 20, 2); else text (g, loopText (s), talkX, 26, pale, 20, 2);

        Graphics::ScopedSaveState outer (g); g.reduceClipRegion (3, 34, SW - 6, SH - 37); g.setColour (Colour (0xff0d0a26)); g.fillRect (8, 36, 1024, 183);
        for (int n = 0; n < 10; n += hay::kScaleSize[s.scale]) { const float y = topY ((float) n) + bale; const float dash[] = { 4, 5 }; g.setColour (violet.withAlpha (0.5f)); g.drawDashedLine ({ 8, y, 1032, y }, dash, 2, 1.0f); }
        if (proc.cows == 0) { paintClean (g, s, play); for (int k = 0; k < 8; ++k) paintHops (g, s, k, play); return; }
        g.setColour (Colour (0xffffe9a0)); g.fillEllipse (987, 49, 26, 26); g.setColour (Colour (0xff0d0a26)); g.fillEllipse (982, 46, 24, 24);
        if (s.spaced > 0) for (int j = 0; j < 6 + roundToInt (40 * jmin (1.0f, s.spaced * 2)); ++j) { const float z = j % 7 ? 1.6f : 2.6f; g.setColour ((j % 5 ? pale : Colours::white).withAlpha (0.3f + 0.5f * std::abs (std::sin (t * 0.8f + (float) j)))); g.fillRect (14 + std::fmod ((float) j * 137.5f, 1010.0f), 40 + std::fmod ((float) j * 61.8f, 150.0f), z, z); }
        if (s.stoned > 0) for (int j = 0; j < 7; ++j) { const float u = std::fmod (t * 0.05f + (float) j * 0.145f, 1.0f), x = -60 + u * 1160, y = 90 + (float) (j * 37 % 90) + std::sin (t * 0.5f + (float) j) * 8; g.setColour (Colour (0xff8dff6a).withAlpha (0.1f * jmin (1.5f, 0.3f + s.stoned * 1.4f) * std::sin (u * MathConstants<float>::pi))); g.fillEllipse (x - 95, y - 13, 190, 26); }

        for (int k = 0; k < 8; ++k) paintStack (g, s, k);
        g.setColour (Colour (0xff5b46b0)); g.fillRect (8.0f, ground - 0.5f, 1024.0f, 1.5f); if (play && cow.next != cow.at && s.live (cow.next)) paintRoute (g);
        for (auto& q : straw) { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (q.turn + q.life * 3).translated (q.x, q.y)); g.setColour (yellow.withAlpha (q.life)); g.fillRect (-5.0f, -0.8f, 10.0f, 1.6f); }
        for (auto& q : ghosts) if (q.life >= 0) { const float w = 76.0f - (float) q.j * 16; g.setColour (lilac.withAlpha ((1 - q.life) * (0.75f - (float) q.j * 0.15f))); g.drawRoundedRectangle (colX (q.at) - w / 2 + std::sin (q.life * 5 + (float) q.j) * 6, q.y - 48 - q.life * 60, w, 9, 3, 1.6f); }
        paintCow (g, s, mood, play); for (int k = 0; k < 8; ++k) paintHops (g, s, k, play);
    }
    // ---------------------------------------------------------------- COWS aus: nur Noten, Weg und Abspielpunkt
    Point<float> spot (const hay::Settings& s, int k, int hop, float note) const { const int n = s.stack[k].hops; const auto r = hopArea (k, n, jlimit (0, n - 1, hop)); return { r.getCentreX(), topY (note) - 8 }; }
    void paintClean (Graphics& g, const hay::Settings& s, bool play)
    {
        for (int n = 0; n <= 10; ++n) { g.setColour (violet.withAlpha (n % hay::kScaleSize[s.scale] ? 0.1f : 0.0f)); g.fillRect (8.0f, ground - (float) n * bale, 1024.0f, 1.0f); }
        for (int k = 0; k < 8; ++k)
        {
            const auto& a = s.stack[k]; const bool on = s.live (k), here = play && k == cow.at; const float al = on ? 1.0f : 0.25f, y = topY (lift[k]), x = colX (k) - stripW / 2;
            g.setGradientFill (ColourGradient (violet.withAlpha ((here ? 0.42f : 0.24f) * al), 0, y, violet.withAlpha (0.03f), 0, ground, false)); g.fillRect (x, y, stripW, ground - y);
            for (int j = 0; j < a.hops; ++j)
            {
                auto r = hopArea (k, a.hops, j).withY (y).withHeight (bale - 2.0f); const int st = a.hop[j]; const bool quiet = st == hay::Silent, hit = here && j == cow.hop, joined = a.hold && ! quiet && j + 1 < a.hops && a.hop[j + 1] != hay::Silent; if (joined) r = r.withWidth (r.getWidth() + hopGap);
                if (quiet) { g.setColour ((hit ? pale : violet).withMultipliedAlpha (0.55f * al)); g.drawRect (r.reduced (0, 0.5f), 1.0f); continue; }
                const float lit = (hit || (here && a.hold)) ? glow[k] : 0.0f; if (lit > 0.05f) { g.setColour (pink.withAlpha (0.25f * lit)); g.fillRoundedRectangle (r.expanded (5), 5); }
                g.setColour ((st == hay::Loud ? mint : Colour (0xff3f9d9b)).interpolatedWith (pink, jmin (1.0f, lit * 1.4f)).withMultipliedAlpha (al)); g.fillRect (r);
            }
            if (! on) text (g, "SKIPPED", colX (k), y - 6, Colour (0xff8f84c4), 18, 1);
        }
        g.setColour (Colour (0xff5b46b0)); g.fillRect (8.0f, ground - 0.5f, 1024.0f, 1.5f); if (! play) return;
        for (auto& q : ghosts) if (q.life >= 0) { const float w = 60.0f - (float) q.j * 14; g.setColour (lilac.withAlpha ((1 - q.life) * 0.7f)); g.fillRect (colX (q.at) - w / 2, q.y - 14 - q.life * 60, w, 2.0f); }
        const float e = smooth (cow.walk); const auto to = spot (s, cow.at, cow.hop, lift[cow.at] + (float) cow.slip), from = spot (s, cow.from, cow.fromHop, cow.y0);
        if (cow.next != cow.at && s.live (cow.next)) { const auto n = spot (s, cow.next, 0, lift[cow.next]); const float dash[] = { 3, 5 }; g.setColour ((cow.wild ? pink : pale).withAlpha (0.6f)); g.drawDashedLine ({ to, n }, dash, 2, cow.wild ? 2.0f : 1.4f); g.drawEllipse (Rectangle<float> (9, 9).withCentre (n), 1.4f); }
        if (cow.slip != 0) { g.setColour (pink); g.drawRect (hopArea (cow.at, s.stack[cow.at].hops, cow.hop).withY (to.y + 8).withHeight (bale - 2), 1.6f); }
        const auto p = cow.at != cow.from || cow.walk < 1 ? from + (to - from) * e : to; if (cow.walk < 1) { g.setColour (cream.withAlpha (0.5f * (1 - e))); g.drawLine ({ from, p }, 2.0f); }
        g.setColour (cream.withAlpha (0.18f + 0.2f * glow[cow.at])); g.fillEllipse (Rectangle<float> (20, 20).withCentre (p)); g.setColour (cream); g.fillEllipse (Rectangle<float> (9, 9).withCentre (p));
    }
    void paintStack (Graphics& g, const hay::Settings& s, int k)
    {
        const bool now = k == cow.at, on = s.live (k); const float x = colX (k), h = lift[k] + 1, sq = squash[k] * 1.2f, al = on ? (now ? 1.0f : 0.74f) : 0.18f; const int n = (int) std::ceil (h - 0.02f);
        for (int j = 0; j < n; ++j)
        {
            const float f = jmin (1.0f, h - (float) j), y = ground - ((float) j + f) * bale + sq * (float) (j + 1) / h, w = 76.0f - (float) (j % 2) * 5, X = x - w / 2 + (float) ((k * 7 + j * 5) % 5 - 2);
            g.setColour ((now && glow[k] > 0.05f && j == n - 1 ? pink : now ? hayCol : Colour (0xffc98f2c)).withAlpha (al)); g.fillRoundedRectangle (X, y, w, bale * f - 1.5f, 3); if (f < 0.5f) continue;
            g.setColour (Colour (0xffffe6a3).withAlpha (al)); for (int z = 0; z < 6; ++z) { const float u = X + 5 + (float) z * 12 + (float) ((j * 3 + z * 5) % 4); g.drawLine (u, y + 3 + (float) (z % 3), u + 6, y + 4 + (float) ((z + j) % 4), 1.0f); }
            g.setColour (Colour (0xff7a4c1c).withAlpha (al)); for (float q : { 0.27f, 0.73f }) g.fillRect (X + w * q - 0.8f, y, 1.6f, bale - 1.5f);
        }
        if (! on) text (g, "SKIPPED", x, topY (lift[k]) - 6, Colour (0xff8f84c4), 18, 1);
    }
    void paintRoute (Graphics& g)
    {
        const float x0 = colX (cow.at), x1 = colX (cow.next), d = x1 > x0 ? 1.0f : -1.0f, y0 = topY (lift[cow.at]) - 16, y1 = topY (lift[cow.next]) - 5, my = jmax (-6.0f, jmin (y0, y1) - 34 - std::abs (x1 - x0) * 0.05f); const Colour c = cow.wild ? pink : Colour (0xff8f7be0);
        Path p, q; p.startNewSubPath (x0 + d * 34, y0); p.quadraticTo ((x0 + x1) / 2, my, x1, y1); const float dash[] = { 3, 6 }; PathStrokeType (cow.wild ? 2.4f : 1.7f).createDashedStroke (q, p, dash, 2); g.setColour (c); g.fillPath (q);
        Path a; a.addTriangle (x1 - 5, y1 - 7, x1 + 5, y1 - 7, x1, y1); g.fillPath (a); if (cow.wild) text (g, "HAYWIRE", (x0 + x1) / 2, jmax (52.0f, (my + jmin (y0, y1)) / 2), pink, 18, 1);
    }
    static constexpr float stripW = 102, hopGap = 4;
    static Rectangle<float> hopArea (int k, int hops, int j) { const float w = (stripW + hopGap) / (float) hops; return { colX (k) - stripW / 2 + (float) j * w, 243, w - hopGap, 22 }; }
    void paintHops (Graphics& g, const hay::Settings& s, int k, bool play)
    {
        const auto& a = s.stack[k]; const float al = a.skip ? 0.3f : 1.0f; const bool now = k == cow.at && play;
        for (int j = 0; j < a.hops; ++j)
        {
            auto r = hopArea (k, a.hops, j); const int st = a.hop[j]; const bool quiet = st == hay::Silent, hit = now && j == cow.hop; if (a.hold && ! quiet && j + 1 < a.hops && a.hop[j + 1] != hay::Silent) r = r.withWidth (r.getWidth() + hopGap);
            if (proc.cows == 0)      // ohne Huf: Balken fuer normal und laut, Rahmen fuer still
            {
                const float tall = st == hay::Loud ? 16.0f : 8.0f; g.setColour (Colour (0xff120e30).withMultipliedAlpha (al)); g.fillRect (r); g.setColour ((hit ? pink : quiet ? violet : st == hay::Loud ? mint : Colour (0xff3f9d9b)).withMultipliedAlpha (al)); const auto b = r.withTop (r.getBottom() - tall);
                if (quiet) g.drawRect (r.withTop (r.getBottom() - 8).reduced (0.5f, 0), 1.0f); else g.fillRect (b); continue;
            }
            g.setColour ((hit ? (quiet ? Colour (0xff5b2f9c) : pink) : quiet ? Colour (0xff120e30) : st == hay::Loud ? Colour (0xffb9791f) : Colour (0xff4a3414)).withMultipliedAlpha (al)); g.fillRect (r);
            if (! quiet) { g.setColour ((hit ? Colours::white : hayCol).withMultipliedAlpha (al)); g.fillRect (r.withTop (r.getBottom() - 2)); if (st == hay::Loud) g.fillRect (r.withHeight (2)); }
            const float z = st == hay::Loud ? 1.2f : 1.0f; Path hoof; for (float d : { -1.0f, 1.0f }) { hoof.startNewSubPath (d, -6); hoof.quadraticTo (d * 5.5f, -4, d * 5, 3); hoof.quadraticTo (d * 3, 6, d, 3.5f); hoof.closeSubPath(); }
            hoof.applyTransform (AffineTransform::scale (z).translated (r.getCentreX(), 254)); g.setColour ((hit || st == hay::Loud ? Colours::white : quiet ? Colour (0xff7a69bd) : Colour (0xffffd073)).withMultipliedAlpha (al)); if (quiet) g.strokePath (hoof, PathStrokeType (1.2f)); else g.fillPath (hoof);
        }
    }
    void paintCow (Graphics& g, const hay::Settings& s, int mood, bool play)
    {
        const float t = time, e = smooth (cow.walk), target = topY (lift[cow.at]), pi = MathConstants<float>::pi; float x = cow.far ? colX (cow.at) : jmap (e, colX (cow.from), colX (cow.at)), y = cow.far ? target - (1 - e) * 24 : jmap (e, topY (cow.y0), target) - std::sin (cow.walk * pi) * 16;
        y -= std::sin (cow.jump * pi) * (cow.soft ? 4.0f : 9.0f) + (s.spaced ? 8 + std::sin (t * 1.6f) * 4 : s.stoned ? 2 + std::sin (t * 1.3f) * 2 : 0); y = jmax (y, 82.0f);
        const float lean = (cow.walk < 1 ? -0.12f * std::cos (cow.walk * pi) : cow.crazy > 0 ? std::sin (t * 22) * 0.06f * cow.crazy : 0) + std::sin (t * 2.3f) * 0.26f * jmin (0.7f, s.drunk) + (s.spaced ? std::sin (t * 0.9f) * 0.1f : 0), duck = cow.walk < 1 || cow.jump < 1 ? 0 : squash[cow.at] * 0.5f, z = 0.56f;
        {
            Graphics::ScopedSaveState save (g); const float al = ! play ? 0.55f : cow.far ? 0.25f + 0.75f * e : 1.0f; if (al < 1) g.beginTransparencyLayer (al);
            { Graphics::ScopedSaveState in (g); g.addTransform (AffineTransform::rotation (lean).scaled (1 + duck * 0.12f, 1 - duck * 0.3f).scaled (cow.face * z, z).translated (x - cow.face * 9, y + 0.5f)); drawCow (g, mood, glow[cow.at]); } if (al < 1) g.endTransparencyLayer();
        }
        if (cow.sayTime > 0) { static const char* words[] = { "", "HIC", "OOPS", "HUH" }; const String w = words[cow.say]; const float X = jlimit (40.0f, 1000.0f, x + cow.face * 60), Y = jlimit (52.0f, 170.0f, y - 44), a = jlimit (0.0f, 1.0f, cow.sayTime * 3), n = widthOf (pixel (19), w) + 12; g.setColour (cream.withAlpha (a)); g.fillRoundedRectangle (X - n / 2, Y - 14, n, 19, 5); text (g, w, X, Y + 1, dark.withAlpha (a), 19, 1); }
    }
    // Kuh, Fuesse bei 0/0, Blick nach rechts
    void drawCow (Graphics& g, int mood, float sing)
    {
        const float t = time, rx = 35, ry = 20, cy = -41; const Colour col = lilac, dk = plum; auto line = [&] (std::initializer_list<float> q, float w = 2.6f) { Path p; auto i = q.begin(); p.startNewSubPath (i[0], i[1]); for (size_t n = 2; n < q.size(); n += 2) p.lineTo (i[n], i[n + 1]); g.setColour (col); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
        auto dot = [&] (float x, float y, float a, float b, Colour f, bool edge = false) { g.setColour (f); g.fillEllipse (x - a, y - b, 2 * a, 2 * b); if (edge) { g.setColour (col); g.drawEllipse (x - a, y - b, 2 * a, 2 * b, 2.6f); } }; auto shape = [&] (const Path& p, float w = 2.6f) { g.setColour (dk); g.fillPath (p); g.setColour (col); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
        int j = 0; for (float k : { -0.68f, -0.42f, 0.4f, 0.64f }) { const float s = std::sin (t * 5 + (float) j++ * 2) * 1.2f, a = rx * k, b = cy + ry * 0.72f; Path p; p.startNewSubPath (a - 4, b); p.lineTo (a - 3 + s, 0); p.lineTo (a + 4 + s, 0); p.lineTo (a + 4, b); shape (p); }
        const float wag = std::sin (t * 4 + 1) * 7; { Path p; p.startNewSubPath (-rx + 2, cy - ry * 0.3f); p.quadraticTo (-rx - 14, cy - 6, -rx - 10 + wag * 0.5f, cy + 14); g.setColour (col); g.strokePath (p, PathStrokeType (2.6f)); } dot (-rx - 10 + wag * 0.5f, cy + 17, 3.5f, 5, col);
        dot (-4, cy + ry, 9, 6, rose); g.setColour (rose); g.fillRect (-9.0f, cy + ry + 3, 3.0f, 6.0f); g.fillRect (-2.0f, cy + ry + 3, 3.0f, 6.0f);
        Path body; body.addRoundedRectangle (-rx, cy - ry, rx * 2, ry * 2, ry * 0.85f); g.setColour (dk); g.fillPath (body); { Graphics::ScopedSaveState save (g); g.reduceClipRegion (body); const float spots[3][4] = { { -0.6f, -0.4f, 0.3f, 0.5f }, { 0.05f, 0.35f, 0.28f, 0.5f }, { 0.45f, -0.6f, 0.25f, 0.45f } }; for (auto& q : spots) dot (q[0] * rx, cy + q[1] * ry, q[2] * rx, q[3] * ry, col.withAlpha (0.75f)); } g.setColour (col); g.strokePath (body, PathStrokeType (2.6f));
        Graphics::ScopedSaveState head (g); g.addTransform (AffineTransform::translation (rx + 5, cy - ry * 0.55f + std::sin (t * 2.4f + 1) * 1.5f)); line ({ -6, -12, -9, -20 }); line ({ 7, -12, 11, -20 });
        { Path p; p.startNewSubPath (-10, -7); p.quadraticTo (-23, -14, -20, 0); p.quadraticTo (-14, 3, -10, 0); p.closeSubPath(); shape (p); } { Path p; p.addRoundedRectangle (-12, -13, 27, 27, 9); shape (p); }
        const float mo = sing * 7; if (mo > 0.5f) dot (6, 17 + mo * 0.5f, 9, 3 + mo * 0.7f, pink, true); dot (6, 12, 13, 7.5f, rose, true); dot (1, 11, 1.7f, 1.7f, dark); dot (11, 11, 1.7f, 1.7f, dark);
        const bool D = mood & 1, S = mood & 2, O = mood & 4, blink = mood == 0 && std::fmod (t * 0.7f + 1.3f, 3.0f) < 0.1f;
        if (blink) { line ({ -5, -3, 0, -3 }, 2); line ({ 7, -3, 12, -3 }, 2); }
        else
        {
            const Colour white = S ? Colour (0xffff9db0) : Colours::white; const float r = mood ? 4.4f : 3.6f, p = O && ! D && ! S ? 1.2f : 1.8f; dot (-2, -3, r, r, white); dot (9, -3, r, r, white); dot (D ? -4.0f : -1.5f, S ? -0.8f : -2.4f, p, p, dark); dot (D ? 10.5f : 9.5f, D && ! S ? -4.5f : S ? -0.8f : -2.4f, p, p, dark);
            if (S) { g.setColour (dk); g.fillRect (-7.0f, -8.5f, 10.0f, 6.0f); g.fillRect (4.0f, -8.5f, 10.0f, 6.0f); line ({ -7, -2.5f, 3, -2.5f }, 2); line ({ 4.5f, -2.5f, 14, -2.5f }, 2); } if (D) dot (-7, 5, 3, 2, pink.withAlpha (0.7f)); if (! mood) { line ({ -5, -6, -8, -9 }, 1.5f); line ({ 12, -6, 15, -9 }, 1.5f); }
        }
        if (O) { g.setColour (mint.withAlpha (0.13f)); g.fillEllipse (-24, -26, 54, 54); g.setColour (Colour (0xffd9fff8)); g.drawEllipse (-24, -26, 54, 54, 2); Path a; a.addCentredArc (3, 1, 20, 20, 0, -1.2f, -0.4f, true); g.strokePath (a, PathStrokeType (3, PathStrokeType::curved, PathStrokeType::rounded)); }
    }

    // ---------------------------------------------------------------- Presetliste
    static constexpr int cols = 3; static constexpr float listX = 122, cellW = 304, rowH = 31.5f;
    void paintBrowser (Graphics& g)
    {
        text (g, proc.presetName, 14, 26, yellow, 22); text (g, String (proc.presetIndex + 1) + "/" + String (hay::kNumPresets), 300, 26, rose, 20); text (g, "CLOSE", 1026, 26, mint, 22, 2);
        for (int i = 0; i < hay::kBanks; ++i) { const float y = 38 + (float) i * 31.5f; if (i == bank) { g.setColour (Colour (0xff5b2f9c)); g.fillRect (10.0f, y, listX - 20, 30.0f); } text (g, hay::kBankNames[i], 16, y + 21, i == bank ? Colours::white : rose, 20); }
        for (int q = 0; q < hay::bankStart (bank + 1) - hay::bankStart (bank); ++q) { const int i = hay::bankStart (bank) + q; const float x = listX + (float) (q % cols) * cellW, y = 38 + (float) (q / cols) * rowH; const bool on = names (i) == proc.presetName; if (on) { g.setColour (pink); g.fillRect (x, y, cellW - 4, rowH - 2); } text (g, names (i), x + 6, y + 21, on ? dark : mint, 22); }
    }
    static const String& names (int i) { static const StringArray all = [] { StringArray a; for (int n = 0; n < hay::kNumPresets; ++n) a.add (String (hay::makePreset (n).name)); return a; }(); return all.getReference (i); }

    // ---------------------------------------------------------------- Maus
    String getTooltip() override
    {
        if (isMouseButtonDown() || browser) return {}; const auto p = getMouseXYRelative().toFloat();
        if (p.y < 34)
        {
            if (p.x < 28) return "Previous preset."; if (p.x < 50) return "Next preset."; if (p.x < nameEnd) return "Opens the list of presets.";
            if (const int turn = turnAt (p); turn >= 0) return turn ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too.";
            if (p.x >= viewX - 4) return p.x < viewX + 26 ? "Shows the cow and the hay. The sound stays the same." : "Shows plain notes without cow and hay. The sound stays the same.";
            if (p.x >= 356 && p.x < 398) return "The key. Click for the next one, Shift-click goes back."; if (p.x >= 398 && p.x < 446) return "Moves everything by octaves. Click goes up, Shift-click goes down."; if (p.x >= 446 && p.x < 536) return "The scale all notes come from. Click for the next one, Shift-click goes back.";
            if (p.x >= 536 && p.x < 628) return "The built-in sound. Presets bring their own. At MIDI it stays silent and only plays your synth."; if (p.x >= 628 && p.x < 718) return "Drag this into a clip slot to get the melody as MIDI, 4 bars or 8 with HOME at 8."; if (p.x > 740) return "How long one round of all stacks is."; return {};
        }
        if (p.y >= 241) return "One field per hop. Click for normal, loud or silent. Drag sideways for more or fewer hops."; return "Drag up or down to set the note. Drag across to paint a melody.";
    }
    int tone() const { return jlimit (0, hay::kTones - 1, roundToInt (proc.value ("tone"))); }
    void nextTone (bool left)      // PLUCK, BASS, KEYS, BELL, MIDI
    {
        const bool on = proc.value ("sound") > 0.5f, back = left || ModifierKeys::currentModifiers.isShiftDown() || ModifierKeys::currentModifiers.isPopupMenu(); int n = (on ? tone() : hay::kTones) + (back ? hay::kTones : 1); n %= hay::kTones + 1;
        if (n < hay::kTones) proc.setParam ("tone", (float) n); proc.setParam ("sound", n < hay::kTones ? 1.0f : 0.0f); message ("SOUND", n < hay::kTones ? hay::kToneNames[n] : "OFF, MIDI ONLY");
    }
    static int column (float x) { return jlimit (0, 7, (int) std::floor ((x - 8) / 128)); }
    void setNote (Point<float> p) { const int k = column (p.x), n = jlimit (0, 9, roundToInt ((ground - p.y) / bale - 1)); proc.setParam (HayProcessor::sid (k, "Note"), (float) n); proc.dirty = true; message ("STACK " + String (k + 1), HayProcessor::noteName (hay::pitch (proc.settings(), n))); }
    void setHops (int k, int n) { proc.setParam (HayProcessor::sid (k, "Hops"), (float) jlimit (1, 8, n)); proc.dirty = true; message ("STACK " + String (k + 1), count (jlimit (1, 8, n), " HOP", " HOPS")); }
    void cycle (const char* id, int n, const char* label, const char* const* names_, int first = 0) { const int v = (roundToInt (proc.value (id)) - first + (ModifierKeys::currentModifiers.isShiftDown() || ModifierKeys::currentModifiers.isPopupMenu() ? n - 1 : 1)) % n + first; proc.setParam (id, (float) v); proc.dirty = true; message (label, names_ ? String (names_[v]) : (v > 0 ? "+" : "") + String (v)); }
    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; mode = None; moved = false;
        if (browser)
        {
            if (p.y < 34) { if (p.x > 960) browser = false; } else if (p.x < listX - 6) bank = jlimit (0, hay::kBanks - 1, (int) ((p.y - 38) / 31.5f));
            else { const int c = (int) ((p.x - listX) / cellW), r = (int) ((p.y - 38) / rowH); if (c >= 0 && c < cols && r >= 0 && hay::bankStart (bank) + r * cols + c < hay::bankStart (bank + 1)) proc.loadPreset (hay::bankStart (bank) + r * cols + c); } repaint(); return;
        }
        if (p.y < 34)
        {
            if (p.x < 28) proc.loadPreset (proc.presetIndex - 1); else if (p.x < 50) proc.loadPreset (proc.presetIndex + 1); else if (p.x < nameEnd) { browser = true; bank = hay::bankOf (proc.presetIndex); }
            else if (const int turn = turnAt (p); turn >= 0) { const auto what = turn ? proc.history.redo() : proc.history.undo(); message (turn ? "REDO" : "UNDO", what.isNotEmpty() ? what : String ("NOTHING LEFT")); }
            else if (p.x >= viewX - 4 && p.x < viewX + 57) { const bool cows = p.x < viewX + 26; ed.setCows (cows); message ("VIEW", cows ? "COW AND HAY" : "PLAIN NOTES"); }
            else if (p.x >= 356 && p.x < 398) cycle ("key", 12, "KEY", hay::kKeys); else if (p.x >= 398 && p.x < 446) cycle ("octave", 6, "OCTAVE", nullptr, -1); else if (p.x >= 446 && p.x < 536) cycle ("scale", hay::kScales, "SCALE", hay::kScaleNames);
            else if (p.x >= 536 && p.x < 628) nextTone (p.x < 562); else if (p.x >= 628 && p.x < 718) { mode = Clip; message ("DRAG", "INTO A CLIP"); } repaint(); return;
        }
        const int k = column (p.x); const float x = p.x - (colX (k) - stripW / 2); stack = k; const auto s = proc.settings();
        if (p.y >= 241) { mode = Hops; hops0 = s.stack[k].hops; hopAt = jlimit (0, hops0 - 1, (int) std::floor (x / ((stripW + hopGap) / (float) hops0))); return; }
        mode = Notes; setNote (p);
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (mode == Notes) setNote (e.position);
        else if (mode == Hops) { const int n = jlimit (1, 8, hops0 + roundToInt ((e.position.x - e.mouseDownPosition.x) / 15)); if (moved || n != hops0) { moved = true; if (n != proc.settings().stack[stack].hops) setHops (stack, n); } }
        else if (mode == Clip && e.getDistanceFromDragStart() > 6) { mode = None; const auto f = proc.writeMidiClip(); if (f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this); }
    }
    void mouseUp (const MouseEvent&) override { if (mode == Hops && ! moved) { const int v = (proc.getHop (stack, hopAt) + 1) % 3; proc.setHop (stack, hopAt, v); const char* w[] = { "NORMAL", "LOUD", "SILENT" }; message ("HOP " + String (hopAt + 1), w[v]); } mode = None; }

    struct Cow { int at = 0, from = 0, fromHop = 0, slip = 0, hop = 0, next = 1, say = 0; float y0 = 0, walk = 1, walkTime = 0.15f, jump = 1, jumpTime = 0.2f, face = 1, crazy = 0, sayTime = 0; bool wild = false, soft = false, far = false; } cow;
    struct Straw { float x, y, vx, vy, life, turn; }; struct Ghost { int at; float y, life; int j; }; std::vector<Straw> straw; std::vector<Ghost> ghosts;
    enum Mode { None, Notes, Hops, Clip } mode = None; int stack = 0, hopAt = 0, hops0 = 1, bank = 0; bool moved = false, browser = false;
    HayEditor& ed; HayProcessor& proc; float lift[8] {}, glow[8] {}, fade[8] { 3, 3, 3, 3, 3, 3, 3, 3 }, squash[8] {}, time = 0, flash = 0, nameEnd = 200; uint32 msgUntil = 0; String msgA, msgB; Random dice;
};

// Pegel als Lampenreihe im Displayrahmen, 3 dB je Lampe, die oberste ist 0 dB
struct HayEditor::Meter : Component, SettableTooltipClient
{
    static constexpr int count = 13; static constexpr float gap = 19.5f;
    explicit Meter (HayProcessor& p) : proc (p) { setTitle ("Level"); setTooltip ("How loud the built-in sound is. If the top lamp turns red, turn MASTER down. Dark at MIDI."); }
    static int lamps (float peak) { return peak < 0.0158f ? 0 : jlimit (0, count, (int) std::floor (Decibels::gainToDecibels (peak) / 3 + 0.01f) + count); }
    void tick()
    {
        const float now = proc.level.exchange (0); shown = jmax (now, shown * 0.86f); if (now >= top) { top = now; hold = 30; } else if (hold > 0) --hold; else top *= 0.9f;
        const int a = lamps (shown), b = lamps (top); if (a != lit || b != peak) { lit = a; peak = b; repaint(); }
    }
    void paint (Graphics& g) override
    {
        for (int i = 0; i < count; ++i)
        {
            const Point<float> c ((float) getWidth() * 0.5f, (float) getHeight() - 7 - (float) i * gap); const bool on = i < lit || (peak > 0 && i == peak - 1); const Colour q = i == count - 1 ? Colour (0xffff3a28) : i >= count - 3 ? yellow : mint;
            auto dot = [&] (float r) { return Rectangle<float> (2 * r, 2 * r).withCentre (c); };
            if (on) { ColourGradient glow (q.withAlpha (0.45f), c, q.withAlpha (0.0f), c.translated (7, 0), true); g.setGradientFill (glow); g.fillEllipse (dot (7)); }
            g.setColour (Colour (0xff050507)); g.fillEllipse (dot (3.9f)); g.setColour (Colours::white.withAlpha (0.13f)); g.drawEllipse (dot (3.9f), 0.8f);
            g.setColour (on ? q : q.withMultipliedBrightness (0.2f).withMultipliedSaturation (0.7f)); g.fillEllipse (dot (2.8f)); g.setColour (Colours::white.withAlpha (on ? 0.7f : 0.18f)); g.fillEllipse (Rectangle<float> (1.6f, 1.6f).withCentre (c.translated (-0.9f, -1.0f)));
        }
    }
    HayProcessor& proc; float shown = 0, top = 0; int lit = 0, peak = 0, hold = 0;
};

//==============================================================================
struct HayEditor::Device : Component
{
    explicit Device (HayEditor& e) : ed (e), proc (e.proc), screen (e), meter (e.proc)
    {
        setOpaque (true); shots[0] = picture (BinaryData::metall_jpg, BinaryData::metall_jpgSize); shots[1] = picture (BinaryData::holz_jpg, BinaryData::holz_jpgSize); shots[2] = picture (BinaryData::fell_jpg, BinaryData::fell_jpgSize); lit = picture (BinaryData::an_jpg, BinaryData::an_jpgSize); cutLevers();
        title = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize); addAndMakeVisible (screen); screen.setBounds (40, 130, SW, SH); addAndMakeVisible (meter); meter.setBounds (1081, 141, 14, 248);
        for (int k = 0; k < 8; ++k) { const float x = 112.0f + 128.0f * (float) k; const String n = "STACK " + String (k + 1); knob ({ HayProcessor::sid (k, "Note"), n, "NOTE", x - 19, 508, 32, 557, 21, "The note this stack plays, in ten steps of the scale. Turn right for higher." }); knob ({ HayProcessor::sid (k, "Hops"), n, "HOPS", x - 28, 606, 23, 645, 18, "How often the note repeats before moving on, 1 to 8 times." });
            add ({ 114 + 128 * k, 580, 54, 27 }, "HOLD joins the hops into one long note, up to the next silent one.", [this, k] { flip (k, "Hold", "HELD", "NOT HELD"); }); add ({ 114 + 128 * k, 607, 54, 27 }, "SKIP leaves this stack out. Its settings are kept.", [this, k] { flip (k, "Skip", "SKIPPED", "BACK IN"); }); }
        knob ({ "route", "ROUTE", "ROUTE", 70, 754, 30, 807, 20, "The order the stacks are played in: onward, backward, there and back, zigzag or every third." }); knob ({ "speed", "ONE HOP", "SPEED", 333, 754, 30, 807, 20, "How long one hop lasts. Left is slow (1/4), right is fast (1/32)." }); knob ({ "length", "LENGTH", "LENGTH", 414, 754, 27, 807, 20, "How long each note rings. Left is short and dry, right almost runs into the next one." }); knob ({ "swing", "SWING", "SWING", 490, 754, 27, 807, 20, "Pushes every second hop later, for a shuffle. Fully left is straight." }); knob ({ "home", "HOME", "HOME", 146, 754, 27, 807, 20, "Starts the melody over every 1, 2, 4 or 8 bars. Fully left it never does and drifts against the beat." }); knob ({ "wire", "HAYWIRE", "HAYWIRE", 227, 754, 34, 807, 20, "Chance. Jumps to other stacks, further up it adds quick double notes. Your melody stays stored." });
        knob ({ "drunk", "DRUNK", "DRUNK", 582, 754, 32, 807, 20, "Stumbles around the beat, steps back and hits a wrong neighbour now and then. Fully left is sober." }); knob ({ "stoned", "STONED", "STONED", 664, 754, 32, 807, 20, "Hangs behind the beat, forgets hops and gets stuck on a stack. Fully left is off." }); knob ({ "spaced", "SPACED OUT", "SPACED OUT", 757, 754, 32, 807, 19, "Adds three quieter notes after each one, up to two octaves higher. Turn it up to hear them louder." });
        knob ({ "master", "MASTER", "MASTER", 1041, 754, 34, 807, 20, "How loud the built-in sound is. Double-click for 0 dB. Your MIDI notes, presets and RANDOM leave it alone." });
        for (auto& l : levers) add ({ l.x - 38, 710, 76, 86 }, l.tip, [this, l] { const bool on = proc.value (l.id) > 0.5f; proc.setParam (l.id, on ? 0.0f : 1.0f); if (String (l.id) != "run") proc.dirty = true; screen.message (l.label, on ? "OFF" : l.on); repaint(); });
        add ({ 899, 722, 64, 64 }, "Rolls a new melody with new hops, moods and chance. The sound stays as it is.", [this] { proc.randomise(); rnd = 6; screen.browser = false; repaint(); });
        add ({ 30, 862, 60, 34 }, "Click for the normal size, 90%.", [this] { proc.sizePercent = 90; ed.applySize(); screen.message ("SIZE", "90%"); }); add ({ 92, 862, 32, 34 }, "Makes the window smaller.", [this] { ed.stepSize (-1); }); add ({ 124, 862, 32, 34 }, "Makes the window bigger.", [this] { ed.stepSize (1); });
        add ({ 850, 26, 230, 66 }, "HAY-WIRE " JucePlugin_VersionString, {}); badge = presses.getLast(); badge->setMouseCursor (MouseCursor::NormalCursor); const char* looks[] = { "Look 1: metal", "Look 2: wood", "Look 3: cowhide" }; for (int i = 0; i < 3; ++i) add ({ 547 + 32 * i, 862, 32, 34 }, looks[i], [this, i] { ed.setLook (i + 1); });
    }
    // Schildchen oben links auf jeder Platte
    void plate (Graphics& g, float x, float y, const String& t)
    {
        if (! near (g, { (int) x - 4, (int) y - 4, 200, 34 })) return; GlyphArrangement a; a.addLineOfText (tim (17), t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (x, y, b.getWidth() + 20, 21);
        g.setColour (Colours::black.withAlpha (0.38f)); g.fillRoundedRectangle (r.translated (1.2f, 2.2f), 2); g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
        handText (g, t, r.getCentreX(), r.getCentreY(), 17, 1, cream, 0.5f);
    }
    // Umgelegter Hebel mit weichem Rand, damit der Schatten keine Kante bekommt
    static Rectangle<int> leverArea (const Lever& l) { return { l.x - 48, 692, 96, 142 }; }
    void cutLevers()
    {
        for (auto& l : levers)
        {
            const auto r = leverArea (l) * 2; Image i (Image::ARGB, r.getWidth(), r.getHeight(), true); { Graphics g (i); g.drawImageAt (lit, -r.getX(), -r.getY()); } Image::BitmapData d (i, Image::BitmapData::readWrite);
            for (int y = 0; y < d.height; ++y) for (int x = 0; x < d.width; ++x) { auto soft = [] (int a, int n) { return smooth (jlimit (0.0f, 1.0f, (float) jmin (a, n - 1 - a) / 28.0f)); }; d.setPixelColour (x, y, d.getPixelColour (x, y).withMultipliedAlpha (soft (x, d.width) * soft (y, d.height))); }
            thrown[&l - levers] = i;
        }
    }
    void flip (int k, const char* what, const char* yes, const char* no) { const auto id = HayProcessor::sid (k, what); const bool on = proc.value (id) > 0.5f; proc.setParam (id, on ? 0.0f : 1.0f); proc.dirty = true; screen.message ("STACK " + String (k + 1), on ? no : yes); repaint (0, 430, W, 236); }
    // Feine Rille zwischen zwei Stapeln
    void groove (Graphics& g, float x, float y, float h) { for (int i = 0; i < 2; ++i) { const Colour c = i ? Colours::white.withAlpha (0.3f) : Colour (0xff14110f).withAlpha (0.55f); ColourGradient q (c.withAlpha (0.0f), 0, y, c.withAlpha (0.0f), 0, y + h, false); q.addColour (0.15, c); q.addColour (0.85, c); g.setGradientFill (q); g.fillRect (x + (float) i * 1.5f, y, i ? 1.1f : 1.6f, h); } }
    // Kleines Notenfenster rechts neben jedem NOTE-Rad
    void noteWindow (Graphics& g, int k, const hay::Settings& s)
    {
        const Rectangle<float> r (130 + 128 * (float) k, 493, 34, 24); g.setColour (Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (r.expanded (2).translated (0, 0.8f), 4); g.setColour (Colour (0xff17161a)); g.fillRoundedRectangle (r.expanded (2), 4); g.setGradientFill (ColourGradient (Colour (0xff050410), 0, r.getY(), Colour (0xff110d2c), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2.5f);
        text (g, HayProcessor::noteName (hay::pitch (s, s.stack[k].note)), r.getCentreX(), r.getBottom() - 6, s.stack[k].skip ? Colour (0xff6a5fa0) : yellow, 21, 1); g.setColour (Colours::black.withAlpha (0.25f)); for (float y = r.getY() + 1; y < r.getBottom(); y += 3) g.fillRect (r.getX(), y, r.getWidth(), 1.0f);
    }
    void knob (Knob::Spec s) { addAndMakeVisible (knobs.add (new Knob (ed, s))); }
    void add (Rectangle<int> r, const String& n, std::function<void()> f) { auto* b = presses.add (new Press (n, std::move (f))); b->setBounds (r); addAndMakeVisible (b); }
    void light (Graphics& g, Rectangle<float> r, float amount, bool round, float spread)
    {
        if (amount < 0.02f) return; Graphics::ScopedSaveState save (g); const Colour red (255, 40, 20);
        if (spread > 0) { const auto c = r.getCentre(); ColourGradient q (red.withAlpha (0.45f * amount), c, red.withAlpha (0.0f), c.translated (r.getWidth() * 0.5f + spread, 0), true); q.addColour (0.55, red.withAlpha (0.4f * amount)); g.setGradientFill (q); g.fillEllipse (r.expanded (spread)); }
        Path clip; if (round) clip.addEllipse (r); else clip.addRectangle (r); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (0, 0, W, H));
    }
    static bool near (Graphics& g, Rectangle<int> r) { return g.clipRegionIntersects (r); }
    void paint (Graphics& g) override
    {
        g.excludeClipRegion (screen.getBounds().reduced (4)); if (g.isClipEmpty()) return;      // das Display malt sich selbst
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (shots[jlimit (1, 3, proc.look) - 1], getLocalBounds().toFloat()); const Colour c = inkFor (proc.look);
        if (title) { if (c != shown) { title->replaceColour (shown, c); shown = c; } if (near (g, { 0, 0, 420, 130 })) title->draw (g, 1.0f); } if (minis && near (g, { 0, 840, W, 70 })) minis->draw (g, 1.0f, AffineTransform::translation (0, 64)); handText (g, "HOP TILL YOU DROP", 40, 84, 27, 0, c); if (logo && near (g, { 840, 0, 280, 120 })) logo->drawWithin (g, { 878, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, 879, 22, 2, c, 0.5f); handText (g, "LOOKS", 543, 879, 22, 2, c, 0.5f);
        for (auto& l : levers) if (proc.value (l.id) > 0.5f) g.drawImage (thrown[&l - levers], leverArea (l).toFloat());
        plate (g, 38, 441, "HAYSTACKS"); plate (g, 38, 685, "PATH"); plate (g, 306, 685, "TIME"); plate (g, 548, 685, "MOOD"); plate (g, 840, 685, "PLAY"); plate (g, 1000, 685, "OUT");
        for (auto* k : knobs) handText (g, k->spec.label, k->spec.x, k->spec.labelY, k->spec.font, 1, ink); for (auto& l : levers) handText (g, l.label, (float) l.x, 807, l.font, 1, ink); handText (g, "RANDOM", 931, 807, 17, 1, ink);
        if (rnd > 0) light (g, { 901, 724, 60, 60 }, 1, true, 12); for (int k = 0; k < 8; ++k) light (g, { 137 + 128 * (float) k, 523, 20, 20 }, led[k], true, 9);
        const auto s = proc.settings(); for (int k = 0; k < 8; ++k) { if (! near (g, { 64 + 128 * k, 460, 132, 206 })) continue; const float x = 112 + 128 * (float) k; noteWindow (g, k, s); if (k < 7) groove (g, x + 67.5f, 470, 184); for (int b = 0; b < 2; ++b) { const float cx = x + 12, cy = b ? 620.0f : 593.0f; const bool on = b ? s.stack[k].skip : s.stack[k].hold; if (on) light (g, { cx - 10, cy - 10, 20, 20 }, 1, true, 8); else { g.setColour (Colour (0xff120203).withAlpha (0.62f)); g.fillEllipse (cx - 8.1f, cy - 8.1f, 16.2f, 16.2f); } handText (g, b ? "SKIP" : "HOLD", x + 25, cy, 16, 0, ink, 0.5f); } }
    }
    HayEditor& ed; HayProcessor& proc; Screen screen; Meter meter; OwnedArray<Knob> knobs; OwnedArray<Press> presses; Press* badge = nullptr; Image shots[3], lit, thrown[4]; std::unique_ptr<Drawable> title, minis, logo; Colour shown { 0xff111111 }; int rnd = 0, state = -1, notes = -1; float led[8] {};
};

void HayEditor::Knob::tell()
{
    const auto s = ed.proc.settings(); const int v = roundToInt (param.convertFrom0to1 (param.getValue())); const String& i = spec.id; String t = String (v);
    if (i == "master") { const double gain = HayProcessor::masterGain (param.getValue()); t = gain > 0 ? (gain > 1.001 ? "+" : "") + String (Decibels::gainToDecibels (gain), 1) + " dB" : String ("OFF"); } else if (i == "route") t = hay::kRouteNames[v]; else if (i == "speed") t = hay::kSpeedNames[v]; else if (i == "home") t = v ? "EVERY " + (v == 1 ? String ("BAR") : String (hay::kHomeBars[v]) + " BARS") : String ("NEVER"); else if (i.endsWith ("Note")) t = HayProcessor::noteName (hay::pitch (s, v)); else if (i.endsWith ("Hops")) t = count (v, " HOP", " HOPS"); else t = String (roundToInt (param.getValue() * 100)) + "%";
    ed.device->screen.message (spec.name, t);
}

//==============================================================================
HayEditor::HayEditor (HayProcessor& p) : AudioProcessorEditor (p), proc (p)
{
    if (proc.look == 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.look = jlimit (1, 3, a.getUserSettings()->getIntValue ("look", 1)); }
    if (proc.cows < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); proc.cows = a.getUserSettings()->getBoolValue ("cows", true); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (false, false); tooltips.setLookAndFeel (&tipLook); applySize(); startTimerHz (30);
    updates.attach (*device, *device->badge, device->screen.getBounds().reduced (3), pixelFace(), "hay-wire", "HAY-WIRE", JucePlugin_VersionString);
    hood.attach (*device, *device->badge, pixelFace(), "HAY-WIRE", JucePlugin_VersionString, proc.hood, [this] (const String& a, const String& b) { device->screen.message (a, b); proc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); });
    updates.useHood (hood); arrows.attach (*this);
}
HayEditor::~HayEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
TextLayout HayEditor::TipLook::layout (const String& t, float w) { AttributedString a; a.append (t, pixel (18), Colour (0xff7ffbe0)); TextLayout l; l.createLayout (a, w); return l; }
Rectangle<int> HayEditor::TipLook::getTooltipBounds (const String& t, Point<int> p, Rectangle<int> area) { const auto l = layout (t, 320); const int w = (int) std::ceil (l.getWidth()) + 18, h = (int) std::ceil (l.getHeight()) + 12; return Rectangle<int> (p.x > area.getCentreX() ? p.x - w - 12 : p.x + 18, p.y > area.getCentreY() ? p.y - h - 6 : p.y + 18, w, h).constrainedWithin (area); }
void HayEditor::TipLook::drawTooltip (Graphics& g, const String& t, int w, int h) { g.fillAll (dark); g.setColour (Colour (0xff7ffbe0)); g.drawRect (0, 0, w, h, 1); layout (t, (float) w - 16).draw (g, { 9, 5, (float) w - 16, (float) h - 8 }); }
void HayEditor::resized() { if (device) device->setTransform (AffineTransform::scale ((float) proc.sizePercent / 100.0f)); }
void HayEditor::applySize() { setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); resized(); }
void HayEditor::stepSize (int d) { int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i; proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + d)]; applySize(); device->screen.message ("SIZE", String (proc.sizePercent) + "%"); }
void HayEditor::setCows (bool on) { proc.cows = on; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on); a.saveIfNeeded(); device->repaint(); }
void HayEditor::setLook (int l) { proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); }
void HayEditor::timerCallback()
{
    device->screen.tick (1.0f / 30.0f); device->meter.tick(); if (device->rnd > 0 && --device->rnd == 0) device->repaint (875, 698, 112, 112);
    int st = 0; for (auto& l : levers) st = st * 2 + (proc.value (l.id) > 0.5f); if (st != device->state) { device->state = st; device->repaint (815, 690, 100, 146); }
    for (int k = 0; k < 8; ++k) { const float v = jlimit (0.0f, 1.0f, device->screen.glow[k] * 1.2f); if (std::abs (v - device->led[k]) > 0.04f || (v < 0.02f && device->led[k] >= 0.02f)) { device->led[k] = v; device->repaint (124 + 128 * k, 510, 46, 46); } }
    { const auto s = proc.settings(); int now = s.key + 100 * s.octave + 10000 * s.scale; for (auto& x : s.stack) now = now * 31 + x.note * 4 + (x.hold ? 2 : 0) + (x.skip ? 1 : 0); if (now != device->notes) { device->notes = now; device->repaint (0, 430, W, 236); } }
    for (auto* k : device->knobs) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
}
