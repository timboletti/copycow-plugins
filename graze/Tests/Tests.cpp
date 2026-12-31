#include <iostream>
#include <map>
#include "Editor.h"
#include "Processor.h"
using namespace juce;
struct GrazeTest { static copycow::Hood& hood (AudioProcessorEditor& e) { return static_cast<GrazeEditor&> (e).hood; } static copycow::ArrowKeys& arrows (AudioProcessorEditor& e) { return static_cast<GrazeEditor&> (e).arrows; } static copycow::UpdateLamp& lamp (AudioProcessorEditor& e) { return static_cast<GrazeEditor&> (e).updates; } };

static int failures = 0;
static int preset (const char* name) { for (int i = 0; i < graze::kNumPresets; ++i) if (String (graze::kPresets[i].name) == name) return i; jassertfalse; std::cout << "FEHLT " << name << "\n"; ++failures; return 0; }
static graze::Pad padOf (const graze::Settings& s) { graze::Pad d; d.make (s, { s.x, s.y }); return d; }
#define CHECK(c, what) do { const bool passed_ = (c); std::cout << (passed_ ? "ok    " : "FEHLER ") << what << "\n"; if (! passed_) ++failures; } while (0)

struct Host : AudioPlayHead
{
    double ppq = 0, bpm = 120; bool play = true;
    Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; }
};
struct Note { int64 at; int note, vel; bool operator== (const Note& o) const { return at == o.at && note == o.note && vel == o.vel; } };

// Spielt "beats" Viertel ab "from", gibt Note-an zurueck, zaehlt offene Noten
static std::vector<Note> run (GrazeProcessor& p, Host& h, double sr, int block, double from, double beats, int& open, float* peak = nullptr)
{
    p.setPlayHead (&h); p.prepareToPlay (sr, block); h.play = true; std::vector<Note> out; std::map<int, int> held;
    AudioBuffer<float> a (2, block); const auto total = (int64) std::llround (beats * 60 / h.bpm * sr);
    auto take = [&] (MidiBuffer& m, int64 base) { for (auto e : m) { auto msg = e.getMessage(); if (msg.isNoteOn()) { out.push_back ({ base + e.samplePosition, msg.getNoteNumber(), msg.getVelocity() }); held[msg.getNoteNumber()]++; } else if (msg.isNoteOff()) held[msg.getNoteNumber()]--; } };
    for (int64 n = 0; n < total; n += block)
    {
        const int len = (int) jmin ((int64) block, total - n); a.setSize (2, len, false, false, true); h.ppq = from + (double) n / sr * h.bpm / 60; MidiBuffer m; p.processBlock (a, m); take (m, n);
        if (peak) *peak = jmax (*peak, a.getMagnitude (0, len));
    }
    h.play = false; a.setSize (2, block); MidiBuffer m; p.processBlock (a, m); take (m, total);
    open = 0; for (auto& [k, v] : held) open += std::abs (v);
    std::stable_sort (out.begin(), out.end(), [] (auto& x, auto& y) { return x.at != y.at ? x.at < y.at : x.note < y.note; });
    return out;
}

#include "Neu3.h"

