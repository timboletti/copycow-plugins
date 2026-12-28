#include <iostream>
#include <map>
#include "Editor.h"
#include "Processor.h"
using namespace juce;

static int failures = 0;
#define CHECK(c, what) do { const bool passed_ = (c); std::cout << (passed_ ? "ok     " : "FEHLER ") << what << "\n"; if (! passed_) ++failures; } while (0)

struct Host : AudioPlayHead
{
    double ppq = 0, bpm = 120; bool play = true; int num = 4;
    Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (play); p.setTimeSignature (TimeSignature { num, 4 }); return p; }
};
struct Note { int64 at; int note, vel; };
static bool near (float a, float b) { return std::abs (a - b) < 1.0e-5f; }
static bool near (const std::vector<Note>& x, const std::vector<Note>& y) { if (x.size() != y.size()) return false; for (size_t i = 0; i < x.size(); ++i) if (x[i].note != y[i].note || std::llabs (x[i].at - y[i].at) > 1 || x[i].vel != y[i].vel) return false; return true; }

static std::vector<Note> run (HayProcessor& p, Host& h, double sr, int block, double from, double beats, int& open, float* peak = nullptr, int key = -1)
{
    p.setPlayHead (&h); p.prepareToPlay (sr, block); h.play = true; std::vector<Note> out; std::map<int, int> held; AudioBuffer<float> a (2, block); const auto total = (int64) std::llround (beats * 60 / h.bpm * sr);
    auto take = [&] (MidiBuffer& m, int64 base) { for (auto e : m) { auto x = e.getMessage(); if (x.isNoteOn()) { out.push_back ({ base + e.samplePosition, x.getNoteNumber(), x.getVelocity() }); held[x.getNoteNumber()]++; } else if (x.isNoteOff()) held[x.getNoteNumber()]--; } };
    for (int64 n = 0; n < total; n += block) { const int len = (int) jmin ((int64) block, total - n); a.setSize (2, len, false, false, true); h.ppq = from + (double) n / sr * h.bpm / 60; MidiBuffer m; if (n == 0 && key >= 0) m.addEvent (MidiMessage::noteOn (1, key, 0.8f), 0); p.processBlock (a, m); take (m, n); if (peak) *peak = jmax (*peak, a.getMagnitude (0, len)); }
    h.play = false; a.setSize (2, block); MidiBuffer m; p.processBlock (a, m); take (m, total); open = 0; for (auto& [k, v] : held) open += std::abs (v);
    std::stable_sort (out.begin(), out.end(), [] (auto& x, auto& y) { return x.at != y.at ? x.at < y.at : x.note < y.note; }); return out;
}
// acht gleiche Stapel, alles gerade
static void plain (HayProcessor& p)
{
    p.loadPreset (0); for (int k = 0; k < 8; ++k) { p.setParam (HayProcessor::sid (k, "Note"), (float) k); p.setParam (HayProcessor::sid (k, "Hops"), 2); p.setParam (HayProcessor::sid (k, "Hold"), 0); p.setParam (HayProcessor::sid (k, "Skip"), 0); for (int j = 0; j < 8; ++j) p.setHop (k, j, hay::Normal); }
    for (auto* id : { "swing", "wire", "drunk", "stoned", "spaced", "home", "route", "octave", "scale" }) p.setParam (id, 0); p.setParam ("speed", 2); p.setParam ("key", 0); p.setParam ("length", 0.5f);
}
static MouseEvent mouse (Component* c, Point<float> at, Point<float> from) { return { Desktop::getInstance().getMainMouseSource(), at, ModifierKeys::leftButtonModifier, 0, 0, 0, 0, 0, c, c, Time(), from, Time(), 1, at != from }; }

