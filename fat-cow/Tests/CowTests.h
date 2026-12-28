// Pruefungen, die fuer beide Effekte gelten
#pragma once
#include <iostream>
#include <set>
#include "Editor.h"
#include "Processor.h"
using namespace juce;
static int failures = 0;
#define CHECK(c, what) do { const bool passed_ = (c); std::cout << (passed_ ? "ok    " : "FEHLER ") << what << "\n"; if (! passed_) ++failures; } while (0)

struct Host : AudioPlayHead { double ppq = 0, bpm = 140; bool play = true; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); return p; } };
using Sound = AudioBuffer<float>;

// Reese-Bass: drei verstimmte Saegezaehne, Filter wobbelt, Anschlaege. Spitze etwa -6 dB
inline Sound reese (double sr, double seconds, float level = 0.5f)
{
    const int n = (int) (sr * seconds); Sound b (2, n); double ph[3] {}, s1 = 0, s2 = 0;
    for (int i = 0; i < n; ++i)
    {
        double v = 0; const double f[] = { 54.6, 55, 55.6 }; for (int k = 0; k < 3; ++k) { ph[k] += f[k] / sr; if (ph[k] > 1) ph[k] -= 1; v += (2 * ph[k] - 1) / 3; }
        const double t = i / sr, c = 0.02 + 0.05 * (1 + std::sin (t * 14.6)); s1 += (v - s1) * c; s2 += (s1 - s2) * c; const double beat = std::fmod (t, 60.0 / 140 / 2), env = jmin (1.0, beat / 0.004) * std::exp (-beat * 4);
        b.setSample (0, i, (float) (s2 * env * level * 2.2)); b.setSample (1, i, (float) (s2 * env * level * 2.1));
    }
    return b;
}
inline Sound sine (double sr, double seconds, double f, float a) { const int n = (int) (sr * seconds); Sound b (2, n); for (int i = 0; i < n; ++i) { const float v = a * (float) std::sin (2 * MathConstants<double>::pi * f * i / sr); b.setSample (0, i, v); b.setSample (1, i, v); } return b; }

inline Sound run (CowProcessor& p, Host& h, const Sound& in, double sr, int block, bool prepare = true, std::function<void (int)> each = {})
{
    p.setPlayHead (&h); if (prepare) p.prepareToPlay (sr, block); Sound out (in.getNumChannels(), in.getNumSamples()); MidiBuffer m; int k = 0;
    for (int at = 0; at < in.getNumSamples(); at += block) { const int n = jmin (block, in.getNumSamples() - at); Sound b (in.getNumChannels(), n); for (int c = 0; c < in.getNumChannels(); ++c) b.copyFrom (c, 0, in, c, at, n); h.ppq = at / sr * h.bpm / 60; if (each) each (k++); p.processBlock (b, m); for (int c = 0; c < in.getNumChannels(); ++c) out.copyFrom (c, at, b, c, 0, n); }
    return out;
}
inline float diff (const Sound& a, const Sound& b, int shiftB, int from) { float d = 0; for (int c = 0; c < a.getNumChannels(); ++c) for (int i = from; i + shiftB < b.getNumSamples() && i < a.getNumSamples(); ++i) d = jmax (d, std::abs (a.getSample (c, i) - b.getSample (c, i + shiftB))); return d; }
inline bool clean (const Sound& a) { for (int c = 0; c < a.getNumChannels(); ++c) for (int i = 0; i < a.getNumSamples(); ++i) if (! std::isfinite (a.getSample (c, i))) return false; return true; }
inline double rms (const Sound& a, int from) { return a.getRMSLevel (0, from, a.getNumSamples() - from); }
inline double toDb (double v) { return 20 * std::log10 (jmax (v, 1.0e-9)); }
// Lautheit grob nach Gehoer
inline double ear (const Sound& a, double sr, int from) { cow::Ear e; const double l = cow::Shelf::coef (80, sr), h = cow::Shelf::coef (1500, sr); double s = 0; for (int i = 0; i < a.getNumSamples(); ++i) { const double y = e.tick (a.getSample (0, i), l, h); if (i >= from) s += y * y; } return toDb (std::sqrt (s / jmax (1, a.getNumSamples() - from))); }
inline double jump (const Sound& a, int from = 0) { double d = 0; for (int i = jmax (2, from); i < a.getNumSamples(); ++i) d = jmax (d, (double) std::abs (a.getSample (0, i) - 2 * a.getSample (0, i - 1) + a.getSample (0, i - 2))); return d; }

