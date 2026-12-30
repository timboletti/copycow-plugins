#include <set>
#include <complex>
#include "StandardTests.h"

// Anteil der Energie, die nicht auf Vielfachen von f liegt (Aliasing), in dB
static double aliasing (const Sound& a, double sr, double f)
{
    const int order = 15, n = 1 << order; dsp::FFT fft (order); std::vector<float> d ((size_t) n * 2); for (int i = 0; i < n; ++i) d[(size_t) i] = a.getSample (0, 9000 + i) * (float) std::pow (std::sin (MathConstants<double>::pi * i / n), 4.0);
    fft.performFrequencyOnlyForwardTransform (d.data()); double good = 0, bad = 0; for (int k = 20; k < n / 2; ++k) { const double hz = k * sr / n, off = std::abs (hz / f - std::round (hz / f)) * f; (off < 9 ? good : bad) += (double) d[(size_t) k] * d[(size_t) k]; } return 10 * std::log10 (bad / good);
}

// Grundton von a: Staerke und Phase (Grad) gegen einen Sinus, der schon um latency verschoben ist
static std::complex<double> tone (const Sound& a, double sr, double f, int from, int latency) { std::complex<double> s = 0; double w = 0; const int n = a.getNumSamples() - from; for (int i = 0; i < n; ++i) { const double h = 1 - std::cos (MathConstants<double>::twoPi * (i + 0.5) / n); s += h * a.getSample (0, from + i) * std::polar (1.0, -MathConstants<double>::twoPi * f * (from + i - latency) / sr); w += h; } return s * 2.0 / w * std::complex<double> (0, 1); }

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; FatProcessor p; Host h; const double sr = 48000; const auto in = reese (sr, 2); auto P = [&] (const char* id, float v) { p.setParam (id, v); };

    // Phasentreue: ohne Verzerrung muss alles wieder zum Original werden
    p.loadPreset (11); P ("sub", 0); P ("multi", 0); P ("bias", 0.5f); P ("fat", 0); P ("mix", 1); P ("tilt", 0.8f); P ("tone", 0.5f);
    { const auto y = run (p, h, in, sr, 512); CHECK (toDb (diff (in, y, p.getLatencySamples(), 9600)) < -45, "FAT 0 ist das Original (" << toDb (diff (in, y, p.getLatencySamples(), 9600)) << " dB)"); P ("mix", 0); const auto z = run (p, h, in, sr, 512); CHECK (toDb (diff (in, z, p.getLatencySamples(), 9600)) < -45, "MIX 0 ist das Original (" << toDb (diff (in, z, p.getLatencySamples(), 9600)) << " dB)"); }
    P ("sub", 0.35f); P ("mix", 1);
    for (int multi : { 0, 1 }) { P ("multi", (float) multi); P ("fatLow", 0); P ("fatHigh", 0); double worst = 0; for (double f : { 40.0, 80.0, 96.0, 160.0, 400.0, 1800.0, 5000.0 }) { const auto x = sine (sr, 1, f, 0.3f); const double d = toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)); worst = jmax (worst, std::abs (d)); } CHECK (worst < 0.4, "SUB KEEP" << (multi ? " und 3 BANDS" : "") << ": Summe bleibt gerade (groesste Abweichung " << worst << " dB)"); }

    // Sub bleibt sauber und laut
    { P ("multi", 0); P ("type", 0); P ("cow", 2); P ("fat", 1); P ("sub", 0.6f); const auto x = sine (sr, 1, 50, 0.4f); const double d = toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)); CHECK (std::abs (d) < 2.5, "50 Hz unter SUB KEEP bleiben bei voller Verzerrung (" << d << " dB)"); }

    // Aliasing bei hohem Ton
    double worst = -200; String who; for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { p.loadPreset (11); P ("sub", 0); P ("multi", 0); P ("bias", 0.5f); P ("tilt", 0.5f); P ("tone", 0.5f); P ("mix", 1); P ("type", (float) t); P ("cow", (float) c); P ("fat", 0.7f); const double a = aliasing (run (p, h, sine (sr, 1, 1244.5, 0.5f), sr, 512), sr, 1244.5); std::cout << "      " << fat::kTypeNames[t] << " " << fat::kCowNames[c] << ": " << String (a, 1) << " dB\n"; if (a > worst) { worst = a; who = String (fat::kTypeNames[t]) + " " + fat::kCowNames[c]; } }
    CHECK (worst < -28, "Aliasing hoechstens " << worst << " dB (" << who << ")");

    // Jeder Regler wirkt, Umschalten knackt nicht
    { p.loadPreset (11); const auto base = run (p, h, in, sr, 512); int dead = 0; for (auto* id : { "fat", "tilt", "bias", "tone", "sub", "mix", "out" }) { p.loadPreset (11); P (id, p.value (id) > 0.5f ? 0.15f : 0.85f); if (diff (base, run (p, h, in, sr, 512), 0, 0) < 0.01f) { ++dead; std::cout << id << " tot\n"; } } CHECK (dead == 0, "Alle sieben Regler wirken"); }
    { p.loadPreset (11); P ("cow", 0); P ("fat", 0.5f); const auto x = sine (sr, 3, 110, 0.4f); double still = 0; for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { P ("type", (float) t); P ("cow", (float) c); still = jmax (still, jump (run (p, h, x, sr, 128), 4800)); }
      const double moved = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 40 == 0) { P ("type", (float) (k / 40 % 5)); P ("cow", (float) (k / 200 % 3)); } if (k % 170 == 0) P ("multi", (float) (k / 170 % 2)); if (k % 230 == 0) P ("on", (float) (k / 230 % 3 != 1)); }), 4800); CHECK (moved < still * 1.6 + 0.02, "Umschalten im Betrieb ohne Knacken (" << moved << " gegen " << still << " im Stand)"); P ("on", 1); }
    { p.loadPreset (20); double lo = 99, hi = -99; const double ref = ear (in, sr, 24000); for (float f : { 0.05f, 0.3f, 0.6f, 1.0f }) { P ("fat", f); const double d = ear (run (p, h, in, sr, 512), sr, 24000) - ref; lo = jmin (lo, d); hi = jmax (hi, d); } CHECK (hi - lo < 4, "AUTO GAIN: FAT von 5 bis 100 aendert die Lautheit um " << hi - lo << " dB"); }

    // GLUE CALF: Transistor-Preamp mit Uebertrager
    for (int q : { 0, 1 })
    {
        const String hq = q ? "HQ " : ""; p.loadPreset (11); P ("hq", (float) q); P ("multi", 0); P ("sub", 0); P ("bias", 0.5f); P ("tilt", 0.5f); P ("tone", 0.5f); P ("auto", 0); P ("type", 4); P ("cow", 0); P ("mix", 1); p.prepareToPlay (sr, 512); const int lat = p.getLatencySamples();
        P ("fat", 0); { const double d = toDb (diff (in, run (p, h, in, sr, 512), lat, 9600)); CHECK (d < -45, hq << "GLUE CALF: FAT 0 ist das Original (" << d << " dB)"); }
        P ("fat", 0.3f); double third[2]; int k = 0; for (double hz : { 40.0, 400.0 }) { const auto y = run (p, h, sine (sr, 2, hz, 0.3f), sr, 512); third[k++] = 20 * std::log10 (std::abs (tone (y, sr, 3 * hz, 48000, lat)) / std::abs (tone (y, sr, hz, 48000, lat))); } CHECK (third[0] > third[1] + 3, hq << "GLUE CALF: Bass saettigt frueher (3. Oberton bei 40 Hz " << String (third[0], 1) << ", bei 400 Hz " << String (third[1], 1) << " dB)");
        double loss = 0, phase = 0; for (float f : { 0.12f, 0.4f, 0.9f }) for (double hz : { 40.0, 80.0, 200.0, 1000.0, 3000.0 }) { P ("fat", f); P ("mix", 1); const auto x = sine (sr, 2, hz, 0.3f); const auto w = tone (run (p, h, x, sr, 512), sr, hz, 48000, lat); const double deg = std::arg (w) * 180 / MathConstants<double>::pi; if (std::abs (deg) > std::abs (phase)) phase = deg; P ("mix", 0.5f); loss = jmin (loss, 20 * std::log10 (std::abs (tone (run (p, h, x, sr, 512), sr, hz, 48000, lat)) / (0.5 * (0.3 + std::abs (w))))); }
        CHECK (std::abs (phase) < 25 && loss > -0.5, hq << "GLUE CALF: Phase gegen das Original hoechstens " << String (phase, 1) << " Grad, MIX 50 verliert " << String (loss, 2) << " dB");
        P ("mix", 1); P ("auto", 1); P ("bias", 0.85f); P ("fat", 0.8f); { Sound silent (2, 96000); silent.clear(); const auto y = run (p, h, silent, sr, 512); CHECK (y.getMagnitude (0, 96000) < 1.0e-3f, hq << "GLUE CALF mit BIAS: kein Rumsen in der Stille (" << y.getMagnitude (0, 96000) << ")"); } P ("hq", 0);
    }

    // HQ: 8-fach, DIODE als Schaltung, TAPE als Magnetband
    {
        p.loadPreset (11); p.prepareToPlay (sr, 512); const int l0 = p.getLatencySamples(); P ("hq", 1); p.prepareToPlay (sr, 512); CHECK (l0 == p.getLatencySamples(), "HQ an und aus: gleiche Latenz (" << l0 << " Samples)");
        P ("sub", 0); P ("multi", 0); P ("bias", 0.5f); P ("tilt", 0.5f); P ("tone", 0.5f); P ("auto", 0);
        for (int t : { 0, 1, 2 }) { P ("type", (float) t); P ("fat", 0); P ("mix", 1); const double a = toDb (diff (in, run (p, h, in, sr, 512), l0, 9600)); P ("fat", 0.6f); P ("mix", 0); const double b = toDb (diff (in, run (p, h, in, sr, 512), l0, 9600)); CHECK (a < -45 && b < -45, "HQ " << fat::kTypeNames[t] << ": FAT 0 (" << a << " dB) und MIX 0 (" << b << " dB) sind das Original"); }
        P ("mix", 1); { P ("sub", 0.35f); P ("multi", 1); P ("fat", 0); P ("fatLow", 0); P ("fatHigh", 0); double worst = 0; for (double f : { 40.0, 80.0, 96.0, 160.0, 400.0, 1800.0, 5000.0 }) { const auto x = sine (sr, 1, f, 0.3f); worst = jmax (worst, std::abs (toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)))); } CHECK (worst < 0.4, "HQ, 3 BANDS und SUB KEEP: Summe bleibt gerade (" << worst << " dB)"); P ("multi", 0); }
        for (int type : { (int) fat::Diode, (int) fat::Tape }) for (int c = 0; c < 3; ++c)
        {
            P ("type", (float) type); P ("cow", (float) c); double phase = 0, loss = 0; for (float f : { 0.12f, 0.4f, 0.9f }) for (double hz : { 60.0, 200.0, 1000.0, 3000.0 })
            {
                P ("sub", 0); P ("fat", f); P ("mix", 1); const auto x = sine (sr, 1, hz, 0.3f); const auto w = tone (run (p, h, x, sr, 512), sr, hz, 24000, l0); const double deg = std::arg (w) * 180 / MathConstants<double>::pi; if (std::abs (deg) > std::abs (phase)) phase = deg;
                P ("mix", 0.5f); const auto m = tone (run (p, h, x, sr, 512), sr, hz, 24000, l0); loss = jmin (loss, 20 * std::log10 (std::abs (m) / (0.5 * (0.3 + std::abs (w)))));
            }
            CHECK (std::abs (phase) < 25 && loss > -0.5, "HQ " << fat::kTypeNames[type] << " " << fat::kCowNames[c] << ": Phase gegen das Original hoechstens " << String (phase, 1) << " Grad, MIX 50 verliert " << String (loss, 2) << " dB");
        }
        P ("auto", 1); P ("sub", 0.6f); P ("mix", 1); P ("fat", 1); { const auto x = sine (sr, 1, 50, 0.4f); const double d = toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)); CHECK (std::abs (d) < 2.5, "HQ: 50 Hz unter SUB KEEP bleiben (" << d << " dB)"); }
        P ("sub", 0);
        double aWorst = -200; for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { P ("type", (float) t); P ("cow", (float) c); P ("fat", 0.7f); double a[2]; for (int q : { 0, 1 }) { P ("hq", (float) q); a[q] = aliasing (run (p, h, sine (sr, 1, 1244.5, 0.5f), sr, 512), sr, 1244.5); } std::cout << "      " << fat::kTypeNames[t] << " " << fat::kCowNames[c] << ": Aliasing aus " << String (a[0], 1) << ", HQ " << String (a[1], 1) << " dB\n"; aWorst = jmax (aWorst, a[1]); } CHECK (aWorst < -40, "HQ: Aliasing hoechstens " << aWorst << " dB");
        double lo = 99, hi = -99; for (int t : { 1, 2 }) for (int c = 0; c < 3; ++c) for (float f : { 0.15f, 0.5f, 1.0f }) { P ("type", (float) t); P ("cow", (float) c); P ("fat", f); P ("hq", 0); const double a = ear (run (p, h, in, sr, 512), sr, 48000); P ("hq", 1); const double d = ear (run (p, h, in, sr, 512), sr, 48000) - a; lo = jmin (lo, d); hi = jmax (hi, d); } CHECK (lo > -1.5 && hi < 1.5, "AUTO GAIN: HQ an gegen aus " << lo << " bis " << hi << " dB");
        { P ("type", 1); P ("cow", 1); P ("fat", 0.5f); const auto x = sine (sr, 3, 110, 0.4f); double still = 0; for (int q : { 0, 1 }) for (int t = 0; t < 5; ++t) for (int c = 0; c < 3; ++c) { P ("hq", (float) q); P ("type", (float) t); P ("cow", (float) c); still = jmax (still, jump (run (p, h, x, sr, 128), 9600)); } const double moved = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 90 == 0) P ("hq", (float) (k / 90 % 2)); if (k % 40 == 0) P ("type", (float) (k / 40 % 5)); if (k % 130 == 0) P ("cow", (float) (k / 130 % 3)); }), 9600); CHECK (moved < still * 1.6, "HQ im Betrieb umschalten ohne Knacken (" << moved << " gegen " << still << " im Stand)"); }
        P ("hq", 1); int bad = 0; for (int i = 0; i < p.numPresets(); i += 3) { p.loadPreset (i); const auto y = run (p, h, in, sr, 512); bad += ! clean (y) || y.getMagnitude (0, y.getNumSamples()) > 2.5f; } CHECK (bad == 0 && p.value ("hq") > 0.5f, "HQ: Presets sauber, HQ bleibt beim Presetwechsel an (" << bad << " kaputt)");
        for (double rate : { 44100.0, 96000.0, 192000.0 }) { p.loadPreset (30); const auto y = run (p, h, reese (rate, 1), rate, 333); CHECK (clean (y) && rms (y, (int) rate / 4) > 0.01, "HQ bei " << rate << ", Latenz " << p.getLatencySamples()); }
        { Sound silent (2, 96000); silent.clear(); P ("type", 2); P ("cow", 2); P ("fat", 1); P ("bias", 0.8f); const auto y = run (p, h, silent, sr, 512); CHECK (y.getMagnitude (48000, 48000) < 1.0e-4f, "HQ TAPE: Stille bleibt still (" << y.getMagnitude (48000, 48000) << ")"); P ("bias", 0.5f); }
        for (int multi : { 0, 1 }) for (int t : { 0, 1, 2 }) { for (auto* id : { "type", "typeLow", "typeHigh" }) P (id, (float) t); P ("multi", (float) multi); const auto x = reese (sr, 5); p.prepareToPlay (sr, 256); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, x, sr, 256); std::cout << "      CPU HQ " << (multi ? "3 BANDS " : "") << fat::kTypeNames[t] << ": " << String ((Time::getMillisecondCounterHiRes() - t0) / 50, 1) << " % eines Kerns\n"; }
        P ("hq", 0);
    }

    common (p, h);

    {   // Was Apples auval mit der AU macht: jede Abtastrate, krumme Blockgroessen, Mono und Stereo, Regler im Lauf, Reset mittendrin, Zustand sichern
        FatProcessor a; auto way = [] (int i, int o) { AudioProcessor::BusesLayout l; l.inputBuses.add (i == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); l.outputBuses.add (o == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); return l; };
        CHECK (a.checkBusesLayoutSupported (way (1, 1)) && a.checkBusesLayoutSupported (way (2, 2)) && ! a.checkBusesLayoutSupported (way (2, 1)), "AU: Mono und Stereo");
        bool good = true, loud = true, kept = true, same = true; Random r (7);
        for (double rate : { 11025.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 }) for (int io : { 1, 2 }) for (int block : { 1, 64, 137, 512, 4096 })
        {
            good &= a.setBusesLayout (way (io, io)); a.setRateAndBufferSizeDetails (rate, block); a.prepareToPlay (rate, block); for (auto* q : a.getParameters()) q->setValueNotifyingHost (q->getDefaultValue()); a.loadPreset (0);
            const int late = a.getLatencySamples(); float m = 0; const int todo = block == 1 ? 4000 : jmax (8, (int) (rate / 3) / block); double ph = 0;
            for (int i = 0; i < todo; ++i)
            {
                if (i == todo / 2) a.prepareToPlay (rate, block);
                if (i > todo / 2) for (auto* q : a.getParameters()) if (r.nextInt (40) == 0) q->setValueNotifyingHost (r.nextInt (3) == 0 ? r.nextFloat() : (float) r.nextInt (2));
                AudioBuffer<float> b (io, block); for (int c = 0; c < io; ++c) for (int k = 0; k < block; ++k) b.setSample (c, k, 0.3f * (float) std::sin (ph + k * 2764.6 / rate)); ph += block * 2764.6 / rate;
                MidiBuffer mb; a.processBlock (b, mb); for (int c = 0; c < io; ++c) for (int k = 0; k < block; ++k) { const float x = b.getSample (c, k); good &= std::isfinite (x) && std::abs (x) < 16; if (i < todo / 2) m = jmax (m, std::abs (x)); }
            }
            loud &= m > 0.01f; same &= a.getLatencySamples() == late;
        }
        CHECK (good, "AU: alle Abtastraten und Blockgroessen liefern saubere Werte"); CHECK (loud, "AU: ueberall kommt Ton"); CHECK (same, "AU: die Latenz bleibt im Lauf gleich");
        for (int t = 0; t < 5; ++t) { for (auto* q : a.getParameters()) q->setValueNotifyingHost (r.nextFloat()); MemoryBlock mb; a.getStateInformation (mb); FatProcessor o; o.setStateInformation (mb.getData(), (int) mb.getSize()); for (int i = 0; i < a.getParameters().size(); ++i) { auto* q = dynamic_cast<RangedAudioParameter*> (a.getParameters()[i]); auto* w = dynamic_cast<RangedAudioParameter*> (o.getParameters()[i]); kept &= std::abs (q->convertFrom0to1 (q->getValue()) - w->convertFrom0to1 (w->getValue())) < 1.0e-4f; } }
        CHECK (kept, "AU: gesicherter Zustand kommt vollstaendig zurueck");
        std::set<int> nums; std::set<String> names; for (auto* q : a.getParameters()) { nums.insert (static_cast<AudioProcessorParameterWithID*> (q)->paramID.hashCode()); names.insert (q->getName (64)); } CHECK ((int) nums.size() == a.getParameters().size(), "AU: jeder Parameter hat eine eigene Nummer (" << nums.size() << ")"); CHECK ((int) names.size() == a.getParameters().size(), "AU: und einen eigenen Namen (" << names.size() << ")");
    }

    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; p.prepareToPlay (44100, 1470); h.ppq = 0;
        for (int pr : { 11, 22, 33, 50 }) { p.loadPreset (pr); wav (dir.getChildFile (p.presetName + ".wav"), run (p, h, reese (44100, 4), 44100, 512), 44100); } wav (dir.getChildFile ("original.wav"), reese (44100, 4), 44100);
        auto shot = [&] (const String& n, double seconds, std::function<void (FatEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); if (f) f (fe); if (seconds > 0) play (p, h, seconds); else MessageManager::getInstance()->runDispatchLoopUntil (900); save (dir.getChildFile (n), snap (*e)); };
        p.look = 1; p.loadPreset (11); shot ("metall.png", 1); shot ("still.png", 0); p.look = 2; p.loadPreset (32); shot ("holz.png", 1); p.look = 3; p.loadPreset (12); p.band = 2; shot ("fell.png", 1); p.look = 1; p.loadPreset (30); shot ("liste.png", 0.2, [] (FatEditor& e) { click (e.screen.get(), { 80, 20 }, { 80, 20 }); });
        for (int k = 0; k < 3; ++k) { p.loadPreset (11); p.setParam ("cow", (float) k); for (float f : { 0.25f, 0.6f, 1.0f }) { p.setParam ("fat", f); shot (String (fat::kCowNames[k]) + String (roundToInt (f * 100)) + ".png", 0.7); } } p.loadPreset (30);
        p.modOpen = true; p.loadPreset (22); for (int i = 0; i < 5; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.4f : 0.5f); p.setParam (p.cellId (0, 3), 0.3f); shot ("mod.png", 1.5); shot ("mod_grid.png", 0.5, [] (FatEditor& e) { auto* c = dynamic_cast<Component*> (e.getChildComponent (1)); for (int i = 0; i < e.getNumChildComponents(); ++i) if (e.getChildComponent (i)->getHeight() == 376) c = e.getChildComponent (i); click (c->getChildComponent (0), { 200, 15 }, { 200, 15 }); });
        shot ("map.png", 0.3, [&] (FatEditor& e) { e.setMapping (6); }); { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); fe.setMapping (6); fe.assign (1, false); const auto q = p.modSettings().slot[6]; CHECK (q.target == 1 && q.depth > 0.3f && fe.mapping < 0, "MAP weist TILT zu"); } p.modOpen = false;
        { p.loadPreset (12); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<FatEditor&> (*e); click (fe.screen.get(), { 100, 100 }, { 100, 100 }); CHECK (p.band == 0, "Band LOW im Display waehlen"); click (fe.screen.get(), { 440, 195 }, { 440, 195 }); CHECK (p.value ("typeLow") == 4 && p.value ("type") != 4, "Verzerrer gilt nur fuers gewaehlte Band"); const float f0 = p.value ("splitLow"); click (fe.screen.get(), { 170, 105 }, { 234, 105 }, true); CHECK (p.value ("splitLow") > f0 + 20, "Trennfrequenz ziehen"); }
        // Update-Lampe: ein Bild mit Lampe, eins mit Liste
        for (int list : { 0, 1 }) { p.modOpen = false; p.look = list ? 3 : 1; p.loadPreset (30); shot (list ? "update_liste.png" : "update_lampe.png", 0.3, [&] (FatEditor& e) { e.updates.read (R"({"plugins":{"fat-cow":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); e.updates.showPanel (list == 1); }); }
        {   // Jede Art verformt die Kuh anders, ohne FAT bleibt sie gleich
            p.modOpen = false; p.look = 1; p.cows = 1; p.loadPreset (11); P ("multi", 0); auto cow = [&] (int type, float fat) { P ("type", (float) type); P ("fat", fat); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); play (p, h, 1.5); return static_cast<FatEditor&> (*e).screen->createComponentSnapshot ({ 505, 60, 290, 135 }, true, 1); };
            auto apart = [] (const Image& a, const Image& b) { int n = 0; for (int y = 0; y < a.getHeight(); ++y) for (int x = 0; x < a.getWidth(); ++x) n += std::abs (a.getPixelAt (x, y).getBrightness() - b.getPixelAt (x, y).getBrightness()) > 0.15f; return n; };
            int least = 1 << 20, most = 0; std::vector<Image> full, thin; for (int i = 0; i < 5; ++i) { full.push_back (cow (i, 0.7f)); thin.push_back (cow (i, 0)); } for (int i = 0; i < 5; ++i) for (int k = 0; k < i; ++k) { least = jmin (least, apart (full[(size_t) i], full[(size_t) k])); most = jmax (most, apart (thin[(size_t) i], thin[(size_t) k])); }
            CHECK (least > 700, "Jede Art verformt die Kuh anders (" << least << ")"); CHECK (most < 60, "Ohne FAT bleibt sie gleich (" << most << ")");
        }
    }
    { FatProcessor fresh; standard (fresh, h, argc > 1 ? File (argv[1]) : File()); }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
