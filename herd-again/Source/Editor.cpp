#include "Editor.h"
#include <map>
using namespace cowui;
using namespace herd;
using HP = HerdProcessor;

namespace
{
// Hinweise beim Drueberfahren: was man hoert, nicht wie es heisst
String tipFor (const String& n)
{
    static const std::map<String, String> h {
        { "MODE", "How the two delays work together: side by side, ping-pong, one into the other, or crossed." }, { "TIME A", "Time between echoes on side A. Note values in SYNC, otherwise milliseconds." }, { "TIME B", "Time between echoes on side B. With LINK on, it turns together with TIME A." },
        { "REPEATS", "How many echoes you hear before they fade out. All the way right they go on for a long time." }, { "PITCH", "Echoes bend up or down, further with every repeat. In the middle they stay in tune." }, { "SPEED", "Left: the echoes come faster and faster. Right: slower and slower. In the middle they are even." },
        { "DIRT", "Worn tape: wobble, noise and distortion. With DIGI on it crushes the sound instead. 0 is off." }, { "SMEAR", "Later echoes blur into a soft cloud. 0 is off." }, { "LOW CUT", "Takes the bass out of the echoes, so they do not get in the way of the kick. All the way left is off." }, { "HIGH CUT", "Takes the treble out of the echoes, so they sit further back. All the way right is off." }, { "WIDE", "How far the echoes spread left and right. 0 puts them all in the middle." },
        { "DUCK", "Echoes get quieter while you play and come back in the gaps. 0 is off." }, { "MIX", "Left is only your sound, all the way right is only echoes. Nothing dry is left there." },
        { "LOOP", "Catches both sides and keeps them running. Press again to stop." }, { "TAPE STOP", "Brakes the echoes to a halt, then they spin up again." }, { "RANDOM", "Rolls a new sound. Running loops stay as they are." }, { "ON", "Effect on or off. Off is your untouched sound." },
        { "DRUNK", "Echoes stagger in time, pitch and stereo, further to the right means worse. All the way left is off." }, { "STONED", "Every echo comes later, darker and lower than the one before. All the way left is off." }, { "SPACED OUT", "Echoes run backwards or jump up an octave. A little catches only the late ones, the middle catches them all, beyond that more of them climb. All the way left is off." }, { "DIGI", "Clean digital echoes instead of tape. Turning TIME no longer bends the pitch." },
        { "LOOP A", "Side A keeps running as a loop, you play on over B." }, { "LOOP B", "Side B keeps running as a loop, you play on over A." }, { "REVERSE A", "The echoes of side A play backwards." }, { "REVERSE B", "The echoes of side B play backwards." }, { "HALF A", "Loop A at half speed, an octave lower. Starts the loop if needed." }, { "HALF B", "Loop B at half speed, an octave lower. Starts the loop if needed." },
        { "SYNC", "Times follow the tempo of the song. Off: free times in milliseconds." }, { "LINK", "Ties TIME B to TIME A. SAME: equal times. 3:4 and 2:3: classic dub gaps. GOLD: the echoes never land together. FLIP: A longer makes B shorter. All the way down is off." }, { "AUTO A", "Moves TIME A for you. In the middle it is off. To the left the time drifts slowly and bends the pitch, to the right it jumps in time with the song. Further out means more." }, { "AUTO B", "Moves TIME B for you. In the middle it is off. To the left the time drifts slowly and bends the pitch, to the right it jumps in time with the song. Further out means more." }, { "OVERDUB", "What you play is added to the running loop, older layers slowly fade. Needs LOOP." }, { "LAST NOTE", "Only the last note before a pause gets echoes." }, { "SCALE", "PITCH only lands on notes of a scale, counted from the note you play. Click for the next one." },
        { "SKY", "Two separate delays, A on the left and B on the right." }, { "PONG", "The echo bounces between left and right." }, { "MOON", "A runs into B, which makes a long, dense tail." }, { "UFO", "A and B keep swapping sides. PITCH is strongest here." },
        { "SIDE A", "Drag outwards for a longer TIME A, up or down for PITCH. Double-click sets PITCH back to steady." }, { "SIDE B", "Drag outwards for a longer TIME B, up or down for PITCH. Double-click sets PITCH back to steady." }, { "MIDDLE", "Drag outwards for WIDE, up or down for REPEATS." }, { "COWS", "Shows the cows, or just the echoes: one ring each, lit while it sounds. The sound stays the same." } };
    const auto i = h.find (n); return i == h.end() ? String() : i->second;
}
const Colour lilac (0xffc3a6ff), straw (0xffb07a35), wood (0xff7a4d18), field (0xff2a1a56);
constexpr float pi = MathConstants<float>::pi;
}

//==============================================================================
// Die Nachtweide: je Modus eine Szene. Alles haengt an den echten Anschlaegen auf den beiden Baendern
struct HerdEditor::Stage : Screen
{
    Stage (HerdEditor& e) : Screen (e.herdProc, 290), ed (e), proc (e.herdProc), en (proc.engine)
    {
        Random q (42); for (auto& s : stars) s = { q.nextFloat(), q.nextFloat(), q.nextFloat() }; seen = en.numEvents.load(); stopSeen = en.stops.load(); lastNow = en.now.load(); lastMs = Time::getMillisecondCounterHiRes();
    }
    struct Star { float a, b, c; }; struct Hit { float t, z; int d; bool main; }; struct Trip { float t, z; }; using P = Point<float>;
    struct Look { bool flip = false, wink = false, shut = false, head = false, ghost = false; Colour body = cream, dark { 0xff4a2a80 }; float alpha = 1, turn = 0, leg = 0, tail = 0, nod = 0, squash = 1; };
    struct Key { const char* name; const char* shown; int x, w; int flag; Colour c; };
    static const std::array<Key, 11>& keys()
    {
        static const std::array<Key, 11> k { { { "LOOP A", "LOOP", 124, 46, HP::LoopA, mint }, { "REVERSE A", "REVERSE", 174, 72, HP::RevA, mint }, { "HALF A", "HALF", 250, 46, HP::HalfA, mint }, { "SYNC", "SYNC", 327, 46, HP::Sync, lilac }, { "LINK", "LINK", 377, 46, HP::Link, lilac }, { "OVERDUB", "OVERDUB", 427, 72, HP::Dub, yellow }, { "LAST NOTE", "LAST NOTE", 503, 90, HP::Last, yellow }, { "SCALE", "SCALE", 597, 116, -1, yellow },
            { "HALF B", "HALF", 744, 46, HP::HalfB, rose }, { "REVERSE B", "REVERSE", 794, 72, HP::RevB, rose }, { "LOOP B", "LOOP", 870, 46, HP::LoopB, rose } } }; return k;
    }

