#include "CowUi.h"

namespace cowui
{
struct CowEditor::Knob : Component, TooltipClient, copycow::ArrowTarget
{
    Knob (CowEditor& e, int i) : ed (e), index (i) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (spec().mapName); }
    String getTooltip() override { return ed.mapping >= 0 ? String() : spec().tip; }
    const KnobSpec& spec() const { return ed.specs[(size_t) index]; }
    RangedAudioParameter& param() const { return *ed.proc.apvts.getParameter (spec().id()); }
    bool hitTest (int x, int y) override { return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec().r; }
    void paint (Graphics& g) override
    {
        const float r = spec().r, w = r < 16 ? 2.5f : jmax (3.6f, r * 0.12f), v = read(); const auto mid = getLocalBounds().toFloat().getCentre(); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); };
        if (modulated)   // Leuchtbogen: Reglerstellung bis momentaner Wert
        {
            const float b = jlimit (0.0f, 1.0f, v + shown), R = r * 0.98f; Path arc; arc.addCentredArc (mid.x, mid.y, R, R, 0, rad (jmin (v, b)), rad (jmax (v, b)), true); g.setColour (teal.withAlpha (0.9f)); g.strokePath (arc, PathStrokeType (3.2f, PathStrokeType::curved, PathStrokeType::rounded));
            const auto tip = mid.getPointOnCircumference (R, rad (b)); g.setColour (mint.withAlpha (0.3f)); g.fillEllipse (tip.x - 6, tip.y - 6, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (tip.x - 3.2f, tip.y - 3.2f, 6.4f, 6.4f);
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f); p.applyTransform (AffineTransform::rotation (rad (v)).translated (mid)); if (arrowOn) { copycow::ArrowKeys::glowRing (g, mid, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (spec().tint ? spec().tint() : cream); g.fillPath (p); }
    }
    float read() const { return spec().get ? spec().get() : param().getValue(); }
    void hold (bool on) { ed.turning = on ? index : -1; name(); if (spec().get) { if (spec().hold) spec().hold (on); } else if (on) param().beginChangeGesture(); else param().endChangeGesture(); }
    void name() { const auto& s = spec(); ed.redraw (Rectangle<float> (110, 30).withCentre ({ s.x + s.labelX, s.labelY }).toNearestInt()); }   // beim Drehen steht der Wert dort, wo sonst der Name steht
    int steps() const { return spec().get ? spec().steps : param().getNumSteps() < 40 ? param().getNumSteps() : 0; }
    void mouseDown (const MouseEvent&) override { ed.proc.mark (true); held = true; start = read(); moved = false; hold (true); tell(); }
    void mouseDrag (const MouseEvent& e) override { if (! held || (! moved && std::abs (e.getDistanceFromDragStartY()) < 2)) return; moved = true; set (start + (float) -e.getDistanceFromDragStartY() / (e.mods.isShiftDown() && ! spec().get ? 900.0f : 180.0f)); }   // an den Reglern der Drums heisst SHIFT: alle fuenf
    void mouseUp (const MouseEvent&) override { if (held && ! moved && spec().tap) { spec().tap(); tell(); } if (held) hold (false); held = false; ed.proc.settle(); }
    void mouseDoubleClick (const MouseEvent&) override { if (spec().tap) return; if (spec().reset) { ed.proc.mark (false); spec().reset(); tell(); repaint(); return; } hold (true); set (param().getDefaultValue()); hold (false); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const float v = read(), n = steps() > 1 ? 1.0f / (float) (steps() - 1) : 0; if (n > 0) { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < 0.02f || now - wheelAt < 150) return; wheelAt = now; } ed.proc.nudge (this); hold (true); set (n > 0 ? v + (d.deltaY > 0 ? n : -n) : v + d.deltaY * 0.25f); hold (false); }
    void set (float v) { v = jlimit (0.0f, 1.0f, v); if (spec().get) spec().put (v); else param().setValueNotifyingHost (v); ed.proc.dirty = true; tell(); name(); repaint(); }
    void arrow (int d, bool fine) override { ed.proc.nudge (this); if (spec().step) { spec().step (d, fine); ed.proc.dirty = true; tell(); name(); repaint(); } else set (copycow::ArrowKeys::next (param(), d, fine)); }
    RangedAudioParameter* arrowParameter() override { return spec().get ? nullptr : &param(); }
    void tell() { ed.say (spec().who ? spec().who() : spec().mapName, ed.knobText (index)); }
    CowEditor& ed; int index; bool held = false, moved = false; float start = 0, last = -1, shown = 0; bool modulated = false; uint32 wheelAt = 0;
};

