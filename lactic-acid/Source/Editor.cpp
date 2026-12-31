#include "Editor.h"
using namespace cowui;
using namespace acid;

namespace
{
constexpr float pi = MathConstants<float>::pi, tau = 2 * pi;
const Colour charColour[6] = { Colour (0xffffe21f), Colour (0xffffd9a0), Colour (0xffb4f55a), Colour (0xff6fa4ff), Colour (0xffdcdcec), Colour (0xff86f0dc) };
const char* const charNote[6] = { "THE CLASSIC", "ROUND WITH SUB", "WILD AND SCREAMING", "DIRTY AND OVERDRIVEN", "DIGITAL AND CRUNCHY", "CLEAR AND BRIGHT" };
const char* const charTip[6] = { "The classic acid box: nasal, clean, squelchy.", "Rounder and darker, with a sub bass underneath.", "Wild: screams early, short and snappy notes.", "Dirty: overdriven from the start, with a little sub.", "Digital: grainy and crunchy, the filter moves in steps.", "Clear: an open filter that lets the highs through, long and clean." };
const char* const typeTip[3] = { "Soft and round, like a tube amp.", "Hard and nasty in the highs, the bass stays tight.", "Folds the wave over: metallic, talking, strange." };
const char* const styleTip[5] = { "Lots of root notes, octave jumps, very Chicago.", "Rolling 16ths that leave room for the kick.", "Eight steps ask, eight steps answer.", "A tiny melody that circles against the beat.", "Big leaps, everything goes." };
const char* const mixed[8] = { "SOBER", "DRUNK", "STONED", "CROSSFADED", "SPACED OUT", "LOST IN SPACE", "HIGH ORBIT", "TOTALLY GONE" };
// Bild: linke Spalte, Zellenbreite, Boden, Stufenhoehe, Unterkante der Schrittnummern
constexpr float X0 = 84, CW = 63.8f, GY = 264, ST = 12.9f, NB = 53; constexpr float CX (int i) { return X0 + CW * (float) i + 30.6f; } constexpr float TY (float n) { return 246 - n * ST; }
float mix (float a, float b, float k) { return a + (b - a) * k; }
String percent (float v) { return v < .01f ? String ("OFF") : String (roundToInt (v * 100)) + "%"; }
}

//==============================================================================
// Kuh aus Leuchtpunkten, 80 x 100, nur Striche. Jeder Regler zieht an einem Teil des Gesichts
struct AcidEditor::Cow : Component, TooltipClient
{
    explicit Cow (AcidEditor& e) : ed (e), proc (e.acid) { setTitle ("Moo"); setMouseCursor (MouseCursor::PointingHandCursor); setOpaque (true); }
    String getTooltip() override { return "Shows what you turn and pulls faces with the sound. Hold it and it moos."; }
    void mouseDown (const MouseEvent&) override { proc.setParam ("moo", 1); } void mouseUp (const MouseEvent&) override { proc.setParam ("moo", 0); }
    void message (const String& a, const String& b) { msgA = a; msgB = b; until = Time::getMillisecondCounter() + 1700; }

    void tick (float dt, float hit, float zap)
    {
        const auto t = proc.tone(); const auto q = proc.play(); auto l = [&] (int k) { return proc.live (k); }; const float want[] = { l (Cutoff), l (Reso), l (Env), l (Decay), l (Punch), l (Drive), l (Mutate), l (Swing), t.square ? 1.0f : 0.0f }; for (int i = 0; i < 9; ++i) k[i] += (want[i] - k[i]) * (1 - std::exp (-dt * 12));
        time += dt; ev = jmax (hit, ev - dt * mix (7, 1.6f, k[3])); pop = jmax (0.0f, pop - dt * 3); moo += ((t.moo ? 1.0f : 0.0f) - moo) * jmin (1.0f, dt * 11); if (t.character != last) { last = t.character; pop = 1; } draw (t, q, zap); repaint();
    }
    void paint (Graphics& g) override
    {
        g.setOpacity (1); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); g.drawImage (out, getLocalBounds().toFloat());
        if (showing()) { g.setColour (charColour[jlimit (0, 5, last)]); for (int i = 0; i < 2; ++i) { const auto& s = i ? msgB : msgA; float z = i ? 32.0f : 26.0f; if (widthOf (pixel (z), s) > 228) z *= 228 / widthOf (pixel (z), s); text (g, s, 120, i ? 288.0f : 257.0f, charColour[jlimit (0, 5, last)], z, 1); } }
    }

private:
    bool showing() const { return Time::getMillisecondCounter() < until && moo < .3f; }
    void draw (const Tone& t, const Play& q, float zap)
    {
        const float cut = k[0], res = k[1], env = k[2], dec = k[3], acc = k[4], drv = k[5], ferm = k[6], swing = k[7], sq = k[8], bend = ev * env, z = zap * acc, R = jmax (0.0f, res - .45f) / .55f, jit = jmax (0.0f, drv - .35f) * 3 * (.3f + ev), dz = q.drunk * 2; const int ch = t.character; const bool D1 = q.mood() & 1, D2 = q.mood() & 2, D4 = q.mood() & 4;
        Image low (Image::ARGB, 80, 100, true);
        {
            Graphics g (low); g.addTransform (AffineTransform::scale (1 / 3.0f)); g.setColour (Colours::white);
            {
                Graphics::ScopedSaveState save (g); auto tr = AffineTransform::rotation (std::sin (time * 2.6f) * swing * .3f); const float big = 2.02f + std::sin (pop * pi) * .2f; tr = tr.scaled (big, big); if (D1) tr = tr.rotated (std::sin (time * 1.8f) * .16f * dz); tr = tr.translated (120, 134 + (D4 ? std::sin (time * 1.5f) * 6 - 2 : 0));
                // RESO wellt, ENV streckt, MUTATE laesst es herunterlaufen, DRIVE rauscht
                auto W = [&] (float x, float y) { return Point<float> (x * (1 - bend * .16f + z * .1f) + std::sin (y * .09f + time * 2.2f) * R * 5.5f + (jit > 0 ? std::sin (y * 1.7f + time * 60) * jit : 0), y * (1 + bend * .12f) + (y > -10 ? ferm * (y + 10) * .26f * (.4f + .6f * std::sin (x * .17f + 1.4f + time * .5f)) : 0)); };
                const float lw = ch == 1 || ch == 4 ? 4.0f : 2.9f; using Pts = std::vector<Point<float>>; auto L = [&] (const Pts& p, float w, bool shut = false) { Path a; for (size_t i = 0; i < p.size(); ++i) { const auto v = W (p[i].x, p[i].y); if (i) a.lineTo (v); else a.startNewSubPath (v); } if (shut) a.closeSubPath(); g.strokePath (a, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded), tr); };
                auto O = [] (float x, float y, float a, float b, float n = 2) { Pts p; for (int i = 0; i < 48; ++i) { const float w = (float) i / 48 * tau, u = std::cos (w), v = std::sin (w), e = 2 / n; p.emplace_back (x + std::copysign (std::pow (std::abs (u), e), u) * a, y + std::copysign (std::pow (std::abs (v), e), v) * b); } return p; };
                L (O (0, 0, 35, 35), lw, true); for (float d : { -1.0f, 1.0f }) { L ({ { d * 13, -33 }, { d * 20, -38 }, { d * 21, -48 } }, lw); const float e = z * 7 - bend * 4; L ({ { d * 32, -17 }, { d * 42, -24 - e }, { d * 51, -19 - e }, { d * 45, -11 - e * .6f }, { d * 34, -11 } }, lw); }
                // Augen sind Striche: CUTOFF macht sie lang, PUNCH drueckt sie auseinander, SQUARE macht Kaesten
                const float eh = mix (1, 12, cut) * (1 + z * .3f);
                for (float d : { -1.0f, 1.0f })
                {
                    const float x = d * (11 + z * 5), y = -9 + d * ferm * 5 + (D1 ? d * 3.5f * dz : 0);
                    if (D4 && ! D2) { Pts s; for (int i = 0; i < 22; ++i) { const float w = (float) i * .62f + time * 3 * d, r = (float) i * .42f; s.emplace_back (x + std::cos (w) * r, y + std::sin (w) * r); } L (s, 2.2f); }
                    else if (D2) { L ({ { x - 7, y }, { x + 7, y } }, lw); L ({ { x - 4, y + 1 }, { x - 2, y + 4.5f }, { x + 2, y + 4.5f }, { x + 4, y + 1 } }, 2.4f); }
                    else if (D1 && d > 0 && sq < .5f) { L ({ { x - 4, y - 4 }, { x + 4, y + 4 } }, lw); L ({ { x + 4, y - 4 }, { x - 4, y + 4 } }, lw); }
                    else if (sq > .5f) L (O (x, y, 4.5f, jmax (3.0f, eh), 9), lw * .85f, true); else if (cut < .06f) L ({ { x - 5, y }, { x + 5, y } }, lw); else L ({ { x, y - eh }, { x, y + eh } }, lw * 1.35f);
                }
                // Mund: RESO wellt, DRIVE zackt, SLIDES zieht schief, DECAY macht ihn breit und tief
                if (moo > .15f) L (O (0, 15, 9 + moo * 3, 3 + moo * 9), lw, true);
                else { const float w = mix (17, 25, dec); Pts m; for (int i = 0; i < 49; ++i) { const float u = (float) i / 24 - 1; m.emplace_back (u * w, 9 + (1 - u * u) * (mix (7, 14, dec) + bend * 5) - u * q.slides * 6 + std::sin (u * 9 + time * 5) * R * 3.4f + (std::abs (std::fmod ((float) i / 9.6f, 1.0f) - .5f) * 4 - 1) * drv * 5); } L (m, lw * (1 - drv * .3f)); }
            }
            if (D4) for (int j = 0; j < 16; ++j) { const float x = 9 + (float) ((j * 97) % 225), y = 12 + (float) ((j * 61) % 215); if (std::hypot (x - 120, y - 134) < 82) continue; g.setColour (Colours::white.withAlpha (.3f + .7f * std::abs (std::sin (time * 1.4f + (float) j * 2)))); g.fillRect (x, y - 3, 3.0f, 9.0f); g.fillRect (x - 3, y, 9.0f, 3.0f); }
            if (! showing()) { g.setColour (Colours::white); text (g, moo > .5f ? "MOOOO" : kCharNames[ch], 120, 287, Colours::white, 48, 1); }
        }
        std::array<float, 8000> a {}, b {}, tmp {}; { const Image::BitmapData d (low, Image::BitmapData::readOnly); for (int y = 0; y < 100; ++y) for (int x = 0; x < 80; ++x) a[(size_t) (y * 80 + x)] = (float) d.getPixelColour (x, y).getAlpha() / 255; }
        if (ch == 4) for (int y = 0; y < 100; y += 2) for (int x = 0; x < 80; x += 2) { const size_t o = (size_t) (y * 80 + x); const float m = (a[o] + a[o + 1] + a[o + 80] + a[o + 81]) / 4; a[o] = a[o + 1] = a[o + 80] = a[o + 81] = m; }
        // Schein: REVERB macht ihn weit. ECHO legt groessere Umrisse dahinter
        const int r = 1 + roundToInt (proc.live (acid::Reverb) * 4); b = a; for (int pass = 0; pass < 2; ++pass) { auto blur = [r] (const std::array<float, 8000>& in, std::array<float, 8000>& to, bool across) { const int n = across ? 80 : 100, lines = across ? 100 : 80; for (int l = 0; l < lines; ++l) { auto at = [&] (int i) { return (size_t) (across ? l * 80 + i : i * 80 + l); }; float s = 0; for (int i = -r; i < n; ++i) { if (i + r < n) s += in[at (i + r)]; if (i - r - 1 >= 0) s -= in[at (i - r - 1)]; if (i >= 0) to[at (i)] = s / (float) (2 * r + 1); } } }; blur (b, tmp, true); blur (tmp, b, false); }
        const float glow = .5f + proc.live (acid::Reverb) * .9f, ea = proc.live (Echo); if (ea > .02f) for (int j = 1; j < 4; ++j) { const float s = 1 + (float) j * .1f * (.6f + ea), al = ea * .5f / (float) j; for (int y = 0; y < 80; ++y) for (int x = 0; x < 80; ++x) { const int u = roundToInt ((float) (x - 40) / s + 40), v = roundToInt (((float) y - 44.7f) / s + 44.7f); if (u >= 0 && u < 80 && v >= 0 && v < 80) b[(size_t) (y * 80 + x)] += a[(size_t) (v * 80 + u)] * al; } }
        const Colour col = charColour[ch]; const float cr = col.getFloatRed(), cg = col.getFloatGreen(), cb = col.getFloatBlue(); const int flick = (int) (time * 9); Image::BitmapData d (out, Image::BitmapData::writeOnly);
        for (int y = 0; y < 600; ++y) for (int x = 0; x < 480; ++x)
        {
            const int px = x / 6, py = y / 6; float v = a[(size_t) (py * 80 + px)]; if (ch == 3 && (px * 7 + py * 13 + flick) % 11 == 0) v *= .2f; if (ch == 5) v *= .86f + .14f * std::sin ((float) py * .42f + (float) px * .12f - time * 3.2f); const bool gap = x % 6 == 5 || y % 6 == 5; if (y % 6 == 5 || x % 6 == 5) v = 0;
            const float fx = jlimit (0.0f, 79.0f, ((float) x + .5f) / 6 - .5f), fy = jlimit (0.0f, 99.0f, ((float) y + .5f) / 6 - .5f); const int ix = jmin (78, (int) fx), iy = jmin (98, (int) fy); const float ux = fx - (float) ix, uy = fy - (float) iy; const size_t o = (size_t) (iy * 80 + ix); const float gl = ((b[o] * (1 - ux) + b[o + 1] * ux) * (1 - uy) + (b[o + 80] * (1 - ux) + b[o + 81] * ux) * uy) * glow;
            const float s = jmin (1.0f, jmax (gap ? 0.0f : .05f, v > .3f ? .35f + v * .65f : 0.0f) + gl * .75f); auto* p = reinterpret_cast<PixelRGB*> (d.getPixelPointer (x, y)); p->setARGB (255, (uint8) (10 + 245 * jmin (1.0f, s * cr)), (uint8) (8 + 247 * jmin (1.0f, s * cg)), (uint8) (18 + 237 * jmin (1.0f, s * cb)));
        }
    }
    AcidEditor& ed; AcidProcessor& proc; Image out { Image::RGB, 480, 600, true, SoftwareImageType() }; float k[9] { .34f, .72f, .58f, .38f, .7f, .15f }, time = 1.2f, ev = 0, pop = 0, moo = 0; int last = 0; uint32 until = 0; String msgA, msgB;
};
void AcidEditor::say (const String& a, const String& b) { if (cow) cow->message (a, b); }

