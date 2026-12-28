#include "CowUi.h"

namespace cowui
{
// Hinweise zu den Formen der Modulatoren, wie in TRI-MOO
namespace tips { static const char* const shapes[milkshake::kNumShapes] = { "Smooth up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "A new random value every round.", "Drifts slowly between random values.", "Follows how loud your sound is.", "Jumps up on every hit, then falls. RATE sets how fast.", "A new random value on every hit." }; }

struct CowEditor::Knob : Component, TooltipClient
{
    String getTooltip() override { return ed.mapping >= 0 || held ? String() : spec().tip; }
    Knob (CowEditor& e, int i) : ed (e), index (i) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (spec().mapName); }
    const KnobSpec& spec() const { return ed.specs[(size_t) index]; }
    RangedAudioParameter& param() const { return *ed.proc.apvts.getParameter (spec().id()); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec().r; }
    void paint (Graphics& g) override
    {
        const float r = spec().r, w = jmax (3.6f, r * 0.12f), v = param().getValue(); const auto mid = getLocalBounds().toFloat().getCentre(); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); };
        if (modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
        {
            const float b = jlimit (0.0f, 1.0f, v + shown), R = r * 0.98f; Path arc; arc.addCentredArc (mid.x, mid.y, R, R, 0, rad (jmin (v, b)), rad (jmax (v, b)), true); g.setColour (teal.withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
            const auto tip = mid.getPointOnCircumference (R, rad (b)); g.setColour (mint.withAlpha (0.3f)); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (tip.x - 3.2f, tip.y - 3.2f, 6.4f, 6.4f);
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f); g.setColour (cream); g.fillPath (p, AffineTransform::rotation (rad (v)).translated (mid));
    }
    void mouseDown (const MouseEvent&) override { held = &param(); start = held->getValue(); held->beginChangeGesture(); tell(); }
    void mouseDrag (const MouseEvent& e) override { if (held) set (start + (float) -e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 180.0f)); }
    void mouseUp (const MouseEvent&) override { if (held) held->endChangeGesture(); held = nullptr; }
    void mouseDoubleClick (const MouseEvent&) override { auto& p = param(); p.beginChangeGesture(); set (p.getDefaultValue()); p.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { auto& p = param(); p.beginChangeGesture(); set (p.getValue() + d.deltaY * 0.25f); p.endChangeGesture(); }
    void set (float v) { param().setValueNotifyingHost (jlimit (0.0f, 1.0f, v)); ed.proc.dirty = true; tell(); repaint(); }
    void tell() { ed.say (spec().mapName, ed.knobText (index)); }
    CowEditor& ed; int index; RangedAudioParameter* held = nullptr; float start = 0, last = -1, shown = 0; bool modulated = false;
};

struct CowEditor::Device : Component
{
    explicit Device (CowEditor& e) : ed (e)
    {
        setOpaque (true); for (int i = 0; i < 2; ++i) title[i] = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); if (title[1]) title[1]->replaceColour (Colours::white, black); minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        up = picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize); down = picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); const int look = ed.proc.look; const Colour name = look == 3 ? black : Colours::white; const float fy = (float) ed.H - 29;
        g.drawImage (look == 3 ? ed.pics.fur : look == 2 ? ed.pics.wood : ed.pics.metal, getLocalBounds().toFloat());
        if (auto& t = title[look == 3 ? 1 : 0]) t->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f, AffineTransform::translation (0, (float) ed.H - 872));   // gezeichnet fuer 872 hoch
        handText (g, ed.motto, 40, 84, 27, 0, name); if (logo) logo->drawWithin (g, { 1038, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, fy, 22, 2, name, 0.5f); handText (g, "LOOKS", 623, fy, 22, 2, name, 0.5f); handText (g, "MOD", 1188, fy, 22, 2, name, 0.5f);
        g.setOpacity (1.0f); g.drawImage (ed.proc.modOpen ? down : up, Rectangle<float> (1192, fy - 33, 56, 66));
        ed.paintPanel (g); for (auto& s : ed.specs) handText (g, s.label(), s.x, s.labelY, s.font, 1, ink, s.font < 20 ? 0.45f : 0.6f);
    }
    CowEditor& ed; std::unique_ptr<Drawable> title[2], minis, logo; Image up, down; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
};

//==============================================================================
// MILK-SHAKE, die Schublade, 1280 x 376
struct CowEditor::Drawer : Component
{
    enum What { Shape, Rate, Depth, Target, Sync };
    static constexpr int height = 376;

    static String id (int s, int what) { static const char* n[] = { "Shape", "Rate", "Depth", "Target", "Sync" }; return "mod" + String (s + 1) + n[what]; }
    String cell (int s, int t) const { return proc.cellId (s, t); }
    int own() const { return proc.numOwn; } int total() const { return proc.targets.size(); }