struct CowEditor::Device : Component
{
    explicit Device (CowEditor& e) : ed (e)
    {
        setOpaque (true); for (int i = 0; i < 2; ++i) title[i] = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); if (title[1]) title[1]->replaceColour (Colours::white, ink); minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        up = picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize); down = picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); const int look = ed.proc.look; const Colour name = ink; const float fy = (float) (ed.H - foot);
        g.drawImage (look == 3 ? ed.pics.fur : look == 2 ? ed.pics.wood : ed.pics.metal, getLocalBounds().toFloat());
        if (auto& t = title[1]) t->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f, AffineTransform::translation (0, (float) ed.H - 885)); handText (g, ed.motto, 40, 84, 27, 0, name); if (logo) logo->drawWithin (g, { (float) W - 242, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, fy, 22, 2, name, 0.5f); handText (g, "LOOKS", W / 2 - 17.0f, fy, 22, 2, name, 0.5f); handText (g, "MOD", W - 92.0f, fy, 22, 2, name, 0.5f);
        {   // Hebel liegt quer: links zu, rechts auf, wie die Schublade. Beide Bilder im Uhrzeigersinn gedreht, damit das Licht von oben bleibt
            const auto& i = ed.proc.modOpen ? up : down; const float k = 56.0f / (float) i.getWidth(); g.setOpacity (1.0f); g.drawImageTransformed (i, AffineTransform::translation (-0.5f * (float) i.getWidth(), -0.5f * (float) i.getHeight()).scaled (k).rotated (MathConstants<float>::halfPi).translated (W - 60.0f, fy)); }
        ed.paintPanel (g); for (auto& s : ed.specs) handText (g, ed.turning >= 0 && &s == &ed.specs[(size_t) ed.turning] ? ed.knobText (ed.turning) : s.label(), s.x + s.labelX, s.labelY, s.font, 1, ink, s.font < 20 ? 0.45f : 0.6f);
    }
    CowEditor& ed; std::unique_ptr<Drawable> title[2], minis, logo; Image up, down; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
};

