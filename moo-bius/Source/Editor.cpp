#include "Editor.h"
#include <map>
#include <tuple>
using namespace cowui;
using namespace moo;

namespace
{
// Hinweis beim Drueberfahren: was man hoert, dazu die versteckte Bedienung
String tipFor (const String& n)
{
    static const std::map<String, String> h {
        { "TWIST", "Picks the effect. Click for the next one, drag with Shift to stop anywhere in between." }, { "SPEED", "Middle stands still, right rises, left falls, forever. The further out, the faster. The light in the ring wanders once per turn." },
        { "FEEDBACK", "Feeds the effect back into itself: from soft to singing. Double-click resets it." }, { "MIX", "Your dry sound against the effect. PHASE and FLANGE are deepest in the middle." },
        { "WIDE", "The right side goes its own way, fully up it runs backwards. At RING it is tuned higher instead. 0 is off." }, { "TUNE", String ("The pitch where the effect sits. In notes, only PHASE slides freely.") + String (PluginHostType::getPluginLoadedAs() == AudioProcessor::wrapperType_AudioUnit ? "" : " MIDI notes tune it too.") },
        { "FOLLOW", "The louder you play, the more the effect moves. 0 is off." }, { "DRUNK", "Speed and pitch stagger around, left and right on their own. 0 is sober." },
        { "STONED", "The movement gets stuck now and then and the sound goes dark. 0 is sober." }, { "SPACED OUT", "Echoes jump from side to side and run through the effect again each time. SYNC puts them in time. 0 is off." },
        { "PHASE", "Endless phaser: soft notches that climb or fall and never arrive." }, { "FLANGE", "Endless flanger, tuned to a note. With a lot of FEEDBACK it rings like a string." },
        { "SHIFT", "Frequency shifter: moves every tone up or down by the same amount, so chords turn strange and metallic." }, { "RING", "Ring modulator, tuned to a note: robots and bells." },
        { "DOWN", "Falls forever. Click to turn the direction around." }, { "STILL", "Click to stop the movement." }, { "UP", "Rises forever. Click to turn the direction around." },
        { "SYNC", "Puts SPEED and the echoes of SPACED OUT in time with the song." }, { "RANDOM", "Rolls a whole new sound. MILK-SHAKE stays as it is." }, { "ON", "Effect on or off, to compare with your original sound." },
        { "UNDO", "Undo: takes back the last change you made, a preset or RANDOM too." }, { "REDO", "Redo: brings back what you just took back." },
        { "COWS", "Off sends the cows out to graze, then the curves get the whole screen." }, { "BAND", "Drag sideways for TWIST, up and down for SPEED." }, { "NOTCHES", "What the effect does to your sound: the dips wander, bass on the left, treble on the right." }, { "SIDEBANDS", "Your sound in the middle, the new tones left and right of it." } };
    const auto i = h.find (n); jassert (i != h.end()); return i == h.end() ? String() : i->second;
}
// Klickschalter: Lampe und Schrift je Stellung
const Point<float> zoneLamp[4] = { { 72, 567 }, { 118, 487.3f }, { 210, 487.3f }, { 256, 567 } }, zoneName[4] = { { 72, 613 }, { 112, 457 }, { 216, 457 }, { 256, 613 } };
const Point<float> speedAt { 418, 567 }, wayAt[3] = { { 352, 643 }, { 418, 469 }, { 482, 643 } }; const char* const wayName[3] = { "DOWN", "STILL", "UP" };
Point<float> ringLamp (int i) { return speedAt.getPointOnCircumference (74, degreesToRadians (-135.0f + 270.0f * (float) i / 14)); }   // 15 Lampen, so wie der Strich am Knopf steht
constexpr float pi = MathConstants<float>::pi, tau = 2 * pi;
const Colour sky (0xff5a9bff), pinkCow (0xffff9cc4), stripeBack (0xff2a1a55);
float smooth (float x) { x = jlimit (0.0f, 1.0f, x); return x * x * (3 - 2 * x); }
String noteName (const Settings& s) { return MidiMessage::getMidiNoteName (roundToInt (noteOf (s)), true, true, 3); }
// 4.6 S UP, 6.5 HZ DOWN, 2 BARS UP
String speedText (const Settings& s, double bpm)
{
    const double f = ringing (s) ? wanderHz (s, bpm) : shiftHz (s, bpm), a = std::abs (f); if (f == 0) return "STANDING STILL"; const String way = f > 0 ? " UP" : " DOWN";
    if (s.sync) { const double b = a * 60 / bpm; if (b <= 0.251) { const int bars = roundToInt (0.25 / b); return String (bars) + (bars == 1 ? " BAR" : " BARS") + way; } if (b <= 16.01) return "1/" + String (roundToInt (b * 4)) + way; }
    return (a < 1 ? String (1 / a, 1) + " S" : a < 100 ? String (a, 1) + " HZ" : String (roundToInt (a)) + " HZ") + way;
}
String zoneText (const Settings& s) { const double T = zone (s); const int a = (int) std::floor (T + 0.12), b = (int) std::ceil (T - 0.12); return a >= b ? String (kZones[roundToInt (T)]) : String (kZones[a]) + " > " + kZones[b]; }
String tuneText (const Settings& s) { const String who = s.key >= 0 ? "MIDI " : ""; return zone (s) < 0.17 && s.key < 0 ? String (roundToInt (toneOf (s) * 4)) + " HZ" : who + noteName (s); }
}