//==============================================================================
// Das Feld: Tropfen sind Noten, verbundene Tropfen Slides
struct AcidEditor::Stage : Screen
{
    explicit Stage (AcidEditor& e) : Screen (e.acid, 300, 1114), ed (e), proc (e.acid) { cur = shownPattern(); p = proc.pattern (cur); for (int i = 0; i < kSteps; ++i) ys[i] = row (p.t[(size_t) i]); lastMs = Time::getMillisecondCounterHiRes(); }
    using P = Point<float>;
    struct Note { int i, h; float x, y; bool a, s; Colour c; }; struct Ring { float x, y, q; bool echo; double at; }; struct Wave { float x, y, q, a; }; struct Drop { float x, y, w, v, r, q; Colour c; }; struct Bubble { float x, y, r, v, q, p; };

    float row (int n) const { return q.chord ? q.rowOf (q.above0 (n)) : (float) n; }   // mit Akkord sitzen die Tropfen auf dessen Toenen
    int shownPattern() const { return playing && proc.value ("chain") > .5f && running >= 0 ? running : roundToInt (proc.value ("pat")); }
    int toneAt (int i) const { return wrap (base + i, p.P); } float rnd() { return dieRoll.nextFloat(); }
    int owner (int i) const { if (i < 0 || i >= p.R) return -1; if (q.on (p.s[(size_t) i])) return i; int k = i; while (k > 0 && q.held (p, k)) --k; return k != i && q.on (p.s[(size_t) k]) ? k : -1; }
    int tail (int i) const { int h = 0; while (q.held (p, i + 1 + h)) ++h; return i + h; }
    // Verlauf des Slides: kurz = Sprung und dann flach, lang = haengt nach und kommt spaet an
    float bend (float u) const { const float k = 9 - 12.6f * proc.live (SlideTime); return std::abs (k) < .01f ? u : (1 - std::exp (-k * u)) / (1 - std::exp (-k)); }
    int thread (P m) const
    {
        for (int i = 0; i < p.R; ++i) { if (! q.on (p.s[(size_t) i]) || ! q.sld (p.s[(size_t) i])) continue; const int e = tail (i), b = e + 1; if (b >= p.R || ! q.on (p.s[(size_t) b])) continue; const float x0 = CX (e), x1 = CX (b), y0 = TY (row (p.t[(size_t) toneAt (i)])), y1 = TY (row (p.t[(size_t) toneAt (b)])), u = (m.x - x0) / (x1 - x0); if (u > .2f && u < .8f && (std::abs (m.y - mix (y0, y1, bend (u))) < 11 || (u < .35f && m.y > jmin (y0, y1) + 12 && m.y < jmax (y0, y1) - 12))) return i; } return -1;
    }
    int lev (float y) const { return jlimit (0, kTop, roundToInt ((246 - y) / ST)); } int column (float x) const { return (int) std::floor ((x - X0) / CW); }
    String noteName (int n) const { return MidiMessage::getMidiNoteName (q.note (n, p.sh), true, true, 3); } String keyText (int shift) const { return kKeyNames[wrap (q.key + shift, 12)]; }
    void splash (float x, float y, Colour c) { for (int j = 0; j < 9; ++j) drops.push_back ({ x, y, rnd() * tau, 30 + rnd() * 60, 1.5f + rnd() * 3, 1, c }); }
    void say (const String& a, const String& b) { ed.say (a, b); }
    template <typename F> void change (F&& f) { proc.edit (cur, f); p = fit (proc.pattern (cur), q); repaint(); }

    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); dt = (float) jlimit (0.0, .1, (ms - lastMs) / 1000); lastMs = ms; time += dt; playing = proc.running.load(); q = proc.livePlay(); div = kDiv[roundToInt (proc.value ("div"))]; beat = div == 4 ? 4 : 3; const double six = 15000 / proc.bpmNow.load(); if (! playing) { step = -1; running = -1; }
        int a, b, c, d; proc.fifo.prepareToRead (proc.fifo.getNumReady(), a, b, c, d); auto take = [&] (int from, int n) { for (int k = 0; k < n; ++k)
        {
            const auto s = proc.shows[(size_t) (from + k)]; if (s.kind == AcidProcessor::Show::Changed) { for (int j = 0; j < 7; ++j) bubbles.push_back ({ X0 + rnd() * 1020, GY, 2 + rnd() * 5, 40 + rnd() * 50, 1, rnd() * 6 }); continue; }
            running = s.pattern; step = s.i; base = s.base; if (s.ghost >= 0) rings.push_back ({ CX (s.i), TY (row (s.ghost)), 1, false, ms }); if (! s.on) continue; hit = 1; const float y = TY (row (p.t[(size_t) wrap (s.ti, kSteps)])); if (s.acc) { zap = 1; zapAt = s.i; }
            if (s.slide) { pearl = s.i; pearlMs = ms; } const float ea = proc.live (Echo), ra = proc.live (acid::Reverb); const float hop = (float) kEchoSteps[roundToInt (proc.value ("et"))], cells = hop * (float) div / 4; if (ea > .04f) for (int j = 1; j < 4; ++j) rings.push_back ({ X0 + 30.6f + CW * std::fmod ((float) s.i + (q.dir == 1 ? 64 * (float) p.R - cells * (float) j : cells * (float) j), (float) p.R), y, jmin (1.0f, .6f + ea * .8f) * std::pow (.45f + ea * .3f, (float) (j - 1)), true, ms + hop * j * six });
            if (ra > .02f) waves.push_back ({ CX (s.i), y, 1, s.acc ? 1.0f : .7f });
        } }; take (a, b); take (c, d); proc.fifo.finishedRead (b + d);
        const int now = shownPattern(); if (now != cur) cur = now; p = fit (proc.pattern (cur), q); if (! playing) base = 0;
        hit = jmax (0.0f, hit - dt * 5); zap = jmax (0.0f, zap - dt * 4.5f); for (int i = 0; i < kSteps; ++i) { ys[i] += (row (p.t[(size_t) toneAt (i)]) - ys[i]) * (1 - std::exp (-dt * 20)); flash[i] = jmax (0.0f, flash[i] - dt * 2.5f); }
        auto fade = [this] (auto& v, float s) { for (auto& x : v) x.q -= dt * s; v.erase (std::remove_if (v.begin(), v.end(), [] (auto& x) { return x.q <= 0; }), v.end()); }; fade (drops, 2.2f); fade (waves, 1 / (.5f + proc.live (RevTime) * 1.9f)); if (waves.size() > 18) waves.erase (waves.begin(), waves.end() - 18);
        for (auto& r : rings) if (r.at <= ms) r.q -= dt * 1.7f; rings.erase (std::remove_if (rings.begin(), rings.end(), [] (auto& r) { return r.q <= 0; }), rings.end()); if (rings.size() > 90) rings.erase (rings.begin(), rings.end() - 90);
        const float ferm = q.mutate; if (ferm > 0 && rnd() < dt * (2 + ferm * 22)) bubbles.push_back ({ X0 + rnd() * 1020, GY, 1.5f + rnd() * 4.5f, 22 + rnd() * 40, 1, rnd() * 6 }); fade (bubbles, .32f); for (auto& z : bubbles) z.y -= z.v * dt; bubbles.erase (std::remove_if (bubbles.begin(), bubbles.end(), [] (auto& z) { return z.y < 60; }), bubbles.end());
    }

    //==========================================================================
    // Rueckgaengig und wieder vor, fest ganz rechts oben, gespiegelt zu den Presets. Hell: es geht etwas
    static Rectangle<float> turnBox (int i) { return { 1026 + 40 * (float) i, 7, 36, 24 }; } int turnAt (P m) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (m)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        g.setColour (can ? (hover ? mint : purple) : Colour (0xff1d164a)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre()); Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (.4f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void turn (bool forward) { const auto what = forward ? proc.history.redo() : proc.history.undo(); for (auto& f : flash) f = what == "SETTING" ? 1.0f : 0.0f; say (forward ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what == "SETTING" ? String ("YOUR LINE") : what); ed.redraw(); }

    // Aufklapplisten: START und Laenge als 4 x 4 Felder, eine Zeile ist ein Viertel. RESET als Liste
    enum List { NoList, StartList, ResetList, LengthList };
    static void list (Graphics& g, float x, float w, const String& s, bool on, bool open) { chip (g, x, 7, w, 24, s, on || open, mint, 14); Path t; t.addTriangle (x + w - 16, 16, x + w - 6, 16, x + w - 11, 22.5f); g.setColour (on || open ? dark : pale); g.fillPath (t); }
    int cells() const { return drop == ResetList ? 6 : kSteps; } Rectangle<float> dropBox() const { return drop == StartList ? Rectangle<float> (548, 34, 228, 168) : drop == ResetList ? Rectangle<float> (640, 34, 132, 222) : Rectangle<float> (76, 124, 228, 168); }
    Rectangle<float> cell (int i) const { const auto b = dropBox(); return drop == ResetList ? Rectangle<float> (b.getX() + 6, b.getY() + 6 + 35 * (float) i, 120, 33) : Rectangle<float> (b.getX() + 6 + 54.5f * (float) (i % 4), b.getY() + 6 + 39.5f * (float) (i / 4), 52, 37); }
    int cellAt (P m) const { if (drop) for (int i = 0; i < cells(); ++i) if (cell (i).expanded (1.2f).contains (m)) return i; return -1; }
    static String resetName (int r) { return r == 0 ? String ("OFF") : r == 1 ? String ("1 BAR") : String (1 << (r - 1)) + " BARS"; }
    void paintDrop (Graphics& g) const
    {
        const auto b = dropBox(); const int hot = over ? cellAt (mouse) : -1, now = drop == StartList ? q.start : drop == ResetList ? roundToInt (proc.value ("reset")) : p.R - 1; g.setColour (dark.withAlpha (.45f)); g.fillRect (0, 38, 1114, 262); g.setColour (Colour (0xff171040)); g.fillRect (b); g.setColour (mint); g.drawRect (b, 2);
        for (int i = 0; i < cells(); ++i) { const auto r = cell (i); const bool on = i == now, out = drop == StartList && i >= p.R; g.setColour (on ? pink : out ? Colour (0xff120d33) : i == hot ? plum : Colour (0xff0d0a26)); g.fillRect (r); text (g, drop == ResetList ? resetName (i) : String (i + 1), r.getCentreX(), r.getCentreY() + 7.5f, on ? dark : out ? pale.withAlpha (.25f) : drop != ResetList && i % beat == 0 ? yellow : mint, 23, 1); }
    }
    void clickDrop (P m)
    {
        const int i = cellAt (m), what = drop; if (i < 0) { drop = NoList; return; } if (what == StartList && i >= p.R) { say ("ONLY", String (p.R) + " STEPS"); return; } drop = NoList; proc.dirty = true;
        if (what == StartList) { proc.setParam ("start", (float) i); say ("START", "STEP " + String (i + 1)); } else if (what == ResetList) { proc.setParam ("reset", (float) i); say ("RESET", i ? "EVERY " + resetName (i) : String ("OFF")); } else { change ([&] (Pattern& a) { a.R = a.P = i + 1; }); say ("LENGTH", String (i + 1) + (i ? " STEPS" : " STEP")); }
    }

    static void chip (Graphics& g, float x, float y, float w, float h, const String& s, bool on, Colour c = yellow, float room = 0) { g.setColour (on ? c : Colour (0xff1d164a)); g.fillRect (x, y, w, h); text (g, s, x + (w - room) / 2, y + h / 2 + 6, on ? dark : pale, 20, 1); }
    static ColourGradient across (Colour a, Colour b, float x0, float x1) { ColourGradient c (a, x0, 0, b, x1, 0, false); c.addColour (.25, a); c.addColour (.75, b); return c; }
    std::vector<P> path (const Note& a, const Note& b) const { std::vector<P> v; for (int i = 0; i < 33; ++i) { const float u = std::pow ((float) i / 32, 1.5f); v.emplace_back (mix (a.x + (float) a.h * CW, b.x, u), mix (a.y, b.y, bend (u))); } return v; }
    bool joined (const std::vector<Note>& n, size_t k) const { return n[k].s && k + 1 < n.size() && n[k + 1].i == n[k].i + n[k].h + 1; }

    void paintMain (Graphics& g) override
    {
        const float cut = proc.live (Cutoff); const Colour live ((uint8) mix (60, 214, cut), (uint8) 255, (uint8) mix (225, 36, cut)), col = charColour[jlimit (0, 5, roundToInt (proc.value ("char")))]; const double ms = Time::getMillisecondCounterHiRes();
        header (g); for (int i = 0; i < 4; ++i) chip (g, 234 + (float) i * 32, 7, 28, 24, String::charToString ((juce_wchar) ('A' + i)), i == cur, pink); chip (g, 364, 7, 60, 24, "CHAIN", proc.value ("chain") > .5f); chip (g, 432, 7, 62, 24, kDivNames[roundToInt (proc.value ("div"))], div != 4, mint);
        chip (g, 502, 7, 40, 24, "", q.dir != 0, mint); { g.setColour (q.dir ? dark : pale); Path a; if (q.dir) a.addTriangle (508, 19, 517, 13, 517, 25); if (q.dir != 1) a.addTriangle (536, 19, 527, 13, 527, 25); a.addRectangle (q.dir ? 516.0f : 509.0f, 17.5f, q.dir == 1 ? 19.0f : q.dir ? 12.0f : 19.0f, 3.0f); g.fillPath (a); }
        list (g, 548, 86, "START " + String (q.start + 1), q.start > 0, drop == StartList); { const int r = roundToInt (proc.value ("reset")); list (g, 640, 86, r ? "RESET " + String (1 << (r - 1)) : String ("RESET"), r > 0, drop == ResetList); }
        chip (g, 732, 7, 110, 24, {}, clipDrag, mint); text (g, "DRAG MIDI", 795, 25, clipDrag ? dark : pale, 20, 1); g.setColour (clipDrag ? dark : pale); for (int j = 0; j < 6; ++j) g.fillRect (742 + (float) (j % 2) * 5, 12 + (float) (j / 2) * 5, 2.5f, 2.5f);
        const int input = roundToInt (proc.value ("input")); const bool pinned = input == 2 && ! menu; chip (g, 848, 7, 160, 24, pinned ? (q.chord ? String (kKeyNames[q.root]) + "  " + chordName (q.chord, q.root) : String ("PLAY A CHORD")) : String (kKeyNames[q.key]) + "  " + kScale[q.scale].name, menu || (pinned && q.chord), menu ? mint : pink, 14); { Path t; t.addTriangle (990, 16, 1002, 16, 996, 23); g.setColour (menu || (pinned && q.chord) ? dark : pale); g.fillPath (t); } for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over && turnAt (mouse) == i, i ? proc.history.canRedo() : proc.history.canUndo());
        std::vector<Note> N; const int M = q.mood(); const float dr = q.drunk * 2, sp = q.spaced * 2;
        for (int i = 0; i < p.R; ++i) if (q.on (p.s[(size_t) i])) { const bool a = q.acc (p.s[(size_t) i]); const float f = (float) i; N.push_back ({ i, tail (i) - i, CX (i) + dr * 4 * std::sin (time * 2.1f + f * .9f), TY (ys[i]) + dr * 2.5f * std::cos (time * 1.7f + f * 1.3f) - sp * (3 + std::sin (time * 1.2f + f) * 3) - (proc.value ("moo") > .5f ? 10 + std::sin (time * 9 - f * .7f) * 7 : 0), a, q.sld (p.s[(size_t) i]), a ? pink : col }); }
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (80, 38, 1034, 262); g.fillAll (Colour (0xff0d0a26)); for (int i = 0; i < p.R; ++i) { g.setColour (Colour (i == step ? 0xff2a1d63 : i % beat ? 0xff0f0b2b : 0xff17113d)); g.fillRect (X0 + CW * (float) i, 38.0f, CW - 2.5f, 226.0f); }
            if (q.chord) for (int iv = 0; q.rowOf (iv) <= (float) kTop + .01f; ++iv) if (above (q.chord, q.root) >> (iv % 12) & 1) { g.setColour (pink.withAlpha (iv % 12 ? .15f : .26f)); g.fillRect (X0, TY (q.rowOf (iv)) - 5.5f, 1022.0f, 11.0f); text (g, kKeyNames[(q.root + iv) % 12], 1109, TY (q.rowOf (iv)) + 5, rose, 16, 1); }   // Bahnen: diese Toene gibt der Akkord her
            g.setColour (violet.withAlpha (.45f)); for (int n = 0; n <= kTop; n += q.octave()) for (float x = X0; x < 1106; x += 9) g.fillRect (x, TY ((float) n) - .5f, 4.0f, 1.0f);
            if (const float pa = proc.live (Phaser); pa > .01f) veil (g, pa);
            for (auto& w : waves) { const float z = 1 - w.q, R = 14 + std::sqrt (z) * (46 + proc.live (RevTime) * 95), A = jmin (1.0f, proc.live (acid::Reverb) * 1.35f + .12f) * w.a * w.q * w.q; const Colour c = Colours::white; ColourGradient k (c.withAlpha (0.0f), w.x, w.y, c.withAlpha (0.0f), w.x + R, w.y, true); k.addColour (.35, c.withAlpha (0.0f)); k.addColour (.8, c.withAlpha (A * .2f)); k.addColour (.95, c.withAlpha (A * .75f)); g.setGradientFill (k); g.fillEllipse (w.x - R, w.y - R, 2 * R, 2 * R); }
            for (auto& z : bubbles) { g.setColour (live.withAlpha (jmin (1.0f, z.q * 1.6f) * .8f)); g.drawEllipse (z.x + std::sin (time * 2 + z.p) * 5 - z.r, z.y - z.r, 2 * z.r, 2 * z.r, 1.5f); }
            int hv = -1, gi = -1, cutAt = -1; if (over && ! menu && ! drop) { const int k = column (mouse.x); if (mouse.y > NB && mouse.y < 266 && mouse.x >= X0 && k < p.R) { const int o = owner (k); if (o >= 0 && std::abs (mouse.y - TY (row (p.t[(size_t) toneAt (o)]))) < 20) hv = o; else { cutAt = thread (mouse); if (cutAt < 0) gi = k; } } }
            if (gi >= 0) { const int n = lev (mouse.y); Path c, dash; c.addEllipse (CX (gi) - 12, TY ((float) n) - 12, 24, 24); const float ds[] = { 3, 3 }; PathStrokeType (2).createDashedStroke (dash, c, ds, 2); g.setColour (col.withAlpha (.4f)); g.fillPath (dash); text (g, noteName (n), CX (gi), TY ((float) n) + (n > 11 ? 29.0f : -17.0f), pale, 18, 1); }
            drops_ (g, N, hv); for (auto& a : N) if (flash[a.i] > 0) { const float r = 12 + (1 - flash[a.i]) * 18; g.setColour (Colours::white.withAlpha (flash[a.i])); g.drawEllipse (a.x - r, a.y - r, 2 * r, 2 * r, 2); }
            for (auto& r : rings) if (r.at <= ms) { const float al = jlimit (0.0f, 1.0f, r.echo ? r.q * 1.25f : r.q), y = r.y - (M & 4 && ! r.echo ? (1 - r.q) * 16 : 0); if (r.echo) { g.setColour (col.withAlpha (al * .22f)); g.drawEllipse (r.x - 11, y - 11, 22, 22, 9); } g.setColour ((r.echo ? Colour (0xfffff6a8) : M & 4 ? Colour (0xffb79bff) : Colour (0xffff9d3d)).withAlpha (al)); g.drawEllipse (r.x - 11, y - 11, 22, 22, r.echo ? 3.0f : 2.2f); }
            if (cutAt >= 0) { g.setColour (Colours::white); g.drawLine (mouse.x - 6, mouse.y - 9, mouse.x + 6, mouse.y + 9, 2); g.drawLine (mouse.x + 6, mouse.y - 9, mouse.x - 6, mouse.y + 9, 2); }
            for (auto& b : drops) { const float d = (1 - b.q) * b.v * .5f, z = 1 - b.q; g.setColour (b.c.withAlpha (jmin (1.0f, b.q * 1.6f))); g.fillEllipse (b.x + std::cos (b.w) * d - b.r, b.y + std::sin (b.w) * d + z * z * 26 - b.r, 2 * b.r, 2 * b.r); }
            if (zap > 0) for (auto& a : N) if (a.i == zapAt) { g.setColour (pink.withAlpha (jmin (1.0f, zap * 1.5f))); for (int j = 0; j < 7; ++j) { const float w = -pi * (.08f + (float) j * .14f), d = 20 + (1 - zap) * (16 + (float) ((j * 7) % 11)), sy = (1 - zap) * (1 - zap) * 14, r = 1.8f + (float) (j % 3) * .9f * zap; g.fillEllipse (a.x + std::cos (w) * d - r, a.y + std::sin (w) * d + sy - r, 2 * r, 2 * r); } }
            for (int i = 0; i < kSteps; ++i)   // oben: Schrittnummern. Gruener Strich: hier faengt die Melodie von vorn an, wenn TONES und STEPS verschieden sind
            {
                const float x = X0 + CW * (float) i, w = CW - 2.5f; const bool out = i >= p.R, now = i == step; g.setColour (now ? Colours::white : Colour (out ? 0xff0d0a26 : i % beat ? 0xff1a1444 : 0xff2b2068)); g.fillRect (x, 38.0f, w, NB - 38);
                text (g, String (i + 1), x + w / 2, 50.5f, now ? dark : out ? pale.withAlpha (.3f) : i % beat ? pale : yellow, 17, 1); if (! out && p.P != p.R && toneAt (i) == 0) { g.setColour (mint); g.fillRect (x, 38.0f, 4.0f, NB - 38); g.fillRect (x, NB - 2, w, 2.0f); }
            }
            for (int i = 0; i < kSteps; ++i)   // Zeile unten: Tonname, antippen = an oder aus
            {
                const float x = X0 + CW * (float) i, w = CW - 2.5f; const bool out = i >= p.R, on = ! out && q.on (p.s[(size_t) i]), now = i == step; const float al = out ? .25f : 1; g.setColour ((on ? (q.acc (p.s[(size_t) i]) ? pink : col) : Colour (now ? 0xff33205f : i % beat ? 0xff120e30 : 0xff1c1547)).withAlpha (al)); g.fillRect (x, 270.0f, w, 26.0f); if (now) { g.setColour (Colours::white); g.drawRect (x, 270.0f, w, 26.0f, 1.5f); }
                if (on) text (g, noteName (p.t[(size_t) toneAt (i)]), x + w / 2, 289, dark, 20, 1); else if (! out && q.held (p, i)) { g.setColour (col.withAlpha (.55f)); g.fillRect (x - 3, 281.0f, w + 1, 5.0f); }
            }
        }
        const char* keep[2] = { "TONES", "BEAT" }; for (int k = 0; k < 2; ++k) { const bool on = proc.value (k ? "kr" : "kt") > .5f; const float y = k ? 90.0f : 44.0f; g.setColour (on ? yellow : Colour (0xff1d164a)); g.fillRect (8.0f, y, 64.0f, 41.0f); text (g, "KEEP", 40, y + 18, on ? dark : pale, 20, 1); text (g, keep[k], 40, y + 35, on ? dark : pale, 20, 1); }
        { const bool open = drop == LengthList, odd = p.P != p.R, lit = open || p.R < kSteps || odd; g.setColour (lit ? mint : Colour (0xff1d164a)); g.fillRect (8.0f, 136.0f, 64.0f, 39.0f); const Colour c = lit ? dark : pale; text (g, odd ? String (p.P) + " : " + String (p.R) : String (p.R), 40, 154, c, 22, 1); text (g, "STEPS", 34, 170, c, 18, 1); Path t; t.addTriangle (57, 161, 67, 161, 62, 167.5f); g.setColour (c); g.fillPath (t); }   // Laenge, klappt auf
        g.setColour (Colour (p.sh ? 0xff33205f : 0xff1d164a)); g.fillRect (8, 180, 64, 84); text (g, "SHIFT", 40, 199, pale, 20, 1); text (g, keyText (p.sh), 40, 229, p.sh ? yellow : mint, 36, 1); text (g, (p.sh > 0 ? "+" : "") + String (p.sh), 40, 254, pale, 19, 1); g.setColour (pale); g.fillRect (13, 247, 11, 3); g.fillRect (56, 247, 11, 3); g.fillRect (60, 243, 3, 11);
        if (q.chord) { g.setColour (dark.withAlpha (.7f)); g.fillRect (8, 180, 64, 84); }   // SHIFT ruht, der Akkord gibt den Grundton vor
        const bool keys = input == 1; if (keys)   // INPUT auf NOTES: der Sequencer ruht, nur der Presetname bleibt hell
        {
            g.setColour (dark.withAlpha (.74f)); g.fillRect (0, 38, 1114, 262); g.fillRect (228, 0, 784, 38); if (! menu) { text (g, "NOTES", 597, 158, mint, 44, 1); text (g, "YOUR KEYS PLAY THE SYNTH", 597, 186, pale, 20, 1); }
        }
        if (menu) paintMenu (g); if (drop) paintDrop (g); if (! playing && ! keys && ! menu && ! drop) text (g, "PRESS PLAY IN YOUR DAW, OR PLAY SOME KEYS", 597, 60, pale.withAlpha (.75f), 20, 1);
    }
    // PHASER: ein Schleier zieht im Takt durchs Bild. LOW CUT laesst ihn unten auslaufen
    void veil (Graphics& g, float pa) const
    {
        const float px = 80 + (float) (proc.turnNow.load() - std::floor (proc.turnNow.load())) * 1034, low = proc.live (LowCut), yb = 264 - low * 130, w = 210;
        for (int o = -1; o < 2; ++o)
        {
            const float x = px + (float) o * 1034; auto fill = [&] (float al, Rectangle<float> r) { ColourGradient c (Colour (0x002878ff), x - w, 0, Colour (0x00ff3c8c), x + w, 0, false); c.addColour (.3, Colour (90, 60, 255).withAlpha (pa * .34f * al)); c.addColour (.5, Colour (60, 255, 225).withAlpha (pa * .36f * al)); c.addColour (.7, Colour (255, 60, 190).withAlpha (pa * .3f * al)); g.setGradientFill (c); g.fillRect (r); };
            if (x + w < 80 || x - w > 1114) continue; fill (1, { x - w, 38, 2 * w, yb - 38 }); if (low > .01f) for (int j = 0; j < 12; ++j) { const float y = yb + (float) j * 4, h = jmin (4.0f, 264 - y); if (h > 0) fill (std::pow (1 - ((float) j + .5f) / 12, 1.6f), { x - w, y, 2 * w, h }); }
        }
    }
    void drops_ (Graphics& g, const std::vector<Note>& N, int hv) const
    {
        const Note* now = nullptr; for (auto& a : N) if (a.i <= step) now = &a; const bool lit = now && step <= now->i + now->h; auto rad = [&] (const Note& a) { return (a.a ? 17.0f : 12.0f) + (lit && &a == now ? hit * 3.5f : 0) + (hv == a.i ? 1.5f : 0); };
        for (size_t k = 0; k < N.size(); ++k)
        {
            if (! joined (N, k)) continue; const auto &a = N[k], &b = N[k + 1]; const auto Q = path (a, b); const float ra = rad (a) * .84f, rb = rad (b) * .84f, th = jmax (3.0f, 6.5f - std::abs (b.y - a.y) * .02f); std::vector<P> U, V; const int n = (int) Q.size() - 1;
            for (int i = 0; i <= n; ++i) { const P m = Q[(size_t) i], A = Q[(size_t) jmax (0, i - 1)], B = Q[(size_t) jmin (n, i + 1)]; const float l = jmax (.001f, A.getDistanceFrom (B)), da = m.getDistanceFrom (Q[0]), db = m.getDistanceFrom ({ b.x, b.y }), fa = jmax (0.0f, 1 - da / 26), fb = jmax (0.0f, 1 - db / 26), w = th + (ra - th) * fa * fa + (rb - th) * fb * fb; const P v (-(B.y - A.y) / l * w, (B.x - A.x) / l * w); U.push_back (m + v); V.push_back (m - v); }
            Path s; s.startNewSubPath (U[0]); for (auto& u : U) s.lineTo (u); for (auto it = V.rbegin(); it != V.rend(); ++it) s.lineTo (*it); s.closeSubPath(); g.setGradientFill (across (a.c, b.c, Q[0].x, b.x)); g.fillPath (s);
        }
        for (auto& a : N) { const float r = rad (a); const bool on = lit && &a == now; const float s = on ? hit * .22f : 0; g.setColour (on && hit > .35f ? Colours::white : a.c); if (a.h) g.fillRoundedRectangle (a.x - r, a.y - r, (float) a.h * CW + 2 * r, 2 * r, r); else g.fillEllipse (a.x - r * (1 + s), a.y - r * (1 - s), 2 * r * (1 + s), 2 * r * (1 - s)); g.setColour (Colours::white.withAlpha (.6f)); g.fillEllipse (a.x - r * .6f, a.y - r * .55f, r * .48f, r * .3f); }
        // Perle: laeuft genau so lange, wie der Slide braucht
        for (size_t k = 0; k < N.size(); ++k) if (joined (N, k) && N[k + 1].i == pearl) { const float u = (float) ((lastMs - pearlMs) / (slideMs (proc.live (SlideTime)) * 1.5 + 50)); if (u < 0 || u > 1) continue; const auto Q = path (N[k], N[k + 1]); const P m = Q[(size_t) roundToInt (std::pow (u, .5f) * 32)]; g.setColour (Colours::white.withAlpha (.25f)); g.fillEllipse (m.x - 12, m.y - 12, 24, 24); g.setColour (Colours::white); g.fillEllipse (m.x - 6.5f, m.y - 6.5f, 13, 13); }
    }

    //==========================================================================
    // Tonart: kleine Klaviatur und alle Skalen auf einen Blick
    static Rectangle<float> keyRect (int k) { static const int white[7] = { 0, 2, 4, 5, 7, 9, 11 }, blackAt[12] = { 0, 1, 0, 2, 0, 0, 4, 0, 5, 0, 6, 0 }; for (int i = 0; i < 7; ++i) if (white[i] == k) return { 300 + (float) i * 42, 84, 40, 186 }; return { 286 + (float) blackAt[k] * 42, 84, 27, 112 }; }
    static bool isBlack (int k) { return k == 1 || k == 3 || k == 6 || k == 8 || k == 10; } static Rectangle<float> scaleRect (int j) { return { 614 + (float) (j % 2) * 146, 84 + (float) (j / 2) * 47, 140, 41 }; }
    static int keyAt (P m) { for (bool b : { true, false }) for (int k = 0; k < 12; ++k) if (isBlack (k) == b && keyRect (k).contains (m)) return k; return -1; } static int scaleAt (P m) { for (int j = 0; j < kScales; ++j) if (scaleRect (j).contains (m)) return j; return -1; }
    void paintMenu (Graphics& g) const
    {
        g.setColour (dark.withAlpha (.6f)); g.fillRect (0, 38, 1114, 262); g.setColour (Colour (0xff171040)); g.fillRect (280, 42, 638, 248); g.setColour (mint); g.drawRect (280, 42, 638, 248, 2); text (g, "ROOT", 300, 71, rose, 22); text (g, "SCALE", 614, 71, rose, 22); text (g, "X", 898, 71, pale, 24, 1); const int hk = over ? keyAt (mouse) : -1, hj = over ? scaleAt (mouse) : -1;
        for (bool b : { false, true }) for (int k = 0; k < 12; ++k)
        {
            if (isBlack (k) != b) continue; const auto r = keyRect (k); const bool on = k == q.key; bool in = false; for (int i = 0; i < kScale[q.scale].n; ++i) in |= kScale[q.scale].s[i] == wrap (k - q.key, 12); g.setColour (on ? pink : k == hk ? mint : b ? dark : cream); g.fillRect (r); if (b) { g.setColour (Colour (0xff5b46b0)); g.drawRect (r, 1.5f); }
            if (in && ! on) { g.setColour (Colour (0xffb79bff)); g.fillEllipse (r.getCentreX() - 5, r.getBottom() - (b ? 19 : 41), 10, 10); } text (g, kKeyNames[k], r.getCentreX(), r.getBottom() - (b ? 28 : 10), b && k != hk && ! on ? cream : dark, b ? 18.0f : 22.0f, 1);
        }
        for (int j = 0; j < kScales; ++j) { const auto r = scaleRect (j); const bool on = j == q.scale; g.setColour (on ? pink : j == hj ? plum : Colour (0xff0d0a26)); g.fillRect (r); text (g, kScale[j].name, r.getCentreX(), r.getY() + 27, on ? dark : mint, 21, 1); }
    }

    //==========================================================================
    void mouseMove (const MouseEvent& e) override { over = true; mouse = e.position; } void mouseExit (const MouseEvent&) override { over = false; }
    void mouseDown (const MouseEvent& e) override { mode = None; mouse = e.position; over = true; if (! browser) { if (const int t = turnAt (mouse); t >= 0) { drop = NoList; turn (t == 1); return; } if (drop && (mouse.y >= 34 || cellAt (mouse) >= 0)) { clickDrop (mouse); return; } } if (menu && ! browser && e.position.y >= 40) { clickMenu (e.position); return; } const int was = drop; drop = NoList; closed = was; Screen::mouseDown (e); if (browser) { menu = false; drop = NoList; } }
    void clickMenu (P m) { if (Rectangle<float> (280, 42, 638, 248).contains (m)) { const int k = keyAt (m), j = scaleAt (m); if (k >= 0) proc.setParam ("key", (float) k); if (j >= 0) proc.setParam ("scale", (float) j); if (k >= 0 || j >= 0) { proc.dirty = true; say (kKeyNames[(int) proc.value ("key")], kScale[(int) proc.value ("scale")].name); } if (m.x > 880 && m.y < 74) menu = false; } else menu = false; }
    void put (int k, int n) { const int ti = toneAt (k); change ([&] (Pattern& a) { auto& z = a.s[(size_t) k]; if (! (z.w < 0)) z.wa = z.ws = 2; z.w = -1; z.h = false; a.t[(size_t) ti] = n; }); }
    void sayStep (int k) { say ("STEP " + String (k + 1), noteName (p.t[(size_t) toneAt (k)])); }
    void clickMain (const MouseEvent& e) override
    {
        const P m = e.position; down = m; moved = false;
        if (m.y < 36)
        {
            if (m.x > 232 && m.x < 360) { const int k = jlimit (0, 3, (int) ((m.x - 232) / 32)); proc.setParam ("chain", 0); proc.setParam ("pat", (float) k); say ("PATTERN", String::charToString ((juce_wchar) ('A' + k))); }
            else if (m.x >= 360 && m.x < 432) { const bool on = proc.value ("chain") > .5f; proc.setParam ("chain", on ? 0.0f : 1.0f); say ("CHAIN", on ? "OFF" : "A B C D IN A ROW"); }
            else if (m.x > 430 && m.x < 498) { const int k = (roundToInt (proc.value ("div")) + 1) % kDivs; proc.setParam ("div", (float) k); const char* const names[kDivs] = { "STRAIGHT 16THS", "8TH TRIPLETS", "16TH TRIPLETS" }; say ("GRID", names[k]); }
            else if (m.x > 500 && m.x < 544) { const int k = (q.dir + 1) % 3; proc.setParam ("dir", (float) k); const char* const n[] = { "FORWARD", "BACKWARD", "BACK AND FORTH" }; say ("DIRECTION", n[k]); }
            else if (m.x >= 546 && m.x < 636) drop = closed == StartList ? NoList : StartList;
            else if (m.x >= 638 && m.x < 728) drop = closed == ResetList ? NoList : ResetList;
            else if (m.x > 846 && m.x < 1012) menu = ! menu; else if (m.x > 730 && m.x < 844) { mode = Clip; say ("MIDI CLIP", "DROP IT IN A TRACK"); } if (drop) menu = false; return;
        }
        if (m.x < X0 - 6)
        {
            if (m.y > 42 && m.y < 88) ed.toggle ("kt", "KEEP TONES"); else if (m.y >= 88 && m.y < 134) ed.toggle ("kr", "KEEP BEAT"); else if (m.y >= 134 && m.y < 177) { drop = closed == LengthList ? NoList : LengthList; menu = false; } else if (m.y > 176 && m.y < 264) { mode = Shift; v0 = p.sh; } return;
        }
        const int i = jlimit (0, 15, column (m.x)); if (m.y < NB) { change ([&] (Pattern& a) { a.R = i + 1; }); say ("STEPS", String (i + 1)); return; } if (i >= p.R) { say ("STEPS", "ONLY " + String (p.R)); return; }
        if (m.y > 268) { const bool on = q.on (p.s[(size_t) i]); if (on) splash (CX (i), TY (row (p.t[(size_t) toneAt (i)])), charColour[(int) proc.value ("char")]); else flash[i] = 1; change ([&] (Pattern& a) { a.s[(size_t) i].w = on ? 2.0f : -1.0f; a.s[(size_t) i].h = false; }); say ("STEP " + String (i + 1), on ? "REST" : "NOTE"); return; }
        int a = owner (i); fresh = false; near = a >= 0 && std::abs (m.y - TY (row (p.t[(size_t) toneAt (a)]))) < 20;
        if (! near) { const int c = thread (m); if (c >= 0) { change ([&] (Pattern& x) { x.s[(size_t) c].ws = 2; }); splash (m.x, m.y, Colours::white); say ("SLIDE", "CUT"); return; } a = i; put (i, lev (m.y)); flash[i] = 1; fresh = true; sayStep (i); }
        mode = Draw; first = i; grabbed = head = a; end = near ? i : a; own_ = true; oldTail = tail (a);
    }
    // ziehen: senkrecht = Ton, seitlich = weitermalen (gleiche Hoehe: lange Note, andere Hoehe: neuer Tropfen mit Slide)
    void mouseDrag (const MouseEvent& e) override
    {
        mouse = e.position; if (browser || mode == None) return; const float far = mouse.getDistanceFrom (down);
        if (mode == Clip) { if (far > 6 && ! clipDrag) { const auto f = proc.writeMidiClip(); if (f.existsAsFile()) { clipDrag = true; repaint(); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, false, this, [s = SafePointer<Stage> (this)] { if (s) s->clipDrag = false; }); } } return; }
        if (mode == Shift) { const int d = roundToInt ((down.y - mouse.y) / 9); if (d || moved) { moved = true; setShift (v0 + d); } return; }
        if (! moved && far < 7) return; moved = true; const int k = jlimit (0, p.R - 1, column (mouse.x)), n = lev (mouse.y);
        while (end < k)
        {
            const int nx = end + 1; if (nx <= tail (head)) { end = nx; continue; }
            auto bind = [&] { change ([&] (Pattern& a) { a.s[(size_t) head].ws = -1; a.s[(size_t) head].w = -1; }); };
            if (q.on (p.s[(size_t) nx])) { bind(); say ("SLIDE", "STEP " + String (nx) + " TO " + String (nx + 1)); head = nx; own_ = false; }
            else if (n == p.t[(size_t) toneAt (head)]) { change ([&] (Pattern& a) { a.s[(size_t) nx].w = 2; a.s[(size_t) nx].h = true; }); say ("LONG NOTE", String (nx - head + 1) + " STEPS"); }
            else { bind(); put (nx, n); flash[nx] = 1; head = nx; own_ = true; say ("SLIDE", noteName (n)); }
            end = nx;
        }
        if (own_ && k == end && p.t[(size_t) toneAt (head)] != n && (head == end || end == first)) { const int ti = toneAt (head); change ([&] (Pattern& a) { a.t[(size_t) ti] = n; }); sayStep (head); }
    }
    void mouseUp (const MouseEvent&) override
    {
        const auto was = mode; mode = None; if (was == Shift && ! moved) setShift (v0 + (down.x < 42 ? -1 : 1)); if (was != Draw || moved || fresh || browser) return;
        const int a = grabbed; const float X = CX (a), Y = TY (row (p.t[(size_t) toneAt (a)])); const auto& s = p.s[(size_t) a]; const int from = first, to = oldTail;
        if (first > a) { change ([&] (Pattern& x) { for (int k = from; k <= to; ++k) x.s[(size_t) k].h = false; }); splash (CX (first), Y, charColour[(int) proc.value ("char")]); say ("LONG NOTE", "CUT"); }
        else if (! q.acc (s)) { change ([&] (Pattern& x) { x.s[(size_t) a].wa = -1; x.s[(size_t) a].w = -1; }); splash (X, Y, pink); say ("STEP " + String (a + 1), "ACCENT"); }
        else { change ([&] (Pattern& x) { auto& z = x.s[(size_t) a]; z.w = z.wa = z.ws = 2; for (int k = a + 1; k <= to; ++k) x.s[(size_t) k].h = false; }); splash (X, Y, pink); say ("STEP " + String (a + 1), "GONE"); }
    }
    void setShift (int v) { v = jlimit (-12, 12, v); change ([&] (Pattern& a) { a.sh = v; }); say ("SHIFT " + String::charToString ((juce_wchar) ('A' + cur)), (v > 0 ? "+" : "") + String (v) + " = " + keyText (v)); }
    String tipMain (P m) override
    {
        if (ed.mapping >= 0) return {}; if (const int t = turnAt (m); t >= 0) return t ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (drop && m.y > 34) return {}; if (menu && m.y > 40) return keyAt (m) >= 0 ? "Makes this the root note. The dots show the scale." : scaleAt (m) >= 0 ? "Picks the scale. The line keeps its shape." : "";
        struct Zone { float a, b, c, d; const char* t; }; static const Zone z[] = { { 232, 0, 360, 36, "Four lines to switch between. Each one has its own SHIFT." }, { 361, 0, 430, 36, "Plays A, B, C and D one after another." }, { 430, 0, 498, 36, "How fast the steps run: straight 16ths, 8th triplets or 16th triplets. Click to switch." }, { 500, 0, 544, 36, "Plays the line forward, backward or back and forth. Click to switch." }, { 546, 0, 636, 36, "The step the line starts on. Click to pick one." }, { 638, 0, 728, 36, "Starts the line over after this many bars. Useful when it drifts away from the beat. Click to pick." }, { 730, 0, 844, 36, "Drag this into a track: your line becomes a MIDI clip for any other synth." }, { 6, 134, 74, 177, "How long the line is, 1 to 16 steps. Click to pick. For longer lines switch on CHAIN, it plays A to D in a row." }, { 846, 0, 1010, 36, "Root note and scale. With INPUT on CHORD it shows the chord. Click for the keyboard." }, { 6, 42, 74, 88, "KEEP TONES: RANDOM and MUTATE leave the melody alone." }, { 6, 88, 74, 134, "KEEP BEAT: RANDOM and MUTATE leave the rhythm alone." }, { 6, 176, 74, 266, "Moves this pattern to another root note. Click left for down, right for up, or drag." }, { 84, 268, 1106, 300, "Click a step to switch it on or off." }, { 84, 36, 1106, NB, "Step numbers. Click one and the loop ends there, same as STEPS. A green mark shows where TONES starts over." }, { 84, NB, 1106, 268, "Click for a note, click it again for an accent, once more and it is gone. Drag sideways for slides and long notes." } };
        for (auto& a : z) if (m.x >= a.a && m.x < a.c && m.y >= a.b && m.y < a.d) return a.t; return {};
    }

    AcidEditor& ed; AcidProcessor& proc; Pattern p; Play q; int div = 4, beat = 4, cur = 0, base = 0, step = -1, running = -1, zapAt = 0, pearl = -1; bool playing = false, menu = false, over = false, clipDrag = false; P mouse, down; float time = 0, dt = 0, hit = 0, zap = 0, ys[kSteps] {}, flash[kSteps] {}; double lastMs = 0, pearlMs = 0; juce::Random dieRoll;
    std::vector<Ring> rings; std::vector<Wave> waves; std::vector<Drop> drops; std::vector<Bubble> bubbles; int drop = NoList, closed = NoList; enum Mode { None, Clip, Shift, Draw } mode = None; bool moved = false, fresh = false, near = false, own_ = true; int v0 = 0, first = 0, grabbed = 0, head = 0, end = 0, oldTail = 0;
};

