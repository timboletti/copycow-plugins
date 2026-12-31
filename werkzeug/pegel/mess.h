// Misst Spitze und Lautheit aller Presets eines Instruments, Regel "Gleicher Pegel" in OFFEN.md.
// Benutzen, nur unter Linux: Plugin-Ordner woanders hin kopieren, dort Tests/Tests.cpp ersetzen durch
//   #include "Editor.h"
//   #include "mess.h"
//   int main() { juce::ScopedJuceInitialiser_GUI g; MooProcessor p; alle (p, p.numPresets(), [&] (int i) { p.loadPreset (i); return p.presetTitle (i); }); }
// (Klassenname je Plugin) und CowTests bauen. Ausgabe: Fall, Spitze dB, Lautheit dB, Preset. Diese Datei nicht in Plugins einbauen.
#include <iostream>
#include <iomanip>
using namespace juce;
struct Host : AudioPlayHead { double ppq = 0; bool play = false; Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (120); p.setPpqPosition (ppq); p.setTimeInSamples ((int64) (ppq * 24000)); p.setIsPlaying (play); return p; } };
struct R { double pk, rms; };
template <class P> R spiel (P& p, Host& h, bool song, std::vector<int> keys, double sec, bool hits) {
  const int n = 512; h.play = song; h.ppq = 0; p.prepareToPlay (48000, n); AudioBuffer<float> b (jmax (2, p.getTotalNumOutputChannels()), n);
  for (int i = 0; i < 24; ++i) { MidiBuffer m; b.clear(); bool w = h.play; h.play = false; p.processBlock (b, m); h.play = w; }
  double pk = 0, q = 0, best = 0; int c = 0; const int N = (int) (sec * 48000 / n);
  for (int k = 0; k < N; ++k) { MidiBuffer m; const int at = k * n; 
    if (hits) { if (k % 47 == 0) for (int x : keys) m.addEvent (MidiMessage::noteOn (1, x, (uint8) 100), 0); if (k % 47 == 12) for (int x : keys) m.addEvent (MidiMessage::noteOff (1, x), 0); }
    else { if (k == 0) for (int x : keys) m.addEvent (MidiMessage::noteOn (1, x, (uint8) 100), 0); if (k == N * 3 / 4) for (int x : keys) m.addEvent (MidiMessage::noteOff (1, x), 0); }
    h.ppq = at / 24000.0; b.clear(); p.processBlock (b, m);
    for (int ch = 0; ch < 2; ++ch) { pk = jmax (pk, (double) b.getMagnitude (ch, 0, n)); q += square (b.getRMSLevel (ch, 0, n)) / 2; } if (++c == 38) { best = jmax (best, q / c); q = 0; c = 0; } }
  MidiBuffer m; m.addEvent (MidiMessage::allNotesOff (1), 0); m.addEvent (MidiMessage::allSoundOff (1), 0); h.play = false; p.processBlock (b, m); return { pk, std::sqrt (best) }; }
inline double dB (double v) { return 20 * std::log10 (jmax (v, 1e-6)); }
template <class P, class L> void alle (P& p, int count, L load) { Host h; p.setPlayHead (&h); p.setNonRealtime (true); std::cout << std::fixed << std::setprecision (1);
  struct Fall { const char* n; bool song; std::vector<int> k; double s; bool hits; };
  for (Fall f : { Fall { "note", false, { 48 }, 3, false }, { "akkord", false, { 48, 55, 60, 64 }, 3, false }, { "schlag", false, { 36 }, 2, true }, { "song", true, {}, 4, false } }) for (int i = 0; i < count; ++i) { const String t = load (i); auto r = spiel (p, h, f.song, f.k, f.s, f.hits); std::cout << f.n << "\t" << dB (r.pk) << "\t" << dB (r.rms) << "\t" << t << "\n"; } }
