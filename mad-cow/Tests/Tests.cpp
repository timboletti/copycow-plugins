#include <set>
#include "StandardTests.h"

// Tonhoehe eines periodischen Ausklangs (Hz, auf Bruchteile genau) und Pegel in dB ab einer Stelle
static double pitch (const Sound& a, double sr, double guess, int from)
{
    const int n = (int) (sr * 0.12); auto corr = [&] (int lag) { double s = 0, u = 0, v = 0; for (int i = 0; i < n; ++i) { const double x = a.getSample (0, from + i), y = a.getSample (0, from + i + lag); s += x * y; u += x * x; v += y * y; } return s / std::sqrt (u * v + 1.0e-20); };
    int best = 0; double top = -2; for (int l = (int) (sr / guess * 0.8); l < sr / guess * 1.2 + 2; ++l) { const double c = corr (l); if (c > top) { top = c; best = l; } } const double p = corr (best - 1), q = corr (best + 1); return sr / (best + 0.5 * (p - q) / (p - 2 * top + q));
}
static double levelAt (const Sound& a, double sr, double t) { const int from = (int) (sr * t), n = (int) (sr * 0.05); return toDb (a.getRMSLevel (0, from, n)); }

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; MadProcessor p; Host h; const double sr = 48000; const auto in = reese (sr, 2); auto P = [&] (const String& id, float v) { p.setParam (id, v); };
    auto bare = [&] { p.loadPreset (0); for (int i = 0; i < 6; ++i) P (MadProcessor::slotId ("on", i), 0); P ("dirt", 0); P ("sub", 0); P ("mad", 0.5f); P ("mix", 1); P ("out", 0.5f); };

    bare(); { const auto y = run (p, h, in, sr, 512); CHECK (toDb (diff (in, y, p.getLatencySamples(), 9600)) < -45, "Alle Pedale aus: Original (" << toDb (diff (in, y, p.getLatencySamples(), 9600)) << " dB)"); }
    { P ("sub", 0.35f); double worst = 0; for (double f : { 40.0, 80.0, 96.0, 160.0, 1000.0 }) { const auto x = sine (sr, 1, f, 0.3f); worst = jmax (worst, std::abs (toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)))); } CHECK (worst < 0.3, "SUB KEEP: Summe bleibt gerade (" << worst << " dB)"); }

    bare(); const auto dry = run (p, h, in, sr, 512); int dead = 0, wrongMix = 0;
    for (int t = 0; t < 5; ++t)
    {
        bare(); P ("on1", 1); P ("type1", (float) t); P ("amt1", 0.7f); P ("chr1", 0.4f); const auto a = run (p, h, in, sr, 512); P ("chr1", 0.8f); const auto b = run (p, h, in, sr, 512); P ("amt1", 0.3f); const auto c = run (p, h, in, sr, 512); P ("amt1", 0.7f); P ("mad", 0.1f); const auto d = run (p, h, in, sr, 512); P ("mad", 0.5f); P ("chr1", 0.4f); P ("amt1", 0); const auto e = run (p, h, in, sr, 512);
        const double level = ear (a, sr, 24000) - ear (dry, sr, 24000); std::cout << "      " << mad::kTypeNames[t] << ": Wirkung " << diff (dry, a, 0, 0) << ", Lautheit " << String (level, 1) << " dB, Spitze " << a.getMagnitude (0, a.getNumSamples()) << "\n";
        if (diff (dry, a, 0, 0) < 0.02f || diff (a, b, 0, 0) < 0.02f || diff (b, c, 0, 0) < 0.02f || diff (b, d, 0, 0) < 0.02f) { ++dead; std::cout << "      zu schwach\n"; } if (diff (dry, e, 0, 4800) > 1.0e-3f) ++wrongMix;
    }
    CHECK (dead == 0, "Alle fuenf Pedale und ihre Regler wirken"); CHECK (wrongMix == 0, "AMOUNT 0 schaltet jedes Pedal ganz aus");

    // Stimmung: ZAP klingt auf der eingestellten Tonhoehe, SMEAR laesst den Frequenzgang gerade
    { bare(); P ("on1", 1); P ("type1", mad::Zap); P ("amt1", 0.9f); P ("chr1", 0.6f); Sound imp (2, 48000); imp.clear(); for (int c = 0; c < 2; ++c) for (int i = 0; i < 20; ++i) imp.setSample (c, 2000 + i, 0.8f); const auto y = run (p, h, imp, sr, 512); const double want = sr / mad::zapHz (0.6f); double best = 0; int lag = 0; for (int L = (int) (want * 0.8); L < want * 1.2; ++L) { double s = 0; for (int i = 4000; i < 12000; ++i) s += y.getSample (0, i) * y.getSample (0, i + L); if (s > best) { best = s; lag = L; } } CHECK (std::abs (lag / want - 1) < 0.05, "ZAP trifft die Tonhoehe (" << sr / lag << " statt " << mad::zapHz (0.6f) << " Hz)"); }
    { bare(); P ("on1", 1); P ("type1", mad::Smear); P ("amt1", 1); double worst = 0; for (double f : { 60.0, 200.0, 440.0, 1500.0, 6000.0 }) { const auto x = sine (sr, 1, f, 0.3f); worst = jmax (worst, std::abs (toDb (rms (run (p, h, x, sr, 512), 24000)) - toDb (rms (x, 24000)))); } CHECK (worst < 0.3, "SMEAR verschiebt nur die Zeit, nicht die Lautstaerke (" << worst << " dB)"); }

    // Umschalten und Umstecken im Betrieb
    { bare(); for (int i = 0; i < 6; ++i) { P (MadProcessor::slotId ("type", i), (float) (i == 2 ? 1 : i % 2 ? 3 : 1)); P (MadProcessor::slotId ("amt", i), 0.4f); P (MadProcessor::slotId ("on", i), 1); } const auto x = sine (sr, 3, 110, 0.4f); const double still = jump (run (p, h, x, sr, 128), 9600);
      const double moved = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 50 == 0) P (MadProcessor::slotId ("on", k / 50 % 6), (float) (k / 300 % 2)); if (k % 90 == 0) P (MadProcessor::slotId ("type", k / 90 % 6), k / 90 % 2 ? 1.0f : 3.0f); }), 9600); CHECK (moved < 0.06, "Schalten im Betrieb ohne Knacken (" << moved << ", im Stand " << still << ")"); }
    { p.loadPreset (12); P ("mod1Target", 0); P ("mod1Depth", 0.5f); P (p.cellId (1, 7), 0.4f); p.locked[0] = true; const float a0 = p.value ("amt1"), t1 = p.value ("type2"); p.move (0, 3); CHECK (p.value ("amt4") == a0 && p.value ("type1") == t1 && p.value ("mod1Target") == 3 && std::abs (p.value (p.cellId (1, 6)) - 0.4f) < 0.01f && p.locked[3] && ! p.locked[0], "Umstecken nimmt Regler, Schloss und Modulation mit"); p.move (3, 0); CHECK (p.value ("amt1") == a0 && p.value ("mod1Target") == 0, "Und wieder zurueck"); }
    { p.locked[0] = true; const float a = p.value ("amt1"), t = p.value ("type1"); bool kept = true; for (int i = 0; i < 30; ++i) { p.randomise(); kept = kept && p.value ("amt1") == a && p.value ("type1") == t; } CHECK (kept, "RANDOM laesst gesperrte Pedale stehen"); p.locked[0] = false; }

    // HQ: vierfach. Tonhoehe, Ausklang und CRUSH bleiben, nur die Rechenrate steigt
    {
        bare(); p.prepareToPlay (sr, 512); const int l0 = p.getLatencySamples(); P ("hq", 1); p.prepareToPlay (sr, 512); CHECK (l0 == p.getLatencySamples(), "HQ an und aus: gleiche Latenz (" << l0 << " Samples)");
        { const double d = toDb (diff (in, run (p, h, in, sr, 512), l0, 9600)); CHECK (d < -45, "HQ, alle Pedale aus: Original (" << d << " dB)"); }
        auto hit = [&] (double rate) { Sound s (2, (int) (rate * 2)); s.clear(); for (int c = 0; c < 2; ++c) for (int i = 0; i < (int) (rate * 0.0004); ++i) s.setSample (c, (int) (rate * 0.05) + i, 0.8f); return s; };
        for (double rate : { 48000.0, 96000.0 })
        {
            double cents = 0, decay = 0, wrong = 0; P ("type1", mad::Zap); P ("on1", 1); P ("amt1", 0.9f); const auto x = hit (rate);
            for (float c : { 0.0f, 0.25f, 0.6f, 1.0f }) { P ("chr1", c); double f[2] { 1, 1 }, d[2][3]; for (int q : { 0, 1 }) { P ("hq", (float) q); const auto y = run (p, h, x, rate, 512); f[q] = pitch (y, rate, mad::zapHz (c), (int) (rate * 0.06)); int k = 0; for (double t : { 0.1, 0.3, 0.6 }) d[q][k++] = levelAt (y, rate, t); } std::cout << "      ZAP " << String (mad::zapHz (c), 1) << " Hz: aus " << String (f[0], 2) << ", HQ " << String (f[1], 2) << " Hz, nach 0,1 s " << String (d[0][0], 1) << " / " << String (d[1][0], 1) << " dB, nach 0,6 s " << String (d[0][2], 1) << " / " << String (d[1][2], 1) << " dB\n"; cents = jmax (cents, std::abs (1200 * std::log2 (f[1] / f[0]))); wrong = jmax (wrong, std::abs (1200 * std::log2 (f[1] / mad::zapHz (c)))); for (int k = 0; k < 3; ++k) if (d[0][k] > -70) decay = jmax (decay, std::abs (d[1][k] - d[0][k])); }
            CHECK (cents < 3 && decay < 1, "ZAP bei " << rate << ": HQ verstimmt um " << String (cents, 2) << " Cent (gegen die Einstellung " << String (wrong, 1) << "), Ausklang weicht " << String (decay, 2) << " dB ab");
            double worst = 0; P ("type1", mad::Smear); P ("amt1", 1); for (float c : { 0.1f, 0.5f, 0.9f }) { P ("chr1", c); double mid[2], end[2]; for (int q : { 0, 1 }) { P ("hq", (float) q); const auto y = run (p, h, x, rate, 512); double e = 0, m = 0, sum = 0; for (int i = 0; i < y.getNumSamples(); ++i) { const double v = y.getSample (0, i), g = v * v; e += g; m += g * i; } mid[q] = m / e / rate * 1000; int i = 0; for (; sum < 0.95 * e; ++i) sum += (double) y.getSample (0, i) * y.getSample (0, i); end[q] = i / rate * 1000; } worst = jmax (worst, std::abs (mid[1] - mid[0]), std::abs (end[1] - end[0])); }
            CHECK (worst < 0.5, "SMEAR bei " << rate << ": Verschmieren dauert gleich lang (Unterschied " << String (worst, 3) << " ms)");
        }
        {   // Lage der Abtastpunkte darf sich verschieben, das Spektrum samt gespiegelter Toene nicht: Sinus und Bass in Terzen vergleichen
            auto bands = [&] (const Sound& a) { const int order = 15, n = 1 << order; dsp::FFT fft (order); std::vector<double> e (31, 1.0e-12); std::vector<float> d ((size_t) n * 2); for (int part = 0; part < 4; ++part) { std::fill (d.begin(), d.end(), 0.0f); for (int i = 0; i < n; ++i) d[(size_t) i] = a.getSample (0, 9000 + part * 16384 + i) * (float) std::pow (std::sin (MathConstants<double>::pi * i / n), 2.0); fft.performFrequencyOnlyForwardTransform (d.data()); for (int k = 14; k < n * 18000 / 48000; ++k) e[(size_t) jlimit (0, 30, (int) (3 * std::log2 (k * sr / n / 20)))] += (double) d[(size_t) k] * d[(size_t) k]; } return e; };
            double worst = 0; P ("type1", mad::Crush); for (auto& x : { sine (sr, 3, 1244.5, 0.5f), reese (sr, 3) }) for (float a : { 0.3f, 0.7f, 1.0f }) { P ("amt1", a); P ("chr1", 0.4f); std::vector<double> e[2]; for (int q : { 0, 1 }) { P ("hq", (float) q); e[q] = bands (run (p, h, x, sr, 512)); } double top = 0; for (double v : e[0]) top = jmax (top, v); for (size_t k = 0; k < 30; ++k) if (e[0][k] > top * 1.0e-4) worst = jmax (worst, std::abs (10 * std::log10 (e[1][k] / e[0][k]))); }
            CHECK (worst < 1.5, "CRUSH: Spektrum samt Aliasing mit HQ wie ohne, groesster Unterschied einer Terz " << String (worst, 2) << " dB");
        }
        { double lo = 99, hi = -99; for (int t = 0; t < 5; ++t) for (float a : { 0.3f, 0.9f }) { P ("type1", (float) t); P ("amt1", a); P ("chr1", 0.5f); P ("dirt", 0.4f); P ("hq", 0); const double q = ear (run (p, h, in, sr, 512), sr, 48000); P ("hq", 1); const double d = ear (run (p, h, in, sr, 512), sr, 48000) - q; lo = jmin (lo, d); hi = jmax (hi, d); } CHECK (lo > -0.7 && hi < 0.7, "HQ an gegen aus gleich laut: " << lo << " bis " << hi << " dB"); }
        { bare(); for (int i = 0; i < 3; ++i) { P (MadProcessor::slotId ("type", i), (float) (i == 0 ? 1 : i == 1 ? 3 : 4)); P (MadProcessor::slotId ("amt", i), 0.4f); P (MadProcessor::slotId ("on", i), 1); } const auto x = sine (sr, 3, 110, 0.4f); const double still = jump (run (p, h, x, sr, 128), 9600), moved = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 90 == 0) P ("hq", (float) (k / 90 % 2)); }), 9600); CHECK (moved < still * 2 + 0.01, "HQ im Betrieb umschalten ohne Knacken (" << moved << " gegen " << still << ")"); }
        P ("hq", 1); int bad = 0; for (int i = 0; i < p.numPresets(); i += 3) { p.loadPreset (i); const auto y = run (p, h, in, sr, 512); bad += ! clean (y) || y.getMagnitude (0, y.getNumSamples()) > 2.5f; } CHECK (bad == 0 && p.value ("hq") > 0.5f, "HQ: Presets sauber, HQ bleibt beim Presetwechsel an (" << bad << " kaputt)");
        for (double rate : { 44100.0, 96000.0, 192000.0 }) { p.loadPreset (30); const auto y = run (p, h, reese (rate, 1), rate, 333); CHECK (clean (y) && rms (y, (int) rate / 4) > 0.01, "HQ bei " << rate << ", Latenz " << p.getLatencySamples()); }
        for (int q : { 0, 1 }) { P ("hq", (float) q); p.loadPreset (30); const auto x = reese (sr, 5); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, x, sr, 256); std::cout << "      CPU " << (q ? "HQ" : "aus") << ": " << String ((Time::getMillisecondCounterHiRes() - t0) / 50, 1) << " % eines Kerns\n"; }
        P ("hq", 0);
    }

    common (p, h);

    {   // Was Apples auval mit der AU macht: jede Abtastrate, krumme Blockgroessen, Mono und Stereo, Regler im Lauf, Reset mittendrin, Zustand sichern
        MadProcessor a; auto way = [] (int i, int o) { AudioProcessor::BusesLayout l; l.inputBuses.add (i == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); l.outputBuses.add (o == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); return l; };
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
        for (int t = 0; t < 5; ++t) { for (auto* q : a.getParameters()) q->setValueNotifyingHost (r.nextFloat()); MemoryBlock mb; a.getStateInformation (mb); MadProcessor o; o.setStateInformation (mb.getData(), (int) mb.getSize()); for (int i = 0; i < a.getParameters().size(); ++i) { auto* q = dynamic_cast<RangedAudioParameter*> (a.getParameters()[i]); auto* w = dynamic_cast<RangedAudioParameter*> (o.getParameters()[i]); kept &= std::abs (q->convertFrom0to1 (q->getValue()) - w->convertFrom0to1 (w->getValue())) < 1.0e-4f; } }
        CHECK (kept, "AU: gesicherter Zustand kommt vollstaendig zurueck");
        std::set<int> nums; std::set<String> names; for (auto* q : a.getParameters()) { nums.insert (static_cast<AudioProcessorParameterWithID*> (q)->paramID.hashCode()); names.insert (q->getName (64)); } CHECK ((int) nums.size() == a.getParameters().size(), "AU: jeder Parameter hat eine eigene Nummer (" << nums.size() << ")"); CHECK ((int) names.size() == a.getParameters().size(), "AU: und einen eigenen Namen (" << names.size() << ")");
    }

    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; for (int pr : { 0, 10, 22, 52, 60 }) { p.loadPreset (pr); wav (dir.getChildFile (p.presetName + ".wav"), run (p, h, reese (44100, 4), 44100, 512), 44100); }
        p.prepareToPlay (44100, 1470); h.ppq = 0; auto drawerOf = [] (MadEditor& e) { Component* c = nullptr; for (int i = 0; i < e.getNumChildComponents(); ++i) if (e.getChildComponent (i)->getWidth() == cowui::MW) c = e.getChildComponent (i); return c; };
        auto shot = [&] (const String& n, double seconds, std::function<void (MadEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& me = static_cast<MadEditor&> (*e); if (f) f (me); if (seconds > 0) play (p, h, seconds); else MessageManager::getInstance()->runDispatchLoopUntil (5200); save (dir.getChildFile (n), snap (*e)); };
        p.look = 1; p.loadPreset (6); shot ("metall.png", 2); shot ("still.png", 0); p.look = 2; p.loadPreset (60); shot ("holz.png", 3); p.look = 3; p.loadPreset (11); p.locked[1] = true; shot ("fell.png", 7); p.locked[1] = false; p.look = 1; p.loadPreset (30); shot ("liste.png", 0.2, [] (MadEditor& e) { click (e.screen.get(), { 80, 20 }, { 80, 20 }); });
        shot ("menue.png", 0.4, [] (MadEditor& e) { click (e.screen.get(), { 340, 135 }, { 340, 135 }); }); shot ("menue_rechts.png", 0.4, [] (MadEditor& e) { click (e.screen.get(), { 700, 135 }, { 700, 135 }); });
        for (int k = 0; k < 6; ++k) { p.setParam ("type3", mad::Zap); p.setParam ("on3", 1); p.setParam ("amt3", k < 3 ? 0.5f : 1.0f); p.setParam ("mad", 0.5f); shot ("zap" + String (k) + ".png", 0.4 + 0.17 * k); }
        for (float f : { 0.0f, 0.4f, 1.0f }) { for (int i = 0; i < 6; ++i) { p.setParam (MadProcessor::slotId ("type", i), (float) (i % 5)); p.setParam (MadProcessor::slotId ("amt", i), f); p.setParam (MadProcessor::slotId ("on", i), i < 5 ? 1.0f : 0.0f); } p.setParam ("mad", 0.5f); shot ("kuehe" + String (roundToInt (f * 100)) + ".png", 1.4); }
        p.modOpen = true; p.loadPreset (6); for (int i = 0; i < 5; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.4f : 0.5f); p.setParam (p.cellId (0, 3), 0.3f); shot ("mod.png", 1.5); shot ("mod_grid.png", 0.5, [&] (MadEditor& e) { click (drawerOf (e)->getChildComponent (0), { 200, 15 }, { 200, 15 }); }); shot ("mod_ziel.png", 0.5, [&] (MadEditor& e) { click (drawerOf (e)->getChildComponent (0), { 40, 82 }, { 40, 82 }); }); shot ("map.png", 0.3, [&] (MadEditor& e) { e.setMapping (6); }); p.modOpen = false;
        { p.loadPreset (6); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& me = static_cast<MadEditor&> (*e); const float a = p.value ("amt1"); click (me.screen.get(), { 60, 70 }, { 390, 70 }, true); CHECK (p.value ("amt3") == a, "Pedal im Display ziehen"); const int t = p.typeOf (1); auto* menu = me.screen->getParentComponent()->getChildComponent (me.screen->getParentComponent()->getNumChildComponents() - 1); int wrong = 0;
          for (int k = 0; k < 5; ++k) { click (me.screen.get(), { 190, 135 }, { 190, 135 }); const bool shown = menu->isVisible() && p.typeOf (1) == (k ? k - 1 : t); const Point<float> row (40 + 118 + 60, 283 + 4 + 33 * (float) k + 15); click (menu, row, row); wrong += ! shown || p.typeOf (1) != k || menu->isVisible(); }
          CHECK (wrong == 0, "Liste am Namen waehlt jeden der fuenf Effekte"); click (me.screen.get(), { 700, 135 }, { 700, 135 }); const int before = p.typeOf (5); click (menu, { 100, 600 }, { 100, 600 }); CHECK (! menu->isVisible() && p.typeOf (5) == before, "Klick daneben schliesst die Liste"); click (me.screen.get(), { 250, 135 }, { 250, 135 }); CHECK (p.locked[1], "Schloss antippen"); click (me.screen.get(), cowui::Screen::hqBox().getCentre(), cowui::Screen::hqBox().getCentre()); CHECK (p.value ("hq") > 0.5f, "HQ im Display anklicken"); p.setParam ("hq", 0); }
        // Update-Lampe: ein Bild mit Lampe, eins mit Liste
        for (int list : { 0, 1 }) { p.modOpen = false; p.look = list ? 3 : 1; p.loadPreset (30); shot (list ? "update_liste.png" : "update_lampe.png", 0.3, [&] (MadEditor& e) { e.updates.read (R"({"plugins":{"mad-cow":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); e.updates.showPanel (list == 1); }); }
    }
    { MadProcessor fresh; standard (fresh, h, argc > 1 ? File (argv[1]) : File()); }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