//==============================================================================
// Eine Kuh laeuft endlos ueber ein Moebiusband. TWIST verdreht das Band, WIDE schickt eine zweite Kuh los, FEEDBACK macht Schattenkuehe
struct MooEditor::Stage : Screen
{
    Stage (MooEditor& e) : Screen (e.mooProc, 250, 804), ed (e), proc (e.mooProc), en (proc.engine) { setMouseCursor (MouseCursor::UpDownLeftRightResizeCursor); lastMs = Time::getMillisecondCounterHiRes(); live = proc.liveSettings(); turn = (float) zone (live); fold = proc.cows == 0 ? 1.0f : 0.0f; }
    using P = Point<float>; struct Spot { float x, y, tx, ty, nx, ny, th; };

    float mood (int k) const { return live.on ? live.v[(size_t) k] : 0; } float drunk() const { return mood (Drunk); } float stoned() const { return mood (Stoned); } float spaced() const { return mood (Spaced); }
    void tick() override
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; live = proc.liveSettings(); bpm = proc.bpmNow.load(); time += dt; turn += ((float) zone (live) - turn) * (1 - std::exp (-dt * 8)); fold = jlimit (0.0f, 1.0f, fold + (proc.cows == 0 ? dt : -dt) / 0.35f);
        const float heard = jlimit (0.0f, 1.0f, en.inLevel.load() * 1.4f); level += (heard - level) * (heard > level ? 0.5f : 0.12f);
        const double x = swing (live); const float sober = 1 - stoned() * 0.94f * jlimit (0.0f, 1.0f, 0.5f + 1.4f * std::sin (time * 0.9f)), way = (1 + drunk() * 0.9f * std::sin (time * 1.31f)) * sober;
        const float go = live.on ? (float) (std::copysign (std::pow (std::abs (x), 1.15), x) * (x == 0 ? 0 : 1)) * 1.7f * way * (1 + live.v[Follow] * level * 2) : 0, other = 1 - 2 * live.v[Wide];
        walk += dt * go; walk2 += dt * go * other; stripe += dt * go * 5; if (x != 0) dir += ((x > 0 ? 1.0f : -1.0f) - dir) * (1 - std::exp (-dt * 7));
        // Die Kurve rechts zeigt die echten Kerben. Schnelle Verschiebungen wuerden nur flimmern
        const double hz = shiftHz (live, bpm); if (std::abs (hz) < 3 && en.inLevel.load() > 1.0e-4f) { ph = en.phaseL.load() * tau; ph2 = en.phaseR.load() * tau; } else { const float d = (float) jlimit (-1.2, 1.2, hz) * tau * dt * way; ph = std::fmod (ph + d, tau); ph2 = std::fmod (ph2 + d * other, tau); }
    }

    //==========================================================================
    // Liegende Acht mit einem halben Dreh: nach einer Runde steht man auf der anderen Seite
    Spot at (float u) const
    {
        const float lap = std::floor (u / tau), m = u - lap * tau, a = 238, b = 50, tx = a * std::cos (m), ty = -2 * b * std::cos (2 * m), l = std::sqrt (tx * tx + ty * ty);
        return { 317 + a * std::sin (m), 129 - b * std::sin (2 * m), tx / l, ty / l, ty / l, -tx / l, lap * pi + pi * smooth ((m - 4.15f) / 1.15f) - std::pow (turn / 3, 1.4f) * 4.6f * std::sin (2 * m) * std::sin (m) };
    }
    float wave (float u) const { return drunk() * 7 * std::sin (u * 3 + time * 1.7f) + stoned() * 7 * std::sin (u * 2 - time * 0.5f); }
    P rim (float u, float v) const { const auto p = at (u); const float w = 17 + live.v[Follow] * level * 9, c = std::cos (p.th), s = std::sin (p.th); return { p.x + v * w * (c * 0.42f + s * p.nx), p.y + wave (u) + v * w * (c * 0.8f + s * p.ny) }; }
    Path edge (float a, float b, float v, P off = {}) const { Path p; const int n = jmax (2, (int) std::ceil ((b - a) / 0.06f)); for (int i = 0; i <= n; ++i) { const auto q = rim (a + (b - a) * (float) i / (float) n, v) + off; if (i) p.lineTo (q); else p.startNewSubPath (q); } return p; }
    void stripes (Graphics& g, float a, float b, float slant, const std::array<Colour, 4>& cols, float alpha, float off) const
    {
        constexpr int K = 28; const float st = tau / K, o = off / st, f = o - std::floor (o); const int i0 = (int) std::floor (o);
        for (int k = (int) std::floor (a / st) - 3; k <= (int) std::ceil (b / st) + 3; ++k) { const auto c = cols[(size_t) (((k - i0) % 4 + 4) % 4)]; if (c.isTransparent()) continue; const float u0 = ((float) k + f) * st; Path p; for (int j = 0; j <= 4; ++j) { const auto q = rim (u0 + (float) j * st / 4 - slant, -1.03f); if (j) p.lineTo (q); else p.startNewSubPath (q); } for (int j = 4; j >= 0; --j) p.lineTo (rim (u0 + (float) j * st / 4 + slant, 1.03f)); p.closeSubPath(); g.setColour (c.withAlpha (alpha)); g.fillPath (p); }
    }
    void band (Graphics& g, float a, float b) const
    {
        const float show = live.on ? 0.35f + jmin (0.65f, live.v[Mix] * 1.3f) : 0.3f; for (float v : { -1.0f, 1.0f }) { g.setColour (dark); g.strokePath (edge (a, b, v), PathStrokeType (9, PathStrokeType::curved, PathStrokeType::butt)); }
        Path body; { const int n = jmax (2, (int) std::ceil ((b - a) / 0.06f)); for (int i = 0; i <= n; ++i) { const auto q = rim (a + (b - a) * (float) i / (float) n, -1); if (i) body.lineTo (q); else body.startNewSubPath (q); } for (int i = n; i >= 0; --i) body.lineTo (rim (a + (b - a) * (float) i / (float) n, 1)); body.closeSubPath(); }
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (body); g.setColour (stripeBack); g.fillPath (body); const Colour none; stripes (g, a, b, 0.12f, { pink, none, mint, none }, show, stripe * 0.2f); const float ring = jlimit (0.0f, 1.0f, turn - 2); if (ring > 0.01f) stripes (g, a, b, -0.12f, { none, yellow, none, pink }, ring * 0.85f * show, -stripe * 0.2f);
            if (const float fl = jlimit (0.0f, 1.0f, 1 - std::abs (turn - 1)); fl > 0.01f) { g.setColour (dark.withAlpha (fl)); for (int i = -3; i <= 3; ++i) g.strokePath (edge (a, b, (float) i / 3.5f * (0.75f + 0.25f * std::sin (ph))), PathStrokeType (1.6f)); }
            for (float u = a; u < b; u += 0.1f) { const float d = std::abs (std::sin (at (u + 0.05f).th)); if (d < 0.25f) continue; Path q; q.startNewSubPath (rim (u, -1.03f)); q.lineTo (rim (u + 0.1f, -1.03f)); q.lineTo (rim (u + 0.1f, 1.03f)); q.lineTo (rim (u, 1.03f)); q.closeSubPath(); g.setColour (dark.withAlpha ((d - 0.25f) * 0.5f)); g.fillPath (q); }   // Schatten, wo sich das Band wegdreht
        }
        g.setColour (cream); for (float v : { -1.0f, 1.0f }) g.strokePath (edge (a, b, v), PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded));
    }
    // Kuh aus wenigen Formen, steht immer senkrecht auf dem Band
    void cow (Graphics& g, float u, Colour col, float alpha, float way) const
    {
        const auto p = at (u); const float up = std::cos (p.th), sy = (up < 0 ? -1.0f : 1.0f) * jmax (0.1f, std::abs (up)), sx = way < 0 ? -jmax (0.12f, -way) : jmax (0.12f, way), st = stoned(), sp = spaced(), step = u * 15;
        const auto t = AffineTransform::rotation (drunk() * 0.34f * std::sin (time * 1.7f)).scaled (sx, sy).translated (0, -sp * (12 + 4 * std::sin (time * 1.1f + u * 0.4f)) * sy).followedBy (AffineTransform (p.tx, -p.nx, p.x, p.ty, -p.ny, p.y + wave (u)));
        Graphics::ScopedSaveState save (g); if (alpha < 0.99f) g.beginTransparencyLayer (alpha);
        auto line = [&] (const Path& q, float w, Colour c) { Path s; PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded).createStrokedPath (s, q, {}, 3.0f); g.setColour (c); g.fillPath (s, t); }; auto rounded = [] (float x, float y, float w, float h, float r) { Path q; q.addRoundedRectangle (x, y, w, h, r); return q; }; auto block = [&] (float x, float y, float w, float h, Colour c) { Path q; q.addRectangle (x, y, w, h); g.setColour (c); g.fillPath (q, t); };
        Path legs; const float lx[] = { -19, -11, 7, 14 }, lf[] = { 0, pi, pi, 0 }; for (int i = 0; i < 4; ++i) { legs.startNewSubPath (lx[i], -16); legs.lineTo (lx[i] + std::sin (step + lf[i]) * 4.5f, -2 - jmax (0.0f, std::cos (step + lf[i])) * 3); }
        Path horns; horns.startNewSubPath (18, -43); horns.lineTo (16, -49); horns.startNewSubPath (25, -43); horns.lineTo (28, -49); Path tail; tail.startNewSubPath (-23, -30); tail.quadraticTo (-32, -27, -30 + std::sin (time * 2) * 2, -15); const Path body = rounded (-24, -34, 43, 21, 7), head = rounded (14, -43, 18, 16, 5);
        line (legs, 9, dark); line (horns, 7, dark); line (tail, 7, dark); line (body, 5, dark); line (head, 5, dark); line (legs, 5, col); line (horns, 3, col); line (tail, 3, col); g.setColour (col); g.fillPath (body, t); g.fillPath (head, t);
        { Graphics::ScopedSaveState clip (g); g.reduceClipRegion (body, t); Path s; s.addEllipse (-21, -40, 18, 16); s.addEllipse (-2, -23, 14, 12); g.setColour (dark); g.fillPath (s, t); }
        g.setColour (rose); g.fillPath (rounded (26, -36, 9, 9, 3), t); block (31, -33, 2, 2.5f, dark); if (st > 0) { block (20, -39, 5.5f, 5, pink); block (20, -39, 5.5f, 3, col); block (19.5f, -36.6f, 6.5f, 1.5f, dark); } else block (21, -39, 3.6f, 3.6f, dark);
        if (sp > 0) { Path q; q.addEllipse (8, -52, 32, 32); g.setColour (mint.withAlpha (0.16f)); g.fillPath (q, t); line (q, 1.8f, mint); } if (alpha < 0.99f) g.endTransparencyLayer();
    }

    void paintMain (Graphics& g) override
    {
        // Der Schalter COWS klappt die Szene nach links weg, dann gehoert das ganze Display den Linien
        const float T = turn, k = smooth (fold), edge = 638 - 634 * k; if (k < 0.995f) { Graphics::ScopedSaveState all (g); g.reduceClipRegion (2, 2, jmax (1, roundToInt (edge) - 6), 246); g.addTransform (AffineTransform::translation (-4, 0).scaled (jmax (0.01f, (edge - 4) / 634), 1).translated (4, 0)); scene (g, T); }
        panel (g, T, k, edge); zones (g, T);
        { const bool on = proc.cows != 0; g.setColour (on ? mint : Colour (0xff5b4fa0)); g.fillRect (14, 38, 28, 15); g.setColour (dark); g.fillRect (16, 40, 24, 11); g.setColour (on ? yellow : pale); g.fillRect (29 - 12 * k, 41.0f, 10.0f, 9.0f); text (g, "COWS", 48, 51, on ? mint : pale, 18); }
        for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, i ? proc.history.canRedo() : proc.history.canUndo()); if (over >= 0) text (g, over ? "REDO" : "UNDO", turnBox (0).getX() - 18, 26, mint, 20, 2);
        header (g, 628, ! live.on ? String ("BYPASS") : ringing (live) ? "TUNE " + tuneText (live) : "SPEED " + speedText (live, bpm), pale);
        { StringArray names; const auto s = proc.settings(); for (int k : { Drunk, Stoned, Spaced }) if (s.v[(size_t) k] > 0.01f) names.add (kKnobNames[k]); const String m = names.joinIntoString (" + "); const float mid = 344; if (nameEnd + 30 < mid - widthOf (pixel (20), m) / 2) text (g, m.isEmpty() ? String ("SOBER") : m, mid, 27, pale, 20, 1); }
    }
    void zones (Graphics& g, float T) const
    {
        for (int i = 0; i < 4; ++i) text (g, kZones[i], 64 + 168 * (float) i, 243, 1 - std::abs (T - (float) i) * 1.4f > 0.5f ? yellow : pale, 21, 1); { const float x = 64 + T * 168; Path m; m.addTriangle (x - 7, 222, x + 7, 222, x, 229); g.setColour (pink); g.fillPath (m); }
    }
    void scene (Graphics& g, float T) const
    {
        g.setColour (Colour (0xff3b2f78).withAlpha (0.45f)); for (int x = 33; x < 628; x += 40) g.fillRect ((float) x, 34.0f, 1.0f, 188.0f); for (int y = 49; y < 222; y += 40) g.fillRect (10.0f, (float) y, 618.0f, 1.0f);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (3, 3, 629, 244);
            if (const float sp = spaced(); sp > 0) for (int i = 0; i < 46; ++i) { const float z = 1 + (float) (i % 3), x = std::fmod (std::fmod ((float) i * 97.3f - stripe * z * 1.4f, 690.0f) + 690, 690.0f) + 8, y = 38 + std::fmod ((float) i * 53.7f, 180.0f); g.setColour ((i % 5 ? Colour (0xffd9d0ff) : yellow).withAlpha (jlimit (0.0f, 1.0f, jmin (1.0f, sp * 1.4f) * (0.5f + 0.5f * std::sin (time * 1.5f + (float) i))))); g.fillRect (x, y, z, z); }
            if (const float sh = jlimit (0.0f, 1.0f, T - 1) * (live.on ? 1.0f : 0.0f); sh > 0.02f) for (int k : { 1, -1 }) { const float w = stripe * 0.25f, r = sh * 13 * (float) k; const P off (std::cos (w) * r, std::sin (w) * r * 0.7f); g.setColour ((k > 0 ? rose : sky).withAlpha (sh * 0.75f)); for (float v : { -1.0f, 1.0f }) g.strokePath (edge (0, tau, v, off), PathStrokeType (2)); }
            band (g, -0.35f, 0.35f); band (g, 0.34f, tau - 0.34f);   // der Zweig bei 0 liegt unten
            const float way = std::abs (dir) < 0.12f ? 0.12f : dir; const int ghosts = live.on ? roundToInt (live.v[Feedback] * 5) : 0; for (int i = ghosts; i > 0; --i) cow (g, walk - (float) i * 0.34f * dir, pale, (1 - (float) i / 6.5f) * 0.6f, way);
            if (live.v[Wide] > 0.02f && live.on) cow (g, walk2 + pi, pinkCow, 1, way * (live.v[Wide] > 0.5f ? -1.0f : 1.0f)); cow (g, walk, cream, 1, way);
        }
    }
    // Rechts: wandernde Kerben, ab SHIFT die verschobenen Toene
    void panel (Graphics& g, float T, float k, float edge) const
    {
        const float x0 = edge + 6 + 4 * k, wide = 154 + 626 * k, mid = x0 + wide / 2, zoom = wide / 154; auto place = [&] (float f) { return x0 + std::log (f / 60) / std::log (250.0f) * wide; };
        g.setColour (Colour (0xff120e30)); g.fillRect (edge, 4.0f, 800 - edge, 242.0f); const float sb = smooth ((T - 1.35f) / 0.5f), mix = live.on ? live.v[Mix] : 0, a = std::cos (mix * pi / 2), b = std::sin (mix * pi / 2), tone = (float) toneOf (live);
        {
            Graphics::ScopedSaveState save (g); g.reduceClipRegion (roundToInt (edge) + 2, 30, 796 - roundToInt (edge), 176);
            if (sb < 1)
            {
                const float u = jmin (1.0f, T), f0 = tone * 4, D = jmin (0.004f, 0.28f / tone) * (T < 1 ? T : jmax (0.0f, 2 - T)), fb = live.v[Feedback] * 0.85f; for (float f : { 100.0f, 200.0f, 500.0f, 1000.0f, 2000.0f, 5000.0f, 10000.0f }) { g.setColour (Colour (0xff3b2f78).withAlpha ((1 - sb) * (f == 100 || f == 1000 || f == 10000 ? 1.0f : k * 0.5f))); g.fillRect (place (f), 34.0f, 1.0f, 170.0f); } g.setColour (Colour (0xff3b2f78).withAlpha ((1 - sb) * k)); g.fillRect (x0, 120.0f, wide, 1.0f);
                std::array<float, 8> stage; for (size_t j = 0; j < 8; ++j) { const float a0 = jmin (20000.0f, f0 * std::pow (2.0f, (float) kSpread[j])); stage[j] = a0 * std::pow (20000 / a0, u * u); } auto turns = [&stage] (float f) { float s = 0; for (float c : stage) s += std::atan (f / c); return s; };
                for (int e = live.v[Wide] > 0.02f ? 1 : 0; e >= 0; --e)
                {
                    Path p; const int N = roundToInt (wide); for (int i = 0; i <= N; ++i) { const float f = 60 * std::pow (250.0f, (float) i / (float) N), w = -2 * turns (f) - tau * f * D + (e ? ph2 : ph), cr = std::cos (w), ci = std::sin (w), dr = 1 - fb * cr, di = -fb * ci, q = dr * dr + di * di, wr = (cr * dr + ci * di) / q, wi = (ci * dr - cr * di) / q, dense = tau * f * D * 0.036f, db = 10 * std::log10 ((a + b * wr) * (a + b * wr) + b * wi * b * wi + 1.0e-4f) * jlimit (0.12f, 1.0f, 1.5f - dense), y = jlimit (56.0f, 202.0f, 120 - db * (3.4f + 0.8f * k)); if (i) p.lineTo (x0 + (float) i, y); else p.startNewSubPath (x0, y); }
                    const Colour c = e ? rose : mint; if (! e) { g.setColour (c.withAlpha (0.22f * (1 - sb))); g.strokePath (p, PathStrokeType (8, PathStrokeType::curved, PathStrokeType::rounded)); } g.setColour (c.withAlpha (1 - sb)); g.strokePath (p, PathStrokeType (2.4f));
                }
            }
            if (sb > 0)
            {
                const double f = shiftHz (live, bpm); const float r = jlimit (0.0f, 1.0f, T - 2), l1 = std::log10 (1 + (float) std::abs (f)), l2 = std::log10 (tone) + (float) swing (live) * 0.12f * std::sin (ph), d = (f < 0 ? -1.0f : 1.0f) * (4 + 15 * (l1 + (l2 - l1) * r)); const int n = 1 + roundToInt (live.v[Feedback] * 5); g.setColour (violet.withAlpha (sb)); g.fillRect (x0, 199.5f, wide, 1.5f);
                for (int j = 0; j < 2; ++j) { const float al = sb * (j ? r : 1); if (al < 0.02f) continue; for (int i = n; i > 0; --i) { const float h = 132 * std::pow (0.55f + live.v[Feedback] * 0.35f, (float) (i - 1)) * (1 - r * 0.2f); g.setColour ((j ? rose : mint).withAlpha (al)); { const float w = 5 + 7 * k; g.fillRect (mid + (j ? -d : d) * zoom * (float) i - w / 2, 200 - h, w, h); }; } }
                const float h = 138 * a + 4; g.setColour (pale.withAlpha (sb)); g.fillRect (mid - 1.5f - 1.5f * k, 200 - h, 3 + 3 * k, h);
            }
        }
        const bool notches = sb < 0.5f; text (g, notches ? "NOTCHES" : "SIDEBANDS", 794, 48, rose, 18, 2); const float ly = 224 - 6 * k;
        if (notches && k > 0.5f) { text (g, "100", place (100), ly, pale, 18, 1); text (g, "1K", place (1000), ly, pale, 18, 1); text (g, "10K", place (10000), ly, pale, 18, 1); } else { text (g, notches ? "60" : "LOWER", x0 + 2, ly, pale, 18); text (g, notches ? "1K" : "IN", mid, ly, pale, 18, 1); text (g, notches ? "15K" : "HIGHER", x0 + wide - 2, ly, pale, 18, 2); }
        const double f = shiftHz (live, bpm); text (g, ringing (live) ? "TUNED TO " + noteName (live) : f == 0 ? (T > 0.7f ? "TUNED TO " + noteName (live) : String ("STILL")) : live.v[Wide] > 0.5f ? String (f > 0 ? "L UP, R DOWN" : "L DOWN, R UP") : String (f > 0 ? "RISING" : "FALLING"), 721, 241, rose, 18, 1);
    }

    // Rueckgaengig und wieder vor, fest ganz rechts oben, gespiegelt zu den Presets (Regel vom 30.12.2026)
    int over = -1; static Rectangle<float> turnBox (int i) { return { 718 + 40 * (float) i, 7, 36, 24 }; } int turnAt (P p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool hover, bool can)
    {
        const Colour key (0xff3b2f78); g.setColour (can ? (hover ? violet : key.brighter (0.15f)) : key.withAlpha (0.7f)); g.fillRect (r); const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? dark : mint) : pale.withAlpha (0.42f)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    void mouseMove (const MouseEvent& e) override { over = turnAt (e.position); } void mouseExit (const MouseEvent&) override { over = -1; }
    int zoneAt (P p) const { if (p.y < 218 || p.x > 632) return -1; const int i = roundToInt ((p.x - 64) / 168); return i >= 0 && i < 4 && std::abs (p.x - 64 - 168 * (float) i) < 45 ? i : -1; }
    void clickMain (const MouseEvent& e) override { held = nullptr; if (const int t = turnAt (e.position); t >= 0) { const auto what = t ? proc.history.redo() : proc.history.undo(); message (t ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); ed.redraw(); return; } if (cowSwitch.contains (e.position)) { const bool on = proc.cows == 0; ed.setCows (on); message ("COWS", on ? "BACK ON THE BAND" : "OUT TO GRAZE"); return; } if (e.position.x > (proc.cows ? 634.0f : 804.0f)) return; if (const int z = zoneAt (e.position); z >= 0) { ed.setZone (z); return; } ready = true; t0 = proc.value ("twist"); s0 = proc.value ("speed"); }
    void mouseDown (const MouseEvent& e) override { ready = false; Screen::mouseDown (e); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! ready || browser) return; const auto d = e.getOffsetFromDragStart().toFloat(); if (held == nullptr) { if (std::abs (d.x) + std::abs (d.y) < 5) return; side = std::abs (d.x) > std::abs (d.y); held = proc.apvts.getParameter (side ? "twist" : "speed"); held->beginChangeGesture(); }
        held->setValueNotifyingHost (jlimit (0.0f, 1.0f, side ? t0 + d.x / 470 : s0 - d.y / 260)); proc.dirty = true; const auto s = proc.settings(); message (side ? "TWIST" : "SPEED", side ? zoneText (s) : speedText (s, bpm));
    }
    void mouseUp (const MouseEvent&) override { if (held) held->endChangeGesture(); held = nullptr; ready = false; }
    String tipMain (P p) override { if (const int t = turnAt (p); t >= 0) return tipFor (t ? "REDO" : "UNDO"); if (cowSwitch.contains (p)) return tipFor ("COWS"); if (p.y < 36) return {}; if (p.x > (proc.cows ? 634.0f : 804.0f)) return tipFor (turn < 1.6f ? "NOTCHES" : "SIDEBANDS"); if (const int z = zoneAt (p); z >= 0) return tipFor (kZones[z]); return tipFor (proc.cows ? "BAND" : turn < 1.6f ? "NOTCHES" : "SIDEBANDS"); }

    MooEditor& ed; MooProcessor& proc; Engine& en; Settings live; double lastMs = 0, bpm = 120; RangedAudioParameter* held = nullptr; bool ready = false, side = false; float t0 = 0, s0 = 0;
    const Rectangle<float> cowSwitch { 6, 34, 84, 26 }; float fold = 0;   // fold: 0 = Kuehe, 1 = nur die Linien
    float time = 100, turn = 0, level = 0, walk = 0.9f, walk2 = 0.9f, stripe = 0, dir = 1, ph = 0, ph2 = 0;
};