    //==========================================================================
    struct Mini : Component, TooltipClient
    {
        String getTooltip() override
        {
            if (drawer.ed.mapping >= 0 || held) return {}; if (what == Depth) return "How far the target moves. In the middle nothing moves, left of it goes the other way.";
            const int s = drawer.proc.modSettings().slot[slot].shape; return s == milkshake::Dice ? "Does nothing here: DICE rolls on every hit." : s == milkshake::Follow || s == milkshake::Hit ? "How fast it falls back." : "Speed. In SYNC it locks to note values, in FREE it runs on its own.";
        }
        Mini (Drawer& d, int s, int w) : drawer (d), slot (s), what (w), radius (w == Rate ? 15.5f : 22.5f), param (*d.proc.apvts.getParameter (id (s, w))) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (id (s, w)); }
        void paint (Graphics& g) override
        {
            if (drawer.canMap (slot)) { const auto c = std::abs (milkshake::amount (drawer.proc.modSettings().slot[drawer.ed.mapping], drawer.own() + (what == Rate ? 0 : 1))) > 0.004f ? yellow : Colour (0xff2df5d0); g.setColour (c.withAlpha (0.2f)); g.fillEllipse (getLocalBounds().toFloat()); g.setColour (c); g.drawEllipse (getLocalBounds().toFloat().reduced (1.5f), 2.5f); }
            const float w = jmax (3.0f, radius * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * radius, w, 0.35f * radius, w * 0.5f);
            g.setColour (cream); g.fillPath (p, AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (getLocalBounds().toFloat().getCentre()));
        }
        void mouseDown (const MouseEvent& e) override { held = ! drawer.canMap (slot); if (! held) { drawer.ed.assign (drawer.own() + (what == Rate ? 0 : 1), e.mods.isShiftDown()); return; } start = param.getValue(); param.beginChangeGesture(); drawer.tell (slot, what); }
        void mouseDrag (const MouseEvent& e) override { if (held) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); }
        void mouseUp (const MouseEvent&) override { if (held) param.endChangeGesture(); held = false; }
        void mouseDoubleClick (const MouseEvent&) override { if (held) set (param.getDefaultValue()); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.25f); param.endChangeGesture(); }
        void set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == Depth) v = std::round (v * 200.0f) / 200.0f; param.setValueNotifyingHost (v); drawer.proc.dirty = true; repaint(); drawer.tell (slot, what); }
        Drawer& drawer; int slot, what; float radius; RangedAudioParameter& param; float start = 0, last = -1; bool held = false;
    };
    static float slotX (int s) { return 40 + Panel::gx + Panel::mw * ((float) s + 0.5f); }
    // Schieber 100 bis 400 %
    struct Range : Component, SettableTooltipClient
    {
        Range (Drawer& d, int s) : drawer (d), param (*d.proc.apvts.getParameter ("mod" + String (s + 1) + "Range")) { setTitle ("Mod " + String (s + 1) + " Range"); setTooltip ("Makes this modulator stronger, up to four times."); setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float first = 9, pitch = 11;
        int value() const { return roundToInt (param.getValue() * 3); }
        void set (int v) { v = jlimit (0, 3, v); if (v != value()) { param.setValueNotifyingHost ((float) v / 3); drawer.proc.dirty = true; drawer.panel.repaint(); repaint(); } }
        void paint (Graphics& g) override
        {
            shown = value(); auto bar = [&g] (float a, float b, float y, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (a - r, y - r, b - a + 2 * r, 2 * r, r); }; const float y = 9, x = first + pitch * (float) shown, end = first + 3 * pitch;
            bar (first, end, y + 0.7f, 4.3f, Colours::white.withAlpha (0.35f)); bar (first, end, y, 4, Colour (0xff161518)); for (int i = 0; i < 4; ++i) { const float p = first + pitch * (float) i; bar (p, p, y, 0.9f, Colour (0xff8a8890)); }
            bar (x - 1, x + 3, y + 1.5f, 5, Colours::black.withAlpha (0.35f)); bar (x - 2, x + 2, y, 5, Colour (0xff0c0c0e)); bar (x - 2, x + 2, y - 0.5f, 4, Colour (0xff4a4950)); bar (x - 2, x + 2, y + 0.7f, 3.5f, Colour (0xff2b2a2f)); g.setColour (cream); g.fillRoundedRectangle (x - 0.9f, y - 3.4f, 1.8f, 6.8f, 0.9f);
            g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (drawer.numbers, 50, 2, 32, 14, 0, 28 * shown, 64, 28);
        }
        void slide (float x) { set (roundToInt ((x - first) / pitch)); }
        void mouseDown (const MouseEvent& e) override { param.beginChangeGesture(); if (e.position.x > first + 3 * pitch + 8) set ((value() + 1) % 4); else slide (e.position.x); }
        void mouseDrag (const MouseEvent& e) override { if (e.getDistanceFromDragStart() > 3) slide (e.position.x); }
        void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
        Drawer& drawer; RangedAudioParameter& param; int shown = -1;
    };
    bool canMap (int slot) const { return ed.mapping >= 0 && slot == (ed.mapping + 1) % 8; }

    //==========================================================================
    struct Panel : Component, TooltipClient
    {
        String getTooltip() override
        {
            const auto p = getMouseXYRelative().toFloat(); const auto m = drawer.proc.modSettings();
            if (pick >= 0)
            {
                if (p.y < 32) return p.x > DW - 100 ? "Back without changing anything." : ""; const int i = (int) ((p.y - 34) / 39) * 6 + jlimit (0, 5, (int) (p.x / (DW / 6.0f)));
                if (pick & 1) return i < drawer.own() ? "Move this knob." : i == drawer.own() ? "Changes the speed of the next modulator." : i < drawer.total() ? "Changes the depth of the next modulator." : ""; return i < (int) milkshake::kNumShapes ? tips::shapes[i] : "";
            }
            if (grid) return p.y < gh ? (p.x < gg ? "Back to the eight modulators." : "The knobs. Each row below is one modulator.") : p.x < gg ? "Click to pick another shape." : "Drag up or down: how far this modulator moves this knob. Double-click clears it.";
            if (p.x < gx) return p.y > 130 ? "Shows every modulator and every knob in one table." : ""; const int s = (int) ((p.x - gx) / mw); if (s > 7) return {}; const float rx = p.x - gx - (float) s * mw;
            if (p.y < 66) return String (tips::shapes[m.slot[s].shape]) + " Click for more shapes."; if (p.y < 98) return "SYNC follows the song, FREE does not. Click to switch."; if (p.y < 130) return "The knob it moves. Click to pick another one.";
            return rx < 42 ? "This modulator on or off." : rx < 86 ? "Click MAP, then click the knob you want to move. Shift adds more knobs, Esc cancels." : "Opens the table with all targets.";
        }
        explicit Panel (Drawer& d) : drawer (d), gc ((DW - 78.0f) / (float) d.total()) { setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float gx = 64, mw = (DW - gx) / 8, gg = 78, gh = 24, gr = 17.5f;

        void paint (Graphics& g) override
        {
            g.setColour (dark); g.fillRect (3, 3, DW - 6, 158);
            const auto m = drawer.proc.modSettings();
            if (pick >= 0) paintPick (g, m); else if (grid) paintGrid (g, m); else paintNormal (g, m);
            g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < 161; y += 3) g.fillRect (3, y, DW - 6, 1);
        }
        void paintPick (Graphics& g, const milkshake::Settings& m)
        {
            const bool target = pick & 1; const int s = pick / 2, n = target ? drawer.total() : (int) milkshake::kNumShapes, cur = target ? m.slot[s].target : m.slot[s].shape;
            text (g, "MOD " + String (s + 1) + (target ? " TARGET" : " SHAPE"), 14, 24, yellow, 22); text (g, "CLOSE", DW - 16, 24, mint, 22, 2);
            for (int i = 0; i < n; ++i)
            {
                const float w = DW / 6.0f, x = (float) (i % 6) * w, y = 36 + (float) (i / 6) * 39;
                if (i == cur) { g.setColour (pink.withAlpha (0.55f)); g.fillRect (x + 6, y, w - 12, 31.0f); }
                text (g, target ? drawer.proc.targets[i] : milkshake::kShapeNames[i], x + 14, y + 22, i == cur ? Colours::white : mint, 22);
            }
        }
        void paintNormal (Graphics& g, const milkshake::Settings& m)
        {
            const Colour panel = plum;
            g.setColour (panel.withAlpha (0.55f)); g.fillRect (3.0f, 3.0f, gx - 3, 158.0f);
            const char* heads[] = { "MOD", "SHAPE", "TIMING", "TARGET" }; const float base[] = { 26, 58, 90, 122 };
            for (int i = 0; i < 4; ++i) text (g, heads[i], 9, base[i], yellow, 18);
            g.setColour (Colour (0xff5b2f9c)); g.fillRect (6.0f, 134.0f, gx - 12, 25.0f); text (g, "GRID", gx * 0.5f, 153, mint, 20, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float x0 = gx + (float) s * mw, tx = x0 + 8; const bool isOn = drawer.proc.modOn (s), act = isOn; const float al = isOn ? 1.0f : 0.42f;
                g.setColour (panel.withAlpha (act ? 0.42f : 0.2f)); g.fillRect (x0 + 2, 3.0f, mw - 5, 157.0f); g.setColour ((act ? violet : Colour (0xff3b2f78)).withAlpha (0.9f)); g.fillRect (x0 + 2, 3.0f, mw - 5, 1.5f);
                text (g, String (s + 1), tx, 26, yellow.withAlpha (al), 22);
                Path p; float px = 0, py = 0;
                for (int k = 0; k < 64; ++k) { px = tx + 15 + (float) k * 0.78f; py = 18 - drawer.trace[s][(drawer.tracePos + k) & 63] * 10; if (k) p.lineTo (px, py); else p.startNewSubPath (px, py); }
                g.setColour (mint.withAlpha (al)); g.strokePath (p, PathStrokeType (1.5f)); if (act) { g.setColour (yellow); g.fillEllipse (px - 2.5f, py - 2.5f, 5, 5); }
                const int depth = roundToInt (q.depth * 100) * q.range; text (g, (depth > 0 ? "+" : "") + String (depth) + "%", x0 + mw - 6, 25, rose.withAlpha (al), 18, 2);
                text (g, milkshake::kShapeNames[q.shape], tx, base[1], mint.withAlpha (al), 19);
                float x = tx; if (q.shape != milkshake::Dice) { const String t = q.sync ? "SYNC" : "FREE"; text (g, t, x, base[2], rose.withAlpha (al), 18); x += widthOf (pixel (18), t) + 5; }
                char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); text (g, b, x, base[2], mint.withAlpha (al), 18);
                text (g, drawer.proc.targets[q.target], tx, base[3], (act ? yellow : mint).withAlpha (al), 19);
                int more = 0; for (int t = 0; t < drawer.total(); ++t) if (t != q.target && std::abs (milkshake::amount (q, t)) > 0.004f) ++more;
                const Rectangle<float> bOn (x0 + 6, 134, 34, 24), bMap (x0 + 45, 134, 38, 24); const bool mapping = drawer.ed.mapping == s;
                g.setColour (isOn ? Colour (0xff5b2f9c) : Colour (0xff3b2f78)); if (isOn) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, isOn ? "ON" : "OFF", bOn.getCentreX(), 152, isOn ? Colours::white : Colour (0xff9a8fd0), 18, 1);
                if (mapping) { g.setColour (Time::getMillisecondCounter() / 300 % 2 ? pink : Colour (0xff5b2f9c)); g.fillRect (bMap); } else { g.setColour (violet); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), 152, mapping ? Colours::white : mint, 18, 1);
                if (more) text (g, "+" + String (more), x0 + 89, 152, rose, 18);
            }
        }
        String shortName (const String& t) const { return gc > 60 ? t : t == "NEXT RATE" ? String ("N.RATE") : t == "NEXT DEPTH" ? String ("N.DEP") : t.removeCharacters (" "); }
        void paintGrid (Graphics& g, const milkshake::Settings& m)
        {
            const Colour panel = plum; g.setColour (panel.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, DW - 6.0f, gh - 3);
            g.setColour (Colour (0xff5b2f9c)); g.fillRect (5.0f, 4.0f, gg - 9, gh - 5); text (g, "BACK", gg * 0.5f, 19, mint, 18, 1);
            for (int t = 0; t < drawer.total(); ++t) text (g, shortName (drawer.proc.targets[t]), gg + ((float) t + 0.5f) * gc, 18, yellow, 16, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float y0 = gh + (float) s * gr; const bool isOn = drawer.proc.modOn (s), act = active (q) && isOn;
                text (g, String (s + 1) + " " + milkshake::kShapeNames[q.shape], 7, y0 + 13.5f, act ? mint : Colour (0xffb06f9c), 16);
                for (int t = 0; t < drawer.total(); ++t)
                {
                    const float a = milkshake::amount (q, t), cx = gg + ((float) t + 0.5f) * gc, hw = gc * 0.5f - 3;
                    g.setColour (panel.withAlpha (0.35f)); g.fillRect (cx - hw, y0 + 2, 2 * hw, gr - 3.5f);
                    if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff6a5bb0)); g.fillRect (cx - 1.5f, y0 + 8, 3.0f, 2.0f); continue; }
                    g.setColour ((a > 0 ? pink : Colour (0xff3a6cff)).withAlpha (isOn ? 0.6f : 0.22f)); g.fillRect (a > 0 ? cx : cx + a * hw, y0 + 2, std::abs (a) * hw, gr - 3.5f);
                    const int v = roundToInt (a * 100) * q.range; text (g, (v > 0 ? "+" : "") + String (v), cx, y0 + 13.5f, t == q.target ? Colour (0xfffff08c) : Colours::white, 16, 1);
                }
            }
        }
        static bool active (const milkshake::Slot& q) { for (int t = 0; t < milkshake::kMaxTargets; ++t) if (std::abs (milkshake::amount (q, t)) > 0.004f) return true; return false; }

        void mouseDown (const MouseEvent& e) override
        {
            auto& proc = drawer.proc; const auto m = proc.modSettings(); const float x = e.position.x, y = e.position.y; drag = nullptr; proc.dirty = true;
            if (pick >= 0)
            {
                const bool target = pick & 1; const int s = pick / 2;
                if (y < 32) { if (x > DW - 100) pick = -1; repaint(); return; }
                const int i = (int) ((y - 34) / 39) * 6 + jlimit (0, 5, (int) (x / (DW / 6.0f)));
                if (i < (target ? drawer.total() : (int) milkshake::kNumShapes)) { if (target) proc.setParam (drawer.cell (s, i), 0); proc.setParam (id (s, target ? Target : Shape), (float) i); pick = -1; }
                repaint(); return;
            }
            if (grid)
            {
                if (y < gh) { if (x < gg) grid = false; repaint(); return; }
                const int s = (int) ((y - gh) / gr), t = (int) ((x - gg) / gc); if (s < 0 || s > 7) return;
                if (x < gg) { pick = s * 2; repaint(); return; }
                if (t >= drawer.total()) return;
                int main = m.slot[s].target; if (! active (m.slot[s]) && t != main) { proc.setParam (id (s, Target), (float) t); main = t; }   // erstes Feld wird Hauptziel
                drag = proc.apvts.getParameter (t == main ? id (s, Depth) : drawer.cell (s, t)); drag->beginChangeGesture(); start = drag->getValue(); moved = false; return;
            }
            if (x < gx) { if (y > 130) { grid = true; repaint(); } return; }
            const int s = (int) ((x - gx) / mw); if (s > 7) return;
            if (y < 66) pick = s * 2; else if (y >= 130)
            {
                const float rx = x - gx - (float) s * mw; if (rx < 42) { const bool idle = ! active (m.slot[s]); if (idle) proc.setParam (id (s, Depth), 0.4f); proc.setParam ("mod" + String (s + 1) + "On", proc.modOn (s) && ! idle ? 0.0f : 1.0f); } else if (rx < 86) drawer.ed.setMapping (drawer.ed.mapping == s ? -1 : s); else grid = true;
            }
            else if (y < 98) { if (m.slot[s].shape != milkshake::Dice) proc.setParam (id (s, Sync), m.slot[s].sync ? 0.0f : 1.0f); } else pick = s * 2 + 1;
            repaint();
        }
        void mouseDrag (const MouseEvent& e) override { if (drag && (moved || std::abs (e.getDistanceFromDragStartY()) > 2)) { moved = true; drag->setValueNotifyingHost (std::round (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / 180.0f) * 200.0f) / 200.0f); repaint(); } }
        void mouseUp (const MouseEvent&) override { if (drag) { if (! moved && std::abs (drag->getValue() - 0.5f) < 0.002f) drag->setValueNotifyingHost (0.7f); drag->endChangeGesture(); drag = nullptr; repaint(); } }
        void mouseDoubleClick (const MouseEvent& e) override
        {
            if (! grid || e.position.y < gh || e.position.x < gg) return;
            const int s = (int) ((e.position.y - gh) / gr), t = (int) ((e.position.x - gg) / gc); if (s > 7 || t >= drawer.total()) return;
            if (drag) { drag->endChangeGesture(); drag = nullptr; }
            if (drawer.proc.modSettings().slot[s].target == t) drawer.proc.setParam (id (s, Depth), 0); drawer.proc.setParam (drawer.cell (s, t), 0); repaint();
        }
        Drawer& drawer; const float gc; int pick = -1; bool grid = false, moved = false; RangedAudioParameter* drag = nullptr; float start = 0;
    };

    //==========================================================================
    explicit Drawer (CowEditor& e) : ed (e), proc (e.proc), panel (*this)
    {
        setOpaque (true);
        shots[0] = e.drawerPics.metal; shots[1] = e.drawerPics.wood; shots[2] = e.drawerPics.fur; lit = e.drawerPics.lit;
        title = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); titleBlack = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); if (titleBlack) titleBlack->replaceColour (Colours::white, black); numbers = picture (BinaryData::prozent_png, BinaryData::prozent_pngSize);
        for (int s = 0; s < 8; ++s) { auto* x = ranges.add (new Range (*this, s)); addAndMakeVisible (x); x->setBounds (roundToInt (slotX (s)) - 43, 342, 86, 18); }
        addAndMakeVisible (panel); panel.setBounds (40, 76, DW, 164);
        for (int s = 0; s < 8; ++s) for (int w : { (int) Rate, (int) Depth })
        {
            auto* k = minis.add (new Mini (*this, s, w)); addAndMakeVisible (k); const float cx = slotX (s) + (w == Rate ? -25.0f : 18.0f), cy = w == Rate ? 311.0f : 304.0f;
            k->setBounds (Rectangle<float> (cx - k->radius, cy - k->radius, 2 * k->radius, 2 * k->radius).toNearestInt());
        }
        for (int b = 0; b < 2; ++b) { auto* p = presses.add (new Press (b ? "Clear" : "Random", [this, b] { if (b) proc.clearMods(); else proc.randomiseMods(); flash[b] = 6; repaint(); })); addAndMakeVisible (p); p->setBounds ((b ? 1216 : 1106) - 22, 12, 44, 44); p->setTooltip (b ? "Stops all modulators and clears their targets." : "Rolls new modulators. The sound itself stays."); }
    }
    void tell (int s, int what)
    {
        const auto q = proc.modSettings().slot[s]; String t;
        if (what == Depth) { const int d = roundToInt (q.depth * 100) * q.range; t = (d > 0 ? "+" : "") + String (d) + "%"; } else { char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); t = b; }
        ed.say ("MOD " + String (s + 1) + (what == Depth ? " DEPTH" : " RATE"), t); panel.repaint();
    }
    void light (Graphics& g, float cx, float cy, float r, float amount, float spread)
    {
        if (amount < 0.02f) return; const Rectangle<float> box (cx - r, cy - r, 2 * r, 2 * r); Graphics::ScopedSaveState save (g);
        ColourGradient c (Colour (255, 40, 20).withAlpha (0.45f * amount), cx, cy, Colour (255, 40, 20).withAlpha (0.0f), cx + r + spread, cy, true); g.setGradientFill (c); g.fillEllipse (box.expanded (spread));
        Path clip; clip.addEllipse (box); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (0, 0, (float) W, height));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (shots[jlimit (1, 3, proc.look) - 1], Rectangle<float> (0, 0, (float) W, height));
        const bool onLeather = proc.look == 3; const Colour name = onLeather ? black : Colours::white; if (auto& t = onLeather ? titleBlack : title) t->drawWithin (g, { 40, 12, 240, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), 1.0f);
        handText (g, "SHAKES THE WHOLE COW", 40, 45, 17, 0, name, 0.4f); handText (g, "RANDOM", 1080, 34, 18, 2, name, 0.5f); handText (g, "CLEAR", 1190, 34, 18, 2, name, 0.5f);
        for (int b = 0; b < 2; ++b) light (g, b ? 1216.0f : 1106.0f, 34, 17, flash[b] > 0 ? 1.0f : 0.0f, 10);
        for (int s = 0; s < 8; ++s)
        {
            const float x = slotX (s); light (g, x - 31, 280, 7, led[s], 6);
            handText (g, String (s + 1), x - 15, 280, 19, 1, ink, 0.5f); handText (g, "RATE", x - 22.5f, 336, 12.5f, 1, ink, 0.4f); handText (g, "DEPTH", x + 18.5f, 336, 12.5f, 1, ink, 0.4f);
        }
    }
    void tick()   // 30-mal pro Sekunde
    {
        const auto m = proc.modSettings(); tracePos = (tracePos + 1) & 63;
        for (int s = 0; s < 8; ++s)
        {
            const float o = proc.engineMod.out[s].load(); const bool on = proc.modOn (s), act = Panel::active (m.slot[s]) && on;
            trace[s][(tracePos + 63) & 63] = on ? jlimit (-1.0f, 1.0f, m.slot[s].depth < 0 ? -o : o) : 0.0f;
            const float v = act ? jmin (1.0f, std::abs (o) * 1.6f) : 0.0f; if (std::abs (v - led[s]) > 0.02f) { led[s] = v; if (isVisible()) repaint (roundToInt (slotX (s)) - 45, 266, 28, 28); }
        }
        if (! isVisible()) return;
        for (auto& f : flash) if (f > 0 && --f == 0) repaint (1060, 0, 220, 70);
        for (auto* x : ranges) if (x->shown != x->value()) x->repaint(); for (auto* k : minis) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
        panel.repaint();
    }

    CowEditor& ed; CowProcessor& proc; Panel panel; OwnedArray<Mini> minis; OwnedArray<Press> presses;
    Image shots[3], lit; std::unique_ptr<Drawable> title, titleBlack; Image numbers; OwnedArray<Range> ranges; float trace[8][64] {}, led[8] {}; int tracePos = 0, flash[2] {};
};