    //==========================================================================
    // Bild im Takt des Monitors, hoechstens etwa 60 pro Sekunde. Ohne Bildschirmtakt (Tests) springt der Timer des Fensters ein
    bool selfPaced() const override { return true; }
    void tick() override { if (Time::getMillisecondCounterHiRes() - lastMs > 28) frame(); }
    void sync() { if (Time::getMillisecondCounterHiRes() - lastMs > jmax (12.0, paintMs * 1.6)) frame(); }
    void frame()
    {
        const double ms = Time::getMillisecondCounterHiRes(); const float dt = (float) jlimit (0.0, 0.1, (ms - lastMs) / 1000); lastMs = ms; time += dt; spring (dt); live = proc.liveSettings(); const float full = (float) jmax (0.2, lay (live, proc.bpmNow.load(), aim));
        const int64_t now = en.now.load(); awake = now != lastNow ? 20 : jmax (0, awake - 1); lastNow = now; const bool wasRunning = running;
        // Ein Host laesst das Plugin auch ohne Ton laufen. Ohne Ton zeigt die Szene darum trotzdem ihre Vorfuehrung
        if (en.numEvents.load() != seen || en.wetLevel.load() > 0.004f) lastSound = time; running = awake > 0 && time - lastSound < 1.2f; if (wasRunning != running) { hits.clear(); lead = -99; trips.clear(); }
        // Uhr des Tons: "now" springt blockweise, die Szene braucht sie glatt
        const double raw = time - (double) now / en.rate(); if (std::abs (raw - shift) > 0.12 || ! wasRunning) shift = raw; else shift += (raw - shift) * 0.06;
        const int total = en.numEvents.load (std::memory_order_acquire); if (total - seen > Engine::kEvents / 2 || total < seen) seen = jmax (0, total - 8);
        for (; seen < total; ++seen)
        {
            const auto& e = en.events[(size_t) (seen % Engine::kEvents)]; const float t = (float) ((double) e.at.load() / en.rate() + shift), z = e.size.load(); const int k = e.kind.load(); if (z <= 0.36f || t < time - 9) continue;
            // Gespieltes kommt vom Eingang, vom Band nur bei LOOP und LAST NOTE. Zuruecklaufende Echos starten nichts Neues
            if (k == 2) { if (t - lastIn > 0.2f) lastIn = t; if (! live.last) for (int d = 0; d < 2; ++d) if (! live.loop[(size_t) d]) push (t, z, d); }
            else if (live.loop[(size_t) k] || (live.last && approximatelyEqual (z, 0.8f))) push (t, z, k);
        }
        if (! running && time > nextDemo) { push (time, 0.85f, 0); push (time, 0.85f, 1); lastIn = time; nextDemo = time + jmax (2.6f, full + 0.6f); }
        // Flaechen ohne Anschlag: Solange etwas klingt, startet nach jeder Reise von selbst die naechste
        if (running && time - lead > jmin (1.5f, travel + 0.15f) && time - lastPush > 0.35f && en.wetLevel.load() > 0.004f) for (int d = 0; d < 2; ++d) push (time, 0.6f, d);
        if (en.stops.load() != stopSeen) { stopSeen = en.stops.load(); stopped = time; }
        const float far = jmax (4.0f, full + 1.5f); hits.erase (std::remove_if (hits.begin(), hits.end(), [&] (const Hit& h) { return time - h.t > far; }), hits.end()); if (hits.size() > 80) hits.erase (hits.begin(), hits.begin() + (int) hits.size() - 80);
        // Echos gleiten an ihren neuen Platz, wenn jemand dreht. Aufleuchten nach den echten Zeiten, mit ganz kurzem Anstieg
        const float ease = 1 - std::exp (-dt * 11), rise = 1 - std::exp (-dt * 60); const bool fresh = live.mode != shownMode; shownMode = live.mode; if (fresh) { modeAt = time; lead = -99; trips.clear(); score[0] = score[1] = 0; }
        if (fresh) span = full; else if (axis != 1) span += (full - span) * ease;   // beim Ziehen bleibt der Massstab stehen, so wandern die Ringe mit der Maus
        bend = fresh ? live.v[Pitch] : bend + (live.v[Pitch] - bend) * ease;
        for (size_t i = 0; i < kEchoes; ++i)
        {
            const auto& a = aim[i]; auto& e = echoes[i]; if (fresh || (e.g <= 0) != (a.g <= 0) || e.d != a.d) e = a; else { e.t += (a.t - e.t) * ease; e.g += (a.g - e.g) * ease; e.s += (a.s - e.s) * ease; e.p += (a.p - e.p) * ease; e.i = a.i; e.r = a.r; }
            float m = 0; if (a.g > 0) for (auto& h : hits) if (h.d == a.d) { const float age = time - h.t - (float) a.t; if (age >= 0) m = jmax (m, std::exp (-age) * (0.6f + 0.4f * h.z)); } heat[i] = fresh ? 0 : m > heat[i] ? heat[i] + (m - heat[i]) * rise : m;
        }
        // Jeder Anschlag schickt seine eigene Figur los, und die ist genau dann bei einem Echo, wenn es klingt. Keine springt zurueck
        float trip = span; if (live.mode == Pong) { trip = 0; for (auto& e : echoes) if (e.g > 0.16f || e.i == 1) trip = jmax (trip, (float) e.t); }
        for (auto& q : trips) for (auto& e : echoes) if (e.g > 0 && time - q.t >= (float) e.t && time - dt - q.t < (float) e.t && (float) e.t <= trip + 0.001f) score[e.d] = (score[e.d] + 1) % 100;
        trips.erase (std::remove_if (trips.begin(), trips.end(), [&] (const Trip& q) { return time - q.t > trip; }), trips.end()); if (trips.empty() && time - lead > trip + 2) score[0] = score[1] = 0;
        travel = trip;
        // Kreise: genau die Stelle des Bandes nachschlagen, die das Echo gerade spielt. Lauter ist heller, 46 dB Spielraum
        const double at = (time - shift) * en.rate(), sr = en.rate(); const float fall = std::exp (-dt * 14), room = running ? en.duckNow.load() : 0.0f; const bool there = running && live.on; auto bright = [] (float a) { return a < 1.0e-5f ? 0.0f : std::pow (jlimit (0.0f, 1.0f, (20 * std::log10 (a) + 48) / 42), 1.25f); }; played = jmax (played * fall, there ? bright (jmax (en.levelAt (0, at - dt * sr, at), en.levelAt (1, at - dt * sr, at))) : 0.0f);
        for (size_t i = 0; i < kEchoes; ++i)
        {
            const auto& a = aim[i]; float now_ = 0; if (there && a.g > 0) { const double back = (a.r ? jmax (0.0, a.t - seconds (live, a.d, proc.bpmNow.load())) + en.chunk[a.d].load() * (1 + std::pow (2.0, a.s / 12)) : a.t) * sr; now_ = bright (en.levelAt (a.d, at - back - dt * sr, at - back) * a.g * room); } ring[i] = jmax (now_, ring[i] * fall); if (ring[i] < 0.004f) ring[i] = 0;
        }
        repaint();
    }
    void push (float t, float z, int d) { lastPush = time; bool main = z > 0.37f; for (auto& h : hits) if (h.main && std::abs (h.t - t) < 0.03f) main = false; hits.push_back ({ t, z, d, main }); const float gap = live.mode == Pong ? 0.24f : jmax (0.11f, span / (live.mode == Moon ? 11.0f : 16.0f)); if (main && t > lead + gap) { lead = t; trips.push_back ({ t, z }); } }
    // Leuchten eines Echos: 1 beim Einschlag, faellt mit der Geschwindigkeit k. SMEAR laesst hintere Echos laenger stehen
    float glow (size_t i, float k) const { return heat[i] <= 0 ? 0.0f : std::pow (heat[i], k * (1 - live.v[Smear] * 0.62f * jmin (1.0f, (float) echoes[i].i / 5))); }
    float gainAt (int d, float age) const   // Lautstaerke einer Echokette zwischen zwei Echos
    {
        float t = 0, g = 1; bool more = true; while (more) { more = false; float bt = 1.0e9f, bg = 0; for (auto& e : echoes) if (e.g > 0 && (d < 0 || e.d == d) && (float) e.t > t + 0.0005f && (float) e.t < bt) { bt = (float) e.t; bg = e.g; more = true; } if (more) { if (age < bt) return g + (bg - g) * (age - t) / (bt - t); t = bt; g = bg; } } return g * jmax (0.0f, 1 - (age - t) * 2.5f);
    }
    float sway (float k) const { return std::sin (time * 2.1f + k * 1.7f) * live.mood (Drunk); }