//==============================================================================
// MILK-SHAKE, die Schublade rechts, 424 x 903. Je Modulator eine Zeile: links im Display, rechts daneben seine Platte
struct CowEditor::Drawer : Component
{
    enum What { Shape, Rate, Depth, Target, Sync };
    static constexpr int len = 96;   // Punkte der Kurve, gut drei Sekunden
    static constexpr float top = 111, pitch = 88; static float rowY (int s) { return top + pitch * (float) s; }   // Zeilen, y in der Schublade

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
            const int s = drawer.proc.modSettings().slot[slot].shape; return s == milkshake::Dice ? "Does nothing here: DICE rolls on every note." : s == milkshake::Follow || s == milkshake::Hit ? "How fast it falls back." : "Speed. In SYNC it locks to note values, in FREE it runs on its own.";
        }
        void mouseDown (const MouseEvent& e) override { held = ! drawer.canMap (slot); if (! held) { drawer.ed.assign (drawer.own() + slot + (what == Rate ? 0 : 8), e.mods.isShiftDown()); return; } drawer.proc.mark (true); start = param.getValue(); param.beginChangeGesture(); drawer.tell (slot, what); }
        void mouseDrag (const MouseEvent& e) override { if (held) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); }
        void mouseUp (const MouseEvent&) override { if (held) { param.endChangeGesture(); drawer.proc.settle(); } held = false; }
        void mouseDoubleClick (const MouseEvent&) override { if (held) set (param.getDefaultValue()); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { drawer.proc.nudge (this); param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.25f); param.endChangeGesture(); }
        void set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == Depth) v = std::round (v * 200.0f) / 200.0f; param.setValueNotifyingHost (v); drawer.proc.dirty = true; repaint(); drawer.tell (slot, what); }
        // Noten rasten einzeln, DEPTH geht in halben Schritten von -100 bis 100
        void arrow (int d, bool fine) override { const bool notes = what == Rate && drawer.proc.modSettings().slot[slot].sync; drawer.proc.nudge (this); set (copycow::ArrowKeys::next (param, d, fine && what == Rate && ! notes, notes ? 1.0f / 29 : what == Depth && fine ? 0.005f : 0.01f)); }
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
        void arrow (int d, bool) override { drawer.proc.nudge (this); set (value() + d); }
        RangedAudioParameter* arrowParameter() override { return &param; }
        void mouseDown (const MouseEvent& e) override { drawer.proc.mark (true); param.beginChangeGesture(); if (e.position.y > 56) set ((value() + 1) % 4); else slide (e.position.y); }
        void mouseDrag (const MouseEvent& e) override { if (e.getDistanceFromDragStart() > 3) slide (e.position.y); }
        void mouseUp (const MouseEvent&) override { param.endChangeGesture(); drawer.proc.settle(); }
        Drawer& drawer; RangedAudioParameter& param; int shown = -1;
    };
    bool canMap (int) const { return ed.mapping >= 0; }   // jeder darf an jeden, auch an sich selbst

    //==========================================================================
    // Display, 230 x 736: Kopfzeile 28, dann acht Zeilen auf der Hoehe ihrer Platten
    struct Panel : Component, TooltipClient
    {
        explicit Panel (Drawer& d) : drawer (d), gr ((PH - head - 5) / (float) d.total()) { setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float PW = 230, PH = 736, head = 28, gg = 74, gc = (PW - gg - 3) / 8, ph = 36;   // gg, gc, gr: Tabelle. ph: Zeile in der Auswahl
        enum List { Shapes, Targets, Times }; int count() const { return pick % 3 == Targets ? drawer.total() : pick % 3 == Times ? milkshake::kNumNotes : (int) milkshake::kNumShapes; }
        static constexpr float cx0 = 28, cx1 = 160, cy = 34, amp = 26, low = 64;   // Kurve und Unterkante des oberen Teils einer Zeile
        int pickAt (Point<float> p) const { return p.y < 34 ? -1 : (int) ((p.y - 34) / ph) * 2 + (p.x > PW * 0.5f ? 1 : 0); }

        String getTooltip() override
        {
            const auto p = getMouseXYRelative().toFloat(); const auto m = drawer.proc.modSettings(); static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.", "Wanders smoothly to random values.", "Follows the accents: loud notes push it up.", "Jumps up on every note and falls back.", "Rolls a new value on every note." };
            if (pick >= 0) { const int i = pickAt (p); if (i < 0) return p.x > PW - 70 ? "Back without changing anything." : ""; if (pick % 3 == Times) return i < milkshake::kNumNotes ? "Runs at this speed, in time with the song. T means triplet." : ""; if (pick % 3 == Targets) return i < drawer.own() ? String ("Move this one.") : i < drawer.own() + 8 ? "Changes the speed of modulator " + String (i - drawer.own() + 1) + "." : i < drawer.total() ? "Changes the depth of modulator " + String (i - drawer.own() - 7) + "." : String(); return i < (int) milkshake::kNumShapes ? shapes[i] : ""; }
            if (grid) return p.y < head ? (p.x < gg ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.") : p.x < gg ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click clears it.";
            if (p.y < head) return p.x > PW - 60 ? "Shows every modulator and every target in one table." : ""; const int s = (int) ((p.y - head) / pitch); if (s > 7) return {}; const float y = p.y - head - (float) s * pitch;
            if (y < low) { if (p.x < cx1 + 6) return String (shapes[m.slot[s].shape]) + " The bright curve is what it does, the dim one its full shape. Click for more shapes."; if (y < 24) return "How far it moves the target. Click for the table with all targets."; if (m.slot[s].shape == milkshake::Dice) return "Rolls on every note, so it has no speed."; return y < 43 ? "SYNC follows the song, FREE does not. Click to switch." : "Its speed. Click for the list of all note values."; }
            if (active (m.slot[s]) && clearAt (s).contains (p)) return "Clears only this modulator. The others stay.";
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
                const int depth = roundToInt (q.depth * 100) * q.range; text (g, (depth > 0 ? "+" : "") + String (depth) + "%", PW - 9, y + 20, roseLight.withAlpha (al), 19, 2);
                char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); const bool dice = q.shape == milkshake::Dice; if (! dice) text (g, q.sync ? "SYNC" : "FREE", PW - 9, y + 39, roseLight.withAlpha (al), 17, 2); text (g, b, PW - 9, y + (dice ? 48 : 58), mint.withAlpha (al), 19, 2);
                // eine Zeile: ON, MAP, Ziel, Form
                const Rectangle<float> bOn (7, y + 67, 25, 18), bMap (35, y + 67, 29, 18); const bool mapping = drawer.ed.mapping == s; const float by = y + 81;
                g.setColour (isOn ? purple : Colour (0xff3b2f78)); if (isOn) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, isOn ? "ON" : "OFF", bOn.getCentreX(), by, isOn ? Colours::white : pale, 18, 1);
                if (mapping) { g.setColour (Colours::white.withAlpha (Time::getMillisecondCounter() / 300 % 2 ? 1.0f : 0.75f)); g.fillRect (bMap); } else { g.setColour (violet); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), by, mapping ? dark : mint, 18, 1);
                if (active (q)) { const auto c = clearAt (s); const bool over = c.contains (getMouseXYRelative().toFloat()); g.setColour (over ? Colours::white : rose); g.drawRect (c, 1.0f); const float x = c.getCentreX(), m2 = c.getCentreY(); g.drawLine (x - 4, m2 - 4, x + 4, m2 + 4, 2); g.drawLine (x - 4, m2 + 4, x + 4, m2 - 4, 2); }
                const float room = PW - 9 - widthOf (pixel (18), milkshake::kShapeNames[q.shape]) - 6 - 88, need = widthOf (pixel (18), drawer.proc.targets[q.target]); text (g, drawer.proc.targets[q.target], 88, by, (isOn ? yellow : mint).withAlpha (al), need > room ? 18 * room / need : 18); text (g, milkshake::kShapeNames[q.shape], PW - 9, by, mint.withAlpha (al), 18, 2);
            }
        }
        // Tabelle: Spalten sind die Modulatoren, Zeilen die Ziele. Balken steigen oder fallen wie beim Ziehen
        void paintGrid (Graphics& g, const milkshake::Settings& m)
        {
            g.setColour (plum.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, PW - 6, head - 4); g.setColour (purple); g.fillRect (5.0f, 5.0f, gg - 10, head - 8); text (g, "BACK", gg * 0.5f, 20, mint, 18, 1);
            for (int s = 0; s < 8; ++s) text (g, String (s + 1), gg + ((float) s + 0.5f) * gc, 20, drawer.proc.modOn (s) ? yellow : roseLight, 19, 1);
            for (int t = 0; t < drawer.total(); ++t)
            {
                const float y = head + (float) t * gr, mid = y + gr * 0.5f, hh = gr * 0.5f - 1.5f; text (g, drawer.proc.targets[t], 7, mid + 4.5f, t < drawer.own() ? mint : roseLight, 14);
                for (int s = 0; s < 8; ++s)
                {
                    const auto& q = m.slot[s]; const bool isOn = drawer.proc.modOn (s); const float a = milkshake::amount (q, t), x = gg + (float) s * gc + 1, w = gc - 2;
                    g.setColour (plum.withAlpha (0.35f)); g.fillRect (x, y + 1.5f, w, 2 * hh); if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff6a5bb0)); g.fillRect (x + w * 0.5f - 1.5f, mid - 1, 3.0f, 2.0f); continue; }
                    g.setColour ((a > 0 ? pink : Colour (0xff3a6cff)).withAlpha (isOn ? 0.75f : 0.25f)); g.fillRect (x, a > 0 ? mid - a * hh : mid, w, std::abs (a) * hh);
                    text (g, String (std::abs (roundToInt (a * 100) * q.range)), x + w * 0.5f + 0.5f, mid + 4.5f, t == q.target ? Colour (0xfffff08c) : Colours::white, 14, 1);
                }
            }
        }
        static Rectangle<float> clearAt (int s) { return { 67, head + (float) s * pitch + 67, 17, 18 }; }   // X neben MAP: nur diesen Modulator leeren
        static bool active (const milkshake::Slot& q) { for (int t = 0; t < milkshake::kMaxTargets; ++t) if (std::abs (milkshake::amount (q, t)) > 0.004f) return true; return false; }

        void mouseDown (const MouseEvent& e) override
        {
            auto& proc = drawer.proc; const auto m = proc.modSettings(); const float x = e.position.x, y = e.position.y; drag = nullptr; proc.mark (true); proc.dirty = true;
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
        void mouseUp (const MouseEvent&) override { if (drag) { if (! moved && std::abs (drag->getValue() - 0.5f) < 0.002f) drag->setValueNotifyingHost (0.7f); drag->endChangeGesture(); drag = nullptr; repaint(); } drawer.proc.settle(); }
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
        title = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); titleBlack = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); if (titleBlack) titleBlack->replaceColour (Colours::white, ink); numbers = picture (BinaryData::prozent_png, BinaryData::prozent_pngSize);
        for (int s = 0; s < 8; ++s) { auto* x = ranges.add (new Range (*this, s)); addAndMakeVisible (x); x->setBounds (376, roundToInt (rowY (s)) + 4, 34, 76); }
        addAndMakeVisible (panel); panel.setBounds (24, 83, (int) Panel::PW, (int) Panel::PH);
        for (int s = 0; s < 8; ++s) for (int w : { (int) Rate, (int) Depth })
        {
            auto* k = minis.add (new Mini (*this, s, w)); addAndMakeVisible (k); const float cx = w == Rate ? 295.0f : 349.0f, cy = rowY (s) + (w == Rate ? 47.0f : 37.0f);
            k->setBounds (Rectangle<float> (cx - k->radius, cy - k->radius, 2 * k->radius, 2 * k->radius).toNearestInt());
        }
        for (int b = 0; b < 2; ++b) { auto* p = presses.add (new Press (b ? "Clear" : "Random", [this, b] { proc.mark (false); if (b) proc.clearMods(); else proc.randomiseMods(); flash[b] = 6; repaint(); })); addAndMakeVisible (p); p->setBounds ((b ? 356 : 158) - 22, 844, 44, 44); p->setTooltip (b ? "Clears all eight. The X next to MAP clears only that one." : "Rolls new modulations."); }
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
        const Colour name = ink; if (auto& t = titleBlack) t->drawWithin (g, { 26, 14, 240, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), 1.0f);
        handText (g, "SHAKES THE WHOLE COW", 26, 47, 17, 0, name, 0.4f); handText (g, "RANDOM", 130, 866, 18, 2, name, 0.5f); handText (g, "CLEAR", 328, 866, 18, 2, name, 0.5f);
        for (int b = 0; b < 2; ++b) light (g, b ? 356.0f : 158.0f, 866, 17, flash[b] > 0 ? 1.0f : 0.0f, 10);
        for (int s = 0; s < 8; ++s)
        {
            const float y = rowY (s); light (g, 290, y + 19, 7, led[s], 6);
            handText (g, String (s + 1), 306, y + 19, 19, 1, Colours::white, 0.6f); handText (g, "RATE", 295, y + 71, 13.6f, 1, Colours::white, 0.6f); handText (g, "DEPTH", 349, y + 71, 13.6f, 1, Colours::white, 0.6f);
            g.setColour (ink.withAlpha (0.28f)); g.fillRect (318.5f, y + 14, 1.0f, 62.0f); g.setColour (Colours::white.withAlpha (0.3f)); g.fillRect (319.5f, y + 14, 1.0f, 62.0f);   // feine Linie: RATE hier, DEPTH mit seinem Schieber dort
        }
    }
    void tick()   // 30-mal pro Sekunde
    {
        const auto m = proc.modSettings(); tracePos = (tracePos + 1) % len;
        for (int s = 0; s < 8; ++s)
        {
            const float o = proc.engineMod.out[s].load(); const bool on = proc.modOn (s), act = Panel::active (m.slot[s]) && on;
            const int now = (tracePos + len - 1) % len; wave[s][now] = proc.engineMod.wave[s].load(); trace[s][now] = on ? jlimit (-1.0f, 1.0f, (m.slot[s].depth < 0 ? -o : o) * (float) m.slot[s].range) : 0.0f;
            const float v = act ? jmin (1.0f, std::abs (o) * 1.6f) : 0.0f; if (std::abs (v - led[s]) > 0.02f) { led[s] = v; if (isVisible()) repaint (276, roundToInt (rowY (s)) + 5, 28, 28); }
        }
        if (! isVisible()) return;
        for (auto& f : flash) if (f > 0 && --f == 0) repaint (0, 838, MW, 65);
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
    static Rectangle<float> ring (const KnobSpec& s, float more) { const float w = (s.hw > 0 ? s.hw : s.r) + more, r = s.r + more; return { s.x - w, s.y - r, 2 * w, 2 * r }; }
    static float pad (const KnobSpec& s) { return s.r < 16 ? 2.4f : 5.0f; }   // die kleinen stehen eng
    static float corner (const KnobSpec& s, const Rectangle<float>& b) { return s.hw > 0 ? 9.0f : b.getHeight() * 0.5f; }
    int find (Point<float> q) const { for (int i = 0; i < (int) ed.specs.size(); ++i) { auto& s = ed.specs[(size_t) i]; if (s.target >= 0 && (s.hw > 0 ? ring (s, 3).contains (q) : q.getDistanceFrom ({ s.x, s.y }) <= s.r + jmin (9.0f, s.r * 0.2f))) return i; } return -1; }
    void paint (Graphics& g) override
    {
        if (ed.mapping < 0) return; const auto screenArea = ed.screen->getBounds().toFloat();
        Path shade; shade.setUsingNonZeroWinding (false); shade.addRectangle (getLocalBounds().toFloat()); shade.addRectangle (screenArea); for (auto& s : ed.specs) if (s.target >= 0) shade.addRoundedRectangle (ring (s, pad (s)), corner (s, ring (s, pad (s))));
        g.setColour (Colours::black.withAlpha (0.5f)); g.fillPath (shade); const auto m = ed.proc.modSettings();
        for (int i = 0; i < (int) ed.specs.size(); ++i)
        {
            auto& s = ed.specs[(size_t) i]; if (s.target >= 0) mark (g, ring (s, pad (s)), corner (s, ring (s, pad (s))), has (m, s.target), i == over, 1);
        }
        // Ziele im Display: Milch und SWING
        for (int t = 0; t < ed.proc.numOwn; ++t) for (auto& r : ed.screenAreas (t)) mark (g, r + screenArea.getPosition(), 5, has (m, t), t == milk, .5f);
        const auto line = screenArea.reduced (3).removeFromBottom (27); g.setColour (plum); g.fillRect (line); const float y = line.getBottom() - 8; const String n = "MOD " + String (ed.mapping + 1); text (g, n, line.getX() + 10, y, Colours::white, 20);
        String moves; int count = 0; for (int t = 0; t < ed.proc.targets.size(); ++t) if (has (m, t) && ++count <= 3) moves << (moves.isEmpty() ? "MOVES " : ", ") << ed.proc.targets[t]; if (count > 3) moves << " +" << (count - 3);
        const int aim = over >= 0 ? ed.specs[(size_t) over].target : milk; const bool taken = aim >= 0 && has (m, aim); text (g, aim >= 0 ? ed.proc.targets[aim] + (taken ? ", CLICK TO LET GO" : "") : count ? moves : String ("CLICK A KNOB OR THE MILK"), line.getX() + 20 + widthOf (pixel (20), n), y, taken || (aim < 0 && count) ? Colours::white : mint, 20);
        float right = line.getRight() - 10; if (count) { const auto c = clearArea(); g.setColour (overClear ? Colours::white : rose); g.fillRoundedRectangle (c, 4); text (g, "CLEAR", c.getCentreX(), y, dark, 19, 1); right = c.getX() - 14; } text (g, "SHIFT ADDS   ESC CANCELS", right, y, rose, 20, 2);
    }
    bool has (const milkshake::Settings& m, int t) const { return std::abs (milkshake::amount (m.slot[ed.mapping], t)) > 0.004f; }
    // Weiss und dick: bewegt dieser Modulator schon. Tuerkis und duenn: koennte er
    static void mark (Graphics& g, Rectangle<float> b, float k, bool mine, bool hot, float z)
    {
        const Colour c = mine ? Colours::white : teal; if (mine || hot) { g.setColour (c.withAlpha (mine ? 0.3f : 0.2f)); g.fillRoundedRectangle (b, k); }
        g.setColour (c.withAlpha (mine ? 0.5f : 0.2f)); g.drawRoundedRectangle (b, k, (mine ? 11.0f : 6.0f) * z); g.setColour (c.withAlpha (mine || hot ? 1.0f : 0.75f)); g.drawRoundedRectangle (b, k, (mine ? 4.5f : hot ? 4.0f : 2.0f) * jmax (z, .6f));
    }
    Rectangle<float> clearArea() const { return ed.screen->getBounds().toFloat().reduced (3).removeFromBottom (27).removeFromRight (72).reduced (6, 4); }
    bool onClear (Point<float> p) const { return ed.mapping >= 0 && clearArea().expanded (4).contains (p) && Drawer::Panel::active (ed.proc.modSettings().slot[ed.mapping]); }
    int inScreen (Point<float> q) const { const auto b = ed.screen->getBounds().toFloat(); return b.contains (q) ? ed.screenTarget (q - b.getPosition()) : -1; }
    void mouseMove (const MouseEvent& e) override { const bool c = onClear (e.position); const int t = c ? -1 : find (e.position), s = c ? -1 : inScreen (e.position); if (t != over || s != milk || c != overClear) { over = t; milk = s; overClear = c; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = milk = -1; overClear = false; repaint(); }
    void mouseDown (const MouseEvent& e) override { if (onClear (e.position)) { overClear = false; ed.clearSlot (ed.mapping); return; } const int t = find (e.position), s = inScreen (e.position); if (t < 0 && s >= 0) ed.assign (s, e.mods.isShiftDown()); else if (t < 0) ed.setMapping (-1); else ed.assign (ed.specs[(size_t) t].target, e.mods.isShiftDown()); }
    CowEditor& ed; int over = -1, milk = -1; bool overClear = false;
};

//==============================================================================
CowEditor::CowEditor (CowProcessor& p, int height, String n, String m, Pictures a, Pictures b, String pn) : AudioProcessorEditor (p), proc (p), H (height), title (n), motto (m), prefsName (pn), pics (a), drawerPics (b)
{
    if (proc.look == 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.look = jlimit (1, 3, ap.getUserSettings()->getIntValue ("look", 1)); }
    if (proc.cows < 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.cows = ap.getUserSettings()->getBoolValue ("cows", true) ? 1 : 0; }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (true, true); tooltips.setLookAndFeel (&tipLook); arrows.attach (*this);
}
CowEditor::~CowEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void CowEditor::attachLamp (copycow::UpdateLamp& u, const String& folder) { u.attach (*device, *badge, screen->getBounds().reduced (3), pixelFace(), folder, title, JucePlugin_VersionString); }
void CowEditor::setScreen (std::unique_ptr<Screen> s, int y) { screen = std::move (s); device->addAndMakeVisible (*screen); screen->setBounds (40, y, roundToInt (screen->w), screen->h);
    userUi = std::make_unique<copycow::UserPresetsUi> (proc.user, pixelFace()); auto& u = *userUi; device->addAndMakeVisible (u); u.setBounds (screen->getBounds()); u.list = { 12, 44, screen->w - 24, (float) screen->h - 52 }; dropTo = &u; u.barRight = screen->w - 84;
    u.isDirty = [this] { return proc.dirty; }; u.openUser = [this] { screen->browser = true; screen->bank = -1; screen->browsing(); }; u.changed = [this] { presetChanged(); redraw(); if (screen->browser && ! userUi->formOpen()) screen->focus(); };
    screen->browsing = [this] { userUi->show (screen->browser, screen->bank < 0); }; screen->userCols = u.columns;
    screen->turnUser = [this] { userUi->show (true, false); userUi->show (true, true); };   // beim Betreten der Gruppe schlaegt der Baustein die Seite mit dem gewaehlten Preset auf
    screen->focus = [this] { listKeys = true; if (isShowing() && ! userUi->formOpen() && ! hasKeyboardFocus (false)) grabKeyboardFocus(); };
}
void CowEditor::place (Component& c, Rectangle<int> r) { device->addAndMakeVisible (c); c.setBounds (r); }
void CowEditor::addKnob (KnobSpec s) { specs.push_back (std::move (s)); }
Press* CowEditor::addPress (Rectangle<int> r, const String& n, std::function<void()> f, const String& tip, std::function<void()> up) { auto* b = device->presses.add (new Press (n, std::move (f), std::move (up))); b->setTooltip (tip); b->setBounds (r); device->addAndMakeVisible (b); return b; }
void CowEditor::redraw() { device->repaint(); }
void CowEditor::redraw (Rectangle<int> r) { device->repaint (r); }
void CowEditor::finish()
{
    for (int i = 0; i < (int) specs.size(); ++i) { auto& s = specs[(size_t) i]; if (s.hw > 0) continue; auto* k = device->knobs.add (new Knob (*this, i)); device->addAndMakeVisible (k); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
    const int fy = H - foot; addPress ({ 30, fy - 17, 60, 34 }, "90 %", [this] { proc.sizePercent = 90; applySize(); say ("SIZE", "90%"); }, "Back to the normal size, 90%."); addPress ({ 92, fy - 17, 32, 34 }, "Smaller", [this] { stepSize (-1); }, "Makes the window smaller."); addPress ({ 124, fy - 17, 32, 34 }, "Bigger", [this] { stepSize (1); }, "Makes the window bigger.");
    addPress ({ W - 270, 26, 230, 66 }, title + " " + JucePlugin_VersionString, {}, title + " " + JucePlugin_VersionString); badge = device->presses.getLast(); badge->setMouseCursor (MouseCursor::NormalCursor); addPress ({ W - 92, fy - 26, 64, 52 }, "MILK-SHAKE", [this] { toggleDrawer(); }, "Opens MILK-SHAKE on the right: eight modulators that move the knobs for you.");
    const char* looks[] = { "Metal", "Wood", "Cowhide" }; for (int i = 0; i < 3; ++i) addPress ({ W / 2 - 13 + 32 * i, fy - 17, 32, 34 }, looks[i], [this, i] { setLook (i + 1); }, String (looks[i]) + " housing. Changes only the look.");
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (DW + gap, 0, MW, MH); drawer->setVisible (proc.modOpen);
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
    mapping = slot; mapLayer->over = mapLayer->milk = -1; mapLayer->setVisible (slot >= 0); if (slot >= 0) { screen->browser = false; mapLayer->toFront (false); setWantsKeyboardFocus (true); grabKeyboardFocus(); } mapLayer->repaint(); drawer->repaint();
}
void CowEditor::clearSlot (int s) { proc.mark (false); proc.clearMod (s); proc.dirty = true; say ("MOD " + String (s + 1), "CLEARED"); mapLayer->repaint(); drawer->repaint(); }
void CowEditor::assign (int target, bool add)
{
    const int s = mapping; if (s < 0) return; const auto q = proc.modSettings().slot[s]; const String id = "mod" + String (s + 1); proc.mark (false);
    if (std::abs (milkshake::amount (q, target)) > 0.004f) { if (target == q.target) proc.setParam (id + "Depth", 0); proc.setParam (proc.cellId (s, target), 0); proc.dirty = true; say (proc.targets[target], "LET GO"); mapLayer->repaint(); drawer->repaint(); return; }   // noch einmal geklickt: wieder loslassen
    if (add && Drawer::Panel::active (q)) { if (target != q.target) proc.setParam (proc.cellId (s, target), 0.4f); }
    else { proc.setParam (proc.cellId (s, target), 0); proc.setParam (id + "Target", (float) target); if (std::abs (q.depth) < 0.004f) proc.setParam (id + "Depth", 0.4f); }
    proc.setParam (id + "On", 1); proc.dirty = true; say ("MOD " + String (s + 1), proc.targets[target]); if (add) { mapLayer->repaint(); drawer->repaint(); } else setMapping (-1);
}
// Ziehen am Fenster stellt SIZE stufenlos, das Seitenverhaeltnis bleibt
static int widthFor (bool open) { return DW + (open ? gap + MW : 0); }
void CowEditor::resized()
{
    if (fitting || ! drawer) return; const float z = (float) getWidth() / (float) widthFor (proc.modOpen); if (getWidth() > 0) proc.sizePercent = jlimit (50, 150, roundToInt (z * 100));
    const auto t = AffineTransform::scale (z * shrink); device->setTransform (t); if (mapLayer) mapLayer->setTransform (t); drawer->setTransform (AffineTransform::scale (z));
}
void CowEditor::applySize()
{
    const int w = widthFor (proc.modOpen), h = roundToInt ((float) H * shrink), want = proc.sizePercent; ++fitting; getConstrainer()->setFixedAspectRatio (0); setResizeLimits (w / 2, h / 2, w * 3 / 2, h * 3 / 2); getConstrainer()->setFixedAspectRatio ((double) w / h);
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
void CowEditor::setCows (bool on) { proc.cows = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on); a.saveIfNeeded(); }
void CowEditor::setLook (int l) { proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); drawer->repaint(); }
void CowEditor::timerCallback()
{
    if (listKeys && ! screen->browser) { listKeys = false; if (arrows.selected() == nullptr && mapping < 0 && hasKeyboardFocus (false)) { giveAwayKeyboardFocus(); unfocusAllComponents(); } }   // Liste zu: Tasten wieder an die DAW
    if (flash > 0) --flash; const int now = lights() * 2 + (flash > 0 ? 1 : 0); if (now != state) { state = now; device->repaint(); }
    const auto m = proc.modSettings();
    for (auto* k : device->knobs)
    {
        const int t = k->spec().target; bool on = false; if (t >= 0) for (int q = 0; q < 8; ++q) if (proc.modOn (q) && std::abs (milkshake::amount (m.slot[q], t)) > 0.004f) on = true;
        const float v = k->read(), o = t >= 0 ? proc.liveOffset (t) : 0; if (! approximatelyEqual (k->last, v) || on != k->modulated || (on && std::abs (o - k->shown) > 0.002f)) { k->last = v; k->modulated = on; k->shown = o; k->repaint(); }
    }
    tickPanel(); drawer->tick(); screen->tick(); if (isShowing()) screen->repaint();
}
} // namespace cowui

