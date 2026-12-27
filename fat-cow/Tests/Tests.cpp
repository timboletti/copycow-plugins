#include "CowTests.h"

// Anteil der Energie, die nicht auf Vielfachen von f liegt (Aliasing), in dB
static double aliasing (const Sound& a, double sr, double f)
{
    const int order = 15, n = 1 << order; dsp::FFT fft (order); std::vector<float> d ((size_t) n * 2); for (int i = 0; i < n; ++i) d[(size_t) i] = a.getSample (0, 9000 + i) * (float) std::pow (std::sin (MathConstants<double>::pi * i / n), 4.0);
    fft.performFrequencyOnlyForwardTransform (d.data()); double good = 0, bad = 0; for (int k = 20; k < n / 2; ++k) { const double hz = k * sr / n, off = std::abs (hz / f - std::round (hz / f)) * f; (off < 9 ? good : bad) += (double) d[(size_t) k] * d[(size_t) k]; } return 10 * std::log10 (bad / good);
}

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; FatProcessor p; Host h; const double sr = 48000; const auto in = reese (sr, 2); auto P = [&] (const char* id, float v) { p.setParam (id, v); };

    // Phasentreue: ohne Verzerrung muss alles wieder zum Original werden
    p.loadPreset (60); P ("sub", 0); P ("multi", 0); P ("bias", 0.5f); P ("fat", 0); P ("mix", 1); P ("tilt", 0.8f); P ("tone", 0.5f);
    { const auto y = run (p, h, in, sr, 512); CHECK (toDb (diff (in, y, p.getLatencySamples(), 9600)) < -45, "FAT 0 ist das Original (" << toDb (diff (in, y, p.getLatencySamples(), 9600)) << " dB)"); P ("mix", 0); const auto z = run (p, h, in, sr, 512); CHECK (toDb (diff (in, z, p.getLatencySamples(), 9600)) < -45, "MIX 0 ist das Original (" << toDb (diff (in, z, p.getLatencySamples(), 9600)) << " dB)"); }
    P ("sub", 0.35f); P ("mix", 1);
    for (int multi : { 0, 1 }) { P ("multi", (float) multi); P ("fatLow", 0); P ("fatHigh", 0); double worst = 0; for (double f : { 40.0, 80.0, 96.0, 160.0, 400.0, 1800.0, 5000.0 }) { const auto x = sine (sr, 1, f, 0.3f); const double d = toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)); worst = jmax (worst, std::abs (d)); } CHECK (worst < 0.4, "SUB KEEP" << (multi ? " und 3 BANDS" : "") << ": Summe bleibt gerade (groesste Abweichung " << worst << " dB)"); }

    // Sub bleibt sauber und laut
    { P ("multi", 0); P ("type", 0); P ("cow", 2); P ("fat", 1); P ("sub", 0.6f); const auto x = sine (sr, 1, 50, 0.4f); const double d = toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)); CHECK (std::abs (d) < 2.5, "50 Hz unter SUB KEEP bleiben bei voller Verzerrung (" << d << " dB)"); }

    // Aliasing bei hohem Ton
    double worst = -200; String who; for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { p.loadPreset (60); P ("sub", 0); P ("multi", 0); P ("bias", 0.5f); P ("tilt", 0.5f); P ("tone", 0.5f); P ("mix", 1); P ("type", (float) t); P ("cow", (float) c); P ("fat", 0.7f); const double a = aliasing (run (p, h, sine (sr, 1, 1244.5, 0.5f), sr, 512), sr, 1244.5); std::cout << "      " << fat::kTypeNames[t] << " " << fat::kCowNames[c] << ": " << String (a, 1) << " dB\n"; if (a > worst) { worst = a; who = String (fat::kTypeNames[t]) + " " + fat::kCowNames[c]; } }
    CHECK (worst < -28, "Aliasing hoechstens " << worst << " dB (" << who << ")");

    // Jeder Regler wirkt, Umschalten knackt nicht
    { p.loadPreset (60); const auto base = run (p, h, in, sr, 512); int dead = 0; for (auto* id : { "fat", "tilt", "bias", "tone", "sub", "mix", "out" }) { p.loadPreset (60); P (id, p.value (id) > 0.5f ? 0.15f : 0.85f); if (diff (base, run (p, h, in, sr, 512), 0, 0) < 0.01f) { ++dead; std::cout << id << " tot\n"; } } CHECK (dead == 0, "Alle sieben Regler wirken"); }
    { p.loadPreset (60); P ("cow", 0); P ("fat", 0.5f); const auto x = sine (sr, 3, 110, 0.4f); double still = 0; for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { P ("type", (float) t); P ("cow", (float) c); still = jmax (still, jump (run (p, h, x, sr, 128), 4800)); }
      const double moved = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 40 == 0) { P ("type", (float) (k / 40 % 5)); P ("cow", (float) (k / 200 % 3)); } if (k % 170 == 0) P ("multi", (float) (k / 170 % 2)); if (k % 230 == 0) P ("on", (float) (k / 230 % 3 != 1)); }), 4800); CHECK (moved < still * 1.6 + 0.02, "Umschalten im Betrieb ohne Knacken (" << moved << " gegen " << still << " im Stand)"); P ("on", 1); }
    { p.loadPreset (60 + 9 * 6); double lo = 99, hi = -99; const double ref = ear (in, sr, 24000); for (float f : { 0.05f, 0.3f, 0.6f, 1.0f }) { P ("fat", f); const double d = ear (run (p, h, in, sr, 512), sr, 24000) - ref; lo = jmin (lo, d); hi = jmax (hi, d); } CHECK (hi - lo < 4, "AUTO GAIN: FAT von 5 bis 100 aendert die Lautheit um " << hi - lo << " dB"); }

    common (p, h);

    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; p.prepareToPlay (44100, 1470); h.ppq = 0;
        for (int pr : { 60 + 6, 120 + 6, 140, 300 }) { p.loadPreset (pr); wav (dir.getChildFile (p.presetName + ".wav"), run (p, h, reese (44100, 4), 44100, 512), 44100); } wav (dir.getChildFile ("original.wav"), reese (44100, 4), 44100);
        auto shot = [&] (const String& n, double seconds, std::function<void (FatEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); if (f) f (fe); if (seconds > 0) play (p, h, seconds); else MessageManager::getInstance()->runDispatchLoopUntil (900); save (dir.getChildFile (n), snap (*e)); };
        p.look = 1; p.loadPreset (66); shot ("metall.png", 1); shot ("still.png", 0); p.look = 2; p.loadPreset (120 + 6 * 9 + 5); shot ("holz.png", 1); p.look = 3; p.loadPreset (62); p.band = 2; shot ("fell.png", 1); p.look = 1; p.loadPreset (125); shot ("liste.png", 0.2, [] (FatEditor& e) { click (e.screen.get(), { 80, 20 }, { 80, 20 }); });
        for (int k = 0; k < 3; ++k) { p.loadPreset (66); p.setParam ("cow", (float) k); for (float f : { 0.25f, 0.6f, 1.0f }) { p.setParam ("fat", f); shot (String (fat::kCowNames[k]) + String (roundToInt (f * 100)) + ".png", 0.7); } } p.loadPreset (125);
        p.modOpen = true; p.loadPreset (120); for (int i = 0; i < 5; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.4f : 0.5f); p.setParam (p.cellId (0, 3), 0.3f); shot ("mod.png", 1.5); shot ("mod_grid.png", 0.5, [] (FatEditor& e) { auto* c = dynamic_cast<Component*> (e.getChildComponent (1)); for (int i = 0; i < e.getNumChildComponents(); ++i) if (e.getChildComponent (i)->getHeight() == 376) c = e.getChildComponent (i); click (c->getChildComponent (0), { 30, 150 }, { 30, 150 }); });
        shot ("map.png", 0.3, [&] (FatEditor& e) { e.setMapping (6); }); { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); fe.setMapping (6); fe.assign (1, false); const auto q = p.modSettings().slot[6]; CHECK (q.target == 1 && q.depth > 0.3f && fe.mapping < 0, "MAP weist TILT zu"); } p.modOpen = false;
        { p.loadPreset (62); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); click (fe.screen.get(), { 100, 100 }, { 100, 100 }); CHECK (p.band == 0, "Band LOW im Display waehlen"); click (fe.screen.get(), { 480, 195 }, { 480, 195 }); CHECK (p.value ("typeLow") == 4 && p.value ("type") != 4, "Verzerrer gilt nur fuers gewaehlte Band"); const float f0 = p.value ("splitLow"); click (fe.screen.get(), { 196, 105 }, { 260, 105 }, true); CHECK (p.value ("splitLow") > f0 + 20, "Trennfrequenz ziehen"); }
    }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
