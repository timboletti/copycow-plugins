#include <iostream>
#include <map>
#include "Editor.h"
#include "Processor.h"
using namespace juce;

static int failures = 0;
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

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; GrazeProcessor p; Host h; int open = 0;

    // Bilder fuer docs/screenshots: GrazeTests --bilder <Ordner>
    if (argc > 2 && String (argv[1]) == "--bilder")
    {
        const File dir = File::getCurrentWorkingDirectory().getChildFile (String (argv[2])); dir.createDirectory(); p.sizePercent = 100; h.bpm = 120;
        auto picture = [&] (const String& name, int look, bool drawer)
        {
            p.loadPreset (graze::kBankStart[4] + 5); p.setParam ("drunk", 1); p.setParam ("range", 0.35f); p.setParam ("x", 0.42f); p.setParam ("y", 0.6f); p.look = look; p.modOpen = drawer;
            if (drawer) for (int i = 0; i < 5; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.35f : 0.5f);
            if (drawer) p.setParam (GrazeProcessor::cellId (0, 8), 0.3f);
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
                p.loadPreset (graze::kBankStart[3] + 5); p.look = 1; p.modOpen = false; p.setParam ("x", q.x); p.setParam ("y", q.y); p.setParam ("drunk", q.wander); p.setParam ("euclid", q.euclid); p.setParam ("roam", 0.6f); p.setParam ("speed", 0.7f); p.dirty = false; p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true;
                AudioBuffer<float> b (2, 512); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); double pq = 0; for (int i = 0; i < 70 + n * 9; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = pq; p.processBlock (b, m); pq += 512 / 44100.0 * 2; } e->createComponentSnapshot (e->getLocalBounds(), true, 0.2f); MessageManager::getInstance()->runDispatchLoopUntil (34); } ++n;
                const auto img = e->createComponentSnapshot ({ 40, 130, 340, 250 }, true, 2.0f); const auto f = dir.getChildFile (String ("kuh_") + q.name + ".png"); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (img, out);
            }
            return 0;
        }
        picture ("metall.png", 1, false); picture ("holz.png", 2, false); picture ("fell.png", 3, false); picture ("milkshake.png", 1, true); return 0;
    }

    // 1. Alle 420 Presets spielen dasselbe wie im Mockup
    StringArray want; want.addLines (File (TEST_DIR).getChildFile ("expected.txt").loadFileAsString()); int wrong = 0;
    for (int i = 0; i < graze::kNumPresets; ++i)
    {
        p.loadPreset (i); auto s = p.currentSettings(); s.chaos = 0; const graze::Pos c { s.x, s.y }; String got;
        for (int l = 0; l < 5; ++l) { if (l) got << " "; for (int t = 0; t < graze::laneLength (s, c, l); ++t) got << (graze::cellAt (s, c, l, t, 0).hit ? "x" : "."); }
        if (got != want[i]) { if (++wrong < 6) std::cout << graze::kPresets[i].name << "\n  ist  " << got << "\n  soll " << want[i] << "\n"; }
    }
    CHECK (wrong <= 1, "420 Presets wie im Mockup, ein Grenzfall erlaubt (Abweichungen: " << wrong << ")");

    // 2. Timing: gerade Kick exakt auf den Vierteln
    p.loadPreset (graze::kBankStart[3] + 5); p.setParam ("human", 0); p.setParam ("swing", 0); h.bpm = 125; float peak = 0;
    auto a = run (p, h, 48000, 512, 0, 16, open, &peak); int64 worst = 0; int kicks = 0;
    for (auto& n : a) if (n.note == 36) { const double grid = 60.0 / 125 * 48000; worst = jmax (worst, (int64) std::llabs (n.at - std::llround (std::round ((double) n.at / grid) * grid))); ++kicks; }
    CHECK (kicks == 16 && worst <= 1, "Kick 4/4 samplegenau (" << kicks << " Kicks, groesste Abweichung " << worst << ")");
    CHECK (open == 0, "Keine haengenden Noten"); CHECK (peak > 0.05f && peak <= 1.0f, "Eingebauter Sound hoerbar, Spitze " << peak);

    // 3. Puffergroesse egal, auch mit Chaos, Swing, Torkeln
    p.loadPreset (graze::kBankStart[4] + 8 * 5); p.setParam ("chaos", 0.3f); p.setParam ("human", 0.5f);
    auto b1 = run (p, h, 44100, 64, 3.3, 64, open), b2 = run (p, h, 44100, 1024, 3.3, 64, open), b3 = run (p, h, 44100, 777, 3.3, 64, open);
    auto near = [] (const auto& x, const auto& y) { if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (x[i].note != y[i].note || std::llabs (x[i].at - y[i].at) > 1 || x[i].vel != y[i].vel) return false; return true; };
    CHECK (near (b1, b2) && near (b1, b3) && ! b1.empty(), "Gleich bei 64, 777 und 1024 Samples (" << (int) b1.size() << " Noten)");

    // 4. Alle Presets: keine haengenden Noten, irgendwas spielt, auch Euklid ueber lange Strecke
    int stuck = 0, silent = 0; for (int i = 0; i < graze::kNumPresets; ++i) { p.loadPreset (i); auto n = run (p, h, 44100, 512, 128, 8, open); stuck += open; silent += n.empty(); }
    CHECK (stuck == 0 && silent == 0, "420 Presets gespielt, haengend " << stuck << ", stumm " << silent);

    // 5. Loop-Sprung und negativer Vorlauf
    { p.loadPreset (graze::kBankStart[3] + 5); p.setPlayHead (&h); p.prepareToPlay (44100, 256); h.play = true; h.bpm = 120; AudioBuffer<float> buf (2, 256); std::map<int, int> held; int ons = 0; double q = -2;
      for (int i = 0; i < 4000; ++i) { h.ppq = q; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) { auto x = e.getMessage(); if (x.isNoteOn()) { ++held[x.getNoteNumber()]; ++ons; } else if (x.isNoteOff()) --held[x.getNoteNumber()]; } q += 256 / 44100.0 * 2; if (q >= 4) q -= 4; }
      h.play = false; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) if (e.getMessage().isNoteOff()) --held[e.getMessage().getNoteNumber()];
      int o = 0; for (auto& [k, v] : held) o += std::abs (v); CHECK (o == 0 && ons > 100, "Loop und Vorlauf sauber (" << ons << " Noten, offen " << o << ")"); }

    // 6. ON aus = still; SOUND aus = kein Audio, aber MIDI
    p.setParam ("on", 0); CHECK (run (p, h, 44100, 512, 0, 8, open).empty(), "ON aus: keine Noten"); p.setParam ("on", 1);
    p.setParam ("sound", 0); peak = 0; CHECK (! run (p, h, 44100, 512, 0, 8, open, &peak).empty() && peak == 0, "SOUND aus: nur MIDI"); p.setParam ("sound", 1);

 {
        p.loadPreset (graze::kBankStart[4] + 45); const auto all = run (p, h, 44100, 512, 0, 16, open); p.setParam ("lane1", 0); const auto some = run (p, h, 44100, 512, 0, 16, open);
        int kicks1 = 0, rest0 = 0, rest1 = 0, k0 = 0; for (auto& n : all) (n.note == 36 ? k0 : rest0)++; for (auto& n : some) (n.note == 36 ? kicks1 : rest1)++;
        CHECK (k0 > 0 && kicks1 == 0 && rest0 == rest1 && open == 0, "KICK aus: nur die Kick fehlt"); p.loadPreset (3); CHECK (! p.currentSettings().lane[0], "Presetwechsel laesst Spur stumm"); p.setParam ("lane1", 1);
        // Umschalten mitten im Spiel
        p.setPlayHead (&h); p.prepareToPlay (44100, 256); h.play = true; AudioBuffer<float> buf (2, 256); int held = 0; for (int i = 0; i < 3000; ++i) { h.ppq = i * 256 / 44100.0 * h.bpm / 60; if (i % 7 == 0) p.setParam ("lane" + String (1 + i % 5), (float) (i / 7 % 2)); MidiBuffer m; p.processBlock (buf, m); for (auto e : m) held += e.getMessage().isNoteOn() ? 1 : e.getMessage().isNoteOff() ? -1 : 0; }
        h.play = false; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) held -= e.getMessage().isNoteOff() ? 1 : 0; CHECK (held == 0, "Spuren live umschalten: nichts haengt"); for (int i = 1; i < 6; ++i) p.setParam ("lane" + String (i), 1);
    }
    // WANDER
    {
        p.loadPreset (graze::kBankStart[3] + 5); p.setParam ("human", 0); p.setParam ("drunk", 1); p.setParam ("range", 0.8f); p.setParam ("speed", 0.8f);
        const auto still = [&] { p.setParam ("range", 0); auto r = run (p, h, 44100, 512, 0, 32, open); p.setParam ("range", 0.8f); return r; }(); p.setParam ("drunk", 0); const auto off = run (p, h, 44100, 512, 0, 32, open); p.setParam ("drunk", 1);
        CHECK (near (still, off), "RANGE 0 klingt wie WANDER aus");
        for (int l : { 1, 3, 5 }) { p.setParam ("loop", (float) l); const double beats = graze::kLoopBars[l] * 4.0; auto two = run (p, h, 48000, 480, 0, beats * 2, open); const auto half = (int64) std::llround (beats * 60 / h.bpm * 48000); std::vector<Note> a1, a2; for (auto n : two) { if (n.at < half) a1.push_back (n); else { n.at -= half; a2.push_back (n); } }
          CHECK (near (a1, a2) && ! a1.empty(), "LOOP " << graze::kLoopBars[l] << ": Beat wiederholt sich genau"); }
        p.setParam ("loop", 0); int differ = 0; const auto base = run (p, h, 44100, 512, 0, 64, open); for (auto* k : { "range", "speed", "roam" }) { const float old = p.apvts.getRawParameterValue (k)->load(); p.setParam (k, 0.15f); differ += ! near (base, run (p, h, 44100, 512, 0, 64, open)); p.setParam (k, old); } CHECK (differ == 3, "RANGE, SPEED und DRUNK wirken alle");
    }
    // SHIFT
    {
        auto row = [&] (int l) { const auto s = p.currentSettings(); const graze::Pos c { s.x, s.y }; String r; for (int t = 0; t < graze::laneLength (s, c, l); ++t) r << (graze::cellAt (s, c, l, t, 0).hit ? "x" : "."); return r; };
        int wrongShift = 0; for (int i : { graze::kBankStart[3] + 5, graze::kBankStart[2] + 10, graze::kBankStart[3] + 37, graze::kBankStart[7] + 5, graze::kBankStart[7] + 24 })
            for (int l = 0; l < 5; ++l) for (int k : { -8, -3, 1, 2, 7 })
            {
                p.loadPreset (i); p.setParam ("chaos", 0); for (int t = 0; t < 16; ++t) while (p.getLock (l, t)) p.cycleLock (l, t);
                const auto before = row (l); p.setParam ("shift" + String (l + 1), (float) k); const auto after = row (l); const int n = before.length(); String wanted; for (int t = 0; t < n; ++t) wanted << String::charToString (before[graze::wrap (t - k, n)]); wrongShift += wanted != after;
            }
        CHECK (wrongShift == 0, "SHIFT dreht jede Spur richtig, normal und EUCLID (" << wrongShift << " Fehler)");
        p.loadPreset (graze::kBankStart[3] + 5); p.setParam ("human", 0); p.setParam ("swing", 0); p.setParam ("shift1", 1); const auto moved = run (p, h, 48000, 512, 0, 8, open); double q0 = -1; for (auto& n : moved) if (n.note == 36) { q0 = (double) n.at / 48000 * h.bpm / 60; break; }
        CHECK (std::abs (q0 - 0.25) < 0.001 && open == 0, "KICK SHIFT +1 kommt genau ein 16tel spaeter"); p.cycleLock (0, 0); CHECK (row (0)[0] == 'x', "Feste Schritte bleiben stehen");
        p.loadPreset (3); CHECK (p.currentSettings().shift[0] == 0, "Neues Preset: SHIFT wieder 0");
    }
    // MILKSHAKE
    {
        auto P = [&] (const char* id, float v) { p.setParam (id, v); };
        p.loadPreset (graze::kBankStart[3] + 5); P ("human", 0); P ("swing", 0); const auto dry = run (p, h, 44100, 512, 0, 32, open);
        P ("mod1Shape", milkshake::Square); P ("mod1Rate", 3.0f / 15); P ("mod1Target", 0); P ("mod1Depth", -1);   // Kick: 2 Schlaege weniger, 2 normal/mehr
        const auto wet = run (p, h, 44100, 512, 0, 32, open); auto kicksIn = [&] (auto& v, double a, double b) { int n = 0; for (auto& x : v) { const double q = (double) x.at / 44100 * h.bpm / 60; if (x.note == 36 && q >= a - 0.001 && q < b - 0.001) ++n; } return n; };
        CHECK (kicksIn (dry, 0, 2) == 2 && kicksIn (wet, 0, 2) == 2 && kicksIn (wet, 2, 4) > 2 && kicksIn (wet, 4, 6) == 2 && kicksIn (wet, 6, 8) > 2, "SQUARE auf KICK schaltet genau im Takt (" << kicksIn (wet, 0, 2) << "/" << kicksIn (wet, 2, 4) << ")");
        p.clearMods(); CHECK (near (dry, run (p, h, 44100, 512, 0, 32, open)), "CLEAR: wieder wie ohne MILKSHAKE");
        int changed = 0, bad = 0; for (int sh = 0; sh < milkshake::kNumShapes; ++sh) for (int t = 0; t < graze::kOwnTargets; ++t) { p.clearMods(); P ("mod1Shape", (float) sh); P ("mod1Rate", 6.0f / 15); P ("mod1Target", (float) t); P ("mod1Depth", 0.9f); auto r = run (p, h, 44100, 512, 0, 64, open); bad += open; changed += ! near (dry, r); }
        CHECK (bad == 0 && changed >= 80, "10 Formen auf 9 Zielen: " << changed << " von 90 veraendern das Pattern, haengend " << bad);
        p.clearMods(); P ("mod1Shape", 0); P ("mod1Target", 7); P ("mod1Depth", 0.8f); P ("mod2Shape", 6); P ("mod2Target", 8); P ("mod2Depth", 0.7f); P ("mod3Shape", 9); P ("mod3Target", 2); P ("mod3Depth", 0.6f); p.setParam (GrazeProcessor::cellId (0, 9), 0.5f); P ("drunk", 1);
        CHECK (near (run (p, h, 44100, 64, 0, 64, open), run (p, h, 44100, 777, 0, 64, open)), "Mit Modulation gleich bei jeder Puffergroesse");
        MemoryBlock mm; p.getStateInformation (mm); GrazeProcessor q; q.setStateInformation (mm.getData(), (int) mm.getSize()); CHECK (near (run (p, h, 44100, 512, 0, 64, open), run (q, h, 44100, 512, 0, 64, open)), "Modulation speichern und laden");
        int stuckRnd = 0; for (int i = 0; i < 100; ++i) { p.randomise(); p.randomiseMods(); run (p, h, 44100, 512, 0, 16, open); stuckRnd += open; } CHECK (stuckRnd == 0, "100 mal RANDOM ueberall: nichts haengt");
        p.loadPreset (graze::kBankStart[3] + 5); { const auto plain = run (p, h, 44100, 512, 0, 32, open); P ("mod4Shape", 4); P ("mod4Target", 2); P ("mod4Depth", -1); const auto shaken = run (p, h, 44100, 512, 0, 32, open); P ("mod4On", 0); const auto offAgain = run (p, h, 44100, 512, 0, 32, open); CHECK (! near (plain, shaken) && near (plain, offAgain), "ON schaltet einen Modulator aus, Einstellung bleibt"); }
        p.loadPreset (0); CHECK (p.modSettings().slot[0].depth == 0, "Preset laden setzt Modulation zurueck");
    }
    // 7. Speichern und Laden
    p.loadPreset (graze::kBankStart[7] + 22); p.cycleLock (3, 5); p.setParam ("swing", 0.77f); p.setParam ("note5", 56); p.look = 3; MemoryBlock mb; p.getStateInformation (mb);
    { GrazeProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.presetName == p.presetName && q.getLock (3, 5) == p.getLock (3, 5) && q.look == 3 && q.dirty && q.noteName (4) == p.noteName (4) && near (*new auto (run (p, h, 44100, 512, 0, 16, open)), *new auto (run (q, h, 44100, 512, 0, 16, open))), "Projekt speichern und laden"); }

    // 8. MIDI-Clip gleich wie live gespielt
    p.loadPreset (graze::kBankStart[2] + 30);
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
    { p.loadPreset (graze::kBankStart[4] + 45); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, 48000, 256, 0, 240, open); std::cout << "      2 Minuten Musik in " << roundToInt (Time::getMillisecondCounterHiRes() - t0) << " ms\n"; }

    // 10. Bilder der Oberflaeche
    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory();
        auto shot = [&] (const String& name, std::function<void (AudioProcessorEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); if (f) f (*e); MessageManager::getInstance()->runDispatchLoopUntil (120); auto img = e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f); PNGImageFormat png; auto o = dir.getChildFile (name); o.deleteFile(); FileOutputStream s (o); png.writeImageToStream (img, s); };
        p.sizePercent = 100; h.play = true; auto prime = [&] (double beat) { p.setPlayHead (&h); p.prepareToPlay (44100, 512); AudioBuffer<float> b (2, 512); MidiBuffer m; h.play = true; h.ppq = beat; p.processBlock (b, m); };
        p.look = 1; p.loadPreset (graze::kBankStart[3] + 5); p.setParam ("lane4", 0); prime (1); shot ("aus.png"); p.setParam ("lane4", 1); p.setParam ("x", 0.45f); p.setParam ("y", 0.55f); p.setParam ("drunk", 0); prime (1); shot ("wander_aus.png"); p.setParam ("drunk", 1); prime (22); shot ("metall.png");
        p.setParam ("euclid", 1); p.setParam ("fill", 1); prime (3); shot ("alles_an.png"); p.setParam ("fill", 0);
        p.setParam ("shift2", 2); p.setParam ("shift5", -3); shot ("shift.png", [&] (AudioProcessorEditor& e) { auto* c = e.getChildComponent (0)->getChildComponent (0); const auto src = Desktop::getInstance().getMainMouseSource(); auto ev = [&] (Point<float> a, Point<float> b) { return MouseEvent (src, a, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), b, Time(), 1, true); };
            const Point<float> a (420, 140), b (420 + 2 * 32.25f, 140); c->mouseDown (ev (a, a)); c->mouseDrag (ev (b, a)); c->mouseUp (ev (b, a)); CHECK (p.currentSettings().shift[2] == 2 && p.getLock (2, 2) == 0, "Zeile ziehen verschiebt, ohne einen Schritt festzuhalten");
            c->mouseDown (ev (a, a)); c->mouseUp (ev (a, a)); CHECK (p.currentSettings().shift[2] == 2 && p.getLock (2, 2) == 1, "Kurzer Klick haelt weiterhin fest"); p.cycleLock (2, 2); p.cycleLock (2, 2);
            c->mouseDown (ev ({ 288, 77 }, { 288, 77 })); c->mouseUp (ev ({ 288, 77 }, { 288, 77 })); c->mouseMove (ev (a, a)); MessageManager::getInstance()->runDispatchLoopUntil (1700); });
        p.look = 2; p.loadPreset (graze::kBankStart[7] + 21); prime (2); shot ("holz.png");
        p.look = 3; p.loadPreset (graze::kBankStart[4] + 41); prime (3); shot ("fell.png");
        { p.look = 1; p.modOpen = true; p.loadPreset (graze::kBankStart[3] + 6); for (int i = 0; i < 6; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.4f : 0.5f); p.setParam (GrazeProcessor::cellId (0, 8), 0.3f); p.setParam (GrazeProcessor::cellId (2, 5), -0.2f); p.dirty = true;
          p.setPlayHead (&h); p.prepareToPlay (44100, 512); h.play = true; AudioBuffer<float> b (2, 512); std::unique_ptr<AudioProcessorEditor> live (p.createEditor()); double q = 0; for (int i = 0; i < 90; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = q; p.processBlock (b, m); q += 512 / 44100.0 * 2; } MessageManager::getInstance()->runDispatchLoopUntil (34); }
          auto save = [&] (const String& n) { auto img = live->createComponentSnapshot (live->getLocalBounds(), true, 1.0f); PNGImageFormat png; auto o = dir.getChildFile (n); o.deleteFile(); FileOutputStream s (o); png.writeImageToStream (img, s); };
          save ("mod_metall.png"); auto* panel = live->getChildComponent (live->getNumChildComponents() - 1)->getChildComponent (0); for (int i = 0; i < live->getNumChildComponents(); ++i) if (live->getChildComponent (i)->getHeight() == 376) panel = live->getChildComponent (i)->getChildComponent (0);
          const auto src = Desktop::getInstance().getMainMouseSource(); const Point<float> pt (30, 150); panel->mouseDown (MouseEvent (src, pt, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, panel, panel, Time(), pt, Time(), 1, false)); save ("mod_grid.png"); { const Point<float> back (20, 10); panel->mouseDown (MouseEvent (src, back, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, panel, panel, Time(), back, Time(), 1, false)); const Point<float> map (64 + 6 * 102 + 55, 145); panel->mouseDown (MouseEvent (src, map, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, panel, panel, Time(), map, Time(), 1, false)); save ("mod_map.png");
              Component* layer = nullptr; for (int i = 0; i < live->getNumChildComponents(); ++i) if (live->getChildComponent (i)->isVisible() && live->getChildComponent (i)->getHeight() == 774 && live->getChildComponent (i)->getNumChildComponents() == 0) layer = live->getChildComponent (i);
              const Point<float> snare (222, 482); layer->mouseDown (MouseEvent (src, snare, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, layer, layer, Time(), snare, Time(), 1, false)); const auto q7 = p.modSettings().slot[6]; CHECK (q7.target == 1 && std::abs (q7.depth) > 0.3f && ! layer->isVisible(), "MAP: Klick auf SNARE weist zu"); } live.reset(); p.look = 3; live.reset (p.createEditor()); save ("mod_fell.png"); live.reset(); p.look = 2; live.reset (p.createEditor()); save ("mod_holz.png"); live.reset(); p.modOpen = false; }
        p.look = 1; shot ("liste.png", [&] (AudioProcessorEditor& e) { auto* c = e.getChildComponent (0)->getChildComponent (0); const auto src = Desktop::getInstance().getMainMouseSource(); const Point<float> pt (110, 20); c->mouseDown (MouseEvent (src, pt, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), pt, Time(), 1, false)); });
    }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
