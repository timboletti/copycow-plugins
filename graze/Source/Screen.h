// Display: Weide, Pattern und Presetliste, 960 x 364. Wird nur von Editor.cpp eingebunden.
#pragma once

struct GrazeEditor::Screen : Component, TooltipClient
{
    explicit Screen (GrazeEditor& e) : ed (e), proc (e.proc) { setMouseCursor (MouseCursor::PointingHandCursor); }

    static constexpr int width = 960, height = 364;
    static constexpr float mx = 18, my = 66, mw = 382, mh = 262, gx = 522, gy = 48, gw = 422, gh = 298, nameX = 412, cw = mw / 8, ch = mh / 8, lh = gh / 11, sw = gw / 16;

    void message (const String& a, const String& b) { msgA = a; msgB = b; msgUntil = Time::getMillisecondCounter() + 1600; repaint(); }

    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (3, 3, width - 6, height - 6);
        if (browser) paintBrowser (g); else paintMain (g);
        g.setColour (Colours::black.withAlpha (browser ? 0.2f : 0.26f));
        for (int y = 3; y < height - 3; y += 3) g.fillRect (3, y, width - 6, 1);
    }

    void chip (Graphics& g, float x, float w, const String& t, Colour c = mint)
    {
        g.setColour (violet); g.drawRect (x, 12.0f, w, 23.0f, 1.0f); text (g, t, x + w * 0.5f, 29, c, 19, 1);
    }

    //==========================================================================
    void paintMain (Graphics& g)
    {
        const auto s = proc.liveSettings(); const bool run = proc.playing.load(); const auto step = proc.playStep.load(); const auto now = Time::getMillisecondCounter();
        const graze::Pos cow { proc.cowX.load(), proc.cowY.load() }, beat = run ? graze::Pos { proc.beatX.load(), proc.beatY.load() } : cow;
        playing.make (s, beat);

        text (g, "<", mx, 29, mint, 24); text (g, ">", mx + mw, 29, mint, 24, 2);
        text (g, proc.presetName + (proc.dirty ? " *" : ""), mx + mw * 0.5f, 29, yellow, 22, 1);
        if (now < msgUntil) { text (g, msgA, nameX, 29, rose, 21); text (g, msgB, nameX + 9 + widthOf (pixel (21), msgA), 29, mint, 21); }
        else if (hoverLane >= 0) text (g, hoverName ? "ON / OFF   RIGHT CLICK: MORE" : "DRAG = SHIFT  CLICK = LOCK", nameX, 29, rose, 19);
        else text (g, headline (s), nameX, 29, mint, 21);
        const char* outs[] = { "SOUND", "MIDI", "TR-8S" }; const int o = proc.output(); chip (g, 752, 84, outs[o], o == 0 ? mint : yellow); chip (g, 846, 98, "DRAG MIDI");

        paintMeadow (g, s, cow, beat, now, step, run); paintPattern (g, s, beat, step, run);
        if (menu >= 0) paintMenu (g, s);
    }

    static String headline (const graze::Settings& s, const String& genres)
    {
        StringArray t; if (s.tipsy > 0.03f) t.add ("DRUNK"); if (s.stoned > 0.03f) t.add ("STONED"); if (s.spaced > 0.03f) t.add ("SPACED OUT"); if (s.euclid) t.add ("EUCLID"); return t.isEmpty() ? genres : t.joinIntoString (" + ");
    }
    String headline (const graze::Settings& s) const { return headline (s, blend (s)); }

    // Aus welchen Genres besteht das Feld, das gerade spielt?
    String blend (const graze::Settings& s) const
    {
        int count[graze::kGenres] {}; for (int l = 0; l < kLanes; ++l) ++count[s.corner[graze::Pad::from (playing.i, playing.j, l)]];
        String t; for (int k = 0; k < 3; ++k) { int best = 0; for (int i = 1; i < graze::kGenres; ++i) if (count[i] > count[best]) best = i; if (count[best] == 0) break; if (k) t << " + "; t << graze::kGenreNames[best]; count[best] = 0; }
        return t;
    }

    void paintPattern (Graphics& g, const graze::Settings& s, graze::Pos beat, int64 step, bool run)
    {
        for (int l = 0; l < kLanes; ++l)
        {
            const int n = graze::laneLength (s, beat, l), cur = graze::wrap (step, n); const auto loop = (int64) std::floor ((double) step / s.steps);
            const float top = gy + (float) l * lh; const bool live = s.lane[l], nine = proc.kit909 (l); const Colour off (0xff6f6690);
            text (g, graze::kLaneNames[l], nameX, top + 19, live ? (run && ed.glow[l] > 0.4f ? Colours::white : rose) : off, 18);
            if (! live) { g.setColour (off); g.fillRect (nameX - 1, top + 13, widthOf (pixel (18), graze::kLaneNames[l]) + 2, 1.6f); }
            if (s.shift[l]) text (g, shiftText (s.shift[l]), gx - 33, top + 19, Colours::white, 16, 2);
            text (g, nine ? "909" : "808", gx - 6, top + 19, ! live ? off : nine ? yellow : mint, 16, 2);
            if (l == hoverLane && ! hoverName) { g.setColour (mint.withAlpha (0.10f)); g.fillRect (gx, top + 1, gw, lh - 2); }
            const bool moody = live && s.on && (s.stoned > 0 || s.spaced > 0); const int64 round = run ? step - cur : 0;
            for (int t = 0; t < 16; ++t)
            {
                const auto o = graze::cellAt (s, playing, beat, l, t, run ? loop : 0);
                const Rectangle<float> r (gx + (float) t * sw + 1.5f, top + 2.5f, sw - 3, lh - 5);
                const bool act = run && t == cur, in = t < n, rests = l == graze::kCrash && run && graze::crashRests (s, t, loop); const float al = (in ? 1.0f : 0.2f) * (live ? 1.0f : 0.3f);
                g.setColour ((act ? Colour (0xff2b1f5c) : t % 4 ? Colour (0xff120e30) : Colour (0xff1f184e)).withMultipliedAlpha (al)); g.fillRect (r);
                const auto bar = r.withTop (r.getBottom() - jlimit (0.15f, 1.0f, o.v / 9.0f) * r.getHeight());
                if (const auto m = moody && in ? graze::hitAt (s, playing, beat, l, round + t) : graze::Hit(); m.gone || m.echo)   // MOOD: gestrichelt = vergessen, tuerkis = Echo
                {
                    if (m.echo) { g.setColour (act ? pink : Colour (0xff1d8f88)); g.fillRect (r.withTop (r.getBottom() - m.velocity * r.getHeight())); }
                    else { Path p, q; p.addRectangle (bar.reduced (0.5f)); const float dash[] = { 2.5f, 2.5f }; PathStrokeType (1.2f).createDashedStroke (q, p, dash, 2); g.setColour (Colour (0xff9a6ae8)); g.fillPath (q); }
                }
                else if (o.hit && in)
                {
                    const bool hot = act && live && ! rests; g.setColour ((hot ? pink : Colour (0xff7d49cf)).withMultipliedAlpha (al * (rests ? 0.45f : 1.0f))); g.fillRect (bar);
                    g.setColour ((hot ? Colours::white : mint).withMultipliedAlpha (al * (rests ? 0.45f : 1.0f))); g.fillRect (bar.withHeight (2));
                }
                else if (o.v > 2.0f && ! s.euclid) { g.setColour (Colour (0xff3d2f7a).withMultipliedAlpha (al)); g.drawRect (bar, 1.0f); }
                if (const int k = s.lock[l][t]) { g.setColour (yellow.withMultipliedAlpha (al)); g.drawRect (r, 1.7f); if (k == 2) g.drawLine ({ r.reduced (4).getTopLeft(), r.reduced (4).getBottomRight() }, 1.7f); }
            }
        }
    }

    //==========================================================================
    // Jedes Feld zeigt sein eigenes Pattern: gelb Kick, rosa Snare und Clap, tuerkis Hats, unten Toms und Rim
    // Heu: je Feld drei Stapel, so hoch wie dort gespielt wird. Gelb Kick, rosa Snare, Clap, Rim und Toms, tuerkis Hats und Ride
    struct Stacks { int n[3] {}; };
    static Stacks stacksOf (const graze::Settings& s, const graze::Pad& p, int j)
    {
        static constexpr int family[kLanes] = { 0, 1, 1, 1, 1, 1, 1, 2, 2, 2, 2 }; static constexpr float per[3] = { 1.6f, 2.0f, 2.7f }; int hits[3] {}; Stacks o;
        for (int l = 0; l < kLanes; ++l) if (s.lane[l] && l != graze::kCrash && s.density[l] > 0.03f) for (int t = 0; t < s.steps; ++t) if (const double v = p.v[l][t]; v > 0.6 && v >= graze::limit (j, s.density[l])) ++hits[family[l]];
        for (int f = 0; f < 3; ++f) o.n[f] = jmin (5, (int) std::ceil ((float) hits[f] / per[f]));
        return o;
    }
    void drawStacks (Graphics& g, float x, float y, const Stacks& k, const float* hot) const   // hot: 0 bis 1 je Stapel, nullptr = liegt still
    {
        const Colour calm[] = { Colour (0xffa8842a), Colour (0xffa83a72), Colour (0xff188a86) }, bright[] = { yellow, rose, Colour (0xff2df5d0) };
        for (int f = 0; f < 3; ++f) for (int h = 0; h < k.n[f]; ++h)
        {
            const float X = x + 4 + (float) f * 14, Y = y + ch - 7.5f - (float) h * 5.4f; g.setColour (hot ? bright[f].interpolatedWith (Colours::white, hot[f]) : calm[f]); g.fillRect (X, Y, 12.0f, 4.4f);
            g.setColour (dark.withAlpha (0.5f)); g.fillRect (X + 3 + (float) (h % 2) * 2, Y + 1, 1.0f, 2.4f); g.fillRect (X + 8 - (float) (h % 2), Y + 1, 1.0f, 2.4f);
        }
    }
    void bakeHay (const graze::Settings& s)
    {
        std::array<float, 4 + 2 * kLanes + 1> key {}; for (int i = 0; i < 4; ++i) key[(size_t) i] = (float) s.corner[i]; for (int l = 0; l < kLanes; ++l) { key[(size_t) (4 + l)] = s.density[l]; key[(size_t) (4 + kLanes + l)] = s.lane[l] ? 1.0f : 0.0f; } key.back() = (float) s.steps;
        if (hay.isValid() && key == hayKey) return;
        hayKey = key; hay = Image (Image::ARGB, (int) (mw * 2), (int) (mh * 2), true); Graphics g (hay); g.addTransform (AffineTransform::scale (2.0f)); graze::Pad p;
        for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i)
        {
            const float x = (float) i * cw, y = (float) j * ch; const bool border = i == 3 || i == 4 || j == 3 || j == 4; p.make (s.corner, i, j);
            g.setColour (Colour (border ? 0xff120e30 : 0xff1a1442)); g.fillRect (x + 1, y + 1, cw - 2, ch - 2); drawStacks (g, x, y, stacksOf (s, p, j), nullptr);
        }
    }

    void bakeMeadow (const graze::Settings& s)
    {
        if (meadow.isValid() && std::equal (s.corner, s.corner + 4, baked)) return;
        std::copy (s.corner, s.corner + 4, baked); meadow = Image (Image::ARGB, (int) (mw * 2), (int) (mh * 2), true); Graphics g (meadow); g.addTransform (AffineTransform::scale (2.0f)); graze::Pad p;
        const int rows[4][2] = { { 0, 0 }, { 1, 6 }, { 7, 8 }, { 2, 5 } };
        for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i)
        {
            const float x = (float) i * cw, y = (float) j * ch, k = (float) j / 7.0f; const bool border = i == 3 || i == 4 || j == 3 || j == 4; p.make (s.corner, i, j);
            g.setColour (border ? Colour ((uint8) (30 + k * 16), (uint8) (24 + k * 12), (uint8) (72 + k * 26)) : Colour ((uint8) (46 + k * 38), (uint8) (28 + k * 16), (uint8) (92 + k * 48))); g.fillRect (x + 1, y + 1, cw - 2, ch - 2);
            for (int r = 0; r < 4; ++r) for (int t = 0; t < 16; ++t)
                if (const double v = jmax (p.v[rows[r][0]][t], p.v[rows[r][1]][t]); v > 0.6 && v >= graze::limit (j, 0.5))
                { g.setColour ((r == 0 ? yellow : r == 1 ? rose : Colour (0xff2df5d0)).withAlpha (r == 3 ? 0.55f : 0.78f)); g.fillRect (x + 4 + (float) t * (cw - 8) / 16, y + 5 + (float) r * 6, 1.8f, 4.0f); }
        }
    }

    Point<float> at (graze::Pos q) const { if (proc.cows == 0) return { mx + jlimit (0.02f, 0.98f, q.x) * mw, my + jlimit (0.03f, 0.97f, q.y) * mh }; return { mx + jlimit (0.07f, 0.93f, q.x) * mw, my + jlimit (0.2f, 0.985f, q.y + 0.10f) * mh }; }

    void paintMeadow (Graphics& g, const graze::Settings& s, graze::Pos cow, graze::Pos beat, uint32 now, int64 step, bool run)
    {
        const int ci = graze::Pad::padIndex (beat.x), cj = graze::Pad::padIndex (beat.y), ti = graze::Pad::padIndex (cow.x), tj = graze::Pad::padIndex (cow.y); eaten[ci][cj] = now;
        if (s.euclid) paintRings (g, s, beat, step, run);
        else
        {
            const bool cows = proc.cows != 0; if (cows) bakeMeadow (s); else bakeHay (proc.currentSettings()); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (1.0f); g.drawImage (cows ? meadow : hay, Rectangle<float> (mx, my, mw, mh));
            for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j)
            {
                const Rectangle<float> r (mx + (float) i * cw + 1, my + (float) j * ch + 1, cw - 2, ch - 2); const float e = eaten[i][j] == 0 ? 0.0f : jlimit (0.0f, 1.0f, 1.0f - (float) (now - eaten[i][j]) / 6000.0f);
                if (! cows && i == ci && j == cj)
                {
                    float hot[3] {}; if (run) { hot[0] = ed.glow[0]; for (int l = 1; l < 7; ++l) hot[1] = jmax (hot[1], ed.glow[l]); for (int l = 7; l < kLanes; ++l) hot[2] = jmax (hot[2], ed.glow[l]); }
                    g.setColour (Colour (0xff3a2470)); g.fillRect (r); drawStacks (g, r.getX() - 1, r.getY() - 1, stacksOf (s, playing, cj), hot); g.setColour (yellow); g.drawRect (r, 2.0f);
                }
                else if (i == ci && j == cj) { g.setColour (Colour (0xffb45cff).withAlpha (0.42f + 0.33f * (run ? jmin (1.0f, ed.glow[0]) : 0.0f))); g.fillRect (r); g.setColour (yellow); g.drawRect (r, 2.0f); }   // spielt gerade
                else { if (cows && e > 0) { g.setColour (dark.withAlpha (0.55f * e)); g.fillRect (r); } if (i == ti && j == tj) { g.setColour (yellow.withAlpha (0.6f)); g.drawRect (r, 1.0f); } }                       // kommt als naechstes
            }
            for (int n = 0; n < 4; ++n) drawCorner (g, n, graze::kGenreNames[s.corner[n]], menu == n);
        }
        if (s.drunk)
        {
            const auto dry = proc.currentSettings(); const auto home = at ({ dry.x, dry.y }); const float rx = jmax (8.0f, dry.range * 0.6f * mw * (1.4f + 0.6f * dry.roam)), ry = jmax (8.0f, dry.range * 0.6f * mh * (1.4f + 0.6f * dry.roam));
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (Rectangle<float> (mx, my, mw, mh).toNearestInt());
            Path zone; zone.addEllipse (home.x - rx, home.y - ry, 2 * rx, 2 * ry); const float dash[] = { 5, 5 }; Path dashed; PathStrokeType (1.4f).createDashedStroke (dashed, zone, dash, 2); g.setColour (yellow.withAlpha (0.75f)); g.fillPath (dashed);
            const double rate = graze::wanderRate (s), from = run ? proc.cowPhase.load() : 0.0, q0 = run ? proc.cowPpq.load() : 0.0; Point<float> last;
            for (int i = 0; i <= 96; ++i)
            {
                const double q = i * 16.0 / 96.0; const auto p = at (graze::cowAt (s, s.loop > 0 ? graze::loopPpq (s, q0 + q) * rate : from + q * rate));
                if (i) { g.setColour (pink.withAlpha (0.8f * (1.0f - (float) i / 110.0f))); g.drawLine ({ last, p }, 1.8f); } last = p;
            }
        }
        if (proc.cows != 0) paintCow (g, s, cow, now, run);
        else { const auto q = at (cow); Path d; d.addQuadrilateral (q.x, q.y - 7, q.x + 7, q.y, q.x, q.y + 7, q.x - 7, q.y); g.setColour (s.drunk ? pink : Colours::white); g.fillPath (d); g.setColour (dark); g.strokePath (d, PathStrokeType (2)); }
        paintView (g);
    }
    // Ansicht wie bei HAY-WIRE: Kuhkopf oder Heustapel, das Gewaehlte leuchtet
    void paintView (Graphics& g) const
    {
        static const char* face[] = { ".1.......1.", ".11.....11.", "11111111111", "..1.111.1..", "..1111111..", "...11111...", "..2222222..", "..22.2.22..", "...22222..." };
        for (int i = 0; i < 2; ++i)
        {
            const bool on = (i == 0) == (proc.cows != 0); const float x = mx + mw * 0.5f - 26.5f + 27.0f * (float) i, y = my + mh + 3; g.setColour (Colour (on ? 0xff5b2f9c : 0xff1b1546)); g.fillRect (x, y, 26.0f, 23.0f); const Colour a = on ? Colours::white : Colour (0xff9d8fdc), b = on ? rose : a;
            if (i == 0) { for (int r = 0; r < 9; ++r) for (int c = 0; c < 11; ++c) if (const char z = face[r][c]; z != '.') { g.setColour (z == '2' ? b : a); g.fillRect (x + 3.65f + (float) c * 1.7f, y + 3.9f + (float) r * 1.7f, 1.75f, 1.75f); } }
            else { const int high[] = { 2, 4, 3 }; const Colour tint[] = { yellow, rose, Colour (0xff2df5d0) }; for (int k = 0; k < 3; ++k) for (int h = 0; h < high[k]; ++h) { g.setColour (on ? tint[k] : a); g.fillRect (x + 4 + (float) k * 6.5f, y + 16.5f - (float) h * 4, 5.0f, 3.0f); } }
        }
    }
    Rectangle<float> viewBox() const { return { mx + mw * 0.5f - 27, my + mh + 2, 55, 25 }; }

    String getTooltip() override
    {
        const auto p = getMouseXYRelative().toFloat(); const bool euclid = proc.currentSettings().euclid; if (isMouseButtonDown()) return {};
        if (browser) return p.y < 40 && p.x > 820 ? "Back to the meadow." : p.x < 124 ? "Pick a group." : "Click a name to load it.";
        if (menu >= 0) return {};
        if (viewBox().contains (p)) return p.x < mx + mw * 0.5f ? "Shows the cow and the patterns. The sound stays the same." : "No cow: the haystacks show how much each field plays. The sound stays the same.";
        if (! euclid) for (int n = 0; n < 4; ++n) if (cornerBox (n).contains (p)) return "Click to choose the genre for this corner of the meadow.";
        if (p.y < 40) return p.x < mx + 26 ? "Previous preset." : p.x < mx + mw - 26 ? "Click to open the preset list." : p.x < mx + mw + 10 ? "Next preset." : p.x >= 752 && p.x < 840 ? "SOUND: built-in drums plus MIDI. MIDI: notes only. TR-8S: notes for the Roland on channel 10." : p.x >= 846 ? "Drag it into a clip slot to get four bars as MIDI." : "";
        if (p.x < mx + mw + 6) return euclid ? "Drag to change the rings: left and right turns them, up and down makes some of them shorter." : "Drag across the fields. Each one plays its own beat, further down is busier. Corners set the genres.";
        if (p.y < gy || p.y > gy + gh) return {};
        if (p.x < gx - 32) return "Click: this sound on or off. Right-click: MIDI note, solo and more.";
        if (p.x < gx) return "Click to switch this sound between 808 and 909. Hold Shift to switch all sounds.";
        return "Click a step: always on, always off, back to auto. Drag sideways to shift the whole row.";
    }

    void paintRings (Graphics& g, const graze::Settings& s, graze::Pos beat, int64 step, bool run)
    {
        for (int i = 0; i < 8; ++i) for (int j = 0; j < 8; ++j) { g.setColour (Colour (0xff140e34)); g.fillRect (mx + (float) i * cw + 1, my + (float) j * ch + 1, cw - 2, ch - 2); }
        const float ox = mx + mw / 2, oy = my + mh / 2;
        for (int l = 0; l < kLanes; ++l)
        {
            const int n = graze::laneLength (s, beat, l); const float R = 124.0f - (float) l * 10.4f; g.setColour (Colour (0xff4c3b96)); g.drawEllipse (ox - R, oy - R, 2 * R, 2 * R, 1.0f);
            for (int t = 0; t < n; ++t)
            {
                const auto o = graze::cellAt (s, playing, beat, l, t, run ? (int64) std::floor ((double) step / s.steps) : 0); if (! o.hit) continue;
                const float an = (float) t / (float) n * MathConstants<float>::twoPi - MathConstants<float>::halfPi; const bool act = run && t == graze::wrap (step, n); const float d = act ? 4.8f : 3.2f;
                g.setColour ((act && s.lane[l] ? pink : mint).withMultipliedAlpha (s.lane[l] ? 1.0f : 0.25f)); g.fillEllipse (ox + std::cos (an) * R - d, oy + std::sin (an) * R - d, 2 * d, 2 * d);
            }
        }
    }

    // Laeuft, wenn sie sich bewegt, und frisst, wenn sie steht. Bei jeder Kick geht das Maul auf.
    void paintCow (Graphics& g, const graze::Settings& s, graze::Pos cow, uint32 now, bool run)
    {
        auto& w = walker; const auto spot = at (cow); const float kx = spot.x, foot = spot.y;
        const float dt = w.last == 0 ? 0.0f : jlimit (0.0f, 0.1f, (float) (now - w.last) / 1000.0f); w.last = now;
        if (w.x < 0) { w.x = kx; w.y = foot; }
        const float dx = kx - w.x, dy = foot - w.y, speed = dt > 0 ? std::sqrt (dx * dx + dy * dy) / dt : 0.0f; w.x = kx; w.y = foot;
        const bool moving = speed > 1.5f; auto glide = [dt] (float& v, float to, float seconds) { v += (to - v) * jmin (1.0f, dt / seconds); };
        glide (w.walk, moving ? jlimit (0.35f, 1.0f, speed / 40.0f) : 0.0f, 0.15f); glide (w.graze, moving || draggingCow || s.drunk ? 0.0f : 1.0f, 0.35f);
        if (std::abs (dx) > 0.12f) w.face = dx > 0 ? 1.0f : -1.0f; w.step += dt * jlimit (4.0f, 16.0f, 4 + speed * 0.12f) * (moving ? 1.0f : 0.0f);

        const float t = (float) (now % 1000000) / 1000.0f, z = 0.42f; const float wobble = jmax (s.tipsy, s.drunk ? s.roam : 0.0f); const bool tipsy = wobble > 0.35f;
        const float lean = run ? std::sin (t * 2.3f) * 0.2f * wobble : 0.0f;
        const float rx = 46 * z, ry = 11 * z; g.setColour (dark.withAlpha (0.55f)); g.fillEllipse (kx - rx * 1.15f, foot - ry * 1.3f, rx * 2.3f, ry * 2.6f);
        g.setColour (s.drunk ? pink : Colour (0xff9a8fd0)); g.drawEllipse (kx - rx, foot - ry, rx * 2, ry * 2, 1.8f);   // pink = WANDER ist an
        CowPose o; o.time = t; o.step = w.step; o.walk = w.walk; o.graze = w.graze; o.sing = run ? jmin (1.0f, ed.glow[0] * 1.2f) : 0.0f; o.tipsy = tipsy; o.stoned = s.stoned; o.blink = std::fmod (t * 0.7f, 3.0f) < 0.1f; o.col = Colour (0xffc9b3ff); o.fill = Colour (0xff2a1a55);
        { Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (lean).scaled (w.face * z, z).translated (kx - w.face * 5 * z, foot)); drawCow (g, o); }
        if (s.spaced > 0.03f) for (int k = 0; k < 6; ++k)   // Sterne kreisen um sie
        {
            const float a = (run ? t * 0.9f : 0.0f) + (float) k * 1.047f, X = kx + std::cos (a) * 30, Y = foot - 20 + std::sin (a) * 9; g.setColour ((k % 2 ? yellow : mint).withAlpha (jmin (1.0f, 0.3f + s.spaced) * (0.6f + 0.4f * std::sin ((run ? t * 5 : 0.0f) + (float) k * 2)))); g.fillRect (X - 1, Y - 3, 2.0f, 6.0f); g.fillRect (X - 3, Y - 1, 6.0f, 2.0f);
        }
        if (tipsy && run && std::fmod (t, 7.0f) < 0.9f)   // Schluckauf
        {
            const float X = jlimit (mx + 20, mx + mw - 20, kx + w.face * 44 * z), Y = jmax (my + 16, foot - 84 * z); g.setColour (cream); g.fillRoundedRectangle (X - 17, Y - 13, 34, 17, 5); text (g, "HIC", X, Y, dark, 17, 1);
        }
    }

    //==========================================================================
    Rectangle<float> cornerBox (int n) const { const float w = 96; return { n % 2 ? mx + mw - w : mx, n > 1 ? my + mh + 3 : my - 24, w, 21 }; }
    Rectangle<float> menuBox() const { const float w = 212, h = 202; return { menu % 2 ? mx + mw - w : mx, menu > 1 ? my + mh - h : my, w, h }; }
    void drawCorner (Graphics& g, int n, const String& name, bool open)
    {
        const auto b = cornerBox (n); g.setColour (open ? pink : Colour (0xff1b1546)); g.fillRect (b); g.setColour (open ? pink : violet); g.drawRect (b, 1.0f); text (g, name, b.getX() + 7, b.getY() + 16, open ? dark : Colour (0xffe9e2ff), 18);
        const float x = b.getRight() - 12, y = b.getY() + 9; Path p; p.addTriangle (x - 4, y, x + 4, y, x, y + 5); g.setColour (open ? dark : mint); g.fillPath (p);
    }
    void paintMenu (Graphics& g, const graze::Settings& s)
    {
        const auto b = menuBox(); g.setColour (Colour (0xff120e30)); g.fillRect (b); g.setColour (pink); g.drawRect (b, 1.5f);
        for (int i = 0; i < graze::kGenres; ++i)
        {
            const Rectangle<float> r (b.getX() + 5 + (i > 7 ? 102.0f : 0.0f), b.getY() + 5 + (float) (i % 8) * 24, 98, 22); const bool on = i == s.corner[menu];
            if (on) { g.setColour (pink); g.fillRect (r); } text (g, graze::kGenreNames[i], r.getX() + 8, r.getY() + 17, on ? dark : mint, 20);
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
            const float y = 44.0f + (float) i * 22; if (i == bank) { g.setColour (Colour (0xff5b2f9c)); g.fillRect (12.0f, y, 104.0f, 21.0f); }
            text (g, graze::kBanks[i], 18, y + 16, i == bank ? Colours::white : rose, 19);
        }
        for (int i = graze::kBankStart[bank]; i < graze::kBankStart[bank + 1]; ++i)
        {
            const int q = (i - graze::kBankStart[bank]) / 3, k = (i - graze::kBankStart[bank]) % 3; const float x = 132 + (float) k * 272, y = 44 + (float) q * 30.8f; const auto& p = graze::kPresets[i]; const bool on = proc.presetName == p.name;
            if (on) { g.setColour (pink); g.fillRect (x, y, 266.0f, 28.0f); }
            text (g, p.name, x + 6, y + 20, on ? dark : mint, 20); if (p.kit909) text (g, "909", x + 260, y + 19, on ? dark : Colour (0xff6a5bb0), 15, 2); else text (g, "808", x + 260, y + 19, on ? dark : Colour (0xff6a5bb0), 15, 2);
        }
    }

    //==========================================================================
    void moveCow (Point<float> p) { proc.apvts.getParameter ("x")->setValueNotifyingHost (jlimit (0.0f, 1.0f, (p.x - mx) / mw)); proc.apvts.getParameter ("y")->setValueNotifyingHost (jlimit (0.0f, 1.0f, (p.y - my) / mh)); proc.dirty = true; }

    void mouseDown (const MouseEvent& e) override
    {
        const auto p = e.position; draggingCow = dragMidi = false;
        if (browser)
        {
            if (p.y < 40) { if (p.x > 820) browser = false; repaint(); return; }
            if (p.x < 124) bank = jlimit (0, graze::kNumBanks - 1, (int) ((p.y - 44) / 22));
            else { const int c = (int) ((p.x - 132) / 272), q = (int) ((p.y - 44) / 30.8f); const int i = graze::kBankStart[bank] + q * 3 + c; if (p.x >= 132 && p.y >= 44 && c < 3 && i < graze::kBankStart[bank + 1]) proc.loadPreset (i); }
            repaint(); return;
        }
        const bool euclid = proc.currentSettings().euclid;
        if (menu >= 0)
        {
            const auto b = menuBox(); const char* where[] = { "TOP LEFT", "TOP RIGHT", "BOTTOM LEFT", "BOTTOM RIGHT" };
            if (b.contains (p)) { const int i = (p.x > b.getCentreX() ? 8 : 0) + jlimit (0, 7, (int) ((p.y - b.getY() - 5) / 24)); proc.setParam ("corner" + String (menu + 1), (float) i); proc.dirty = true; message (where[menu], graze::kGenreNames[i]); }
            menu = -1; repaint(); return;
        }
        if (! euclid) for (int n = 0; n < 4; ++n) if (cornerBox (n).expanded (3).contains (p)) { menu = n; repaint(); return; }
        if (viewBox().contains (p)) { ed.setCows (p.x < mx + mw * 0.5f); repaint(); return; }
        if (p.y < 40)
        {
            if (p.x < mx + 26) proc.loadPreset (proc.presetIndex - 1);
            else if (p.x > mx + mw - 26 && p.x < mx + mw + 10) proc.loadPreset (proc.presetIndex + 1);
            else if (p.x < mx + mw) { bank = graze::kPresets[proc.presetIndex].bank; browser = true; }
            else if (p.x >= 752 && p.x < 840) { const int o = (proc.output() + 1) % 3; proc.setParam ("out", (float) o); const char* t[] = { "SOUND + MIDI", "MIDI ONLY", "TR-8S, CHANNEL 10" }; message ("OUT", t[o]); }
            else if (p.x >= 846) { dragMidi = true; message ("DRAG MIDI", "INTO A CLIP SLOT"); }
            repaint(); return;
        }
        if (p.x < mx + mw + 6)
        {
            draggingCow = true; proc.apvts.getParameter ("x")->beginChangeGesture(); proc.apvts.getParameter ("y")->beginChangeGesture(); moveCow (p); return;
        }
        const int l = (int) std::floor ((p.y - gy) / lh); if (l < 0 || l >= kLanes) return;
        if (e.mods.isPopupMenu()) { laneMenu (l); return; }
        if (p.x < gx) { if (p.x > gx - 32) { if (e.mods.isShiftDown()) allKits (! proc.kit909 (l)); else toggleKit (l); } else toggleLane (l); return; }
        const int t = (int) ((p.x - gx) / sw);
        // erst beim Loslassen entscheiden: kurz geklickt = Schritt festhalten, gezogen = Spur verschieben
        if (t < 16) { pressLane = l; pressStep = t; shiftStart = shiftOf (l); shifting = false; }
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
            else { proc.cycleLock (l, t); const char* n[] = { "AUTO", "LOCK ON", "LOCK OFF" }; message (String (graze::kLaneNames[l]) + " " + String (t + 1), n[proc.getLock (l, t)]); }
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

    GrazeEditor& ed; GrazeProcessor& proc; graze::Pad playing; Image meadow, hay; std::array<float, 4 + 2 * kLanes + 1> hayKey {}; int baked[4] = { -1, -1, -1, -1 };
    struct { float x = -1, y = 0, face = 1, walk = 0, graze = 1, step = 0; uint32 last = 0; } walker;   // Kuh im Display
    uint32 eaten[8][8] {}; uint32 msgUntil = 0; String msgA, msgB; int bank = 1, menu = -1; bool browser = false, draggingCow = false, dragMidi = false, shifting = false, hoverName = false; int hoverLane = -1, pressLane = -1, pressStep = 0, shiftStart = 0;
};