    //==========================================================================
    // Zeichenhilfen mit gemeinsamer Deckkraft
    Colour tone (Colour c, float a = 1) const { return c.withMultipliedAlpha (jlimit (0.0f, 1.0f, a * ga)); }
    void dot (Graphics& g, float x, float y, float r, Colour c, float a = 1) const { g.setColour (tone (c, a)); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    void oval (Graphics& g, float x, float y, float rx, float ry, Colour c, float a = 1) const { g.setColour (tone (c, a)); g.fillEllipse (x - rx, y - ry, 2 * rx, 2 * ry); }
    void line (Graphics& g, const Path& p, float w, Colour c, float a = 1) const { g.setColour (tone (c, a)); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    void dashes (Graphics& g, const Path& p, float w, float on, float off, Colour c, float a) const { Path d; const float l[] = { on, off }; PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded).createDashedStroke (d, p, l, 2); g.setColour (tone (c, a)); g.fillPath (d); }
    void shape (Graphics& g, const Path& p, Colour f, float w) const { g.setColour (tone (f)); g.fillPath (p); line (g, p, w, dark); }
    static Path ellipse (float x, float y, float rx, float ry, float turn = 0) { Path p; p.addEllipse (-rx, -ry, 2 * rx, 2 * ry); p.applyTransform (AffineTransform::rotation (turn).translated (x, y)); return p; }

    // Die Kuh, auf Grundformen gebracht: Kasten, vier Beine, ein Fleck, Kopf von vorn. Keine Umrisse, nur eine Fuge um den Kopf. Fuesse bei 0,0
    void cow (Graphics& g, float x, float y, float s, const Look& o)
    {
        if (o.alpha < 0.02f || s < 0.05f) return; Graphics::ScopedSaveState save (g); const float before = ga; ga *= o.alpha; g.addTransform (AffineTransform::scale (o.flip ? -s : s, s * o.squash).rotated (o.turn).translated (x, y)); const Colour body = o.body, dk = o.dark;
        auto box = [&] (float bx, float by, float w, float h, float r, Colour c) { g.setColour (tone (c)); g.fillRoundedRectangle (bx, by, w, h, r); };
        if (o.head) box (13, -40, 20, 32, 0, body);
        else
        {
            auto leg = [&] (float lx, float k, Colour c) { Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::rotation (k).translated (lx, -20)); g.setColour (tone (c)); g.fillRect (-3.5f, -2.0f, 7.0f, 22.0f); }; leg (-16, -o.leg, dk); leg (9, o.leg, dk); leg (-26.5f, o.leg, body); leg (-1, -o.leg, body);
            { Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::rotation (0.22f + o.tail * 0.12f).translated (-29, -41)); g.setColour (tone (dk)); g.fillRect (-3.0f, 0.0f, 3.0f, 19.0f); }
            Path b; b.addRoundedRectangle (-30, -44, 46, 28, 7); g.setColour (tone (body)); g.fillPath (b); Graphics::ScopedSaveState q (g); g.reduceClipRegion (b); g.setColour (tone (dk)); g.fillEllipse (-27, -57, 27, 27); g.fillEllipse (-4, -27, 17, 17);
        }
        Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::translation (23, -45 + o.nod));
        if (! o.head && ! o.ghost) box (-13.5f, -14.5f, 27, 31, 9, dark);
        for (float d : { -1.0f, 1.0f }) { Path h; h.addTriangle (d * 3.5f, -11, d * 10, -11, d * 10, -20); g.setColour (tone (yellow)); g.fillPath (h); Path e; e.addPieSegment (d > 0 ? 4.0f : -18.0f, -11, 14, 14, d > 0 ? 0.0f : pi, d > 0 ? pi : 2 * pi, 0); e.applyTransform (AffineTransform::rotation (d * 0.5f, d * 11, -4)); g.setColour (tone (d > 0 ? dk : body)); g.fillPath (e); }
        Path h; h.addRoundedRectangle (-11, -12, 22, 26, 7); { Graphics::ScopedSaveState c (g); g.reduceClipRegion (h); g.setColour (tone (body)); g.fillRect (-12, -13, 24, 28); g.setColour (tone (dk)); g.fillRect (0, -13, 12, 28); g.setColour (tone (o.ghost ? cream : Colour (0xffff8fbc))); g.fillRect (-12.0f, 3.5f, 24.0f, 12.0f); }
        for (float d : { -1.0f, 1.0f })
        {
            const float ex = d * 5.2f; const Colour c = d > 0 ? cream : dark; dot (g, d * 4.2f, 8.8f, 1.5f, dark);
            if (o.shut || (d > 0 && o.wink)) { box (ex - 3, -4.6f, 6, 1.8f, 0.9f, c); continue; }
            if (live.mood (Spaced) > 0) { g.setColour (tone (c)); g.drawEllipse (ex - 2.8f, -6.6f, 5.6f, 5.6f, 1.5f); }
            else if (live.mood (Stoned) > 0) { Path l; l.addPieSegment (ex - 2.8f, -6.8f, 5.6f, 5.6f, pi / 2, pi * 1.5f, 0); g.setColour (tone (c)); g.fillPath (l); }
            else dot (g, ex - (live.mood (Drunk) * d * 2.2f), -3.8f + (live.mood (Drunk) * d * 1.4f), 2.3f, c);
        }
        ga = before;
    }
    Look ghost (int d, float a) const { Look l; l.ghost = true; l.body = d ? rose : mint; l.dark = plum; l.alpha = a; return l; }
    void meadow (Graphics& g, float y, float A) const { Path p; p.startNewSubPath (-6, y); p.cubicTo (260, y - A, 420, y + A * 0.6f, 620, y - A * 0.4f); p.cubicTo (800, y - A, 940, y + A * 0.3f, 1046, y - A * 0.5f); p.lineTo (1046, 300); p.lineTo (-6, 300); p.closeSubPath(); g.setColour (tone (field)); g.fillPath (p); line (g, p, 2, violet); }
    void barn (Graphics& g, float x, float y, float s) const
    {
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (s).translated (x, y)); Path p; p.startNewSubPath (-34, 0); p.lineTo (-34, -34); p.lineTo (-24, -54); p.lineTo (0, -68); p.lineTo (24, -54); p.lineTo (34, -34); p.lineTo (34, 0); p.closeSubPath(); g.setColour (tone (purple)); g.fillPath (p); line (g, p, 1.6f, Colour (0xff9a7bff));
        g.setColour (tone (yellow)); g.fillRect (-11, -26, 22, 26); dot (g, 0, -46, 5, yellow); g.setColour (tone (purple)); g.drawLine (0, -26, 0, 0, 1.6f); g.drawLine (-11, -13, 11, -13, 1.6f);
    }
    void balloon (Graphics& g, float x, float y, float r, float lit, Colour c, bool basket)
    {
        Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::translation (x, y)); if (lit > 0.03f) dot (g, 0, 0, r * 1.75f, c, lit * 0.26f);
        Path e; e.startNewSubPath (-r * 0.26f, r * 1.28f); e.cubicTo (-r * 0.5f, r * 0.85f, -r, r * 0.55f, -r, -r * 0.05f); e.cubicTo (-r, -r * 1.35f, r, -r * 1.35f, r, -r * 0.05f); e.cubicTo (r, r * 0.55f, r * 0.5f, r * 0.85f, r * 0.26f, r * 1.28f); e.closeSubPath(); g.setColour (tone (Colour (0xff2b1c5c))); g.fillPath (e);
        {
            Graphics::ScopedSaveState q (g); g.reduceClipRegion (e); g.setColour (tone (c, 0.3f + lit * 0.7f)); g.fillRect (-r, -r * 1.3f, 2 * r, r * 2.7f); g.setColour (tone (plum, 0.5f)); const float band[2][2] = { { 0.78f, 1.1f }, { 0.12f, 0.42f } };
            for (auto& b : band) for (float d : { -1.0f, 1.0f }) { Path s; s.startNewSubPath (d * r * b[0] * 0.3f, -r * 1.1f); s.quadraticTo (d * r * b[0] * 1.25f, 0, d * r * b[0] * 0.28f, r * 1.3f); s.lineTo (d * r * b[1] * 0.28f, r * 1.3f); s.quadraticTo (d * r * b[1] * 1.3f, 0, d * r * b[1] * 0.3f, -r * 1.1f); s.closeSubPath(); g.fillPath (s); }
            if (lit > 0.03f) { ColourGradient q2 (tone (Colour (0xfffff0aa), lit * 0.95f), 0, r * 0.75f, tone (Colour (0xffffe45c), 0), 0, -r * 0.7f, true); g.setGradientFill (q2); g.fillRect (-r, -r * 1.3f, 2 * r, r * 2.7f); }
        }
        line (g, e, jmax (1.2f, r * 0.06f), c, 0.55f + lit * 0.45f);
        if (basket) { const float w = r * 0.24f, y0 = r * 1.75f; g.setColour (tone (lilac)); g.drawLine (-r * 0.24f, r * 1.28f, -w, y0, 1); g.drawLine (r * 0.24f, r * 1.28f, w, y0, 1); g.setColour (tone (straw)); g.fillRect (-w, y0, 2 * w, r * 0.36f); if (lit > 0.08f) { Path f; f.startNewSubPath (-r * 0.11f, y0 - r * 0.06f); f.quadraticTo (0, y0 - r * (0.25f + lit * 0.5f), r * 0.11f, y0 - r * 0.06f); f.closeSubPath(); g.setColour (tone (yellow)); g.fillPath (f); } }
    }

    //==========================================================================
    void sky (Graphics& g, float D, bool wink, float since)
    {
        meadow (g, 246, 7); barn (g, 130, 244, 0.5f);
        auto at = [&] (int d, float u, float n) { const float q = u * u * (1.6f - 0.6f * u); return P (520 + (d ? 1.0f : -1.0f) * (112 + 372 * u) + sway (n + (float) d * 3) * 8, jlimit (62.0f, 214.0f, 138 - D * (D > 0 ? 76.0f : 84.0f) * q) + std::sin (time * 0.9f + n * 1.3f + (float) d) * 3); };
        for (int d = 0; d < 2; ++d)
        {
            const Colour c = d ? rose : mint; float end = 0; for (auto& e : echoes) if (e.g > 0 && e.d == d) end = jmax (end, (float) e.t); if (end <= 0) continue; Path p; for (int k = 0; k <= 24; ++k) { const auto q = at (d, end / span * (float) k / 24, (float) k * 0.3f); if (k) p.lineTo (q); else p.startNewSubPath (q); } dashes (g, p, 1.5f, 2, 7, c, 0.3f);
            for (int k = 7; k >= 0; --k) { const size_t i = (size_t) (d * 8 + k); const auto& e = echoes[i]; if (e.g <= 0) continue; const float a = glow (i, 6); const auto q = at (d, (float) e.t / span, (float) e.i); Graphics::ScopedSaveState st (g); g.addTransform (rubber (d, q.x, q.y)); balloon (g, q.x, q.y - a * 9, (7 + 20 * std::sqrt (e.g)) * (1 + a * 0.12f), a, c, true); }
for (auto& z : trips) if (const float a = time - z.t; a >= 0 && a < end) { const auto q = at (d, a / span, a * 3); dot (g, q.x, q.y, 7, c, 0.35f * jmin (1.0f, (end - a) * 5)); dot (g, q.x, q.y, 3.2f, Colours::white, jmin (1.0f, (end - a) * 5)); }
        }
        const float f = since < 1 ? std::exp (-since * 3.2f) : 0, y = std::sin (time * 0.8f) * 3 - f * 5 + sway (1) * 3, x = 520 + sway (3) * 6; g.addTransform (rubber (2, x, 150)); balloon (g, x, 91 + y, 47, 0.18f + f * 0.7f, Colour (0xffb06bff), false); g.setColour (tone (lilac)); g.drawLine (x - 13, 151 + y, x - 37, 203 + y, 1.5f); g.drawLine (x + 13, 151 + y, x + 37, 203 + y, 1.5f);
        { Graphics::ScopedSaveState q (g); g.reduceClipRegion (Rectangle<float> (x - 60, 120, 120, 86 + y).toNearestInt()); Look l; l.head = true; l.wink = wink; l.shut = blink(); l.nod = -f * 2; cow (g, x - 30, 238 + y, 1.3f, l); }
        Path b; b.startNewSubPath (x - 40, 203 + y); b.lineTo (x + 40, 203 + y); b.lineTo (x + 34, 237 + y); b.lineTo (x - 34, 237 + y); b.closeSubPath(); shape (g, b, straw, 2); g.setColour (tone (wood)); for (int k = -2; k < 3; ++k) g.drawLine (x + (float) k * 14, 206 + y, x + (float) k * 12.4f, 236 + y, 1.5f); for (float q : { 214.0f, 225.0f }) g.drawLine (x - 37, q + y, x + 37, q + y, 1.5f); Path rim; rim.addRoundedRectangle (x - 43, 199 + y, 86, 8, 4); shape (g, rim, Colour (0xffd99b4a), 1.5f);
    }
    void pong (Graphics& g, float, bool, float since)
    {
        meadow (g, 224, 10); barn (g, 62, 226, 0.8f); const float ground = 256, top = 196; g.setColour (tone (Colour (0xff9a7bff))); g.drawLine (372, top, 380, ground, 5); g.drawLine (668, top, 660, ground, 5); Path t; t.addRoundedRectangle (330, top - 5, 380, 11, 3); t.applyTransform (rubber (2, 520, top)); g.setColour (tone (Colour (0xff1f9c8c))); g.fillPath (t); line (g, t, 2, cream); g.setColour (tone (cream)); g.drawLine (520, top - 5, 520, top - 32, 2); g.drawLine (512, top - 30, 528, top - 30, 2);
        float swing[2] {};  for (size_t i = 0; i < kEchoes; ++i) if (echoes[i].g > 0) swing[echoes[i].d] = jmax (swing[echoes[i].d], glow (i, 7)); if (since < 0.4f) swing[0] = jmax (swing[0], std::exp (-since * 7));
        Path b; b.addRoundedRectangle (428, 46, 184, 38, 6); g.setColour (tone (Colour (0xff120e30))); g.fillPath (b); line (g, b, 2, violet); text (g, "A " + String (score[0]), 444, 74, mint, 30); text (g, String (score[1]) + " B", 596, 74, rose, 30, 2);
        for (int d = 0; d < 2; ++d)
        {
            const float f = d ? -1.0f : 1.0f, x = d ? 832.0f : 208.0f, z = swing[d]; Look l; l.flip = d == 1; l.shut = blink ((float) d * 1.9f); l.turn = sway ((float) d + 2) * 0.06f - f * z * 0.05f; l.leg = z * 0.18f; l.tail = std::sin (time * 1.4f + (float) d); Graphics::ScopedSaveState st (g); g.addTransform (rubber (d, x, ground)); cow (g, x + sway ((float) d) * 6, ground, 1.85f, l);
            Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::rotation (f * (1.05f - z)).translated (x + f * 66, 189)); g.setColour (tone (Colour (0xffc38b33))); g.fillRect (-3, -26, 6, 28); shape (g, ellipse (0, -39, 15, 18), d ? rose : mint, 2);
        }
        auto ball = [&] (float a, P& p, int& side) { float t0 = 0; for (int k = 0; k < 16; ++k) { const auto& e = echoes[(size_t) k]; if (e.g <= 0) return false; if (a < (float) e.t) { const float u = (a - t0) / jmax (0.01f, (float) e.t - t0), xa = e.d ? 310.0f : 730.0f, xb = e.d ? 730.0f : 310.0f, h = jlimit (16.0f, 92.0f, 66 + e.s * 3.6f); p = { xa + (xb - xa) * u, u < 0.72f ? 164 + 24 * u / 0.72f - std::sin (u / 0.72f * pi) * h : 188 - std::sin ((u - 0.72f) / 0.28f * pi / 2) * 24 }; side = e.d; return true; } t0 = (float) e.t; } return false; };
        for (auto& z : trips) { const float a = time - z.t; if (a >= 0) for (int k = 9; k >= 0; --k) { P p; int d = 0; const float age = a - (float) k * 0.014f; if (age <= 0 || ! ball (age, p, d)) continue; const float r = (7 + 9 * std::sqrt (jmax (0.0f, gainAt (-1, age)))) * jmin (1.0f, z.z + 0.2f); p.y += sway (5) * 5; if (k) dot (g, p.x, p.y, r * 0.85f, d ? rose : mint, 0.3f * (1 - (float) k / 10)); else shape (g, ellipse (p.x, p.y, r, r), yellow, 1.5f); } }
        for (size_t i = 0; i < kEchoes; ++i) if (echoes[i].g > 0) { const float h = glow (i, 6); if (h > 0.05f) { const float r = 14 + (1 - h) * 40 * (0.4f + echoes[i].g), x = echoes[i].d ? 734.0f : 306.0f; g.setColour (tone (echoes[i].d ? rose : mint, h * 0.7f)); g.drawEllipse (x - r, 164 - r, 2 * r, 2 * r, 3); } }
    }
    void moon (Graphics& g, float D, bool wink, float since)
    {
        { Graphics::ScopedSaveState st (g); g.addTransform (rubber (2, 520, 200)); dot (g, 520, 186, 104, yellow, 0.12f); dot (g, 520, 186, 82, yellow); const float holes[5][3] = { { 486, 160, 14 }, { 556, 196, 20 }, { 508, 214, 11 }, { 560, 140, 8 }, { 462, 200, 8 } }; for (auto& h : holes) dot (g, h[0], h[1], h[2], Colour (0xffe0b93f)); }
        meadow (g, 236, 10); barn (g, 930, 232, 0.8f);
        auto at = [&] (float u) { return P (118 + 800 * u, 246 - 4 * u * (1 - u) * 138 - (D > 0 ? D * 96 * u * u : D * 8 * u) + sway (u * 5) * 7); }; auto lean = [&] (float u) { const auto a = at (jmax (0.0f, u - 0.01f)), b = at (u + 0.01f); return jlimit (-0.75f, 0.75f, std::atan2 (b.y - a.y, b.x - a.x) * 0.7f); };
        Path p; for (int k = 0; k <= 50; ++k) { const auto q = at ((float) k / 50).translated (0, -26); if (k) p.lineTo (q); else p.startNewSubPath (q); } dashes (g, p, 2, 3, 8, pink, 0.6f);
        std::array<int, kEchoes> order; for (int i = 0; i < kEchoes; ++i) order[(size_t) i] = i; std::sort (order.begin(), order.end(), [this] (int a, int b) { return echoes[(size_t) a].t < echoes[(size_t) b].t; }); std::array<bool, kEchoes> see {}; float px = 0; for (int i : order) { const auto& e = echoes[(size_t) i]; if (e.g <= 0) continue; const float x = at ((float) e.t / span).x; if (x - px >= 52) { see[(size_t) i] = true; px = x; } }
        for (int k = kEchoes; --k >= 0;) { const size_t i = (size_t) order[(size_t) k]; const auto& e = echoes[i]; if (e.g <= 0) continue; const float u = (float) e.t / span, a = glow (i, 4.5f); const auto q = at (u); if (a > 0.03f && see[i]) { auto l = ghost (e.d, jmin (0.92f, a)); l.turn = lean (u); l.leg = 0.5f; cow (g, q.x, q.y, 0.4f + 0.8f * std::sqrt (e.g), l); } else dot (g, q.x, q.y - 26, 2 + 4 * e.g, e.d ? rose : mint, 0.5f); }
        for (auto& z : trips) { const float age = time - z.t, u = age / span; if (u < 0 || u >= 1) continue; const auto q = at (u); Look l; l.turn = lean (u); l.leg = 0.5f + std::sin (age * 9) * 0.08f; l.alpha = jmin (1.0f, u * 25, (1 - u) * 14); cow (g, q.x, q.y, 0.4f + 0.75f * std::sqrt (jmax (0.0f, gainAt (-1, age))), l); }
        const float hop = since < 1 ? std::exp (-since * 7) : 0; Look l; l.wink = wink; l.shut = blink(); l.tail = std::sin (time * 1.4f); l.squash = 1 - hop * 0.12f; Graphics::ScopedSaveState st (g); g.addTransform (rubber (0, 88, 252)); cow (g, 88, 252, 1.45f, l);
    }
    void ufo (Graphics& g, float D, bool, float since)
    {
        float lit[2] {}; for (size_t i = 0; i < kEchoes; ++i) if (echoes[i].g > 0) lit[echoes[i].d] = jmax (lit[echoes[i].d], glow (i, 3)); auto bob = [this] (int d) { return std::sin (time * 1.1f + (float) d * 2) * 4 + sway ((float) d) * 5; }; auto home = [this] (int d) { return (d ? 778.0f : 262.0f) + sway ((float) d + 4) * 14; };
        meadow (g, 232, 10); const float f = since < 1 ? std::exp (-since * 5) : 0; if (f > 0.03f) dot (g, 520, 212, 62, yellow, f * 0.22f); { Graphics::ScopedSaveState st (g); g.addTransform (rubber (2, 520, 234)); barn (g, 520, 234, 0.85f + f * 0.05f); }
        for (int d = 0; d < 2; ++d) { const float x = home (d), y = 74 + bob (d); Path b; b.startNewSubPath (x - 24, y); b.lineTo (x + 24, y); b.lineTo (x + 92, 258); b.lineTo (x - 92, 258); b.closeSubPath(); g.setColour (tone (d ? rose : mint, 0.13f + lit[d] * 0.3f)); g.fillPath (b); oval (g, x, 256, 92, 9, d ? rose : mint, 0.25f + lit[d] * 0.4f); }
        for (int k = kEchoes; --k >= 0;) { const size_t i = (size_t) k; const auto& e = echoes[i]; if (e.g <= 0) continue; const float a = glow (i, 2.8f); if (a < 0.03f) continue; const float h = -std::log (a) / 2.8f * 1.8f, q = jmin (1.0f, (float) e.i / 8), y = D >= 0 ? 246 - (18 + 112 * (0.3f + 0.7f * D)) * q : 156 + 96 * q * (0.3f - 0.7f * D); auto l = ghost (e.d, jmin (0.95f, a * 1.15f)); l.flip = e.d == 1; l.leg = 0.35f; l.turn = std::sin ((float) e.i * 1.7f) * 0.3f + (e.r ? pi * jmin (1.0f, h) : 0) + h * 0.15f; cow (g, home (e.d) + (e.i % 4 < 2 ? -27.0f : 27.0f), jmin (256.0f, y + (D >= 0 ? -16.0f : 16.0f) * h), 0.36f + std::sqrt (e.g), l); }
        for (int d = 0; d < 2; ++d)
        {
            Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::rotation (sway ((float) d + 1) * 0.08f + (d ? -1.0f : 1.0f) * lit[d] * 0.07f).translated (home (d), 78 + bob (d) - lit[d] * 5).followedBy (rubber (d, home (d), 78))); Path dome; dome.addPieSegment (-28, -36, 56, 58, -pi / 2, pi / 2, 0); g.setColour (tone (mint, 0.75f)); g.fillPath (dome); line (g, dome, 2, dark); oval (g, 0, -20, 8, 10, cream); g.setColour (tone (dark)); g.fillPath (ellipse (-3, -22, 1.8f, 2.8f, 0.3f)); g.fillPath (ellipse (3, -22, 1.8f, 2.8f, -0.3f));
            shape (g, ellipse (0, 0, 62, 13), violet, 2); oval (g, 0, 6, 42, 8, purple); for (int k = 0; k < 5; ++k) dot (g, ((float) k - 2) * 21, 1 + (2 - std::abs ((float) k - 2)) * 2.4f, 3.4f, (k + (int) (time * 3)) % 5 == 0 || lit[d] > 0.5f ? yellow : lilac);
        }
    }
    bool blink (float shift = 0) const { return std::fmod (time + shift, 4.7f) < 0.13f; }

    void marks (Graphics& g)   // Pfeile fuer REVERSE, Uhr fuer LOOP
    {
        for (int d = 0; d < 2; ++d)
        {
            const Colour c = d ? rose : mint; if (live.rev[(size_t) d]) for (int k = 0; k < 2; ++k) { const float x = (d ? 1008.0f : 14.0f) + (float) k * 13; Path a; a.addTriangle (x + 11, 49, x, 56, x + 11, 63); g.setColour (c.withAlpha (0.85f)); g.fillPath (a); }
            if (live.loop[(size_t) d]) { const float x = d ? (live.rev[1] ? 988.0f : 1018.0f) : live.rev[0] ? 58.0f : 24.0f, u = en.loopPos[d].load() * 2 * pi; g.setColour (c.withAlpha (0.25f)); g.drawEllipse (x - 10, 46, 20, 20, 4); Path a; a.addCentredArc (x, 56, 10, 10, 0, 0, jmax (0.2f, u), true); line (g, a, 4, c); dot (g, x + std::sin (u) * 10, 56 - std::cos (u) * 10, 3, Colours::white); }
        }
    }
    bool cows() const { return proc.cows != 0; }
    float radius (double t) const { return 52 + 452 * (float) t / span; }
    static bool rightSide (const Echo& e) { return std::abs (e.p) > 0.02f ? e.p > 0 : e.d == 1; }
    static Path half (float rad, bool right) { Path a; a.addCentredArc (right ? 523.0f : 517.0f, 147, rad, rad, 0, right ? 0.0f : pi, right ? pi : 2 * pi, true); return a; }
    // Wie viel eines Echos auf dieser Seite klingt: 1 = voll, 0 = nichts. In der Mitte sind beide Seiten voll
    static float share (const Echo& e, bool right) { const float a = (jlimit (-1.0f, 1.0f, e.p) + 1) * 0.785398f, l = std::cos (a), q = std::sin (a), x = std::pow ((right ? q : l) / jmax (l, q), 1.4f); return x < 0.12f ? 0.0f : x; }
    // Ohne Kuehe: nur die Echos. Ein Kreis je Echo, Abstand = Zeit, Helligkeit und Staerke = Lautstaerke
    void rings (Graphics& g)
    {
        const double at = (time - shift) * en.rate(), sr = en.rate(); const float dim = live.on ? 1.0f : 0.5f; const bool oneSide = live.mode == Moon;
        // Der Klang laeuft als feine Welle von der Mitte nach aussen und trifft jeden Kreis genau im Moment seines Echos
        if (running) for (int d = 0; d < 2; ++d) for (float x = 58; x < 508; x += 9)
        {
            const double t = (x - 52) / 452 * span; const float v = jmax (en.levelAt (d, at - t * sr - span * sr * 0.02, at - t * sr), oneSide ? en.levelAt (1 - d, at - t * sr - span * sr * 0.02, at - t * sr) : 0.0f) * gainAt (oneSide || live.mode == Pong ? -1 : d, (float) t); if (v < 0.006f) continue;
            g.setColour ((d ? rose : mint).withAlpha (0.20f * dim * std::pow (jmin (1.0f, v), 0.45f))); g.strokePath (half (x, d == 1), PathStrokeType (9));
        }
        for (int k = kEchoes; --k >= 0;) for (bool right : { false, true })
        {
            const size_t i = (size_t) k; const auto& e = echoes[i]; if (e.g <= 0) continue; const float here = share (e, right), lit = ring[i] * dim * here, loud = std::sqrt (e.g * here); if (here <= 0) continue; const Colour c = e.d ? rose : mint, hot = c.interpolatedWith (Colours::white, lit * 0.6f); const Path a = half (radius (e.t) + sway ((float) e.i) * 3, right);
            if (lit > 0.02f) { g.setColour (c.withAlpha (0.16f * lit)); g.strokePath (a, PathStrokeType (26)); g.setColour (c.withAlpha (0.30f * lit)); g.strokePath (a, PathStrokeType (13)); } g.setColour (hot.withAlpha (jmin (1.0f, (0.08f + 0.34f * loud) * dim * jmin (1.0f, here * 1.5f) + 0.85f * lit))); g.strokePath (a, PathStrokeType (1.4f + 2.2f * loud + 2.5f * lit));
        }
        // Mitte: was du spielst. Voll, solange davon etwas trocken zu hoeren ist, bei MIX ganz rechts nur ein Ring
        const float dry = ! live.on ? 1.0f : live.wet ? 0.0f : 1 - live.v[Mix] * live.v[Mix], z = 24 + 6 * played; if (played > 0.02f) { g.setColour (cream.withAlpha (0.14f * played)); g.fillEllipse (520 - z * 1.5f, 147 - z * 1.5f, z * 3, z * 3); }
        g.setColour (cream.withAlpha (dry * (0.08f + 0.85f * played))); g.fillEllipse (520 - z, 147 - z, 2 * z, 2 * z); g.setColour (cream.withAlpha (0.35f + 0.6f * played)); g.drawEllipse (520 - z, 147 - z, 2 * z, 2 * z, 2);
        marks (g); if (const float k = time - stopped; k >= 0 && k < 1.35f) { const float q = k < 0.72f ? jmin (1.0f, k / 0.5f) : 1 - (k - 0.72f) / 0.63f; g.setColour (dark.withAlpha (jlimit (0.0f, 1.0f, q * 0.8f))); g.fillRect (0, 36, 1040, 222); }
    }

    void scene (Graphics& g)
    {
        const float D = bend * 2 - 1, since = time - lastIn; const bool wink = (live.loop[0] && live.loop[1]) || since < (live.mood (Stoned) > 0 ? 0.7f : 0.34f); ga = 1; g.fillAll (dark);
        g.setColour (Colour (0xff3b2f78).withAlpha (0.32f)); for (int x = 40; x < 1040; x += 40) g.fillRect ((float) x, 40.0f, 1.0f, 218.0f); for (int y = 60; y < 258; y += 40) g.fillRect (0.0f, (float) y, 1040.0f, 1.0f);
        if (! cows()) { rings (g); return; }
        // Wie ein Tunnel: ein Halbkreis je Echo, links A und rechts B, von innen nach aussen in der Reihenfolge der Zeit. Er leuchtet, wenn sein Echo klingt
        for (size_t i = 0; i < kEchoes; ++i)
        {
            const auto& e = echoes[i]; if (e.g <= 0) continue; const float rad = radius (e.t), lit = running ? ring[i] : glow (i, 6) * (0.5f + 0.5f * std::sqrt (e.g)); const Colour c = e.d ? rose : mint; const Path a = half (rad, rightSide (e));
            if (lit > 0.03f) { g.setColour (c.withAlpha (0.26f * lit)); g.strokePath (a, PathStrokeType (18)); } g.setColour (c.withAlpha (jmin (0.9f, 0.26f + 0.22f * std::sqrt (e.g) + 0.6f * lit))); g.strokePath (a, PathStrokeType (2 + 3.5f * lit));
        }
        for (auto& q : stars) { float x = q.a * 1040, y = 40 + q.b * 170, w = 1 + q.c * 1.6f; if (live.mood (Spaced) > 0) { const float z = std::fmod (q.c + time * 0.09f, 1.0f), a = q.a * 2 * pi; x = 520 + std::cos (a) * z * 560; y = 150 + std::sin (a) * z * 190; w = 1 + z * 3; } g.setColour ((q.c > 0.7f ? lilac : Colours::white).withAlpha (0.35f + q.c * 0.5f)); g.fillRect (x, y, w, w); }
        if (live.mode != Moon) { dot (g, 948, 78, 17, yellow); dot (g, 956, 72, 14, dark); } ga = 0.45f + 0.55f * (running ? en.duckNow.load() : 1.0f);
        switch (live.mode) { case Sky: sky (g, D, wink, since); break; case Pong: pong (g, D, wink, since); break; case Moon: moon (g, D, wink, since); break; default: ufo (g, D, wink, since); } ga = 1;
        if (live.mood (Stoned) > 0) { g.setColour (Colour (0xff50dc78).withAlpha (0.07f)); g.fillRect (0, 36, 1040, 222); for (int k = 0; k < 4; ++k) oval (g, std::fmod ((float) k * 290 + time * 11, 1240.0f) - 100, 120 + std::sin ((float) k * 2 + time * 0.3f) * 34, 170, 30, Colour (0xffbef0c8), 0.06f); }
        marks (g);
        const float k = time - stopped; if (k >= 0 && k < 1.35f)   // der Eimer fliegt
        {
            const float dim = k < 0.72f ? jmin (1.0f, k / 0.5f) : 1 - (k - 0.72f) / 0.63f, u = k / 1.35f; g.setColour (dark.withAlpha (jlimit (0.0f, 1.0f, dim * 0.72f))); g.fillRect (0, 36, 1040, 222); Graphics::ScopedSaveState q (g); g.addTransform (AffineTransform::rotation (u * 13).translated (540 + u * 330, 226 - std::abs (std::sin (u * 7.2f)) * 130 * (1 - u)));
            Path b; b.startNewSubPath (-18, -16); b.lineTo (18, -16); b.lineTo (13, 18); b.lineTo (-13, 18); b.closeSubPath(); shape (g, b, Colour (0xffb9c2cc), 2); Path h; h.addCentredArc (0, -16, 17, 17, 0, -pi / 2, pi / 2, true); line (g, h, 3, Colour (0xffb9c2cc)); g.setColour (cream); g.fillRect (-16, -15, 32, 6);
        }
    }

    //==========================================================================
    void paintMain (Graphics& g) override
    {
        const double begun = Time::getMillisecondCounterHiRes(); struct Took { double t; double& ms; ~Took() { ms += (Time::getMillisecondCounterHiRes() - t - ms) * 0.2; } } took { begun, paintMs };
        // Szene erst in ein Bild: DIRT verreisst bei Tape die Zeilen, bei DIGI wird es pixelig
        const float grit = live.v[Dirt], real = jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); const bool pixels = cows() && live.digi && grit > 0.04f; const float res = pixels ? jmin (real, 1.2f / (2 + grit * 7)) : real; const int w = jmax (8, roundToInt (1034 * res)), h = jmax (4, roundToInt (222 * res));
        if (canvas.getWidth() != w || canvas.getHeight() != h) canvas = Image (Image::RGB, w, h, false); { Graphics q (canvas); q.addTransform (AffineTransform::translation (-3, -36).scaled ((float) w / 1034, (float) h / 222)); scene (q); if (const float n = (time - modeAt) / 0.22f; n < 1) { q.setColour (dark.withAlpha (1 - n)); q.fillAll(); } }
        { Graphics::ScopedSaveState save (g); g.setOpacity (1); g.setImageResamplingQuality (pixels ? Graphics::lowResamplingQuality : Graphics::mediumResamplingQuality); g.drawImage (canvas, Rectangle<float> (3, 36, 1034, 222));
          if (const float torn = jmax (0.0f, grit - 0.5f) * 2; cows() && ! live.digi && torn > 0.02f) { g.reduceClipRegion (3, 36, 1034, 222); for (int n = 0; n < 3; ++n) { const float y = std::fmod ((float) n * 83 + time * (17 + (float) n * 9), 200.0f), bh = jmin (222 - y, 8 + (float) n * 7), dx = std::sin (time * (3 + (float) n) + (float) n * 2) * torn * torn * 13; const int sy = roundToInt (y * res), sh = jmax (1, roundToInt (bh * res)); const int dy = 36 + (int) y; g.drawImage (canvas, 3 + roundToInt (dx), dy, 1034, jmax (1, roundToInt (bh)), 0, jmin (sy, h - 1), w, jmin (sh, h - jmin (sy, h - 1))); } } }
        g.setColour (Colour (0xff120e30)); g.fillRect (3, 3, SW - 6, 33); g.fillRect (3, 258, SW - 6, 29);
        for (int i = 0; i < 2; ++i) turnBack (g, turnX + 24 * (float) i, i == 1, i ? proc.history.canRedo() : proc.history.canUndo());
        const int turn = turnAt (getMouseXYRelative().toFloat()); header (g, cowX - 12, turn >= 0 ? String (turn ? "REDO" : "UNDO") : live.loop[0] && live.loop[1] ? String ("HOLDING THE HERD") : String (kModeKinds[live.mode]));
        for (int i = 0; i < kModes; ++i) { const bool on = live.mode == i; const float x = modeX + 86 * (float) i; g.setColour (on ? pink : Colour (0xff241a52)); g.fillRect (x, 6.0f, 80.0f, 26.0f); text (g, kModeNames[i], x + 40, 26, on ? dark : Colour (0xffd9d0ff), 24, 1); }
        { const bool on = cows(); text (g, "COWS", cowX, 27, on ? pale : Colour (0xff7f74b8), 20); const float x = cowX + 40, y = 13; g.setColour (on ? mint.withAlpha (0.35f) : Colour (0xff241a52)); g.fillRoundedRectangle (x, y, 32, 14, 7); g.setColour (on ? mint : Colour (0xff7f74b8)); g.drawRoundedRectangle (x, y, 32, 14, 7, 1.5f); g.fillEllipse (on ? x + 20 : x + 2, y + 2, 10, 10); }
        text (g, "A  " + timeText (0), 14, 280, mint, 24); text (g, timeText (1) + "  B", 1026, 280, rose, 24, 2);
        for (auto& k : keys()) { const bool on = k.flag < 0 ? live.scale > 0 : proc.value (HP::flagId (k.flag)) > 0.5f; g.setColour (on ? k.c : Colour (0xff241a52)); g.fillRect (k.x, 262, k.w, 23); text (g, k.flag < 0 ? "SCALE " + String (kScaleNames[live.scale]) : k.flag == HP::Link && live.link ? String (kLinkNames[live.link]) : String (k.shown), (float) k.x + (float) k.w / 2, 280, on ? dark : Colour (0xffd9d0ff), 22, 1); }
    }
    String timeText (int d) const { return ed.timeText (live, d); }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; if (p.y < 36 && p.x >= cowX - 6 && p.x < cowX + 78) { ed.setCows (! cows()); return; } if (const int turn = turnAt (p); turn >= 0) { const bool again = turn == 1; const auto what = again ? proc.history.redo() : proc.history.undo(); message (again ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); return; } if (p.y < 36) { const int i = (int) std::floor ((p.x - modeX) / 86); if (p.x >= modeX && i < kModes) { proc.setParam ("mode", (float) i); proc.dirty = true; message (kModeNames[i], kModeKinds[i]); } return; }
        if (p.y < 258) { grab (p); return; } for (auto& k : keys()) if (p.x >= (float) k.x && p.x < (float) (k.x + k.w))
        {
            const String n (k.name); if (k.flag == HP::LoopA || k.flag == HP::LoopB) ed.loop (k.flag - HP::LoopA); else if (k.flag == HP::HalfA || k.flag == HP::HalfB) ed.half (k.flag - HP::HalfA);
            else if (k.flag < 0) { const int s = (roundToInt (proc.value ("scale")) + 1) % kScales; proc.setParam ("scale", (float) s); proc.dirty = true; message ("SCALE", s && std::abs (proc.value ("pitch") - 0.5f) < 0.015f ? String (kScaleNames[s]) + ", TURN PITCH" : String (kScaleNames[s])); } else if (k.flag == HP::Link) ed.setLink ((live.link + 1) % kLinks); else ed.toggle (HP::flagId (k.flag), n); return;
        }
    }
    // Gebogener Pfeil, links zurueck, rechts wieder vor
    // Oben: links Presets, dann die Modi, rechts COWS und ganz am Rand UNDO und REDO, weit weg von den Presets
    static constexpr float modeX = 300, cowX = 890, turnX = 993; static int turnAt (Point<float> p) { return p.y < 36 && p.x >= turnX - 12 ? p.x >= turnX + 12 ? 1 : 0 : -1; }
    void turnBack (Graphics& g, float x, bool forward, bool lit) const
    {
        const float d = forward ? 1.0f : -1.0f; Path p; p.startNewSubPath (x - d * 5, 27); p.cubicTo (x - d * 11, 19, x - d * 3, 14, x + d * 6, 17); Path tip; tip.addTriangle (x + d * 9, 18.5f, x + d * 2.5f, 21.5f, x + d * 4, 12);
        g.setColour ((lit ? mint : pale).withAlpha (lit ? 1.0f : 0.3f)); g.strokePath (p, PathStrokeType (2, PathStrokeType::curved, PathStrokeType::rounded)); g.fillPath (tip);
    }

    //==========================================================================
    // Ziehen im Bild. Seiten: nach aussen TIME, hoch und runter PITCH. Mitte: nach aussen WIDE, hoch und runter REPEATS
    static int zoneAt (P p) { return std::abs (p.x - 520) < 85 ? 2 : p.x > 520 ? 1 : 0; }
    void grab (P p) { held = true; axis = 0; from = p; zone = zoneAt (p); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (! held || browser) return; const auto d = e.position - from; const float out = (zone == 1 || (zone == 2 && from.x >= 520)) ? d.x : -d.x;
        if (axis == 0)
        {
            if (jmax (std::abs (d.x), std::abs (d.y)) < 6) return; axis = std::abs (d.x) > std::abs (d.y) ? 1 : 2; knob = zone == 2 ? (axis == 1 ? Wide : Repeats) : axis == 2 ? Pitch : zone == 1 && ! live.link ? TimeB : TimeA; param = proc.apvts.getParameter (HP::knobId (knob)); start = param->getValue(); param->beginChangeGesture();
        }
        pullTo[0] = axis == 1 ? std::tanh (out / 170) : 0; pullTo[1] = axis == 2 ? std::tanh (-d.y / 90) : 0; param->setValueNotifyingHost (jlimit (0.0f, 1.0f, start + (axis == 1 ? out / 420 : -d.y / 200))); proc.dirty = true; message (kKnobNames[knob], ed.knobText (1 + knob));
    }
    void mouseUp (const MouseEvent&) override { if (axis && param) param->endChangeGesture(); held = false; axis = 0; param = nullptr; pullTo[0] = pullTo[1] = 0; }
    void mouseDoubleClick (const MouseEvent& e) override { if (browser || e.position.y < 36 || e.position.y >= 258 || zoneAt (e.position) == 2) return; proc.setParam ("pitch", 0.5f); proc.dirty = true; message ("PITCH", "STEADY"); }
    // Gummi: gezogene Figuren dehnen und stauchen sich und federn zurueck
    void spring (float dt) { const int n = jmax (1, (int) std::ceil (dt / 0.008f)); for (int k = 0; k < n; ++k) for (int a = 0; a < 2; ++a) { const float h = dt / (float) n; speed[a] += ((pullTo[a] - pull[a]) * 260 - speed[a] * 15) * h; pull[a] += speed[a] * h; } }
    AffineTransform rubber (int part, float x, float y) const { if (part != zone && ! (zone < 2 && live.link && part < 2)) return {}; const float a = pull[0], b = pull[1]; return AffineTransform::scale (jmax (0.4f, 1 + a * 0.45f - b * 0.18f), jmax (0.4f, 1 - a * 0.22f + b * 0.4f), x, y); }

