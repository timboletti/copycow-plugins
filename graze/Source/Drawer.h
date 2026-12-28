// MILK-SHAKE: ausklappbare Modulations-Schublade, 960 x 376. Wird nur von Editor.cpp eingebunden.
#pragma once

struct GrazeEditor::Drawer : Component
{
    enum What { Shape, Rate, Depth, Target, Sync };
    static constexpr int height = 376;

    static String id (int s, int what) { static const char* n[] = { "Shape", "Rate", "Depth", "Target", "Sync" }; return "mod" + String (s + 1) + n[what]; }
    static String cell (int s, int t) { return GrazeProcessor::cellId (s, t); }

    //==========================================================================
    struct Mini : Component, SettableTooltipClient
    {
        Mini (Drawer& d, int s, int w) : drawer (d), slot (s), what (w), radius (w == Rate ? 15.5f : 22.5f), param (*d.proc.apvts.getParameter (id (s, w))) { setMouseCursor (MouseCursor::UpDownResizeCursor); setTitle (id (s, w)); setTooltip (w == Rate ? "How fast this modulator moves." : "How far the target moves. In the middle nothing moves, left is upside down."); }
        void paint (Graphics& g) override
        {
            if (drawer.canMap (slot)) { const auto c = std::abs (milkshake::amount (drawer.proc.modSettings().slot[drawer.ed.mapping], what == Rate ? graze::kOwnTargets : graze::kOwnTargets + 1)) > 0.004f ? yellow : Colour (0xff2df5d0); g.setColour (c.withAlpha (0.2f)); g.fillEllipse (getLocalBounds().toFloat()); g.setColour (c); g.drawEllipse (getLocalBounds().toFloat().reduced (1.5f), 2.5f); }
            const float w = jmax (3.0f, radius * 0.12f); Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * radius, w, 0.35f * radius, w * 0.5f);
            g.setColour (cream); g.fillPath (p, AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * param.getValue())).translated (getLocalBounds().toFloat().getCentre()));
        }
        void mouseDown (const MouseEvent& e) override { held = ! drawer.canMap (slot); if (! held) { drawer.ed.assign (what == Rate ? graze::kOwnTargets : graze::kOwnTargets + 1, e.mods.isShiftDown()); return; } start = param.getValue(); param.beginChangeGesture(); drawer.tell (slot, what); }
        void mouseDrag (const MouseEvent& e) override { if (held) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 1200.0f : 220.0f)); }
        void mouseUp (const MouseEvent&) override { if (held) param.endChangeGesture(); held = false; }
        void mouseDoubleClick (const MouseEvent&) override { if (held) set (param.getDefaultValue()); }
        void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.25f); param.endChangeGesture(); }
        void set (float v) { v = jlimit (0.0f, 1.0f, v); if (what == Depth) v = std::round (v * 200.0f) / 200.0f; param.setValueNotifyingHost (v); drawer.proc.dirty = true; repaint(); drawer.tell (slot, what); }
        Drawer& drawer; int slot, what; float radius; RangedAudioParameter& param; float start = 0, last = -1; bool held = false;
    };
    bool canMap (int slot) const { return ed.mapping >= 0 && slot == (ed.mapping + 1) % 8; }

    //==========================================================================
    struct Panel : Component, TooltipClient
    {
        explicit Panel (Drawer& d) : drawer (d) { setMouseCursor (MouseCursor::PointingHandCursor); }
        static constexpr float gx = 64, mw = 102, gg = 80, gc = (880 - 80) / (float) graze::kTargets, gh = 24, gr = 17.5f;

        void paint (Graphics& g) override
        {
            g.setColour (dark); g.fillRect (3, 3, 874, 158);
            const auto m = drawer.proc.modSettings();
            if (pick >= 0) paintPick (g, m); else if (grid) paintGrid (g, m); else paintNormal (g, m);
            g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < 161; y += 3) g.fillRect (3, y, 874, 1);
        }
        void paintPick (Graphics& g, const milkshake::Settings& m)
        {
            const bool target = pick & 1; const int s = pick / 2, n = target ? graze::kTargets : (int) milkshake::kNumShapes, cur = target ? m.slot[s].target : m.slot[s].shape;
            text (g, "MOD " + String (s + 1) + (target ? " TARGET" : " SHAPE"), 14, 24, yellow, 22); text (g, "CLOSE", 864, 24, mint, 22, 2);
            for (int i = 0; i < n; ++i)
            {
                const float w = 880.0f / 6, x = (float) (i % 6) * w, y = 36 + (float) (i / 6) * 39;
                if (i == cur) { g.setColour (pink.withAlpha (0.55f)); g.fillRect (x + 6, y, w - 12, 31.0f); }
                text (g, target ? graze::kTargetNames[i] : milkshake::kShapeNames[i], x + 14, y + 22, i == cur ? Colours::white : mint, 22);
            }
        }
        void paintNormal (Graphics& g, const milkshake::Settings& m)
        {
            const Colour panel (0xff33205f);
            g.setColour (panel.withAlpha (0.55f)); g.fillRect (3.0f, 3.0f, gx - 3, 158.0f);
            const char* heads[] = { "MOD", "SHAPE", "TIMING", "TARGET" }; const float base[] = { 26, 58, 90, 122 };
            for (int i = 0; i < 4; ++i) text (g, heads[i], 9, base[i], yellow, 18);
            g.setColour (Colour (0xff5b2f9c)); g.fillRect (6.0f, 134.0f, gx - 12, 25.0f); text (g, "GRID", gx * 0.5f, 153, mint, 20, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float x0 = gx + (float) s * mw, tx = x0 + 8; const bool isOn = drawer.proc.modOn (s), act = active (q) && isOn; const float al = act ? 1.0f : 0.5f;
                g.setColour (panel.withAlpha (act ? 0.42f : 0.2f)); g.fillRect (x0 + 2, 3.0f, mw - 5, 157.0f); g.setColour ((act ? violet : Colour (0xff3b2f78)).withAlpha (0.9f)); g.fillRect (x0 + 2, 3.0f, mw - 5, 1.5f);
                text (g, String (s + 1), tx, 26, yellow.withAlpha (al), 22);
                Path p; float px = 0, py = 0;
                for (int k = 0; k < 64; ++k) { px = tx + 15 + (float) k * 0.62f; py = 18 - drawer.trace[s][(drawer.tracePos + k) & 63] * 10; if (k) p.lineTo (px, py); else p.startNewSubPath (px, py); }
                g.setColour (mint.withAlpha (al)); g.strokePath (p, PathStrokeType (1.5f)); if (act) { g.setColour (yellow); g.fillEllipse (px - 2.5f, py - 2.5f, 5, 5); }
                const int depth = roundToInt (q.depth * 100); text (g, active (q) ? (depth > 0 ? "+" : "") + String (depth) + "%" : String ("OFF"), x0 + mw - 6, 25, rose.withAlpha (al), 18, 2);
                text (g, milkshake::kShapeNames[q.shape], tx, base[1], mint.withAlpha (al), 19);
                float x = tx; if (q.shape != milkshake::Dice) { const String t = q.sync ? "SYNC" : "FREE"; text (g, t, x, base[2], rose.withAlpha (al), 18); x += widthOf (pixel (18), t) + 5; }
                char b[32]; milkshake::rateText (q.rate, q.sync, q.shape, b, 32); text (g, b, x, base[2], mint.withAlpha (al), 18);
                text (g, graze::kTargetNames[q.target], tx, base[3], (act ? yellow : mint).withAlpha (al), 19);
                int more = 0; for (int t = 0; t < graze::kTargets; ++t) if (t != q.target && std::abs (milkshake::amount (q, t)) > 0.004f) ++more;
                const Rectangle<float> bOn (x0 + 5, 134, 32, 24), bMap (x0 + 40, 134, 34, 24); const bool mapping = drawer.ed.mapping == s;
                g.setColour (isOn ? Colour (0xff5b2f9c) : Colour (0xff3b2f78)); if (isOn) g.fillRect (bOn); else g.drawRect (bOn, 1.0f); text (g, isOn ? "ON" : "OFF", bOn.getCentreX(), 152, isOn ? Colours::white : Colour (0xff9a8fd0), 18, 1);
                if (mapping) { g.setColour (Time::getMillisecondCounter() / 300 % 2 ? pink : Colour (0xff5b2f9c)); g.fillRect (bMap); } else { g.setColour (violet); g.drawRect (bMap, 1.0f); } text (g, "MAP", bMap.getCentreX(), 152, mapping ? Colours::white : mint, 18, 1);
                if (more) text (g, "+" + String (more), x0 + 78, 152, rose, 18);
            }
        }
        void paintGrid (Graphics& g, const milkshake::Settings& m)
        {
            const Colour panel (0xff33205f); g.setColour (panel.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, 874.0f, gh - 3);
            g.setColour (Colour (0xff5b2f9c)); g.fillRect (5.0f, 4.0f, gg - 9, gh - 5); text (g, "BACK", gg * 0.5f, 19, mint, 18, 1);
            for (int t = 0; t < graze::kTargets; ++t) text (g, graze::kTargetShort[t], gg + ((float) t + 0.5f) * gc, 18, yellow, 15, 1);
            for (int s = 0; s < 8; ++s)
            {
                const auto& q = m.slot[s]; const float y0 = gh + (float) s * gr; const bool isOn = drawer.proc.modOn (s), act = active (q) && isOn;
                text (g, String (s + 1) + " " + milkshake::kShapeNames[q.shape], 7, y0 + 13.5f, act ? mint : Colour (0xffb06f9c), 16);
                for (int t = 0; t < graze::kTargets; ++t)
                {
                    const float a = milkshake::amount (q, t), cx = gg + ((float) t + 0.5f) * gc, hw = gc * 0.5f - 3;
                    g.setColour (panel.withAlpha (0.35f)); g.fillRect (cx - hw, y0 + 2, 2 * hw, gr - 3.5f);
                    if (std::abs (a) < 0.004f) { g.setColour (Colour (0xff6a5bb0)); g.fillRect (cx - 1.5f, y0 + 8, 3.0f, 2.0f); continue; }
                    g.setColour ((a > 0 ? pink : Colour (0xff3a6cff)).withAlpha (isOn ? 0.6f : 0.22f)); g.fillRect (a > 0 ? cx : cx + a * hw, y0 + 2, std::abs (a) * hw, gr - 3.5f);
                    const int v = roundToInt (a * 100); text (g, (v > 0 ? "+" : "") + String (v), cx, y0 + 13.5f, t == q.target ? Colour (0xfffff08c) : Colours::white, 16, 1);
                }
            }
        }
        String getTooltip() override
        {
            const auto p = getMouseXYRelative().toFloat(); if (pick >= 0 || isMouseButtonDown()) return {};
            if (grid) return p.y < gh ? (p.x < gg ? "Back to the overview." : "") : p.x < gg ? "Click to choose the shape." : "Drag up or down: how far this modulator moves this target. Double-click: 0.";
            if (p.x < gx) return p.y > 130 ? "One table for everything: one modulator can move many targets." : "";
            if (p.y < 66) return "Click to choose the shape of the movement.";
            if (p.y < 98) return "SYNC: runs in time with the song. FREE: runs on its own.";
            if (p.y < 130) return "Click to choose what this modulator moves.";
            const float r = std::fmod (p.x - gx, mw); return r < 38 ? "This modulator on or off." : r < 76 ? "MAP: click it, then click a knob or the meadow." : "";
        }
        static bool active (const milkshake::Slot& q) { for (int t = 0; t < graze::kTargets; ++t) if (std::abs (milkshake::amount (q, t)) > 0.004f) return true; return false; }

        void mouseDown (const MouseEvent& e) override
        {
            auto& proc = drawer.proc; const auto m = proc.modSettings(); const float x = e.position.x, y = e.position.y; drag = nullptr; proc.dirty = true;
            if (pick >= 0)
            {
                const bool target = pick & 1; const int s = pick / 2;
                if (y < 32) { if (x > 780) pick = -1; repaint(); return; }
                const int i = (int) ((y - 34) / 39) * 6 + jlimit (0, 5, (int) (x / (880.0f / 6)));
                if (i < (target ? graze::kTargets : (int) milkshake::kNumShapes)) { if (target) proc.setParam (cell (s, i), 0); proc.setParam (id (s, target ? Target : Shape), (float) i); pick = -1; }
                repaint(); return;
            }
            if (grid)
            {
                if (y < gh) { if (x < gg) grid = false; repaint(); return; }
                const int s = (int) ((y - gh) / gr), t = (int) ((x - gg) / gc); if (s < 0 || s > 7) return;
                if (x < gg) { pick = s * 2; repaint(); return; }
                if (t >= graze::kTargets) return;
                int main = m.slot[s].target; if (! active (m.slot[s]) && t != main) { proc.setParam (id (s, Target), (float) t); main = t; }   // erstes Feld wird Hauptziel
                drag = proc.apvts.getParameter (t == main ? id (s, Depth) : cell (s, t)); drag->beginChangeGesture(); start = drag->getValue(); moved = false; return;
            }
            if (x < gx) { if (y > 130) { grid = true; repaint(); } return; }
            const int s = (int) ((x - gx) / mw); if (s > 7) return;
            if (y < 66) pick = s * 2; else if (y >= 130)
            {
                const float rx = x - gx - (float) s * mw; if (rx < 38) proc.setParam ("mod" + String (s + 1) + "On", proc.modOn (s) ? 0.0f : 1.0f); else if (rx < 76) drawer.ed.setMapping (drawer.ed.mapping == s ? -1 : s); else grid = true;
            }
            else if (y < 98) { if (m.slot[s].shape != milkshake::Dice) proc.setParam (id (s, Sync), m.slot[s].sync ? 0.0f : 1.0f); } else pick = s * 2 + 1;
            repaint();
        }
        void mouseDrag (const MouseEvent& e) override { if (drag && (moved || std::abs (e.getDistanceFromDragStartY()) > 2)) { moved = true; drag->setValueNotifyingHost (std::round (jlimit (0.0f, 1.0f, start - (float) e.getDistanceFromDragStartY() / 180.0f) * 200.0f) / 200.0f); repaint(); } }
        void mouseUp (const MouseEvent&) override { if (drag) { if (! moved && std::abs (drag->getValue() - 0.5f) < 0.002f) drag->setValueNotifyingHost (0.7f); drag->endChangeGesture(); drag = nullptr; repaint(); } }
        void mouseDoubleClick (const MouseEvent& e) override
        {
            if (! grid || e.position.y < gh || e.position.x < gg) return;
            const int s = (int) ((e.position.y - gh) / gr), t = (int) ((e.position.x - gg) / gc); if (s > 7 || t >= graze::kTargets) return;
            if (drag) { drag->endChangeGesture(); drag = nullptr; }
            if (drawer.proc.modSettings().slot[s].target == t) drawer.proc.setParam (id (s, Depth), 0); drawer.proc.setParam (cell (s, t), 0); repaint();
        }
        Drawer& drawer; int pick = -1; bool grid = false, moved = false; RangedAudioParameter* drag = nullptr; float start = 0;
    };

    //==========================================================================
    explicit Drawer (GrazeEditor& e) : ed (e), proc (e.proc), panel (*this)
    {
        setOpaque (true);
        shots[0] = picture (BinaryData::ms_metall_jpg, BinaryData::ms_metall_jpgSize); shots[1] = picture (BinaryData::ms_holz_jpg, BinaryData::ms_holz_jpgSize); shots[2] = picture (BinaryData::ms_fell_jpg, BinaryData::ms_fell_jpgSize); lit = picture (BinaryData::ms_an_jpg, BinaryData::ms_an_jpgSize);
        title = vector (BinaryData::ms_titel_svg, BinaryData::ms_titel_svgSize); if (title) title->replaceColour (Colours::white, Colour (0xff111111));
        addAndMakeVisible (panel); panel.setBounds (40, 76, 880, 164);
        for (int s = 0; s < 8; ++s) for (int w : { (int) Rate, (int) Depth })
        {
            auto* k = minis.add (new Mini (*this, s, w)); addAndMakeVisible (k); const float cx = 155.0f + 102.0f * (float) s + (w == Rate ? -25.0f : 18.0f), cy = w == Rate ? 311.0f : 304.0f;
            k->setBounds (Rectangle<float> (cx - k->radius, cy - k->radius, 2 * k->radius, 2 * k->radius).toNearestInt());
        }
        for (int b = 0; b < 2; ++b) { auto* p = presses.add (new Press (b ? "Clear" : "Random", [this, b] { if (b) proc.clearMods(); else proc.randomiseMods(); flash[b] = 6; repaint(); })); p->setTooltip (b ? "Stops all movement." : "Rolls new movements for some of the eight modulators."); addAndMakeVisible (p); p->setBounds ((b ? 896 : 786) - 22, 12, 44, 44); }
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
        Path clip; clip.addEllipse (box); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (lit, Rectangle<float> (0, 0, 960, height));
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (shots[jlimit (1, 3, proc.look) - 1], Rectangle<float> (0, 0, 960, height));
        const Colour black (0xff111111); if (title) title->drawWithin (g, { 40, 12, 176, 22 }, RectanglePlacement (RectanglePlacement::xLeft | RectanglePlacement::yTop), 1.0f);
        handText (g, "SHAKES THE WHOLE COW", 40, 45, 17, 0, black, 0.4f); handText (g, "RANDOM", 760, 34, 18, 2, black, 0.5f); handText (g, "CLEAR", 870, 34, 18, 2, black, 0.5f);
        for (int b = 0; b < 2; ++b) light (g, b ? 896.0f : 786.0f, 34, 17, flash[b] > 0 ? 1.0f : 0.0f, 10);
        for (int s = 0; s < 8; ++s)
        {
            const float x = 155.0f + 102.0f * (float) s; light (g, x - 31, 280, 7, led[s], 6);
            handText (g, String (s + 1), x - 14, 280, 19, 1, ink, 0.5f); handText (g, "RATE", x - 22.5f, 341, 12.5f, 1, ink, 0.4f); handText (g, "DEPTH", x + 18.5f, 341, 12.5f, 1, ink, 0.4f);
        }
    }
    void tick()   // 30-mal pro Sekunde
    {
        const auto m = proc.modSettings(); tracePos = (tracePos + 1) & 63;
        for (int s = 0; s < 8; ++s)
        {
            const float o = proc.modulator.engine.out[s].load(); const bool act = Panel::active (m.slot[s]) && proc.modOn (s);
            trace[s][(tracePos + 63) & 63] = act ? jlimit (-1.0f, 1.0f, m.slot[s].depth < 0 ? -o : o) : 0.0f;
            const float v = act ? jmin (1.0f, std::abs (o) * 1.6f) : 0.0f; if (std::abs (v - led[s]) > 0.02f) { led[s] = v; if (isVisible()) repaint (155 + 102 * s - 45, 266, 28, 28); }
        }
        if (! isVisible()) return;
        for (auto& f : flash) if (f > 0 && --f == 0) repaint (740, 0, 220, 70);
        for (auto* k : minis) if (! approximatelyEqual (k->last, k->param.getValue())) { k->last = k->param.getValue(); k->repaint(); }
        panel.repaint();
    }

    GrazeEditor& ed; GrazeProcessor& proc; Panel panel; OwnedArray<Mini> minis; OwnedArray<Press> presses;
    Image shots[3], lit; std::unique_ptr<Drawable> title; float trace[8][64] {}, led[8] {}; int tracePos = 0, flash[2] {};
};