//==============================================================================
// Rasten-Schieber wie in MILK-SHAKE
struct AcidEditor::Fader : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Fader (AcidEditor& e, const String& n, int count, int target) : ed (e), steps (count), modTarget (target) { setTitle (n); setMouseCursor (MouseCursor::LeftRightResizeCursor); }
    float X (float i) const { return 13 + 124 * i / (float) (steps - 1); }
    void paint (Graphics& g) override
    {
        const Rectangle<float> t (0, 7, 150, 20); g.setColour (Colours::white.withAlpha (.5f)); g.fillRoundedRectangle (t.translated (0, 1), 10); g.setGradientFill (ColourGradient (Colour (0xff050406), 0, 7, Colour (0xff1d1a20), 0, 27, false)); g.fillRoundedRectangle (t, 10); g.setColour (Colours::black.withAlpha (.5f)); g.drawRoundedRectangle (t.reduced (.5f), 9.5f, 1);
        for (int i = 0; i < steps; ++i) { const bool lit = i < shown; const float r = lit ? 1.7f : 1.5f; g.setColour (Colour (lit ? 0xffff4a35 : 0xff6d6874)); g.fillEllipse (X ((float) i) - r, 17 - r, 2 * r, 2 * r); }
        if (std::abs (off) > .01f) { const float a = X ((float) shown), b = jlimit (13.0f, 137.0f, a + off * 124); g.setColour (teal.withAlpha (.9f)); g.drawLine (a, 17, b, 17, 3); g.setColour (mint.withAlpha (.35f)); g.fillEllipse (b - 6, 11, 12, 12); g.setColour (Colour (0xffe8fffa)); g.fillEllipse (b - 3, 14, 6, 6); }
        const Rectangle<float> c (X ((float) shown) - 12, 4, 24, 26); g.setColour (Colours::black.withAlpha (.45f)); g.fillRoundedRectangle (c.translated (1.5f, 2.5f), 8); g.setGradientFill (ColourGradient (Colour (0xffc6c4c1), 0, 4, Colour (0xff77757a), 0, 30, false)); g.fillRoundedRectangle (c, 8); g.setGradientFill (ColourGradient (Colour (0xff55535a), c.getX(), 4, Colour (0xff1a181c), c.getX() + 14, 30, false)); g.fillRoundedRectangle (c.reduced (2), 6); Path l; l.addRoundedRectangle (c.getCentreX() - 1.8f, 9, 3.6f, 16, 1.8f); if (arrowOn) copycow::ArrowKeys::glow (g, l, 3.6f); else { g.setColour (cream); g.fillPath (l); }
    }
    void tick() { const int v = get(); const float o = modTarget >= 0 && ed.moves (modTarget) ? ed.acid.liveOffset (modTarget) : 0; if (v != shown || std::abs (o - off) > .004f) { shown = v; off = o; repaint(); } }
    void go (int v) { v = jlimit (0, steps - 1, v); if (v != get()) { set (v); ed.proc.dirty = true; } ed.say (getTitle(), say ? say() : String (v)); tick(); }
    int at (const MouseEvent& e) const { return roundToInt ((e.position.x - 13) / 124 * (float) (steps - 1)); }
    void mouseDown (const MouseEvent& e) override { if (hold) hold (true); go (at (e)); } void mouseDrag (const MouseEvent& e) override { if (at (e) != get()) go (at (e)); } void mouseUp (const MouseEvent&) override { if (hold) hold (false); } void mouseDoubleClick (const MouseEvent&) override { if (hold) hold (true); go (def); if (hold) hold (false); }
    void arrow (int d, bool) override { go (get() + d); } RangedAudioParameter* arrowParameter() override { return param; }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < .02f || now - wheelAt < 120) return; wheelAt = now; if (hold) hold (true); go (get() + (d.deltaY > 0 ? 1 : -1)); if (hold) hold (false); }
    RangedAudioParameter* param = nullptr; AcidEditor& ed; int steps, modTarget, shown = 0, def = 0; float off = 0; uint32 wheelAt = 0; std::function<int()> get; std::function<void (int)> set; std::function<void (bool)> hold; std::function<String()> say;
};

