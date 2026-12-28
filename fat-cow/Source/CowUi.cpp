#include "CowUi.h"

namespace cowui
{
struct CowEditor::Knob : Component, TooltipClient
{
    Knob (CowEditor& e, int i) : ed (e), index (i) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (spec().mapName); }
    const KnobSpec& spec() const { return ed.specs[(size_t) index]; }
    String getTooltip() override { return ed.mapping >= 0 || ! spec().tip ? String() : spec().tip(); }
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
        setOpaque (true); title = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
        up = picture (BinaryData::hebel_auf_png, BinaryData::hebel_auf_pngSize); down = picture (BinaryData::hebel_ab_png, BinaryData::hebel_ab_pngSize);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); const int look = ed.proc.look; const float fy = (float) ed.H - 29;
        g.drawImage (look == 3 ? ed.pics.fur : look == 2 ? ed.pics.wood : ed.pics.metal, getLocalBounds().toFloat());
        if (title) title->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f); handText (g, ed.motto, 40, 84, 27, 0, black); if (logo) logo->drawWithin (g, { 718, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, fy, 22, 2, black, 0.5f); handText (g, "LOOKS", 463, fy, 22, 2, black, 0.5f); handText (g, "MOD", 868, fy, 22, 2, black, 0.5f);
        g.setOpacity (1.0f); g.drawImage (ed.proc.modOpen ? down : up, Rectangle<float> (872, fy - 33, 56, 66));
        ed.paintPanel (g); for (auto& s : ed.specs) handText (g, s.label(), s.x, s.labelY, s.font, 1, ink, s.font < 20 ? 0.45f : 0.6f);
    }
    CowEditor& ed; std::unique_ptr<Drawable> title, minis, logo; Image up, down; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
};

//==============================================================================
// MILK-SHAKE, die Schublade rechts, 424 x 885. Je Modulator eine Zeile: links im Display, rechts daneben seine Platte
struct CowEditor::Drawer : Component
{
    enum What { Shape, Rate, Depth, Target, Sync };
    static constexpr float top = 102, pitch = 88; static float rowY (int s) { return top + pitch * (float) s; }   // Zeilen, y in der Schublade

    static String id (int s, int what) { static const char* n[] = { "Shape", "Rate", "Depth", "Target", "Sync" }; return "mod" + String (s + 1) + n[what]; }
    String cell (int s, int t) const { return proc.cellId (s, t); }
    int own() const { return proc.numOwn; } int total() const { return proc.targets.size(); }