String tipMain (P p) override
    {
        if (held && axis) return {}; if (p.y < 36) return p.x >= cowX - 6 && p.x < cowX + 78 ? tipFor ("COWS") : turnAt (p) == 0 ? String ("Undo: takes back the last change you made, a preset or RANDOM too.") : turnAt (p) == 1 ? String ("Redo: brings back what you just took back.") : p.x >= modeX && p.x < modeX + 344 ? tipFor (kModeNames[jlimit (0, kModes - 1, (int) ((p.x - modeX) / 86))]) : String();
        if (p.y < 258) return tipFor (zoneAt (p) == 2 ? "MIDDLE" : zoneAt (p) == 1 && ! live.link ? "SIDE B" : "SIDE A"); for (auto& k : keys()) if (p.x >= (float) k.x && p.x < (float) (k.x + k.w)) return tipFor (k.name); return p.x < 124 ? tipFor ("TIME A") : p.x > 920 ? tipFor ("TIME B") : String();
    }

    HerdEditor& ed; HerdProcessor& proc; Engine& en; Settings live; Echoes echoes {}, aim {}; std::array<float, kEchoes> heat {}, ring {}; std::array<Star, 70> stars; std::vector<Hit> hits; std::vector<Trip> trips; int score[2] {}; Image canvas; double lastMs = 0, shift = 0, paintMs = 0; int64_t lastNow = 0;
    bool held = false; int axis = 0, zone = 0, knob = 0; P from; RangedAudioParameter* param = nullptr; float start = 0, pull[2] {}, pullTo[2] {}, speed[2] {};
    float time = 100, span = 1, lastIn = -99, stopped = -99, nextDemo = 100.4f, ga = 1, lead = -99, travel = 1, bend = 0.5f, modeAt = -99, lastSound = -99, lastPush = -99, played = 0; int shownMode = -1; int seen = 0, stopSeen = 0, awake = 0; bool running = false; VBlankAttachment screenClock { this, [this] { sync(); } };
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
// Pegel im eigenen Fenster: links was hineingeht, rechts die Echos. Die Spitze bleibt kurz stehen
struct HerdEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (Engine& e) : en (e) { setTitle ("Level"); setTooltip ("How loud it is: your sound on the left, the echoes on the right. Pink is close to the limit."); }
    static constexpr int count = 28; static int bars (float v) { return roundToInt (v * count); }
    void tick (bool on)
    {
        for (int k = 0; k < 2; ++k) { const float a = k ? (on ? en.wetLevel.load() : 0.0f) : en.inLevel.load(), want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (a, -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        const std::array<int, 4> now { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]) }; if (now != shown) { shown = now; repaint(); }
    }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 22.0f : 6.0f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1; g.setColour ((i > 24 ? pink : i > 19 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, 234 - (float) i * 8, 12.0f, 5.5f); }
            text (g, k ? "FX" : "IN", x + 6, 258, pale, 16, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    Engine& en; float level[2] {}, peak[2] {}; std::array<int, 4> shown {};
};