namespace cowui
{
// Preset-Liste offen: Pfeile blaettern, Enter und Esc schliessen. Ist sie zu, gehoeren alle Tasten der DAW
bool CowEditor::keyPressed (const KeyPress& k)
{
    if (mapping >= 0 && k == KeyPress::escapeKey) { setMapping (-1); return true; }
    if (screen == nullptr || ! screen->browser || userUi->formOpen() || arrows.selected() != nullptr) return false;   // ein gewaehlter Regler geht vor
    const auto m = k.getModifiers(); if (m.isCommandDown() || m.isCtrlDown() || m.isAltDown()) return false; auto is = [&k] (int code) { return k.isKeyCode (code); };
    const int dx = is (KeyPress::rightKey) ? 1 : is (KeyPress::leftKey) ? -1 : 0, dy = is (KeyPress::downKey) ? 1 : is (KeyPress::upKey) ? -1 : 0; const bool shut = is (KeyPress::escapeKey) || is (KeyPress::returnKey);
    if (dx == 0 && dy == 0 && ! shut) return false; if (userUi->asking()) { if (is (KeyPress::escapeKey)) userUi->press (copycow::UserPresetsUi::keep); return true; }   // DELETE fragt gerade
    if (shut) { screen->browser = false; screen->browsing(); screen->repaint(); } else screen->go (dx, dy, m.isShiftDown()); return true;
}
}
