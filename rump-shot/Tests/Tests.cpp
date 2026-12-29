#include <iostream>
#include <set>
#include "Editor.h"
#include "Presets.h"
using namespace juce;
using namespace rump;
static int failures = 0;
#define CHECK(c, what) do { const bool passed_ = (c); std::cout << (passed_ ? "ok    " : "FEHLER ") << what << "\n"; if (! passed_) ++failures; } while (0)
using Sound = AudioBuffer<float>; using Events = std::vector<std::pair<int, MidiMessage>>;
static MidiMessage on (int n, float v = 1) { return MidiMessage::noteOn (1, n, v); }
static Sound run (RumpProcessor& p, double sr, double seconds, const Events& ev, int block = 256, bool prepare = true, std::function<void (int)> each = {})
{
    if (prepare) p.prepareToPlay (sr, block); const int n = (int) (sr * seconds); Sound out (2, n); int k = 0;
    for (int at = 0; at < n; at += block) { const int m = jmin (block, n - at); Sound b (2, m); b.clear(); MidiBuffer mb; for (auto& e : ev) if (e.first >= at && e.first < at + m) mb.addEvent (e.second, e.first - at); if (each) each (k++); p.processBlock (b, mb); for (int c = 0; c < 2; ++c) out.copyFrom (c, at, b, c, 0, m); }
    return out;
}
static float top (const Sound& a, int from = 0, int len = 1 << 30) { return from >= a.getNumSamples() ? 0 : a.getMagnitude (from, jmin (len, a.getNumSamples() - from)); }
static bool clean (const Sound& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; }
static float diff (const Sound& a, const Sound& b, int fa = 0, int fb = 0, int n = 1 << 30) { float m = 0; n = jmin (n, a.getNumSamples() - fa, b.getNumSamples() - fb); for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) m = jmax (m, std::abs (a.getSample (c, fa + i) - b.getSample (c, fb + i))); return m; }
static double dB (double x) { return 20 * std::log10 (x + 1e-12); }
static double loud (const Sound& a, double sr) { const int w = (int) (sr * .05); double s = 0, m = 0; for (int i = 0; i < a.getNumSamples(); ++i) { for (int c = 0; c < 2; ++c) { s += square ((double) a.getSample (c, i)); if (i >= w) s -= square ((double) a.getSample (c, i - w)); } m = jmax (m, s / w / 2); } return 10 * std::log10 (m + 1e-12); }
static double high (const Sound& a, double sr, double hz) { double s = 0, t = 0, z = 0; const double k = std::exp (-2 * kPi * hz / sr); for (int i = 0; i < a.getNumSamples(); ++i) { const double x = a.getSample (0, i); z = x + (z - x) * k; s += square (x - z); t += x * x; } return s / t; }
static void click (Component* c, Point<float> a, Point<float> b, bool drag = false)
{
    const auto src = Desktop::getInstance().getMainMouseSource(); auto ev = [&] (Point<float> p) { return MouseEvent (src, p, ModifierKeys (ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, c, c, Time(), a, Time(), 1, drag); };
    c->mouseDown (ev (a)); if (drag) c->mouseDrag (ev (b)); c->mouseUp (ev (b));
}

int main (int argc, char** argv)
{
    ScopedJuceInitialiser_GUI gui; auto keep = std::make_unique<RumpProcessor>(); auto& p = *keep; const double sr = 48000; auto P = [&] (const String& id, float v) { p.setParam (id, v); };
    auto plain = [&] { p.loadPreset (0); for (auto* k : { "clapVary", "rimVary", "snareVary", "drive", "room", "wide", "comp", "snap", "clapSpread", "clapLate", "rimLate", "snareLate" }) P (k, 0); P ("gate", 0); P ("hq", 0); P ("trim", 1); P ("level", .75f); }; auto solo = [&] (int h) { for (int i = 0; i < 3; ++i) P (RumpProcessor::id (i, "On"), i == h ? 1.0f : 0.0f); };

    // Tasten: C1 Clap, D1 Snare, E1 Rim, alle anderen alle drei
    {
        plain(); auto hits = [&] (int n) { int a[3]; for (int h = 0; h < 3; ++h) a[h] = p.hits[h].load(); run (p, sr, .1, { { 10, on (n) } }); int m = 0; for (int h = 0; h < 3; ++h) m |= (p.hits[h].load() - a[h]) << h; return m; };
        CHECK (hits (36) == 1 && hits (38) == 4 && hits (40) == 2, "C1 spielt nur den Clap, D1 die Snare, E1 das Rim"); bool all = true; for (int n = 0; n < 128; ++n) if (n != 36 && n != 38 && n != 40) all &= hits (n) == 7; CHECK (all, "Jede andere Taste spielt alle drei");
        const auto a = run (p, sr, .5, { { 100, on (36) } }); solo (0); const auto b = run (p, sr, .5, { { 100, on (60) } }); CHECK (diff (a, b) < 1e-6f, "Clap ueber C1 klingt wie der Clap allein"); CHECK (top (run (p, sr, .5, { { 100, on (38) } })) == 0, "Was schlaeft, bleibt auch auf seiner Taste still");
    }
    // Zeit
    CHECK (p.getLatencySamples() == kLatency, "Verzoegerung ist gemeldet (" << kLatency << " Samples)");
    { bool ok = true; for (int hq : { 0, 1 }) for (int h = 1; h < 3; ++h) for (int at : { 5000, 5117 }) { plain(); P ("hq", (float) hq); solo (h); const auto a = run (p, sr, .4, { { at, on (60) } }); int i = 0; while (i < a.getNumSamples() - 1 && std::abs (a.getSample (0, i)) < .02f) ++i; ok &= std::abs (i - at - kLatency) < 12; } CHECK (ok, "Schlag sitzt nach Abzug der Verzoegerung auf der Note, mit und ohne HQ"); }
    { float w = 0; plain(); P ("room", .5f); P ("wide", .4f); P ("comp", .4f); const Events e { { 5003, on (60) }, { 15011, on (36, .7f) }, { 15011, on (40, .5f) } }; const auto a = run (p, sr, 1, e, 64); for (int b : { 1, 37, 512, 4096 }) w = jmax (w, diff (a, run (p, sr, 1, e, b))); CHECK (w < 1e-6f, "Gleich bei 1 bis 4096 Samples Blockgroesse (" << w << ")"); }
    { plain(); P ("rimLate", .5f); solo (1); const auto a = run (p, sr, .5, { { 1000, on (60) } }); P ("rimLate", 0); const auto b = run (p, sr, .5, { { 1000, on (60) } }); CHECK (top (a, 0, 1000 + 1400) == 0 && top (a, 2400) > .1f && top (b, 0, 1200) > .1f, "LATE verschiebt um 30 ms"); }
    // Clap: die Menge
    { plain(); solo (0); P ("clapEngine", 1); P ("clapType", 7); P ("clapHands", 1); P ("clapSync", 0); const auto a = run (p, sr, 1, { { 1000, on (60) } }); CHECK (top (a, 1000, 240) > .1f && top (a, 1000 + 7000, 4000) > .05f, "CROWD: erste Hand auf der Note, andere bis 255 ms danach"); CHECK (handsAt (1, 16) == 32 && handsAt (0, 16) == 1 && handsAt (1, 9) == 8, "CROWD hat bis zu 32 Haende, sonst 8"); }
    // Alles wirkt
    {
        int dead = 0; String who; StringArray ids; for (int h = 0; h < 3; ++h) for (auto* k : { "Tune", "Decay", RumpProcessor::bodyId (h), RumpProcessor::edgeId (h), "Vary", "Late", "Level" }) ids.add (RumpProcessor::id (h, k)); for (auto* k : { "clapSpread", "snareCut", "snap", "drive", "comp", "room", "wide", "level", "clapEngine", "hq" }) ids.add (k);
        const Events e { { 1000, on (60) }, { 30000, on (60) } }; for (auto& k : ids) { plain(); const auto a = run (p, sr, 1.2, e); P (k, p.value (k) > .6f ? .2f : .95f); if (diff (a, run (p, sr, 1.2, e)) < (k == "hq" ? 1e-5f : .01f)) { ++dead; who << k << " "; } }
        for (auto* k : { "size", "gate" }) { plain(); P ("room", .7f); const auto a = run (p, sr, 1.2, e); P (k, 1); if (diff (a, run (p, sr, 1.2, e)) < .01f) { ++dead; who << k << " "; } } CHECK (dead == 0, "Jeder Regler wirkt " << who);
    }
    { plain(); solo (2); P ("snareType", 6); const double a = high (run (p, sr, .5, { { 0, on (60) } }), sr, 6000); P ("snareCut", .3f); const double b = high (run (p, sr, .5, { { 0, on (60) } }), sr, 6000); CHECK (b < a * .25, "HI CUT nimmt der Snare die Hoehen (" << a << " > " << b << ")"); }
    { plain(); solo (0); P ("clapEngine", 1); P ("clapHands", .7f); auto mono = [] (const Sound& a) { double s = 0, d = 0; for (int i = 0; i < a.getNumSamples(); ++i) { s += square (a.getSample (0, i) + a.getSample (1, i)); d += square (a.getSample (0, i) - a.getSample (1, i)); } return std::pair<double, double> (dB (std::sqrt (s)), d / s); }; const auto a = mono (run (p, sr, .6, { { 0, on (60) } })); P ("clapSpread", 1); const auto b = mono (run (p, sr, .6, { { 0, on (60) } })); CHECK (a.second < 1e-9 && b.second > .2 && std::abs (a.first - b.first) < 1.5, "SPREAD macht breit, in Mono fehlt nichts (" << a.first - b.first << " dB)"); }
    { plain(); P ("room", 1); P ("size", 1); auto a = run (p, sr, 12, { { 1000, on (60) } }); CHECK (top (a, 480000) == 0, "Klingt bis zur Stille aus"); }
    // Presets, RANDOM, Raten
    P ("hq", 0); P ("level", .75f); std::set<String> names; for (int i = 0; i < p.numPresets(); ++i) names.insert (p.presetTitle (i)); CHECK ((int) names.size() == p.numPresets() && p.numPresets() == numElementsInArray (kPresets), "Keine doppelten Presetnamen (" << p.numPresets() << ")");
    { double lo = 99, hi = -99; String l, h; int bad = 0; for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); const auto a = run (p, sr, 1, { { 1000, on (60) } }); bad += ! clean (a) || top (a) > 1; const double d = loud (a, sr); if (argc > 2) std::cout << "      " << p.presetName << " " << String (d, 1) << " Spitze " << String (top (a), 2) << " trim " << String (p.value ("trim"), 2) << "\n"; if (d < lo) { lo = d; l = p.presetName; } if (d > hi) { hi = d; h = p.presetName; } } CHECK (bad == 0 && hi - lo < 9, "Presets sauber und aehnlich laut: " << lo << " (" << l << ") bis " << hi << " (" << h << ")"); }
    { int bad = 0; for (int i = 0; i < 150; ++i) { P ("dice", (float) (i % kDice)); p.randomise(); const auto a = run (p, sr, 1, { { 1000, on (60) }, { 9000, on (60) }, { 9400, on (50) } }); bad += ! clean (a) || top (a) > 1 || top (a) < .1f; } CHECK (bad == 0, "150 mal gewuerfelt: sauber, hoerbar, nie ueber 0 dB (" << bad << ")"); }
    { p.loadPreset (4); Events e; for (int i = 0; i < 64; ++i) e.push_back ({ 1000 + i * 1500, on (60, .5f + .5f * (float) (i % 3) / 2) }); const auto a = run (p, sr, 3, e); CHECK (clean (a) && top (a) <= 1, "Schnelle Rolls bleiben sauber"); }
    for (double rate : { 44100.0, 96000.0, 192000.0 }) { double w = 0; for (int i = 0; i < 12; ++i) { p.loadPreset (i); for (int h = 0; h < 3; ++h) P (RumpProcessor::id (h, "Vary"), 0); const double a = loud (run (p, sr, .6, { { 0, on (60) } }), sr), b = loud (run (p, rate, .6, { { 0, on (60) } }, 333), rate); w = jmax (w, std::abs (a - b)); } CHECK (w < 2, "Samplerate " << rate << ": gleich laut bis auf " << w << " dB"); }
    // Ausgang, UNDO, Speichern, WAV
    { p.loadPreset (0); P ("level", .5f); p.loadPreset (3); p.randomise(); CHECK (std::abs (p.value ("level") - .5f) < 1e-5f, "Presets und RANDOM lassen LEVEL stehen"); P ("level", .75f); }
    { p.loadPreset (0); p.rest(); const float a = p.value ("snap"); P ("snap", .9f); p.settle(); p.loadPreset (5); p.settle(); const auto n = p.presetName; p.undo(); const bool one = std::abs (p.value ("snap") - .9f) < 1e-5f && p.presetName == "BA DUM MOO"; p.undo(); const bool two = std::abs (p.value ("snap") - a) < 1e-5f && ! p.canUndo(); p.undo (true); p.undo (true); CHECK (one && two && p.presetName == n && ! p.canRedo(), "UNDO und REDO"); }
    { p.loadPreset (4); P ("drive", .33f); p.dirty = true; p.look = 3; p.sizePercent = 115; MemoryBlock mb; p.getStateInformation (mb); const auto a = run (p, sr, .5, { { 10, on (60) } }); p.loadPreset (1); p.look = 1; p.sizePercent = 90; p.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (p.look == 3 && p.sizePercent == 115 && p.dirty && p.presetIndex == 4 && p.cow == -1 && diff (a, run (p, sr, .5, { { 10, on (60) } })) < 1e-5f, "Projekt speichern und laden (" << p.presetName << ")"); p.look = 1; p.sizePercent = 90; }
    { p.loadPreset (0); for (int h = 0; h < 3; ++h) P (RumpProcessor::id (h, "Vary"), 0); P ("hq", 1); p.prepareToPlay (sr, 256); const auto f = p.writeWav(); AudioFormatManager m; m.registerBasicFormats(); std::unique_ptr<AudioFormatReader> r (m.createReaderFor (f)); bool ok = r != nullptr && r->bitsPerSample == 24 && r->sampleRate == sr && r->numChannels == 2; float d = 9; if (ok) { Sound w (2, (int) r->lengthInSamples); r->read (&w, 0, w.getNumSamples(), 0, true, true); d = diff (run (p, sr, 1, { { 0, on (60) } }), w, kLatency, 0, jmin (w.getNumSamples() - 300, 20000)); } CHECK (ok && d < 1e-3f, "DRAG WAV: stereo, 24 Bit, beginnt ohne Pause, klingt wie das Plugin (Abweichung " << d << ")"); r.reset(); f.deleteFile(); }
    for (int hq : { 0, 1 }) { double w = 0; String who; for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); P ("hq", (float) hq); Events e; for (int k = 0; k < 16; ++k) e.push_back ({ k * 6000, on (60) }); p.prepareToPlay (sr, 256); const auto t = Time::getMillisecondCounterHiRes(); run (p, sr, 2, e, 256, false); const double q = (Time::getMillisecondCounterHiRes() - t) / 20; if (q > w) { w = q; who = p.presetName; } } std::cout << "      Rechenzeit bei 8 Schlaegen je Sekunde, " << (hq ? "mit HQ" : "ohne HQ") << ": hoechstens " << String (w, 1) << " % eines Kerns (" << who << ")\n"; }

    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; auto snap = [] (Component& e, float z) { return e.createComponentSnapshot (e.getLocalBounds(), true, z); }; auto save = [] (const File& f, const Image& i) { f.deleteFile(); FileOutputStream s (f); PNGImageFormat().writeImageToStream (i, s); };
        auto spin = [&] (double seconds, int hitAt) { const int steps = (int) (seconds * 40); for (int i = 0; i < steps; ++i) { Sound b (2, 1200); MidiBuffer m; if (i == steps - hitAt || i == 0) m.addEvent (on (60), 0); p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (25); } };
        auto shot = [&] (const String& n, int look, const String& preset, int hitAt, std::function<void (RumpEditor&)> f = {}, float z = 2) { p.look = look; p.cow = 1; P ("dice", 0); P ("hq", 1); for (int i = 0; i < p.numPresets(); ++i) if (p.presetTitle (i) == preset) p.loadPreset (i); p.prepareToPlay (48000, 1200); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RumpEditor&> (*e); spin (.6, hitAt); if (f) { f (he); MessageManager::getInstance()->runDispatchLoopUntil (120); } save (dir.getChildFile (n), snap (*e, z)); };
        shot ("metall.png", 1, "BA DUM MOO", 2); shot ("holz.png", 2, "STANDING OVATION", 3); shot ("fell.png", 3, "BIG HAIR COW", 1); shot ("liste.png", 1, "JUNGLE CALF", 9, [&] (RumpEditor& e) { click (e.screen.get(), { 540, 48 }, { 540, 48 }); }); shot ("typen.png", 1, "HOOF PARTY", 9, [&] (RumpEditor& e) { click (e.screen.get(), { 90, 155 }, { 90, 155 }); }); shot ("wellen.png", 1, "WAREHOUSE SLAP", 3, [&] (RumpEditor& e) { e.showCow (false); spin (.6, 3); });
        {
            p.look = 1; p.cow = 1; p.loadPreset (0); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& he = static_cast<RumpEditor&> (*e); auto* s = he.screen.get(); auto* dev = he.getChildComponent (0); auto wait = [] { MessageManager::getInstance()->runDispatchLoopUntil (100); }; wait();
            bool ok = true; for (auto& k : he.specs) { auto* c = dev->getComponentAt (roundToInt (k.x), roundToInt (k.y)); ok &= c != nullptr && c->getTitle() == k.mapName; const float v = p.value (k.id()); if (c) click (c, c->getLocalBounds().toFloat().getCentre(), c->getLocalBounds().toFloat().getCentre().translated (0, v > .5f ? 60.0f : -60.0f), true); if (approximatelyEqual (v, p.value (k.id()))) { ok = false; std::cout << k.id() << " bewegt sich nicht\n"; } } CHECK (ok, "Alle " << he.specs.size() << " Regler sitzen und drehen");
            p.loadPreset (0); for (int h = 0; h < 3; ++h) { const float q[3] = { 380, 1208, 794 }; auto* c = dev->getComponentAt ((int) q[h], 552); const bool b = p.on (RumpProcessor::id (h, "On")); click (c, { 5, 5 }, { 5, 5 }); ok &= p.on (RumpProcessor::id (h, "On")) != b; click (c, { 5, 5 }, { 5, 5 }); } CHECK (ok, "ON an allen dreien");
            click (s, { 120, 180 }, { 120, 180 }); CHECK (p.on ("clapEngine"), "HUMAN im Display"); click (s, { 90, 155 }, { 90, 155 }); click (s, { 60, 280 }, { 60, 280 }); CHECK (p.pick ("clapType") == 6, "Typ aus dem Menue"); const float l0 = p.value ("snareLate"); wait(); click (s, { 500, 335 }, { 560, 335 }, true); CHECK (p.value ("snareLate") > l0 + .05f, "Punkt in der Welle zieht LATE"); const float v0 = p.value ("rimLevel"); click (s, { 900, 335 }, { 900, 355 }, true); CHECK (p.value ("rimLevel") < v0 - .1f, "und LEVEL");
            const auto nm = p.presetName; click (s, { 472, 48 }, { 472, 48 }); CHECK (p.presetName != nm, "Pfeil blaettert"); click (s, { 540, 48 }, { 540, 48 }); click (s, { 100, 190 }, { 100, 190 }); click (s, { 520, 150 }, { 520, 150 }); CHECK (p.presetIndex == 20, "Preset aus der Liste (" << p.presetName << ")"); const auto t0 = Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) snap (*s, 1); std::cout << "      Ein Bild: " << String ((Time::getMillisecondCounterHiRes() - t0) / 20, 1) << " ms\n";
        }
    }
    {   // Was Apples auval mit der AU macht: jede Abtastrate, krumme Blockgroessen, Mono und Stereo, Regler an den Anschlaegen, Reset mittendrin, Zustand sichern
        auto own = std::make_unique<RumpProcessor>(); auto& q = *own; bool good = true, sound = true, kept = true; Random r (7);
        for (double rate : { 11025.0, 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 }) for (int ch : { 1, 2 }) for (int block : { 1, 64, 137, 512, 4096 })
        {
            RumpProcessor::BusesLayout l; l.outputBuses.add (ch == 1 ? AudioChannelSet::mono() : AudioChannelSet::stereo()); good &= q.setBusesLayout (l); q.setRateAndBufferSizeDetails (rate, block); q.prepareToPlay (rate, block); for (auto* a : q.getParameters()) a->setValueNotifyingHost (a->getDefaultValue()); q.loadPreset (0); float m = 0; const int todo = block == 1 ? 600 : jmax (8, (int) (rate / 8) / block);
            for (int i = 0; i < todo; ++i)
            {
                if (i == todo / 2) q.prepareToPlay (rate, block); if (i > todo / 2) for (auto* a : q.getParameters()) if (r.nextInt (6) == 0) a->setValueNotifyingHost (r.nextInt (3) == 0 ? r.nextFloat() : (float) r.nextInt (2)); Sound b (ch, block); b.clear(); MidiBuffer mb; if (i % jmax (1, todo / 4) == 0) mb.addEvent (on (36 + i % 12), r.nextInt (block)); q.processBlock (b, mb);
                for (int c = 0; c < ch; ++c) for (int k = 0; k < block; ++k) { const float x = b.getSample (c, k); good &= std::isfinite (x) && std::abs (x) <= 1; if (i < todo / 2) m = jmax (m, std::abs (x)); }
            }
            sound &= m > .005f;
        }
        CHECK (good, "AU: alle Abtastraten, Blockgroessen, Mono und Stereo liefern saubere Werte"); CHECK (sound, "AU: ueberall kommt Ton");
        for (int t = 0; t < 5; ++t) { for (auto* a : q.getParameters()) a->setValueNotifyingHost (r.nextFloat()); std::vector<float> v; for (auto* a : q.getParameters()) v.push_back (dynamic_cast<AudioParameterBool*> (a) ? std::round (a->getValue()) : a->getValue()); MemoryBlock mb; q.getStateInformation (mb); auto o = std::make_unique<RumpProcessor>(); o->setStateInformation (mb.getData(), (int) mb.getSize()); for (size_t i = 0; i < v.size(); ++i) kept &= std::abs (o->getParameters()[(int) i]->getValue() - v[i]) < 1e-4f; }
        CHECK (kept, "AU: gesicherter Zustand kommt vollstaendig zurueck"); std::set<int> ids; for (auto* a : q.getParameters()) ids.insert (static_cast<AudioProcessorParameterWithID*> (a)->paramID.hashCode()); CHECK ((int) ids.size() == q.getParameters().size(), "AU: jeder Parameter hat eine eigene Nummer");
    }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