// Klickschalter mit Nase: Klick springt weiter, Ziehen rastet
struct AcidEditor::Nose : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Nose (AcidEditor& e, const char* i, int n, int a, float s) : ed (e), id (i), count (n), first (a), per (n > 5 ? n - 1 : 4), size (s) { setMouseCursor (MouseCursor::DraggingHandCursor); strip = picture (BinaryData::nase_png, BinaryData::nase_pngSize); drawn = want(); }
    int value() const { return roundToInt (ed.proc.value (id)); } float want() const { return (float) (value() + first) / (float) per; }
    void paint (Graphics& g) override
    {
        const auto b = Rectangle<float> (size, size).withCentre (getLocalBounds().toFloat().getCentre()); for (int i = 4; i > 0; --i) { g.setColour (Colours::black.withAlpha (.09f)); g.fillEllipse (b.reduced (size * .1f - (float) i * 1.6f).translated (4, 6)); }
        const int f = roundToInt (jlimit (0.0f, 1.0f, drawn) * 48), z = strip.getWidth() / 7; g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (1); g.drawImage (strip, roundToInt (b.getX()), roundToInt (b.getY()), roundToInt (size), roundToInt (size), f % 7 * z, f / 7 * z, z, z);
        if (arrowOn) { Path l; l.addRoundedRectangle (-size * .35f, -1.7f, size * .35f, 3.4f, 1.7f); l.applyTransform (AffineTransform::rotation (pi * jlimit (0.0f, 1.0f, drawn)).translated (b.getCentre())); copycow::ArrowKeys::glow (g, l, 3.4f); }
    }
    void arrow (int d, bool) override { pick (jlimit (0, count - 1, value() + d)); }
    void tick() { const float w = want(); if (std::abs (w - drawn) < .004f) { if (! approximatelyEqual (w, drawn)) { drawn = w; repaint(); } return; } drawn += (w - drawn) * .45f; repaint(); }
    void mouseDown (const MouseEvent&) override { start = value(); moved = false; }
    void mouseDrag (const MouseEvent& e) override { const int d = e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY(); if (std::abs (d) > 6) moved = true; if (moved) pick (jlimit (0, count - 1, roundToInt ((float) start + (float) d / 42))); }
    void mouseUp (const MouseEvent&) override { if (! moved) pick ((value() + 1) % count); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < .02f || now - wheelAt < 250) return; wheelAt = now; pick (jlimit (0, count - 1, value() + (d.deltaY > 0 ? 1 : -1))); }
    void pick (int v) { if (v != value()) { ed.proc.dirty = true; set (v); } }
    AcidEditor& ed; String id; int count, first, per, start = 0; float size, drawn = 0; bool moved = false; uint32 wheelAt = 0; Image strip;   // per: Rasten auf dem Halbkreis
    std::function<void (int)> set;
    struct Spot { Point<float> lamp, name; int align; const char* text; }; std::vector<Spot> spots; Point<float> at; const char* caption = ""; float captionY = 0;
};