int main (int argc, char** argv)
{
    std::cout << std::unitbuf; ScopedJuceInitialiser_GUI gui; HayProcessor p; Host h; int open = 0;
    auto P = [&] (const char* id, float v) { p.setParam (id, v); };
    auto play = [&] (AudioProcessorEditor&, double from, int frames) { p.setPlayHead (&h); p.prepareToPlay (44100, 490); h.play = true; h.bpm = 112; AudioBuffer<float> b (2, 490); double q = from; for (int i = 0; i < frames; ++i) { for (int k = 0; k < 3; ++k) { MidiBuffer m; h.ppq = q; p.processBlock (b, m); q += 490 / 44100.0 * h.bpm / 60; } MessageManager::getInstance()->runDispatchLoopUntil (34); } };
    auto save = [] (AudioProcessorEditor& e, const File& f, float scale) { const auto img = e.createComponentSnapshot (e.getLocalBounds(), true, scale); f.deleteFile(); FileOutputStream out (f); PNGImageFormat().writeImageToStream (img, out); std::cout << f.getFileName() << " " << img.getWidth() << " x " << img.getHeight() << "\n"; };

    if (argc > 2 && String (argv[1]) == "--bilder")
    {
        const File dir = File::getCurrentWorkingDirectory().getChildFile (String (argv[2])); dir.createDirectory(); p.sizePercent = 100;
        auto shot = [&] (const String& name, int look, int preset, int mood) { p.applyPreset (hay::rollPreset (preset)); P ("drunk", 0.6f * (float) (mood & 1)); P ("stoned", 0.5f * (float) (mood >> 1 & 1)); P ("spaced", 0.7f * (float) (mood >> 2)); p.dirty = false; p.look = look; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); play (*e, 4, 58); save (*e, dir.getChildFile (name), 2); };
        shot ("metall.png", 1, 243, 0); shot ("holz.png", 2, 180, 4); shot ("fell.png", 3, 64, 2); shot ("totally_gone.png", 1, 367, 7); return 0;
    }

    // 1. Raster und Ablauf
    plain (p); h.bpm = 125; float peak = 0; auto a = run (p, h, 48000, 512, 0, 8, open, &peak); int64 worst = 0; const double sixteenth = 60.0 / 125 / 4 * 48000; bool order = a.size() == 32;
    for (size_t i = 0; i < a.size(); ++i) { worst = jmax (worst, (int64) std::llabs (a[i].at - std::llround ((double) i * sixteenth))); if (a[i].note != 36 + hay::kScale[0][(i / 2 % 8) % 5] + 12 * (int) ((i / 2 % 8) / 5)) order = false; }
    CHECK (order && worst <= 1, "32 Huepfer in richtiger Reihenfolge, groesste Abweichung " << worst << " Samples"); CHECK (open == 0, "Keine haengenden Noten"); CHECK (peak > 0.05f && peak <= 1.0f, "Vorhoerklang hoerbar, Spitze " << peak);
    P ("speed", 1); a = run (p, h, 48000, 512, 0, 4, open); CHECK (a.size() == 24, "1/16 T: 24 Huepfer je Takt"); P ("speed", 2);

    { auto* q = p.apvts.getParameter ("speed"); bool good = approximatelyEqual (q->getDefaultValue(), 0.6f) && q->getText (0, 20) == "1/4" && q->getText (1, 20) == "1/32"; for (int i = 0; i < hay::kSpeeds; ++i) { P ("speed", (float) i); good &= p.settings().speed == i && std::abs (q->getValue() - (1.0f - (float) i / 5)) < 1.0e-5f; MemoryBlock mb; p.getStateInformation (mb); HayProcessor o; o.setStateInformation (mb.getData(), (int) mb.getSize()); good &= o.settings().speed == i && o.apvts.copyState().getChildWithProperty ("id", "speed")["value"] == var ((double) i); } P ("speed", 2); CHECK (good, "SPEED links langsam, rechts schnell, gespeichert wie bisher"); }

    // 2. Stufen: Wiederholungen, SKIP, stille Noten, HOLD, laut
    p.setParam (HayProcessor::sid (0, "Hops"), 5); a = run (p, h, 48000, 512, 0, 4, open); CHECK (a.size() == 16 && a[4].note == 36 && a[5].note == 39, "5 HOPS spielen den Ton fuenfmal");
    p.setParam (HayProcessor::sid (1, "Skip"), 1); a = run (p, h, 48000, 512, 0, 4, open); CHECK (a[5].note == 41, "SKIP ueberspringt den Stapel"); p.setHop (0, 1, hay::Silent); p.setHop (0, 2, hay::Loud); auto b = run (p, h, 48000, 512, 0, 4, open); CHECK (b.size() == 15 && b[1].at == a[2].at && b[1].vel > a[2].vel + 20, "Stille Note laesst Luecke, LOUD ist lauter");
    p.setParam (HayProcessor::sid (0, "Hold"), 1); b = run (p, h, 48000, 512, 0, 4, open); CHECK (b.size() == 13 && b[2].note == 41 && open == 0, "HOLD verbindet bis zur stillen Note"); for (int k = 0; k < 8; ++k) p.setParam (HayProcessor::sid (k, "Skip"), 1); CHECK (run (p, h, 48000, 512, 0, 8, open).empty() && open == 0, "Alles uebersprungen: Stille, kein Haenger");

    // 3. HOME, Wege, Taktarten
    plain (p); p.setParam (HayProcessor::sid (0, "Hops"), 5); P ("home", 1); a = run (p, h, 48000, 512, 0, 12, open); bool bars = true; for (int bar = 1; bar < 3; ++bar) for (int i = 0; i < 16; ++i) bars &= a[(size_t) (bar * 16 + i)].note == a[(size_t) i].note; CHECK (bars, "HOME 1 Takt: jeder Takt beginnt gleich");
    h.num = 3; a = run (p, h, 48000, 512, 0, 9, open); CHECK (a.size() == 36 && a[12].note == a[0].note && a[24].note == 36 && a[13].note == 36, "HOME im 3/4-Takt"); h.num = 4; P ("home", 0); p.setParam (HayProcessor::sid (0, "Hops"), 2);
    { StringArray ways; for (int r = 0; r < hay::kRoutes; ++r) { P ("route", (float) r); a = run (p, h, 48000, 512, 0, 8, open); String t; for (auto& n : a) t << n.note << " "; ways.addIfNotAlreadyThere (t); } CHECK (ways.size() == hay::kRoutes, "Alle 5 Wege sind verschieden"); P ("route", 0); }

    // 4. Launen und HAYWIRE
    const auto sober = run (p, h, 44100, 512, 0, 64, open); int differ = 0, bad = 0;
    for (int m = 0; m < 8; ++m) for (float w : { 0.0f, 0.5f, 1.0f }) { P ("drunk", (float) (m & 1)); P ("stoned", (float) (m >> 1 & 1)); P ("spaced", (float) (m >> 2)); P ("wire", w); const auto x = run (p, h, 44100, 64, 3.3, 64, open), y = run (p, h, 44100, 777, 3.3, 64, open); bad += ! near (x, y) + open; differ += ! near (sober, run (p, h, 44100, 512, 0, 64, open)); }
    CHECK (bad == 0 && differ == 23, "Alle Mischungen: gleich bei jeder Puffergroesse, nichts haengt, " << differ << " von 23 klingen anders");
    { P ("wire", 0.4f); P ("drunk", 1); P ("stoned", 1); P ("spaced", 0); P ("home", 0); const auto whole = run (p, h, 48000, 480, 0, 96, open), part = run (p, h, 48000, 480, 64, 32, open); const auto start = (int64) std::llround (64 * 60 / h.bpm * 48000); std::vector<Note> tail, head; for (auto n : whole) if (n.at > start + 4000) tail.push_back ({ n.at - start, n.note, n.vel }); for (auto n : part) if (n.at > 4000) head.push_back (n); CHECK (near (tail, head) && ! head.empty(), "Mitten im Song starten klingt wie durchgelaufen (" << (int) head.size() << " Noten)"); }
    { P ("stoned", 0); P ("wire", 0.2f); const double grid = 60.0 / h.bpm / 4 * 48000; a = run (p, h, 48000, 512, 0, 256, open); double sum = 0, most = 0; for (auto& n : a) { const double d = (double) n.at / grid - std::round ((double) n.at / grid); sum += d; most = jmax (most, std::abs (d)); } CHECK (most < 0.3 && std::abs (sum / (double) a.size()) < 0.03, "DRUNK wackelt ums Raster und laeuft nicht weg (hoechstens " << most << " Schritt)"); }

    // 5. Loop-Sprung
    { plain (p); P ("spaced", 1); P ("drunk", 1); p.setPlayHead (&h); p.prepareToPlay (44100, 256); h.play = true; h.bpm = 120; AudioBuffer<float> buf (2, 256); std::map<int, int> held; int ons = 0; double q = -2; for (int i = 0; i < 4000; ++i) { h.ppq = q; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) { auto x = e.getMessage(); if (x.isNoteOn()) { ++held[x.getNoteNumber()]; ++ons; } else if (x.isNoteOff()) --held[x.getNoteNumber()]; } q += 256 / 44100.0 * 2; if (q >= 4) q -= 4; }
      h.play = false; MidiBuffer m; p.processBlock (buf, m); for (auto e : m) if (e.getMessage().isNoteOff()) --held[e.getMessage().getNoteNumber()]; int o = 0; for (auto& [k, v] : held) o += std::abs (v); CHECK (o == 0 && ons > 500, "Loop und Vorlauf sauber (" << ons << " Noten, offen " << o << ")");
      plain (p); p.prepareToPlay (48000, 480); h.play = true; int n = 0; for (int i = 0; i < 1600; ++i) { h.ppq = std::fmod (i * 0.02, 4.0); buf.setSize (2, 480); MidiBuffer mm; p.processBlock (buf, mm); for (auto e : mm) n += e.getMessage().isNoteOn(); } CHECK (n == 128, "Loop spielt keinen Ton doppelt oder zu wenig (" << n << " von 128)"); }

    // 6. Presets, RANDOM, Schalter, Taste
    int stuck = 0, silent = 0; for (int i = 0; i < hay::kNumPresets; ++i) { p.loadPreset (i); const auto n = run (p, h, 44100, 512, 0, 16, open); stuck += open; silent += n.size() < 6; for (auto& x : n) silent += x.note < 12 || x.note > 120; } CHECK (stuck == 0 && silent == 0, hay::kNumPresets << " Presets gespielt, haengend " << stuck << ", stumm oder ausserhalb " << silent);
    { StringArray names; bool sorted = true; for (int i = 0; i < hay::kNumPresets; ++i) { names.addIfNotAlreadyThere (String (hay::makePreset (i).name)); sorted &= i == 0 || hay::kKept[i] > hay::kKept[i - 1]; } CHECK (sorted && hay::kKept[0] == 0 && names.size() == hay::kNumPresets, "Kein Presetname doppelt, Start unveraendert"); }
    stuck = silent = 0; for (int i = 0; i < 200; ++i) { p.randomise(); const auto n = run (p, h, 44100, 512, 0, 16, open); stuck += open; silent += n.size() < 3; } CHECK (stuck == 0 && silent == 0, "200 mal RANDOM: nichts haengt, nichts stumm");
    plain (p); P ("run", 0); CHECK (run (p, h, 44100, 512, 0, 8, open).empty(), "RUN aus: keine Noten"); P ("run", 1); P ("sound", 0); peak = 0; CHECK (! run (p, h, 44100, 512, 0, 8, open, &peak).empty() && peak == 0, "SOUND aus: nur MIDI"); P ("sound", 1);
    a = run (p, h, 44100, 512, 0, 8, open); b = run (p, h, 44100, 512, 0, 8, open, nullptr, 65); bool up = a.size() == b.size(); for (size_t i = 0; up && i < a.size(); ++i) up = b[i].note == a[i].note + 5; CHECK (up && open == 0, "Gehaltene Taste F3 verschiebt um 5 Halbtoene");

    { plain (p); bool good = true; float low = 9, high = 0; for (int t = 0; t < hay::kTones; ++t) for (float rate : { 44100.0f, 96000.0f }) { P ("tone", (float) t); P ("octave", t % 2 ? 4.0f : -1.0f); peak = 0; good &= run (p, h, rate, 512, 0, 8, open, &peak).size() == 32 && open == 0; low = jmin (low, peak); high = jmax (high, peak); } CHECK (good && low > 0.03f && high < 0.95f, "Vier Klaenge hoerbar, Spitzen " << low << " bis " << high);
      p.cows = 0; P ("master", 0.5f); p.loadPreset (0); bool own = p.value ("tone") == 1; p.loadPreset (hay::bankStart (3)); own &= p.value ("tone") == 2; p.randomise(); MemoryBlock mb; p.getStateInformation (mb); HayProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (own && q.cows == 0 && q.value ("tone") == 2 && near (q.value ("master"), 0.5f), "Klang, MASTER und Ansicht gespeichert, Presets bringen ihren Klang mit, RANDOM nicht");
      auto x = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); x->removeAttribute ("cows"); for (auto* c = x->getFirstChildElement(); c != nullptr;) { auto* n = c->getNextElement(); if (const auto id = c->getStringAttribute ("id"); id == "tone" || id == "master") x->removeChildElement (c, true); c = n; } AudioProcessor::copyXmlToBinary (*x, mb); q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.cows == 1 && q.value ("tone") == 0 && near (q.value ("master"), 0.75f), "Altes Projekt: Kuehe an, Klang PLUCK, MASTER 0 dB"); p.cows = 1;
      plain (p); P ("tone", 0); float loud[4] {}; std::vector<Note> notes[4]; int i = 0; for (float m : { 0.0f, 0.5f, 0.75f, 1.0f }) { P ("master", m); notes[i] = run (p, h, 48000, 512, 0, 8, open, &loud[i]); ++i; } CHECK (loud[0] == 0 && std::abs (loud[3] / loud[2] - 1.995f) < 0.01f && loud[1] < loud[2] * 0.2f && near (notes[0], notes[3]), "MASTER: links aus, 0 dB, rechts +6 dB, MIDI bleibt gleich"); P ("master", 0.75f);
      p.level = 0; peak = 0; run (p, h, 48000, 512, 0, 8, open, &peak); CHECK (near (p.level.load(), peak), "Pegelanzeige bekommt den echten Pegel");
      P ("sound", 0); p.loadPreset (20); peak = 0; run (p, h, 48000, 512, 0, 8, open, &peak); CHECK (peak == 0, "Steht MIDI, bleiben Presets stumm"); P ("sound", 1); }

    { bool good = true; for (float w : { 0.0f, 0.4f, 1.0f }) for (int m = 1; m < 8; ++m)      // Projekt aus 1.3.0: Launen als Hebel
      {
        plain (p); P ("wire", w); P ("drunk", (float) (m & 1)); P ("stoned", (float) (m >> 1 & 1)); P ("spaced", (float) (m >> 2)); MemoryBlock mb; p.getStateInformation (mb); auto x = AudioProcessor::getXmlFromBinary (mb.getData(), (int) mb.getSize()); x->removeAttribute ("moods"); AudioProcessor::copyXmlToBinary (*x, mb); HayProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize());
        const float a = 0.5f + w / 2; good &= near (q.value ("drunk"), m & 1 ? a : 0.0f) && near (q.value ("stoned"), m & 2 ? a : 0.0f) && near (q.value ("spaced"), m & 4 ? a : 0.0f); q.getStateInformation (mb); HayProcessor r; r.setStateInformation (mb.getData(), (int) mb.getSize()); good &= near (r.value ("drunk"), q.value ("drunk"));
      } CHECK (good, "Projekt aus 1.3.0: Hebel werden zur passenden Reglerstellung"); }
    { plain (p); const auto sober = run (p, h, 48000, 512, 0, 256, open); bool good = true; for (auto* id : { "drunk", "stoned", "spaced" }) { double last = 0; for (float a : { 0.25f, 0.5f, 1.0f }) { P (id, a); const auto n = run (p, h, 48000, 512, 0, 256, open); double d = 0; if (String (id) == "spaced") { for (auto& e : n) d += e.vel; } else for (size_t i = 0; i < jmin (n.size(), sober.size()); ++i) d += n[i].at != sober[i].at || n[i].note != sober[i].note; if (String (id) != "spaced") { d = 0; double grid = 60.0 / h.bpm / 4 * 48000; for (auto& e : n) d += std::abs ((double) e.at / grid - std::round ((double) e.at / grid)); d /= (double) n.size(); } good &= d > last && open == 0; last = d; } P (id, 0); } CHECK (good && near (sober, run (p, h, 48000, 512, 0, 256, open)), "Launen als Regler: mehr Dreh, mehr Wirkung, ganz links aus"); }

    // 7. Speichern, Clip
    p.loadPreset (hay::kNumPresets - 3); p.setHop (2, 0, hay::Loud); P ("wire", 0.77f); p.look = 3; { MemoryBlock mb; p.getStateInformation (mb); HayProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.presetName == p.presetName && q.look == 3 && q.dirty && near (run (p, h, 44100, 512, 0, 32, open), run (q, h, 44100, 512, 0, 32, open)), "Projekt speichern und laden"); }
    { p.applyPreset (hay::rollPreset (367)); p.presetIndex = 367; MemoryBlock mb; p.getStateInformation (mb); p.presetIndex = 0; HayProcessor q; q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (q.presetName == p.presetName && q.presetIndex == 0 && ! q.dirty && near (run (p, h, 44100, 512, 0, 64, open), run (q, h, 44100, 512, 0, 64, open)), "Altes Projekt mit entferntem Preset " << q.presetName << " klingt gleich");
      p.applyPreset (hay::rollPreset (412)); p.presetIndex = 412; p.getStateInformation (mb); q.setStateInformation (mb.getData(), (int) mb.getSize()); CHECK (hay::kKept[q.presetIndex] == 412 && q.presetName == p.presetName, "Altes Projekt findet sein Preset ueber den Namen"); p.presetIndex = 0; }
    p.applyPreset (hay::rollPreset (365)); { const int bars_ = jmax (4, hay::kHomeBars[p.settings().home]); auto live = run (p, h, 48000, 512, 0, bars_ * 4, open); FileInputStream in (p.writeMidiClip()); MidiFile mf; const bool ok = mf.readFrom (in) && mf.getNumTracks() == 1; int n = 0; double far = 0; if (ok) for (auto* e : *mf.getTrack (0)) if (e->message.isNoteOn()) { double best = 1.0e9; for (auto& l : live) if (l.note == e->message.getNoteNumber()) best = jmin (best, std::abs ((double) l.at / 48000.0 * h.bpm / 60 * 960 - e->message.getTimeStamp())); far = jmax (far, best); ++n; } CHECK (ok && std::abs (n - (int) live.size()) <= 1 && far < 2, "MIDI-Clip wie gespielt (" << n << " Noten, live " << (int) live.size() << ", Abweichung " << far << " Ticks)"); }

    // 8. Bedienung im Display
    { plain (p); p.sizePercent = 100; std::unique_ptr<AudioProcessorEditor> e (p.createEditor()); Component* c = nullptr; for (auto* x : e->getChildComponent (0)->getChildren()) if (x->getWidth() == 1040) c = x; auto press = [&] (Point<float> from, Point<float> to) { c->mouseDown (mouse (c, from, from)); if (from != to) c->mouseDrag (mouse (c, to, from)); c->mouseUp (mouse (c, to, from)); };
      press ({ 72, 180 }, { 72, 100 }); CHECK (p.settings().stack[0].note == 8, "Stapel ziehen aendert den Ton"); press ({ 40, 232 }, { 40, 232 }); CHECK (p.getHop (0, 0) == hay::Loud, "Hufabdruck: laut"); press ({ 40, 232 }, { 40, 232 }); CHECK (p.getHop (0, 0) == hay::Silent, "Hufabdruck: still"); press ({ 40, 232 }, { 85, 232 }); CHECK (p.settings().stack[0].hops == 5 && p.getHop (0, 0) == hay::Silent, "Seitlich ziehen: mehr Huepfer");
      press ({ 72, 255 }, { 72, 255 }); press ({ 110, 255 }, { 110, 255 }); CHECK (p.settings().stack[0].hold && p.settings().stack[0].skip, "HOLD und SKIP"); press ({ 1014, 20 }, { 1014, 20 }); CHECK (p.cows == 0, "Ansicht: Noten"); press ({ 985, 20 }, { 985, 20 }); CHECK (p.cows == 1, "Ansicht: Kuh"); { const int i = p.presetIndex; press ({ 38, 20 }, { 38, 20 }); press ({ 38, 20 }, { 38, 20 }); press ({ 18, 20 }, { 18, 20 }); CHECK (p.presetIndex == i + 1, "Pfeile bleiben an ihrem Platz"); } press ({ 100, 20 }, { 100, 20 }); press ({ 60, 38 + 31.5f * 6 + 10 }, { 60, 38 + 31.5f * 6 + 10 }); press ({ 122 + 304 + 20, 50 }, { 122 + 304 + 20, 50 }); CHECK (p.presetIndex == hay::bankStart (6) + 1, "Presetliste laedt"); if (argc > 1) save (*e, File (String (argv[1])).getChildFile ("liste.png"), 1); }
    { p.applyPreset (hay::rollPreset (367)); const auto t0 = Time::getMillisecondCounterHiRes(); run (p, h, 48000, 256, 0, 240, open); std::cout << "       2 Minuten Musik in " << roundToInt (Time::getMillisecondCounterHiRes() - t0) << " ms\n"; }
    std::cout << (failures ? "FEHLGESCHLAGEN\n" : "ALLES OK\n"); return failures;
}
