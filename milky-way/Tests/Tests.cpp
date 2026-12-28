#include <iostream>
#include <set>
#include "Clean2x.h"
#include "Editor.h"
#include "Stage.h"
using namespace juce;
using namespace milky;
static int failures = 0;
#define CHECK(c, what) do { const bool passed_ = (c); std::cout << (passed_ ? "ok    " : "FEHLER ") << what << "\n"; if (! passed_) ++failures; } while (0)
using Sound = AudioBuffer<float>;
struct Host : AudioPlayHead { double ppq = 0, bpm = 120; bool play = true; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; } };
struct Note { int n; double from, to; float vel = 0.8f; };
static MidiBuffer score (double sr, std::vector<Note> v) { MidiBuffer m; for (auto& q : v) { m.addEvent (MidiMessage::noteOn (1, q.n, q.vel), (int) (q.from * sr)); m.addEvent (MidiMessage::noteOff (1, q.n), (int) (q.to * sr)); } return m; }
static Sound run (MilkProcessor& p, Host& h, double sr, double seconds, const MidiBuffer& notes, int block = 256, bool prepare = true, std::function<void (double)> each = {})
{
    p.setPlayHead (&h); if (prepare) p.prepareToPlay (sr, block); const int total = (int) (sr * seconds), ch = p.getMainBusNumOutputChannels(); Sound out (ch, total);
    for (int at = 0; at < total; at += block) { const int n = jmin (block, total - at); Sound b (ch, n); MidiBuffer m; m.addEvents (notes, at, n, -at); h.ppq = at / sr * h.bpm / 60; if (each) each (at / sr); p.processBlock (b, m); for (int c = 0; c < ch; ++c) out.copyFrom (c, at, b, c, 0, n); }
    return out;
}
static bool clean (const Sound& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return a.getMagnitude (0, a.getNumSamples()) <= 1.0f; }
static double toDb (double v) { return 20 * std::log10 (jmax (v, 1.0e-9)); }
static double rms (const Sound& a, double from, double seconds, double sr) { return a.getRMSLevel (0, (int) (from * sr), jmin ((int) (seconds * sr), a.getNumSamples() - (int) (from * sr))); }
static float diff (const Sound& a, const Sound& b) { float d = 0; for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < jmin (a.getNumSamples(), b.getNumSamples()); ++i) d = jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; }
// Anteil einer Frequenz (Goertzel mit Hann-Fenster)
static double tone (const Sound& a, double sr, int from, int n, double hz) { double re = 0, im = 0; for (int i = 0; i < n; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * MathConstants<double>::pi * i / n), x = a.getSample (0, from + i) * w, p = 2 * MathConstants<double>::pi * hz * i / sr; re += x * std::cos (p); im += x * std::sin (p); } return std::sqrt (re * re + im * im) / n * 4; }
static double centsOff (const Sound& a, double sr, int from, int n, double hz) { double best = -1, at = 0; for (double c = -90; c <= 90; c += 3) { const double t = tone (a, sr, from, n, hz * std::pow (2.0, c / 1200)); if (t > best) { best = t; at = c; } } return at; }
static void wav (const File& f, const Sound& s, double sr) { f.deleteFile(); if (auto o = f.createOutputStream()) { WavAudioFormat w; if (auto* wr = w.createWriterFor (o.get(), sr, (unsigned) s.getNumChannels(), 24, {}, 0)) { o.release(); wr->writeFromAudioSampleBuffer (s, 0, s.getNumSamples()); delete wr; } } }
static void click (Component* c, Point<float> a, bool up = true) { const auto src = Desktop::getInstance().getMainMouseSource(); MouseEvent e (src, a, ModifierKeys (ModifierKeys::leftButtonModifier), 0, 0, 0, 0, 0, c, c, Time(), a, Time(), 1, false); c->mouseDown (e); if (up) c->mouseUp (e); }
static void plain (MilkProcessor& p, int mode) { p.clearMods(); p.setParam ("mode", (float) mode); const float v[kParams] = { .7f, .3f, 0, .4f, .1f, .25f, .25f, .5f, .2f, .3f, 0, 0, 0, 0, 0, .75f, 0 }; for (int k = 0; k < kParams; ++k) p.setParam (MilkProcessor::pid (k), v[k]); p.setParam ("hold", 0); p.setParam ("say", 0); p.setParam ("on", 1); }

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; MilkProcessor p; Host h; const double sr = 48000; auto at = [] (const char* name) { static MilkProcessor q; const int i = q.findPreset (name); jassert (q.presetTitle (i) == name); return i; }; const char* names[] = { "BODY", "STRING", "CHORD", "OMEN" };
    if (argc > 1 && String (argv[1]) == "pegel")   // Lautheit und Spitze je Preset, zum Vergleich zweier Fassungen
    {
        for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); const auto y = run (p, h, 44100, 3.6, score (44100, { { 45, 0, 3.4 }, { 52, 0, 3.4 }, { 60, 0, 3.4 }, { 64, 0, 3.4 } }), 512); std::cout << "x " << toDb (rms (y, 0.1, 3.4, 44100)) << " " << y.getMagnitude (0, y.getNumSamples()) << " " << p.presetName.replaceCharacter (' ', '_') << "\n"; } return 0;
    }
    // Lautheit mit Ohrkurve: Tiefen zaehlen weniger, Hoehen etwas mehr
    auto loud = [] (const Sound& y, double from, double seconds, double rate) { const float ka = (float) (1 - std::exp (-6.2831853 * 70 / rate)), kb = (float) (1 - std::exp (-6.2831853 * 1500 / rate)); double e = 0; int m = 0; for (int c = 0; c < 2; ++c) { float u = 0, w = 0; for (int i = 0; i < jmin (y.getNumSamples(), (int) ((from + seconds) * rate)); ++i) { const float x = y.getSample (c, i), q = x - (u += (x - u) * ka), h = q - (w += (q - w) * kb), z = q + 0.58f * h; if (i >= (int) (from * rate)) { e += z * z; ++m; } } } return 10 * std::log10 (e / m + 1.0e-12); };
    if (argc > 1 && String (argv[1]) == "autogain")   // jede Zeile: Lautheit ohne und mit AUTO GAIN, die Korrektur, ob die Warnlampe kam
    {
        const auto s = score (44100, { { 45, 0, 4.5 }, { 52, 0, 4.5 }, { 60, 0, 4.5 }, { 64, 0, 4.5 } }); auto line = [&] (const String& kind, const String& name) { double v[2]; bool red[2]; float peak = 0; for (int k = 0; k < 2; ++k) { p.setParam ("auto", (float) k); p.core.shown.tooLoud = false; const auto y = run (p, h, 44100, 4.5, s, 512); v[k] = loud (y, 1, 3.4, 44100); red[k] = p.core.shown.tooLoud; peak = y.getMagnitude (0, y.getNumSamples()); } std::cout << kind << " " << v[0] << " " << v[1] << " " << p.core.shown.autoDb.load() << " " << red[0] << red[1] << " " << peak << " " << name.replaceCharacter (' ', '_') << "\n"; };
        for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); line ("preset", p.presetName); }
        p.random.setSeed (5); for (int i = 0; i < 60; ++i) { p.randomise(); line ("random", p.presetName); }
        for (int m = 0; m < kModes; ++m) for (int k = 0; k < Level; ++k) for (float v : { 0.0f, 0.5f, 1.0f }) { if (k == Attack || k == Release) continue; plain (p, m); p.setParam (MilkProcessor::pid (k), v); line ("regler", String (names[m]) + " " + MilkProcessor::own()[k] + " " + String (v, 1)); }
        return 0;
    }
    if (argc > 2 && String (argv[1]) == "proben")   // jedes Preset mit derselben Phrase als Rohdaten (float, stereo, 44100), um aehnliche zu finden
    {
        FileOutputStream o ((File (argv[2]))); for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); const auto y = run (p, h, 44100, 6, score (44100, { { 45, 0, 4 }, { 57, 0, 4 }, { 64, 0, 4 }, { 72, 1.5, 2.2 } }), 512); for (int c = 0; c < 2; ++c) o.write (y.getReadPointer (c), (size_t) y.getNumSamples() * 4); } return 0;
    }
    if (argc > 1 && String (argv[1]) == "trim")   // Lautheit angleichen: gibt die Zeile fuer Source/Trim.h aus
    {
        String t; for (int i = 0; i < p.numPresets(); ++i) { p.loadPreset (i); p.setParam ("level", 0.75f); const auto y = run (p, h, 44100, 3.6, score (44100, { { 45, 0, 3.4 }, { 52, 0, 3.4 }, { 60, 0, 3.4 }, { 64, 0, 3.4 } }), 512); const double d = toDb (rms (y, 0.4, 3, 44100)); t << i << ":" << roundToInt (jlimit (45.0, 95.0, 75 * std::sqrt (std::pow (10.0, (-18.5 - d) / 20)))) << (i % 30 == 29 ? ",\n" : ","); } std::cout << t; return 0;
    }
    const bool onlyPictures = argc > 3;
    if (! onlyPictures)
    {
    CHECK (run (p, h, sr, 1, {}).getMagnitude (0, 48000) < 1.0e-6f, "Ohne Tasten Stille");
    for (int m = 0; m < kModes; ++m)
    {
        plain (p, m); String t; bool ok = true; for (int n : { 36, 48, 60, 72, 84 }) { const auto y = run (p, h, sr, 2.5, score (sr, { { n, 0, 2 } })); const double d = toDb (rms (y, 1, 0.9, sr)); ok = ok && clean (y) && d > -34 && d < -12; t << String (d, 1) << " "; } CHECK (ok, names[m] << " klingt ueber fuenf Oktaven: " << t << "dB");
        const auto y = run (p, h, sr, 3, score (sr, { { 57, 0, 2.8 } })); const double c = centsOff (y, sr, 48000, 72000, m == Chord ? 110 : 220); CHECK (std::abs (c) <= 24, names[m] << " gestimmt, A3 daneben um " << c << " Cent");
        for (int k : { Bow, Blow, Strike }) { plain (p, m); for (int q : { Bow, Blow, Strike }) p.setParam (MilkProcessor::pid (q), q == k ? 0.8f : 0.0f); const auto z = run (p, h, sr, 1.5, score (sr, { { 50, 0, 1.4 } })); CHECK (clean (z) && toDb (rms (z, 0, 1.4, sr)) > -42, "   nur " << MilkProcessor::own()[k] << ": " << toDb (rms (z, 0, 1.4, sr)) << " dB, Spitze " << z.getMagnitude (0, z.getNumSamples())); }
    }
    { int dead = 0; String who; for (int m = 0; m < kModes; ++m) for (int k = 0; k < kParams; ++k) { plain (p, m); p.setParam ("strike", 0.5f); const auto s = score (sr, { { 45, 0, .8 }, { 52, 0.1, .8 } }); const auto a = run (p, h, sr, 1.4, s); const auto id = MilkProcessor::pid (k); p.setParam (id, k == Tune ? 5.0f : p.value (id) > 0.5f ? 0.1f : 0.9f); if (diff (a, run (p, h, sr, 1.4, s)) < 0.004f && ! (m == Omen && k == Damp)) { ++dead; who << names[m] << " " << MilkProcessor::own()[k] << ", "; } } CHECK (dead == 0, "Jeder Regler wirkt in jedem Modus " << who); }
    { plain (p, Body); const auto a = run (p, h, sr, 6, score (sr, { { 45, 0, 1 }, { 52, 0, 1 }, { 57, 0, 1 } })); CHECK (rms (a, 5, 1, sr) < 0.0005, "Losgelassen klingt es aus (" << toDb (rms (a, 5, 1, sr)) << " dB)"); p.setParam ("hold", 1); const auto b = run (p, h, sr, 6, score (sr, { { 45, 0, 1 }, { 52, 0, 1 } })); CHECK (rms (b, 5, 1, sr) > 0.02, "HOLD laesst die Toene stehen"); p.setParam ("hold", 0); const auto c = run (p, h, sr, 5, {}, 256, false); CHECK (rms (c, 4, 1, sr) < 0.0005, "HOLD aus laesst sie los"); }
    { plain (p, Body); p.setParam ("hold", 1); const auto a = run (p, h, sr, 6, score (sr, { { 45, 0, .3 }, { 45, 1, 1.3 } })); CHECK (rms (a, 5, 1, sr) < 0.0005, "HOLD: nochmal antippen laesst den Ton los"); p.setParam ("hold", 0); }
    { plain (p, Body); std::vector<Note> v; for (int i = 0; i < 24; ++i) v.push_back ({ 36 + i * 2, i * 0.1, i * 0.1 + 1.5 }); const auto y = run (p, h, sr, 5, score (sr, v)); CHECK (clean (y), "24 Noten auf 8 Stimmen, sauber"); p.setParam ("release", 0); const auto z = run (p, h, sr, 5.5, score (sr, v)); CHECK (rms (z, 5.2, .3, sr) < 0.002, "Kein Ton bleibt haengen"); }
    { plain (p, Body); const auto s = score (sr, { { 45, 0, 5 }, { 52, 0, 5 } }); const auto a = run (p, h, sr, 5, s); p.setParam ("moo", 1); const auto b = run (p, h, sr, 5, s); CHECK (diff (a, b) > 0.05f && std::abs (toDb (rms (a, 1, 4, sr)) - toDb (rms (b, 1, 4, sr))) < 6, "MOO veraendert den Klang, nicht die Lautstaerke (" << toDb (rms (a, 1, 4, sr)) << " / " << toDb (rms (b, 1, 4, sr)) << ")");
      auto bright = [&] (const Sound& y, double at) { double hi = 0, lo = 0; for (double f = 110; f < 1500; f += 55) { const double t = tone (y, sr, (int) (at * sr), 9600, f); (f > 450 ? hi : lo) += t * t; } return hi / lo; }; CHECK (bright (b, 3.2) > 1.5 * bright (b, 0.3), "Das Maul geht auf: M wird zu AH (" << bright (b, 0.3) << " -> " << bright (b, 3.2) << ")"); }
    { plain (p, Body); bool pressed = false; const auto y = run (p, h, sr, 4, {}, 256, true, [&] (double t) { const bool want = t > 0.2 && t < 0.6; if (want != pressed) p.setParam ("say", (pressed = want) ? 1.0f : 0.0f); }); CHECK (rms (y, .5, 1, sr) > 0.01 && rms (y, 3.6, .4, sr) < 0.003, "SAY MOO muht auch ohne Tasten und hoert wieder auf"); }
    { plain (p, Body); const auto s = score (sr, { { 45, 0, 3 } }); auto side = [&] (const Sound& y) { double a = 0, b = 0; for (int i = 48000; i < y.getNumSamples(); ++i) { const double l = y.getSample (0, i), r = y.getSample (1, i); a += (l - r) * (l - r); b += (l + r) * (l + r); } return std::sqrt (a / b); }; const double a = side (run (p, h, sr, 3, s)); p.setParam ("herd", 1); const double b = side (run (p, h, sr, 3, s)); CHECK (b > a * 1.3 && b < 1.5, "HERD macht breit (" << a << " -> " << b << ")"); }
    { plain (p, Body); const auto s = score (sr, { { 45, 0, 3 } }); const double a = tone (run (p, h, sr, 3, s), sr, 48000, 48000, 55 * 1.0); p.setParam ("bull", 1); const double b = tone (run (p, h, sr, 3, s), sr, 48000, 48000, 110 / 2.0 * (45 > 47 ? 1 : 2)); CHECK (b > 0.05 && b > a, "BULL legt den tiefen Ton darunter"); }
    { plain (p, Body); MidiBuffer m; m.addEvent (MidiMessage::pitchWheel (1, 16383), 0); m.addEvents (score (sr, { { 55, 0.01, 3 } }), 0, -1, 0); const double c = centsOff (run (p, h, sr, 3, m), sr, 48000, 72000, 220); CHECK (std::abs (c) < 24, "Pitchbend: G3 plus zwei Halbtoene ist A3 (" << c << " Cent)"); }
    { bool ok = true; plain (p, Body); p.setParam ("herd", .6f); const auto y = run (p, h, sr, 8, score (sr, { { 45, 0, 7.5 }, { 52, 0, 7.5 }, { 60, 0, 7.5 } }), 256, true, [&] (double t) { p.setParam ("mode", (float) ((int) (t * 2) % 4)); }); ok = clean (y); CHECK (ok && rms (y, 7, .4, sr) > 0.01, "Umschalten im laufenden Ton"); }

    {   // Saettigung: was neben den Obertoenen liegt, ist Aliasing
        clean2x::HalfBand<31> hb; clean2x::Tanh sat; const int n = 8000, k0 = 877; std::vector<double> y (n); for (int i = 0; i < 2 * n; ++i) { const float v = hb.process ((float) (0.6 * std::sin (2 * MathConstants<double>::pi * k0 * i / n)), [&] (float x) { return sat (x * 2.2f); }); if (i >= n) y[(size_t) (i - n)] = v; }
        double in = 0, out = 0; for (int k = 1; k < 3900; ++k) { double re = 0, im = 0; for (int i = 0; i < n; ++i) { const double w = 2 * MathConstants<double>::pi * (double) k * i / n; re += y[(size_t) i] * std::cos (w); im += y[(size_t) i] * std::sin (w); } (k % k0 ? out : in) += re * re + im * im; } const double a = 10 * std::log10 (out / in); CHECK (a < -45, "Saettigung sauber, Aliasing bei " << a << " dB");
    }
    // Technik
    for (double rate : { 22050.0, 44100.0, 88200.0, 96000.0, 192000.0 }) { p.loadPreset (0); const auto y = run (p, h, rate, 2, score (rate, { { 45, 0, 1.8 }, { 57, 0, 1.8 } }), 333); CHECK (clean (y) && rms (y, 1, .8, rate) > 0.01, "Samplerate " << rate << ", Latenz " << p.getLatencySamples()); }
    for (int pr : { 0, at ("BREATHY CREAM"), at ("LOST THUNDER"), at ("HEAVY PUDDLE") }) { p.loadPreset (pr); p.setParam ("mod1Depth", 0.5f); const auto s = score (sr, { { 45, 0.013, 2 }, { 57, 0.5, 2 } }); const auto a = run (p, h, sr, 3, s, 64), b = run (p, h, sr, 3, s, 1024), c = run (p, h, sr, 3, s, 480); CHECK (diff (a, b) < 2.0e-3f && diff (a, c) < 2.0e-3f, "Gleich bei 64, 480 und 1024 Samples, " << p.presetName << " (" << diff (a, b) << ", " << diff (a, c) << ")"); } p.clearMods();
    { p.loadPreset (at ("PLAIN MONKS")); auto l = p.getBusesLayout(); l.outputBuses.getReference (0) = AudioChannelSet::mono(); const bool ok = p.setBusesLayout (l); const auto y = run (p, h, sr, 1, score (sr, { { 45, 0, 1 } })); CHECK (ok && clean (y) && rms (y, .5, .5, sr) > 0.003, "Mono laeuft"); l.outputBuses.getReference (0) = AudioChannelSet::stereo(); p.setBusesLayout (l); }
    { p.loadPreset (at ("BRIGHT SITAR")); p.setParam ("mod2Depth", 0.6f); p.setParam ("moo", .33f); p.look = 3; p.dirty = true; MemoryBlock mb; p.getStateInformation (mb); const auto s = score (sr, { { 45, 0, 1 } }); const auto x = run (p, h, sr, 2, s); p.loadPreset (3); p.look = 1; p.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (p.look == 3 && p.dirty && p.presetName == "BRIGHT SITAR" && p.presetIndex == at ("BRIGHT SITAR") && diff (x, run (p, h, sr, 2, s)) < 1.0e-5f, "Projekt speichern und laden"); p.clearMods(); p.look = 1; }
    {   // AUTO GAIN und MASTER
        auto chord = [&] (std::vector<int> n, float vel, double to) { std::vector<Note> v; for (int q : n) v.push_back ({ q, 0, to, vel }); return score (sr, v); };
        double low = 99, high = -99, lowOff = 99, highOff = -99; p.random.setSeed (11); for (int i = 0; i < 25; ++i) { p.randomise(); p.setParam ("auto", 0); const double a = loud (run (p, h, sr, 4, chord ({ 45, 52, 60, 64 }, .8f, 4)), 1, 2.9, sr); p.setParam ("auto", 1); const double b = loud (run (p, h, sr, 4, chord ({ 45, 52, 60, 64 }, .8f, 4)), 1, 2.9, sr); low = jmin (low, b); high = jmax (high, b); lowOff = jmin (lowOff, a); highOff = jmax (highOff, a); }
        CHECK (high - low < 6.5 && high - low < 0.7 * (highOff - lowOff), "AUTO GAIN: 25 mal RANDOM liegt in " << high - low << " statt " << highOff - lowOff << " dB");
        p.loadPreset (0); const double soft = loud (run (p, h, sr, 6, chord ({ 45, 52, 60 }, .15f, 6)), 3, 2.9, sr), hard = loud (run (p, h, sr, 6, chord ({ 45, 52, 60 }, 1, 6)), 3, 2.9, sr); p.setParam ("auto", 0); const double soft0 = loud (run (p, h, sr, 6, chord ({ 45, 52, 60 }, .15f, 6)), 3, 2.9, sr), hard0 = loud (run (p, h, sr, 6, chord ({ 45, 52, 60 }, 1, 6)), 3, 2.9, sr);
        CHECK (hard - soft > 0.7 * (hard0 - soft0) && hard - soft > 2, "   Anschlagstaerke bleibt: " << hard - soft << " dB, ohne " << hard0 - soft0); p.setParam ("auto", 1);
        const double one = loud (run (p, h, sr, 6, chord ({ 57 }, .8f, 6)), 3, 2.9, sr), six = loud (run (p, h, sr, 6, chord ({ 45, 52, 57, 60, 64, 69 }, .8f, 6)), 3, 2.9, sr); CHECK (six - one > 4, "   sechs Toene lauter als einer: " << six - one << " dB");
        p.loadPreset (at ("PLAIN HARP")); const auto y = run (p, h, sr, 8, chord ({ 45, 57, 64 }, .8f, 8)); p.setParam ("auto", 0); const auto z = run (p, h, sr, 8, chord ({ 45, 57, 64 }, .8f, 8)); const double fall = loud (y, .3, .7, sr) - loud (y, 7, .9, sr), fall0 = loud (z, .3, .7, sr) - loud (z, 7, .9, sr); CHECK (std::abs (fall - fall0) < 1.5, "   Ausklingendes wird nicht hochgezogen: faellt " << fall << " dB, ohne " << fall0); p.setParam ("auto", 1);
        p.loadPreset (0); float lo = 99, hi = -99; run (p, h, sr, 12, chord ({ 45, 52, 60, 64 }, .8f, 12), 256, true, [&] (double t) { if (t > 4) { const float d = p.core.shown.autoDb; lo = jmin (lo, d); hi = jmax (hi, d); } }); CHECK (hi - lo < 1.5f, "   steht im gehaltenen Akkord ruhig: " << hi - lo << " dB");
        p.setParam ("auto", 0); const auto s = chord ({ 45, 52 }, .8f, 2); const double zero = loud (run (p, h, sr, 2, s), 1, .9, sr); p.setParam ("master", .5f); const double less = loud (run (p, h, sr, 2, s), 1, .9, sr); p.loadPreset (3); p.randomise(); CHECK (std::abs (zero - less - 8.5) < 0.6 && std::abs (p.value ("master") - .5f) < 1.0e-4f && p.value ("auto") < .5f, "MASTER: " << less - zero << " dB, Presets und RANDOM lassen MASTER und AUTO GAIN stehen"); p.setParam ("master", 0); CHECK (run (p, h, sr, 2, s).getMagnitude (48000, 40000) < 1.0e-4f, "MASTER ganz links ist still"); p.setParam ("master", .75f); p.setParam ("auto", 1);
        p.loadPreset (2); MemoryBlock mb; p.getStateInformation (mb); auto xml = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); for (const char* id : { "auto", "master" }) if (auto* c = xml->getChildByAttribute ("id", id)) xml->removeChildElement (c, true); MemoryBlock old; AudioProcessor::copyXmlToBinary (*xml, old); p.setParam ("master", .2f); p.setStateInformation (old.getData(), (int) old.getSize()); CHECK (p.value ("auto") < .5f && std::abs (p.value ("master") - .75f) < 1.0e-4f, "Projekt von vor 1.2: AUTO GAIN aus, MASTER 0 dB"); p.setParam ("auto", 1);
    }
    {   // Projekt mit einem Preset, das es nicht mehr gibt: Regler und Name bleiben
        p.loadPreset (5); p.setParam ("shape", .81f); p.presetName = "TIPSY MONSOON"; p.presetIndex = 317; MemoryBlock mb; p.getStateInformation (mb); const auto s = score (sr, { { 45, 0, 1 } }); const auto x = run (p, h, sr, 2, s); p.loadPreset (0); p.setStateInformation (mb.getData(), (int) mb.getSize());
        CHECK (p.presetName == "TIPSY MONSOON" && p.presetIndex == 0 && diff (x, run (p, h, sr, 2, s)) < 1.0e-5f, "Altes Projekt mit entferntem Preset klingt gleich");
    }
    {
        std::set<String> titles, states; int broken = 0; double low = 99, high = -99; String lowName, highName, who; for (int i = 0; i < p.numPresets(); ++i) { titles.insert (p.presetTitle (i)); p.loadPreset (i); String s; for (auto* q : p.getParameters()) s << String (q->getValue(), 3) << ","; states.insert (s); const auto y = run (p, h, 44100, 3, score (44100, { { 45, 0, 2.6 }, { 52, 0, 2.6 }, { 60, 0, 2.6 }, { 64, 0, 2.6 } }), 512); if (! clean (y)) { ++broken; who << p.presetName << ", "; } const double d = toDb (rms (y, 1, 1.6, 44100)); if (d < low) { low = d; lowName = p.presetName; } if (d > high) { high = d; highName = p.presetName; } }
        CHECK ((int) titles.size() == p.numPresets() && (int) states.size() == p.numPresets(), "Lauter verschiedene Presets (" << (int) titles.size() << ", " << (int) states.size() << ")"); CHECK (broken == 0, "Alle Presets sauber " << who); CHECK (low > -30 && high < -8, "Lautheit der Presets " << low << " dB (" << lowName << ") bis " << high << " dB (" << highName << ")");
    }
    { int bad = 0; for (int i = 0; i < 50; ++i) { p.randomise(); p.randomiseMods(); const auto y = run (p, h, sr, 2.5, score (sr, { { 41, 0, 2.5 }, { 57, 0, 2.5 }, { 64, 0, 2.5 } })); bad += ! clean (y) || rms (y, 0, 2.5, sr) < 0.003; } CHECK (bad == 0, "50 mal RANDOM ueberall: sauber und hoerbar (" << bad << ")"); p.clearMods(); }
    { std::vector<Note> v; for (int i = 0; i < 8; ++i) v.push_back ({ 40 + 5 * i, 0, 10 }); for (int pr : { 0, at ("PLAIN MEADOW"), at ("PLAIN FENCE"), at ("PLAIN DRIZZLE") }) { p.loadPreset (pr); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, sr, 10, score (sr, v)); std::cout << "      CPU mit 8 Stimmen, " << p.presetName << ": " << String ((Time::getMillisecondCounterHiRes() - t0) / 100, 1) << " % eines Kerns\n"; } }

    // Oberflaeche
    {
        p.loadPreset (0); p.modOpen = false; p.sizePercent = 90; p.prepareToPlay (sr, 256); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& me = static_cast<MilkEditor&> (*e); CHECK (e->isResizable() && me.getWidth() == 1152, "Fenster startet mit 90 % und laesst sich ziehen");
        click (me.stage, { 700, 150 }, false); Sound b (2, 256); MidiBuffer m; for (int i = 0; i < 100; ++i) { b.clear(); p.processBlock (b, m); } int on = 0; for (auto& g : p.core.shown.gate) on += g; CHECK (on == 1 && b.getMagnitude (0, 256) > 1.0e-5f, "Himmel antippen spielt"); me.stage->play (-1); for (int i = 0; i < 4; ++i) p.processBlock (b, m); on = 0; for (auto& g : p.core.shown.gate) on += g; CHECK (on == 0, "Loslassen laesst los");
        click (me.stage, { 80, 20 }); CHECK (me.stage->browser, "Preset-Liste geht auf"); me.stage->closeAll(); me.setMapping (2); me.assign (Moo, false); const auto q = p.modSettings().slot[2]; CHECK (q.target == Moo && q.depth > .3f, "MAP weist MOO zu"); p.clearMods();
    }
    }
    if (argc > 1)
    {
        const File dir (argv[1]); dir.createDirectory(); p.sizePercent = 100; const float scale = argc > 2 ? (float) atof (argv[2]) : 1.0f;
        auto chords = [] (double rate) { std::vector<Note> v; const int c[4][5] = { { 41, 53, 60, 64, 67 }, { 45, 52, 60, 64, 71 }, { 38, 53, 57, 60, 67 }, { 40, 55, 60, 62, 67 } }; for (int i = 0; i < 4; ++i) for (int n : c[i]) v.push_back ({ n, i * 5.0, i * 5.0 + 4.6 }); return score (rate, v); };
        if (! onlyPictures) for (int pr : { 0, at ("PLAIN MOO"), at ("PLAIN BOTTLES"), at ("PLAIN FENCE"), at ("PLAIN BULL"), at ("PLAIN DRIZZLE") }) { p.loadPreset (pr); wav (dir.getChildFile (p.presetName + ".wav"), run (p, h, 44100, 23, chords (44100), 512), 44100); }
        auto shot = [&] (const String& n, double seconds, std::vector<int> notes, std::function<void (MilkEditor&)> f = {})
        {
            p.setPlayHead (&h); p.prepareToPlay (44100, 1470); std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); auto& me = static_cast<MilkEditor&> (*e); for (int i = 0; i < (int) (seconds * 30); ++i) { Sound b (2, 1470); MidiBuffer m; if (i == 3) for (int q : notes) m.addEvent (MidiMessage::noteOn (1, q, 0.8f), 0); p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (34); }
            if (f) { f (me); MessageManager::getInstance()->runDispatchLoopUntil (120); } const auto img = me.createComponentSnapshot (me.getLocalBounds(), true, scale); const auto file = dir.getChildFile (n); file.deleteFile(); FileOutputStream o (file); PNGImageFormat().writeImageToStream (img, o);
        };
        p.modOpen = false; p.look = 1; p.loadPreset (at ("PLAIN MOO")); shot ("metall.png", 3.4, { 41, 53, 60, 64, 67 }); p.look = 2; p.loadPreset (at ("PLAIN BOTTLES")); shot ("holz.png", 3.2, { 45, 57, 64, 71 }); p.look = 3; p.loadPreset (at ("PLAIN CALVES")); shot ("fell.png", 3.4, { 38, 57, 65, 72 });
        p.look = 1; p.loadPreset (at ("PLAIN ORCHESTRA")); shot ("chord.png", 3.2, { 45, 57 }); p.loadPreset (at ("PLAIN THUNDER")); shot ("omen.png", 3.2, { 36, 48, 55 }); p.loadPreset (at ("PLAIN DRIZZLE")); shot ("rain.png", 1.2, { 48, 60, 67, 76 }); shot ("leer.png", 0.6, {}); shot ("liste.png", 0.4, {}, [] (MilkEditor& e) { click (e.stage, { 80, 20 }); });
        const auto news = [] (MilkEditor& e) { e.updates.read (R"({"plugins":{"milky-way":{"version":"99.0.0","changes":[{"version":"99.0.0","new":["Test"]}]}}})"); };
        p.look = 1; p.loadPreset (0); shot ("lampe.png", 0.4, {}, news); p.look = 3; shot ("lampe_liste.png", 0.4, {}, [&] (MilkEditor& e) { news (e); e.updates.showPanel (true); }); p.look = 1;
        p.modOpen = true; p.loadPreset (at ("PLAIN MOO")); for (int i = 0; i < 4; ++i) p.setParam ("mod" + String (i + 1) + "Depth", i % 2 ? -0.4f : 0.5f); p.setParam (p.cellId (0, Light), 0.3f); shot ("milkshake.png", 3.0, { 41, 53, 60, 64, 67 }); p.look = 3; shot ("milkshake_fell.png", 0.4, {}); p.look = 1; shot ("mod_grid.png", 0.5, {}, [] (MilkEditor& e) { Component* c = nullptr; for (int i = 0; i < e.getNumChildComponents(); ++i) if (e.getChildComponent (i)->getHeight() == 376) c = e.getChildComponent (i); click (c->getChildComponent (0), { 30, 150 }); });
    }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
