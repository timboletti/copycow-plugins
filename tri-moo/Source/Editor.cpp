#include "Editor.h"
#include "Stage.h"
using namespace cowui;
using namespace trimoo;

static const float middle[3] = { 225, 640, 1055 };
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
TriEditor::TriEditor (TriProcessor& p) : CowEditor (p, 872, "TRI-MOO", "THREE IS A HERD", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "TRI-MOO"), tri (p)
{
    auto st = std::make_unique<Stage> (*this); stage = st.get(); setScreen (std::move (st), 130);
    for (int c = 0; c < 3; ++c)
    {
        const float x = middle[c]; const String cow = kCowNames[c];
        auto add = [&] (const char* label, const char* id, float dx, float y, float r, float ly, float font, int target, const char* tip = "") { KnobSpec k { [label] { return String (label); }, [c, id] { return TriProcessor::cid (c, id); }, x + dx, y, r, ly, font, target < 0 ? -1 : c * kPerCow + target, cow + " " + label }; k.tip = [tip] { return String (tip); }; return k; };
        KnobSpec wheel { [] { return String ("SOUND"); }, [c] { return TriProcessor::soundId (c); }, x - 152, 520, 28, 576, 21, -1, cow + " SOUND" };
        wheel.changed = [this, c] { stage->spin (c, 1000000); tri.hear (c); redraw(); }; wheel.dropped = [this, c] { stage->spin (c, 1100); }; wheel.clicked = [this, c] { stage->openSounds (c); }; wheel.tip = [this, c] { return String (tips::sound[soundOf (c)].what) + " Turn for another sound, click for the list."; }; addKnob (wheel);
        const char* label[] = { "HARMO", "TIMBRE", "MORPH" }; const char* id[] = { "Harmo", "Timbre", "Morph" }; const float dx[] = { -70, 2, 74 };
        for (int k = 0; k < 3; ++k)
        {
            auto q = add (label[k], id[k], dx[k], 521, 31, 576, 21, Harmo + k);
            q.tip = [this, c, k] { const auto& t = tips::sound[soundOf (c)]; return String (k == 0 ? t.harmo : k == 1 ? t.timbre : t.morph); };
            addKnob (q);
        }
        addKnob (add ("TUNE", "Tune", -70, 626, 25, 667, 20, Tune, "Pitch in semitones, two octaves up or down.")); { auto q = add ("DECAY", "Decay", 146, 521, 31, 576, 21, Decay, "How long each note rings. All the way right it holds until you let go."); addKnob (q); } { auto q = add ("BLEND", "Aux", 2, 626, 25, 667, 20, Aux); q.tip = [this, c] { return String (tips::sound[soundOf (c)].blend) + " 0 is the normal sound."; }; addKnob (q); } addKnob (add ("LEVEL", "Level", 74, 626, 25, 667, 20, Level, "How loud this cow is.")); { auto q = add ("PAN", "Pan", 146, 626, 25, 667, 20, -1, "Places this cow left or right. Double-click puts it back in its spot."); q.target = kPanTarget + c; addKnob (q); }
        addPress ({ (int) x - 179, 599, 54, 54 }, cow + " on", [this, c] { stage->toggle (c, "On", "ON", "AWAKE", "ASLEEP"); }, "Wakes " + cow + " up or sends it to sleep.");
    }
    auto global = [this] (const char* label, const char* id, float x, float r, int target, const char* tip) { KnobSpec k { [label] { return String (label); }, [id] { return String (id); }, x, 742, r, 791, 20, target, label }; k.tip = [tip] { return String (tip); }; addKnob (k); };
    global ("FILTER", "filter", 546, 33, kFilterTarget, "Low-pass filter for all three. Left is dark, all the way right is open."); global ("DRIVE", "drive", 642, 27, kDriveTarget, "Overdrive for all three, from warm to rough. 0 is off.");
    global ("WIDE", "wide", 728, 27, kWideTarget, "Spreads all three left and right. The bass stays in the middle, and in mono it disappears."); global ("CHASE", "chase", 450, 27, -1, "Every hit of BULL pushes COW and CALF down, like sidechain. 0 is off.");
    global ("MASTER", "master", 1022, 33, -1, "Overall volume. Double-click is 0 dB. If the red light comes on, turn it down. Presets leave it alone.");
    const char* modeTips[] = { "Every key wakes all three: BULL an octave below, CALF an octave above.", "Low keys are BULL, the middle is COW, high keys are CALF. Chords are shared out.", "The cows take turns, one note each." };
    for (int i = 0; i < 3; ++i) addPress ({ 89 + 92 * i, 713, 58, 58 }, kModeNames[i], [this, i] { proc.setParam ("mode", (float) i); proc.dirty = true; }, modeTips[i]);
    addPress ({ 842, 710, 64, 64 }, "Random", [this] { proc.randomise(); flash = 6; stage->closeAll(); }, "Rolls three new sounds. Cows with LOCK stay as they are, and so does MASTER."); addPress ({ 1116, 710, 64, 64 }, "On", [this] { toggle ("on", "TRI-MOO"); }, "Turns TRI-MOO on or off.");
    finish();
    updates.attach (*badge->getParentComponent(), *badge, { 43, 133, 1194, 290 }, pixelFace(), "tri-moo", "TRI-MOO", JucePlugin_VersionString);
}
int TriEditor::lights() const { int v = roundToInt (proc.value ("mode")) | (proc.value ("on") > 0.5f ? 8 : 0); for (int c = 0; c < 3; ++c) v |= (proc.value (TriProcessor::cid (c, "On")) > 0.5f ? 16 << c : 0) | roundToInt (proc.value (TriProcessor::soundId (c))) << (10 + 5 * c); return v; }
String TriEditor::knobText (int i) const
{
    auto pc = [] (float v) { return String (roundToInt (v * 100)) + "%"; };
    if (i >= 27) switch (i - 27) { case 0: { const float hz = cutoffHz (proc.value ("filter")); return hz > 999 ? String (hz / 1000, 1) + " KHZ" : String (roundToInt (hz)) + " HZ"; } case 1: return pc (proc.value ("drive")); case 2: return pc (proc.value ("wide")); case 3: return pc (proc.value ("chase")); default: { const float g = masterGain (proc.value ("master")), d = Decibels::gainToDecibels (g, -60.0f); return d <= -59.9f ? String ("SILENT") : (d > 0.04f ? "+" : "") + String (std::abs (d) < 0.05f ? 0.0f : d, 1) + " DB"; } }
    const int c = i / 9, k = i % 9; const int sound = roundToInt (proc.value (TriProcessor::soundId (c))), e = kEngineOf[sound]; if (k == 0) return kSoundNames[sound];
    if (k <= 3) { const float now = proc.value (specs[(size_t) i].id()); if (k == 1 && e >= 2 && e <= 4) return tri.patchName (e - 2, now); return pc (now); }
    const float v = proc.value (specs[(size_t) i].id()); if (k == 4) return (v > 0 ? "+" : "") + String (roundToInt (v)) + " ST"; if (k == 5 && v >= PlaitsVoice::hold) return "HOLD"; if (k == 8) { const int d = roundToInt (v * 100) - 50; return d == 0 ? String ("CENTER") : (d < 0 ? "LEFT " : "RIGHT ") + String (std::abs (d) * 2); } return pc (v);
}
void TriEditor::paintPanel (Graphics& g)
{
    for (int c = 0; c < 3; ++c)
    {
        const float x = middle[c]; const int s = roundToInt (proc.value (TriProcessor::soundId (c)));
        for (int k = 0; k < kSounds; ++k) { const float a = degreesToRadians (-135.0f + 270.0f * (float) k / 23); const Point<float> m (x - 152, 520); g.setColour (k == s ? Colour (0xffe0140a) : ink); g.drawLine (Line<float> (m.getPointOnCircumference (32.5f, a), m.getPointOnCircumference (37.5f, a)), k == s ? 3.0f : k % 6 ? 1.4f : 2.6f); }
        for (int k = 0; k < 2; ++k) light (g, { x - 42 + 144 * (float) k, 473, 16, 16 }, jlimit (0.0f, 1.0f, led[c] * 1.3f - (float) k * 0.3f), true, 8);
        if (proc.value (TriProcessor::cid (c, "On")) > 0.5f) light (g, { x - 176, 602, 48, 48 }, 1, true, 10);
        handText (g, "ON", x - 152, 667, 20, 1, ink);
    }
    const int m = roundToInt (proc.value ("mode")); for (int i = 0; i < 3; ++i) { if (i == m) light (g, { 92 + 92 * (float) i, 716, 52, 52 }, 1, true, 10); handText (g, kModeNames[i], 118 + 92 * (float) i, 791, 20, 1, ink); }
    g.setColour (ink.withAlpha (0.28f)); for (float x : { 374.0f, 798.0f, 948.0f }) g.fillRect (x - 0.75f, 716.0f, 1.5f, 80.0f);   // Spielweise, Klang, Zufall, Ausgang
    light (g, { 1067, 709, 16, 16 }, (float) jmin (10, hot) / 10.0f, true, 9);
    if (flash > 0) light (g, { 845, 713, 58, 58 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 1119, 713, 58, 58 }, 1, true, 12);
    handText (g, "RANDOM", 874, 791, 20, 1, ink); handText (g, "ON", 1148, 791, 20, 1, ink);
}
void TriEditor::tickPanel()
{
    { const int was = hot; if (tri.engine.tooLoud.exchange (false)) hot = 15; else if (hot > 0) --hot; if (jmin (10, hot) != jmin (10, was)) redraw ({ 1053, 696, 44, 42 }); }
    for (int c = 0; c < 3; ++c) { const float v = jlimit (0.0f, 1.0f, tri.engine.sounding[(size_t) c].load() * 1.6f); if (std::abs (v - led[c]) > 0.04f || (v < 0.02f && led[c] >= 0.02f)) { led[c] = v < 0.02f ? 0 : v; redraw ({ (int) middle[c] - 52, 462, 180, 36 }); } }
}
