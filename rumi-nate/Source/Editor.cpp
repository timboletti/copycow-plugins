#include "Editor.h"
using namespace cowui;
using namespace rumi;

//==============================================================================
// Roentgenbild der Kuh. Jeder Regler und jedes Extra bewegt etwas, alles haengt am echten Klang
struct RumiEditor::Xray : Screen
{
    Xray (RumiEditor& e) : Screen (e.rumiProc, 290), ed (e), proc (e.rumiProc), en (proc.engine)
    {
        Random q (42); for (auto& s : stars) s = { q.nextFloat(), q.nextFloat(), q.nextFloat() };
        seen = { en.hits.load(), en.burps.load(), en.flicks.load(), en.hiccups.load(), en.nights.load(), en.tipCount.load() }; lastMs = Time::getMillisecondCounterHiRes(); quietSince = time;
    }
    enum Event { Hit, Burps, Flicks, Hics, Nights, Tips, kEvents };
    struct Star { float a, b, c; };
    // Eine Kugel je Anschlag: rutscht den Hals hinunter und fliegt im Magen umher, bis der Hall verklungen ist
    struct Bit { float t, size; bool back; int room = -1; float own = 1, level = 1, x = 0, y = 0, dir = 0, lane = 0; Point<float> trail[7] {}; };
    static constexpr float travel = 0.55f, backTravel = 1.05f; static constexpr int maxBits = 12; struct Puff { float t, x, y, r; };
    struct Organ { float x, y, a, b; };
    static const Organ& organ (int r) { static const Organ o[kRooms] = { { 682, 148, 100, 51 }, { 394, 164, 38, 35 }, { 484, 117, 35, 33 }, { 506, 187, 62, 23 } }; return o[r]; }
    using P = Point<float>;

