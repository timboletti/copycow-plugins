#include "CowUi.h"

namespace cowui
{
namespace tips { const char* const shapes[milkshake::kNumShapes] = { "Smooth up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "A new random value every round.", "Drifts slowly between random values.", "Follows how loud your sound is.", "Jumps up on every hit in your sound, then falls. RATE sets how fast.", "A new random value on every hit in your sound." }; }
struct CowEditor::Knob : Component, TooltipClient, copycow::ArrowTarget
{
    Knob (CowEditor& e, int i) : ed (e), index (i) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (spec().mapName); }
    const KnobSpec& spec() const { return ed.specs[(size_t) index]; }
    String getTooltip() override { return ed.mapping >= 0 ? String() : spec().tip; }
    RangedAudioParameter& param() const { return *ed.proc.apvts.getParameter (spec().id()); }
    bool hitTest (int x, int y) override { if (spec().wide > 0) return true; return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec().r; }
    void paint (Graphics& g) override
    {
        const float r = spec().r, w = jmax (3.6f, r * 0.12f), v = param().getValue(); const auto mid = getLocalBounds().toFloat().getCentre(); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); };
        if (spec().wide > 0) { slider (g, mid, v); return; }
        if (modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
        {
            const float b = jlimit (0.0f, 1.0f, v + shown), R = r * 0.98f; Path arc; arc.addCentredArc (mid.x, mid.y, R, R, 0, rad (jmin (v, b)), rad (jmax (v, b)), true); g.setColour (teal.withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
            const auto tip = mid.getPointOnCircumference (R, rad (b)); g.setColour (mint.withAlpha (0.3f)); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (tip.x - 3.2f, tip.y - 3.2f, 6.4f, 6.4f);
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f); p.applyTransform (AffineTransform::rotation (rad (v)).translated (mid)); if (arrowOn) { copycow::ArrowKeys::glowRing (g, mid, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (cream); g.fillPath (p); }
    }
    // Liegender Schieber, gezeichnet wie der senkrechte neben DEPTH
    float across (float v) const { return (float) getWidth() * 0.5f + (v - 0.5f) * (spec().wide - 18); }
    void slider (Graphics& g, Point<float> mid, float v) const
    {
        const float y = mid.y, half = spec().wide * 0.5f - 3, x = across (v); auto bar = [&g] (float x0, float x1, float cy, float h, Colour c) { g.setColour (c); g.fillRoundedRectangle (x0 - h, cy - h, x1 - x0 + 2 * h, 2 * h, h); };
        bar (mid.x - half, mid.x + half, y + 0.8f, 3.4f, Colours::white.withAlpha (0.4f)); bar (mid.x - half, mid.x + half, y, 3, Colour (0xff161518));
        if (modulated) { const float b = across (jlimit (0.0f, 1.0f, v + shown)); g.setColour (teal.withAlpha (0.9f)); g.fillRoundedRectangle (jmin (x, b), y - 1.5f, std::abs (b - x), 3, 1.5f); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (b - 3, y - 3, 6, 6); }
        auto cap = [&g] (float cx, float cy, float w, float h, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - w * 0.5f, cy - h * 0.5f, w, h, r); }; cap (x + 1.5f, y + 2, 16, 24, 4, Colours::black.withAlpha (0.35f)); cap (x, y, 16, 24, 4, Colour (0xff0c0c0e)); cap (x, y - 0.6f, 14, 22, 3, Colour (0xff56535c)); cap (x, y + 0.5f, 13, 21, 3, Colour (0xff2b292f));
        if (arrowOn) { Path l; l.addRoundedRectangle (x - 1.1f, y - 9, 2.2f, 18, 1.1f); copycow::ArrowKeys::glow (g, l, 2.2f); } else cap (x, y, 2.2f, 20, 1.1f, cream);
    }
    void mouseDown (const MouseEvent& e) override
    {
        held = &param(); start = raw = held->getValue(); last2 = {}; held->beginChangeGesture(); if (spec().grab) spec().grab (true);
        if (spec().wide > 0 && std::abs (e.position.x - across (raw)) > 12) set (raw = jlimit (0.0f, 1.0f, (e.position.x - (float) getWidth() * 0.5f) / (spec().wide - 18) + 0.5f)); else tell();
    }
    void mouseDrag (const MouseEvent& e) override { if (held == nullptr) return; const Point<float> d = e.position - e.mouseDownPosition; const bool lying = spec().wide > 0; const float go = lying ? d.x - last2.x : last2.y - d.y, travel = lying ? spec().wide - 18 : spec().travel; last2 = d; raw = jlimit (0.0f, 1.0f, raw + go / (travel * (e.mods.isShiftDown() ? 5.0f : 1.0f))); set (std::abs (raw - 0.5f) < spec().detent ? 0.5f : raw); }
    void mouseUp (const MouseEvent&) override { if (held) { held->endChangeGesture(); if (spec().grab) spec().grab (false); } held = nullptr; }
    void mouseDoubleClick (const MouseEvent&) override { auto& p = param(); p.beginChangeGesture(); set (p.getDefaultValue()); p.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    {
        auto& p = param(); const int n = spec().snap; if (n > 0) { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < 0.02f || now - wheelAt < 90u) return; wheelAt = now; }
        p.beginChangeGesture(); set (n > 0 ? (std::round (p.getValue() * (float) n) + (d.deltaY > 0 ? 1.0f : -1.0f)) / (float) n : p.getValue() + d.deltaY * 0.25f); p.endChangeGesture();
    }
    void set (float v) { param().setValueNotifyingHost (jlimit (0.0f, 1.0f, v)); ed.proc.dirty = true; tell(); repaint(); }
    void tell() { ed.say (spec().mapName, ed.knobText (index)); }
    void arrow (int d, bool fine) override { const float s = ed.knobStep (index); set (copycow::ArrowKeys::next (param(), d, fine && s < 0.02f, s)); }
    RangedAudioParameter* arrowParameter() override { return &param(); }
    CowEditor& ed; int index; RangedAudioParameter* held = nullptr; float start = 0, raw = 0, last = -1, shown = 0; Point<float> last2; uint32 wheelAt = 0; bool modulated = false;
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
        handText (g, ed.motto, 40, 84, 27, 0, name); if (logo) logo->drawWithin (g, { W - 242.0f, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, fy, 22, 2, name, 0.5f); handText (g, "LOOKS", W / 2 - 17.0f, fy, 22, 2, name, 0.5f); handText (g, "MOD", W - 92.0f, fy, 22, 2, name, 0.5f);
        {   // Hebel liegt quer: links zu, rechts auf, wie die Schublade. Beide Bilder im Uhrzeigersinn gedreht, damit das Licht von oben bleibt
            const auto& i = ed.proc.modOpen ? up : down; const float k = 56.0f / (float) i.getWidth(); g.setOpacity (1.0f); g.drawImageTransformed (i, AffineTransform::translation (-0.5f * (float) i.getWidth(), -0.5f * (float) i.getHeight()).scaled (k).rotated (MathConstants<float>::halfPi).translated (W - 60.0f, fy)); }
        ed.paintPanel (g); for (auto& s : ed.specs) if (s.label) handText (g, s.label(), s.x, s.labelY, s.font, 1, ink, s.font < 20 ? 0.45f : 0.6f);
    }
    CowEditor& ed; std::unique_ptr<Drawable> title[2], minis, logo; Image up, down; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
};

//==============================================================================
// MILK-SHAKE, die Schublade rechts, 424 x 938. Je Modulator eine Zeile: links im Display, rechts daneben seine Platte
struct CowEditor::Drawer : Component
{
    enum What { Shape, Rate, Depth, Target, Sync };
    static constexpr int len = 96;   // Punkte der Kurve, gut drei Sekunden
    static constexpr float top = 102, pitch = 94; static float rowY (int s) { return top + pitch * (float) s; }   // Zeilen, y in der Schublade