//==============================================================================
struct CowEditor::MapLayer : Component
{
    explicit MapLayer (CowEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); }
    static Rectangle<float> ring (const KnobSpec& s, float more) { const float r = s.r + more; return { s.x - r, s.y - r, 2 * r, 2 * r }; }
    int find (Point<float> q) const { for (int i = 0; i < (int) ed.specs.size(); ++i) { auto& s = ed.specs[(size_t) i]; if (s.target >= 0 && q.getDistanceFrom ({ s.x, s.y }) <= s.r + jmin (9.0f, s.r * 0.2f)) return i; } return -1; }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return; const auto screenArea = ed.screen->getBounds().toFloat();
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (getLocalBounds().toFloat()); shade.addRectangle (screenArea); for (auto& s : ed.specs) if (s.target >= 0) shade.addEllipse (ring (s, 5));
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade); const auto m = ed.proc.modSettings();
        for (int i = 0; i < (int) ed.specs.size(); ++i)
        {
            auto& s = ed.specs[(size_t) i]; if (s.target < 0) continue; const auto b = ring (s, 5); const Colour c = std::abs (milkshake::amount (m.slot[ed.mapping], s.target)) > 0.004f ? yellow : teal;
            if (i == over) { g.setColour (c.withAlpha (0.2f)); g.fillEllipse (b); } g.setColour (c.withAlpha (0.3f)); g.drawEllipse (b, 7); g.setColour (c); g.drawEllipse (b, i == over ? 4.0f : 2.5f);
        }
        const auto line = screenArea.reduced (3).removeFromBottom (27); g.setColour (plum); g.fillRect (line); const float y = line.getBottom() - 8; const String n = "MOD " + String (ed.mapping + 1); text (g, n, line.getX() + 10, y, yellow, 20);
        text (g, over < 0 ? String ("CLICK A KNOB") : ed.specs[(size_t) over].mapName, line.getX() + 20 + widthOf (pixel (20), n), y, mint, 20); text (g, "SHIFT ADDS   ESC CANCELS", line.getRight() - 10, y, rose, 20, 2);
    }
    void mouseMove (const MouseEvent& e) override { const int t = find (e.position); if (t != over) { over = t; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const MouseEvent& e) override { const int t = find (e.position); if (t < 0) ed.setMapping (-1); else ed.assign (ed.specs[(size_t) t].target, e.mods.isShiftDown()); }
    CowEditor& ed; int over = -1;
};

