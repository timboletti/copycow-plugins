#include "Editor.h"
#include "Stage.h"
#include <tuple>
using namespace cowui;
using namespace milky;

static const char* const kModeNames[] = { "TONE", "STRING", "CHORD", "DARK" };

// Pegel im eigenen Fenster: was links und rechts herauskommt
struct MilkEditor::Meter : Component, SettableTooltipClient
{
    explicit Meter (MilkProcessor& p) : en (p.core.shown) { setTitle ("Level"); setTooltip ("How loud it comes out, left and right. Pink at the top means it is too loud: turn MASTER down."); }
    static constexpr int count = 26;
    void tick()
    {
        const int now = en.tapPos.load(); const bool runs = now != last; last = now; float top[2] {}; if (runs) for (int i = 1; i < 2048; ++i) { top[0] = jmax (top[0], std::abs (en.heard (0, now - i))); top[1] = jmax (top[1], std::abs (en.heard (1, now - i))); }
        if (en.tooLoud.exchange (false)) hot = 20; else if (hot > 0) --hot;
        for (int k = 0; k < 2; ++k) { const float want = jlimit (0.0f, 1.0f, (Decibels::gainToDecibels (top[k], -60.0f) + 42) / 42); level[k] += (want - level[k]) * (want > level[k] ? 0.6f : 0.18f); peak[k] = jmax (level[k], peak[k] - 0.007f); }
        std::array<int, 5> next { bars (level[0]), bars (level[1]), bars (peak[0]), bars (peak[1]), hot > 0 ? 1 : 0 }; if (next != shown) { shown = next; repaint(); }
    }
    static int bars (float v) { return roundToInt (v * count); }
    void paint (Graphics& g) override
    {
        g.setColour (dark); g.fillRect (2, 2, getWidth() - 4, getHeight() - 4);
        for (int k = 0; k < 2; ++k)
        {
            const float x = k ? 24.0f : 7.0f; for (int i = 0; i < count; ++i) { const bool lit = i < shown[(size_t) k] || i == shown[(size_t) k + 2] - 1 || (i > 23 && shown[4]); g.setColour ((i > 23 ? pink : i > 18 ? yellow : mint).withAlpha (lit ? 1.0f : 0.16f)); g.fillRect (x, 215 - (float) i * 8, 13.0f, 5.5f); }
            text (g, k ? "R" : "L", x + 6.5f, 241, pale, 18, 1);
        }
        g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < getHeight() - 3; y += 3) g.fillRect (2, y, getWidth() - 4, 1);
    }
    milky::Shown& en; float level[2] {}, peak[2] {}; std::array<int, 5> shown {}; int last = 0, hot = 0;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