    static String id (int s, int what) { static const char* n[] = { "Shape", "Rate", "Depth", "Target", "Sync" }; return "mod" + String (s + 1) + n[what]; }
    String cell (int s, int t) const { return proc.cellId (s, t); }
    int own() const { return proc.numOwn; } int total() const { return proc.targets.size(); }

    //==========================================================================
    struct Mini : Component, TooltipClient, copycow::ArrowTarget
    {
        Mini (Drawer& d, int s, int w) : drawer (d), slot (s), what (w), radius (w == Rate ? 15.5f : 22.5f), param (*d.proc.apvts.getParameter (id (s, w))) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (id (s, w)); }
        void paint (Graphics& g) override
        {
            if (drawer.canMap (slot)) { const auto c = std::abs (milkshake::amount (drawer.proc.modSettings().slot[drawer.ed.mapping], drawer.own() + slot + (what == Rate ? 0 : 8))) > 0.004f ? Colours::white : Colour (0xff2df5d0); const bool mine = c == Colours::white; g.setColour (c.withAlpha (mine ? 0.45f : 0.12f)); g.fillEllipse (getLocalBounds().toFloat()); g.setColour (c.withAlpha (mine ? 1.0f : 0.7f)); g.drawEllipse (getLocalBounds().toFloat().reduced (mine ? 2.0f : 1.5f), mine ? 4.0f : 2.0f); }
            if (std::abs (shown) > 0.004f)   // Leuchtbogen wie am Hauptgeraet
            {
                const auto mid = getLocalBounds().toFloat().getCentre(); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); }; const float a = param.getValue(), b = jlimit (0.0f, 1.0f, a + shown); Path arc; arc.addCentredArc (mid.x, mid.y, radius * 0.92f, radius * 0.92f, 0, rad (jmin (a, b)), rad (jmax (a, b)), true);
                g.setColour (teal.withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (2.4f, PathStrokeType::curved, PathStrokeType::rounded)); const auto t = mid.getPointOnCircumference (radius * 0.92f, rad (b)); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (t.x - 2.4f, t.y - 2.4f, 4.8f, 4.8f);
            }
            const float w = jmax (3.0f, radius * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * radius, w, 0.35f * radius, w * 0.5f);
            const auto c = getLocalBounds().toFloat().getCentre(); p.applyTransform (AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (c)); if (arrowOn) { copycow::ArrowKeys::glowRing (g, c, radius); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (cream); g.fillPath (p); }
        }
        String getTooltip() override
        {
            if (drawer.ed.mapping >= 0) return {}; if (what == Depth) return "How far the target moves. In the middle nothing moves, left of it goes the other way.";
            const int s = drawer.proc.modSettings().slot[slot].shape; return s == milkshake::Dice ? "Does nothing here: DICE rolls on every hit." : s == milkshake::Follow || s == milkshake::Hit ? "How fast it falls back." : "Speed. In SYNC it locks to note values, in FREE it runs on its own.";
        }
        void mouseDown (const MouseEvent& e) override { held = ! drawer.canMap (slot); if (! held) { drawer.ed.assign (drawer.own() + slot + (what == Rate ? 0 : 8), e.mods.isShiftDown()); return; } start = param.getValue(); param.beginChangeGesture(); drawer.tell (slot, what); }
        void mouseDrag (const MouseEvent& e) override { if (held) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); }
        void mouseUp (const MouseEvent&) override { if (held) param.endChangeGesture(); held = false; }
        void mouseDoubleClick (const MouseEvent&) override { if (held) set (param.getDefaultValue()); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.25f); param.endChangeGesture(); }
        void set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == Depth) v = std::round (v * 200.0f) / 200.0f; param.setValueNotifyingHost (v); drawer.proc.dirty = true; repaint(); drawer.tell (slot, what); }
        // Noten rasten einzeln, DEPTH geht in halben Schritten von -100 bis 100
        void arrow (int d, bool fine) override { const bool notes = what == Rate && drawer.proc.modSettings().slot[slot].sync; set (copycow::ArrowKeys::next (param, d, fine && what == Rate && ! notes, notes ? 1.0f / 29 : what == Depth && fine ? 0.005f : 0.01f)); }
        RangedAudioParameter* arrowParameter() override { return &param; }
        Drawer& drawer; int slot, what; float radius; RangedAudioParameter& param; float start = 0, last = -1, shown = 0; bool held = false;
    };
    // Schieber 100 bis 400 %, senkrecht direkt neben DEPTH, weil er DEPTH vervielfacht. Oben ist am staerksten
    struct Range : Component, SettableTooltipClient, copycow::ArrowTarget
    {
        Range (Drawer& d, int s) : drawer (d), param (*d.proc.apvts.getParameter ("mod" + String (s + 1) + "Range")) { setTitle ("Mod " + String (s + 1) + " Range"); setTooltip ("Multiplies DEPTH: up to four times stronger."); setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float bottom = 46, notch = 11;   // Mitte der Stellung 100 %
        int value() const { return roundToInt (param.getValue() * 3); }
        void set (int v) { v = jlimit (0, 3, v); if (v != value()) { param.setValueNotifyingHost ((float) v / 3); drawer.proc.dirty = true; drawer.panel.repaint(); repaint(); } }
        void paint (Graphics& g) override
        {
            shown = value(); auto bar = [&g] (float x, float a, float b, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (x - r, a - r, 2 * r, b - a + 2 * r, r); }; const float x = (float) getWidth() * 0.5f, y = bottom - notch * (float) shown, end = bottom - 3 * notch;
            bar (x + 0.7f, end, bottom, 4.3f, Colours::white.withAlpha (0.35f)); bar (x, end, bottom, 4, Colour (0xff161518)); for (int i = 0; i < 4; ++i) { const float p = bottom - notch * (float) i; bar (x, p, p, 0.9f, Colour (0xff8a8890)); }
            auto cap = [&g] (float cx, float cy, float w, float h, float r, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - w * 0.5f, cy - h * 0.5f, w, h, r); }; cap (x + 1, y + 1.5f, 15, 11, 4.5f, Colours::black.withAlpha (0.35f)); cap (x, y, 15, 10.5f, 4.5f, Colour (0xff0c0c0e)); cap (x, y - 0.5f, 13, 8, 3.5f, Colour (0xff4a4950)); cap (x, y + 0.7f, 12.5f, 6.5f, 3, Colour (0xff2b2a2f)); if (arrowOn) { Path l; l.addRoundedRectangle (x - 3.75f, y - 0.9f, 7.5f, 1.8f, 0.9f); copycow::ArrowKeys::glow (g, l, 1.8f); } else cap (x, y, 7.5f, 1.8f, 0.9f, cream);
            g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (drawer.numbers, roundToInt (x) - 16, 60, 32, 14, 0, 28 * shown, 64, 28);
        }
        void slide (float y) { set (roundToInt ((bottom - y) / notch)); }
        void arrow (int d, bool) override { set (value() + d); }
        RangedAudioParameter* arrowParameter() override { return &param; }
        void mouseDown (const MouseEvent& e) override { param.beginChangeGesture(); if (e.position.y > 56) set ((value() + 1) % 4); else slide (e.position.y); }
        void mouseDrag (const MouseEvent& e) override { if (e.getDistanceFromDragStart() > 3) slide (e.position.y); }
        void mouseUp (const MouseEvent&) override { param.endChangeGesture(); }
        Drawer& drawer; RangedAudioParameter& param; int shown = -1;
    };
    bool canMap (int) const { return ed.mapping >= 0; }   // jeder darf an jeden, auch an sich selbst

    //==========================================================================
    // Display, 230 x 784: Kopfzeile 28, dann acht Zeilen auf der Hoehe ihrer Platten
    struct Panel : Component, TooltipClient
    {
        explicit Panel (Drawer& d) : drawer (d), gr ((PH - head - 5) / (float) d.total()) { setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float PW = 230, PH = 784, head = 28, gg = 74, gc = (PW - gg - 3) / 8, ph = 36;   // gg, gc, gr: Tabelle. ph: Zeile in der Auswahl
        enum List { Shapes, Targets, Times }; int count() const { return pick % 3 == Targets ? drawer.total() : pick % 3 == Times ? milkshake::kNumNotes : (int) milkshake::kNumShapes; }
        static constexpr float cx0 = 28, cx1 = 160, cy = 37, amp = 28, low = 69;   // Kurve und Unterkante des oberen Teils einer Zeile
        int pickAt (Point<float> p) const { return p.y < 34 ? -1 : (int) ((p.y - 34) / ph) * 2 + (p.x > PW * 0.5f ? 1 : 0); }

        String getTooltip() override
        {
            const auto p = getMouseXYRelative().toFloat(); const auto m = drawer.proc.modSettings(); static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.", "Wanders smoothly to random values.", "Follows how loud your sound is.", "Jumps up on every hit in your sound, then falls. RATE sets how fast.", "A new random value on every hit in your sound." };
            if (pick >= 0) { const int i = pickAt (p); if (i < 0) return p.x > PW - 70 ? "Back without changing anything." : ""; if (pick % 3 == Times) return i < milkshake::kNumNotes ? "Runs at this speed, in time with the song. T means triplet." : ""; if (pick % 3 == Targets) return i < drawer.own() ? String ("Move this one.") : i < drawer.own() + 8 ? "Changes the speed of modulator " + String (i - drawer.own() + 1) + "." : i < drawer.total() ? "Changes the depth of modulator " + String (i - drawer.own() - 7) + "." : String(); return i < (int) milkshake::kNumShapes ? shapes[i] : ""; }
            if (grid) return p.y < head ? (p.x < gg ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.") : p.x < gg ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click clears it.";
            if (p.y < head) return p.x > PW - 60 ? "Shows every modulator and every target in one table." : ""; const int s = (int) ((p.y - head) / pitch); if (s > 7) return {}; const float y = p.y - head - (float) s * pitch;
            if (active (m.slot[s]) && clearAt (s).contains (p)) return "Clears only this modulator. The others stay."; if (y < low) { if (p.x < cx1 + 6) return String (shapes[m.slot[s].shape]) + " The bright curve is what it does, the dim one its full shape. Click for more shapes."; if (y < 24) return "How far it moves the target. Click for the table with all targets."; if (m.slot[s].shape == milkshake::Dice) return "Rolls on every hit, so it has no speed."; return y < 43 ? "SYNC follows the song, FREE does not. Click to switch." : "Its speed. Click for the list of all note values."; }
            return p.x < 33 ? "This modulator on or off." : p.x < 66 ? "Click MAP, then click the knob or slider you want to move. White ones are taken, click again to let go. Shift adds more, Esc cancels." : p.x < 156 ? "What it moves. Click to pick something else." : "Its shape. Click to pick another one.";
        }
        void paint (Graphics& g) override
        {
            g.setColour (dark); g.fillRect (3.0f, 3.0f, PW - 6, PH - 6);
            const auto m = drawer.proc.modSettings();
            if (pick >= 0) paintPick (g, m); else if (grid) paintGrid (g, m); else paintNormal (g, m);
            g.setColour (Colours::black.withAlpha (0.3f)); for (float y = 3; y < PH - 3; y += 3) g.fillRect (3.0f, y, PW - 6, 1.0f);
        }
        void paintPick (Graphics& g, const milkshake::Settings& m)
        {
            const int kind = pick % 3, s = pick / 3, n = count(); const auto& q = m.slot[s]; const int cur = kind == Targets ? q.target : kind == Shapes ? q.shape : q.sync ? milkshake::noteIndex (q.rate) : -1;
            text (g, "MOD " + String (s + 1) + (kind == Targets ? " TARGET" : kind == Shapes ? " SHAPE" : " TIME"), 10, 22, yellow, 20); text (g, "CLOSE", PW - 10, 22, mint, 20, 2);
            for (int i = 0; i < n; ++i)
            {
                const float w = PW * 0.5f, x = (float) (i % 2) * w, y = 36 + (float) (i / 2) * ph;
                if (i == cur) { g.setColour (pink.withAlpha (0.55f)); g.fillRect (x + 5, y, w - 9, ph - 6); }
                text (g, kind == Targets ? drawer.proc.targets[i] : String (kind == Shapes ? milkshake::kShapeNames[i] : milkshake::kNoteNames[i]), x + 11, y + 22, i == cur ? Colours::white : mint, 20);
            }
        }
        void paintNormal (Graphics& g, const milkshake::Settings& m)
        {
            text (g, "MODULATORS", 10, 21, yellow, 19); g.setColour (purple); g.fillRect (PW - 58, 5.0f, 52.0f, 21.0f); text (g, "GRID", PW - 32, 21, mint, 19, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float y = head + (float) s * pitch, tx = 11; const bool isOn = drawer.proc.modOn (s); const float al = isOn ? 1.0f : 0.42f;
                const bool picked = drawer.ed.mapping == s; g.setColour (picked ? purple.withAlpha (0.75f) : plum.withAlpha (isOn ? 0.42f : 0.2f)); g.fillRect (4.0f, y + 2, PW - 8, pitch - 4); g.setColour ((isOn ? violet : Colour (0xff3b2f78)).withAlpha (0.9f)); g.fillRect (4.0f, y + 2, PW - 8, 1.5f);
                // Kurve ueber die volle Hoehe: matt die ganze Form, hell das, was davon ankommt
                const float mid = y + cy, w = cx1 - cx0; const bool up = milkshake::isUnipolar (q.shape); const float sign = q.depth < 0 ? -1.0f : 1.0f, zero = up ? mid + sign * amp : mid, tall = up ? 2 * amp : amp;
                g.setColour (Colour (0xff0b0820).withAlpha (0.75f)); g.fillRect (cx0 - 2, y + 5, w + 6, 2 * amp + 6); g.setColour (violet.withAlpha (0.3f * al)); for (float x = cx0; x < cx1; x += 7) g.fillRect (x, zero - (up ? sign : 0.5f), 3.0f, 1.0f);
                Path full, line, fill; float px = 0, py = 0; fill.startNewSubPath (cx0, zero);
                for (int k = 0; k < len; ++k)
                {
                    const int i = (drawer.tracePos + k) % len; px = cx0 + w * (float) k / (float) (len - 1); const float a = zero - sign * drawer.wave[s][i] * tall; py = jlimit (mid - amp, mid + amp, zero - drawer.trace[s][i] * tall);
                    if (k) { full.lineTo (px, a); line.lineTo (px, py); } else { full.startNewSubPath (px, a); line.startNewSubPath (px, py); } fill.lineTo (px, py);
                }
                fill.lineTo (cx1, zero); fill.closeSubPath(); g.setColour (violet.withAlpha (0.55f * al)); g.strokePath (full, PathStrokeType (1.2f));
                if (isOn) { g.setColour (mint.withAlpha (0.16f)); g.fillPath (fill); g.setColour (mint); g.strokePath (line, PathStrokeType (2.2f, PathStrokeType::curved)); g.setColour (yellow.withAlpha (0.3f)); g.fillEllipse (px - 6, py - 6, 12, 12); g.setColour (yellow); g.fillEllipse (px - 3.2f, py - 3.2f, 6.4f, 6.4f); }
                text (g, String (s + 1), tx - 1, y + 21, picked ? Colours::white : yellow.withAlpha (al), 22); if (picked) { g.setColour (Colours::white); g.drawRect (4.0f, y + 1, PW - 8, pitch - 2, 2.5f); } int more = 0; for (int t = 0; t < drawer.total(); ++t) if (t != q.target && std::abs (milkshake::amount (q, t)) > 0.004f) ++more; if (more) text (g, "+" + String (more), 7, y + 58, rose, 17);
                const int depth = roundToInt (q.depth * 100) * q.range; text (g, (depth > 0 ? "+" : "") + String (depth) + "%", PW - 9, y + 20, rose.withAlpha (al), 19, 2);
                char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); const bool dice = q.shape == milkshake::Dice; if (! dice) text (g, q.sync ? "SYNC" : "FREE", PW - 9, y + 39, rose.withAlpha (0.8f * al), 17, 2); text (g, b, PW - 9, y + (dice ? 48 : 58), mint.withAlpha (al), 19, 2);
                // eine Zeile: ON, MAP, Ziel, Form
                const Rectangle<float> bOn (7, y + 71, 25, 18), bMap (35, y + 71, 29, 18); const bool mapping = drawer.ed.mapping == s; const float by = y + 85;
                g.setColour (isOn ? purple : Colour (0xff3b2f78)); if (isOn) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, isOn ? "ON" : "OFF", bOn.getCentreX(), by, isOn ? Colours::white : Colour (0xff9a8fd0), 18, 1);
                if (mapping) { g.setColour (Colours::white.withAlpha (Time::getMillisecondCounter() / 300 % 2 ? 1.0f : 0.75f)); g.fillRect (bMap); } else { g.setColour (violet); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), by, mapping ? dark : mint, 18, 1);
                if (active (q)) { const auto c = clearAt (s); const bool over = c.contains (getMouseXYRelative().toFloat()); g.setColour (over ? Colours::white : rose); g.drawRect (c, 1.0f); const float x = c.getCentreX(), m2 = c.getCentreY(); g.drawLine (x - 4, m2 - 4, x + 4, m2 + 4, 2); g.drawLine (x - 4, m2 + 4, x + 4, m2 - 4, 2); }
                const float room = PW - 9 - widthOf (pixel (18), milkshake::kShapeNames[q.shape]) - 6 - 88, need = widthOf (pixel (18), drawer.proc.targets[q.target]); text (g, drawer.proc.targets[q.target], 88, by, (isOn ? yellow : mint).withAlpha (al), need > room ? 18 * room / need : 18); text (g, milkshake::kShapeNames[q.shape], PW - 9, by, mint.withAlpha (al), 18, 2);
            }
        }
        // Tabelle: Spalten sind die Modulatoren, Zeilen die Ziele. Balken steigen oder fallen wie beim Ziehen
        void paintGrid (Graphics& g, const milkshake::Settings& m)
        {
            g.setColour (plum.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, PW - 6, head - 4); g.setColour (purple); g.fillRect (5.0f, 5.0f, gg - 10, head - 8); text (g, "BACK", gg * 0.5f, 20, mint, 18, 1);
            for (int s = 0; s < 8; ++s) text (g, String (s + 1), gg + ((float) s + 0.5f) * gc, 20, drawer.proc.modOn (s) ? yellow : Colour (0xffb06f9c), 19, 1);
            for (int t = 0; t < drawer.total(); ++t)
            {
                const float y = head + (float) t * gr, mid = y + gr * 0.5f, hh = gr * 0.5f - 1.5f; text (g, drawer.proc.targets[t], 7, mid + 4.5f, t < drawer.own() ? mint : rose, 14);
                for (int s = 0; s < 8; ++s)
                {
                    const auto& q = m.slot[s]; const bool isOn = drawer.proc.modOn (s); const float a = milkshake::amount (q, t), x = gg + (float) s * gc + 1, w = gc - 2;
                    g.setColour (plum.withAlpha (0.35f)); g.fillRect (x, y + 1.5f, w, 2 * hh); if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff6a5bb0)); g.fillRect (x + w * 0.5f - 1.5f, mid - 1, 3.0f, 2.0f); continue; }
                    g.setColour ((a > 0 ? pink : Colour (0xff3a6cff)).withAlpha (isOn ? 0.75f : 0.25f)); g.fillRect (x, a > 0 ? mid - a * hh : mid, w, std::abs (a) * hh);
                    text (g, String (std::abs (roundToInt (a * 100) * q.range)), x + w * 0.5f + 0.5f, mid + 4.5f, t == q.target ? Colour (0xfffff08c) : Colours::white, 14, 1);
                }
            }
        }
        static Rectangle<float> clearAt (int s) { return { 67, head + (float) s * pitch + 71, 17, 18 }; }   // X neben MAP: nur diesen Modulator leeren
        static bool active (const milkshake::Slot& q) { for (int t = 0; t < milkshake::kMaxTargets; ++t) if (std::abs (milkshake::amount (q, t)) > 0.004f) return true; return false; }

        void mouseDown (const MouseEvent& e) override
        {
            auto& proc = drawer.proc; const auto m = proc.modSettings(); const float x = e.position.x, y = e.position.y; drag = nullptr; proc.dirty = true;
            if (pick >= 0)
            {
                const int kind = pick % 3, s = pick / 3, i = pickAt (e.position); if (i < 0) { if (x > PW - 70) pick = -1; repaint(); return; }
                if (i < count())
                {
                    if (kind == Times) { proc.setParam (id (s, Sync), 1); proc.setParam (id (s, Rate), (float) i / (float) (milkshake::kNumNotes - 1)); }
                    else { if (kind == Targets) proc.setParam (drawer.cell (s, i), 0); proc.setParam (id (s, kind == Targets ? Target : Shape), (float) i); }
                    pick = -1;
                }
                repaint(); return;
            }
            if (grid)
            {
                if (x < gg) { if (y < head) grid = false; repaint(); return; }
                const int s = (int) ((x - gg) / gc), t = (int) ((y - head) / gr); if (s > 7) return;
                if (y < head) { pick = s * 3 + Shapes; repaint(); return; }
                if (t >= drawer.total()) return;
                int main = m.slot[s].target; if (! active (m.slot[s]) && t != main) { proc.setParam (id (s, Target), (float) t); main = t; }   // erstes Feld wird Hauptziel
                drag = proc.apvts.getParameter (t == main ? id (s, Depth) : drawer.cell (s, t)); drag->beginChangeGesture(); start = drag->getValue(); moved = false; return;
            }
            if (y < head) { if (x > PW - 62) grid = true; repaint(); return; }
            const int s = (int) ((y - head) / pitch); if (s > 7) return; const float ry = y - head - (float) s * pitch;
            const bool dice = m.slot[s].shape == milkshake::Dice; if (active (m.slot[s]) && clearAt (s).contains (e.position)) { drawer.ed.clearSlot (s); return; }
            if (ry < low) { if (x < cx1 + 6) pick = s * 3 + Shapes; else if (ry < 24) grid = true; else if (dice) {} else if (ry < 43) proc.setParam (id (s, Sync), m.slot[s].sync ? 0.0f : 1.0f); else pick = s * 3 + Times; }
            else if (x < 33) { const bool idle = ! active (m.slot[s]); if (idle) proc.setParam (id (s, Depth), 0.4f); proc.setParam ("mod" + String (s + 1) + "On", proc.modOn (s) && ! idle ? 0.0f : 1.0f); }
            else if (x < 66) drawer.ed.setMapping (drawer.ed.mapping == s ? -1 : s); else pick = s * 3 + (x < 156 ? Targets : Shapes);
            repaint();
        }
        void mouseDrag (const MouseEvent& e) override { if (drag && (moved || std::abs (e.getDistanceFromDragStartY()) > 2)) { moved = true; drag->setValueNotifyingHost (std::round (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / 180.0f) * 200.0f) / 200.0f); repaint(); } }
        void mouseUp (const MouseEvent&) override { if (drag) { if (! moved && std::abs (drag->getValue() - 0.5f) < 0.002f) drag->setValueNotifyingHost (0.7f); drag->endChangeGesture(); drag = nullptr; repaint(); } }
        void mouseDoubleClick (const MouseEvent& e) override
        {
            if (! grid || pick >= 0 || e.position.y < head || e.position.x < gg) return;
            const int s = (int) ((e.position.x - gg) / gc), t = (int) ((e.position.y - head) / gr); if (s > 7 || t >= drawer.total()) return;
            if (drag) { drag->endChangeGesture(); drag = nullptr; }
            if (drawer.proc.modSettings().slot[s].target == t) drawer.proc.setParam (id (s, Depth), 0); drawer.proc.setParam (drawer.cell (s, t), 0); repaint();
        }
        Drawer& drawer; const float gr; int pick = -1; bool grid = false, moved = false; RangedAudioParameter* drag = nullptr; float start = 0;
    };

    //==========================================================================
    explicit Drawer (CowEditor& e) : ed (e), proc (e.proc), panel (*this)
    {
        setOpaque (true);
        shots[0] = e.drawerPics.metal; shots[1] = e.drawerPics.wood; shots[2] = e.drawerPics.fur; lit = e.drawerPics.lit;
        title = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); titleBlack = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); if (titleBlack) titleBlack->replaceColour (Colours::white, black); numbers = picture (BinaryData::prozent_png, BinaryData::prozent_pngSize);
        for (int s = 0; s < 8; ++s) { auto* x = ranges.add (new Range (*this, s)); addAndMakeVisible (x); x->setBounds (376, roundToInt (rowY (s)) + 6, 34, 78); }
        addAndMakeVisible (panel); panel.setBounds (24, 74, (int) Panel::PW, (int) Panel::PH);
        for (int s = 0; s < 8; ++s) for (int w : { (int) Rate, (int) Depth })
        {
            auto* k = minis.add (new Mini (*this, s, w)); addAndMakeVisible (k); const float cx = w == Rate ? 295.0f : 349.0f, cy = rowY (s) + (w == Rate ? 49.0f : 39.0f);
            k->setBounds (Rectangle<float> (cx - k->radius, cy - k->radius, 2 * k->radius, 2 * k->radius).toNearestInt());
        }
        for (int b = 0; b < 2; ++b) { auto* p = presses.add (new Press (b ? "Clear" : "Random", [this, b] { if (b) proc.clearMods(); else proc.randomiseMods(); flash[b] = 6; repaint(); })); addAndMakeVisible (p); p->setBounds ((b ? 356 : 158) - 22, 887, 44, 44); p->setTooltip (b ? "Clears all eight. The X next to MAP clears only that one." : "Rolls new modulations."); }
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
        Path clip; clip.addEllipse (box); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (0, 0, (float) MW, (float) MH));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (shots[jlimit (1, 3, proc.look) - 1], Rectangle<float> (0, 0, (float) MW, (float) MH));
        const bool light_ = proc.look != 3; const Colour name = light_ ? Colours::white : black; if (auto& t = light_ ? title : titleBlack) t->drawWithin (g, { 26, 14, 240, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), 1.0f);
        handText (g, "SHAKES THE WHOLE COW", 26, 47, 17, 0, name, 0.4f); handText (g, "RANDOM", 130, 909, 18, 2, name, 0.5f); handText (g, "CLEAR", 328, 909, 18, 2, name, 0.5f);
        for (int b = 0; b < 2; ++b) light (g, b ? 356.0f : 158.0f, 909, 17, flash[b] > 0 ? 1.0f : 0.0f, 10);
        for (int s = 0; s < 8; ++s)
        {
            const float y = rowY (s); light (g, 290, y + 21, 7, led[s], 6);
            handText (g, String (s + 1), 306, y + 21, 19, 1, ink, 0.5f); handText (g, "RATE", 295, y + 74, 12.5f, 1, ink, 0.4f); handText (g, "DEPTH", 349, y + 74, 12.5f, 1, ink, 0.4f);
            g.setColour (ink.withAlpha (0.28f)); g.fillRect (318.5f, y + 16, 1.0f, 64.0f); g.setColour (Colours::white.withAlpha (0.3f)); g.fillRect (319.5f, y + 16, 1.0f, 64.0f);   // feine Linie: RATE hier, DEPTH mit seinem Schieber dort
        }
    }
    void tick()   // 30-mal pro Sekunde
    {
        const auto m = proc.modSettings(); tracePos = (tracePos + 1) % len;
        for (int s = 0; s < 8; ++s)
        {
            const float o = proc.engineMod.out[s].load(); const bool on = proc.modOn (s), act = Panel::active (m.slot[s]) && on;
            const int now = (tracePos + len - 1) % len; wave[s][now] = proc.engineMod.wave[s].load(); trace[s][now] = on ? jlimit (-1.0f, 1.0f, (m.slot[s].depth < 0 ? -o : o) * (float) m.slot[s].range) : 0.0f;
            const float v = act ? jmin (1.0f, std::abs (o) * 1.6f) : 0.0f; if (std::abs (v - led[s]) > 0.02f) { led[s] = v; if (isVisible()) repaint (276, roundToInt (rowY (s)) + 7, 28, 28); }
        }
        if (! isVisible()) return;
        for (auto& f : flash) if (f > 0 && --f == 0) repaint (0, 879, MW, 59);
        for (auto* x : ranges) if (x->shown != x->value()) x->repaint(); for (auto* k : minis) { const float v = k->param.getValue(), a = k->what == Rate ? proc.engineMod.rateMod[k->slot].load() : proc.engineMod.depthMod[k->slot].load() * 0.5f; if (! approximatelyEqual (k->last, v) || std::abs (a - k->shown) > 0.004f) { k->last = v; k->shown = std::abs (a) < 0.004f ? 0 : a; k->repaint(); } }
        panel.repaint();
    }

    CowEditor& ed; CowProcessor& proc; Panel panel; OwnedArray<Mini> minis; OwnedArray<Press> presses;
    Image shots[3], lit; std::unique_ptr<Drawable> title, titleBlack; Image numbers; OwnedArray<Range> ranges; float trace[8][len] {}, wave[8][len] {}, led[8] {}; int tracePos = 0, flash[2] {};
};