int main (int argc, char** argv)
{
    if (argc > 2 && String (argv[1]) == "--gold")   // Vergleich fuer die naechste Version: Projekte und ihre Noten
    {
        ScopedJuceInitialiser_GUI gui; String text; struct Fall { const char* preset; float tipsy, stoned, spaced; bool wander, euclid; int loop, mod; };
        const Fall f[] = { { "STEADY BARN", 0.6f, 0, 0, true, false, 0, 0 }, { "STEADY GALLOP", 0, 0, 0.8f, true, false, 0, 0 }, { "STEADY SILO", 0.4f, 0.3f, 0.5f, false, false, 0, 0 }, { "STEADY BARN", 0.2f, 0, 0.2f, true, false, 3, 1 }, { "STEADY GALLOP", 0, 0, 0, true, false, 0, 2 }, { "STEADY SILO", 0.5f, 0, 0.6f, true, true, 0, 3 }, { "STEADY BARN", 0, 0, 0, true, false, 0, 4 } };
        for (auto& q : f)
        {
            GrazeProcessor p; int index = 0; for (int i = 0; i < graze::kNumPresets; ++i) if (String (graze::kPresets[i].name) == q.preset) index = i; p.loadPreset (index); auto P = [&] (const char* id, float v) { p.setParam (id, v); }; P ("tipsy", q.tipsy); P ("stoned", q.stoned); P ("spaced", q.spaced); P ("drunk", q.wander); P ("euclid", q.euclid); P ("loop", (float) q.loop); P ("range", 0.6f);
            if (q.mod & 1) { P ("mod1Shape", 0); P ("mod1Target", graze::kTipsy); P ("mod1Depth", 0.7f); P ("mod1Range", 1); P ("mod2Shape", 6); P ("mod2Target", graze::kSpaced); P ("mod2Depth", 0.5f); }
            if (q.mod & 2) { P ("mod3Shape", 2); P ("mod3Target", 7); P ("mod3Depth", 0.4f); p.setParam (GrazeProcessor::cellId (2, graze::kTipsy), 0.6f); p.setParam (GrazeProcessor::cellId (2, graze::kSpaced), -0.5f); P ("mod4Shape", 1); P ("mod4Target", graze::kOwnTargets + 2); P ("mod4Depth", 0.5f); P ("mod5Shape", 3); P ("mod5Target", graze::kOwnTargets + 8 + 2); P ("mod5Depth", 0.4f); }
            if (q.mod & 4) { P ("roam", 0.7f); P ("chaos", 0.3f); P ("mod6Shape", 0); P ("mod6Target", graze::kLevels + 2); P ("mod6Depth", 0.8f); }
            MemoryBlock b; p.getStateInformation (b); Host c; int o = 0; text << b.toBase64Encoding() << "\n"; for (auto& n : run (p, c, 44100, 512, 0, 32, o)) text << n.at << "," << n.note << "," << n.vel << ";"; text << "\n";
        }
        File::getCurrentWorkingDirectory().getChildFile (String (argv[2])).replaceWithText (text); return 0;
    }
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; GrazeProcessor p; Host h; int open = 0;

    // Bilder fuer docs/screenshots: GrazeTests --bilder <Ordner>
    if (argc > 2 && String (argv[1]) == "--bilder")
    {
        const File dir = File::getCurrentWorkingDirectory().getChildFile (String (argv[2])); dir.createDirectory(); p.sizePercent = 100; h.bpm = 120; p.cows = 1;
        auto picture = [&] (const String& name, int look)
        {
            p.loadPreset (preset ("STEADY GALLOP")); p.setParam ("drunk", 1); p.setParam ("range", 0.35f); p.setParam ("x", 0.42f); p.setParam ("y", 0.6f); p.look = look;
            if (p.modOpen) { const int tg[] = { graze::kCowX, 7, graze::kStoned, graze::kLevels + 8, graze::kOwnTargets }; const float sh[] = { 0, 6, 8, 2, 4 }, beats[] = { 8, 2, 1, 3, 1.5f }; for (int i = 0; i < 5; ++i) { const String id = "mod" + String (i + 1); p.setParam (id + "Shape", sh[i]); p.setParam (id + "Rate", milkshake::rateForBeats (beats[i])); p.setParam (id + "Target", (float) tg[i]); p.setParam (id + "Depth", i % 2 ? -0.35f : 0.5f); } p.setParam (GrazeProcessor::cellId (0, graze::kCowY), 0.3f); }
            p.dirty = false; p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true; AudioBuffer<float> b (2, 512); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); double q = 0;
            for (int i = 0; i < 100; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = q; p.processBlock (b, m); q += 512 / 44100.0 * 2; } MessageManager::getInstance()->runDispatchLoopUntil (34); }
            const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f); const auto f = dir.getChildFile (name); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (img, out);
            std::cout << name << " " << img.getWidth() << " x " << img.getHeight() << "\n";
        };
        if (argc > 3)   // Kuh in verschiedenen Lagen
        {
            struct Shot { const char* name; float x, y; bool wander, euclid; }; int n = 0;
            for (auto q : { Shot { "steht", 0.35f, 0.5f, false, false }, Shot { "laeuft", 0.45f, 0.55f, true, false }, Shot { "rand", 1.0f, 1.0f, false, false }, Shot { "ecke", 0.0f, 0.0f, false, false }, Shot { "euclid", 0.4f, 0.4f, true, true } })
            {
                p.loadPreset (preset ("STEADY BARN")); p.look = 1; p.setParam ("x", q.x); p.setParam ("y", q.y); p.setParam ("drunk", q.wander); p.setParam ("euclid", q.euclid); p.setParam ("tipsy", 0.6f); p.setParam ("speed", 0.7f); p.dirty = false; p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true;
                AudioBuffer<float> b (2, 512); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); double pq = 0; for (int i = 0; i < 70 + n * 9; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = pq; p.processBlock (b, m); pq += 512 / 44100.0 * 2; } e->createComponentSnapshot (e->getLocalBounds(), true, 0.2f); MessageManager::getInstance()->runDispatchLoopUntil (34); } ++n;
                const auto img = e->createComponentSnapshot ({ 40, 122, 400, 364 }, true, 2.0f); const auto f = dir.getChildFile (String ("kuh_") + q.name + ".png"); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (img, out);
            }
            return 0;
        }
       #if ! COPYCOW_UPDATES_OFF
        {
            p.look = 2; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); e->setSize (e->getWidth(), e->getHeight()); auto snap = [&] (const char* n) { const auto f = dir.getChildFile (n); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (e->createComponentSnapshot (e->getLocalBounds(), true, 1.6f), out); };
            snap ("lampe.png"); std::function<Component*(Component*)> find = [&] (Component* c) -> Component* { for (auto* k : c->getChildren()) { if (k->getTitle().contains ("is out")) return k; if (auto* r = find (k)) return r; } return nullptr; };
            if (auto* l = find (e.get())) { std::cout << "Lampe " << l->getBounds().toString() << "\n"; const Point<float> q (20, 20); l->mouseUp (MouseEvent (Desktop::getInstance().getMainMouseSource(), q, {}, 1, 0, 0, 0, 0, l, l, Time::getCurrentTime(), q, Time::getCurrentTime(), 1, false)); snap ("liste.png"); } else std::cout << "KEINE LAMPE\n";
            return 0;
        }
       #endif
        picture ("metall.png", 1); picture ("holz.png", 2); picture ("fell.png", 3); p.modOpen = true; picture ("milkshake.png", 1); return 0;
    }

    // 1. Alle Presets spielen dasselbe wie im Mockup
    StringArray want; want.addLines (File (TEST_DIR).getChildFile ("expected.txt").loadFileAsString()); int wrong = 0;
    for (int i = 0; i < graze::kNumPresets; ++i)
    {
        p.loadPreset (i); auto s = p.currentSettings(); s.chaos = 0; const graze::Pos c { s.x, s.y }; String got;
        const auto d = padOf (s); for (int l = 0; l < graze::kLanes; ++l) { if (l) got << " "; for (int t = 0; t < graze::laneLength (s, c, l); ++t) got << (graze::cellAt (s, d, c, l, t, 0).hit ? "x" : "."); }
        if (got != want[i]) { if (++wrong < 6) std::cout << graze::kPresets[i].name << "\n  ist  " << got << "\n  soll " << want[i] << "\n"; }
    }
    CHECK (wrong <= 1 && want.size() >= graze::kNumPresets, graze::kNumPresets << " Presets wie im Mockup, ein Grenzfall erlaubt (Abweichungen: " << wrong << ")");

    // 2. Timing: gerade Kick exakt auf den Vierteln
    p.loadPreset (preset ("STEADY BARN")); p.setParam ("human", 0); p.setParam ("swing", 0); h.bpm = 125; float peak = 0;
    auto a = run (p, h, 48000, 512, 0, 16, open, &peak); int64 worst = 0; int kicks = 0;
    for (auto& n : a) if (n.note == 36) { const double grid = 60.0 / 125 * 48000; worst = jmax (worst, (int64) std::llabs (n.at - std::llround (std::round ((double) n.at / grid) * grid))); ++kicks; }
    CHECK (kicks == 16 && worst <= 1, "Kick 4/4 samplegenau (" << kicks << " Kicks, groesste Abweichung " << worst << ")");
    CHECK (open == 0, "Keine haengenden Noten"); CHECK (peak > 0.05f && peak <= 1.0f, "Eingebauter Sound hoerbar, Spitze " << peak);

    // 3. Puffergroesse egal, auch mit Chaos, Swing, Torkeln
    p.loadPreset (preset ("TIPSY FIESTA")); p.setParam ("chaos", 0.3f); p.setParam ("human", 0.5f);
    auto b1 = run (p, h, 44100, 64, 3.3, 64, open), b2 = run (p, h, 44100, 1024, 3.3, 64, open), b3 = run (p, h, 44100, 777, 3.3, 64, open);
    auto near = [] (const auto& x, const auto& y) { if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (x[i].note != y[i].note || std::llabs (x[i].at - y[i].at) > 1 || x[i].vel != y[i].vel) return false; return true; };
    CHECK (near (b1, b2) && near (b1, b3) && ! b1.empty(), "Gleich bei 64, 777 und 1024 Samples (" << (int) b1.size() << " Noten)");

    // 4. Alle Presets: keine haengenden Noten, irgendwas spielt, auch Euklid ueber lange Strecke
    int stuck = 0, silent = 0; for (int i = 0; i < graze::kNumPresets; ++i) { p.loadPreset (i); auto n = run (p, h, 44100, 512, 128, 8, open); stuck += open; silent += n.empty(); }
    CHECK (stuck == 0 && silent == 0, graze::kNumPresets << " Presets gespielt, haengend " << stuck << ", stumm " << silent);

    // 5. Loop-Sprung und negativer Vorlauf
    { p.loadPreset (preset ("STEADY BARN")); p.setPlayHead (&h); p.prepareToPlay (44100, 256); h.play = true; h.bpm = 120; AudioBuffer<float> buf (2, 256); std::map<int, int> held; int ons = 0; double q = -2;
      for (int i = 0; i < 4000; ++i) { h.ppq = q; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) { auto x = e.getMessage(); if (x.isNoteOn()) { ++held[x.getNoteNumber()]; ++ons; } else if (x.isNoteOff()) --held[x.getNoteNumber()]; } q += 256 / 44100.0 * 2; if (q >= 4) q -= 4; }
      h.play = false; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) if (e.getMessage().isNoteOff()) --held[e.getMessage().getNoteNumber()];
      int o = 0; for (auto& [k, v] : held) o += std::abs (v); CHECK (o == 0 && ons > 100, "Loop und Vorlauf sauber (" << ons << " Noten, offen " << o << ")"); }

    // 6. ON aus = still; SOUND aus = kein Audio, aber MIDI
    p.setParam ("on", 0); CHECK (run (p, h, 44100, 512, 0, 8, open).empty(), "ON aus: keine Noten"); p.setParam ("on", 1);
    p.setParam ("out", 1); peak = 0; CHECK (! run (p, h, 44100, 512, 0, 8, open, &peak).empty() && peak == 0, "SOUND aus: nur MIDI"); p.setParam ("out", 0);

 {
        p.loadPreset (preset ("WOODEN SOMBRERO")); const auto all = run (p, h, 44100, 512, 0, 16, open); p.setParam ("lane1", 0); const auto some = run (p, h, 44100, 512, 0, 16, open);
        int kicks1 = 0, rest0 = 0, rest1 = 0, k0 = 0; for (auto& n : all) (n.note == 36 ? k0 : rest0)++; for (auto& n : some) (n.note == 36 ? kicks1 : rest1)++;
        CHECK (k0 > 0 && kicks1 == 0 && rest0 == rest1 && open == 0, "KICK aus: nur die Kick fehlt"); p.loadPreset (3); CHECK (! p.currentSettings().lane[0], "Presetwechsel laesst Spur stumm"); p.setParam ("lane1", 1);
        // Umschalten mitten im Spiel
        p.setPlayHead (&h); p.prepareToPlay (44100, 256); h.play = true; AudioBuffer<float> buf (2, 256); int held = 0; for (int i = 0; i < 3000; ++i) { h.ppq = i * 256 / 44100.0 * h.bpm / 60; if (i % 7 == 0) p.setParam ("lane" + String (1 + i % 11), (float) (i / 7 % 2)); MidiBuffer m; p.processBlock (buf, m); for (auto e : m) held += e.getMessage().isNoteOn() ? 1 : e.getMessage().isNoteOff() ? -1 : 0; }
        h.play = false; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) held -= e.getMessage().isNoteOff() ? 1 : 0; CHECK (held == 0, "Spuren live umschalten: nichts haengt"); for (int i = 1; i < 6; ++i) p.setParam ("lane" + String (i), 1);
    }
    // WANDER
    {
        p.loadPreset (preset ("STEADY BARN")); p.setParam ("human", 0); p.setParam ("drunk", 1); p.setParam ("range", 0.8f); p.setParam ("speed", 0.8f);
        const auto still = [&] { p.setParam ("range", 0); auto r = run (p, h, 44100, 512, 0, 32, open); p.setParam ("range", 0.8f); return r; }(); p.setParam ("drunk", 0); const auto off = run (p, h, 44100, 512, 0, 32, open); p.setParam ("drunk", 1);
        CHECK (near (still, off), "RANGE 0 klingt wie WANDER aus");
        for (int l : { 1, 3, 5 }) { p.setParam ("loop", (float) l); const double beats = graze::kLoopBars[l] * 4.0; auto two = run (p, h, 48000, 480, 0, beats * 2, open); const auto half = (int64) std::llround (beats * 60 / h.bpm * 48000); std::vector<Note> a1, a2; for (auto n : two) { if (n.at < half) a1.push_back (n); else { n.at -= half; a2.push_back (n); } }
          CHECK (near (a1, a2) && ! a1.empty(), "LOOP " << graze::kLoopBars[l] << ": Beat wiederholt sich genau"); }
        p.setParam ("loop", 0); int differ = 0; const auto base = run (p, h, 44100, 512, 0, 64, open); for (auto* k : { "range", "speed", "sway" }) { const float old = p.apvts.getRawParameterValue (k)->load(); p.setParam (k, 0.4f); differ += ! near (base, run (p, h, 44100, 512, 0, 64, open)); p.setParam (k, old); } CHECK (differ == 3, "RANGE, SPEED und DRUNK wirken alle");
    }
    // SHIFT
    {
        auto row = [&] (int l) { const auto s = p.currentSettings(); const graze::Pos c { s.x, s.y }; const auto d = padOf (s); String r; for (int t = 0; t < graze::laneLength (s, c, l); ++t) r << (graze::cellAt (s, d, c, l, t, 0).hit ? "x" : "."); return r; };
        int wrongShift = 0; for (int i : { preset ("STEADY BARN"), preset ("ROLLING FENCE"), preset ("LIMPING BARN"), preset ("STEADY ORBIT"), preset ("STEADY MAZE") })
            for (int l = 0; l < graze::kLanes; ++l) for (int k : { -8, -3, 1, 2, 7 })
            {
                p.loadPreset (i); p.setParam ("chaos", 0); for (int t = 0; t < 16; ++t) while (p.getLock (l, t)) p.cycleLock (l, t);
                const auto before = row (l); p.setParam ("shift" + String (l + 1), (float) k); const auto after = row (l); const int n = before.length(); String wanted; for (int t = 0; t < n; ++t) wanted << String::charToString (before[graze::wrap (t - k, n)]); wrongShift += wanted != after;
            }
        CHECK (wrongShift == 0, "SHIFT dreht jede Spur richtig, normal und EUCLID (" << wrongShift << " Fehler)");
        p.loadPreset (preset ("STEADY BARN")); p.setParam ("human", 0); p.setParam ("swing", 0); p.setParam ("shift1", 1); const auto moved = run (p, h, 48000, 512, 0, 8, open); double q0 = -1; for (auto& n : moved) if (n.note == 36) { q0 = (double) n.at / 48000 * h.bpm / 60; break; }
        CHECK (std::abs (q0 - 0.25) < 0.001 && open == 0, "KICK SHIFT +1 kommt genau ein 16tel spaeter"); p.cycleLock (0, 0); CHECK (row (0)[0] == 'x', "Feste Schritte bleiben stehen");
        p.loadPreset (3); CHECK (p.currentSettings().shift[0] == 0, "Neues Preset: SHIFT wieder 0");
    }
    // MILKSHAKE
    {
        auto P = [&] (const char* id, float v) { p.setParam (id, v); };
        p.loadPreset (preset ("STEADY BARN")); P ("human", 0); P ("swing", 0); const auto dry = run (p, h, 44100, 512, 0, 32, open);
        P ("mod1Shape", milkshake::Square); P ("mod1Rate", milkshake::rateForBeats (4)); P ("mod1Target", 0); P ("mod1Depth", -1);   // Kick: 2 Schlaege weniger, 2 normal/mehr
        const auto wet = run (p, h, 44100, 512, 0, 32, open); auto kicksIn = [&] (auto& v, double a, double b) { int n = 0; for (auto& x : v) { const double q = (double) x.at / 44100 * h.bpm / 60; if (x.note == 36 && q >= a - 0.001 && q < b - 0.001) ++n; } return n; };
        CHECK (kicksIn (dry, 0, 2) == 2 && kicksIn (wet, 0, 2) == 0 && kicksIn (wet, 2, 4) >= 2 && kicksIn (wet, 4, 6) == 0 && kicksIn (wet, 6, 8) >= 2, "SQUARE auf KICK schaltet genau im Takt (" << kicksIn (wet, 0, 2) << "/" << kicksIn (wet, 2, 4) << ")");
        p.clearMods(); CHECK (near (dry, run (p, h, 44100, 512, 0, 32, open)), "CLEAR: wieder wie ohne MILKSHAKE");
        auto byNote = [] (std::vector<Note> x, std::vector<Note> y)   // je Note verglichen, ein Sample Rundung darf die Reihenfolge verschiedener Trommeln tauschen
        {
            auto order = [] (const Note& u, const Note& v) { return u.note != v.note ? u.note < v.note : u.at < v.at; }; std::sort (x.begin(), x.end(), order); std::sort (y.begin(), y.end(), order); int off = 0; if (x.size() != y.size()) { std::cout << "  " << x.size() << " gegen " << y.size() << "\n"; return false; }
            for (size_t i = 0; i < x.size(); ++i) if (x[i].note != y[i].note || std::llabs (x[i].at - y[i].at) > 1 || std::abs (x[i].vel - y[i].vel) > 1) { if (off++ < 3) std::cout << "  Note " << x[i].note << " bei " << (double) x[i].at / 44100 * 2 << " / " << (double) y[i].at / 44100 * 2 << " Staerke " << x[i].vel << " / " << y[i].vel << "\n"; } return off == 0;
        };
        {   // jedes Ziel wirkt, keine Form laesst etwas haengen
            for (int l = 0; l < graze::kLanes; ++l) { p.setParam ("lane" + String (l + 1), 1); p.setParam (GrazeProcessor::knobIds[l], l > 1 && l < 6 ? 0.85f : 0.6f); } p.setParam ("crash", 0.9f); P ("drunk", 1); P ("range", 0.6f); P ("tipsy", 0.4f); P ("stoned", 0.4f); P ("spaced", 0.4f); P ("sway", 0.4f); P ("leap", 0.4f); const auto base = run (p, h, 44100, 512, 0, 64, open); int bad = 0; String idle;
            for (int t = 0; t < graze::kOwnTargets; ++t) { int changed = 0; for (int sh = 0; sh < milkshake::kNumShapes; ++sh) { p.clearMods(); P ("mod1Shape", (float) sh); P ("mod1Rate", milkshake::rateForBeats (1.5)); P ("mod1Target", (float) t); P ("mod1Depth", 0.9f); changed += ! near (base, run (p, h, 44100, 512, 0, 64, open)); bad += open; } if (changed < 3) idle << graze::kTargetNames[t] << " " << changed << ", "; }
            CHECK (bad == 0 && idle.isEmpty(), "Alle " << graze::kOwnTargets << " Ziele wirken, haengend " << bad << " " << idle);
            p.clearMods(); P ("mod3Shape", 0); P ("mod3Target", graze::kTipsy); P ("mod3Depth", 0.6f); const auto one = run (p, h, 44100, 512, 0, 64, open); P ("mod7Shape", 4); P ("mod7Target", graze::kOwnTargets + 2); P ("mod7Depth", 0.8f); const auto two = run (p, h, 44100, 512, 0, 64, open); P ("mod7Target", graze::kOwnTargets + 8 + 2); const auto three = run (p, h, 44100, 512, 0, 64, open); CHECK (! near (one, two) && ! near (one, three) && ! near (two, three), "MOD7 bewegt RATE und DEPTH von MOD3");
            p.clearMods(); for (int i = 0; i < 6; ++i) { const String id = "mod" + String (i + 1); const int t[] = { graze::kStepsMod, graze::kSpeedMod, graze::kRangeMod, graze::kSpaced, graze::kLevels + 1, graze::kOwnTargets }; p.setParam (id + "Shape", (float) (i % 4)); p.setParam (id + "Target", (float) t[i]); p.setParam (id + "Depth", -0.6f); p.setParam (id + "Range", (float) (i % 3)); }
            CHECK (byNote (run (p, h, 44100, 64, 0, 64, open), run (p, h, 44100, 1111, 0, 64, open)) && open == 0, "STEPS, SPEED, RANGE, LEVEL moduliert: gleich bei jeder Puffergroesse");
            p.clearMods(); P ("drunk", 0); P ("tipsy", 0); P ("stoned", 0); P ("spaced", 0); P ("sway", 0); P ("leap", 0);
        }
        p.clearMods(); P ("mod1Shape", 0); P ("mod1Target", graze::kCowX); P ("mod1Depth", 0.8f); P ("mod2Shape", 6); P ("mod2Target", graze::kCowY); P ("mod2Depth", 0.7f); P ("mod3Shape", 9); P ("mod3Target", 7); P ("mod3Depth", 0.6f); p.setParam (GrazeProcessor::cellId (0, graze::kOwnTargets), 0.5f); P ("drunk", 1);
        CHECK (near (run (p, h, 44100, 64, 0, 64, open), run (p, h, 44100, 777, 0, 64, open)), "Mit Modulation gleich bei jeder Puffergroesse");
        MemoryBlock mm; p.getStateInformation (mm); GrazeProcessor q; q.setStateInformation (mm.getData(), (int) mm.getSize()); CHECK (near (run (p, h, 44100, 512, 0, 64, open), run (q, h, 44100, 512, 0, 64, open)), "Modulation speichern und laden");
        int stuckRnd = 0; for (int i = 0; i < 100; ++i) { p.randomise(); p.randomiseMods(); run (p, h, 44100, 512, 0, 16, open); stuckRnd += open; } CHECK (stuckRnd == 0, "100 mal RANDOM ueberall: nichts haengt");
        p.loadPreset (preset ("STEADY BARN")); { const auto plain = run (p, h, 44100, 512, 0, 32, open); P ("mod4Shape", 4); P ("mod4Target", 7); P ("mod4Depth", -1); const auto shaken = run (p, h, 44100, 512, 0, 32, open); P ("mod4On", 0); const auto offAgain = run (p, h, 44100, 512, 0, 32, open); CHECK (! near (plain, shaken) && near (plain, offAgain), "ON schaltet einen Modulator aus, Einstellung bleibt"); }
        p.loadPreset (0); CHECK (p.modSettings().slot[0].depth == 0, "Preset laden setzt Modulation zurueck");
    }
    // GRAZE 2: Felder, Genres, Ausgang, Klaenge
    {
        std::map<String, int> all; int upside = 0; graze::Pad d; for (int g = 0; g < graze::kGenres; ++g) { const int c[4] = { g, g, g, g }; int rows[8] {}; for (int j = 0; j < 8; ++j) for (int i = 0; i < 8; ++i) { d.make (c, i, j); String t; for (int l = 0; l < graze::kLanes; ++l) for (int k = 0; k < 16; ++k) { const bool hit = d.v[l][k] > 0.6 && d.v[l][k] >= graze::limit (j, 0.5); t << (hit ? "x" : "."); rows[j] += hit; } ++all[t]; } upside += rows[7] <= rows[0]; }
        CHECK ((int) all.size() > 1000 && upside == 0, "16 Genres mit je 64 Feldern: " << (int) all.size() << " verschiedene Pattern, unten immer voller");
        p.loadPreset (preset ("STEADY BARN")); p.setParam ("out", 2); p.setParam ("note1", 60); p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true; AudioBuffer<float> buf (2, 512); bool right = true; int n = 0; float loud = 0;
        for (int i = 0; i < 400; ++i) { h.ppq = i * 512 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (buf, m); loud = jmax (loud, buf.getMagnitude (0, 512)); for (auto e : m) { const auto x = e.getMessage(); right = right && x.getChannel() == 10; if (x.isNoteOn()) { ++n; bool known = false; for (int k : graze::kLaneNotes) known = known || k == x.getNoteNumber(); right = right && known; } } }
        CHECK (right && n > 50 && loud == 0, "TR-8S: Kanal 10, Noten ab Werk, kein eigener Ton"); p.setParam ("out", 0); p.setParam ("note1", 36);
        // Wechsel nur auf dem Schlag: Kuh mitten im Schlag versetzen
        graze::Stepper st; auto s = p.currentSettings(); s.drunk = false; st.step (s, { 0.1f, 0.1f }, 0); st.step (s, { 0.9f, 0.9f }, 1); const bool waits = st.pad.i == 0; st.step (s, { 0.9f, 0.9f }, 4); CHECK (waits && st.pad.i == 7, "Neues Feld erst auf dem naechsten Schlag");
        // Jeder Klang: hoerbar, nicht uebersteuert, klingt aus
        int badSound = 0; float quiet = 9, top = 0; for (double sr : { 44100.0, 48000.0, 96000.0 }) for (int l = 0; l < 11; ++l) for (bool nine : { false, true }) { graze::Drums dr; dr.prepare (sr); dr.trigger (l, 1, nine); float pk = 0, end = 0; double sum = 0; const int len = (int) (2.2 * sr); for (int i = 0; i < len; ++i) { const float v = dr.next(); if (! std::isfinite (v)) ++badSound; pk = jmax (pk, std::abs (v)); sum += v * v; if (i > len - 1000) end = jmax (end, std::abs (v)); } if (pk < 0.08f || pk > 0.99f || end > 0.001f) { ++badSound; std::cout << "      " << graze::kLaneNames[l] << (nine ? " 909 " : " 808 ") << pk << " " << end << "\n"; } quiet = jmin (quiet, pk); top = jmax (top, pk); }
        CHECK (badSound == 0, "22 Drumsounds bei 3 Abtastraten, Spitzen " << quiet << " bis " << top);
        // Anti-Aliasing: kein Versatz, Schlag mitten im Lauf wie von Anfang an, Summe sauber
        {
            int late = 0; for (int l = 0; l < 11; ++l) for (bool nine : { false, true }) { graze::Drums dr; dr.prepare (44100); for (int i = 0; i < 777; ++i) if (dr.next() != 0) ++late; dr.trigger (l, 1, nine); dr.next(); int first = 0; while (first < 40 && std::abs (dr.next()) < 1.0e-5f) ++first; if (first > 1) ++late; }
            CHECK (late == 0, "Klaenge beginnen genau auf ihrem Sample, davor ist Stille");
            // Kuhglocke: neben den echten Obertoenen bleibt es leise
            graze::Drums bell; bell.prepare (44100); bell.trigger (10, 1, false); std::vector<double> x; for (int i = 0; i < 10192; ++i) { const float v = bell.next(); if (i >= 2000) x.push_back (v * (0.42 - 0.5 * std::cos (MathConstants<double>::twoPi * (i - 2000) / 8192) + 0.08 * std::cos (2 * MathConstants<double>::twoPi * (i - 2000) / 8192))); }
            double all = 0, dirt = 0;
            for (int i = 60; i < 3500; ++i) { const double hz = i * 44100.0 / 8192, w = MathConstants<double>::twoPi * i / 8192, c = 2 * std::cos (w); double s1 = 0, s2 = 0; for (double v : x) { const double s0 = v + c * s1 - s2; s2 = s1; s1 = s0; } const double q = s1 * s1 + s2 * s2 - c * s1 * s2; all += q; bool real = false; for (double base : { 541.0, 803.0 }) if (std::abs (hz - base * std::round (hz / base)) < 45) real = true; if (! real) dirt += q; }
            CHECK (10 * std::log10 (dirt / all) < -60, "Kuhglocke spiegelt nicht (" << 10 * std::log10 (dirt / all) << " dB)");
            // viele Schlaege durcheinander, auch neu angeschlagen und gestoppt: nie ein Sprung oder NaN
            graze::Drums dr; dr.prepare (44100); Random rr (3); int bad = 0; float top2 = 0; for (int i = 0; i < 441000; ++i) { if (rr.nextInt (300) == 0) dr.trigger (rr.nextInt (11), rr.nextFloat(), rr.nextBool()); const float v = dr.next(); if (! std::isfinite (v)) ++bad; top2 = jmax (top2, std::abs (v)); } CHECK (bad == 0 && top2 < 1.12f, "10 s wildes Trommeln bleibt sauber, Spitze " << top2);
        }
        if (argc > 1) { File (argv[1]).createDirectory(); FileOutputStream o (File (argv[1]).getChildFile ("klang.raw")); o.setPosition (0); o.truncate(); graze::Drums dr; dr.prepare (44100); for (bool nine : { false, true }) for (int l = 0; l < 11; ++l) { dr.trigger (l, 1, nine); for (int i = 0; i < 44100; ++i) o.writeFloat (dr.next()); } }
        // Projekt aus GRAZE 1.x
        ValueTree v ("GRAZE"); auto add = [&] (const char* id, float val) { ValueTree c ("PARAM"); c.setProperty ("id", id, nullptr); c.setProperty ("value", val, nullptr); v.addChild (c, -1, nullptr); }; add ("kick", 0.71f); add ("perc", 0.33f); add ("note3", 42); add ("lane2", 0); v.setProperty ("locks", String::repeatedString ("1", 80), nullptr); v.setProperty ("presetName", "ALT", nullptr);
        MemoryBlock mo; AudioProcessor::copyXmlToBinary (*v.createXml(), mo); GrazeProcessor q; q.setStateInformation (mo.getData(), (int) mo.getSize()); const auto o = q.currentSettings(); CHECK (std::abs (o.density[0] - 0.71f) < 0.01f && std::abs (o.density[5] - 0.33f) < 0.01f && o.lane[1] && q.noteName (2) == "G1" && q.getLock (0, 0) == 0, "Projekt aus GRAZE 1.x laedt sauber (" << q.noteName (2) << ")");
    }
    // 7. Speichern und Laden
    p.loadPreset (preset ("STEADY SPIRAL")); p.cycleLock (10, 5); p.setParam ("swing", 0.77f); p.setParam ("note11", 56); p.setParam ("corner2", 13); p.setParam ("kit3", 1); p.look = 3; MemoryBlock mb; p.getStateInformation (mb);
    // Aussortierte Presets: keine doppelten Namen, alte Projekte (GRAZE 2.1, Preset 53 STEADY LOFT) behalten Namen, Regler und Noten
    {
        StringArray names; for (auto& q : graze::kPresets) names.addIfNotAlreadyThere (q.name); GrazeProcessor fresh; CHECK (names.size() == graze::kNumPresets && fresh.presetName == "STEADY BARN" && String (graze::kPresets[fresh.presetIndex].name) == "STEADY BARN", graze::kNumPresets << " Presets, kein Name doppelt, Start mit STEADY BARN");
        GrazeProcessor a; const float dens[] = { 0.5f, 0.5f, 0.35f, 0.35f, 0.35f, 0.45f, 0.5f, 0.5f, 0.5f, 0.5f, 0.4f }; const int corner[] = { 8, 9, 0, 1 }; for (int i = 0; i < 11; ++i) { a.setParam (GrazeProcessor::knobIds[i], dens[i]); a.setParam ("kit" + String (i + 1), 1); } for (int i = 0; i < 4; ++i) a.setParam ("corner" + String (i + 1), (float) corner[i]);
        a.setParam ("x", 0.9375f); a.setParam ("y", 0.8125f); a.setParam ("swing", 0.3f); a.setParam ("human", 0.08f); a.setParam ("steps", 16); a.presetName = "STEADY LOFT"; a.dirty = false; a.presetIndex = 53;
        MemoryBlock m; a.getStateInformation (m); GrazeProcessor b; b.setStateInformation (m.getData(), (int) m.getSize()); int open = 0; bool same = true; for (auto* prm : a.getParameters()) if (auto* r = dynamic_cast<RangedAudioParameter*> (prm)) same = same && std::abs (r->getValue() - b.apvts.getParameter (r->getParameterID())->getValue()) < 1.0e-4f;
        CHECK (same && b.presetName == "STEADY LOFT" && ! b.dirty && b.presetIndex == 0, "Altes Projekt mit entferntem Preset: Name und alle Regler unveraendert"); Host clock; const auto n1 = run (a, clock, 44100, 512, 128, 8, open), n2 = run (b, clock, 44100, 512, 128, 8, open); CHECK (n1 == n2 && n1.size() > 20, "... und spielt dieselben Noten (" << (int) n1.size() << ")");
    }
    { GrazeProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.presetName == p.presetName && q.getLock (10, 5) == p.getLock (10, 5) && q.kit909 (2) == p.kit909 (2) && q.currentSettings().corner[1] == 13 && q.look == 3 && q.dirty && q.noteName (10) == p.noteName (10) && near (*new auto (run (p, h, 44100, 512, 0, 16, open)), *new auto (run (q, h, 44100, 512, 0, 16, open))), "Projekt speichern und laden"); }

    // 8. MIDI-Clip gleich wie live gespielt
    p.loadPreset (preset ("LAZY FOG"));
    {
        const auto live = run (p, h, 48000, 512, 0, 16, open);
        FileInputStream in (p.writeMidiClip()); MidiFile mf; const bool ok = mf.readFrom (in) && mf.getNumTracks() == 1;
        int n = 0; double worstTicks = 0;
        const auto* t = ok ? mf.getTrack (0) : nullptr; const int count = t ? t->getNumEvents() : 0;
        std::cout << "      Ereignisse im Clip: " << count << "\n";
        for (int k = 0; k < count; ++k)
        {
            const auto& msg = t->getEventPointer (k)->message;
            if (! msg.isNoteOn()) continue;
            double best = 1.0e9;
            for (auto& l : live) if (l.note == msg.getNoteNumber()) best = jmin (best, std::abs ((double) l.at / 48000.0 * h.bpm / 60.0 * 960.0 - msg.getTimeStamp()));
            worstTicks = jmax (worstTicks, best); ++n;
        }
        CHECK (ok && n == (int) live.size() && worstTicks < 2, "MIDI-Clip wie gespielt (" << n << " Noten, live " << (int) live.size() << ", Abweichung " << worstTicks << " Ticks)");
    }

    // 9. Tempo der Berechnung
    { p.loadPreset (preset ("WOODEN SOMBRERO")); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, 48000, 256, 0, 240, open); std::cout << "      2 Minuten Musik in " << roundToInt (Time::getMillisecondCounterHiRes() - t0) << " ms\n"; }

    // 10. Bilder der Oberflaeche
    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory();
        auto shot = [&] (const String& name, std::function<void (AudioProcessorEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); if (f) f (*e); MessageManager::getInstance()->runDispatchLoopUntil (120); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); PNGImageFormat png; auto o = dir.getChildFile (name); o.deleteFile(); FileOutputStream s (o); png.writeImageToStream (img, s); };
        p.sizePercent = 100; h.play = true; auto prime = [&] (double beat) { p.setPlayHead (&h); p.prepareToPlay (44100, 512); AudioBuffer<float> b (2, 512); MidiBuffer m; h.play = true; h.ppq = beat; p.processBlock (b, m); };
        p.look = 1; p.loadPreset (preset ("STEADY BARN")); p.setParam ("lane4", 0); p.setParam ("kit2", 1); prime (1); shot ("aus.png"); p.setParam ("lane4", 1); p.setParam ("x", 0.45f); p.setParam ("y", 0.55f); p.setParam ("drunk", 0); prime (1); shot ("wander_aus.png"); p.setParam ("drunk", 1); prime (22); shot ("metall.png");
        p.setParam ("euclid", 1); p.setParam ("fill", 1); prime (3); shot ("alles_an.png"); p.setParam ("fill", 0);
        p.setParam ("shift2", 2); p.setParam ("shift5", -3); shot ("shift.png", [&] (AudioProcessorEditor& e) { auto* c = e.getChildComponent (0)->getChildComponent (0); const auto src = Desktop::getInstance().getMainMouseSource(); auto ev = [&] (Point<float> a, Point<float> b) { return MouseEvent (src, a, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), b, Time(), 1, true); };
            const float row = 50 + 2.5f * 292 / 11; const Point<float> a (660 + 3.5f * 282 / 16, row), b (660 + 5.5f * 282 / 16, row); c->mouseDown (ev (a, a)); c->mouseDrag (ev (b, a)); c->mouseUp (ev (b, a)); CHECK (p.currentSettings().shift[2] == 2 && p.getLock (2, 3) == 0, "Zeile ziehen verschiebt, ohne einen Schritt festzuhalten");
            c->mouseDown (ev (a, a)); c->mouseUp (ev (a, a)); CHECK (p.currentSettings().shift[2] == 2 && p.getLock (2, 3) == 1, "Kurzer Klick haelt weiterhin fest"); p.cycleLock (2, 3); p.cycleLock (2, 3);
            const bool was = p.kit909 (2); c->mouseDown (ev ({ 596, row }, { 596, row })); CHECK (p.kit909 (2) != was, "Klick auf 808/909 wechselt den Klang des Kanals"); { const Point<float> q (596, row); auto sh = [&] { c->mouseDown (MouseEvent (src, q, ModifierKeys (ModifierKeys::leftButtonModifier | ModifierKeys::shiftModifier), 0, 0, 0, 0, 0, c, c, Time(), q, Time(), 1, false)); int n = 0; for (int l = 0; l < 11; ++l) n += p.kit909 (l); return n; }; const int n1 = sh(), n2 = sh(); CHECK (n1 + n2 == 11 && n1 * n2 == 0, "Umschalt schaltet alle Klaenge um"); } c->mouseMove (ev (a, a)); MessageManager::getInstance()->runDispatchLoopUntil (1700); });
        p.cows = 1; p.setParam ("euclid", 0); shot ("ohne_kuh.png", [&] (AudioProcessorEditor& e) { auto* c = e.getChildComponent (0)->getChildComponent (0); const auto src = Desktop::getInstance().getMainMouseSource(); const Point<float> pt (250, 349); c->mouseDown (MouseEvent (src, pt, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), pt, Time(), 1, false)); CHECK (p.cows == 0, "Schalter COW: die Kuh geht"); });
        p.setParam ("euclid", 1); shot ("ohne_kuh_euclid.png"); p.setParam ("euclid", 0); p.cows = 1;
        {   // Hinweise: jedes Bedienelement hat einen, keiner ist zu lang
            std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); int n = 0, bad = 0; std::function<void (Component*)> walk = [&] (Component* c) { for (auto* k : c->getChildren()) { if (auto* q = dynamic_cast<SettableTooltipClient*> (k)) if (k->getTitle().isNotEmpty()) { ++n; const auto t = q->getTooltip(); if (t.isEmpty() || t.length() > 125) { ++bad; std::cout << "  " << k->getTitle() << ": " << t << "\n"; } } walk (k); } }; walk (e.get());
            p.sizePercent = 90; e.reset (p.createEditor()); for (auto* k : e->getChildren()) if (auto* w = dynamic_cast<TooltipWindow*> (k)) { w->displayTip (e->localPointToGlobal (Point<int> (930, 600)), "How loud RIDE is. Middle is normal, far left is off. MIDI notes get louder and softer too."); break; }
            { const auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f); auto f = dir.getChildFile ("hinweis.png"); f.deleteFile(); FileOutputStream o (f); PNGImageFormat().writeImageToStream (img, o); } p.sizePercent = 100;
            CHECK (n > 50 && bad == 0, "Hinweise vollstaendig (" << n << ")");
        }
        p.look = 2; p.loadPreset (preset ("STEADY ORBIT")); prime (2); shot ("holz.png");
        p.look = 3; p.loadPreset (preset ("TIPSY FIESTA")); prime (3); shot ("fell.png");
        {   // MILK-SHAKE: Ansichten, Zuweisen
            p.look = 1; p.modOpen = true; p.loadPreset (preset ("STEADY SILO")); const int sh[] = { 0, 2, 5, 4, 3, 7 }, tg[] = { graze::kCowX, graze::kTipsy, 7, graze::kLevels + 2, graze::kOwnTargets + 1, graze::kSwing }; for (int i = 0; i < 6; ++i) { const String id = "mod" + String (i + 1); p.setParam (id + "Shape", (float) sh[i]); p.setParam (id + "Sync", (float) (i != 1)); p.setParam (id + "Target", (float) tg[i]); p.setParam (id + "Depth", i % 2 ? -0.4f : 0.6f); p.setParam (id + "Range", (float) (i == 2)); } p.setParam (GrazeProcessor::cellId (0, graze::kCowY), 0.4f); p.setParam (GrazeProcessor::cellId (0, 1), -0.3f); p.dirty = true;
            p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true; AudioBuffer<float> b (2, 512); std::unique_ptr<AudioProcessorEditor> live (p.createEditor()); double q = 0; for (int i = 0; i < 110; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = q; p.processBlock (b, m); q += 512 / 44100.0 * 2; } MessageManager::getInstance()->runDispatchLoopUntil (34); }
            auto save = [&] (const String& n) { auto img = live->createComponentSnapshot (live->getLocalBounds(), true, 1.0f); PNGImageFormat png; auto o = dir.getChildFile (n); o.deleteFile(); FileOutputStream s (o); png.writeImageToStream (img, s); };
            Component *panel = nullptr, *layer = nullptr; for (auto* c : live->getChildren()) { if (c->getWidth() == 424) panel = c->getChildComponent (8); if (c->getWidth() == 1120 && c->getNumChildComponents() == 0) layer = c; }
            { int legacy = 0; for (auto& q : p.modSettings().slot) legacy += q.target == graze::kChaos; CHECK (legacy == 0, "Kein Modulator zeigt auf das alte CHAOS"); }
            const auto src = Desktop::getInstance().getMainMouseSource(); auto click = [&] (Component* c, float x, float y) { const Point<float> pt (x, y); c->mouseDown (MouseEvent (src, pt, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), pt, Time(), 1, false)); };
            save ("mod_metall.png"); CHECK (live->getWidth() == 1550, "Schublade rechts, Fenster " << live->getWidth()); click (panel, 210, 15); save ("mod_grid.png"); click (panel, 20, 10); click (panel, 100, 28 + 75); save ("mod_ziele.png"); click (panel, 210, 20); click (panel, 210, 28 + 52); save ("mod_zeiten.png"); click (panel, 210, 20);
            click (panel, 55, 28 + 6 * 88 + 75); save ("mod_map.png"); click (layer, 758, 735); { const auto q7 = p.modSettings().slot[6]; CHECK (q7.target == graze::kStoned && std::abs (q7.depth) > 0.3f && ! layer->isVisible(), "MAP: Klick auf STONED weist zu"); }
            click (panel, 55, 28 + 7 * 88 + 75); click (layer, 674, 241); CHECK (p.modSettings().slot[7].target == graze::kLevels + 2, "MAP: Klick auf LEVEL von LO TOM weist zu"); click (panel, 55, 28 + 7 * 88 + 75); click (layer, 296, 390); CHECK (p.modSettings().slot[7].target == graze::kCowX, "MAP: Klick auf die Weide weist zu");
            for (int l : { 2, 3 }) { p.look = l; live.reset(); live.reset (p.createEditor()); save (l == 2 ? "mod_holz.png" : "mod_fell.png"); } live.reset(); p.modOpen = false; p.clearMods();
        }
        p.look = 1; p.loadPreset (preset ("STEADY GALLOP")); p.setParam ("tipsy", 0.5f); p.setParam ("stoned", 0.7f); p.setParam ("spaced", 0.8f); p.setParam ("sway", 0.6f); p.setParam ("leap", 1); prime (5); shot ("mood.png"); p.loadPreset (preset ("STEADY BARN"));
        p.look = 1; shot ("liste.png", [&] (AudioProcessorEditor& e) { auto* c = e.getChildComponent (0)->getChildComponent (0); const auto src = Desktop::getInstance().getMainMouseSource(); const Point<float> pt (200, 20); c->mouseDown (MouseEvent (src, pt, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), pt, Time(), 1, false)); });
    }
    {
        // LEVEL: Mitte aendert nichts, links ist aus (auch MIDI), rechts lauter, alte Projekte starten in der Mitte
        GrazeProcessor a; Host k; int o = 0; a.loadPreset (preset ("STEADY BARN")); float normal = 0, silent = 0, soft = 0; const auto n0 = run (a, k, 48000, 256, 0, 16, o, &normal);
        auto all = [&] (float v) { for (int i = 1; i <= 11; ++i) a.setParam ("level" + String (i), v); };
        all (0.25f); const auto n1 = run (a, k, 48000, 256, 0, 16, o, &soft); bool half = n0.size() == n1.size() && o == 0; for (size_t i = 0; half && i < n0.size(); ++i) half = n0[i].at == n1[i].at && std::abs (n1[i].vel - n0[i].vel * 0.5f) <= 1.0f;
        CHECK (half && soft < normal * 0.75f, "LEVEL halb: gleiche Noten, halbe Staerke, leiser");
        all (0); const auto n2 = run (a, k, 48000, 256, 0, 16, o, &silent); CHECK (n2.empty() && o == 0 && silent < 1.0e-4f, "LEVEL aus: kein Klang, keine Noten");
        all (0.5f); a.setParam ("level1", 0); const auto n3 = run (a, k, 48000, 256, 0, 16, o); CHECK (o == 0 && std::none_of (n3.begin(), n3.end(), [] (auto& q) { return q.note == 36; }) && ! n3.empty(), "LEVEL aus nur fuer Kick");
        all (0.5f); CHECK (run (a, k, 48000, 256, 0, 16, o) == n0, "LEVEL Mitte: Noten wie vorher");
        MemoryBlock m; a.getStateInformation (m); auto x = AudioProcessor::getXmlFromBinary (m.getData(), (int) m.getSize()); for (int i = x->getNumChildElements(); --i >= 0;) if (x->getChildElement (i)->getStringAttribute ("id").startsWith ("level")) x->removeChildElement (x->getChildElement (i), true); x->removeAttribute ("cows"); MemoryBlock old; AudioProcessor::copyXmlToBinary (*x, old);
        GrazeProcessor b; b.setParam ("level3", 0.1f); b.setStateInformation (old.getData(), (int) old.getSize()); bool mid = b.cows == -1; for (int i = 0; i < 11; ++i) mid = mid && approximatelyEqual (b.levelOf (i), 1.0f); CHECK (mid, "Projekt aus 2.2: LEVEL steht in der Mitte, Kuh wie zuletzt gewaehlt");
        b.setParam ("level2", 0.7f); b.cows = 0; b.getStateInformation (m); GrazeProcessor c; c.setStateInformation (m.getData(), (int) m.getSize()); CHECK (std::abs (c.levelOf (1) - 1.4f) < 0.001f && c.cows == 0, "LEVEL und COW werden gespeichert");
        c.loadPreset (3); c.randomise(); CHECK (std::abs (c.levelOf (1) - 1.4f) < 0.001f, "Presets und RANDOM lassen LEVEL stehen");
        CHECK (GrazeProcessor::levelText (0.5f) == "0 DB" && GrazeProcessor::levelText (1) == "+6.0 DB" && GrazeProcessor::levelText (0) == "OFF", "LEVEL-Anzeige");
    }
    {
        // MOOD: auf 0 aendert nichts, STONED vergisst nur, SPACED OUT fuegt nur Leises dazu, DRUNK bleibt beim Raster
        GrazeProcessor a; Host k; int o = 0, hang = 0; a.loadPreset (preset ("STEADY BARN")); a.setParam ("swing", 0); const double step = 60.0 / k.bpm / 4 * 48000; auto play = [&] (double from = 0, double beats = 64) { auto r = run (a, k, 48000, 256, from, beats, o); hang += o; return r; };
        auto mood = [&] (float d, float s, float x) { a.setParam ("tipsy", d); a.setParam ("stoned", s); a.setParam ("spaced", x); a.setParam ("sway", 0); a.setParam ("leap", 0); }; auto late = [&] (const Note& n) { return (double) n.at - std::round ((double) n.at / step) * step; };
        const auto dry = play(); double off = 0; for (auto& n : dry) off = jmax (off, std::abs (late (n))); CHECK (off <= 1.0 && ! dry.empty(), "MOOD auf 0: alles genau im Raster");
        mood (0, 1, 0); const auto st = play(); int ones = 0, early = 0; double worst = 0; for (auto& n : st) { const double d = late (n) / 48; worst = jmax (worst, d); early += d < -0.1; if (n.note == 36 && std::llabs (n.at - std::llround (std::round (n.at / (step * 16)) * step * 16)) < 1000) ++ones; }
        CHECK (st.size() < dry.size() * 0.75 && st.size() > dry.size() * 0.4 && ones == 16 && early == 0 && worst < 47, "STONED vergisst " << (int) (dry.size() - st.size()) << " von " << (int) dry.size() << ", schleppt bis " << worst << " ms, Eins immer da (" << ones << ")");
        mood (0, 0, 1); a.setParam ("spaced", 0.99f); const auto sp = play(); int quiet = 0; for (auto& n : sp) quiet += n.vel < 66; CHECK (sp.size() > dry.size() * 1.3 && quiet > 50, "SPACED OUT: " << (int) dry.size() << " Schlaege, mit Echos " << (int) sp.size());
        mood (1, 0, 0); const auto dr = play(); double lo = 0, hi = 0; for (auto& n : dr) { const double d = late (n) / 48; if (std::abs (d) < 48) { lo = jmin (lo, d); hi = jmax (hi, d); } } CHECK (dr.size() > dry.size() * 1.05 && dr.size() < dry.size() * 1.4 && lo < -30 && hi > 30, "DRUNK torkelt von " << lo << " bis " << hi << " ms, stolpert " << (int) (dr.size() - dry.size()) << " mal");
        mood (0.8f, 0.5f, 0.7f); a.setParam ("drunk", 1); a.setParam ("swing", 0.4f); const auto m1 = run (a, k, 44100, 64, 0, 64, o), m2 = run (a, k, 44100, 1500, 0, 64, o), m3 = run (a, k, 44100, 333, 0, 64, o); bool same = m1.size() == m2.size() && m1.size() == m3.size(); for (size_t i = 0; same && i < m1.size(); ++i) same = m1[i].note == m2[i].note && std::llabs (m1[i].at - m2[i].at) < 2 && m1[i].note == m3[i].note && std::llabs (m1[i].at - m3[i].at) < 2; CHECK (same && hang == 0 && o == 0, "MOOD gleich bei 64, 333 und 1500 Samples, nichts haengt (" << (int) m1.size() << " Noten)");
        // Clip = live
        { const auto live = run (a, k, 48000, 512, 0, 16, o); FileInputStream in (a.writeMidiClip()); MidiFile mf; mf.readFrom (in); int n = 0; double worstT = 0; const auto* t = mf.getTrack (0); for (int q = 0; q < t->getNumEvents(); ++q) { const auto& msg = t->getEventPointer (q)->message; if (! msg.isNoteOn()) continue; double best = 1e9; for (auto& l : live) if (l.note == msg.getNoteNumber()) best = jmin (best, std::abs (l.at / 48000.0 * k.bpm / 60 * 960 - msg.getTimeStamp())); worstT = jmax (worstT, best); ++n; } CHECK (std::abs (n - (int) live.size()) <= 4 && worstT < 3, "MOOD im MIDI-Clip wie gespielt (" << n << " / " << (int) live.size() << ", " << worstT << " Ticks)"); }
        // Loop mit gemeldeten Grenzen: jede Runde gleich viele Noten
        struct Looping : Host { Optional<PositionInfo> getPosition() const override { auto p = *Host::getPosition(); p.setIsLooping (true); p.setLoopPoints (LoopPoints { 8, 12 }); return p; } } lp; a.setParam ("drunk", 0); mood (1, 0, 0); a.setPlayHead (&lp); a.prepareToPlay (48000, 240); AudioBuffer<float> b (2, 240); int count[6] {}; double q = 8; int round = 0; for (int i = 0; i < 6 * 400; ++i) { lp.ppq = q; MidiBuffer m; a.processBlock (b, m); for (auto e : m) count[round] += e.getMessage().isNoteOn(); q += 240 / 48000.0 * 2; if (q >= 12 - 1e-9) { q -= 4; ++round; if (round > 5) break; } }
        bool even = true; for (int i = 2; i < 5; ++i) even = even && std::abs (count[i] - count[1]) <= 1; CHECK (even && count[1] > 10, "DRUNK im Loop: jede Runde gleich (" << count[1] << ", " << count[2] << ", " << count[3] << ", " << count[4] << ")");
        // Projekt aus 2.3
        for (auto* from : { "2.3", "3.0" })
        {
            const File gold = File (TEST_DIR).getChildFile (String ("alt_") + from + ".txt"); StringArray g; g.addLines (gold.loadFileAsString()); int good = 0, cases = 0;
            for (int i = 0; i + 1 < g.size(); i += 2) { if (g[i].isEmpty()) break; MemoryBlock m; m.fromBase64Encoding (g[i]); GrazeProcessor old; old.setStateInformation (m.getData(), (int) m.getSize()); MemoryBlock again; old.getStateInformation (again); GrazeProcessor twice; twice.setStateInformation (again.getData(), (int) again.getSize());
                for (auto* q : { &old, &twice }) { Host c; String got; for (auto& n : run (*q, c, 44100, 512, 0, 32, o)) got << n.at << "," << n.note << "," << n.vel << ";"; ++cases; good += got == g[i + 1]; if (got != g[i + 1]) std::cout << "  Fall " << i / 2 + 1 << (q == &twice ? " neu gespeichert" : "") << " weicht ab\n"; } }
            CHECK (cases == 14 && good == cases, "Projekte aus " << from << " spielen Note fuer Note wie vorher, auch neu gespeichert (" << good << " von " << cases << ")");
        }
        std::vector<float> peaks; for (int i = 0; i < graze::kNumPresets; i += 7) { a.loadPreset (i); float pk = 0; run (a, k, 44100, 512, 0, 8, o, &pk); peaks.push_back (pk); } std::sort (peaks.begin(), peaks.end()); std::cout << "      Spitzen der Presets: " << peaks.front() << " .. " << peaks[peaks.size() / 2] << " .. " << peaks.back() << "\n";
    }
    walkAndGroove();
    neu3 (argc > 1 ? File::getCurrentWorkingDirectory().getChildFile (String (argv[1])) : File());
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
