#include "Editor.h"
#include "Stage.h"
using namespace cowui;
using namespace trimoo;

static const float middle[3] = { 225, 640, 1055 };
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
TriEditor::TriEditor (TriProcessor& p) : CowEditor (p, 924, "TRI-MOO", "THREE IS A HERD", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "TRI-MOO"), tri (p)
{
    auto st = std::make_unique<Stage> (*this); stage = st.get(); setScreen (std::move (st), 130);
    for (int c = 0; c < 3; ++c)
    {
        const float x = middle[c]; const String cow = kCowNames[c];
        auto add = [&] (const char* label, const char* id, float dx, float y, float r, float ly, float font, int target, const char* tip = "") { KnobSpec k { [label] { return String (label); }, [c, id] { return TriProcessor::cid (c, id); }, x + dx, y, r, ly, font, target < 0 ? -1 : c * kPerCow + target, cow + " " + label }; k.tip = [tip] { return String (tip); }; return k; };
        KnobSpec wheel { [] { return String ("SOUND"); }, [c] { return TriProcessor::soundId (c); }, x - 158, 534, 25, 583, 16.5f, kSoundTarget + c, cow + " SOUND" };
        wheel.changed = [this, c] { stage->spin (c, 1000000); tri.hear (c); redraw(); }; wheel.dropped = [this, c] { stage->spin (c, 1100); }; wheel.clicked = [this, c] { stage->openSounds (c); }; wheel.tip = [this, c] { return String (tips::sound[soundOf (c)].what) + " Turn for another sound, click for the list."; }; addKnob (wheel);
        const char* label[] = { "HARMO", "TIMBRE", "MORPH" }; const char* id[] = { "Harmo", "Timbre", "Morph" }; const float dx[] = { -90, -28, 34 };
        for (int k = 0; k < 3; ++k)
        {
            auto q = add (label[k], id[k], dx[k], 535, 26, 583, 16.5f, Harmo + k);
            q.tip = [this, c, k] { const auto& t = tips::sound[soundOf (c)]; return String (k == 0 ? t.harmo : k == 1 ? t.timbre : t.morph); };
            addKnob (q);
        }
        addKnob (add ("TUNE", "Tune", -59, 634, 24, 681, 18, Tune, "Pitch in semitones, two octaves up or down.")); { auto q = add ("DECAY", "Decay", 158, 535, 26, 583, 16.5f, Decay, "How long each note rings. All the way right it holds until you let go, then rings out slowly."); q.labelX = 3; addKnob (q); } { auto q = add ("BLEND", "Aux", 3, 634, 24, 681, 18, Aux); q.tip = [this, c] { return String (tips::sound[soundOf (c)].blend) + " 0 is the normal sound."; }; addKnob (q); } addKnob (add ("LEVEL", "Level", 65, 634, 24, 681, 18, Level, "How loud this cow is.")); { auto q = add ("PAN", "Pan", 127, 634, 24, 681, 18, -1, "Places this cow left or right. Double-click puts it back in its spot."); q.target = kPanTarget + c; addKnob (q); }
        { auto q = add ("ATTACK", "Attack", 96, 535, 26, 583, 16.5f, -1, "Fades each note in, for pads and soft starts. 0 is off."); q.labelX = 1; q.target = kAttackTarget + c; addKnob (q); }
        addPress ({ (int) x - 185, 607, 54, 54 }, cow + " on", [this, c] { stage->toggle (c, "On", "ON", "AWAKE", "ASLEEP"); }, "Wakes " + cow + " up or sends it to sleep.");
    }
    auto global = [this] (const char* label, const char* id, float x, float r, int target, const char* tip) { const bool chase = target == kChaseTarget || target == kChaseTarget + 1; KnobSpec k { [label] { return String (label); }, [id] { return String (id); }, x, 789, r, 839, x > 480 ? 17.0f : 19.0f, target, chase ? "CHASE " + String (label) : String (label) }; k.tip = [tip] { return String (tip); }; addKnob (k); };
    global ("FILTER", "filter", 488, 25, kFilterTarget, "Low-pass filter for all three. Left is dark, all the way right is open."); global ("DRIVE", "drive", 554, 25, kDriveTarget, "Overdrive for all three, from warm to rough. 0 is off.");
    global ("WIDE", "wide", 620, 25, kWideTarget, "Spreads all three left and right. The bass stays in the middle, and in mono it disappears."); global ("COW", "chase", 311, 25, kChaseTarget, "CHASE: every hit of BULL pushes COW down for a moment, like sidechain. 0 is off."); global ("CALF", "chase2", 386, 25, kChaseTarget + 1, "CHASE: every hit of BULL pushes CALF down for a moment, like sidechain. 0 is off.");
    global ("MASTER", "master", 1128, 27, kMasterTarget, "Overall volume. Double-click is 0 dB. If the meter hits red, turn it down. Presets leave it alone.");
    global ("DRUNK", "drunk", 718, 25, kMoodTarget, "The cows miss their notes, find them, and sway on. Each staggers her own way. 0 is sober."); global ("STONED", "stoned", 791, 25, kMoodTarget + 1, "Late, dull and sinking. Now and then a cow gets stuck on her note and slides way down. 0 is off.");
    global ("SPACED OUT", "spaced", 876, 25, kMoodTarget + 2, "Notes come back as echoes in time with the song, an octave up, from cow to cow and side to side. 0 is off.");
    const char* modeTips[] = { "Every key wakes all three: BULL an octave below, CALF an octave above.", "Low keys are BULL, the middle is COW, high keys are CALF. Chords are shared out.", "The cows take turns, one note each." };
    for (int i = 0; i < 3; ++i) addPress ({ 44 + 69 * i, 761, 56, 56 }, kModeNames[i], [this, i] { proc.setParam ("mode", (float) i); proc.dirty = true; }, modeTips[i]);
    addPress ({ 971, 757, 64, 64 }, "Random", [this] { proc.randomise(); flash = 6; stage->closeAll(); }, "Rolls three new sounds. Cows with LOCK stay as they are, and so does MASTER."); addPress ({ 445, 34, 390, 52 }, "Level", [this] { say ("LOUDEST", loudest < 0.001f ? String ("SILENT") : String (Decibels::gainToDecibels (loudest), 1) + " DB"); loudest = 0; }, "How loud TRI-MOO is, left and right. Click for the loudest peak so far."); addPress ({ 1180, 757, 64, 64 }, "On", [this] { toggle ("on", "TRI-MOO"); }, "Turns TRI-MOO on or off.");
    finish();
    updates.attach (*badge->getParentComponent(), *badge, { 43, 133, 1194, 290 }, pixelFace(), "tri-moo", "TRI-MOO", JucePlugin_VersionString);
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "TRI-MOO", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); tri.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
int TriEditor::lights() const { int v = roundToInt (proc.value ("mode")) | (proc.value ("on") > 0.5f ? 8 : 0); for (int c = 0; c < 3; ++c) v |= (proc.value (TriProcessor::cid (c, "On")) > 0.5f ? 16 << c : 0) | roundToInt (proc.value (TriProcessor::soundId (c))) << (10 + 5 * c); return v; }
String TriEditor::knobText (int i) const
{
    auto pc = [] (float v) { return String (roundToInt (v * 100)) + "%"; };
    if (i >= 30) switch (i - 30) { case 0: { const float hz = cutoffHz (proc.value ("filter")); return hz > 999 ? String (hz / 1000, 1) + " KHZ" : String (roundToInt (hz)) + " HZ"; } case 1: return pc (proc.value ("drive")); case 2: return pc (proc.value ("wide")); case 3: return "CHASE " + pc (proc.value ("chase")); case 4: return "CHASE " + pc (proc.value ("chase2")); case 6: case 7: case 8: { const float v = proc.value (kMoodIds[i - 36]); return v < 0.005f ? String ("OFF") : pc (v); } default: { const float g = masterGain (proc.value ("master")), d = Decibels::gainToDecibels (g, -60.0f); return d <= -59.9f ? String ("SILENT") : (d > 0.04f ? "+" : "") + String (std::abs (d) < 0.05f ? 0.0f : d, 1) + " DB"; } }
    const int c = i / 10, k = i % 10; const int sound = roundToInt (proc.value (TriProcessor::soundId (c))), e = kEngineOf[sound]; if (k == 0) return kSoundNames[sound];
    if (k <= 3) { const float now = proc.value (specs[(size_t) i].id()); if (k == 1 && e >= 2 && e <= 4) return tri.patchName (e - 2, now); return pc (now); }
    const float v = proc.value (specs[(size_t) i].id()); if (k == 4) return (v > 0 ? "+" : "") + String (roundToInt (v)) + " ST"; if (k == 5 && v >= PlaitsVoice::hold) return "HOLD"; if (k == 9) { const float sec = PlaitsVoice::attackSeconds (v); return sec <= 0 ? String ("OFF") : sec < 1 ? String (roundToInt (sec * 1000)) + " MS" : String (sec, 1) + " S"; } if (k == 8) { const int d = roundToInt (v * 100) - 50; return d == 0 ? String ("CENTER") : (d < 0 ? "LEFT " : "RIGHT ") + String (std::abs (d) * 2); } return pc (v);
}
void TriEditor::paintPanel (Graphics& g)
{
    for (int c = 0; c < 3; ++c)
    {
        const float x = middle[c]; const int s = roundToInt (proc.value (TriProcessor::soundId (c)));
        for (int k = 0; k < kSounds; ++k) { const float a = degreesToRadians (-135.0f + 270.0f * (float) k / 23); const Point<float> m (x - 158, 534); const bool live = k == heard[c]; g.setColour (k == s ? Colour (0xffe0140a) : live ? Colour (0xff00a88c) : ink); g.drawLine (Line<float> (m.getPointOnCircumference (29.5f, a), m.getPointOnCircumference (34.0f, a)), k == s || live ? 3.0f : k % 6 ? 1.4f : 2.6f); }
        for (int k = 0; k < 2; ++k) light (g, { x - 67 + 186 * (float) k, 474, 16, 16 }, jlimit (0.0f, 1.0f, led[c] * 1.3f - (float) k * 0.3f), true, 8);
        if (proc.value (TriProcessor::cid (c, "On")) > 0.5f) light (g, { x - 181, 611, 46, 46 }, 1, true, 10);
        handText (g, "ON", x - 158, 681, 19, 1, ink); tag (g, kCowNames[c], x - 191, 461);
    }
    const int m = roundToInt (proc.value ("mode")); for (int i = 0; i < 3; ++i) { if (i == m) light (g, { 48 + 69 * (float) i, 765, 48, 48 }, 1, true, 10); handText (g, kModeNames[i], 73 + 68 * (float) i, 839, 17.5f, 1, ink); }
    paintMeter (g); tag (g, "KEYS", 34, 724); tag (g, "CHASE", 281, 724); tag (g, "EFFECT", 449, 724); tag (g, "MOOD", 684, 724); tag (g, "LUCK", 955, 724); tag (g, "OUTPUT", 1084, 724);
    if (flash > 0) light (g, { 974, 760, 58, 58 }, 1, true, 12); if (proc.value ("on") > 0.5f) light (g, { 1183, 760, 58, 58 }, 1, true, 12);
    handText (g, "RANDOM", 1003, 839, 17, 1, ink); handText (g, "ON", 1212, 839, 17, 1, ink);
}
// Stereo-Pegel im kleinen Display oben, so breit wie eine Kuh: 47 Felder von -42 bis 0 dB, das letzte leuchtet rot, wenn es zu laut ist
void TriEditor::paintMeter (Graphics& g)
{
    const float X = 445, Y = 34, X0 = X + 26, step = 7.45f; g.setColour (Colour (0xff0b0820)); g.fillRect (X, Y, 390.0f, 52.0f);
    for (int k = 0; k < 2; ++k)
    {
        const float y = Y + 5 + 15 * (float) k; text (g, k ? "R" : "L", X + 13, y + 11, pale, 17, 1);
        for (int i = 0; i < 48; ++i) { const bool lit = i == 47 ? bars[4] > 0 : i < bars[(size_t) k] || (i > 0 && i == bars[(size_t) k + 2] - 1); g.setColour ((i == 47 ? Colour (0xffff3b30) : i > 38 ? pink : i > 30 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (X0 + step * (float) i, y, 5.4f, 12.0f); }
    }
    for (int q : { -40, -30, -20, -10, -5, 0 }) text (g, String (q), X0 + step * 47 * (float) (q + 42) / 42, Y + 48, pale.withAlpha (0.8f), 15, 1);
    g.setColour (Colours::black.withAlpha (0.25f)); for (float y = Y + 2; y < Y + 52; y += 3) g.fillRect (X, y, 390.0f, 1.0f);
}
void TriEditor::tickPanel()
{
    if (tri.engine.tooLoud.exchange (false)) hot = 30; else if (hot > 0) --hot;
    for (int k = 0; k < 2; ++k) { const float v = tri.engine.meter[(size_t) k].exchange (0); loudest = jmax (loudest, v); const float want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (v, -60.0f) + 42) / 42); meter[k] += (want - meter[k]) * (want > meter[k] ? 0.8f : 0.2f); top[k] = jmax (meter[k], top[k] - 0.008f); }
    { auto n = [] (float v) { return roundToInt (v * 47); }; const std::array<int, 5> now { n (meter[0]), n (meter[1]), n (top[0]), n (top[1]), hot > 0 }; if (now != bars) { bars = now; redraw ({ 445, 34, 390, 52 }); } }
    for (int c = 0; c < 3; ++c) if (const int now = tri.moved (kSoundTarget + c) ? tri.engine.heard[(size_t) c].load() : -1; now != heard[c]) { heard[c] = now; redraw ({ (int) middle[c] - 196, 496, 76, 76 }); }   // tuerkiser Strich am Rad: dieser Klang spielt gerade
    for (int c = 0; c < 3; ++c) { const float v = jlimit (0.0f, 1.0f, tri.engine.sounding[(size_t) c].load() * 1.6f); if (std::abs (v - led[c]) > 0.04f || (v < 0.02f && led[c] >= 0.02f)) { led[c] = v < 0.02f ? 0 : v; redraw ({ (int) middle[c] - 78, 463, 224, 36 }); } }
}