//==============================================================================
struct CowEditor::MapLayer : Component
{
    explicit MapLayer (CowEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); }
    static Path ring (const KnobSpec& s, float more) { Path p; if (s.wide > 0) p.addRoundedRectangle (Rectangle<float> (s.wide + 2 * more, 24 + 2 * more).withCentre ({ s.x, s.y }), 7); else p.addEllipse (circle (s, more)); return p; }
    static Rectangle<float> circle (const KnobSpec& s, float more) { const float r = s.r + more; return { s.x - r, s.y - r, 2 * r, 2 * r }; }
    int find (Point<float> q) const { for (int i = 0; i < (int) ed.specs.size(); ++i) { auto& s = ed.specs[(size_t) i]; if (s.target >= 0 && s.wide > 0 && Rectangle<float> (s.wide + 8, 30).withCentre ({ s.x, s.y }).contains (q)) return i; if (s.target >= 0 && s.wide <= 0 && q.getDistanceFrom ({ s.x, s.y }) <= s.r + jmin (9.0f, s.r * 0.2f)) return i; } return -1; }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return; const auto screenArea = ed.screen->getBoundsInParent().toFloat();
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (getLocalBounds().toFloat()); shade.addRectangle (screenArea); for (auto& s : ed.specs) if (s.target >= 0) shade.addPath (ring (s, 5));
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade); const auto m = ed.proc.modSettings();
        for (int i = 0; i < (int) ed.specs.size(); ++i)
        {
            auto& s = ed.specs[(size_t) i]; if (s.target < 0) continue; const auto b = ring (s, 5); const Colour c = std::abs (milkshake::amount (m.slot[ed.mapping], s.target)) > 0.004f ? Colours::white : teal; const bool mine = c == Colours::white;   // weiss: bewegt er schon
            if (mine || i == over) { g.setColour (c.withAlpha (mine ? 0.3f : 0.2f)); g.fillPath (b); } g.setColour (c.withAlpha (mine ? 0.5f : 0.2f)); g.strokePath (b, PathStrokeType (mine ? 11.0f : 6.0f)); g.setColour (c.withAlpha (mine || i == over ? 1.0f : 0.75f)); g.strokePath (b, PathStrokeType (mine ? 4.5f : i == over ? 4.0f : 2.0f));
        }
        const auto line = screenArea.reduced (3).removeFromBottom (27); g.setColour (plum); g.fillRect (line); const float y = line.getBottom() - 8; const String n = "MOD " + String (ed.mapping + 1); text (g, n, line.getX() + 10, y, Colours::white, 20); const auto& q = m.slot[ed.mapping]; String has; int count = 0; for (int t = 0; t < ed.proc.targets.size(); ++t) if (std::abs (milkshake::amount (q, t)) > 0.004f && ++count <= 3) has << (has.isEmpty() ? "MOVES " : ", ") << ed.proc.targets[t]; if (count > 3) has << " +" << (count - 3);
        const bool taken = over >= 0 && std::abs (milkshake::amount (q, ed.specs[(size_t) over].target)) > 0.004f; text (g, over >= 0 ? ed.specs[(size_t) over].mapName + (taken ? ", CLICK TO LET GO" : "") : count ? has : String ("CLICK A KNOB"), line.getX() + 20 + widthOf (pixel (20), n), y, taken || (over < 0 && count) ? Colours::white : mint, 20);
        float right = line.getRight() - 10; if (count) { const auto c = clearArea(); g.setColour (overClear ? Colours::white : rose); g.fillRoundedRectangle (c, 4); text (g, "CLEAR", c.getCentreX(), y, dark, 19, 1); right = c.getX() - 14; } text (g, "SHIFT ADDS   ESC CANCELS", right, y, rose, 20, 2);
    }
    Rectangle<float> clearArea() const { return ed.screen->getBoundsInParent().toFloat().reduced (3).removeFromBottom (27).removeFromRight (72).reduced (6, 4); }
    bool onClear (Point<float> p) const { return ed.mapping >= 0 && clearArea().expanded (4).contains (p) && Drawer::Panel::active (ed.proc.modSettings().slot[ed.mapping]); }
    void mouseMove (const MouseEvent& e) override { const bool c = onClear (e.position); const int t = c ? -1 : find (e.position); if (t != over || c != overClear) { over = t; overClear = c; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = -1; overClear = false; repaint(); }
    void mouseDown (const MouseEvent& e) override { if (onClear (e.position)) { overClear = false; ed.clearSlot (ed.mapping); return; } const int t = find (e.position); if (t < 0) ed.setMapping (-1); else ed.assign (ed.specs[(size_t) t].target, e.mods.isShiftDown()); }
    CowEditor& ed; int over = -1; bool overClear = false;
};