// LINK: sechs Stellungen zwischen den beiden TIME-Reglern, unten ist aus
struct HerdEditor::LinkSlider : Component, SettableTooltipClient, copycow::ArrowTarget
{
    explicit LinkSlider (HerdEditor& e) : ed (e) { setTitle ("LINK"); setTooltip (tipFor ("LINK")); setMouseCursor (MouseCursor::PointingHandCursor); }
    static constexpr float bottom = 66, notch = 11; int value() const { return roundToInt (ed.proc.value ("link")); }
    void tick() { if (shown != value()) repaint(); }
    void paint (Graphics& g) override
    {
        shown = value(); const float x = (float) getWidth() * 0.5f, y = bottom - notch * (float) shown, end = bottom - notch * (kLinks - 1);
        auto bar = [&g] (float cx, float a, float b, float q, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - q, a - q, 2 * q, b - a + 2 * q, q); }; bar (x + 0.7f, end, bottom, 5, Colours::white.withAlpha (0.35f)); bar (x, end, bottom, 4.6f, Colour (0xff161518)); if (shown) bar (x, y, bottom, 1.6f, teal.withAlpha (0.8f)); for (int i = 0; i < kLinks; ++i) { const float p = bottom - notch * (float) i; bar (x, p, p, 1, Colour (0xff8a8890)); }
        auto cap = [&g] (float cx, float cy, float w, float h, float q, Colour c) { g.setColour (c); g.fillRoundedRectangle (cx - w * 0.5f, cy - h * 0.5f, w, h, q); }; cap (x + 1, y + 2, 21, 14, 5, Colours::black.withAlpha (0.35f)); cap (x, y, 21, 13, 5, Colour (0xff0c0c0e)); cap (x, y - 0.6f, 18.5f, 10, 4, Colour (0xff4a4950)); cap (x, y + 0.8f, 18, 8, 3.4f, Colour (0xff2b2a2f)); if (arrowOn) { Path l; l.addRoundedRectangle (x - 5.5f, y - 1.1f, 11, 2.2f, 1.1f); copycow::ArrowKeys::glow (g, l, 2.2f); } else cap (x, y, 11, 2.2f, 1.1f, shown ? teal : cream);
    }
    void slide (float y) { ed.setLink (jlimit (0, kLinks - 1, roundToInt ((bottom - y) / notch))); }
    void mouseDown (const MouseEvent& e) override { ed.proc.apvts.getParameter ("link")->beginChangeGesture(); slide (e.position.y); }
    void mouseDrag (const MouseEvent& e) override { slide (e.position.y); }
    void mouseUp (const MouseEvent&) override { ed.proc.apvts.getParameter ("link")->endChangeGesture(); }
    void arrow (int d, bool) override { ed.setLink (jlimit (0, kLinks - 1, value() + d)); }
    RangedAudioParameter* arrowParameter() override { return ed.proc.apvts.getParameter ("link"); }
    HerdEditor& ed; int shown = -1;
};

