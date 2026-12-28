#include "Editor.h"
#include "Stage.h"
using namespace cowui;
using namespace milky;

static const char* const kModeNames[] = { "TONE", "STRING", "CHORD", "DARK" };
// SAY MOO gilt, solange gedrueckt wird
struct MilkEditor::SayButton : Component, SettableTooltipClient
{
    explicit SayButton (MilkEditor& e) : ed (e) { setMouseCursor (MouseCursor::PointingHandCursor); setTitle ("Say moo"); setTooltip ("Say moo"); }
    void mouseDown (const MouseEvent&) override { ed.proc.setParam ("say", 1); ed.say ("THE COW SAYS", "MOO"); } void mouseUp (const MouseEvent&) override { ed.proc.setParam ("say", 0); }
    MilkEditor& ed;
};

#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
MilkEditor::MilkEditor (MilkProcessor& p) : CowEditor (p, 872, "MILKY-WAY", "PADS FROM OUTER GRASS", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "MILKY-WAY"), milk (p)
{
    auto st = std::make_unique<Stage> (*this); stage = st.get(); setScreen (std::move (st), 130);
    auto add = [this] (int k, float x, float y, float r, float ly, float font) { const String n = MilkProcessor::labels()[k]; addKnob ({ [n] { return n; }, [k] { return MilkProcessor::pid (k); }, x, y, r, ly, font, k, n }); };
    add (Shape, 249, 522, 46, 584, 25); add (Light, 364, 522, 46, 584, 25); add (Damp, 249, 627, 25, 665, 19); add (Spot, 364, 627, 25, 665, 19);
    add (Bow, 511, 522, 46, 584, 25); add (Blow, 640, 522, 46, 584, 25); add (Strike, 769, 522, 46, 584, 25); add (Texture, 511, 627, 25, 665, 19); add (Attack, 640, 627, 25, 665, 19); add (Release, 769, 627, 25, 665, 19);
    add (Moo, 926, 522, 46, 584, 25); add (Stray, 1055, 522, 46, 584, 25); add (Herd, 1184, 522, 46, 584, 25); add (Bull, 926, 627, 25, 665, 19); add (Space, 1055, 627, 25, 665, 19); add (Level, 1184, 627, 25, 665, 19);
    for (auto& q : specs) if (q.target == Spot) q.labelX = -6; else if (q.target == Texture) { q.labelX = 7; q.font = 18; } else if (q.target == Release) { q.labelX = -7; q.font = 18; }   // Platz fuer die Schrauben
    { auto& q = specs.back(); q.label = [] { return String ("MASTER"); }; q.id = [] { return String ("master"); }; q.mapName = "MASTER"; q.labelX = -4; q.font = 18; }   // LEVEL gehoert zum Preset, MASTER nicht. MAP trifft weiter das Ziel LEVEL
    add (Tune, 580, 742, 26, 791, 20);
    for (int i = 0; i < 4; ++i) addPress ({ 44, 478 + 46 * i, 118, 46 }, kModeNames[i], [this, i] { proc.setParam ("mode", (float) i); proc.dirty = true; static const char* t[] = { "DRUM, GLASS, BELL, GONG", "ONE STRING", "FIVE STRINGS PER KEY", "THE BULL IS HERE" }; say (kModeNames[i], t[i]); });
    addPress ({ 708, 710, 64, 64 }, "Hold", [this] { const bool h = proc.value ("hold") > 0.5f; proc.setParam ("hold", h ? 0.0f : 1.0f); say ("HOLD", h ? "OFF" : "NOTES KEEP FLOATING"); });
    addPress ({ 848, 710, 64, 64 }, "Random", [this] { proc.randomise(); flash = 6; stage->closeAll(); }); addPress ({ 1138, 710, 64, 64 }, "On", [this] { toggle ("on", "MILKY-WAY"); });
    finish(); sayButton = std::make_unique<SayButton> (*this); addToDevice (*sayButton, { 998, 705, 74, 74 });
    updates.attach (deviceArea(), *badge, screen->getBounds().reduced (3), pixelFace(), "milky-way", "MILKY-WAY", JucePlugin_VersionString);
}
int MilkEditor::lights() const { return roundToInt (proc.value ("mode")) | (proc.value ("hold") > 0.5f ? 4 : 0) | (proc.value ("say") > 0.5f ? 8 : 0) | (proc.value ("on") > 0.5f ? 16 : 0) | (proc.look << 5); }
String MilkEditor::knobText (int i) const
{
    const int k = specs[(size_t) i].target; if (k == Level) { const float d = Decibels::gainToDecibels (masterGain (proc.value ("master")), -60.0f); return d <= -59.9f ? String ("SILENT") : (d > 0.04f ? "+" : "") + String (std::abs (d) < 0.05f ? 0.0f : d, 1) + " DB"; } const float v = milk.normal (k); auto pc = [] (float x) { return String (roundToInt (x * 100)) + "%"; }; auto sec = [] (float s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 1) + " S"; }; const int mode = roundToInt (proc.value ("mode"));
    if (k == Attack) return sec (0.004f + 7 * v * v); if (k == Release) return sec (0.06f + 12 * v * v); if (k == Tune) { const int t = roundToInt (proc.value ("tune")); return (t > 0 ? "+" : "") + String (t) + " ST"; } if (k == Moo && v < 0.005f) return "SILENT COW";
    if (k == Texture) return pc (v) + (v < .2f ? " SAMPLES" : v < .45f ? " MALLET" : v < .75f ? " PLUCK" : " RAIN");
    if (k == Shape) { if (mode == Chord) { static const char* n[] = { "OCTAVES", "MINOR 7", "MINOR", "MINOR 9", "MINOR 11", "FIFTHS", "MAJOR 11", "MAJOR 9", "MAJOR", "MAJOR 7", "SUS 4" }; return n[MilkCore::chordIndex (v)]; } if (mode == Body) return pc (v) + (v < .2f ? " DRUM" : v < .34f ? " PURE" : v < .5f ? " GLASS" : v < .64f ? " METAL" : v < .8f ? " BELL" : " GONG"); }
    return pc (v);
}
void MilkEditor::paintPanel (Graphics& g)
{
    const int m = roundToInt (proc.value ("mode")); for (int i = 0; i < 4; ++i) { const float y = 502 + 46 * (float) i; if (i == m) light (g, { 68 - 19, y - 19, 38, 38 }, 1, true, 10); handText (g, kModeNames[i], 96, y, 19, 0, ink, 0.5f); }
    light (g, { 1212, 595, 16, 16 }, (float) jmin (10, hot) / 10.0f, true, 9);
    for (int i = 0; i < 8; ++i) light (g, { 90 + 52 * (float) i, 732, 20, 20 }, led[i], true, 9); handText (g, "COPIED COWS", 282, 791, 20, 1, ink);
    if (proc.value ("hold") > 0.5f) light (g, { 711, 713, 58, 58 }, 1, true, 12); if (flash > 0) light (g, { 851, 713, 58, 58 }, 1, true, 12); if (proc.value ("say") > 0.5f) light (g, { 1001, 708, 68, 68 }, 1, true, 14); if (proc.value ("on") > 0.5f) light (g, { 1141, 713, 58, 58 }, 1, true, 12);
    handText (g, "HOLD", 740, 791, 20, 1, ink); handText (g, "RANDOM", 880, 791, 20, 1, ink); handText (g, "SAY MOO", 1035, 791, 20, 1, ink); handText (g, "ON", 1170, 791, 20, 1, ink);
}
void MilkEditor::tickPanel()
{
    { const int was = hot; if (milk.core.shown.tooLoud.exchange (false)) hot = 15; else if (hot > 0) --hot; if (jmin (10, hot) != jmin (10, was)) redraw ({ 1198, 581, 44, 44 }); }
    for (int i = 0; i < 8; ++i) { const float v = milk.core.shown.env[(size_t) i].load(); if (std::abs (v - led[i]) > 0.03f || (v < 0.02f && led[i] >= 0.02f)) { led[i] = v < 0.02f ? 0 : v; redraw ({ 78 + 52 * i, 720, 44, 44 }); } }
}