// Pegel im eigenen Fenster: links was hineingeht, rechts der Effekt. Die Spitze bleibt kurz stehen
struct MooEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (MooProcessor& p) : en (p.engine) { setTooltip ("How loud it is: IN is what comes in, FX is the effect alone. Pink is close to clipping."); setTitle ("Level"); }
    static constexpr int count = 26;
    void tick (bool on)
    {
        for (int k = 0; k < 2; ++k) { const float a = (k ? (on ? en.wetLevel : silent) : en.inLevel).load(), want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (a, -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        std::array<int, 4> now { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (now != shown) { shown = now; repaint(); }
    }
    static int bars (float v) { return roundToInt (v * count); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 22.0f : 6.0f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1; g.setColour ((i > 22 ? pink : i > 17 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, 215 - (float) i * 8, 12.0f, 5.5f); }
            text (g, k ? "FX" : "IN", x + 6, 240, pale, 16, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    Engine& en; std::atomic<float> silent { 0 }; float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
MooEditor::MooEditor (MooProcessor& p) : CowEditor (p, 925, "MOO-BIUS", "WHAT GOES AROUND COWS AROUND", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "MOO-BIUS"), mooProc (p)
{
    auto x = std::make_unique<Stage> (*this); stage = x.get(); setScreen (std::move (x), 130);
    auto put = [this] (int k, float kx, float ky, float r, float ly, float font) { const char* label = kKnobNames[k]; const String id = MooProcessor::knobId (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, ky, r, ly, font, k, label, tipFor (label) }); };
    // TWIST ist ein Klickschalter mit Nase, daneben SPEED mit SYNC, rechts der Klang, unten Launen, Ausgang und RANDOM
    put (Twist, 164, 567, 58, 667, 28); specs.back().strip = picture (BinaryData::nase_jpg, BinaryData::nase_jpgSize); specs.back().steps = 4; specs.back().next = [this] { const int z = (int) std::floor (proc.value ("twist") * 3 + 0.01f) + 1; setZone (z > 3 ? 0 : z); };
    put (Speed, 418, 567, 54, 667, 28); put (Feedback, 700, 483, 37, 543, 22); put (Tune, 856, 483, 37, 543, 22); put (Follow, 700, 607, 37, 667, 22); put (Wide, 856, 607, 37, 667, 22); for (int i = 0; i < 3; ++i) put (Drunk + i, 145 + 170 * (float) i, 786, 37, 851, 22); put (Mix, 806, 786, 37, 851, 22);
    meter = std::make_unique<Meter> (mooProc); place (*meter, { 880, 130, 40, 250 }); for (int i = 0; i < 3; ++i) button ((i == 1 ? Rectangle<float> (60, 40).withCentre ({ 418, 478 }) : Rectangle<float> (60, 32).withCentre (wayAt[i])).toNearestInt(), wayName[i], [this, i] { setWay (i); });
    for (int i = 0; i < 4; ++i) button (Rectangle<float> (zoneLamp[i], zoneName[i]).expanded (20, 14).toNearestInt(), kZones[i], [this, i] { setZone (i); });
    auto round = [] (int cx, int cy) { return Rectangle<int> (64, 64).withCentre ({ cx, cy }); }; button (round (546, 567), "SYNC", [this] { toggle ("sync", "SYNC"); }); button (round (688, 786), "RANDOM", [this] { proc.randomise(); flash = 6; screen->browser = false; }); button (round (892, 786), "ON", [this] { toggle ("on", "MOO-BIUS"); });
    finish(); attachLamp (updates, "moo-bius");
    hood.attach (content(), *badge, pixelFace(), "MOO-BIUS", JucePlugin_VersionString, mooProc.hood, [this] (const String& a, const String& b) { say (a, b); mooProc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
MooEditor::~MooEditor() { stopTimer(); }
void MooEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { addPress (r, n, std::move (f), tipFor (n)); }
void MooEditor::setZone (int z) { proc.setParam ("twist", (float) z / 3); proc.dirty = true; say ("TWIST", kZones[z]); }
// DOWN, STILL, UP am Kranz: ein Klick dreht die Richtung um oder haelt an
void MooEditor::setWay (int i) { const float v = proc.value ("speed"), away = std::abs (v - 0.5f) < 0.02f ? 0.12f : std::abs (v - 0.5f); proc.setParam ("speed", i == 1 ? 0.5f : i == 0 ? 0.5f - away : 0.5f + away); proc.dirty = true; say ("SPEED", speedText (mooProc.settings(), mooProc.bpmNow.load())); }
float MooEditor::zoneLight (int i) const { return jlimit (0.0f, 1.0f, 1 - std::abs (proc.value ("twist") * 3 - (float) i)); }
int MooEditor::lights() const { int l = 0; for (int i = 0; i < 4; ++i) l = l * 12 + roundToInt (zoneLight (i) * 10); for (auto* id : { "sync", "on" }) l = l * 2 + (proc.value (id) > 0.5f ? 1 : 0); return l; }
String MooEditor::knobText (int i) const
{
    const auto s = mooProc.settings(); const double bpm = mooProc.bpmNow.load(); const int k = specs[(size_t) i].target; const float v = s.v[(size_t) k];
    switch (k) { case Twist: return zoneText (s); case Speed: return speedText (s, bpm); case Tune: return tuneText (s); case Wide: return v < 0.02f ? String ("OFF") : ringing (s) ? "RIGHT +" + String (wideSemis (s)) + " SEMI" : v > 0.98f ? String ("L UP R DOWN") : "RIGHT X" + String (1 - 2 * v, 2); default: return v < 0.01f ? String ("OFF") : String (roundToInt (v * 100)) + "%"; }
}
void MooEditor::paintPanel (Graphics& g)
{
    for (auto& t : { std::tuple<const char*, float, float> { "EFFECT", 34, 409 }, { "MOTION", 324, 409 }, { "SOUND", 626, 409 }, { "MOOD", 34, 709 }, { "OUTPUT", 768, 709 }, { "LUCK", 626, 709 } }) tag (g, std::get<0> (t), std::get<1> (t), std::get<2> (t));
    for (int i = 0; i < 3; ++i) handText (g, wayName[i], wayAt[i].x, wayAt[i].y, 20, 1, ink);
    for (int i = 0; i < kRing; ++i) if (ring[(size_t) i] > 0) light (g, Rectangle<float> (13, 13).withCentre (ringLamp (i)), ring[(size_t) i], true, 6.5f);
    for (int i = 0; i < 4; ++i) { light (g, Rectangle<float> (18, 18).withCentre (zoneLamp[i]), zoneLight (i), true, 9); handText (g, kZones[i], zoneName[i].x, zoneName[i].y, 22, 1, ink); }
    const char* names[3] = { "SYNC", "RANDOM", "ON" }; const bool on[3] = { proc.value ("sync") > 0.5f, flash > 0, proc.value ("on") > 0.5f }; const Point<float> at[3] = { { 546, 567 }, { 688, 786 }, { 892, 786 } };
    for (int i = 0; i < 3; ++i) { if (on[i]) light (g, Rectangle<float> (56, 56).withCentre (at[i]), 1, true, 10); handText (g, names[i], at[i].x, i ? 851.0f : 629.0f, 22, 1, ink); }
}
void MooEditor::tickPanel()
{
    if (stage == nullptr) return; const auto s = mooProc.liveSettings(); meter->setAlpha (s.on ? 1.0f : 0.35f); meter->tick (s.on);
    tickRing (s);
}
// Der Kranz leuchtet von STILL bis zur Stellung von SPEED. Darin laeuft je Umlauf ein heller Punkt nach aussen, ganz schnelle Umlaeufe leuchten durch
void MooEditor::tickRing (const Settings& s)
{
    const double bpm = mooProc.bpmNow.load(), hz = std::abs (ringing (s) ? wanderHz (s, bpm) : shiftHz (s, bpm)), x = swing (s); lap = std::fmod (lap + (float) (jmin (hz, 6.0) / 30), 1.0f); const float reach = (float) std::abs (x) * 7, spot = lap * (reach + 1.2f) - 0.6f; bool change = false;
    for (int i = 0; i < kRing; ++i)
    {
        const float d = (float) (x < 0 ? 7 - i : i - 7), lit = d < 0 ? 0.0f : d == 0 ? 1.0f : jlimit (0.0f, 1.0f, reach - d + 1), glow = x == 0 ? 1.0f : hz > 6 ? 0.85f : 0.5f + 0.5f * jmax (0.0f, 1 - std::abs (d - spot)), want = s.on ? lit * glow : 0; auto& now = ring[(size_t) i];
        if (std::abs (want - now) > 0.02f || (want == 0 && now > 0)) { now = want; change = true; }
    }
    if (change) redraw ({ 334, 484, 168, 148 });
}