// Etikett aus dem Supermarkt: jedes Datum ist ein anderes Exemplar
struct AcidEditor::Label : Component, SettableTooltipClient
{
    explicit Label (AcidEditor& e) : ed (e) { setTitle ("Best before"); setTooltip ("Every cow gives different milk: click for another unit from another year, dark, sharp, tired, screaming or wobbly. LOT 1 is the neutral one."); setMouseCursor (MouseCursor::PointingHandCursor); }
    int unit() const { return jlimit (0, kUnits - 1, roundToInt (ed.proc.value ("unit"))); }
    void paint (Graphics& g) override
    {
        g.addTransform (AffineTransform::rotation (-.035f, (float) getWidth() / 2, (float) getHeight() / 2)); const Rectangle<float> r (6, 6, 188, 62); for (int i = 1; i < 4; ++i) { g.setColour (Colours::black.withAlpha (.13f)); g.fillRoundedRectangle (r.translated (1, 2).expanded ((float) i - 1), 4); }
        g.setGradientFill (ColourGradient (Colour (0xfffffdf4), r.getX(), r.getY(), Colour (0xffefe9d8), r.getRight(), r.getBottom(), false)); g.fillRoundedRectangle (r, 4); { Path p; p.addRoundedRectangle (r.getX(), r.getY(), r.getWidth(), 19, 4, 4, true, true, false, false); g.setColour (Colour (0xffe2231a)); g.fillPath (p); }
        const Colour c (0xff17141c); shown = unit(); text (g, "BEST BEFORE", 16, 21, Colours::white, 17); text (g, kUnit[shown].date, 16, 47, c, 31); text (g, "LOT " + String (shown + 1) + " OF " + String (kUnits), 16, 62, Colour (0xff5a5560), 15); g.setColour (c); for (float x : { 2.f, 5.f, 10.f, 13.f, 19.f, 22.f, 27.f, 33.f, 36.f, 41.f, 44.f }) g.fillRect (137 + x, 33.0f, 1.7f, 26.0f);
    }
    void mouseDown (const MouseEvent& e) override { const int u = (unit() + (e.mods.isPopupMenu() || e.mods.isShiftDown() ? kUnits - 1 : 1)) % kUnits; ed.proc.setParam ("unit", (float) u); ed.say ("BEST BEFORE", kUnit[u].date); repaint(); }
    void tick() { if (shown != unit()) repaint(); }
    AcidEditor& ed; int shown = -1;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
void AcidEditor::knob (const char* name, int target, float x, float y, float r, float ly, float font, const char* tip, float lx) { const String id = target < 0 ? "vol" : kIds[target]; addKnob ({ [name] { return String (name); }, [id] { return id; }, x, y, r, ly, font, target, target < 0 ? String ("MASTER") : String (kTargetNames[target]), tip, lx }); }
void AcidEditor::choice (const char* id, const char* name, float x, float ly, float font, const char* tip) { addKnob ({ [name] { return String (name); }, [id] { return String (id); }, x, 954, 26, ly, font, -1, String (id) == "pr" ? "PHASER RATE" : "ECHO TIME", tip, String (id) == "pr" ? -4.0f : 0.0f }); }
void AcidEditor::nose (const char* id, Point<float> at, float r, float size, const char* const* names, int count, int first, const char* caption, float capY, const char* what, const char* const* tips)
{
    auto* n = noses.add (new Nose (*this, id, count, first, size)); n->at = at; n->caption = caption; n->captionY = capY; n->setTitle (caption); n->setTooltip (String (what) + " Click for the next one, drag to turn it."); const String key (id);
    auto pick = [this, key, names, caption] (int i) { if (key == "style") acid.setStyle (i); else { proc.setParam (key, (float) i); proc.dirty = true; } if (key == "char") say (names[i], charNote[i]); else if (key == "ty") say (caption, names[i]); else say (names[i], acid.pattern ((int) proc.value ("pat")).hand ? "PRESS RANDOM" : "SAME DICE, NEW RECIPE"); }; n->set = pick;
    place (*n, Rectangle<float> (size + 14, size + 14).withCentre (at).toNearestInt());
    for (int i = 0; i < count; ++i)
    {
        const int k = i + first; const bool six = count > 5, top = six && (k == 2 || k == 3); const float w = pi * (float) k / (float) n->per; const Point<float> l (at.x - r * std::cos (w), at.y - r * std::sin (w)); const bool above = (k == 2 && ! six) || key == "ty"; const int al = above ? 1 : k < (six ? 3 : 2) ? 2 : 0; const Point<float> t (above ? l.x : al == 2 ? l.x + (top ? 9 : -12) : l.x + (top ? -9 : 12), above ? l.y - 23 : top ? l.y - 20 : l.y); n->spots.push_back ({ l, t, al, names[i] });
        const float tw = widthOf (tim (18), names[i]); const Rectangle<float> text (al == 1 ? t.x - tw / 2 : al == 2 ? t.x - tw : t.x, t.y - 12, tw, 24); addPress (Rectangle<float> (l.x - 10, l.y - 10, 20, 20).getUnion (text).toNearestInt(), String (caption) + " " + names[i], [pick, i] { pick (i); }, String (names[i]) + ": " + tips[i]); n->toFront (false);
    }
}
AcidEditor::AcidEditor (AcidProcessor& p) : CowEditor (p, 1106, "LACTIC-ACID", "BEST AFTER EXPIRY", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "LACTIC-ACID"), acid (p)
{
    auto s = std::make_unique<Stage> (*this); stage = s.get(); setScreen (std::move (s), 344); cow = std::make_unique<Cow> (*this); place (*cow, { 1200, 344, 240, 300 }); label = std::make_unique<Label> (*this); place (*label, { 462, 22, 200, 76 });
    nose ("char", { 152, 238 }, 58, 96, kCharNames, 6, 0, "CHARACTER", 293, "Changes the whole synth, not just the distortion.", charTip); nose ("ty", { 1372, 238 }, 66, 110, kTypeNames, 3, 1, "TYPE", 297, "Picks the kind of distortion. DRIVE sets how much.", typeTip); nose ("style", { 884, 782 }, 66, 110, kStyleNames, 5, 0, "STYLE", 841, "How RANDOM invents lines. Turn it and the last roll is cooked again with another recipe.", styleTip);
    knob ("LEVEL", Sub, 474, 216, 36, 275, 19, "Adds a bass one octave lower. It skips the filter and the drive, so the low end stays clean. 0 is off.");
    knob ("CUTOFF", Cutoff, 700, 216, 50, 289, 22, "Opens the filter. Left is dark and dull, right is bright and biting.", 3); knob ("RESO", Reso, 812, 216, 50, 289, 22, "Makes the filter whistle. Far right is full acid squelch."); knob ("ENV", Env, 924, 216, 50, 289, 22, "How far every note sweeps the filter. Left it hardly moves."); knob ("DECAY", Decay, 1036, 216, 50, 289, 22, "How long that sweep takes: short pluck left, long wow right. Accents always stay short.");
    knob ("ACCENT", Punch, 1148, 216, 50, 289, 22, "How hard the accents hit, the big pink notes. Several in a row build up. 0 is off."); knob ("DRIVE", Drive, 1272, 186, 23, 220.5f, 16, "How much distortion. 0 is clean. TYPE next to it picks the kind."); knob ("SNAP", Snap, 1272, 252, 23, 289, 17, "A quick kick at the start of every note, louder and brighter. Slides stay smooth. 0 is off.", 8);
    knob ("PHASER", Phaser, 94, 954, 38, 1013, 20, "Sweeps slowly through the sound: hollow, swooshing, always moving. 0 is off."); choice ("pr", "RATE", 168, 1015, 18, "How long one sweep takes, in time with the song. Triplets, dotted values and three bars are in there too."); knob ("LOW CUT", LowCut, 228, 954, 26, 1015, 17, "Keeps the bass out of the PHASER: everything below stays dry and solid. 0 is off, then it grabs the low end too.", 5);
    knob ("ECHO", Echo, 340, 954, 38, 1015, 22, "Echoes that jump left and right. Higher also means more repeats. 0 is off."); choice ("et", "TIME", 414, 1015, 20, "Gap between the echoes, in time with the song. Triplets and dotted values are in there too."); knob ("REVERB", acid::Reverb, 526, 954, 38, 1015, 22, "How much room you hear around the line. 0 is off."); knob ("TIME", RevTime, 600, 954, 26, 1015, 20, "How long the room rings out, from about 1.5 to 8 seconds.");
    knob ("DRUNK", Drunk, 734, 954, 40, 1015, 20, "Staggers around the beat and sometimes slips to a wrong note. 0 is sober.", 4); knob ("STONED", Stoned, 858, 954, 40, 1015, 20, "Plays late, lets notes hang and forgets some. Accents are never forgotten. 0 is sober."); knob ("SPACED OUT", Spaced, 982, 954, 40, 1015, 20, "Jumps up an octave now and then and fills gaps with echo notes. 0 is sober.", -4); knob ("MASTER", -1, 1284, 954, 44, 1015, 24, "How loud everything comes out. The lamps show the level. Presets leave it alone.");

    auto fader = [this] (const char* name, int target, float x, float y, int steps, const char* tip) { auto* f = faders.add (new Fader (*this, name, steps, target)); f->setTooltip (tip); place (*f, { (int) x - 75, (int) y - 17, 150, 34 }); KnobSpec k { [name] { return String (name); }, [] { return String(); }, x, y, 13, y - 29, 20, target, name }; k.hw = 75; if (target < 0) k.target = -1; addKnob (k); return f; };
    auto param = [this] (Fader* f, int target, int def, std::function<String()> say) { const String id = kIds[target]; const int m = f->steps - 1; f->def = def; f->param = proc.apvts.getParameter (id); f->get = [this, id, m] { return roundToInt (proc.value (id) * (float) m); }; f->set = [this, id, m] (int v) { proc.apvts.getParameter (id)->setValueNotifyingHost ((float) v / (float) m); }; f->hold = [this, id] (bool on) { auto* a = proc.apvts.getParameter (id); if (on) a->beginChangeGesture(); else a->endChangeGesture(); }; f->say = std::move (say); };
    auto count = [this] (int which) { return [this, which] { const auto a = acid.play(); const auto b = acid.pattern (stage->cur); int n = 0; for (int i = 0; i < b.R; ++i) { const auto& t = b.s[(size_t) i]; n += which == 0 ? a.on (t) : which == 1 ? a.acc (t) : a.sld (t); } return String (n) + " OF " + String (b.R); }; };
    param (fader ("NOTES", Notes, 130, 753, 17, "How many steps play. Turn it back and you get exactly the same line again."), Notes, 13, count (0)); param (fader ("ACCENTS", Accents, 291, 753, 17, "How many notes become accents, the big pink drops."), Accents, 6, count (1)); param (fader ("SLIDES", Slides, 452, 753, 17, "How many notes glide into the next one."), Slides, 5, count (2));
    param (fader ("SLIDE TIME", SlideTime, 613, 753, 12, "How long a slide takes to reach the next note: quick chirp left, slow rubber band right."), SlideTime, 4, [this] { return String (roundToInt (slideMs (proc.value ("st")))) + " MS"; }); param (fader ("SWING", Swing, 452, 821, 9, "Plays every second 16th later. 0 is straight."), Swing, 0, [this] { const float v = proc.value ("swing"); return v < .01f ? String ("STRAIGHT") : percent (v); }); param (fader ("MUTATE", Mutate, 613, 821, 9, "After every round a note or two changes by itself, so the line keeps moving. Further right: more changes. UNDO brings your line back."), Mutate, 0, [this] { return percent (proc.value ("ferm")); });
    for (int k = 0; k < 2; ++k) { auto* f = fader (k ? "STEPS" : "TONES", k ? Steps : Tones, k ? 291.0f : 130.0f, 821, 16, k ? "Length of the rhythm in 16th notes. Odd numbers drift against the beat." : "After how many steps the melody starts over. Different from STEPS: the line keeps shifting."); f->def = 15; f->get = [this, k] { const auto a = acid.pattern (stage->cur); return (k ? a.R : a.P) - 1; }; f->set = [this, k] (int v) { acid.edit (stage->cur, [&] (Pattern& a) { (k ? a.R : a.P) = v + 1; }); }; f->say = [f, k] { return String (f->get() + 1) + (k ? " STEPS LOOP" : " TONES LOOP"); }; }

    auto lever = [this] (int x, int y, const char* id, const char* name, const String& up, const String& dn, const char* tip) { const String i (id), n (name); addPress ({ x - 36, y - 48, 72, 92 }, n, [this, i, n, up, dn] { const bool on = proc.value (i) > .5f; proc.setParam (i, on ? 0.0f : 1.0f); proc.dirty = true; say (n, on ? up : dn); }, tip); };
    lever (336, 222, "sq", "WAVE", "SAW", "SQUARE", "Waveform. Up is SAW, bright and buzzing. Down is SQUARE, hollow and woody."); lever (550, 222, "subsq", "SUB", "SINE", "SQUARE", "Sound of the SUB. Up is SINE, pure and deep. Down is SQUARE, fuller and easier to hear."); addPress ({ 1074, 908, 72, 92 }, "INPUT", [this] { const int order[3] = { 2, 0, 1 }, k = order[roundToInt (proc.value ("input"))]; proc.setParam ("input", (float) k); const char* const n[] = { "SEQUENCER", "YOUR NOTES", "YOUR CHORDS" }; say ("INPUT", n[k]); }, "What your MIDI notes do. SEQ: the line plays and a key shifts it. CHORD: hold a chord and the line plays its notes. NOTES: the line rests and you play the synth.");
    auto round = [] (int x, int y, int d) { return Rectangle<int> (d, d).withCentre ({ x, y }); };
    addPress (round (1054, 756, 72), "RANDOM", [this] { acid.randomise(); pressed[0] = 6; stage->browser = false; for (auto& f : stage->flash) f = 1; say ("RANDOM", kStyleNames[(int) proc.value ("style")]); }, "Rolls a new line in the chosen STYLE. KEEP TONES or KEEP BEAT saves that part."); addPress (round (1130, 756, 58), "UNDO", [this] { pressed[1] = 6; if (acid.strayed (stage->cur)) { acid.undo (stage->cur); for (auto& f : stage->flash) f = 1; say ("UNDO", "YOUR OWN LINE"); } else stage->turn (false); }, "Brings back your own line after MUTATE has changed it. Otherwise it takes back your last change, like the arrow in the display.");
    addPress (round (1254, 760, 82), "ACCENT", [this] { proc.setParam ("hold", 1); say ("ACCENT", "HOLD ON"); }, "Hold it: every note becomes an accent, and filter, resonance and drive open up more and more. Let go and it snaps back.", [this] { proc.setParam ("hold", 0); }); addPress (round (1384, 760, 92), "MOO", [this] { proc.setParam ("moo", 1); }, "Hold it: the synth moos on the root note while the beat goes on.", [this] { proc.setParam ("moo", 0); });
    finish(); attachLamp (updates, hood, acid.hood, [this] { acid.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }, "lactic-acid");
}
AcidEditor::~AcidEditor() { stopTimer(); proc.setParam ("hold", 0); proc.setParam ("moo", 0); }
bool AcidEditor::moves (int t) const { const auto m = proc.modSettings(); for (int s = 0; s < 8; ++s) if (proc.modOn (s) && std::abs (milkshake::amount (m.slot[s], t)) > .004f) return true; return false; }

int AcidEditor::lights() const
{
    int l = 0; for (auto* id : { "char", "ty", "style" }) l = l * 5 + roundToInt (proc.value (id)); for (auto* id : { "sq", "subsq", "hold", "moo" }) l = l * 2 + (proc.value (id) > .5f ? 1 : 0); l = l * 3 + roundToInt (proc.value ("input")); return l * 4 + (pressed[0] > 0 ? 1 : 0) + (pressed[1] > 0 ? 2 : 0);
}
String AcidEditor::knobText (int i) const
{
    const auto& s = specs[(size_t) i]; const String id = s.id(); const float v = proc.value (id); if (id == "pr") return kSweepNames[roundToInt (v)]; if (id == "et") return kEchoNames[roundToInt (v)];
    if (id == "vol") { if (v < .01f) return "OFF"; const float d = v < .75f ? (v / .75f - 1) * 48 : (v - .75f) * 24; return (d > .04f ? "+" : "") + String (std::abs (d) < .05f ? 0.0f : d, 1) + " DB"; } if (id == "pl") return v < .01f ? String ("OFF") : String (roundToInt (20 * std::pow (60.0f, v))) + " HZ";
    if (id == "drunk" || id == "stoned" || id == "spaced") { const int m = acid.play().mood(); return v < .005f && m == 0 ? String ("SOBER") : percent (v) + ((m & (m - 1)) ? "  " + String (mixed[m]) : String()); } if (id == "cut" || id == "res" || id == "env" || id == "dec") return String (roundToInt (v * 100)) + "%"; return percent (v);
}
void AcidEditor::paintPanel (Graphics& g)
{
    // umgelegte Hebel zuerst: ihr Bildausschnitt reicht bis an die Schrift
    struct Lever { float x, y; const char* id; }; for (auto& l : { Lever { 336, 222, "sq" }, { 550, 222, "subsq" }, { 1110, 956, "input" } }) if (l.x > 1000 ? proc.value (l.id) < .5f : proc.value (l.id) > .5f)   /* INPUT: unten ist SEQ */ light (g, { l.x - 36, l.y - 50, 72, 104 }, 1, false, 0);
    if (proc.value ("input") > 1.5f) { const auto mid = ImageCache::getFromMemory (BinaryData::hebel_mitte_png, BinaryData::hebel_mitte_pngSize); g.setOpacity (1); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.drawImage (mid, Rectangle<float> (1074, 906, 72, 104)); }   // Hebel in der Mitte: CHORD
    // Schilder: 10 von links, 5 von oben, in der Ecke ohne Schraube
    struct Sign { float x, y; const char* t; }; for (auto& s : { Sign { 34, 129, "SOUND" }, { 424, 129, "SUB" }, { 632, 129, "FILTER" }, { 1238, 129, "DRIVE" }, { 34, 677, "SEQUENCER" }, { 730, 677, "NEW LINE" }, { 1194, 677, "HOLD" }, { 34, 871, "EFFECTS" }, { 680, 871, "MOOD" }, { 1068, 871, "INPUT" }, { 1227, 871, "OUTPUT" } })
    {
        GlyphArrangement a; a.addLineOfText (tim (18).withExtraKerningFactor (.083f), s.t, 0, 0); Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (s.x, s.y, b.getWidth() + 24, 23); g.setColour (Colours::black.withAlpha (.35f)); g.fillRoundedRectangle (r.translated (1.5f, 2.5f), 2); g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, s.y, Colour (0xff131116), 0, s.y + 23, false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (.18f)); g.fillRect (s.x + 1, s.y, r.getWidth() - 2, 1.0f);
        p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (.5f));
    }
    for (auto* n : noses) { const int v = n->value(); for (int i = 0; i < n->count; ++i) { const auto& s = n->spots[(size_t) i]; if (i == v) light (g, Rectangle<float> (20, 20).withCentre (s.lamp), 1, true, 9); handText (g, s.text, s.name.x, s.name.y, 18, s.align, ink, .5f); } handText (g, n->caption, n->at.x, n->captionY, 21, 1, ink, .5f); }
    struct Word { float x, y, z; const char* t; int al; }; for (auto& w : { Word { 336, 156, 20, "SAW", 1 }, { 336, 289, 18, "SQUARE", 1 }, { 550, 156, 20, "SINE", 1 }, { 545, 275, 18, "SQUARE", 1 }, { 1149, 926, 19, "NOTES", 0 }, { 1149, 957, 19, "CHORD", 0 }, { 1149, 988, 19, "SEQ", 0 }, { 1054, 817, 19, "RANDOM", 1 }, { 1130, 817, 19, "UNDO", 1 }, { 1261, 821, 21, "ACCENT", 1 }, { 1384, 821, 26, "MOO", 1 }, { 1368, 1021, 18, "L", 1 }, { 1406, 1021, 18, "R", 1 } }) handText (g, w.t, w.x, w.y, w.z, w.al, ink, .5f);
    if (pressed[0] > 0) light (g, Rectangle<float> (72, 72).withCentre ({ 1054, 756 }), 1, true, 12); if (pressed[1] > 0) light (g, Rectangle<float> (58, 58).withCentre ({ 1130, 756 }), 1, true, 12); if (proc.value ("hold") > .5f) light (g, Rectangle<float> (82, 82).withCentre ({ 1254, 760 }), 1, true, 14); if (proc.value ("moo") > .5f) light (g, Rectangle<float> (94, 94).withCentre ({ 1384, 760 }), 1, true, 14);
    for (float x : { 278.0f, 464.0f, 1217.0f }) { ColourGradient c (ink.withAlpha (0.0f), 0, 896, ink.withAlpha (0.0f), 0, 1018, false); c.addColour (.18, ink.withAlpha (.6f)); c.addColour (.82, ink.withAlpha (.6f)); g.setGradientFill (c); g.fillRect (x - 1, 896.0f, 2.0f, 122.0f); g.setColour (Colours::white.withAlpha (.22f)); g.fillRect (x + 1, 910.0f, 1.2f, 94.0f); }
    for (int k = 0; k < 2; ++k) for (int i = 0; i < shown[k]; ++i) light (g, Rectangle<float> (20, 20).withCentre ({ k ? 1406.0f : 1368.0f, 1000 - (float) i * 24 }), 1, true, 7);
}
void AcidEditor::tickPanel()
{
    if (stage == nullptr || cow == nullptr) return; for (auto* f : faders) f->tick(); for (auto* n : noses) n->tick(); label->tick(); for (auto& x : pressed) if (x > 0) --x; cow->tick (1 / 30.0f, stage->hit, stage->zap);
    bool change = false; for (int k = 0; k < 2; ++k) { level[k] = jmax (acid.engine.peak[k].exchange (0), level[k] * .8f); const float d = Decibels::gainToDecibels (level[k], -90.0f); int n = 0; for (float t : { -34.0f, -23.0f, -15.0f, -9.0f, -4.0f }) n += d > t; if (n != shown[k]) { shown[k] = n; change = true; } } if (change) redraw ({ 1350, 886, 74, 132 });
}
