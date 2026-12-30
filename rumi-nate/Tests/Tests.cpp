#include <set>
#include "CowTests.h"
#include "HoodTests.h"
using namespace rumi;

// kurze Anschlaege mit Pause, damit man die Fahne messen kann
static Sound plucks (double sr, double seconds, double every, double active)
{
    const int n = (int) (sr * seconds); Sound b (2, n); Random q (3); double ph[3] {};
    for (int i = 0; i < n; ++i) { const double t = i / sr, z = std::fmod (t, every), e = t < active ? jmin (1.0, z / 0.002) * std::exp (-z * 9) : 0; double v = 0; const double f[] = { 220, 329.6, 523.2 }; for (int k = 0; k < 3; ++k) { ph[k] += f[k] / sr; ph[k] -= std::floor (ph[k]); v += std::sin (2 * MathConstants<double>::pi * ph[k]) + 0.3 * (2 * ph[k] - 1); } v += (q.nextDouble() * 2 - 1) * std::exp (-z * 90) * 2; b.setSample (0, i, (float) (v * e * 0.16)); b.setSample (1, i, (float) (v * e * 0.15)); }
    return b;
}
static Sound burst (double sr, double seconds) { const int n = (int) (sr * seconds); Sound b (2, n); b.clear(); Random q (7); for (int i = 0; i < (int) (0.05 * sr); ++i) { b.setSample (0, i, q.nextFloat() - 0.5f); b.setSample (1, i, q.nextFloat() - 0.5f); } return b; }
static double level (const Sound& a, double sr, double from, double to) { return toDb (std::sqrt (0.5 * (std::pow (a.getRMSLevel (0, (int) (from * sr), (int) ((to - from) * sr)), 2.0) + std::pow (a.getRMSLevel (1, (int) (from * sr), (int) ((to - from) * sr)), 2.0)))); }
static double bright (const Sound& a, double sr, double from, double to) { double d = 0, e = 1.0e-12; for (int i = (int) (from * sr) + 1; i < (int) (to * sr); ++i) { d += std::pow (a.getSample (0, i) - a.getSample (0, i - 1), 2.0); e += std::pow (a.getSample (0, i), 2.0); } return std::sqrt (d / e); }

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; RumiProcessor p; Host h; h.bpm = 120; const double sr = 48000; auto P = [&] (const char* id, float v) { p.setParam (id, v); };
    auto plain = [&] (int room) { p.loadPreset (0); P ("room", (float) room); for (auto* id : { "chew", "burp", "moo", "flick", "hiccup", "herd", "night" }) P (id, 0); P ("gulp", 1); P ("belly", 0.55f); P ("digest", 0.5f); P ("gas", 0.6f); P ("mood", 0.5f); };

    // "CowTests ordner lampe": ein Bild mit Update-Lampe, eins mit der Liste
    if (argc > 2 && String (argv[2]) == "lampe")
    {
        p.sizePercent = 100; for (int look : { 1, 3 }) { p.look = look; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& u = static_cast<RumiEditor&> (*e).updates; u.read ("{\"plugins\":{\"rumi-nate\":{\"version\":\"99.0.0\",\"changes\":[{\"version\":\"99.0.0\",\"new\":[\"Test\"]}]}}}"); u.showPanel (look == 3); const File d (argv[1]); d.createDirectory(); save (d.getChildFile (look == 3 ? "liste.png" : "lampe.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 1.0f)); }
        return 0;
    }
    // "CowTests ordner bild": das ganze Geraet beim Spielen in allen Looks, dazu einmal mit stehender Deko
    if (argc > 2 && String (argv[2]) == "bild")
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; p.prepareToPlay (44100, 1470); const Sound in = plucks (44100, 4, 0.33, 4);
        for (int n = 0; n < 4; ++n)
        {
            p.look = n == 3 ? 1 : n + 1; p.motion = n < 3; p.loadPreset (p.findPreset (n == 1 ? "FRESH TIN ROOF" : "FRESH ORBIT")); P ("gulp", 0.5f); P ("chew", 0.35f); P ("herd", 0.35f); std::unique_ptr<AudioProcessorEditor> e (p.createEditor());
            for (int i = 0; i < 75; ++i) { Sound b (2, 1470); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, i * 1470, 1470); h.ppq += 1470 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (33); }
            if (n == 0) { auto& he = static_cast<RumiEditor&> (*e); he.probe = { 446, 540 }; MessageManager::getInstance()->runDispatchLoopUntil (500); save (dir.getChildFile ("hover.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); he.probe = { 194, 566 }; MessageManager::getInstance()->runDispatchLoopUntil (500); save (dir.getChildFile ("hover2.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); he.probe = { 5, 5 }; MessageManager::getInstance()->runDispatchLoopUntil (500); }
            save (dir.getChildFile (String (n == 3 ? "still" : n == 2 ? "fell" : n ? "holz" : "metall") + ".png"), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f));
        }
        return 0;
    }
    // "CowTests ordner feld": Display ohne Kuehe, je Magen zwei Bilder, dazu das offene Geraet
    if (argc > 2 && String (argv[2]) == "feld")
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; p.look = 1; p.prepareToPlay (44100, 1470); Sound in (2, 44100 * 5); Random noise (3);   // Akkord mit Obertoenen und etwas Rauschen, alle 0,75 s
        { const float hz[] = { 55, 220, 261.6f, 329.6f, 493.9f }; for (int i = 0; i < in.getNumSamples(); ++i) { const int beat = i / 33075, at = i % 33075; const float t = (float) at / 44100, env = std::exp (-t * 9), shift = beat % 4 == 2 ? 1.189f : 1.0f; float x = 0; for (float f : hz) for (int n = 1; n < 14; ++n) x += std::sin (6.2832f * f * shift * (float) n * t) / (float) n * std::exp (-t * (float) n * 1.5f); x = x * env * 0.09f + (noise.nextFloat() - 0.5f) * 0.25f * std::exp (-t * 60); in.setSample (0, i, x); in.setSample (1, i, x); } }
        for (int r = 0; r < kRooms; ++r)
        {
            plain (r); P ("gulp", 0.5f); P ("digest", 0.55f); P ("belly", 0.6f); P ("chew", r == 0 ? 0.5f : 0.0f); p.motion = false; p.motionKnown = true; p.modOpen = r == 0; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<RumiEditor&> (*e);
            for (int i = 0; i < 100; ++i) { Sound b (2, 1470); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, i * 1470, 1470); h.ppq += 1470 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (33); if (i == 50 || i == 98) save (dir.getChildFile ("feld_" + String (r) + (i == 50 ? "a" : "b") + ".png"), fe.screen->createComponentSnapshot (fe.screen->getLocalBounds(), true, 1.5f)); }
            for (int k = 0; k < 2; ++k) { p.motion = k > 0; Image im (Image::ARGB, 2 * cowui::SW, 580, true); const double t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 40; ++i) { Graphics g (im); g.addTransform (AffineTransform::scale (2)); fe.screen->paint (g); } std::cout << kRoomNames[r] << (k ? " Kuh " : " Feld ") << String ((Time::getMillisecondCounterHiRes() - t0) / 40, 1) << " ms je Bild\n"; } p.motion = false;
            if (r == 0) save (dir.getChildFile ("offen.png"), e->createComponentSnapshot (e->getLocalBounds(), true, 1.5f)); p.modOpen = false;
        }
        return 0;
    }
    // "CowTests ordner film": nur Bilder ueber die Zeit, je Magen eine Sekunde Anschlaege, dann Stille
    if (argc > 2)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; p.look = 1; p.prepareToPlay (44100, 1470); const Sound in = plucks (44100, 12, 0.33, 1);
        for (int r = 0; r < kRooms; ++r)
        {
            plain (r); P ("gulp", 0.5f); P ("digest", 0.45f); P ("chew", r == 0 ? 0.5f : 0.0f); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<RumiEditor&> (*e); int shots = 0;
            for (int i = 0; i < 240; ++i)
            {
                Sound b (2, 1470); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, i * 1470, 1470); h.ppq += 1470 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (33);
                if (i % 24 == 12) { std::cout << kRoomNames[r] << " " << String (i / 30.0, 1) << " s: Hall " << String (Decibels::gainToDecibels (p.engine.wetLevel.load(), -100.0f), 1) << " dB\n"; save (dir.getChildFile (String ("film_") + String (r) + "_" + String (shots++) + ".png"), fe.screen->createComponentSnapshot (fe.screen->getLocalBounds(), true, 1.0f)); }
            }
        }
        return 0;
    }

    for (int r = 0; r < kRooms; ++r)
    {
        plain (r); const String n = kRoomNames[r]; const auto x = plucks (sr, 6, 0.5, 6); const double ref = level (x, sr, 1, 6); double lo = 99, hi = -99;
        for (float d : { 0.15f, 0.5f, 0.85f }) for (float b : { 0.1f, 0.6f, 1.0f }) { P ("digest", d); P ("belly", b); const double e = level (run (p, h, x, sr, 512), sr, 1, 6) - ref; std::cout << "      " << n << " digest " << d << " belly " << b << ": " << String (e, 1) << " dB\n"; lo = jmin (lo, e); hi = jmax (hi, e); } CHECK (lo > -14 && hi < 6, n << ": Pegel " << String (lo, 1) << " bis " << String (hi, 1) << " dB zum Eingang");
        plain (r); P ("digest", 0.4f); const auto y = run (p, h, burst (sr, 5), sr, 512); const double T = decaySeconds (0.4f, r), a = level (y, sr, 0.35, 0.45), b = level (y, sr, 0.35 + T * 0.5, 0.45 + T * 0.5), rt = 60 * T * 0.5 / jmax (0.1, a - b); CHECK (rt > T * 0.6 && rt < T * 1.45, n << ": Abklingzeit " << String (rt, 2) << " s, eingestellt " << String (T, 2) << " s");
        double corr = 0, l2 = 1.0e-12, r2 = 1.0e-12; for (int i = 14400; i < 48000; ++i) { corr += y.getSample (0, i) * y.getSample (1, i); l2 += std::pow (y.getSample (0, i), 2.0); r2 += std::pow (y.getSample (1, i), 2.0); } corr /= std::sqrt (l2 * r2); CHECK (std::abs (corr) < 0.45, n << ": schoen breit (Korrelation " << String (corr, 2) << ")");
        P ("mood", 0.1f); const double d0 = bright (run (p, h, burst (sr, 3), sr, 512), sr, 0.3, 1); P ("mood", 0.9f); const double d1 = bright (run (p, h, burst (sr, 3), sr, 512), sr, 0.3, 1); CHECK (d1 > d0 * 1.4, n << ": MOOD macht heller (" << String (d0, 3) << " nach " << String (d1, 3) << ")");
        plain (r); { const auto z = run (p, h, plucks (sr, 40, 0.5, 3), sr, 512, true, [&] (int k) { if (k == 0) P ("hold", 0); if (k == (int) (2.9 * sr / 512)) P ("hold", 1); }); const double early = level (z, sr, 4, 6), late = level (z, sr, 37, 39.5), b0 = bright (z, sr, 4, 6), b1 = bright (z, sr, 37, 39.5); CHECK (early > -45 && std::abs (late - early) < 1.0 && b1 > b0 * 0.85, n << ": HOLD steht nach 35 s (" << String (early, 1) << " dB, dann " << String (late, 1) << " dB)"); P ("hold", 0); }
        plain (r); P ("digest", 1); P ("belly", 1); P ("gas", 1); P ("mood", 1); { const auto z = run (p, h, plucks (sr, 60, 0.5, 60), sr, 512); CHECK (clean (z) && z.getMagnitude (0, z.getNumSamples()) < 1.6f, n << ": eine Minute voll aufgedreht, Spitze " << z.getMagnitude (0, z.getNumSamples())); }
    }
    // Extras: jedes veraendert den Klang deutlich
    { plain (0); const auto x = plucks (sr, 8, 0.5, 5); const auto base = run (p, h, x, sr, 512); for (auto* id : { "chew", "burp", "moo", "flick", "hiccup", "herd", "night" }) { P (id, 0.8f); const auto y = run (p, h, x, sr, 512); CHECK (diff (base, y, 0, 24000) > 0.03f && clean (y) && y.getMagnitude (0, y.getNumSamples()) < 1.6f, String (id).toUpperCase() << " wirkt"); P (id, 0); }
      {   // LOW CUT und HIGH CUT: Pegel unter 100 Hz und ueber 6 kHz, nur im Hall
          auto band = [&] (const Sound& z, bool top) { cow::Svf s; cow::Coef k; k.set (top ? 6000 : 100, sr, 0.7071); double e = 1.0e-12, lo, mid, hi; for (int i = 0; i < z.getNumSamples(); ++i) { s.tick (z.getSample (0, i), k, lo, mid, hi); const double q = top ? hi : lo; e += q * q; } return 10 * std::log10 (e / z.getNumSamples()); };
          const auto noise = burst (sr, 3); auto go = [&] (float lowCut, float highCut) { P ("lowcut", lowCut); P ("highcut", highCut); return run (p, h, noise, sr, 512); }; const auto off = go (0, 1), deep = go (0.7f, 1), dull = go (0, 0.2f), slim = go (1, 0);
          const double l = band (deep, false) - band (off, false), t = band (dull, true) - band (off, true); CHECK (l < -10 && std::abs (band (deep, true) - band (off, true)) < 1.5, "LOW CUT nimmt Baesse, laesst Hoehen: " << l << " dB"); CHECK (t < -10 && std::abs (band (dull, false) - band (off, false)) < 1.5, "HIGH CUT nimmt Hoehen, laesst Baesse: " << t << " dB"); CHECK (clean (slim) && clean (dull), "Schnitte sauber");
          {   // LEVEL: ganze Summe, Mitte aendert nichts, aus heisst Original, Presets lassen ihn stehen
              P ("lowcut", 0); P ("highcut", 1); const auto mid = run (p, h, x, sr, 512); auto loud = [&] (float v) { P ("level", v); const auto z = run (p, h, x, sr, 512); return Decibels::gainToDecibels (z.getRMSLevel (0, 0, z.getNumSamples()) / mid.getRMSLevel (0, 0, mid.getNumSamples())); };
              const float up = loud (0.75f), down = loud (0.25f); CHECK (std::abs (up - 6) < 0.05f && std::abs (down + 12) < 0.05f && std::abs (loud (0.5f)) < 0.01f, "LEVEL: " << up << " dB und " << down << " dB"); P ("level", 0.75f); P ("on", 0); CHECK (diff (run (p, h, x, sr, 512), x, 0, 0) < 1.0e-6f, "ON aus: auch LEVEL ist aus"); P ("on", 1);
              P ("level", 0.3f); p.loadPreset (3); p.randomise(); CHECK (std::abs (p.value ("level") - 0.3f) < 1.0e-6f, "Presets und RANDOM lassen LEVEL stehen"); plain (0); P ("level", 0.5f); P ("gulp", 1);
          }
          P ("gulp", 0); CHECK (diff (go (1, 0), noise, 0, 0) < 1.0e-6f, "Schnitte lassen das trockene Signal in Ruhe"); P ("gulp", 1);
          P ("lowcut", 0); P ("highcut", 1); const auto still = run (p, h, x, sr, 512), sweep = run (p, h, x, sr, 512, true, [&] (int k) { P ("lowcut", 0.5f - 0.5f * (float) std::cos (k * 0.05)); P ("highcut", 0.5f + 0.5f * (float) std::cos (k * 0.07)); }); CHECK (clean (sweep) && jump (sweep, 0) < jump (still, 0) * 1.3 + 0.01, "Schnitte drehen ohne Knacken (" << jump (sweep, 0) << ", still " << jump (still, 0) << ")"); P ("lowcut", 0); P ("highcut", 1); }
      P ("tip", 1); const auto y = run (p, h, x, sr, 512); CHECK (diff (base, y, 0, 100) > 0.03f, "Umkippen wirkt"); P ("tip", 0); }
    { plain (2); const auto base = run (p, h, plucks (sr, 4, 0.5, 4), sr, 512); int dead = 0; for (auto* id : { "gulp", "belly", "digest", "gas", "mood" }) { plain (2); P (id, 0.15f); dead += diff (base, run (p, h, plucks (sr, 4, 0.5, 4), sr, 512), 0, 0) < 0.01f; } CHECK (dead == 0, "Alle fuenf Hauptregler wirken"); }
    // Umschalten und Drehen ohne Knacken, geprueft an einem tiefen Dauerton
    { plain (0); const auto x = sine (sr, 12, 110, 0.35f); double still = 0; for (int r = 0; r < 4; ++r) { P ("room", (float) r); still = jmax (still, jump (run (p, h, x, sr, 128), 4800)); } const double sw = jump (run (p, h, x, sr, 128, true, [&] (int k) { if (k % 300 == 0) P ("room", (float) (k / 300 % 4)); if (k % 1100 == 500) P ("on", 0); if (k % 1100 == 650) P ("on", 1); if (k % 900 == 700) P ("hold", 1); if (k % 900 == 850) P ("hold", 0); }), 4800); P ("on", 1); P ("hold", 0);
      const double tn = jump (run (p, h, x, sr, 128, true, [&] (int k) { P ("belly", 0.5f + 0.4f * (float) std::sin (k * 0.01)); P ("digest", 0.5f + 0.3f * (float) std::sin (k * 0.017)); P ("gas", 0.5f + 0.4f * (float) std::sin (k * 0.013)); }), 4800); std::cout << "      Kruemmung: Stand " << still << ", Umschalten " << sw << ", Drehen " << tn << "\n"; CHECK (sw < still * 4 + 0.02 && tn < still * 4 + 0.02, "Umschalten und Drehen ohne Knacken"); }
    { plain (0); P ("gulp", 0); const auto x = plucks (sr, 2, 0.5, 2); CHECK (diff (x, run (p, h, x, sr, 512), 0, 0) < 1.0e-6f, "DRY/WET auf 0 ist das Original"); }

    common (p, h); { const File d = argc > 1 ? File (String (argv[1])) : File(); if (d != File()) d.createDirectory(); hoodTests (p, h, d); handTests (p, d); oldProjects (p); }

    {   // Was Apples auval mit der AU macht: jede Abtastrate, krumme Blockgroessen, Mono und Stereo, Regler im Lauf, Reset mittendrin, Zustand sichern
        RumiProcessor q; bool good = true, loud = true, kept = true; Random r (7); int layouts = 0; float top = 0;
        for (double rate : { 11025.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 }) for (int in : { 1, 2 }) for (int out : { 1, 2 }) for (int block : { 1, 64, 137, 512, 4096 })
        {
            AudioProcessor::BusesLayout l; l.inputBuses.add (in == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); l.outputBuses.add (out == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); if (! q.checkBusesLayoutSupported (l)) { good &= in != out; continue; } ++layouts; good &= q.setBusesLayout (l);
            q.setRateAndBufferSizeDetails (rate, block); q.prepareToPlay (rate, block); for (auto* a : q.getParameters()) a->setValueNotifyingHost (a->getDefaultValue()); q.loadPreset (0); q.setParam ("room", (float) (layouts % kRooms)); q.setParam ("gulp", 1); float m = 0; const int todo = block == 1 ? (int) (rate * 0.7) : jmax (8, (int) (rate * 0.7) / block); int64_t pos = 0;
            for (int i = 0; i < todo; ++i)
            {
                if (i == todo / 2) q.prepareToPlay (rate, block);
                if (i > todo / 2 && (block > 1 || i % 64 == 0)) for (auto* a : q.getParameters()) if (r.nextInt (6) == 0) a->setValueNotifyingHost (r.nextInt (3) == 0 ? r.nextFloat() : (float) r.nextInt (2));
                AudioBuffer<float> b (jmax (in, out), block); b.clear(); MidiBuffer mb; for (int k = 0; k < block; ++k, ++pos) { const double u = std::fmod ((double) pos / rate, 0.3); for (int c = 0; c < in; ++c) b.setSample (c, k, u < 0.05 ? 0.5f * (float) std::sin (u * 2765) : 0.0f); } q.processBlock (b, mb);
                for (int c = 0; c < out; ++c) for (int k = 0; k < block; ++k) { const float x = b.getSample (c, k); good &= std::isfinite (x) && std::abs (x) < 32; top = jmax (top, std::abs (x)); if (i < todo / 2) m = jmax (m, std::abs (x)); }
            }
            loud &= m > 0.005f;
        }
        CHECK (good && layouts >= 60, "AU: alle Abtastraten, Blockgroessen, Mono und Stereo liefern saubere Werte (" << layouts << ", hoechstens " << top << ")"); CHECK (loud, "AU: ueberall kommt Hall");
        for (int t = 0; t < 5; ++t) { for (auto* a : q.getParameters()) a->setValueNotifyingHost (r.nextFloat()); std::vector<float> v; for (auto* a : q.getParameters()) v.push_back (a->getValue()); MemoryBlock mb; q.getStateInformation (mb); RumiProcessor o; o.setStateInformation (mb.getData(), (int) mb.getSize()); for (size_t i = 0; i < v.size(); ++i) { auto* a = dynamic_cast<RangedAudioParameter*> (o.getParameters()[(int) i]); const float want = a->convertTo0to1 (a->convertFrom0to1 (v[i])); if (std::abs (a->getValue() - want) > 1e-4f) { kept = false; std::cout << "      " << a->paramID << " " << want << " " << a->getValue() << "\n"; } } }
        CHECK (kept, "AU: gesicherter Zustand kommt vollstaendig zurueck");
        std::set<int> ids; std::set<String> names; for (auto* a : q.getParameters()) { ids.insert (static_cast<AudioProcessorParameterWithID*> (a)->paramID.hashCode()); names.insert (a->getName (64)); } CHECK ((int) ids.size() == q.getParameters().size() && names.size() == ids.size(), "AU: jeder Parameter hat eine eigene Nummer und einen eigenen Namen (" << (int) ids.size() << ")");
    }
    {   // Monospur in Logic: die AU nimmt mono und gibt stereo aus, die VST3 bleibt wie sie war
        AudioProcessor::setTypeOfNextNewPlugin (AudioProcessor::wrapperType_AudioUnit); RumiProcessor a; AudioProcessor::setTypeOfNextNewPlugin (AudioProcessor::wrapperType_VST3); RumiProcessor v; AudioProcessor::setTypeOfNextNewPlugin (AudioProcessor::wrapperType_Undefined);
        AudioProcessor::BusesLayout l; l.inputBuses.add (AudioChannelSet::mono()); l.outputBuses.add (AudioChannelSet::stereo()); CHECK (a.checkBusesLayoutSupported (l) && ! v.checkBusesLayoutSupported (l), "AU: mono hinein, stereo heraus, nur in der AU");
        a.setBusesLayout (l); a.setRateAndBufferSizeDetails (48000, 256); a.prepareToPlay (48000, 256); a.setParam ("gulp", 1); double both = 0, apart = 0; bool dry = true; int64_t pos = 0;
        for (int i = 0; i < 400; ++i) { AudioBuffer<float> b (2, 256); MidiBuffer mb; for (int k = 0; k < 256; ++k, ++pos) { b.setSample (0, k, pos < 4800 ? 0.4f * (float) std::sin ((double) pos * 0.06) : 0.0f); b.setSample (1, k, 9.0f); } a.processBlock (b, mb); for (int k = 0; k < 256; ++k) { const double x = b.getSample (0, k), y = b.getSample (1, k); dry &= std::abs (x) < 4 && std::abs (y) < 4; both += x * x + y * y; apart += (x - y) * (x - y); } }
        CHECK (dry && both > 0.1 && apart > both * 0.3, "AU: der Hall ist auch auf einer Monospur breit (" << String (apart / both, 2) << ")");
    }

    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100;
        for (int r = 0; r < kRooms; ++r) { plain (r); P ("digest", r == 0 ? 0.35f : r == 1 ? 0.55f : 0.45f); Sound x (2, 4 * 48000); x.clear(); x.setSample (0, 100, 0.9f); x.setSample (1, 100, 0.9f); wav (dir.getChildFile (String ("ir_") + kRoomNames[r] + ".wav"), run (p, h, x, sr, 512), sr); }
        for (int pr : { 0, 8, 16, 24, 30, 37, 42, 45, 46, 49 }) { p.loadPreset (pr); P ("gulp", 0.5f); wav (dir.getChildFile (p.presetName + ".wav"), run (p, h, plucks (44100, 9, 0.5, 5), 44100, 512), 44100); }
        p.prepareToPlay (44100, 1470); h.ppq = 0; auto shot = [&] (const String& n, double seconds, std::function<void (RumiEditor&)> f = {}) { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<RumiEditor&> (*e); if (f) f (fe); if (seconds > 0) play (p, h, seconds); else MessageManager::getInstance()->runDispatchLoopUntil ((int) (-seconds * 1000)); save (dir.getChildFile (n), e->createComponentSnapshot (e->getLocalBounds(), true, 2.0f)); };
        p.look = 1; p.loadPreset (p.findPreset ("FRESH ORBIT")); shot ("metall.png", 1.2); p.look = 2; p.loadPreset (p.findPreset ("WARM TRACTOR SEAT")); shot ("holz.png", 1.2); p.look = 3; p.loadPreset (p.findPreset ("FRESH VHS FARM")); shot ("fell.png", 1.2); p.look = 1; p.loadPreset (p.findPreset ("FRESH TIN ROOF")); shot ("plate.png", 1.3);
        p.loadPreset (p.findPreset ("WARM CRATER")); shot ("liste.png", 0.2, [] (RumiEditor& e) { click (e.screen.get(), { 80, 20 }, { 80, 20 }); }); p.loadPreset (p.findPreset ("FRESH FEVER DREAM")); shot ("wild.png", 2.1); P ("hold", 1); shot ("hold.png", 0.6); P ("hold", 0); shot ("tip.png", 1.4, [] (RumiEditor& e) { click (e.screen.get(), { 600, 215 }, { 600, 215 }); }); p.loadPreset (p.findPreset ("FRESH ORBIT")); shot ("schlaf.png", -17);
        p.modOpen = true; p.loadPreset (p.findPreset ("FRESH ORBIT")); for (int i = 0; i < 5; ++i) P (("mod" + String (i + 1) + "Depth").toRawUTF8(), i % 2 ? -0.4f : 0.5f); P ("mod2Range", 2); P ("mod7On", 0); p.setParam (p.cellId (0, 3), 0.3f); shot ("mod.png", 1.5); shot ("mod_grid.png", 0.5, [] (RumiEditor& e) { for (int i = 0; i < e.getNumChildComponents(); ++i) if (e.getChildComponent (i)->getHeight() == cowui::MH && e.getChildComponent (i)->getWidth() == cowui::MW) for (auto* c : e.getChildComponent (i)->getChildren()) if (c->getWidth() == 230) click (c, { 200, 14 }, { 200, 14 }); }); shot ("map.png", 0.3, [&] (RumiEditor& e) { e.setMapping (6); });
        { std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& fe = static_cast<RumiEditor&> (*e); fe.setMapping (6); fe.assign (3, false); auto q = p.modSettings().slot[6]; CHECK (q.target == 3 && q.depth > 0.3f && fe.mapping < 0 && p.modOn (6), "MAP weist GAS zu"); p.clearMods(); CHECK (p.modSettings().slot[1].range == 1, "CLEAR stellt den Schieber auf 100 %"); std::function<Component* (Component&, const String&)> find = [&find] (Component& c, const String& name) -> Component* { for (auto* k : c.getChildren()) { if (k->getTitle() == name) return k; if (auto* z = find (*k, name)) return z; } return nullptr; };
          auto* nose = find (fe, "Stomach"); P ("room", 1); click (nose, { 58, 58 }, { 58, 58 }); CHECK (p.value ("room") == 2, "Drehschalter waehlt den naechsten Magen"); int silent = 0; std::function<void (Component&)> tips = [&] (Component& c) { for (auto* k : c.getChildren()) { if (auto* t = dynamic_cast<SettableTooltipClient*> (k)) if (t->getTooltip().isEmpty() && dynamic_cast<cowui::Press*> (k) != nullptr) { ++silent; std::cout << "ohne Hinweis: " << k->getTitle() << "\n"; } tips (*k); } }; tips (fe); CHECK (silent == 0, "Jeder Taster hat einen Hinweis");
          auto hov = [&] (float x, float y) { fe.probe = { x, y }; MessageManager::getInstance()->runDispatchLoopUntil (600); int n = 0; for (float v : fe.plain) n += v > 0.9f; return n; };
          CHECK (hov (5, 5) == 0, "Einfache Namen sind ohne Maus weg"); CHECK (hov (446, 540) == 1 && fe.plain[Belly] > 0.9f, "Einfacher Name unter der Maus"); CHECK (hov (194, 566) == 4, "Drehschalter zeigt alle vier Raeume"); CHECK (hov (832, 768) == 0 && hov (1024, 767) == 0 && hov (1124, 768) == 0, "CUT, DRY/WET und LEVEL ohne zweiten Namen"); fe.probe = { -1, -1 };
          click (fe.screen.get(), { (float) cowui::SW - 28, 276 }, { (float) cowui::SW - 28, 276 }); CHECK (! p.motion, "COWS schaltet"); p.setParam ("room", 0); click (fe.screen.get(), { 526, 164 }, { 526, 164 }); CHECK (p.value ("room") == 0, "Ohne Kuehe waehlt ein Klick keinen Magen"); { if (p.modOpen) fe.toggleDrawer(); const int w0 = fe.getWidth(), h0 = fe.getHeight(); fe.toggleDrawer(); CHECK (std::abs ((float) fe.getWidth() / (float) fe.getHeight() - 1710.0f / 938.0f) < 0.01f, "Schublade geht rechts auf"); fe.toggleDrawer(); CHECK (fe.getWidth() == w0 && fe.getHeight() == h0, "Schublade zu: alte Groesse"); } fe.setMotion (true); click (fe.screen.get(), { 526, 164 }, { 526, 164 }); CHECK (p.value ("room") == 1, "Magen in der Kuh waehlen"); fe.hold(); CHECK (p.value ("hold") > 0.5f, "HOLD IT IN schaltet"); click (nose, { 58, 58 }, { 58, 58 }); CHECK (p.value ("room") == 1, "Beim Halten bleibt der Magen"); fe.hold(); } p.modOpen = false;
    }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