inline void wav (const File& f, const Sound& s, double sr) { f.deleteFile(); if (auto o = f.createOutputStream()) { WavAudioFormat w; if (auto* wr = w.createWriterFor (o.get(), sr, (unsigned) s.getNumChannels(), 24, {}, 0)) { o.release(); wr->writeFromAudioSampleBuffer (s, 0, s.getNumSamples()); delete wr; } } }

inline void click (Component* c, Point<float> a, Point<float> b, bool drag = false, int mods = 0)
{
    const auto src = Desktop::getInstance().getMainMouseSource(); auto ev = [&] (Point<float> p) { return MouseEvent (src, p, ModifierKeys (ModifierKeys::leftButtonModifier | mods), 0, 0, 0, 0, 0, c, c, Time(), a, Time(), 1, drag); };
    c->mouseDown (ev (a)); if (drag) c->mouseDrag (ev (b)); c->mouseUp (ev (b));
}

inline void common (CowProcessor& p, Host& h)
{
    const double sr = 48000; const auto in = reese (sr, 2);
    std::set<String> names; for (int i = 0; i < p.numPresets(); ++i) names.insert (p.presetTitle (i)); CHECK ((int) names.size() == p.numPresets(), "Kein Presetname doppelt (" << p.numPresets() << ")");
    std::set<String> states; int broken = 0; double low = 99, high = -99; String lowName, highName; const double want = ear (in, sr, (int) sr / 2);
    for (int i = 0; i < p.numPresets(); ++i)
    {
        p.loadPreset (i); String s; for (auto* q : p.getParameters()) s << String (q->getValue(), 3) << ","; states.insert (s); const auto out = run (p, h, in, sr, 512); broken += ! clean (out) || out.getMagnitude (0, out.getNumSamples()) > 2.5f;
        const double d = ear (out, sr, (int) sr / 2) - want; if (d < low) { low = d; lowName = p.presetName; } if (d > high) { high = d; highName = p.presetName; }
    }
    CHECK ((int) states.size() == p.numPresets(), "Keine Einstellung doppelt (" << (int) states.size() << ")"); CHECK (broken == 0, "Alle Presets sauber (" << broken << " kaputt)");
    CHECK (low > -7 && high < 6, "Presets aehnlich laut wie der Eingang: " << low << " dB (" << lowName << ") bis " << high << " dB (" << highName << ")");
    int bad = 0; for (int i = 0; i < 60; ++i) { p.randomise(); p.randomiseMods(); const auto out = run (p, h, in, sr, 256); bad += ! clean (out) || out.getMagnitude (0, out.getNumSamples()) > 3.5f || rms (out, 24000) < 0.002; } CHECK (bad == 0, "60 mal RANDOM ueberall: sauber und hoerbar (" << bad << ")");
    p.clearMods();
    for (double rate : { 44100.0, 88200.0, 96000.0, 192000.0 }) { p.loadPreset (30); const auto x = reese (rate, 1); const auto y = run (p, h, x, rate, 333); CHECK (clean (y) && rms (y, (int) rate / 4) > 0.01, "Samplerate " << rate << ", Latenz " << p.getLatencySamples()); }
    // Fester Aufbau statt Zufall: frei laufend muss alles bitgenau gleich sein, im Takt darf ein Sprung um ein Teilstueck (32 Samples) verrutschen
    for (int sync : { 0, 1 }) for (int shape : { (int) milkshake::Sine, (int) milkshake::Random, (int) milkshake::Hit })
    {
        p.loadPreset (12); p.clearMods(); for (int m : { 1, 3 }) { const String id = "mod" + String (m); p.setParam (id + "Shape", (float) shape); p.setParam (id + "Sync", (float) sync); p.setParam (id + "Rate", 11.0f / 15); p.setParam (id + "Target", (float) (m / 2)); p.setParam (id + "Depth", 0.45f); }
        const auto a = run (p, h, in, sr, 64), b = run (p, h, in, sr, 1024), c = run (p, h, in, sr, 777); const float ab = diff (a, b, 0, 0), ac = diff (a, c, 0, 0);
        CHECK (ab < (sync ? 0.05f : 1.0e-5f) && ac < 0.05f, "Gleich bei 64, 777 und 1024 Samples, " << milkshake::kShapeNames[shape] << (sync ? " im Takt (" : " frei (") << ab << ", " << ac << ")");
    }
    p.clearMods();
    { Sound mono (1, in.getNumSamples()); mono.copyFrom (0, 0, in, 0, 0, in.getNumSamples()); auto l = p.getBusesLayout(); l.inputBuses.getReference (0) = l.outputBuses.getReference (0) = AudioChannelSet::mono(); const bool ok = p.setBusesLayout (l); const auto y = run (p, h, mono, sr, 512); CHECK (ok && clean (y) && rms (y, 24000) > 0.01, "Mono laeuft"); l.inputBuses.getReference (0) = l.outputBuses.getReference (0) = AudioChannelSet::stereo(); p.setBusesLayout (l); }
    { Sound silent (2, 48000); silent.clear(); p.loadPreset (p.numPresets() - 2); const auto y = run (p, h, silent, sr, 512); CHECK (y.getMagnitude (24000, 24000) < 1.0e-5f, "Stille bleibt still (" << y.getMagnitude (24000, 24000) << ")"); }
    { p.loadPreset (30); p.setParam ("on", 0); const auto y = run (p, h, in, sr, 512); CHECK (diff (in, y, p.getLatencySamples(), 4800) < 1.0e-6f, "ON aus: unveraendertes Signal"); p.setParam ("on", 1); }
    {
        const auto t0 = Time::getMillisecondCounterHiRes(); p.loadPreset (30); run (p, h, reese (sr, 10), sr, 256); std::cout << "      CPU: " << String ((Time::getMillisecondCounterHiRes() - t0) / 100, 1) << " % eines Kerns\n";
    }
    { p.loadPreset (20); p.setParam ("mod2Depth", 0.6f); p.look = 3; p.dirty = true; MemoryBlock mb; p.getStateInformation (mb); const auto a = run (p, h, in, sr, 512); p.loadPreset (3); p.look = 1; p.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (p.look == 3 && p.dirty && p.presetIndex == 20 && diff (a, run (p, h, in, sr, 512), 0, 0) < 1.0e-6f, "Projekt speichern und laden"); p.clearMods(); p.look = 1; }
    // Altes Projekt mit einem Preset, das es nicht mehr gibt: Name und Klang bleiben
    { p.loadPreset (20); p.setParam ("mix", 0.7f); p.presetName = "OLD PRESET"; const auto a = run (p, h, in, sr, 512); p.presetIndex = 299; MemoryBlock mb; p.getStateInformation (mb); p.loadPreset (3); p.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (p.presetIndex == 0 && p.presetName == "OLD PRESET" && diff (a, run (p, h, in, sr, 512), 0, 0) < 1.0e-6f, "Projekt mit entferntem Preset klingt gleich"); }
}
inline Image snap (Component& e) { return e.createComponentSnapshot (e.getLocalBounds(), true, 1.0f); }
inline void save (const File& f, const Image& i) { f.deleteFile(); FileOutputStream s (f); PNGImageFormat().writeImageToStream (i, s); }
// laesst Ton laufen, waehrend die Oberflaeche offen ist
inline void play (CowProcessor& p, Host& h, double seconds) { static Sound in = reese (44100, 8); static int at = 0; const int steps = (int) (seconds * 30); for (int i = 0; i < steps; ++i) { Sound b (2, 1470); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, at, 1470); at = (at + 1470) % (in.getNumSamples() - 1470); h.ppq += 1470 / 44100.0 * h.bpm / 60; MidiBuffer m; p.processBlock (b, m); MessageManager::getInstance()->runDispatchLoopUntil (34); } }
