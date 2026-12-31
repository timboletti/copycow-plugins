// Display: Land, Pattern und Presetliste, 960 x 364. Wird nur von Editor.cpp eingebunden.
#pragma once

struct GrazeEditor::Screen : Component, TooltipClient
{
    explicit Screen (GrazeEditor& e) : ed (e), proc (e.proc) { setMouseCursor (MouseCursor::PointingHandCursor); }

    static constexpr int width = 960, height = 364;
    static constexpr float left = 20, gx = 660, gy = 50, gw = 282, gh = 292, nameX = 520, kitX = 584, faderX = 618, lh = gh / 11, sw = gw / 16;
    static float baseY (int l) { return gy + (float) (l + 1) * lh - 7; }   // Erde der Spur

    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }

    void paint (Graphics& g) override { g.setColour (dark); g.fillRect (3, 3, width - 6, height - 6); if (browser) paintBrowser (g); else paintMain (g); }
    void chip (Graphics& g, float x, float w, const String& t, Colour c = mint) { g.setColour (violet); g.drawRoundedRectangle (x, 11.0f, w, 24.0f, 3, 1.0f); text (g, t, x + w * 0.5f, 29, c, 19, 1); }

    //==========================================================================
    // Rueckgaengig und wieder vor, fest ganz rechts oben, gespiegelt zu den Presets (Regel vom 30.12.2026)
    static Rectangle<float> turnBox (int i) { return { 866 + 40 * (float) i, 11, 36, 24 }; }
    int turnAt (Point<float> p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? mint : Colour (0xff1b4a48)) : Colour (0xff10292f)); g.fillRoundedRectangle (r, 3); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : field::milk) : Colour (0xff3b6264)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }

    void paintMain (Graphics& g)
    {
        const auto s = proc.liveSettings(); const bool run = proc.playing.load(); const auto step = proc.playStep.load(); const auto now = Time::getMillisecondCounter(); clock = (float) (now % 100000000) / 1000.0f;
        const graze::Pos cow { proc.cowX.load(), proc.cowY.load() }, beat = run ? graze::Pos { proc.beatX.load(), proc.beatY.load() } : cow;
        playing.make (s, beat);

        text (g, "<", left, 29, mint, 24); text (g, ">", left + 24, 29, mint, 24); text (g, proc.presetName + (proc.dirty ? " *" : ""), left + 50, 29, yellow, 22);
        if (now < msgUntil) { text (g, msgA, nameX, 29, field::milk, 19); text (g, msgB, nameX + 9 + widthOf (pixel (19), msgA), 29, yellow, 19); }
        else if (hoverLane >= 0) text (g, hoverName ? "CLICK: ON/OFF   RIGHT: MORE" : "DRAG SHIFTS, CLICK LOCKS", nameX, 29, rose, 18);
        else text (g, headline (s), nameX, 29, mint, 19);
        const char* outs[] = { "SOUND", "MIDI", "TR-8S" }; const int o = proc.output(), turn = turnAt (getMouseXYRelative().toFloat()); text (g, outs[o], 736, 29, o == 0 ? rose : yellow, 18, 1); text (g, turn < 0 ? "DRAG MIDI" : turn ? "REDO" : "UNDO", 848, 29, turn < 0 ? rose : mint, 18, 2);
        for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, turn == i, i ? proc.history.canRedo() : proc.history.canUndo());

        paintLand (g, s, cow, beat, now, step, run); paintPattern (g, s, beat, step, run);
        if (menu >= 0) paintMenu (g, s);
    }

    static String headline (const graze::Settings& s, const String& genres)
    {
        StringArray t; if (s.tipsy > 0.03f) t.add ("DRUNK"); if (s.stoned > 0.03f) t.add ("STONED"); if (s.spaced > 0.03f) t.add ("SPACED"); if (s.euclid) t.add ("EUCLID"); return t.isEmpty() ? genres : t.joinIntoString (t.size() > 3 ? "+" : " + ");
    }
    String headline (const graze::Settings& s) const { return headline (s, blend (s)); }

    // Aus welchen Genres besteht das Feld, das gerade spielt?
    String blend (const graze::Settings& s) const
    {
        int count[graze::kGenres] {}; for (int l = 0; l < kLanes; ++l) ++count[s.corner[graze::Pad::from (playing.i, playing.j, l)]];
        String t; for (int k = 0; k < 3; ++k) { int best = 0; for (int i = 1; i < graze::kGenres; ++i) if (count[i] > count[best]) best = i; if (count[best] == 0) break; if (k) t << " + "; t << graze::kGenreNames[best]; count[best] = 0; }
        return t;
    }

    float breeze (float x, float y) const { return proc.cows == 0 ? 0.0f : field::wind (x * 1.6f, y, clock) * 0.16f; }   // ohne Kuh steht alles still

    //==========================================================================
    // Rechts: das Feld, das gerade spielt, gross. Je Schlag eine Pflanze, je lauter, desto hoeher
    void paintPattern (Graphics& g, const graze::Settings& s, graze::Pos beat, int64 step, bool run)
    {
        const Colour off (0xff3b5e5e); static constexpr float grow[kLanes] = { 1, 1, 1.12f, 0.98f, 0.84f, 1, 0.95f, 0.9f, 0.9f, 1, 1 };
        for (int l = 0; l < kLanes; ++l)
        {
            const int n = graze::laneLength (s, beat, l), cur = graze::wrap (step, n); const auto loop = (int64) std::floor ((double) step / s.steps);
            const float y = baseY (l); const bool live = s.lane[l], nine = proc.kit909 (l);
            text (g, graze::kLaneNames[l], nameX, y, live ? (run && ed.glow[l] > 0.4f ? field::milk : rose) : off, 17); if (! live) { g.setColour (off); g.fillRect (nameX - 1, y - 5, widthOf (pixel (17), graze::kLaneNames[l]) + 2, 1.4f); }
            text (g, nine ? "909" : "808", kitX, y, ! live ? off : nine ? yellow : mint, 16);
            if (s.shift[l]) text (g, shiftText (s.shift[l]), gx + gw + 1, y, field::milk, 13);
            g.setColour (Colour (l % 2 ? 0xff0b1e25 : 0xff0e252c)); g.fillRect (gx, y, gw, 7.0f); g.setColour (field::line); g.fillRect (gx, y, gw, 1.0f);
            if (l == hoverLane && ! hoverName) { g.setColour (mint.withAlpha (0.08f)); g.fillRect (gx, y - lh + 7, gw, lh); }
            if (run) { g.setColour (field::milk.withAlpha (0.09f)); g.fillRect (gx + (float) cur * sw, y - lh + 7, sw, lh); }
            const bool moody = live && s.on && (s.stoned > 0 || s.spaced > 0); const int64 round = run ? step - cur : 0; const float loud = 0.6f + s.level[l] * 0.8f;
            for (int t = 0; t < 16; ++t)
            {
                const auto o = graze::cellAt (s, playing, beat, l, t, run ? loop : 0); const float x = gx + ((float) t + 0.5f) * sw, wave = breeze (x, y);
                const bool act = run && t == cur, in = t < n, rests = l == graze::kCrash && run && graze::crashRests (s, t, loop); const float al = (in ? 1.0f : 0.18f) * (live ? 1.0f : 0.3f), lit = act && live && ! rests ? ed.glow[l] : 0.0f;
                auto tall = [&] (float v) { return (10.5f + v) * loud * grow[l]; }; g.setOpacity (1.0f);
                auto stand = [&] (float v, float alpha) { if (lit > 0.03f) { g.beginTransparencyLayer (alpha); field::drum (g, l, x, y, tall (v), wave * (1 + 1.4f * lit), lit); g.endTransparencyLayer(); } else { g.setOpacity (alpha); shed.draw (g, graze::kGenres + l, x, y, tall (v), wave); } };
                if (const auto m = moody && in ? graze::hitAt (s, playing, beat, l, round + t) : graze::Hit(); m.gone || m.echo)   // GROOVE: verwelkt = vergessen, blass = Echo
                {
                    if (m.echo) stand (m.velocity * 9.0f, 0.45f * al); else { const field::Pen p { g }; const Colour dry = Colour (0xff8c7b6a).withAlpha (0.65f * al); p.blade (x, y, 13, 0.95f, 2.2f, dry); p.blade (x, y, 9, -0.9f, 2, dry); }
                }
                else if (o.hit && in) stand (o.v, al * (rests ? 0.45f : 1.0f));
                else if (o.v > 2.0f && ! s.euclid && s.lock[l][t] != 2) { if (al > 0.9f) field::sprout (g, x, y, wave, (float) (l * 40 + t)); }
                else { g.setColour (Colour (t % 4 ? 0xff1d3d42 : 0xff38706a).withMultipliedAlpha (al)); g.fillRect (x - 0.7f, y - 3, 1.4f, 3.0f); }
                if (const int k = s.lock[l][t]) { g.setColour ((k == 1 ? yellow : pink).withMultipliedAlpha (al)); if (k == 1) g.fillRect (x - sw * 0.5f + 2, y + 5, sw - 4, 2.0f); else { g.drawLine (x - 3.5f, y - 10, x + 3.5f, y - 3, 1.6f); g.drawLine (x + 3.5f, y - 10, x - 3.5f, y - 3, 1.6f); } }
            }
        }
    }

    //==========================================================================
    // Links: das Land, 64 Felder. Die Pflanze sagt das Genre, ihr Platz den Schlag: hinten Hats, in der Mitte Snare, Clap, Rim und Toms, vorn die Kick
    Point<float> at (graze::Pos q) const { return field::at (jlimit (0.3f, 7.7f, q.x * 8), jlimit (0.8f, 7.95f, q.y * 8 + 0.4f)); }

    void bakeSoil (const graze::Settings& s)
    {
        if (soil.isValid() && std::equal (s.corner, s.corner + 4, baked)) return;
        std::copy (s.corner, s.corner + 4, baked); soil = Image (Image::ARGB, 512 * 2, height * 2, true); Graphics g (soil); g.addTransform (AffineTransform::scale (2.0f));
        for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i) { g.setColour (tone (s, i, j).darker (0.35f)); g.fillPath (field::plot ((float) i, (float) j, 1, 1, 0.035f, 0.056f)); }
    }
    static Colour tone (const graze::Settings& s, int i, int j) { float c[3] {}; for (int l : { 0, 1, 7, 8 }) { const Colour q (field::crops[s.corner[graze::Pad::from (i, j, l)]].soil); c[0] += q.getFloatRed() * 0.25f; c[1] += q.getFloatGreen() * 0.25f; c[2] += q.getFloatBlue() * 0.25f; } return Colour::fromFloatRGBA (c[0], c[1], c[2], 1); }

    // Ein Feld bepflanzen. lit: leuchtet beim Schlag, nur fuer das Feld, das gerade spielt
    void plant (Graphics& g, const graze::Settings& s, int i, int j, int bed, int cur, uint32 now)
    {
        static constexpr int lanes[3][6] = { { 7, 8, 10, 9, -1, -1 }, { 1, 6, 5, 2, 3, 4 }, { 0, -1, -1, -1, -1, -1 } }; auto& pad = pads[(size_t) (j * 8 + i)]; pad.make (s.corner, i, j);
        const float cut = eaten[i][j] == 0 ? 1.0f : 1.0f - 0.5f * jlimit (0.0f, 1.0f, 1.0f - (float) (now - eaten[i][j]) / 7000.0f);   // abgefressen, waechst nach
        for (int t = 0; t < s.steps; ++t)
        {
            float v = 0; int lane = -1; for (int l : lanes[bed]) if (l >= 0 && s.lane[l] && s.density[l] > 0.03f) if (const auto o = graze::cellAt (s, pad, {}, l, t, 0); o.hit && o.v > v) { v = o.v; lane = l; }
            if (lane < 0) continue; const auto p = field::at ((float) i + 0.09f + (float) t * 0.82f / 15, (float) j + 0.34f + (float) bed * 0.285f); const float h = (7.4f + jmin (9.0f, v) * 0.5f) * field::near ((float) j + 0.34f + (float) bed * 0.285f) * cut, w = breeze (p.x, p.y); const int genre = s.corner[graze::Pad::from (i, j, lane)];
            if (t == cur && ed.glow[lane] > 0.03f) field::crop (g, genre, p.x, p.y, h, w, ed.glow[lane]); else shed.draw (g, genre, p.x, p.y, h, w);
        }
    }
    // Je Reihe ein Streifen, die nicht jedes Bild neu gezeichnet werden. Zwei Reihen je Bild genuegen fuer den Wind
    struct Strip { Image image; int skip = -2; uint32 key = 0; };
    static Rectangle<float> stripArea (int j) { const float a = field::at (0, (float) j).y - 24, b = field::at (0, (float) j + 1).y + 3; return { 0, std::floor (a), 512, std::ceil (b) - std::floor (a) }; }
    void bakeStrip (const graze::Settings& s, int j, int skip, uint32 now)
    {
        auto& q = strips[j]; const auto r = stripArea (j); if (! q.image.isValid()) q.image = Image (Image::ARGB, 512 * 2, (int) r.getHeight() * 2, true); else q.image.clear (q.image.getBounds());
        q.skip = skip; Graphics g (q.image); g.addTransform (AffineTransform::translation (0, -r.getY()).scaled (2.0f)); for (int bed = 0; bed < 3; ++bed) for (int i = 0; i < 8; ++i) if (i != skip) plant (g, s, i, j, bed, -1, now);
    }
    static uint32 keyOf (const graze::Settings& s) { uint32 k = 17; auto add = [&k] (int v) { k = k * 31 + (uint32) v; }; for (int c : s.corner) add (c); for (int l = 0; l < kLanes; ++l) { add (roundToInt (s.density[l] * 100)); add (s.lane[l]); add (s.shift[l]); for (auto v : s.lock[l]) add (v); } add (s.steps); add (s.fill); return k; }

    void paintLand (Graphics& g, const graze::Settings& live, graze::Pos cow, graze::Pos beat, uint32 now, int64 step, bool run)
    {
        auto s = live; s.euclid = false; const int ci = graze::Pad::padIndex (beat.x), cj = graze::Pad::padIndex (beat.y); if (run || proc.cows != 0) eaten[ci][cj] = now; const bool rings = live.euclid, cows = proc.cows != 0; const int cur = run ? graze::wrap (step, s.steps) : -1;
        bakeSoil (s); g.setImageResamplingQuality (Graphics::highResamplingQuality); if (rings) g.beginTransparencyLayer (0.28f);
        g.setOpacity (1.0f); g.drawImage (soil, Rectangle<float> (0, 0, 512, (float) height)); if (! rings) { g.setColour (tone (s, ci, cj).brighter (0.18f)); g.fillPath (field::plot ((float) ci, (float) cj, 1, 1, 0.035f, 0.056f)); g.setColour (field::milk); g.strokePath (field::plot ((float) ci, (float) cj, 1, 1), PathStrokeType (1.6f, PathStrokeType::curved)); }
        if (live.drunk && ! rings) paintWalk (g, live, run);
        const uint32 key = keyOf (s); const auto hop = leaping (cow, beat, now, run); const auto spot = at (hop); const float depth = jlimit (0.8f, 7.95f, hop.y * 8 + 0.4f); bool herd = ! cows; const int turns = cows ? 2 : 0; for (int k = 0; k < turns; ++k) strips[(nextStrip + k) % 8].key = 0; nextStrip = (nextStrip + turns) % 8;
        for (int j = 0; j < 8; ++j)
        {
            const int skip = j == cj && ! rings ? ci : -1; if (! strips[j].image.isValid() || strips[j].skip != skip || strips[j].key != key) { bakeStrip (s, j, skip, now); strips[j].key = key; }
            g.setOpacity (1.0f); g.drawImage (strips[j].image, stripArea (j)); if (skip >= 0) for (int bed = 0; bed < 3; ++bed) plant (g, s, ci, j, bed, cur, now);
            if (! herd && depth < (float) j + 1) { herd = true; paintCow (g, live, spot, depth, now, run); }
        }
        if (! herd) paintCow (g, live, spot, depth, now, run); if (rings) g.endTransparencyLayer();
        if (rings) paintRings (g, live, beat, step, run); else { if (! cows) { const auto q = field::at (cow.x * 8, cow.y * 8); const field::Pen p { g }; p.el (q.x, q.y, 6, 6, 0, dark); g.setColour (field::milk); g.drawEllipse (q.x - 6, q.y - 6, 12, 12, 2); p.el (q.x, q.y, 2, 2, 0, field::milk); } for (int n = 0; n < 4; ++n) drawCorner (g, n, live.corner[n], menu == n); }
        g.setColour (Colour (cows ? 0xff2c7a62 : 0xff1d3d42)); g.fillRoundedRectangle (228, 343, 24, 12, 6); { const field::Pen p { g }; p.el (cows ? 246.0f : 234.0f, 349, 4.2f, 4.2f, 0, cows ? field::milk : rose); } text (g, "COW", 258, 354, cows ? field::milk : rose, 17);
    }
    Rectangle<float> viewBox() const { return { 222, 337, 70, 24 }; }

    void paintWalk (Graphics& g, const graze::Settings& s, bool run)   // WANDER: gestrichelt, wie weit sie laeuft, rosa, wo es gleich hingeht
    {
        const auto dry = proc.currentSettings(); const float r = jmax (0.2f, dry.range * 0.6f * 8 * (1.4f + 0.6f * dry.roam)); Graphics::ScopedSaveState save (g); g.reduceClipRegion (field::plot (0, 0, 8, 8));
        Path zone; for (int k = 0; k < 60; ++k) { const float a = (float) k / 60 * 2 * field::pi; const auto p = field::at (dry.x * 8 + std::cos (a) * r, jlimit (-4.0f, 12.0f, dry.y * 8 + std::sin (a) * r)); if (k) zone.lineTo (p); else zone.startNewSubPath (p); } zone.closeSubPath();
        const float dash[] = { 4, 5 }; Path dashed; PathStrokeType (1.2f).createDashedStroke (dashed, zone, dash, 2); g.setColour (yellow.withAlpha (0.85f)); g.fillPath (dashed);
        const double rate = graze::wanderRate (s), from = run ? proc.cowPhase.load() : 0.0, q0 = run ? proc.cowPpq.load() : 0.0; Point<float> last;
        for (int i = 0; i <= 96; ++i) { const double q = i * 16.0 / 96.0; const auto p = at (graze::cowAt (s, s.loop > 0 ? graze::loopPpq (s, q0 + q) * rate : from + q * rate)); if (i) { g.setColour (pink.withAlpha (0.8f * (1.0f - (float) i / 110.0f))); g.drawLine ({ last, p }, 1.8f); } last = p; }
    }

    // EUCLID: je Trommel ein Ring, ein Umlauf ist ein Durchgang
    void paintRings (Graphics& g, const graze::Settings& s, graze::Pos beat, int64 step, bool run)
    {
        for (int l = 0; l < kLanes; ++l)
        {
            const int n = graze::laneLength (s, beat, l); const float k = 1 - (float) l * 0.083f, rx = 214 * k, ry = 134 * k; g.setColour (mint.withAlpha (0.22f)); g.drawEllipse (field::middle - rx, 200 - ry, 2 * rx, 2 * ry, 1.0f);
            for (int t = 0; t < n; ++t)
            {
                const auto o = graze::cellAt (s, playing, beat, l, t, run ? (int64) std::floor ((double) step / s.steps) : 0); if (! o.hit) continue;
                const float a = (float) t / (float) n * 2 * field::pi - field::pi * 0.5f; const bool act = run && t == graze::wrap (step, n) && s.lane[l]; const float d = act ? 4.6f : 3.1f; const field::Pen p { g }; p.el (field::middle + std::cos (a) * rx, 200 + std::sin (a) * ry, d, d, 0, (act ? field::milk : l ? mint : yellow).withMultipliedAlpha (s.lane[l] ? 1.0f : 0.25f));
            }
        }
    }

    // Laeuft, wenn sie sich bewegt, sonst steht sie und kaut. Bei jeder Kick geht das Maul auf
    // LEAP: im hohen Bogen auf das ferne Feld und zurueck
    graze::Pos leaping (graze::Pos cow, graze::Pos beat, uint32 now, bool run)
    {
        const bool away = run && proc.away.load(); const float dt = leapAt == 0 ? 0.0f : jlimit (0.0f, 0.1f, (float) (now - leapAt) / 1000.0f); leapAt = now; if (away) far = beat;
        leapt = jlimit (0.0f, 1.0f, leapt + (away ? 1.0f : -1.0f) * dt / 0.14f); const float e = leapt * leapt * (3 - 2 * leapt); return { cow.x + (far.x - cow.x) * e, cow.y + (far.y - cow.y) * e };
    }
    void paintCow (Graphics& g, const graze::Settings& s, Point<float> spot, float depth, uint32 now, bool run)
    {
        auto& w = walker; const float dt = w.last == 0 ? 0.0f : jlimit (0.0f, 0.1f, (float) (now - w.last) / 1000.0f); w.last = now; if (w.x < 0) { w.x = spot.x; w.y = spot.y; }
        const float dx = spot.x - w.x, dy = spot.y - w.y, speed = dt > 0 ? std::sqrt (dx * dx + dy * dy) / dt : 0.0f; w.x = spot.x; w.y = spot.y; const bool moving = speed > 1.5f;
        w.walk += ((moving ? jlimit (0.4f, 1.0f, speed / 40.0f) : 0.0f) - w.walk) * jmin (1.0f, dt / 0.15f); if (std::abs (dx) > 0.12f) w.face = dx > 0 ? 1.0f : -1.0f; w.step += dt * jlimit (4.0f, 14.0f, 4 + speed * 0.12f) * (moving ? 1.0f : 0.0f);
        spot.y -= 46 * std::sin (leapt * MathConstants<float>::pi); const float wobble = jmax (s.tipsy, s.drunk ? jmax (s.roam, s.sway) : 0.0f), lean = run ? std::sin (clock * 2.3f) * 0.16f * wobble : 0.0f; field::CowState o; o.time = clock; o.step = w.step; o.walk = w.walk; o.stoned = s.stoned; o.sing = run ? jmin (1.0f, ed.glow[0]) : 0.0f; o.flip = w.face < 0;
        { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (lean, spot.x, spot.y)); field::cow (g, spot.x, spot.y, 0.54f * field::near (depth), o); }
        if (s.spaced > 0.03f) for (int k = 0; k < 6; ++k)   // Sterne kreisen um sie
        {
            const float a = (run ? clock * 0.9f : 0.0f) + (float) k * 1.047f, X = spot.x + std::cos (a) * 34, Y = spot.y - 22 + std::sin (a) * 12; g.setColour ((k % 2 ? yellow : field::tip).withAlpha (jmin (1.0f, 0.3f + s.spaced) * (0.6f + 0.4f * std::sin ((run ? clock * 5 : 0.0f) + (float) k * 2)))); g.fillRect (X - 0.7f, Y - 3, 1.4f, 6.0f); g.fillRect (X - 3, Y - 0.7f, 6.0f, 1.4f);
        }
        if (wobble > 0.35f && run && std::fmod (clock, 7.0f) < 0.9f) { const float X = jlimit (50.0f, 460.0f, spot.x + w.face * 34), Y = spot.y - 44; g.setColour (field::milk); g.fillRoundedRectangle (X - 17, Y - 13, 34, 17, 5); text (g, "HIC", X, Y, dark, 17, 1); }   // Schluckauf
    }

    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); const bool euclid = proc.currentSettings().euclid; if (isMouseButtonDown()) return {};
        if (browser) return p.y < 40 && p.x > 820 ? "Back to the land." : p.x < 124 ? "Pick a group." : "Click a name to load it.";
        if (menu >= 0) return p.y < 68 ? String() : "Pick a genre. Each one grows its own plant."; if (const int t = turnAt (p); t >= 0) return t ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too.";
        if (viewBox().contains (p)) return "Cow on or off. Off, everything stands still. The sound stays the same.";
        if (! euclid) for (int n = 0; n < 4; ++n) if (cornerBox (n).contains (p)) return "Click to choose the genre that grows in this corner.";
        if (p.y < 40) return p.x < left + 18 ? "Previous preset." : p.x < left + 44 ? "Next preset." : p.x < 500 ? "Click to open the preset list." : p.x >= 706 && p.x < 766 ? "SOUND: built-in drums plus MIDI. MIDI: notes only. TR-8S: notes for the Roland on channel 10." : p.x >= 766 && p.x < 852 ? "Drag it into a clip slot to get four bars as MIDI." : "";
        if (p.x < 506) return euclid ? "Drag to change the rings: left and right turns them, up and down makes some of them shorter." : "Click a field or drag the cow. Each field plays its own beat, further down is busier. The plants show the genre.";
        if (p.y < gy || p.y > gy + gh) return {};
        if (p.x < kitX - 4) return "Click: this sound on or off. Right-click: MIDI note, solo and more.";
        if (p.x < faderX - 6) return "Click to switch this sound between 808 and 909. Hold Shift to switch all sounds.";
        return "Click a step: always on, always off, back to auto. Drag sideways to shift the whole row.";
    }

    //==========================================================================
    Rectangle<float> cornerBox (int n) const { const float w = 104; const auto p = field::at (n % 2 ? 8.0f : 0.0f, n > 1 ? 8.0f : 0.0f); return { n % 2 ? p.x - w : p.x, n > 1 ? 338.0f : 43.0f, w, 21 }; }
    static Rectangle<float> menuBox() { return { 20, 40, 476, 318 }; }
    void drawCorner (Graphics& g, int n, int genre, bool open)
    {
        const auto b = cornerBox (n); const String name (graze::kGenreNames[genre]); const float w = widthOf (pixel (18), name), x = n % 2 ? b.getRight() - w - 14 : b.getX() + 17; g.setOpacity (1.0f); shed.draw (g, genre, n % 2 ? x - 11 : x - 11, b.getY() + 17, 15, 0);
        text (g, name, x, b.getY() + 16, open ? yellow : field::milk, 18); const float q = x + w + 9, y = b.getY() + 8; Path p; p.addTriangle (q - 4, y, q + 4, y, q, y + 5); g.setColour (mint); g.fillPath (p);
    }
    static Rectangle<float> menuTile (int i) { const auto b = menuBox(); const float w = b.getWidth() / 4; return { b.getX() + (float) (i % 4) * w + 5, b.getY() + 31 + (float) (i / 4) * 71, w - 10, 65 }; }
    void paintMenu (Graphics& g, const graze::Settings& s)
    {
        const char* where[] = { "TOP LEFT", "TOP RIGHT", "BOTTOM LEFT", "BOTTOM RIGHT" }; const auto b = menuBox(); g.setColour (Colour (0xff0a1c23)); g.fillRoundedRectangle (b, 6); g.setColour (field::line); g.drawRoundedRectangle (b, 6, 1.0f); text (g, "WHAT GROWS " + String (where[menu]) + "?", b.getX() + 12, b.getY() + 21, rose, 17); text (g, "CLOSE", b.getRight() - 12, b.getY() + 21, mint, 17, 2);
        for (int i = 0; i < graze::kGenres; ++i)
        {
            const auto r = menuTile (i); const bool on = i == s.corner[menu]; g.setColour (Colour (field::crops[i].soil).withAlpha (on ? 1.0f : 0.55f)); g.fillRoundedRectangle (r, 4); if (on) { g.setColour (field::milk); g.drawRoundedRectangle (r, 4, 1.5f); } g.setOpacity (1.0f);
            for (int k = 0; k < 3; ++k) { const float x = r.getCentreX() + (float) (k - 1) * 25; shed.draw (g, i, x, r.getY() + (k == 1 ? 41.0f : 38.0f), 28, breeze (x, r.getY())); } text (g, graze::kGenreNames[i], r.getCentreX(), r.getBottom() - 6, on ? field::milk : Colour (0xffc5d4cc), 17, 1);
        }
    }

    void toggleLane (int l) { const bool on = proc.currentSettings().lane[l]; proc.setParam ("lane" + String (l + 1), on ? 0.0f : 1.0f); message (graze::kLaneNames[l], on ? "OFF" : "ON"); }
    void allKits (bool nine) { for (int l = 1; l <= kLanes; ++l) proc.setParam ("kit" + String (l), nine ? 1.0f : 0.0f); proc.dirty = true; message ("ALL SOUNDS", nine ? "909" : "808"); }
    void toggleKit (int l) { const bool nine = proc.kit909 (l); proc.setParam ("kit" + String (l + 1), nine ? 0.0f : 1.0f); proc.dirty = true; message (graze::kLaneNames[l], nine ? "808" : "909"); }

    void paintBrowser (Graphics& g)
    {
        text (g, proc.presetName + (proc.dirty ? " *" : ""), 18, 29, yellow, 22); text (g, String (proc.presetIndex + 1) + "/" + String (graze::kNumPresets), 412, 29, rose, 20); chip (g, 846, 98, "CLOSE");
        for (int i = 0; i < graze::kNumBanks; ++i)
        {
            const float y = 44.0f + (float) i * 22; if (i == bank) { g.setColour (Colour (0xff1f5a52)); g.fillRoundedRectangle (12.0f, y, 104.0f, 21.0f, 3); }
            text (g, graze::kBanks[i], 18, y + 16, i == bank ? Colours::white : rose, 19);
        }
        for (int i = graze::kBankStart[bank]; i < graze::kBankStart[bank + 1]; ++i)
        {
            const int q = (i - graze::kBankStart[bank]) / 3, k = (i - graze::kBankStart[bank]) % 3; const float x = 132 + (float) k * 272, y = 44 + (float) q * 30.8f; const auto& p = graze::kPresets[i]; const bool on = proc.presetName == p.name;
            if (on) { g.setColour (mint); g.fillRoundedRectangle (x, y, 266.0f, 28.0f, 3); }
            text (g, p.name, x + 6, y + 20, on ? dark : mint, 20); if (p.kit909) text (g, "909", x + 260, y + 19, on ? dark : rose, 15, 2); else text (g, "808", x + 260, y + 19, on ? dark : rose, 15, 2);
        }
    }

    //==========================================================================
    void moveCow (Point<float> p) { const auto q = field::inverse (p); proc.apvts.getParameter ("x")->setValueNotifyingHost (jlimit (0.0f, 1.0f, q.x)); proc.apvts.getParameter ("y")->setValueNotifyingHost (jlimit (0.0f, 1.0f, q.y)); proc.dirty = true; }
    void openBrowser (bool open) { browser = open; for (auto* f : faders) f->setVisible (! open); repaint(); }

    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; draggingCow = dragMidi = false;
        if (browser)
        {
            if (p.y < 40) { if (p.x > 820) openBrowser (false); return; }
            if (p.x < 124) bank = jlimit (0, graze::kNumBanks - 1, (int) ((p.y - 44) / 22));
            else { const int c = (int) ((p.x - 132) / 272), q = (int) ((p.y - 44) / 30.8f); const int i = graze::kBankStart[bank] + q * 3 + c; if (p.x >= 132 && p.y >= 44 && c < 3 && i < graze::kBankStart[bank + 1]) proc.loadPreset (i); }
            repaint(); return;
        }
        const bool euclid = proc.currentSettings().euclid;
        if (menu >= 0)
        {
            for (int i = 0; i < graze::kGenres; ++i) if (menuTile (i).expanded (3).contains (p)) { proc.setParam ("corner" + String (menu + 1), (float) i); proc.dirty = true; message (graze::kGenreNames[i], field::crops[i].name); break; }
            menu = -1; repaint(); return;
        }
        if (const int t = turnAt (p); t >= 0) { const auto what = t ? proc.history.redo() : proc.history.undo(); message (t ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what == "SETTING" ? String ("STEP LOCK") : what); return; }
        if (! euclid) for (int n = 0; n < 4; ++n) if (cornerBox (n).expanded (3).contains (p)) { menu = n; repaint(); return; }
        if (viewBox().contains (p)) { ed.setCows (proc.cows == 0); repaint(); return; }
        if (p.y < 40)
        {
            if (p.x < left + 18) proc.loadPreset (proc.presetIndex - 1);
            else if (p.x < left + 44) proc.loadPreset (proc.presetIndex + 1);
            else if (p.x < 500) { bank = graze::kPresets[proc.presetIndex].bank; openBrowser (true); }
            else if (p.x >= 706 && p.x < 766) { const int o = (proc.output() + 1) % 3; proc.setParam ("out", (float) o); const char* t[] = { "SOUND + MIDI", "MIDI ONLY", "TR-8S, CH 10" }; message ("OUT", t[o]); }
            else if (p.x >= 766 && p.x < 852) { dragMidi = true; message ("DRAG MIDI", "INTO A CLIP"); }
            repaint(); return;
        }
        if (p.x < 506)
        {
            draggingCow = true; proc.apvts.getParameter ("x")->beginChangeGesture(); proc.apvts.getParameter ("y")->beginChangeGesture(); moveCow (p); return;
        }
        const int l = (int) std::floor ((p.y - gy) / lh); if (l < 0 || l >= kLanes) return;
        if (e.mods.isPopupMenu()) { laneMenu (l); return; }
        if (p.x < gx - 4) { if (p.x > kitX - 4) { if (e.mods.isShiftDown()) allKits (! proc.kit909 (l)); else toggleKit (l); } else toggleLane (l); return; }
        const int t = jlimit (0, 15, (int) ((p.x - gx) / sw));
        // erst beim Loslassen entscheiden: kurz geklickt = Schritt festhalten, gezogen = Spur verschieben
        pressLane = l; pressStep = t; shiftStart = shiftOf (l); shifting = false;
    }
    void mouseDrag (const MouseEvent& e) override
    {
        if (draggingCow) moveCow (e.position);
        else if (pressLane >= 0)
        {
            const float dx = e.position.x - e.mouseDownPosition.x; auto* p = proc.apvts.getParameter ("shift" + String (pressLane + 1));
            if (! shifting && std::abs (dx) > 8) { shifting = true; p->beginChangeGesture(); }
            if (shifting) { p->setValueNotifyingHost (p->convertTo0to1 ((float) jlimit (-8, 8, shiftStart + roundToInt (dx / sw)))); proc.dirty = true; tellShift (pressLane); }
        }
        else if (dragMidi && e.getDistanceFromDragStart() > 6)
        {
            dragMidi = false; const auto f = proc.writeMidiClip();
            if (f.existsAsFile()) DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this);
        }
    }
    void mouseUp (const MouseEvent&) override
    {
        if (pressLane >= 0)
        {
            const int l = pressLane, t = pressStep; pressLane = -1;
            if (shifting) proc.apvts.getParameter ("shift" + String (l + 1))->endChangeGesture();
            else { proc.cycleLock (l, t); const char* n[] = { "AUTO", "ALWAYS", "NEVER" }; message (String (graze::kLaneNames[l]) + " " + String (t + 1), n[proc.getLock (l, t)]); }
            shifting = false; repaint(); return;
        }
        if (draggingCow) { proc.apvts.getParameter ("x")->endChangeGesture(); proc.apvts.getParameter ("y")->endChangeGesture(); draggingCow = false; }
    }
    int shiftOf (int l) const { return proc.currentSettings().shift[l]; }
    static String shiftText (int n) { return (n > 0 ? "+" : "") + String (n); }
    void tellShift (int l) { message (String (graze::kLaneNames[l]) + " SHIFT", shiftText (shiftOf (l))); }
    void setShift (int l, int n) { proc.setParam ("shift" + String (l + 1), (float) jlimit (-8, 8, n)); proc.dirty = true; tellShift (l); }
    void mouseMove (const MouseEvent& e) override
    {
        const int l = ! browser && menu < 0 && e.position.x >= nameX - 4 && e.position.x < gx + gw ? (int) std::floor ((e.position.y - gy) / lh) : -1; const int lane = l >= 0 && l < kLanes ? l : -1; const bool name = e.position.x < gx;
        if (lane != hoverLane || name != hoverName) { hoverLane = lane; hoverName = name; setMouseCursor (lane >= 0 && ! name ? MouseCursor::LeftRightResizeCursor : MouseCursor::PointingHandCursor); repaint(); }
    }
    void mouseExit (const MouseEvent&) override { hoverLane = -1; repaint(); }

    void laneMenu (int lane)
    {
        PopupMenu m, notes; m.addSectionHeader (graze::kLaneNames[lane]); const int cur = roundToInt (proc.apvts.getRawParameterValue ("note" + String (lane + 1))->load());
        for (int oct = 0; oct < 11; ++oct)
        {
            PopupMenu sub; for (int n = oct * 12; n < jmin (128, oct * 12 + 12); ++n) sub.addItem (n + 1, MidiMessage::getMidiNoteName (n, true, true, 3) + "  (" + String (n) + ")", true, n == cur);
            notes.addSubMenu ("C" + String (oct - 2) + (oct * 12 == 36 ? "  (Drum Rack)" : ""), sub, true, nullptr, cur / 12 == oct);
        }
        m.addSubMenu ("MIDI note: " + proc.noteName (lane), notes); m.addItem (201, "808 sound", true, ! proc.kit909 (lane)); m.addItem (202, "909 sound", true, proc.kit909 (lane)); m.addItem (207, "All sounds 808"); m.addItem (208, "All sounds 909");
        m.addSeparator(); m.addItem (203, "Shift back to 0", shiftOf (lane) != 0); m.addItem (204, "Release locked steps", hasLocks (lane)); m.addItem (205, "Solo"); m.addItem (206, "All channels on");
        m.showMenuAsync (PopupMenu::Options().withTargetScreenArea (localAreaToGlobal (Rectangle<int> ((int) nameX, (int) (gy + (float) lane * lh), 60, (int) lh))).withParentComponent (&ed), [safe = SafePointer<Screen> (this), lane] (int r) { if (safe && r > 0) safe->choose (lane, r); });
    }
    bool hasLocks (int l) const { for (int t = 0; t < 16; ++t) if (proc.getLock (l, t)) return true; return false; }
    void choose (int lane, int r)
    {
        const String n (lane + 1);
        if (r <= 128) proc.setParam ("note" + n, (float) (r - 1)); else if (r == 201 || r == 202) proc.setParam ("kit" + n, r == 202 ? 1.0f : 0.0f); else if (r == 207 || r == 208) allKits (r == 208); else if (r == 203) setShift (lane, 0);
        else if (r == 204) { for (int t = 0; t < 16; ++t) while (proc.getLock (lane, t)) proc.cycleLock (lane, t); }
        else for (int l = 0; l < kLanes; ++l) proc.setParam ("lane" + String (l + 1), r == 206 || l == lane ? 1.0f : 0.0f);
        repaint();
    }

    GrazeEditor& ed; GrazeProcessor& proc; graze::Pad playing; std::array<graze::Pad, 64> pads; field::Shed shed; Image soil; Strip strips[8]; int nextStrip = 0; float clock = 0; int baked[4] = { -1, -1, -1, -1 }; std::vector<Component*> faders;
    struct { float x = -1, y = 0, face = 1, walk = 0, step = 0; uint32 last = 0; } walker;   // Kuh im Display
    graze::Pos far; float leapt = 0; uint32 leapAt = 0; uint32 eaten[8][8] {}; uint32 msgUntil = 0; String msgA, msgB; int bank = 1, menu = -1; bool browser = false, draggingCow = false, dragMidi = false, shifting = false, hoverName = false; int hoverLane = -1, pressLane = -1, pressStep = 0, shiftStart = 0;
};