// Wo die Regler sitzen, in der Reihenfolge der Parameter. Jede Platte ist eine Gruppe mit Schild
namespace { struct Spot { float x, y, r, label, font; }; const Spot spots[kKnobs] { { 282, 519, 50, 605, 26 }, { 430, 519, 50, 605, 26 }, { 562, 519, 50, 605, 26 }, { 696, 519, 50, 605, 26 }, { 802, 519, 36, 605, 25 }, { 67, 733, 32, 801, 20 }, { 144, 733, 32, 801, 20 }, { 298, 733, 32, 801, 20 }, { 375, 733, 32, 801, 20 }, { 452, 733, 32, 801, 20 }, { 983, 733, 32, 801, 20 }, { 221, 733, 32, 801, 20 }, { 329, 469, 13, 474, 15 }, { 477, 469, 13, 474, 15 }, { 564, 733, 32, 801, 20 }, { 659, 733, 32, 801, 20 }, { 754, 733, 32, 801, 20 } }; const Point<int> lever { 162, 519 }; }
HerdEditor::HerdEditor (HerdProcessor& p) : CowEditor (p, 898, "HERD-AGAIN", "YOU HERD IT TWICE", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "HERD-AGAIN"), herdProc (p)
{
    auto x = std::make_unique<Stage> (*this); stage = x.get(); if (p.cows < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); p.cows = a.getUserSettings()->getIntValue ("cows", 1) ? 1 : 0; } setScreen (std::move (x), 130, 964.0f / SW); meter = std::make_unique<Meter> (herdProc.engine); content().addAndMakeVisible (*meter); meter->setBounds (1040, 130, 40, 269);
    addKnob ({ [] { return String ("MODE"); }, [] { return String ("mode"); }, 80, 519, 38, 605, 25, -1, "MODE", tipFor ("MODE") });
    for (int k = 0; k < kKnobs; ++k) { const char* label = kKnobNames[k]; const String id = HP::knobId (k); const Spot& q = spots[k]; addKnob ({ [label, k] { return k == LowCut ? String ("LOW") : k == HighCut ? String ("HIGH") : k == Spaced ? String ("SPACED") : k == AutoA || k == AutoB ? String() : String (label); }, [this, id, k] { return k == TimeB && proc.value ("link") > 0.5f ? String ("timeA") : id; }, q.x, q.y, q.r, q.label, q.font, k, label, tipFor (label) }); }
    link = std::make_unique<LinkSlider> (*this); content().addAndMakeVisible (*link); link->setBounds (342, 486, 28, 78);
    button ({ 882, 473, 92, 92 }, "LOOP", [this] { loopAll(); }); button ({ 990, 473, 92, 92 }, "TAPE STOP", [this] { tapeStop(); }); button ({ 843, 699, 68, 68 }, "RANDOM", [this] { proc.randomise(); flash = 6; screen->browser = false; }); button ({ 1020, 699, 68, 68 }, "ON", [this] { toggle ("on", "HERD-AGAIN"); });
    button ({ lever.x - 36, lever.y - 44, 72, 88 }, "DIGI", [this] { toggle ("digi", "DIGI"); });
    finish(); updates.attach (content(), *badge, screen->getBoundsInParent().reduced (3), pixelFace(), "herd-again", "HERD-AGAIN", JucePlugin_VersionString);
    hood.attach (content(), *badge, pixelFace(), "HERD-AGAIN", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); herdProc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