//==============================================================================
CowEditor::CowEditor (CowProcessor& p, int height, String n, String m, Pictures a, Pictures b, String pn) : AudioProcessorEditor (p), proc (p), H (height), title (n), motto (m), prefsName (pn), pics (a), drawerPics (b)
{
    if (proc.look == 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.look = jlimit (1, 3, ap.getUserSettings()->getIntValue ("look", 1)); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (false, false); tooltips.setLookAndFeel (&tipLook);
    if (! proc.motionKnown) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.motion = ap.getUserSettings()->getBoolValue ("motion", true); proc.motionKnown = true; }
}
CowEditor::~CowEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void CowEditor::setMotion (bool on) { proc.motion = on; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("motion", on); a.saveIfNeeded(); say ("COWS", on ? "MOVING" : "STANDING STILL"); }
void CowEditor::setScreen (std::unique_ptr<Screen> s, int y) { screen = std::move (s); device->addAndMakeVisible (*screen); screen->setBounds (40, y, SW, screen->h); }
void CowEditor::addKnob (KnobSpec s) { specs.push_back (std::move (s)); }
void CowEditor::place (Component& c, Rectangle<int> r) { device->addAndMakeVisible (c); c.setBounds (r); }
void CowEditor::addPress (Rectangle<int> r, const String& n, std::function<void()> f, const String& tip) { auto* b = device->presses.add (new Press (n, std::move (f))); b->setTooltip (tip.isEmpty() ? n : tip); b->setBounds (r); device->addAndMakeVisible (b); }
void CowEditor::redraw() { device->repaint(); }
void CowEditor::redraw (Rectangle<int> r) { device->repaint (r); }
void CowEditor::finish()
{
    for (int i = 0; i < (int) specs.size(); ++i) { auto& s = specs[(size_t) i]; auto* k = device->knobs.add (new Knob (*this, i)); device->addAndMakeVisible (k); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
    const int fy = H - 29; addPress ({ 30, fy - 17, 60, 34 }, "90 %", [this] { proc.sizePercent = 90; applySize(); say ("SIZE", "90%"); }, "Back to the standard size, 90 %."); addPress ({ 92, fy - 17, 32, 34 }, "Smaller", [this] { stepSize (-1); }, "Smaller window."); addPress ({ 124, fy - 17, 32, 34 }, "Bigger", [this] { stepSize (1); }, "Bigger window.");
    addPress ({ 1010, 26, 230, 66 }, title + " " + JucePlugin_VersionString, {}); auto* badge = device->presses.getLast(); badge->setMouseCursor (MouseCursor::NormalCursor); addPress ({ 1192, fy - 33, 56, 62 }, "MILK-SHAKE", [this] { toggleDrawer(); }, "Opens MILK-SHAKE: eight modulators that move the knobs for you.");
    const char* looks[] = { "Metal", "Wood", "Cowhide" }; for (int i = 0; i < 3; ++i) addPress ({ 627 + 32 * i, fy - 17, 32, 34 }, looks[i], [this, i] { setLook (i + 1); }, String ("Look: ") + String (looks[i]).toLowerCase() + ". The sound stays the same.");
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (0, H + 8, W, drawerHeight); drawer->setVisible (proc.modOpen);
    mapLayer = std::make_unique<MapLayer> (*this); addChildComponent (*mapLayer); mapLayer->setBounds (0, 0, W, H); applySize(); startTimerHz (30);
    updates.attach (*device, *badge, screen->getBounds().reduced (3), pixelFace(), title.toLowerCase(), title, JucePlugin_VersionString);
}
void CowEditor::light (Graphics& g, Rectangle<float> r, float amount, bool round, float spread)
{
    if (amount < 0.02f) return; Graphics::ScopedSaveState save (g); const Colour red (255, 40, 20);
    if (spread > 0) { const auto c = r.getCentre(); ColourGradient q (red.withAlpha (0.45f * amount), c, red.withAlpha (0.0f), c.translated (r.getWidth() * 0.5f + spread, 0), true); q.addColour (0.55, red.withAlpha (0.4f * amount)); g.setGradientFill (q); g.fillEllipse (r.expanded (spread)); }
    Path clip; if (round) clip.addEllipse (r); else clip.addRectangle (r); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (pics.lit, Rectangle<float> (0, 0, (float) W, (float) H));
}
void CowEditor::setMapping (int slot)
{
    mapping = slot; mapLayer->over = -1; mapLayer->setVisible (slot >= 0); if (slot >= 0) { screen->browser = false; mapLayer->toFront (false); setWantsKeyboardFocus (true); grabKeyboardFocus(); } mapLayer->repaint(); drawer->repaint();
}
void CowEditor::assign (int target, bool add)
{
    const int s = mapping; if (s < 0) return; const auto q = proc.modSettings().slot[s]; const String id = "mod" + String (s + 1);
    if (add && Drawer::Panel::active (q)) { if (target != q.target) proc.setParam (proc.cellId (s, target), 0.4f); }
    else { proc.setParam (proc.cellId (s, target), 0); proc.setParam (id + "Target", (float) target); if (std::abs (q.depth) < 0.004f) proc.setParam (id + "Depth", 0.4f); }
    proc.setParam (id + "On", 1); proc.dirty = true; say ("MOD " + String (s + 1), proc.targets[target]); if (add) { mapLayer->repaint(); drawer->repaint(); } else setMapping (-1);
}
void CowEditor::resized() { const auto t = AffineTransform::scale ((float) proc.sizePercent / 100.0f); if (device) device->setTransform (t); if (drawer) drawer->setTransform (t); if (mapLayer) mapLayer->setTransform (t); }
void CowEditor::applySize() { const int h = H + (proc.modOpen ? 8 + drawerHeight : 0); setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (h * proc.sizePercent / 100.0)); resized(); }
void CowEditor::toggleDrawer()
{
    if (mapping >= 0) setMapping (-1); proc.modOpen = ! proc.modOpen;
    if (proc.modOpen)   // offen ist das Geraet hoch: wenn noetig auf den Bildschirm einpassen, beim Schliessen zurueck
    {
        closedSize = 0; int room = 0; if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) room = d->userArea.getHeight() - 60;
        int fit = sizes[0]; for (int s : sizes) if ((H + 8 + drawerHeight) * s / 100 <= room) fit = s; if (room > 300 && proc.sizePercent > fit) { closedSize = proc.sizePercent; proc.sizePercent = autoSize = fit; }
    }
    else if (closedSize > 0 && proc.sizePercent == autoSize) proc.sizePercent = closedSize;
    drawer->setVisible (proc.modOpen); applySize(); device->repaint();
}
void CowEditor::stepSize (int dir) { int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i; proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + dir)]; applySize(); say ("SIZE", String (proc.sizePercent) + "%"); }
void CowEditor::setLook (int l) { proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); drawer->repaint(); }
void CowEditor::tag (Graphics& g, const String& t, float x, float y)
{
    const auto f = tim (18); GlyphArrangement a; float at = 0; for (int i = 0; i < t.length(); ++i) { const String c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += widthOf (f, c) + 1.5f; }
    Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (x, y, b.getWidth() + 22, 23);
    g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3); g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f));
}
void CowEditor::timerCallback()
{
    if (flash > 0) --flash; const int now = lights() * 2 + (flash > 0 ? 1 : 0); if (now != state) { state = now; device->repaint(); screen->setAlpha (proc.value ("on") > 0.5f ? 1.0f : 0.35f); }
    const auto m = proc.modSettings();
    for (auto* k : device->knobs)
    {
        const int t = k->spec().target; bool on = false; if (t >= 0) for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], t)) > 0.004f) on = true;
        const float v = k->param().getValue(), o = t >= 0 ? proc.liveOffset (t) : 0; if (! approximatelyEqual (k->last, v) || on != k->modulated || (on && std::abs (o - k->shown) > 0.002f)) { k->last = v; k->modulated = on; k->shown = o; k->repaint(); }
    }
    tickPanel(); drawer->tick(); screen->tick(); screen->repaint();
}
} // namespace cowui