//==============================================================================
CowEditor::CowEditor (CowProcessor& p, int height, String n, String m, Pictures a, Pictures b, String pn) : AudioProcessorEditor (p), proc (p), H (height), title (n), motto (m), prefsName (pn), pics (a), drawerPics (b)
{
    if (proc.look == 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.look = jlimit (1, 3, ap.getUserSettings()->getIntValue ("look", 1)); }
    if (! proc.motionKnown) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.motion = ap.getUserSettings()->getBoolValue ("motion", true); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (true, true); tooltips.setLookAndFeel (&tipLook); arrows.attach (*this);
}
CowEditor::~CowEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void CowEditor::setScreen (std::unique_ptr<Screen> s, int y, float scale) { screen = std::move (s); device->addAndMakeVisible (*screen); screen->setBounds (40, y, SW, screen->h); if (scale < 1) screen->setTransform (AffineTransform::scale (scale, scale, 40, (float) y)); }
void CowEditor::addKnob (KnobSpec s) { specs.push_back (std::move (s)); }
void CowEditor::addPress (Rectangle<int> r, const String& n, std::function<void()> f, const String& tip) { auto* b = device->presses.add (new Press (n, std::move (f))); b->setTooltip (tip.isEmpty() ? n : tip); b->setBounds (r); device->addAndMakeVisible (b); }
void CowEditor::place (Component& c, Rectangle<int> r) { device->addAndMakeVisible (c); c.setBounds (r); }
void CowEditor::setMotion (bool on) { proc.motion = on; proc.motionKnown = true; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("motion", on); a.saveIfNeeded(); say ("COWS", on ? "BACK HOME" : "OUT ON THE FIELD"); }
void CowEditor::redraw() { device->repaint(); }
Component& CowEditor::content() { return *device; }
void CowEditor::redraw (Rectangle<int> r) { device->repaint (r); }
void CowEditor::finish()
{
    for (int i = 0; i < (int) specs.size(); ++i) { auto& s = specs[(size_t) i]; auto* k = device->knobs.add (new Knob (*this, i)); device->addAndMakeVisible (k); k->setBounds (s.wide > 0 ? Rectangle<float> (s.wide + 4, 30).withCentre ({ s.x, s.y }).toNearestInt() : Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
    const int fy = H - 29; addPress ({ 30, fy - 17, 60, 34 }, "90 %", [this] { proc.sizePercent = 90; applySize(); say ("SIZE", "90%"); }, "Back to the standard size, 90 %."); addPress ({ 92, fy - 17, 32, 34 }, "Smaller", [this] { stepSize (-1); }, "Smaller window."); addPress ({ 124, fy - 17, 32, 34 }, "Bigger", [this] { stepSize (1); }, "Bigger window.");
    addPress ({ W - 270, 26, 230, 66 }, title + " " + JucePlugin_VersionString, {}); badge = device->presses.getLast(); badge->setMouseCursor (MouseCursor::NormalCursor); addPress ({ W - 92, fy - 26, 64, 52 }, "MILK-SHAKE", [this] { toggleDrawer(); }, "Opens MILK-SHAKE on the right: eight modulators that move the knobs for you.");
    const char* looks[] = { "Metal", "Wood", "Cowhide" }; for (int i = 0; i < 3; ++i) addPress ({ W / 2 - 13 + 32 * i, fy - 17, 32, 34 }, looks[i], [this, i] { setLook (i + 1); }, String ("Look: ") + String (looks[i]).toLowerCase() + ". The sound stays the same.");
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (W + gap, 0, MW, MH); drawer->setVisible (proc.modOpen);
    mapLayer = std::make_unique<MapLayer> (*this); addChildComponent (*mapLayer); mapLayer->setBounds (0, 0, W, H); applySize(); startTimerHz (30);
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
void CowEditor::clearSlot (int s) { proc.clearMod (s); proc.dirty = true; say ("MOD " + String (s + 1), "CLEARED"); mapLayer->repaint(); drawer->repaint(); }
void CowEditor::assign (int target, bool add)
{
    const int s = mapping; if (s < 0) return; const auto q = proc.modSettings().slot[s]; const String id = "mod" + String (s + 1);
    if (std::abs (milkshake::amount (q, target)) > 0.004f) { if (target == q.target) proc.setParam (id + "Depth", 0); proc.setParam (proc.cellId (s, target), 0); proc.dirty = true; say (proc.targets[target], "LET GO"); mapLayer->repaint(); drawer->repaint(); return; }   // noch einmal geklickt: wieder loslassen
    if (add && Drawer::Panel::active (q)) { if (target != q.target) proc.setParam (proc.cellId (s, target), 0.4f); }
    else { proc.setParam (proc.cellId (s, target), 0); proc.setParam (id + "Target", (float) target); if (std::abs (q.depth) < 0.004f) proc.setParam (id + "Depth", 0.4f); }
    proc.setParam (id + "On", 1); proc.dirty = true; say ("MOD " + String (s + 1), proc.targets[target]); if (add) { mapLayer->repaint(); drawer->repaint(); } else setMapping (-1);
}
// Ziehen am Fenster stellt SIZE stufenlos, das Seitenverhaeltnis bleibt
static int widthFor (bool open) { return W + (open ? gap + MW : 0); }
void CowEditor::resized()
{
    if (fitting || ! drawer) return; const float z = (float) getWidth() / (float) widthFor (proc.modOpen); if (getWidth() > 0) proc.sizePercent = jlimit (50, 150, roundToInt (z * 100));
    const auto t = AffineTransform::scale (z); device->setTransform (t); if (mapLayer) mapLayer->setTransform (t); drawer->setTransform (AffineTransform::scale (z));
}
void CowEditor::applySize()
{
    const int w = widthFor (proc.modOpen), h = H, want = proc.sizePercent; ++fitting; getConstrainer()->setFixedAspectRatio (0); setResizeLimits (w / 2, h / 2, w * 3 / 2, h * 3 / 2); getConstrainer()->setFixedAspectRatio ((double) w / h);
    setSize (roundToInt (w * want / 100.0), roundToInt (h * want / 100.0)); --fitting; resized();
}
void CowEditor::toggleDrawer()
{
    if (mapping >= 0) setMapping (-1); proc.modOpen = ! proc.modOpen;
    if (proc.modOpen)   // offen ist das Geraet breit: wenn noetig auf den Bildschirm einpassen, beim Schliessen zurueck
    {
        closedSize = 0; int room = 0; if (auto* d = Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) room = d->userArea.getWidth() - 20;
        int fit = sizes[0]; for (int s : sizes) if (widthFor (true) * s / 100 <= room) fit = s; if (room > 300 && proc.sizePercent > fit) { closedSize = proc.sizePercent; proc.sizePercent = autoSize = fit; }
    }
    else if (closedSize > 0 && proc.sizePercent == autoSize) proc.sizePercent = closedSize;
    drawer->setVisible (proc.modOpen); applySize(); device->repaint();
}
void CowEditor::stepSize (int dir) { int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i; proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + dir)]; applySize(); say ("SIZE", String (proc.sizePercent) + "%"); }
void CowEditor::setLook (int l) { proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); drawer->repaint(); }
// Schwarzes Praegeschild oben links auf einer Platte, sagt wozu sie da ist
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
    tickPanel(); drawer->tick(); screen->tick(); if (! screen->selfPaced()) screen->repaint();
}
} // namespace cowui