HerdEditor::~HerdEditor() { stopTimer(); }
void HerdEditor::pullForTest (int side, float x, float y) { stage->zone = side; stage->pull[0] = x; stage->pull[1] = y; }
float HerdEditor::shine (int d) const { float m = 0; for (size_t i = 0; i < kEchoes; ++i) if (stage->aim[i].g > 0 && stage->aim[i].d == d) m = jmax (m, stage->glow (i, 6) * std::sqrt (stage->aim[i].g)); return m; }
void HerdEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { addPress (r, n, std::move (f), tipFor (n)); }
void HerdEditor::setCows (bool on) { herdProc.cows = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cows", on ? 1 : 0); a.saveIfNeeded(); say ("COWS", on ? "ON" : "OFF, JUST ECHOES"); stage->repaint(); }
float HerdEditor::ringOf (int i, bool right) const { return stage->ring[(size_t) i] * Stage::share (stage->echoes[(size_t) i], right); }
void HerdEditor::loop (int d) { const auto id = HP::flagId (HP::LoopA + d); const bool on = proc.value (id) < 0.5f; proc.setParam (id, on ? 1.0f : 0.0f); if (! on) proc.setParam (HP::flagId (HP::HalfA + d), 0); say (d ? "LOOP B" : "LOOP A", on ? "RUNNING" : "OFF"); }
void HerdEditor::loopAll() { const bool both = proc.value ("loopA") > 0.5f && proc.value ("loopB") > 0.5f; for (int d = 0; d < 2; ++d) { proc.setParam (HP::flagId (HP::LoopA + d), both ? 0.0f : 1.0f); if (both) proc.setParam (HP::flagId (HP::HalfA + d), 0); } say ("LOOP", both ? "OFF" : "RUNNING"); }
void HerdEditor::half (int d) { const auto id = HP::flagId (HP::HalfA + d); const bool on = proc.value (id) < 0.5f; proc.setParam (id, on ? 1.0f : 0.0f); if (on) proc.setParam (HP::flagId (HP::LoopA + d), 1); say (d ? "LOOP B" : "LOOP A", on ? "HALF SPEED" : "FULL SPEED"); }
void HerdEditor::tapeStop() { proc.setParam ("tapeStop", 1); stopOff = 8; say ("TAPE STOP", herdProc.cows ? "OOPS, THE BUCKET" : "BRAKING"); if (! stage->running) stage->stopped = stage->time; }
int HerdEditor::lights() const { auto f = [this] (int i) { return proc.value (HP::flagId (i)) > 0.5f ? 1 : 0; }; return (f (HP::LoopA) & f (HP::LoopB)) | f (HP::On) << 1 | f (HP::Digi) << 2; }
// Notenwert, wenn es einer ist, sonst Millisekunden
String HerdEditor::timeText (const Settings& s, int d) const
{
    const double bpm = jmax (1.0, herdProc.bpmNow.load()), t = evenSeconds (s, d, bpm); if (s.sync) for (int i = 0; i < kNotes; ++i) if (std::abs (t * bpm / 60 - kNoteBeats[i]) < 1.0e-4) return kNoteNames[i];
    return t < 0.1 ? String (t * 1000, 1) + " MS" : t < 1 ? String (roundToInt (t * 1000)) + " MS" : String (t, 2) + " S";
}
void HerdEditor::setLink (int l) { if (l == roundToInt (proc.value ("link"))) return; proc.setParam ("link", (float) l); proc.dirty = true; static const char* const what[kLinks] = { "OFF", "SAME TIME", "B IS 3/4 OF A", "B IS 2/3 OF A", "GOLDEN, NEVER MEETS", "A UP, B DOWN" }; say ("LINK", what[l]); }
String HerdEditor::knobText (int i) const
{
    const auto s = herdProc.settings(); if (i == 0) return kModeNames[s.mode]; const int k = i - 1; const float v = s.v[(size_t) k]; auto two = [v] (const char* lo, const char* mid, const char* hi) { return std::abs (v - 0.5f) < 0.015f ? String (mid) : String (v < 0.5f ? lo : hi) + " " + String (roundToInt (std::abs (v - 0.5f) * 200)) + "%"; };
    auto hz = [] (double f) { return f < 1000 ? String (roundToInt (f)) + " HZ" : String (f / 1000, 1) + " KHZ"; };
    switch (k) { case TimeA: case TimeB: return timeText (s, k); case AutoA: case AutoB: return std::abs (v - 0.5f) < 0.02f ? String ("OFF") : String (v < 0.5f ? "DRIFT " : "JUMP ") + String (roundToInt (std::abs (v - 0.5f) * 200)) + "%"; case Pitch: return two ("DOWN", "STEADY", "UP"); case Speed: return two ("STAMPEDE", "EVEN", "SIESTA"); case LowCut: return v < 0.01f ? String ("OFF") : hz (lowCutHz (v)); case HighCut: return v > 0.99f ? String ("OFF") : hz (highCutHz (v)); default: return v < 0.01f ? String ("OFF") : (k == Dirt && s.digi ? "CRUSH " : "") + String (roundToInt (v * 100)) + "%"; }
}
// Mit SYNC geht TIME von Note zu Note
float HerdEditor::knobStep (int i) const { return (i - 1 == TimeA || i - 1 == TimeB) && proc.value ("sync") > 0.5f ? 1.0f / (kNotes - 1) : 0.01f; }
void HerdEditor::paintPanel (Graphics& g)
{
    struct Sign { const char* text; float x, y; }; for (auto& t : { Sign { "TYPE", 34, 428 }, { "ECHO", 232, 428 }, { "BEND", 646, 428 }, { "PLAY", 878, 428 }, { "SOUND", 34, 654 }, { "MOOD", 515, 654 }, { "LUCK", 831, 654 }, { "OUTPUT", 951, 654 } }) tag (g, t.text, t.x, t.y);
    const int l = lights();
    if (l & 1) light (g, { 888, 479, 80, 80 }, 1, true, 14); if (stopOff > 0) light (g, { 996, 479, 80, 80 }, 1, true, 14); if (flash > 0) light (g, { 847, 703, 60, 60 }, 1, true, 12); if (l & 2) light (g, { 1024, 703, 60, 60 }, 1, true, 12); if (l & 4) light (g, { (float) lever.x - 36, (float) lever.y - 44, 72, 88 }, 1, false, 0);
    handText (g, "LINK", 356, 605, 18, 1, ink); for (float x : { 346.0f, 494.0f }) handText (g, "AUTO", x, 474, 15, 0, ink); handText (g, "LOOP", 928, 605, 22, 1, ink); handText (g, "TAPE STOP", 1036, 605, 22, 1, ink); handText (g, "RANDOM", 877, 801, 20, 1, ink); handText (g, "ON", 1054, 801, 20, 1, ink); for (float x : { 221.0f, 298.0f }) handText (g, "CUT", x, 820, 20, 1, ink); handText (g, "OUT", 754, 820, 20, 1, ink); handText (g, "DIGI", (float) lever.x, 605, 25, 1, ink);
}
void HerdEditor::tickPanel()
{
    if (stage == nullptr) return; if (stopOff > 0 && --stopOff == 0) { proc.setParam ("tapeStop", 0); redraw ({ 962, 447, 134, 144 }); } else if (stopOff == 7) redraw ({ 962, 447, 134, 144 });
    link->tick(); meter->setAlpha (stage->live.on ? 1.0f : 0.35f); meter->tick (stage->live.on);
}