    //==========================================================================
    struct Mini : Component, TooltipClient
    {
        Mini (Drawer& d, int s, int w) : drawer (d), slot (s), what (w), radius (w == Rate ? 17.0f : 24.0f), param (*d.proc.apvts.getParameter (id (s, w))) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (id (s, w)); }
        void paint (Graphics& g) override
        {
            if (drawer.canMap (slot)) { const auto c = std::abs (milkshake::amount (drawer.proc.modSettings().slot[drawer.ed.mapping], drawer.own() + (what == Rate ? 0 : 1))) > 0.004f ? yellow : Colour (0xff2df5d0); g.setColour (c.withAlpha (0.2f)); g.fillEllipse (getLocalBounds().toFloat()); g.setColour (c); g.drawEllipse (getLocalBounds().toFloat().reduced (1.5f), 2.5f); }
            const float w = jmax (3.0f, radius * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * radius, w, 0.35f * radius, w * 0.5f);
            g.setColour (cream); g.fillPath (p, AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (getLocalBounds().toFloat().getCentre()));
        }
        String getTooltip() override
        {
            if (drawer.ed.mapping >= 0) return {}; if (what == Depth) return "How far the target moves. In the middle nothing moves, left of it goes the other way.";
            const int s = drawer.proc.modSettings().slot[slot].shape; return s == milkshake::Dice ? "Does nothing here: DICE rolls on every note." : s == milkshake::Follow || s == milkshake::Hit ? "How fast it falls back." : "Speed. In SYNC it locks to note values, in FREE it runs on its own.";
        }
        void mouseDown (const MouseEvent& e) override { held = ! drawer.canMap (slot); if (! held) { drawer.ed.assign (drawer.own() + (what == Rate ? 0 : 1), e.mods.isShiftDown()); return; } start = param.getValue(); param.beginChangeGesture(); drawer.tell (slot, what); }
        void mouseDrag (const MouseEvent& e) override { if (held) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); }
        void mouseUp (const MouseEvent&) override { if (held) param.endChangeGesture(); held = false; }
        void mouseDoubleClick (const MouseEvent&) override { if (held) set (param.getDefaultValue()); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.25f); param.endChangeGesture(); }
        void set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == Depth) v = std::round (v * 200.0f) / 200.0f; param.setValueNotifyingHost (v); drawer.proc.dirty = true; repaint(); drawer.tell (slot, what); }
        Drawer& drawer; int slot, what; float radius; RangedAudioParameter& param; float start = 0, last = -1; bool held = false;
    };
    bool canMap (int slot) const { return ed.mapping >= 0 && slot == (ed.mapping + 1) % 8; }

    //==========================================================================
    // Display, 230 x 736: Kopfzeile 28, dann acht Zeilen auf der Hoehe ihrer Platten
    struct Panel : Component, TooltipClient
    {
        explicit Panel (Drawer& d) : drawer (d), gr ((PH - head - 5) / (float) d.total()) { setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float PW = 230, PH = 736, head = 28, gg = 74, gc = (PW - gg - 3) / 8, ph = 38;   // gg, gc, gr: Tabelle. ph: Zeile in der Auswahl
        int pickAt (Point<float> p) const { return p.y < 34 ? -1 : (int) ((p.y - 34) / ph) * 2 + (p.x > PW * 0.5f ? 1 : 0); }

        String getTooltip() override
        {
            const auto p = getMouseXYRelative().toFloat(); const auto m = drawer.proc.modSettings(); static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.", "Jumps to a new random value every time.", "Wanders smoothly to random values.", "Follows the accents: loud notes push it up.", "Jumps up on every note and falls back.", "Rolls a new value on every note." };
            if (pick >= 0) { const int i = pickAt (p); if (i < 0) return p.x > PW - 70 ? "Back without changing anything." : ""; if (pick & 1) return i < drawer.own() ? "Move this one." : i == drawer.own() ? "Changes the speed of the next modulator." : i < drawer.total() ? "Changes the depth of the next modulator." : ""; return i < (int) milkshake::kNumShapes ? shapes[i] : ""; }
            if (grid) return p.y < head ? (p.x < gg ? "Back to the eight modulators." : "Each column is one modulator. Click to pick another shape.") : p.x < gg ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click clears it.";
            if (p.y < head) return p.x > PW - 60 ? "Shows every modulator and every target in one table." : ""; const int s = (int) ((p.y - head) / pitch); if (s > 7) return {}; const float y = p.y - head - (float) s * pitch;
            if (y < 26 || (y < 45 && p.x < PW * 0.5f)) return String (shapes[m.slot[s].shape]) + " Click for more shapes."; if (y < 45) return "SYNC follows the song, FREE does not. Click to switch."; if (y < 64) return "What it moves. Click to pick something else.";
            return p.x < 46 ? "This modulator on or off." : p.x < 92 ? "Click MAP, then click the knob or slider you want to move. Shift adds more, Esc cancels." : "Opens the table with all targets.";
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
            const bool target = pick & 1; const int s = pick / 2, n = target ? drawer.total() : (int) milkshake::kNumShapes, cur = target ? m.slot[s].target : m.slot[s].shape;
            text (g, "MOD " + String (s + 1) + (target ? " TARGET" : " SHAPE"), 10, 22, yellow, 20); text (g, "CLOSE", PW - 10, 22, mint, 20, 2);
            for (int i = 0; i < n; ++i)
            {
                const float w = PW * 0.5f, x = (float) (i % 2) * w, y = 36 + (float) (i / 2) * ph;
                if (i == cur) { g.setColour (pink.withAlpha (0.55f)); g.fillRect (x + 5, y, w - 9, ph - 6); }
                text (g, target ? drawer.proc.targets[i] : milkshake::kShapeNames[i], x + 11, y + 22, i == cur ? Colours::white : mint, 20);
            }
        }
        void paintNormal (Graphics& g, const milkshake::Settings& m)
        {
            text (g, "MODULATORS", 10, 21, yellow, 19); g.setColour (purple); g.fillRect (PW - 58, 5.0f, 52.0f, 21.0f); text (g, "GRID", PW - 32, 21, mint, 19, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float y = head + (float) s * pitch, tx = 11; const bool isOn = drawer.proc.modOn (s); const float al = isOn ? 1.0f : 0.42f;
                g.setColour (plum.withAlpha (isOn ? 0.42f : 0.2f)); g.fillRect (4.0f, y + 2, PW - 8, pitch - 4); g.setColour ((isOn ? violet : Colour (0xff3b2f78)).withAlpha (0.9f)); g.fillRect (4.0f, y + 2, PW - 8, 1.5f);
                text (g, String (s + 1), tx, y + 21, yellow.withAlpha (al), 22);
                Path p; float px = 0, py = 0; for (int k = 0; k < 64; ++k) { px = tx + 17 + (float) k * 1.9f; py = y + 14 - drawer.trace[s][(drawer.tracePos + k) & 63] * 8.5f; if (k) p.lineTo (px, py); else p.startNewSubPath (px, py); }
                g.setColour (mint.withAlpha (al)); g.strokePath (p, PathStrokeType (1.5f)); if (isOn) { g.setColour (yellow); g.fillEllipse (px - 2.5f, py - 2.5f, 5, 5); }
                const int depth = roundToInt (q.depth * 100); text (g, (depth > 0 ? "+" : "") + String (depth) + "%", PW - 10, y + 20, rose.withAlpha (al), 18, 2);
                text (g, milkshake::kShapeNames[q.shape], tx, y + 41, mint.withAlpha (al), 19);
                char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); text (g, b, PW - 10, y + 41, mint.withAlpha (al), 18, 2); if (q.shape != milkshake::Dice) text (g, q.sync ? "SYNC" : "FREE", PW - 15 - widthOf (pixel (18), b), y + 41, rose.withAlpha (al), 18, 2);
                text (g, drawer.proc.targets[q.target], tx, y + 60, (isOn ? yellow : mint).withAlpha (al), 19);
                int more = 0; for (int t = 0; t < drawer.total(); ++t) if (t != q.target && std::abs (milkshake::amount (q, t)) > 0.004f) ++more;
                const Rectangle<float> bOn (10, y + 65, 34, 19), bMap (50, y + 65, 40, 19); const bool mapping = drawer.ed.mapping == s; const float by = y + 80;
                g.setColour (isOn ? purple : Colour (0xff3b2f78)); if (isOn) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, isOn ? "ON" : "OFF", bOn.getCentreX(), by, isOn ? Colours::white : Colour (0xff9a8fd0), 18, 1);
                if (mapping) { g.setColour (Time::getMillisecondCounter() / 300 % 2 ? pink : purple); g.fillRect (bMap); } else { g.setColour (violet); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), by, mapping ? Colours::white : mint, 18, 1);
                if (more) text (g, "+" + String (more) + " MORE", PW - 10, by, rose, 18, 2);
            }
        }
        // Tabelle: Spalten sind die Modulatoren, Zeilen die Ziele. Balken steigen oder fallen wie beim Ziehen
        void paintGrid (Graphics& g, const milkshake::Settings& m)
        {
            g.setColour (plum.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, PW - 6, head - 4); g.setColour (purple); g.fillRect (5.0f, 5.0f, gg - 10, head - 8); text (g, "BACK", gg * 0.5f, 20, mint, 18, 1);
            for (int s = 0; s < 8; ++s) text (g, String (s + 1), gg + ((float) s + 0.5f) * gc, 20, drawer.proc.modOn (s) ? yellow : Colour (0xffb06f9c), 19, 1);
            for (int t = 0; t < drawer.total(); ++t)
            {
                const float y = head + (float) t * gr, mid = y + gr * 0.5f, hh = gr * 0.5f - 1.5f; text (g, drawer.proc.targets[t], 7, mid + 5, mint, 15);
                for (int s = 0; s < 8; ++s)
                {
                    const auto& q = m.slot[s]; const bool isOn = drawer.proc.modOn (s); const float a = milkshake::amount (q, t), x = gg + (float) s * gc + 1, w = gc - 2;
                    g.setColour (plum.withAlpha (0.35f)); g.fillRect (x, y + 1.5f, w, 2 * hh); if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff6a5bb0)); g.fillRect (x + w * 0.5f - 1.5f, mid - 1, 3.0f, 2.0f); continue; }
                    g.setColour ((a > 0 ? pink : Colour (0xff3a6cff)).withAlpha (isOn ? 0.75f : 0.25f)); g.fillRect (x, a > 0 ? mid - a * hh : mid, w, std::abs (a) * hh);
                    text (g, String (std::abs (roundToInt (a * 100))), x + w * 0.5f + 0.5f, mid + 4.5f, t == q.target ? Colour (0xfffff08c) : Colours::white, 14, 1);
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
                const int i = pickAt (e.position); if (i < 0) { if (x > PW - 70) pick = -1; repaint(); return; }
                if (i < (target ? drawer.total() : (int) milkshake::kNumShapes)) { if (target) proc.setParam (drawer.cell (s, i), 0); proc.setParam (id (s, target ? Target : Shape), (float) i); pick = -1; }
                repaint(); return;
            }
            if (grid)
            {
                if (x < gg) { if (y < head) grid = false; repaint(); return; }
                const int s = (int) ((x - gg) / gc), t = (int) ((y - head) / gr); if (s > 7) return;
                if (y < head) { pick = s * 2; repaint(); return; }
                if (t >= drawer.total()) return;
                int main = m.slot[s].target; if (! active (m.slot[s]) && t != main) { proc.setParam (id (s, Target), (float) t); main = t; }   // erstes Feld wird Hauptziel
                drag = proc.apvts.getParameter (t == main ? id (s, Depth) : drawer.cell (s, t)); drag->beginChangeGesture(); start = drag->getValue(); moved = false; return;
            }
            if (y < head) { if (x > PW - 62) grid = true; repaint(); return; }
            const int s = (int) ((y - head) / pitch); if (s > 7) return; const float ry = y - head - (float) s * pitch;
            if (ry < 26 || (ry < 45 && x < PW * 0.5f)) pick = s * 2;
            else if (ry < 45) { if (m.slot[s].shape != milkshake::Dice) proc.setParam (id (s, Sync), m.slot[s].sync ? 0.0f : 1.0f); }
            else if (ry < 64) pick = s * 2 + 1;
            else if (x < 46) { const bool idle = ! active (m.slot[s]); if (idle) proc.setParam (id (s, Depth), 0.4f); proc.setParam ("mod" + String (s + 1) + "On", proc.modOn (s) && ! idle ? 0.0f : 1.0f); }
            else if (x < 92) drawer.ed.setMapping (drawer.ed.mapping == s ? -1 : s); else grid = true;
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
        title = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); titleBlack = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); if (titleBlack) titleBlack->replaceColour (Colours::white, black);
        addAndMakeVisible (panel); panel.setBounds (24, 74, (int) Panel::PW, (int) Panel::PH);
        for (int s = 0; s < 8; ++s) for (int w : { (int) Rate, (int) Depth })
        {
            auto* k = minis.add (new Mini (*this, s, w)); addAndMakeVisible (k); const float cx = w == Rate ? 330.0f : 381.0f, cy = rowY (s) + (w == Rate ? 40.0f : 35.0f);
            k->setBounds (Rectangle<float> (cx - k->radius, cy - k->radius, 2 * k->radius, 2 * k->radius).toNearestInt());
        }
        for (int b = 0; b < 2; ++b) { auto* p = presses.add (new Press (b ? "Clear" : "Random", [this, b] { if (b) proc.clearMods(); else proc.randomiseMods(); flash[b] = 6; repaint(); })); addAndMakeVisible (p); p->setBounds ((b ? 356 : 158) - 22, 826, 44, 44); p->setTooltip (b ? "Switches all eight off and clears them." : "Rolls new modulations."); }
    }
    void tell (int s, int what)
    {
        const auto q = proc.modSettings().slot[s]; String t;
        if (what == Depth) { const int d = roundToInt (q.depth * 100); t = (d > 0 ? "+" : "") + String (d) + "%"; } else { char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); t = b; }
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
        const Colour name = black; if (auto& t = titleBlack) t->drawWithin (g, { 26, 14, 240, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), 1.0f);
        handText (g, "SHAKES THE WHOLE COW", 26, 47, 17, 0, name, 0.4f); handText (g, "RANDOM", 130, 848, 18, 2, name, 0.5f); handText (g, "CLEAR", 328, 848, 18, 2, name, 0.5f);
        for (int b = 0; b < 2; ++b) light (g, b ? 356.0f : 158.0f, 848, 17, flash[b] > 0 ? 1.0f : 0.0f, 10);
        for (int s = 0; s < 8; ++s)
        {
            const float y = rowY (s); light (g, 291, y + 24, 7.5f, led[s], 6);
            handText (g, String (s + 1), 291, y + 52, 23, 1, ink, 0.5f); handText (g, "RATE", 330, y + 73, 13.5f, 1, ink, 0.4f); handText (g, "DEPTH", 381, y + 73, 13.5f, 1, ink, 0.4f);
        }
    }
    void tick()   // 30-mal pro Sekunde
    {
        const auto m = proc.modSettings(); tracePos = (tracePos + 1) & 63;
        for (int s = 0; s < 8; ++s)
        {
            const float o = proc.engineMod.out[s].load(); const bool on = proc.modOn (s), act = Panel::active (m.slot[s]) && on;
            trace[s][(tracePos + 63) & 63] = on ? jlimit (-1.0f, 1.0f, m.slot[s].depth < 0 ? -o : o) : 0.0f;
            const float v = act ? jmin (1.0f, std::abs (o) * 1.6f) : 0.0f; if (std::abs (v - led[s]) > 0.02f) { led[s] = v; if (isVisible()) repaint (276, roundToInt (rowY (s)) + 5, 28, 28); }
        }
        if (! isVisible()) return;
        for (auto& f : flash) if (f > 0 && --f == 0) repaint (0, 820, MW, 65);
        for (auto* k : minis) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
        panel.repaint();
    }

    CowEditor& ed; CowProcessor& proc; Panel panel; OwnedArray<Mini> minis; OwnedArray<Press> presses;
    Image shots[3], lit; std::unique_ptr<Drawable> title, titleBlack; float trace[8][64] {}, led[8] {}; int tracePos = 0, flash[2] {};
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