    static constexpr float left = 132;   // die Kuh steht mittig im Display
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; if (proc.motion) time += dt; calm += dt; live = proc.liveSettings();
        const std::array<int, kEvents> now { en.hits.load(), en.burps.load(), en.flicks.load(), en.hiccups.load(), en.nights.load(), en.tipCount.load() };
        const float in = en.inLevel.load(), w = en.wetLevel.load(); const int tap = en.tapNow.load(); running = tap != lastTap; lastTap = tap;
        if (proc.motion && now[Hit] != seen[Hit] && live.on && ! live.hold) { const float z = jlimit (0.4f, 1.0f, en.hitSize.load()); bits.push_back ({ time, z, false }); if (live.v[Chew] > 0.02f) bits.push_back ({ time + en.chewSeconds.load() - 0.5f, z * (0.4f + 0.6f * live.v[Chew]), true }); }
        for (int i = Burps; i < kEvents; ++i) if (now[(size_t) i] != seen[(size_t) i]) { started[i] = proc.motion ? time : -99; if (i == Tips) tippedAt = calm; } seen = now;
        input = jmax (running ? in : 0.0f, input - dt * 1.2f);
        // Der Hall in Dezibel: So klingt das Bild genauso lange aus wie der Ton. Dazu Baesse und Hoehen getrennt
        const float heard = running ? jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (w, -100.0f) + 66) / 56) : 0.0f, want = std::pow (heard, 2.2f); tailNow += (heard - tailNow) * (heard > tailNow ? 0.6f : 0.25f); glow += (want - glow) * (want > glow ? 0.45f : 0.2f); listen (tap); vow += (en.vowelNow.load() - vow) * 0.3f;
        if (input > 0.004f || tailNow > 0.05f || isMouseOver (true) || Time::getMillisecondCounter() < msgUntil) quietSince = time; asleep += ((time - quietSince > 12 && ! live.hold ? 1.0f : 0.0f) - asleep) * (time - quietSince > 12 ? 0.05f : 0.16f); if (asleep < 0.002f) asleep = 0;
        if (proc.motion) moveBits (dt); else { bits.clear(); puffs.clear(); asleep = 0; quietSince = time; } puffs.erase (std::remove_if (puffs.begin(), puffs.end(), [this] (const Puff& p) { return time - p.t > 4; }), puffs.end());
        if (proc.motion && live.v[Gas] > 0.04f && phase (Tips, 3.3f) < 0 && asleep < 0.1f && puffs.size() < 30 && random.nextFloat() < live.v[Gas] * (0.04f + idle() * 0.4f)) { const auto& o = organ (live.room); puffs.push_back ({ time, o.x + (random.nextFloat() - 0.5f) * o.a * 1.3f, o.y - o.b * 0.4f, 8 + random.nextFloat() * 16 }); }
        if (! proc.motion) growField(); if (tipOff > 0 && --tipOff == 0) proc.setParam ("tip", 0);
    }
    void listen (int tap)
    {
        const int n = running ? jlimit (0, 2048, tap - heardTo) : 0; const float kl = 0.024f, kh = 0.25f; double lo = 0, hi = 0; for (int i = tap - n; i < tap; ++i) { const float x = en.wetTap.get (i); lp += (x - lp) * kl; hp += (x - hp) * kh; lo += lp * lp; hi += (x - hp) * (x - hp); } heardTo = tap;
        auto level = [n] (double e, float top) { return n > 0 ? jlimit (0.0f, 1.0f, (Decibels::gainToDecibels ((float) std::sqrt (e / n), -100.0f) + 60) / (60 + top)) : 0.0f; };
        const float l = level (lo, -14), h = level (hi, -26); low += (l * l - low) * (l * l > low ? 0.5f : 0.16f); high += (h * h - high) * (h * h > high ? 0.6f : 0.2f);
    }
    // Ausschlag des Halls an einer Stelle: Waben und Blaetter schwingen mit der echten Welle
    float ripple (int k) const { if (! running) return 0; const float x = en.wetTap.get (en.tapNow.load() - 8 - k * 37); return x / (std::abs (x) + 0.12f); }
    void moveBits (float dt)
    {
        const auto& v = live.v; const float decay = jmax (0.15f, (float) decaySeconds (v[Digest], live.room));
        // Klingt etwas ohne neuen Anschlag, etwa eine Flaeche, fliegt trotzdem eine Kugel
        if (bits.empty() && tailNow > 0.35f && live.on) { Bit b { time - (live.hold ? travel : 0), 0.7f, false }; bits.push_back (b); }
        int newest = -1, count = 0; for (int i = (int) bits.size(); --i >= 0;) if (time - bits[(size_t) i].t > (bits[(size_t) i].back ? backTravel : travel)) { newest = i; break; }
        for (int i = (int) bits.size(); --i >= 0;)
        {
            auto& b = bits[(size_t) i]; const float q = time - b.t; if (q < 0) continue; ++count; if (! live.hold) b.own -= dt * 0.9f / decay; if (q < (b.back ? backTravel : travel)) continue;
            if (b.room < 0) { b.room = live.room; const auto w = route (live.room); const auto& o = organ (live.room); b.x = w.back().x - o.x; b.y = 0; b.dir = b.t * 7.3f; b.lane = b.x; for (auto& t : b.trail) t = { b.x, b.y }; }
            // Die juengste Kugel haengt direkt am Pegel und bleibt, solange etwas klingt. Die aelteren verklingen mit der Laenge des Halls
            const float want = b.room != live.room || count > maxBits ? 0.0f : i == newest ? tailNow : jmin (jmax (0.0f, b.own), tailNow * 1.6f); b.level += (want - b.level) * (want > b.level ? 0.3f : 0.14f); fly (b, dt);
        }
        bits.erase (std::remove_if (bits.begin(), bits.end(), [] (const Bit& b) { return b.room >= 0 && b.level < 0.035f; }), bits.end());
    }
    void fly (Bit& b, float dt) const
    {
        const auto& o = organ (b.room); const float a = o.a * 0.84f, h = o.b * (b.room == Abomasum ? 0.6f : 0.76f), lively = (0.35f + 0.65f * b.level + 0.5f * low) * (0.6f + live.v[Gas] * 0.8f) * (phase (Tips, 3.3f) >= 0 ? 0.35f : 1.0f); float speed = 0;
        switch (b.room)
        {
            case Rumen: b.dir += dt * (std::sin (time * 0.7f + b.t * 5) * 1.6f + 0.5f); speed = 62; break;                                    // schwebt in weiten Boegen
            case Reticulum: speed = 74 * (0.55f + 0.45f * std::sin (time * 9 + b.t)); break;                                                   // federt
            case Omasum: { const float up = std::sin (b.dir) < 0 ? -1.0f : 1.0f; b.dir = up * MathConstants<float>::halfPi; b.x += (b.lane - b.x) * jmin (1.0f, dt * 6); speed = 58; break; }   // gleitet zwischen den Blaettern
            default: b.dir += dt * std::sin (time * 1.3f + b.t * 3) * 2.2f; speed = 52; break;                                                 // Bildpunkte, gezeichnet im Raster
        }
        b.x += std::cos (b.dir) * speed * lively * dt; b.y += std::sin (b.dir) * speed * lively * dt; const float u = b.x / a, w = b.y / h, d = std::sqrt (u * u + w * w);
        if (d > 1)
        {
            b.x /= d; b.y /= d; float nx = u / a, ny = w / h; const float l = std::sqrt (nx * nx + ny * ny); nx /= l; ny /= l; float vx = std::cos (b.dir), vy = std::sin (b.dir); const float dot = vx * nx + vy * ny;
            if (b.room == Omasum) { b.dir = b.y > 0 ? -1.57f : 1.57f; b.lane += (std::fmod (b.t * 3.7f, 1.0f) > 0.5f ? 1.0f : -1.0f) * 11.2f; if (std::abs (b.lane) > a * 0.75f) b.lane = b.lane > 0 ? -a * 0.7f : a * 0.7f; }
            else if (dot > 0) { vx -= 2 * dot * nx; vy -= 2 * dot * ny; b.dir = std::atan2 (vy, vx) + std::sin (time * 13 + b.t) * 0.35f; }
        }
        for (int k = 6; k > 0; --k) b.trail[k] = b.trail[k - 1]; b.trail[0] = { b.x, b.y };
    }
    float phase (int e, float length) const { const float p = (time - started[e]) / length; return p >= 0 && p < 1 ? p : -1; }
    float idle() const { return jmax (glow, (0.2f + 0.08f * std::sin (time * 1.2f)) * (1 - 0.7f * asleep)); }
    Colour tint (float l, float a) const { const float m = live.v[Mood]; return Colour::fromHSL ((live.hold ? 195.0f : jmap (jmin (1.0f, m * 1.15f), 292.0f, 168.0f)) / 360, 0.95f, jlimit (0.0f, 1.0f, l * jmap (m, 0.75f, 1.12f)), jlimit (0.0f, 1.0f, a)); }
    static void stroke (Graphics& g, const Path& p, float w) { g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    static void solid (Graphics& g, const Path& p, Colour fill, Colour line, float w) { g.setColour (fill); g.fillPath (p); g.setColour (line); stroke (g, p, w); }
    static Path ellipse (float x, float y, float a, float b) { Path p; p.addEllipse (x - a, y - b, 2 * a, 2 * b); return p; }

    //==========================================================================
    static Path body (float belly) { Path p; p.startNewSubPath (330, 92); p.cubicTo (420, 66, 640, 74, 780, 86); p.cubicTo (814, 90, 824, 120, 819, 160); p.cubicTo (816, 190, 802, 202, 780, 206); p.cubicTo (720, 212 + belly, 480, 216 + belly, 400, 208); p.cubicTo (348, 200, 322, 172, 318, 142); p.cubicTo (316, 118, 320, 100, 330, 92); p.closeSubPath(); return p; }
    static void legs (Graphics& g, Colour fill, Colour line, float w, float drop)   // drop: so weit liegt der Rumpf tiefer
    {
        const float top = 196 + drop; for (float x : { 366.0f, 402.0f, 748.0f, 786.0f })
        {
            if (drop > 40) { solid (g, ellipse (x + (x < 500 ? -12.0f : 14.0f), 256, 24, 7), fill, line, w); continue; }
            Path p; p.startNewSubPath (x - 11, top); p.lineTo (x - 7, 262); p.lineTo (x + 9, 262); p.lineTo (x + 13, top); solid (g, p, fill, line, w); g.setColour (line); g.fillRect (x - 6, 255.0f, 14.0f, 7.0f);
        }
    }
    void head (Graphics& g, Colour fill, Colour line, float w, float open, float puff, float eye) const
    {
        Path jaw; jaw.startNewSubPath (262, 141); jaw.quadraticTo (236, 152 + open * 14, 201, 153 + open * 19); jaw.quadraticTo (204, 164 + open * 19, 236, 166 + open * 13); jaw.quadraticTo (272, 164, 284, 140); jaw.closeSubPath(); solid (g, jaw, fill, line, w);
        Path skull; skull.startNewSubPath (286, 78); skull.cubicTo (264, 66, 240, 72, 228, 88); skull.lineTo (192, 116); skull.cubicTo (176, 128, 178, 150, 196, 153); skull.lineTo (242, 151); skull.cubicTo (272, 150, 292, 132, 296, 110); skull.closeSubPath(); solid (g, skull, fill, line, w);
        if (puff > 0) solid (g, ellipse (238, 144, 15 + puff * 15, 11 + puff * 13), fill, line, w);
        Path horn; horn.startNewSubPath (258, 72); horn.quadraticTo (246, 56, 252, 44); horn.quadraticTo (262, 58, 272, 71); solid (g, horn, fill, line, w);
        Path ear; ear.startNewSubPath (280, 80); ear.quadraticTo (306, 62, 322, 72); ear.quadraticTo (312, 92, 287, 92); solid (g, ear, fill, line, w);
        g.setColour (yellow); if (eye < 0.15f) g.fillRect (240.0f, 101.0f, 15.0f, 2.5f); else { g.fillPath (ellipse (247, 102, 5.5f + eye * 2.5f, 7 * eye + 1)); g.setColour (dark); g.fillPath (ellipse (245, 103, 2.8f, 2.8f)); }
        g.setColour (rose); g.fillPath (ellipse (190, 131, 3, 4.5f));
    }
    void tail (Graphics& g, Colour fill, Colour line, float k) const
    {
        const float s = std::sin (time * 1.1f) * 7 * (1 - asleep), x = 838 + s + k * 6, y = 190 - k * 96; Path p; p.startNewSubPath (812, 98); p.cubicTo (842, 96 - k * 30, 842 + s * 0.4f, 140 - k * 60, x, y); g.setColour (line); stroke (g, p, 2.6f);
        Path tuft; tuft.startNewSubPath (-3, -3); tuft.quadraticTo (-10, 14, 0, 26); tuft.quadraticTo (10, 14, 3, -3); tuft.closeSubPath(); tuft.applyTransform (AffineTransform::rotation (-s * 0.03f - k * 1.5f).translated (x, y)); solid (g, tuft, fill, line, 2.6f);
    }
    void stomach (Graphics& g, int i, float shine) const
    {
        const auto& m = organ (i); const bool sel = live.room == i; const float s = sel ? 0.84f + live.v[Belly] * 0.22f + (live.hold ? 0.03f : 0) + shine * 0.03f + low * 0.045f : 0.84f; Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::rotation (i == Abomasum ? -0.05f : 0.0f).scaled (s * (sel ? 1 + low * 0.03f * std::sin (time * 7) : 1), s).translated (m.x, m.y));
        Path o; if (i == Rumen) { o.startNewSubPath (-m.a, -6); o.cubicTo (-m.a, -m.b * 1.15f, -20, -m.b * 1.2f, 6, -m.b * 0.86f); o.cubicTo (40, -m.b * 1.25f, m.a, -m.b, m.a, 2); o.cubicTo (m.a, m.b, 40, m.b * 1.2f, 10, m.b * 0.84f); o.cubicTo (-30, m.b * 1.25f, -m.a, m.b, -m.a, -6); }
        else if (i == Abomasum) { o.startNewSubPath (-m.a, -4); o.cubicTo (-m.a, -30, -10, -24, 30, -15); o.cubicTo (56, -10, 66, 0, 58, 8); o.cubicTo (20, 30, -m.a, 30, -m.a, -4); } else o.addEllipse (-m.a, -m.b, 2 * m.a, 2 * m.b); o.closeSubPath();
        const Colour edge = sel ? tint (0.74f, 1) : violet; if (sel) for (int k = 4; k > 0; --k) { g.setColour (tint (0.6f, 0.05f + shine * 0.11f)); stroke (g, o, 3 + (float) k * (3 + shine * 5)); }
        g.setColour (Colour (0xff0d0926)); g.fillPath (o); if (sel) { g.setGradientFill (ColourGradient (tint (0.62f, 0.16f + shine * 0.84f), 0, 0, tint (0.38f, 0.1f + shine * 0.5f), m.a, 0, true)); g.fillPath (o); }
        {
            Graphics::ScopedSaveState inside (g); g.reduceClipRegion (o); const Colour c = sel ? tint (0.74f, 0.75f) : violet.withAlpha (0.56f), full = sel ? tint (0.8f, 1) : violet;
            if (i == Rumen) for (auto& q : stars) { const float z = std::fmod (q.c + space[0], 1.0f), an = q.a * 6.283f, r = z * z * m.a * 1.2f, w = 1 + z * (2.6f + (sel ? high * 2.2f * q.b : 0)); g.setColour (full.withMultipliedAlpha (z * (sel ? jmin (1.0f, 0.5f + shine * 0.25f + high * (0.5f + 0.5f * std::sin (time * 11 + q.b * 40))) : 0.6f))); g.fillRect (std::cos (an) * r, std::sin (an) * r * 0.55f, w, w); }
            if (i == Reticulum) { Path comb; for (int y = -4; y < 5; ++y) for (int x = -4; x < 5; ++x) { const float bo = sel ? ripple (x + 4) * (0.6f + 3.2f * shine) : 0, X = (float) x * 15 + (y & 1 ? 7.5f : 0) + bo, Y = (float) y * 13 + bo * 0.6f; for (int k = 0; k < 6; ++k) { const P v (X + std::sin ((float) k * 1.0472f) * 7.4f, Y + std::cos ((float) k * 1.0472f) * 7.4f); if (k) comb.lineTo (v); else comb.startNewSubPath (v); } comb.closeSubPath(); } g.setColour (c); g.strokePath (comb, PathStrokeType (1.6f)); }
            if (i == Omasum) { Path leaf; for (int k = -6; k < 7; ++k) { const float q = sel ? ripple (k + 6) * (0.6f + 4 * shine) : 0, x = (float) k; leaf.startNewSubPath (x * 5.6f, -36); leaf.quadraticTo (x * 8.6f + q * 2, 0, x * 5.6f, 36); } g.setColour (c); g.strokePath (leaf, PathStrokeType (1.6f)); }
            if (i == Abomasum) for (int k = 0; k < 26; ++k) { auto& q = stars[(size_t) k]; const float z = std::fmod (q.c + space[1], 1.0f), w = 3 + (float) ((int) (q.a * 3)) * 2; g.setColour (full.withMultipliedAlpha (std::sin (z * 3.14f) * (sel ? 0.45f + 0.5f * jmax (shine, high) : 0.9f))); g.fillRect (std::round ((q.b * 120 - 60) / 4) * 4, std::round ((24 - z * 50) / 4) * 4, w, w); }
        }
        for (auto& b : bits) if (b.room == i) ball (g, b);
        g.setColour (edge); stroke (g, o, sel ? 3.0f : 1.8f);
    }
    // Groesse und Helligkeit folgen dem Pegel, der Schweif der Bewegung
    void ball (Graphics& g, const Bit& b) const
    {
        const float r = jmin (organ (b.room).b * 0.23f, (4 + b.size * 5) * (0.6f + live.v[Gulp] * 0.7f)) * (0.52f + 0.48f * b.level + low * 0.25f), a = jmin (1.0f, b.level * 3.2f); const Colour c = b.back ? pink : yellow; auto snap = [&] (float x) { return b.room == Abomasum ? std::round (x / 4) * 4 : x; };
        for (int k = 6; k > 0; --k) { const float z = r * (1 - (float) k * 0.11f); g.setColour (c.withAlpha (a * 0.30f * (1 - (float) k / 8))); const P t (snap (b.trail[k].x), snap (b.trail[k].y)); if (b.room == Abomasum) g.fillRect (t.x - z, t.y - z, 2 * z, 2 * z); else g.fillEllipse (t.x - z, t.y - z, 2 * z, 2 * z); }
        const float x = snap (b.x), y = snap (b.y); g.setColour (c.withAlpha (a * 0.22f)); g.fillEllipse (x - r * 1.9f, y - r * 1.9f, r * 3.8f, r * 3.8f); g.setColour (c.withAlpha (a)); if (b.room == Abomasum) g.fillRect (x - r, y - r, 2 * r, 2 * r); else g.fillEllipse (x - r, y - r, 2 * r, 2 * r);
    }
    bool chewing() const { return std::any_of (bits.begin(), bits.end(), [this] (const Bit& b) { return b.back && time - b.t > 0.35f && time - b.t < 1.2f; }); }
    static std::vector<P> route (int r) { const auto& m = organ (r); switch (r) { case Rumen: return { { 206, 150 }, { 264, 136 }, { 330, 120 }, { 430, 92 }, { 560, 104 }, { m.x - 60, m.y } }; case Reticulum: return { { 206, 150 }, { 264, 136 }, { 330, 128 }, { m.x, m.y } }; case Omasum: return { { 206, 150 }, { 264, 136 }, { 330, 120 }, { 410, 104 }, { m.x, m.y } }; default: return { { 206, 150 }, { 264, 136 }, { 330, 120 }, { 410, 112 }, { 442, 150 }, { m.x, m.y } }; } }
    void bubble (Graphics& g, const String& s, float x, float y, float z) const { const float w = widthOf (pixel (z), s) + 16; g.setColour (yellow); g.fillRect (x - w, y - z * 0.8f, w, z * 1.05f); Path p; p.addTriangle (x - 14, y + z * 0.2f, x + 6, y + z * 0.2f + 12, x - 2, y + z * 0.1f); g.fillPath (p); text (g, s, x - w + 8, y, dark, z); }

    //==========================================================================
    // Ohne Kuehe: der Hall als Landschaft. Jede Linie ist ein Augenblick, links Baesse, rechts Hoehen. Neues entsteht vorne in Gelb und zieht nach hinten weg,
    // darum sieht man Laenge, Echos und Klangfarbe direkt. Jeder Raum hat seine eigene Linie.
    static constexpr int kBands = 84, kRows = 24, kFrames = 4;
    using Row = std::array<float, kBands>;
    void spectrum (const cow::Tap& t, Row& out)
    {
        constexpr int n = 4096; const int end = en.tapNow.load(); for (int i = 0; i < n; ++i) fftData[(size_t) i] = t.get (end - n + i) * (0.5f - 0.5f * std::cos (MathConstants<float>::twoPi * (float) i / n)); std::fill (fftData.begin() + n, fftData.end(), 0.0f); fft.performFrequencyOnlyForwardTransform (fftData.data(), true);
        const float bin = (float) en.rate() / n; for (int b = 0; b < kBands; ++b)
        {
            auto hz = [] (float z) { return 45.0f * std::pow (300.0f, z / kBands); }; const float a = hz ((float) b) / bin, c = jmax (a + 1, hz ((float) b + 1) / bin); float m = 0; for (int k = (int) a; k <= (int) c && k < n / 2; ++k) m = jmax (m, fftData[(size_t) k]);
            const float db = Decibels::gainToDecibels (m * 4 / n, -120.0f) + 3.2f * std::log2 (hz ((float) b) / 1000); out[(size_t) b] = std::pow (jlimit (0.0f, 1.0f, (db + 82) / 57), 1.75f);
        }
        Row soft = out; for (int b = 1; b < kBands - 1; ++b) out[(size_t) b] = 0.25f * soft[(size_t) b - 1] + 0.5f * soft[(size_t) b] + 0.25f * soft[(size_t) b + 1];
    }
    void growField()
    {
        Row now {}, dry {}; if (running && live.on) { spectrum (en.wetTap, now); spectrum (en.inTap, dry); }
        for (size_t b = 0; b < kBands; ++b) { front[b] += (now[b] - front[b]) * (now[b] > front[b] ? 0.6f : 0.3f); fresh[b] += (dry[b] - fresh[b]) * (dry[b] > fresh[b] ? 0.7f : 0.25f); }
        if (++rowAge >= kFrames) { rowAge = 0; rowAt = (rowAt + kRows - 1) % kRows; rows[(size_t) rowAt] = front; }
    }
    void paintField (Graphics& g) const
    {
        const auto& v = live.v; const float deep = 1.1f + v[Belly] * 1.9f, horizon = 104, ground = 256, mid = SW * 0.5f, sky = v[Night]; Graphics::ScopedSaveState save (g); g.reduceClipRegion (4, 36, SW - 8, 228);
        for (auto& q : stars) { const float w = 1 + q.c * 1.8f; g.setColour (Colour (0xffd9d0ff).withAlpha ((0.16f + 0.6f * sky) * (0.4f + 0.6f * q.a) + high * 0.4f * q.c)); g.fillRect (q.a * (SW - 24) + 10, q.b * 66 + 40, w, w); }
        const float tp = calm - tippedAt < 3.3f ? (calm - tippedAt) / 3.3f : -1; if (tp >= 0) g.addTransform (AffineTransform::rotation (std::sin (tp * MathConstants<float>::pi) * 0.13f, mid, 200));
        g.setGradientFill (ColourGradient (tint (0.62f, 0.18f + 0.6f * glow), mid, horizon - 6, tint (0.5f, 0), mid + 460, horizon - 6, true)); g.fillRect (0.0f, 0.0f, (float) SW, horizon + 60);
        for (int k = kRows - 1; k >= -1; --k)
        {
            const float age = k < 0 ? 0 : ((float) k + (float) rowAge / kFrames) / kRows, far = 1 / (1 + age * deep), full = 1 / (1 + deep), z = (far - full) / (1 - full), y = horizon + (ground - horizon) * z, half = 660 * (0.46f + 0.54f * z), high_ = 150 * (0.32f + 0.68f * z), fade = k < 0 ? 1.0f : jlimit (0.0f, 1.0f, (1 - age) * 4.0f) * (0.45f + 0.55f * z);
            const Row& row = k < 0 ? front : rows[(size_t) ((rowAt + k) % kRows)]; line (g, row, live.room, mid - half, 2 * half, y, high_, z, fade, false);
        }
        line (g, fresh, -1, mid - 660, 1320, ground, 150, 1, 1, true);
    }
    // room -1: das Signal am Eingang
    void line (Graphics& g, const Row& a, int room, float x, float w, float y, float h, float z, float fade, bool dry) const
    {
        Path p; const float step = w / (kBands - 1); auto edge = [] (int b) { return std::sin (MathConstants<float>::halfPi * jmin (1.0f, jmin ((float) b, (float) (kBands - 1 - b)) / 14)); }; auto up = [&] (int b) { return a[(size_t) b] * edge (b) * h; };
        // unten Violett, in der Mitte die Farbe von MOOD, die Spitzen hell. Hinten verblasst alles
        const Colour top = dry ? yellow : Colour (0xffff7fc0).withAlpha (fade), body_ = dry ? yellow : tint (0.7f, fade), low_ = dry ? yellow.withAlpha (0.25f) : violet.withAlpha (0.55f * fade);
        if (! dry)   // dunkler Hang davor, damit die hinteren Linien verdeckt sind
        {
            Path f; f.startNewSubPath (x, y); for (int b = 0; b < kBands; ++b) { float q = up (b); if (room == Abomasum) { q = std::round (q / (7 * z + 1)) * (7 * z + 1); f.lineTo (x + step * ((float) b - 0.5f), y - q); f.lineTo (x + step * ((float) b + 0.5f), y - q); } else f.lineTo (x + step * (float) b, y - q); } f.lineTo (x + w, y); f.closeSubPath();
            const Colour slope = tint (0.34f, 1).interpolatedWith (dark, 1 - 0.38f * fade).withAlpha (jmin (1.0f, fade * 2.5f)); if (z > 0.72f) g.setGradientFill (ColourGradient (slope, 0, y - h * 0.7f, dark, 0, y - 1, false)); else g.setColour (slope);   // Verlauf nur vorne, wo man ihn sieht: spart Rechenzeit
            g.fillPath (f);
        }
        const float thick = dry ? 2.0f : 0.9f + 1.7f * z; ColourGradient paint (top, 0, y - h * 0.62f, low_, 0, y, false); paint.addColour (0.5, body_); paint.addColour (0.85, body_.interpolatedWith (low_, 0.4f)); g.setGradientFill (paint);
        if (room == Omasum) { for (int b = 0; b < kBands; ++b) { const float q = up (b); p.addRectangle (x + step * (float) b - thick * 0.5f, y - q, thick, q + 1.2f); } g.fillPath (p); return; }   // Platte: feine Blaetter
        if (room == Reticulum) { const int n = kBands * 4; for (int i = 0; i <= n; ++i) { const float q = (float) i / 4; const int b = jmin (kBands - 2, (int) q); const float u = up (b) + (up (b + 1) - up (b)) * (q - (float) b), c = q * 2.6f, rr = (1 + 5.5f * jmin (1.0f, u / 18)) * z; const P v (x + step * q + std::cos (c) * rr * 1.1f, y - u + std::sin (c) * rr); if (i) p.lineTo (v); else p.startNewSubPath (v); } stroke (g, p, thick * 0.8f); return; }   // Feder: die Linie ist gewickelt
        if (room == Abomasum) { const float grid = 7 * z + 1; for (int b = 0; b < kBands; ++b) { const float q = std::round (up (b) / grid) * grid, l = x + step * ((float) b - 0.5f); if (b) p.lineTo (l, y - q); else p.startNewSubPath (l, y - q); p.lineTo (l + step, y - q); } g.strokePath (p, PathStrokeType (thick)); return; }   // Digital: Stufen
        P last; for (int b = 0; b < kBands; ++b) { const P v (x + step * (float) b, y - up (b)); if (b) p.quadraticTo (last, (last + v) * 0.5f); else p.startNewSubPath (v); last = v; } p.lineTo (last); stroke (g, p, thick);
    }
    void paintMain (Graphics& g) override
    {
        if (! proc.motion) { paintField (g); top (g); motionSwitch (g); text (g, "DECAY " + (live.hold ? String ("FOREVER") : seconds()), 18, 282, pale, 20); return; }
        const auto& v = live.v; const float shine = idle(), night = v[Night], nz = night > 0.02f && running ? en.nightPos.load() : 0, inhale = night * jlimit (0.0f, 1.0f, nz) * nz;
        if (proc.motion) { space[0] = std::fmod (space[0] + (0.0004f + shine * 0.0035f), 1.0f); space[1] = std::fmod (space[1] + 0.0018f + shine * 0.012f, 1.0f); }
        const Colour line = mint, skin (0xff0c1430); Path grid; for (float x = 42; x < SW - 8; x += 40) grid.addLineSegment ({ x, 40, x, 262 }, 1); for (float y = 62; y < 262; y += 40) grid.addLineSegment ({ 10, y, SW - 10, y }, 1); g.setColour (Colour (0xff3b2f78).withAlpha (0.4f)); g.fillPath (grid);
        {
            Graphics::ScopedSaveState clip (g); g.reduceClipRegion (4, 4, SW - 8, 282); const float dash[] = { 6, 5 }; g.setColour (violet); g.drawDashedLine ({ 10, 263, SW - 10, 263 }, dash, 2, 1.5f); g.addTransform (AffineTransform::translation (left, 0));
            if (night > 0.02f) { g.setColour (Colour (0xffd9d0ff).withAlpha (night)); for (auto& q : stars) { const float w = 1 + q.c * 2; g.fillRect (q.a * (SW - 14) + 6 - left, q.b * 120 + 32, w, w); } g.fillPath (ellipse (410, 44, 18 + inhale * 7, 18 + inhale * 7)); g.setColour (dark); g.fillPath (ellipse (419, 38, 15 + inhale * 4, 15 + inhale * 4)); }
            // Herde
            const int herd = v[Herd] < 0.02f ? 0 : jlimit (1, 4, (int) std::ceil (v[Herd] * 4 - 0.08f)); for (int k = 0; k < herd; ++k) { Graphics::ScopedSaveState s (g); const float at[] = { -52, 500, 130, 330 }, sway = std::sin (time * (0.5f + (float) k * 0.13f) + (float) k * 2) * 4 * (1 - asleep); g.addTransform (AffineTransform::scale (0.42f).translated (at[k] + sway, 268 * 0.58f - 6)); const Colour c = Colour (0xff9a86ff).withAlpha (0.35f + v[Herd] * 0.45f), f (0xff120e30); legs (g, f, c, 4, 0); solid (g, body (10), f, c, 4); head (g, f, c, 4, 0, 0, asleep > 0.5f ? 0.0f : 1.0f); }

            const float hic = phase (Hics, 0.4f), bu = phase (Burps, 1.15f), fk = phase (Flicks, 0.45f), tp = phase (Tips, 3.3f), pi = MathConstants<float>::pi; const bool mooing = v[Moo] > 0.05f && glow > 0.12f;
            float flip = 1; if (tp >= 0) flip = tp < 0.33f ? std::cos (tp / 0.33f * pi) : tp < 0.52f ? -1.0f : -std::cos ((tp - 0.52f) / 0.48f * pi);
            const bool chews = chewing(); const auto way = route (live.room);
            {
                Graphics::ScopedSaveState cow (g); const float jump = hic >= 0 ? std::sin (hic * pi) * -13 * (0.4f + v[Hiccup] * 0.6f) : 0; auto t = AffineTransform::translation (0, jump); if (flip != 1) t = AffineTransform::translation (0, -168).scaled (1, std::abs (flip) < 0.06f ? 0.06f : flip).translated (0, 168 + jump); g.addTransform (t);
                const float sink = asleep * asleep * (3 - 2 * asleep), drop = 46 * sink, nod = 52 * sink, breath = std::sin (time * (1.2f - 0.4f * sink)) * (2 + 2 * sink);
                legs (g, skin, line, 2.6f, drop);
                {
                    Graphics::ScopedSaveState trunk (g); g.addTransform (AffineTransform::translation (0, drop)); tail (g, skin, line, fk >= 0 ? std::sin (fk * pi) * v[Flick] : 0);
                    if (sink < 0.6f) { const float d = v[Belly] * 14; Path u; u.startNewSubPath (684, 206); u.quadraticTo (684, 236 + d, 710, 236 + d); u.quadraticTo (736, 236 + d, 736, 204); solid (g, u, Colour (0xff3a1838), rose, 2.6f); for (float x : { 700.0f, 720.0f }) { Path q; q.startNewSubPath (x, 235 + d); q.lineTo (x, 242 + d); stroke (g, q, 2.6f); } }
                    Path neck; neck.startNewSubPath (276, 78 + nod); neck.quadraticTo (304, 88 + nod * 0.5f, 342, 90); neck.lineTo (330, 170); neck.quadraticTo (296, 166 + nod * 0.4f, 268, 146 + nod); solid (g, neck, skin, line, 2.6f);
                    const Path hull = body ((v[Belly] * 40 + low * 10 + breath + inhale * 16) * (1 - 0.8f * sink)); g.setColour (skin); g.fillPath (hull);
                    {
                        Graphics::ScopedSaveState inside (g); g.reduceClipRegion (hull); g.setColour (violet.withAlpha (0.16f)); g.fillPath (ellipse (590, 84, 62, 34)); g.fillPath (ellipse (785, 170, 42, 40)); g.fillPath (ellipse (342, 118, 30, 26));
                        Path ribs; for (int k = 0; k < 11; ++k) { const float x = (float) k * 36; ribs.startNewSubPath (356 + x, 84); ribs.quadraticTo (338 + x, 150, 362 + x, 216); } g.setColour (line.withAlpha (0.2f)); stroke (g, ribs, 4); Path spine; spine.startNewSubPath (334, 100); spine.quadraticTo (560, 76, 806, 100); const float gap[] = { 9, 6 }; Path bones; PathStrokeType (7).createDashedStroke (bones, spine, gap, 2); g.fillPath (bones);
                    }
                    g.setColour (line); stroke (g, hull, 2.6f);
                    auto shift = [nod] (P p) { return p.x < 300 ? P (p.x, p.y + nod) : p; }; Path pipe; for (size_t k = 0; k < way.size(); ++k) if (k) pipe.lineTo (shift (way[k])); else pipe.startNewSubPath (shift (way[k])); g.setColour (plum); stroke (g, pipe, 12); g.setColour (tint (0.6f, 0.35f)); stroke (g, pipe, 2);
                    for (int i : { 1, 2, 3, 0 }) stomach (g, i, live.room == i ? shine : 0);
                    for (auto& b : bits) { const float q = time - b.t; if (q < 0 || b.room >= 0) continue; float p = q / 0.55f; if (b.back) p = q < 0.5f ? 1 - q / 0.5f : (q - 0.5f) / 0.55f; p = jmin (p, 1.0f); const float f = jlimit (0.0f, 0.9999f, p) * (float) (way.size() - 1); const auto k = (size_t) f; const P at = shift (way[k] + (way[k + 1] - way[k]) * (f - (float) k)); const float r = (4 + b.size * 5) * (0.6f + v[Gulp] * 0.7f); g.setColour (b.back ? pink : yellow); g.fillPath (ellipse (at.x, at.y, r, r)); }
                    const float open = jlimit (0.0f, 1.1f, live.hold ? 0.0f : jmax (jmax (input * 2.2f * (0.4f + v[Gulp]), chews ? 0.35f + 0.35f * std::sin (time * 9) : 0.0f), jmax (bu >= 0 ? std::sin (bu * pi) * 1.1f : 0.0f, mooing ? 0.2f + vow * 0.8f : 0.0f)));
                    g.addTransform (AffineTransform::translation (0, nod)); head (g, skin, line, 2.6f, sink > 0.3f ? 0 : open, live.hold ? 0.85f + std::sin (time * 16) * 0.05f : 0, live.hold ? 1.5f : tp >= 0 ? 1.4f : sink > 0.3f || std::fmod (time, 4.7f) < 0.13f ? 0.0f : night > 0.5f ? 0.45f : 1.0f);
                }
            }
            for (auto& p : puffs) { const float q = (time - p.t) / 4, r = p.r * (1 + q * 1.6f), x = p.x + std::sin (q * 5 + p.r) * 12, y = p.y - q * 100; g.setGradientFill (ColourGradient (tint (0.66f, std::sin (q * pi) * 0.32f), x, y, tint (0.66f, 0), x + r, y, true)); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
            if (asleep < 0.5f) { wave (g, en.inTap, 14, 154, 157, 34, yellow.withAlpha (running && input > 0.003f ? 1.0f : 0.5f), true); }
            if (v[Flick] > 0.02f && asleep < 0.3f) { const float a = time * 3, x = 846 + std::sin (a * 1.7f) * 9 + (fk >= 0 ? fk * 12 : 0), y = 74 + std::cos (a * 2.3f) * 9; g.setColour (yellow); g.fillRect (x, y, 4.0f, 3.0f); g.fillRect (x + (std::sin (time * 60) > 0 ? -2.0f : 3.0f), y - 3, 3.0f, 2.0f); }
            if (asleep > 0.6f) for (int k = 0; k < 3; ++k) { const float q = std::fmod (time * 0.3f + (float) k / 3, 1.0f); text (g, "Z", 176 - q * 46 + std::sin (q * 6) * 5, 170 - q * 90, yellow.withAlpha (std::sin (q * pi) * (asleep - 0.6f) * 2.5f), 20 + q * 16); }
            else if (bu >= 0 && flip == 1) bubble (g, "BURP", 172 - bu * 26, 112 - bu * 30, 24 + std::sin (bu * pi) * 12); else if (hic >= 0) bubble (g, "HIC", 170, 108, 26); else if (live.hold) bubble (g, "HMPF", 170, 108, 24); else if (mooing) bubble (g, "M" + String::repeatedString (vow < 0.4f ? "U" : "O", 2 + roundToInt (vow * 5)), 170, 108, 26);
        }
        top (g); motionSwitch (g); text (g, "DECAY " + (live.hold ? String ("FOREVER") : seconds()), 18, 282, pale, 20);
    }
    // Kleiner Schieber unten rechts im Display: haelt nur die Deko an
    static Rectangle<float> motionArea() { return { SW - 96.0f, 266, 84, 20 }; }
    // Kopfzeile: links die Presets, ganz rechts nur UNDO und REDO, jeder Pfeil in seinem Kasten (Regel vom 30.12.2026)
    void top (Graphics& g)
    {
        header (g, 0, {}); if (turnOver >= 0) text (g, turnOver ? "REDO" : "UNDO", turnBox (0).getX() - 18, 28, (turnOver ? proc.history.canRedo() : proc.history.canUndo()) ? mint : pale.withAlpha (0.45f), 24, 2);
        // Unten in der Mitte: was man gerade dreht, sonst der Magen (Tim, 30.12.2026)
        const bool told = Time::getMillisecondCounter() < msgUntil; const String a0 = told ? msgA : String (kRoomNames[live.room]), b0 = told ? msgB : String (kRoomKinds[live.room]); const auto f = pixel (20); const float w = widthOf (f, a0), x0 = SW * 0.5f - (w + 9 + widthOf (f, b0)) / 2;
        text (g, a0, x0, 282, told ? rose : Colour (0xffd63a7a), 20); text (g, b0, x0 + w + 9, 282, told ? mint : pale, 20);
        for (int i = 0; i < 2; ++i)
        {
            const auto r = turnBox (i); const bool can = i ? proc.history.canRedo() : proc.history.canUndo(), hot = turnOver == i && can; const auto t = AffineTransform::scale (i ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
            g.setColour (hot ? Colour (0xffc9a8ff) : Colour (0xff33265f).withAlpha (can ? 1.0f : 0.65f)); g.fillRect (r); Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
            g.setColour (can ? (hot ? dark : mint) : pale.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
        }
    }
    static Rectangle<float> turnBox (int i) { return { SW - 86.0f + 40 * (float) i, 7, 36, 24 }; }
    int turnAt (P p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    void motionSwitch (Graphics& g) const
    {
        const bool on = proc.motion; const Colour c = on ? mint : pale.withAlpha (0.7f); text (g, "COWS", SW - 48, 282, pale.withAlpha (on ? 0.9f : 0.6f), 18, 2);
        const Rectangle<float> r (SW - 40.0f, 270, 24, 12); g.setColour (c.withAlpha (on ? 0.25f : 0.0f)); g.fillRoundedRectangle (r, 6); g.setColour (c); g.drawRoundedRectangle (r, 6, 1.4f); g.fillEllipse (on ? r.getRight() - 10 : r.getX() + 2, r.getY() + 2, 8, 8);
    }
    String seconds() const { const double s = decaySeconds (live.v[Digest], live.room); return (s < 10 ? String (s, 1) : String (roundToInt (s))) + " S"; }
    void wave (Graphics& g, const cow::Tap& t, float x, float w, float y, float h, Colour c, bool taper) const
    {
        Path p; const int points = 78, step = 11, end = en.tapNow.load() - 4; for (int i = 0; i < points; ++i) { const float z = running ? jlimit (-1.0f, 1.0f, t.get (end - (points - i) * step) * 1.8f) * h * (taper ? 1 - (float) i / 110 : 1) : 0, a = x + w * (float) i / (points - 1); if (i) p.lineTo (a, y - z); else p.startNewSubPath (a, y - z); } g.setColour (c); stroke (g, p, 2);
    }
    //==========================================================================
    int roomAt (P p) const { if (browser || ! proc.motion) return -1; p.x -= left; if (asleep < 0.3f && phase (Tips, 3.3f) < 0) for (int i : { 1, 2, 3, 0 }) { const auto& o = organ (i); const float a = (p.x - o.x) / o.a, b = (p.y - o.y) / o.b; if (a * a + b * b < 1.1f) return i; } return -1; }
    void clickMain (const MouseEvent& e) override
    {
        if (const int k = turnAt (e.position); k >= 0) { ed.turn (k == 1); return; }
        if (motionArea().contains (e.position)) { ed.setMotion (! proc.motion); return; }
        const int r = roomAt (e.position); quietSince = time; if (r >= 0) { pick (r); return; }
        if (proc.motion && e.position.x > 180 + left && e.position.x < 850 + left && e.position.y > 44) tipOver();
    }
    String tipMain (P p) override
    {
        if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too.";
        if (motionArea().contains (p)) return "On you see the cows. Off you see only the sound: the reverb as a landscape.";
        if (! proc.motion && p.y > 40 && p.y < 262) return "The reverb as a landscape: lows left, highs right. New sound starts in front and drifts away. The yellow line is your input.";
        static const char* rooms[] = { "RUMEN: deep space, huge and soft. Click to choose it.", "RETICULUM: a spring that rattles with every hit. Click to choose it.", "OMASUM: a plate, dense and smooth. Click to choose it.", "ABOMASUM: digital reverb from the 70s, grainy and warm. Click to choose it." };
        if (const int r = roomAt (p); r >= 0) return rooms[r]; if (p.y > 266 && p.x < 260) return "How long the reverb takes to die away.";
        return p.x > 180 + left && p.x < 850 + left && p.y > 44 ? "Your sound goes in at the front and is digested in one of four stomachs. Click the cow and she falls over." : "";
    }
    void pick (int r) { if (proc.value ("hold") > 0.5f && r != roundToInt (proc.value ("room"))) { message ("HOLD IT IN", "RELEASE FIRST"); return; } proc.setParam ("room", (float) r); proc.dirty = true; message (kRoomNames[r], kRoomKinds[r]); }
    bool tipping() const { return phase (Tips, 3.3f) >= 0 || calm - tippedAt < 3.3f; }
    void tipOver() { if (tipping()) return; quietSince = time; proc.setParam ("tip", 1); tipOff = 8; message ("TIPPING", "SORRY COW"); if (! running) { started[Tips] = proc.motion ? time : -99; tippedAt = calm; } }
    void mouseMove (const MouseEvent& e) override { const int r = roomAt (e.position); const int k = turnAt (e.position); if (r != over || k != turnOver) { over = r; turnOver = k; repaint(); } }
    void mouseExit (const MouseEvent&) override { over = turnOver = -1; }
    dsp::FFT fft { 12 }; std::array<float, 8192> fftData {}; std::array<Row, kRows> rows {}; Row front {}, fresh {}; int rowAt = 0, rowAge = 0;
    RumiEditor& ed; RumiProcessor& proc; Engine& en; Settings live; std::array<Star, 60> stars; std::vector<Bit> bits; std::vector<Puff> puffs; std::array<int, kEvents> seen {}; Random random; double lastMs = 0;
    float time = 100, calm = 100, tippedAt = -99, started[kEvents] { -99, -99, -99, -99, -99, -99 }, glow = 0, input = 0, vow = 0, asleep = 0, quietSince = 100, space[2] {}, tailNow = 0, low = 0, high = 0, lp = 0, hp = 0; int lastTap = 0, heardTo = 0, tipOff = 0, over = -1, turnOver = -1; bool running = false;
};

//==============================================================================
// Pegel im eigenen Fenster: links was hineingeht, rechts die Summe nach LEVEL. Die Spitze bleibt kurz stehen
struct RumiEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (Engine& e) : en (e) { setTitle ("Level"); setTooltip ("Level going in and coming out. Match them with LEVEL. In the pink it gets too loud."); }
    static constexpr int count = 30;
    void tick (bool running)
    {
        for (int k = 0; k < 2; ++k) { const float a = running ? (k ? en.outLevel : en.inLevel).load() : 0, want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (a, -60.0f) + 48) / 48); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        const std::array<int, 4> now { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (now != shown) { shown = now; repaint(); }
    }
    static int bars (float v) { return roundToInt (v * count); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 22.0f : 6.0f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1; g.setColour ((i > 26 ? pink : i > 20 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, 250 - (float) i * 8, 12.0f, 5.5f); }
            text (g, k ? "OUT" : "IN", k ? 27.0f : 11.0f, 275, pale, 13, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    Engine& en; float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

// Klickschalter mit Nase fuer die vier Maegen, Bilder aus MOO-BIUS: 7 x 7 Stellungen von links nach rechts
struct RumiEditor::Selector : Component, SettableTooltipClient
{
    explicit Selector (RumiEditor& e) : ed (e), strip (picture (BinaryData::nase_jpg, BinaryData::nase_jpgSize)) { setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("Stomach"); }
    int room() const { return roundToInt (ed.proc.value ("room")); }
    void tick() { const float want = (float) room() / 3; if (std::abs (want - drawn) < 0.002f) return; drawn += (want - drawn) * 0.45f; repaint(); }
    void paint (Graphics& g) override { const int f = roundToInt (jlimit (0.0f, 1.0f, drawn) * 48), z = strip.getWidth() / 7; g.setImageResamplingQuality (Graphics::highResamplingQuality); Path round; round.addEllipse (getLocalBounds().toFloat().reduced (0.5f)); g.reduceClipRegion (round); g.drawImage (strip, 0, 0, getWidth(), getHeight(), f % 7 * z, f / 7 * z, z, z); }
    void mouseDown (const MouseEvent&) override { start = room(); moved = false; }
    void mouseDrag (const MouseEvent& e) override { const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()); if (std::abs (d) > 8) moved = true; const int r = jlimit (0, 3, start + roundToInt (d / 45)); if (moved && r != room()) ed.xray->pick (r); }
    void mouseUp (const MouseEvent&) override { if (! moved) ed.xray->pick ((room() + 1) % kRooms); }
    RumiEditor& ed; Image strip; float drawn = 0; int start = 0; bool moved = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
namespace
{
struct Spot { float x, y, r; const char* sub; };   // sub: der einfache Name, erscheint nur unter der Maus (nullptr: keiner)
const float nameY[] = { 621, 823 }, subY[] = { 645, 842 };
const Spot spots[kKnobs] = { { 1024, 767, 35, nullptr }, { 446, 540, 54, "SIZE" }, { 580, 540, 54, "DECAY" }, { 700, 550, 40, "DENSITY" }, { 796, 550, 40, "TONE" },
    { 78, 768, 32, "ECHO" }, { 510, 768, 32, "SWELL" }, { 610, 768, 32, "VOWELS" }, { 278, 768, 32, "GATE" }, { 178, 768, 32, "STUTTER" }, { 710, 768, 32, "DETUNE" }, { 378, 768, 32, "REVERSE" }, { 832, 768, 27, nullptr }, { 908, 768, 27, nullptr }, { 1124, 768, 32, nullptr } };
const Point<float> lamps[11] = { { 128, 566 }, { 161, 509 }, { 227, 509 }, { 260, 566 }, { 126, 744 }, { 558, 744 }, { 658, 744 }, { 326, 744 }, { 226, 744 }, { 758, 744 }, { 426, 744 } };   // erst die Maegen, dann CHEW bis NIGHT
const Point<float> stomachs[kRooms] = { { 91, 604 }, { 91, 504 }, { 297, 504 }, { 297, 604 } };
const char* const hints[kKnobs] = {
    "Left is only your signal, right is only reverb. On a return track turn it all the way to WET.", "Size of the room. Small sounds like a box, big like a hall.", "How long the reverb rings.", "Left you hear single echoes, right a thick cloud. It also makes the tail move more.", "Left the tail gets darker, right it stays bright.",
    "The reverb comes back in time with the song, quieter and darker each time. 0 is off.", "When you stop playing, the reverb swells up once and drops in pitch. 0 is off.", "The cow sings the reverb: it slowly opens and closes its mouth. 0 is off.", "Swishes the reverb away on every offbeat. 0 is off.", "Now and then the reverb gets stuck and stutters in time. More makes it happen more often. 0 is off.", "Several detuned reverbs, spread wide. 0 is off.", "The reverb plays backwards and breathes in towards the beat. 0 is off.",
    "Takes the lows out of the reverb only. All the way left is off.", "Takes the highs out of the reverb only. All the way right is off.", "Volume of everything that comes out, dry and wet. The middle is 0 dB. Presets leave it alone." };
struct Tag { const char* name; float x, y; };
const Tag tags[] = { { "STOMACH", 34, 451 }, { "ROOM", 386, 451 }, { "HANDS ON", 878, 451 }, { "LUCK", 1152, 451 }, { "IN TIME", 34, 695 }, { "COW", 466, 695 }, { "EQ", 798, 695 }, { "OUTPUT", 974, 695 } };   // 10 und 5 px von der Plattenecke
// Reihenfolge der einfachen Namen: alle Regler, dann HOLD IT IN, TIP THE COW, RANDOM, dann die vier Maegen
struct Plain { const char* text; float x, y; Rectangle<float> area; };   // area: hier muss die Maus sein
Plain plainName (int i)
{
    if (i < kKnobs) { const auto& s = spots[i]; const float y = subY[s.y > 700]; return { s.sub, s.x, y, Rectangle<float>::leftTopRightBottom (s.x - jmax (46.0f, s.r), s.y - s.r, s.x + jmax (46.0f, s.r), y + 10) }; }
    static const Plain buttons[] = { { "FREEZE", 935, subY[0], { 885, 494, 100, 161 } }, { "TAPE STOP", 1059, subY[0], { 1003, 508, 112, 147 } }, { "DICE", 1199, subY[0], { 1159, 512, 80, 143 } } }; if (i < kKnobs + 3) return buttons[i - kKnobs];
    static const char* const rooms[] = { "DEEP SPACE", "SPRING", "PLATE", "DIGITAL" }; const int k = i - kKnobs - 3; return { rooms[k], stomachs[k].x, stomachs[k].y + 20, Rectangle<float> (104, 52).withCentre (stomachs[k].translated (0, 9)) };
}
}
RumiEditor::RumiEditor (RumiProcessor& p) : CowEditor (p, 938, "RUMI-NATE", "FOUR STOMACHS NO HURRY", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "RUMI-NATE"), rumiProc (p)
{
    auto x = std::make_unique<Xray> (*this); xray = x.get(); setScreen (std::move (x), 130);
    for (int k = 0; k < kKnobs; ++k)
    {
        const char* name = kKnobNames[k]; static_assert (std::size (spots) == kKnobs); const String id = RumiProcessor::knobId (k); const auto& s = spots[k]; const String label = k == Gulp ? "" : k == LowCut ? "LOW" : k == HighCut ? "HIGH" : name;
        addKnob ({ [label] { return label; }, [id] { return id; }, s.x, s.y, s.r, nameY[s.y > 700], s.r > 50 ? 28.0f : s.r > 39 ? 24.0f : 21.0f, k, name, String (hints[k]) + (k == Gulp ? "" : " Double-click resets it.") });
    }
    addPress ({ 885, 494, 100, 100 }, "Hold it in", [this] { hold(); }, "Freezes the reverb for as long as you like. What you play next stays dry on top."); addPress ({ 1020, 511, 78, 78 }, "Tip the cow", [this] { xray->tipOver(); }, "The cow falls over and drags the reverb down in pitch. Then she gets up again."); addPress ({ 1164, 515, 70, 70 }, "Random", [this] { proc.randomise(); flash = 6; screen->browser = false; }, "Rolls a new reverb: stomach, room and extras. LEVEL and EQ stay."); addPress ({ 1173, 735, 66, 66 }, "On", [this] { toggle ("on", "RUMI-NATE"); }, "Off lets your original sound through, untouched.");
    meter = std::make_unique<Meter> (p.engine); place (*meter, { 1200, 130, 40, 290 }); selector = std::make_unique<Selector> (*this); place (*selector, Rectangle<int> (116, 116).withCentre ({ 194, 566 }));
    for (int i = 0; i < kRooms; ++i) { static const char* what[] = { "Deep space, huge and soft.", "A spring that rattles with every hit.", "A plate, dense and smooth.", "Digital reverb from the 70s, grainy and warm." }; addPress (Rectangle<float> (100, 44).withCentre (stomachs[i].translated (0, 10)).toNearestInt(), kRoomNames[i], [this, i] { xray->pick (i); }, what[i]); addPress (Rectangle<float> (24, 24).withCentre (lamps[i]).toNearestInt(), kRoomNames[i], [this, i] { xray->pick (i); }, what[i]); }
    selector->setTooltip ("Four stomachs, four rooms. Click for the next one or drag to pick. HOLD IT IN locks it."); finish(); updates.attach (content(), *badge, screen->getBoundsInParent().reduced (3), pixelFace(), "rumi-nate", "RUMI-NATE", JucePlugin_VersionString);
    hood.attach (content(), *badge, pixelFace(), "RUMI-NATE", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); rumiProc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
RumiEditor::~RumiEditor() = default;
void RumiEditor::turn (bool forward) { const auto what = forward ? rumiProc.history.redo() : rumiProc.history.undo(); say (forward ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); redraw(); }
void RumiEditor::hold() { const bool h = proc.value ("hold") > 0.5f; proc.setParam ("hold", h ? 0.0f : 1.0f); say ("HOLD IT IN", h ? "RELEASED" : "HMMMPF"); }
int RumiEditor::lights() const { return (proc.value ("hold") > 0.5f ? 1 : 0) | (proc.value ("on") > 0.5f ? 2 : 0) | (tipping() ? 4 : 0); }
bool RumiEditor::tipping() const { return xray != nullptr && xray->tipping(); }
String RumiEditor::knobText (int i) const
{
    const auto s = rumiProc.settings(); const float v = s.v[(size_t) i]; const String pc = String (roundToInt (v * 100)) + "%";
    switch (i) { case Gulp: return v < 0.005f ? String ("DRY 100%") : v > 0.995f ? String ("WET 100%") : "WET " + pc; case Belly: return "SIZE " + String (roundToInt (sizeMetres (v))) + " M"; case Digest: { const double d = decaySeconds (v, s.room); return "DECAY " + (d < 10 ? String (d, 1) : String (roundToInt (d))) + " S"; } case Gas: return "DIFFUSION " + pc; case Mood: return (v < 0.35f ? "DARK " : v > 0.65f ? "BRIGHT " : "MILD ") + pc; case LowCut: return v < 0.015f ? String ("OFF") : String (roundToInt (lowCutHz (v))) + " HZ"; case Level: { const double d = levelDb (v); return (d > 0.05 ? "+" : "") + String (std::abs (d) < 0.05 ? 0.0 : d, 1) + " DB"; } case HighCut: { const double f = highCutHz (v); return v > 0.985f ? String ("OFF") : f < 9950 ? String (f / 1000, 1) + " KHZ" : String (roundToInt (f / 1000)) + " KHZ"; } default: return v < 0.015f ? String ("OFF") : pc; }
}
void RumiEditor::paintPanel (Graphics& g)
{
    for (int i = 0; i < 11; ++i) light (g, Rectangle<float> (20, 20).withCentre (lamps[i]), led[i], true, 8);
    if (proc.value ("hold") > 0.5f) light (g, { 895, 504, 80, 80 }, 1, true, 14); if (tipping()) light (g, { 1027, 518, 64, 64 }, 1, true, 12); if (flash > 0) light (g, { 1170, 521, 58, 58 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 1179, 741, 54, 54 }, 1, true, 12);
    for (auto& t : tags) tag (g, t.name, t.x, t.y);
    for (int i = 0; i < kRooms; ++i) handText (g, kRoomNames[i], stomachs[i].x, stomachs[i].y, 19, 1, ink);
    for (int i = 0; i < kPlain; ++i) if (const auto t = plainName (i); t.text != nullptr && plain[i] > 0.01f) handText (g, t.text, t.x, t.y, 17, 1, ink.withAlpha (0.85f * plain[i]), 0.45f);
    for (int k : { (int) LowCut, (int) HighCut }) handText (g, "CUT", spots[k].x, nameY[1] + 22, 21, 1, ink);
    handText (g, "HOLD IT IN", 935, nameY[0], 22, 1, ink); handText (g, "TIP THE COW", 1059, nameY[0], 20, 1, ink); handText (g, "RANDOM", 1199, nameY[0], 20, 1, ink); handText (g, "ON", 1206, nameY[1], 21, 1, ink);
    handText (g, "DRY", 1019, nameY[1], 21, 2, ink); handText (g, "WET", 1029, nameY[1], 21, 0, ink); g.setColour (ink); g.drawLine (1021.5f, nameY[1] + 8, 1026.5f, nameY[1] - 8, 2.0f);   // die Handschrift hat keinen Schraegstrich
}
void RumiEditor::tickPanel()
{
    if (xray == nullptr) return;
    // einfacher Name unter der Maus, beim Drehen bleibt er stehen. Ueber dem Drehschalter zeigen sich alle vier.
    const bool inside = probe.x >= 0 || isMouseOver (true); const auto at = probe.x >= 0 ? probe : (xray->getMouseXYRelative() + Point<int> (40, screenY)).toFloat(); const bool held = probe.x < 0 && isMouseButtonDown (true), dial = inside && at.getDistanceFrom ({ 194, 566 }) < 56;
    for (int i = 0; i < kPlain; ++i)
    {
        const auto t = plainName (i); if (t.text == nullptr) continue; if (! held) want[i] = inside && (t.area.contains (at) || (dial && i >= kKnobs + 3));
        const float to = want[i] ? 1.0f : 0.0f, now = std::abs (to - plain[i]) < 0.05f ? to : plain[i] + (to - plain[i]) * 0.45f; if (now != plain[i]) { plain[i] = now; redraw (Rectangle<float> (110, 26).withCentre ({ t.x, t.y }).toNearestInt()); }
    }
    const auto& s = xray->live; const auto& v = s.v; const bool on = s.on; const float pi = MathConstants<float>::pi; auto pulse = [&] (int e, float len) { const float p = xray->phase (e, len); return p < 0 ? 0.0f : std::sin (p * pi); };
    if (meter) { meter->setAlpha (on ? 1.0f : 0.35f); meter->tick (xray->running); } if (selector) selector->tick();
    float lit[11]; for (int i = 0; i < kRooms; ++i) lit[i] = s.room == i ? 1.0f : 0.0f;
    const float act[7] = { xray->chewing() ? 1.0f : 0.35f, 0.35f + 0.65f * pulse (Xray::Burps, 1.15f), 0.35f + 0.6f * jmin (1.0f, xray->glow * 2) * xray->vow, 0.3f + 0.7f * pulse (Xray::Flicks, 0.45f), 0.3f + 0.7f * pulse (Xray::Hics, 0.4f), 0.4f + 0.6f * xray->glow, 0.3f + 0.7f * (xray->running ? jlimit (0.0f, 1.0f, rumiProc.engine.nightPos.load()) : 0.0f) };
    for (int i = 0; i < 7; ++i) lit[4 + i] = on && v[(size_t) (Chew + i)] > 0.015f ? act[i] : 0;
    for (int i = 0; i < 11; ++i) if (std::abs (lit[i] - led[i]) > 0.03f || (lit[i] == 0 && led[i] != 0)) { led[i] = lit[i]; redraw (Rectangle<float> (40, 40).withCentre (lamps[i]).toNearestInt()); }
}