namespace
{
constexpr float top = 548, low = 774, topName = 574, lowName = 800;   // Unterkante aller Regler und Knoepfe je Reihe und die Mitte ihrer Schrift: so ist der Abstand zur Schrift ueberall gleich
struct Tap { const char *id, *name; float x, y, r, font; }; const Tap taps[] = { { "say", "SAY MOO", 72, low, 28, 22 }, { "hold", "HOLD", 1072, top, 26, 20 }, { "", "RANDOM", 910, low, 32, 22 }, { "auto", "AUTO GAIN", 1026, low, 24, 18 }, { "on", "ON", 1196, low, 32, 24 } };
float modeY (int i) { return 458 + 38 * (float) i; }
struct K { int k; float x, y, r, font; const char* tip; }; const K knobs[] = {
    { Shape, 244, top, 50, 28, "Changes what you play: from drum to gong in TONE, the chord in CHORD, the filter in DARK." }, { Light, 336, top, 36, 24, "Dark on the left, bright on the right." }, { Damp, 406, top, 28, 20, "How fast the sound dies away. Left rings for a long time." }, { Spot, 474, top, 28, 20, "Tone color, like bowing a string near its end or in the middle." },
    { Bow, 564, top, 36, 24, "Bows the sound, long and steady. 0 is off. Mix it with AIR and HIT." }, { Blow, 641, top, 36, 24, "Blows the sound, soft and breathy. 0 is off. Mix it with BOW and HIT." }, { Strike, 718, top, 36, 24, "Hits the sound once per note. 0 is off. Mix it with BOW and AIR." }, { Texture, 796, top, 28, 20, "What AIR and HIT are made of: samples, mallets, plucks, then rain." },
    { Attack, 894, top, 28, 18, "How slowly BOW and AIR fade in. HIT always comes at once." }, { Release, 978, top, 28, 18, "How long a note stays after you let go." },
    { Moo, 157, low, 50, 28, "The sound slowly opens and closes its mouth and bends in pitch. 0 is off." }, { Stray, 272, low, 36, 24, "Every note wanders a little on its own, in pitch, tone and loudness. 0 is off." }, { Herd, 354, low, 36, 24, "Two slightly detuned copies of every note, left and right." }, { Bull, 427, low, 28, 22, "Adds a low note underneath. 0 is off." }, { Space, 501, low, 36, 22, "From dry to outer space." },
    { Glide, 1138, top, 28, 20, "Notes slide over from the ones before, chords too. More is slower. Presets and RANDOM leave it alone." }, { Tune, 1202, top, 28, 20, "Moves everything up or down in semitones." }, { Level, 1120, low, 36, 22, "Overall volume, up to +6 dB. Presets and RANDOM leave it alone." },
    { Drunk, 604, low, 36, 22, "Every note misses at first, finds its pitch and keeps swaying from side to side. 0 is sober." }, { Stoned, 694, low, 36, 22, "Slow, dark and a bit wobbly. Now and then it nods off for a second. 0 is sober." }, { Spaced, 790, low, 36, 19, "Everything floats up an octave, again and again, into a huge room. 0 is off." } };
}
MilkEditor::MilkEditor (MilkProcessor& p) : CowEditor (p, 899, "MILKY-WAY", "PADS FROM OUTER GRASS", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "MILKY-WAY"), milk (p)
{
    auto st = std::make_unique<Stage> (*this); stage = st.get(); setScreen (std::move (st), 130); meter = std::make_unique<Meter> (p); place (*meter, { 1180, 130, 44, 250 });
    // LEVEL gehoert zum Preset, der Regler MASTER nicht. MAP trifft weiter das Ziel LEVEL
    for (auto& q : knobs) { const String n = MilkProcessor::labels()[q.k], id = q.k == Level ? String ("master") : MilkProcessor::pid (q.k); addKnob ({ [n] { return n; }, [id] { return id; }, q.x, q.y - q.r, q.r, q.y < 600 ? topName : lowName, q.font, q.k, n, String (q.tip) + " Double-click resets it." }); }
    static const char* const says[] = { "DRUM, GLASS, BELL, GONG", "ONE STRING", "FIVE STRINGS PER KEY", "THE BULL IS HERE" }; static const char* const tips[] = { "A ringing body. SHAPE goes from drum to glass, metal, bell and gong.", "One string. SHAPE makes it stiff and crooked.", "Five strings on every key. SHAPE picks the chord.", "A dark, growling voice. SHAPE changes its filter." };
    for (int i = 0; i < 4; ++i) addPress (Rectangle<float> (42, modeY (i) - 19, 126, 38).toNearestInt(), kModeNames[i], [this, i] { proc.setParam ("mode", (float) i); proc.dirty = true; say (kModeNames[i], says[i]); }, tips[i]);
    auto tap = [this] (int i, std::function<void()> f, const String& tip, std::function<void()> up = {}) { const auto& t = taps[i]; addPress (Rectangle<float> (2 * t.r + 8, 2 * t.r + 8).withCentre ({ t.x, t.y - t.r }).toNearestInt(), t.name, std::move (f), tip, std::move (up)); };
    tap (0, [this] { proc.setParam ("say", 1); say ("THE COW SAYS", "MOO"); }, "One moo, even without a key.", [this] { proc.setParam ("say", 0); });   // gilt, solange gedrueckt wird
    tap (1, [this] { const bool h = proc.value ("hold") > 0.5f; proc.setParam ("hold", h ? 0.0f : 1.0f); say ("HOLD", h ? "OFF" : "NOTES KEEP FLOATING"); }, "Notes keep going after you let go. Press the same key again to end one.");
    tap (2, [this] { proc.randomise(); flash = 6; stage->browser = false; }, "Rolls a whole new sound."); tap (3, [this] { toggle ("auto", "AUTO GAIN"); }, "Keeps the loudness steady when you change the sound. How hard you play still counts."); tap (4, [this] { toggle ("on", "MILKY-WAY"); }, "Sound on or off.");
    finish(); attachLamp (updates, "milky-way");
    hood.attach (*badge->getParentComponent(), *badge, pixelFace(), "MILKY-WAY", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); milk.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
MilkEditor::~MilkEditor() = default;
int MilkEditor::lights() const { return roundToInt (proc.value ("mode")) | (proc.value ("hold") > 0.5f ? 4 : 0) | (proc.value ("say") > 0.5f ? 8 : 0) | (proc.value ("on") > 0.5f ? 16 : 0) | (proc.value ("auto") > 0.5f ? 32 : 0) | (proc.look << 6); }
String MilkEditor::knobText (int i) const
{
    const int k = specs[(size_t) i].target; if (k == Level) { const float d = Decibels::gainToDecibels (masterGain (proc.value ("master")), -60.0f); return d <= -59.9f ? String ("SILENT") : (d > 0.04f ? "+" : "") + String (std::abs (d) < 0.05f ? 0.0f : d, 1) + " DB"; } const float v = milk.normal (k); auto pc = [] (float x) { return String (roundToInt (x * 100)) + "%"; }; auto sec = [] (float s) { return s < 1 ? String (roundToInt (s * 1000)) + " MS" : String (s, 1) + " S"; }; const int mode = roundToInt (proc.value ("mode"));
    if (k == Attack) return sec (0.004f + 7 * v * v); if (k == Glide) return v < 0.005f ? String ("OFF") : sec (milky::MilkCore::glideTime (v)); if (k == Release) return sec (0.06f + 12 * v * v); if (k == Tune) { const int t = roundToInt (proc.value ("tune")); return (t > 0 ? "+" : "") + String (t) + " ST"; } if (k == Moo && v < 0.005f) return "SILENT COW"; if ((k == Drunk || k == Stoned) && v < 0.005f) return "SOBER"; if (k == Spaced && v < 0.005f) return "ON THE GROUND";
    if (k == Texture) return pc (v) + (v < .2f ? " SAMPLES" : v < .45f ? " MALLET" : v < .75f ? " PLUCK" : " RAIN");
    if (k == Shape) { if (mode == Chord) { static const char* n[] = { "OCTAVES", "MINOR 7", "MINOR", "MINOR 9", "MINOR 11", "FIFTHS", "MAJOR 11", "MAJOR 9", "MAJOR", "MAJOR 7", "SUS 4" }; return n[MilkCore::chordIndex (v)]; } if (mode == Body) return pc (v) + (v < .2f ? " DRUM" : v < .34f ? " PURE" : v < .5f ? " GLASS" : v < .64f ? " METAL" : v < .8f ? " BELL" : " GONG"); }
    return pc (v);
}
void MilkEditor::paintPanel (Graphics& g)
{
    for (auto& t : { std::tuple<const char*, float, float> { "SOUND", 34, 409 }, { "TIMBRE", 192, 409 }, { "PLAY", 528, 409 }, { "FADE", 864, 409 }, { "KEYS", 1044, 409 }, { "COW", 34, 635 }, { "SPACE", 240, 635 }, { "MOOD", 566, 635 }, { "LUCK", 866, 635 }, { "OUTPUT", 984, 635 } }) tag (g, std::get<0> (t), std::get<1> (t), std::get<2> (t));
    const int m = roundToInt (proc.value ("mode")); for (int i = 0; i < 4; ++i) { const float y = modeY (i); if (i == m) light (g, { 62 - 15, y - 15, 30, 30 }, 1, true, 9); handText (g, kModeNames[i], 88, y, 20, 0, ink, 0.5f); }
    for (auto& t : taps) { if (t.id[0] ? proc.value (t.id) > 0.5f : flash > 0) light (g, { t.x - t.r, t.y - 2 * t.r, 2 * t.r, 2 * t.r }, 1, true, 11); handText (g, t.name, t.x, t.y < 600 ? topName : lowName, t.font, 1, ink); }
}
void MilkEditor::tickPanel() { meter->setAlpha (proc.value ("on") > 0.5f ? 1.0f : 0.35f); meter->tick(); }