// Pegel im eigenen Fenster neben dem Display: was links und rechts herauskommt. Die Spitze bleibt kurz stehen
struct CowEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (CowProcessor& p) : proc (p) { setTitle ("Level"); setTooltip ("How loud it comes out, left and right. Pink is close to the limit."); }
    static constexpr int count = 22;
    static int bars (float v) { return roundToInt (v * count); }
    void tick()
    {
        for (size_t k = 0; k < 2; ++k) { const float top = proc.outPeak[k].exchange (0.0f), want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (top, -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        const std::array<int, 4> next { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (next != shown) { shown = next; repaint(); }
    }
    void paint (Graphics& g) override
    {
        const float h = (float) getHeight(), step = (h - 40) / (float) count; g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (size_t k = 0; k < 2; ++k)
        {
            const float x = k ? 21.5f : 6.5f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[k] || i == shown[k + 2] - 1; g.setColour ((i > 19 ? pink : i > 15 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, h - 28 - (float) (i + 1) * step, 12.0f, step * 0.68f); }
            text (g, k ? "R" : "L", x + 6, h - 10, pale, 18, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    CowProcessor& proc; float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

//==============================================================================
CowEditor::CowEditor (CowProcessor& p, int height, String n, String m, Pictures a, Pictures b, String pn) : AudioProcessorEditor (p), proc (p), H (height), title (n), motto (m), prefsName (pn), pics (a), drawerPics (b)
{
    if (proc.look == 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.look = jlimit (1, 3, ap.getUserSettings()->getIntValue ("look", 1)); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (false, false); tooltips.setLookAndFeel (&tipLook);
    if (proc.cows < 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.cows = ap.getUserSettings()->getBoolValue ("cows", true) ? 1 : 0; }
}
CowEditor::~CowEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void CowEditor::setScreen (std::unique_ptr<Screen> s, int y) { screen = std::move (s); device->addAndMakeVisible (*screen); screen->setBounds (40, y, SW, screen->h); meter = std::make_unique<Meter> (proc); device->addAndMakeVisible (*meter); meter->setBounds (880, y, 40, screen->h); screen->setCows = [this] (bool on) { setCows (on); }; }
void CowEditor::addKnob (KnobSpec s) { specs.push_back (std::move (s)); }
void CowEditor::addPress (Rectangle<int> r, const String& n, std::function<void()> f, const String& tip) { auto* b = device->presses.add (new Press (n, std::move (f))); b->setTooltip (tip.isEmpty() ? n : tip); if (! b->down) b->setMouseCursor (MouseCursor::NormalCursor); b->setBounds (r); device->addAndMakeVisible (b); }
void CowEditor::redraw() { device->repaint(); }
void CowEditor::redraw (Rectangle<int> r) { device->repaint (r); }
void CowEditor::finish()
{
    for (int i = 0; i < (int) specs.size(); ++i) { auto& s = specs[(size_t) i]; auto* k = device->knobs.add (new Knob (*this, i)); device->addAndMakeVisible (k); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (6).toNearestInt()); }
    const int fy = H - 29; addPress ({ 30, fy - 17, 60, 34 }, "90 %", [this] { proc.sizePercent = 90; applySize(); say ("SIZE", "90%"); }, "Back to the normal size, 90%."); addPress ({ 92, fy - 17, 32, 34 }, "Smaller", [this] { stepSize (-1); }, "Makes the window smaller."); addPress ({ 124, fy - 17, 32, 34 }, "Bigger", [this] { stepSize (1); }, "Makes the window bigger.");
    addPress ({ 690, 26, 230, 66 }, title + " " + JucePlugin_VersionString, {}); auto* badge = device->presses.getLast(); addPress ({ 872, fy - 33, 56, 62 }, "MILK-SHAKE", [this] { toggleDrawer(); }, "Opens MILK-SHAKE on the right: eight modulators that move the knobs for you.");
    const char* looks[] = { "Metal", "Wood", "Cowhide" }; for (int i = 0; i < 3; ++i) addPress ({ 467 + 32 * i, fy - 17, 32, 34 }, looks[i], [this, i] { setLook (i + 1); }, String (looks[i]) + " housing. Changes only the look.");
    drawer = std::make_unique<Drawer> (*this); addChildComponent (*drawer); drawer->setBounds (0, 0, MW, MH); drawer->setVisible (proc.modOpen);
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
void CowEditor::resized() { const auto t = AffineTransform::scale ((float) proc.sizePercent / 100.0f); if (device) device->setTransform (t); if (drawer) drawer->setTransform (AffineTransform::scale ((float) H / (float) MH).translated ((float) (W + gap), 0).followedBy (t)); if (mapLayer) mapLayer->setTransform (t); }
void CowEditor::applySize() { setSize (roundToInt (widthFor (proc.modOpen) * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); resized(); }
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
void CowEditor::setCows (bool on) { proc.cows = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on); a.saveIfNeeded(); }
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
    tickPanel(); meter->setAlpha (proc.value ("on") > 0.5f ? 1.0f : 0.35f); meter->tick(); drawer->tick(); screen->tick(); screen->repaint();
}
} // namespace cowui
