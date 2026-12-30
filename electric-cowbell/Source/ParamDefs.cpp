#include "ParamDefs.h"
#include "dsp/milkshake.h"
#include <cctype>
#include <cstdlib>
#include <cstring>
#include <deque>

namespace zap
{
using K = Kind; using GR = Group; using F = Fmt;

const std::vector<Def>& channelDefs()
{
    static const std::vector<Def> d = {
    // ---------------------------------------------------------------- original panel
    { "mode","Osc Mode","OSC MODE",GR::Osc,K::Choice,F::Text,0,5,0,0,false,true,
      {"A  Single","B  FM","C  Mix","D  Mix, hit sweep","E  FM + noise","F  Noise"},
      "A one tone. B one bends the other. C two tones. D two, harder hits start higher. E thin metal. F noise." },
    { "tune","Tune","TUNE",GR::Tune,K::Float,F::TuneHz,0,10,3.0f,0,false,true,{},"Pitch of both oscillators and the filter with them. Higher tuning also shortens the decay." },
    { "decay","Decay","DECAY",GR::Env,K::Float,F::DecayTime,0,10,6.0f,0,false,true,{},"How long the hit rings." },
    { "width","Width","WIDTH",GR::Filter,K::Float,F::Panel,0,10,3.5f,0,false,true,{},"How far the hit opens the filter. The filter starts high and closes as the hit fades." },
    { "sweep_speed","Sweep Speed","SPEED",GR::Sweep,K::Float,F::SweepTime,0,10,6.5f,0,false,true,{},"How fast the pitch travels from TUNE to its final pitch. No effect in mode D." },
    { "sweep_range","Sweep Range","RANGE",GR::Sweep,K::Float,F::SweepRange,0,10,0,0,false,true,{},"How far the pitch travels. At zero there is no sweep. No effect in mode D." },
    { "sweep_dir","Sweep Direction","SWEEP",GR::Sweep,K::Choice,F::Text,0,1,1,0,false,true,{"Up","Down"},"Direction of the pitch sweep." },
    { "lfo_speed","LFO Speed","SPEED",GR::Lfo,K::Float,F::LfoHz,0,10,5.0f,0,false,true,{},"LFO rate. Also decides which pitches S/H catches." },
    { "lfo_depth","LFO Depth","DEPTH",GR::Lfo,K::Float,F::LfoDepth,0,10,0,0,false,true,{},"How far the LFO moves the pitch. At zero it is off." },
    { "lfo_wave","LFO Wave","LFO",GR::Lfo,K::Choice,F::Text,0,1,1,0,false,true,{"Square","Triangle"},"Square jumps between two pitches, triangle glides." },
    { "sh","Sample & Hold","S/H",GR::SampleHold,K::Bool,F::Text,0,1,0,0,false,true,{"Off","On"},"Each hit catches the LFO where it is and holds that pitch. Works with DEPTH at zero, too." },
    { "output","Output","VOLUME",GR::Mix,K::Float,F::OutDb,0,10,7.0f,0,false,false,{},"Channel level." },
    { "sense","Sensitivity","SENSE",GR::Setup,K::Float,F::Panel,0,10,5.0f,0,false,false,{},"Trigger input sensitivity. Low: only hard hits get through. High: every hit is a full hit." },
    { "mute","Mute","MUTE",GR::Mix,K::Bool,F::Text,0,1,0,0,false,false,{"Off","On"},"Channel on or off. Off: it is silent and the keys leave it alone. Your own presets remember it." },
    { "pedal","Tune Pedal","PEDAL",GR::Tune,K::Float,F::Semi,-24,24,0,0,false,false,{},"The original's tune pedal, in semitones. The pitch wheel adds to it." },
    { "pan","Pan","PAN",GR::Mix,K::Float,F::BiPercent,-1,1,0,0,false,false,{},"Stereo position. The original is mono: centre." },
    // ---------------------------------------------------------------- extras beyond the 1979 circuit; at their defaults they are neutral
    { "osc1_wave","Wave","WAVE",GR::Osc,K::Choice,F::Text,0,4,0,0,true,true,{"Original","Sine","Saw","Square","Fold"},"Waveform of both oscillators." },
    { "osc_mix","Osc Mix","MIX",GR::Osc,K::Float,F::BiPercent,-1,1,0,0,true,true,{},"Shifts the balance towards oscillator 1 (left) or 2 (right). Centre keeps the mode's own balance." },
    { "osc2_detune","Osc 2 Detune","DETUNE",GR::Osc,K::Float,F::Semi,-24,24,0,0,true,true,{},"Moves oscillator 2 away from the mode's own interval." },
    { "fm","FM Amount","FM",GR::Osc,K::Float,F::Percent,0,1,0,0,true,true,{},"Extra FM from oscillator 1 to 2, on top of the mode's own. Heard when oscillator 2 sounds." },
    { "noise","Noise","NOISE",GR::Osc,K::Float,F::Percent,0,1,0,0,true,true,{},"Adds noise before the filter in any mode." },
    };
    return d;
}

const std::vector<Def>& globalDefs()
{
    static const std::vector<Def> d = {
    { "mode_e_source","Mode E Source","MODE E",GR::Setup,K::Choice,F::Text,0,1,0,0,false,false,{"Manual","Circuit"},"The owner's manual says mode E contains noise, circuit analyses say it does not. Pick one." },
    { "master","Master","MASTER",GR::Mix,K::Float,F::Db,-48,12,0,-8,false,false,{},"Output level of the plugin." },
    { "note1","Channel 1 Note","CH 1 NOTE",GR::Setup,K::Int,F::Note,0,127,36,0,false,false,{},"MIDI note that hits channel 1." },
    { "note2","Channel 2 Note","CH 2 NOTE",GR::Setup,K::Int,F::Note,0,127,38,0,false,false,{},"MIDI note that hits channel 2." },
    { "note_both","Both Channels Note","BOTH NOTE",GR::Setup,K::Int,F::Note,0,127,37,0,false,false,{},"MIDI note that hits both channels together." },
    { "midi_ch","MIDI Channel","MIDI CH",GR::Setup,K::Choice,F::Text,0,16,0,0,false,false,{"Omni","1","2","3","4","5","6","7","8","9","10","11","12","13","14","15","16"},"MIDI channel the plugin listens to." },
    { "bend","Pitch Wheel Range","WHEEL",GR::Setup,K::Int,F::Semi,0,24,12,0,false,false,{},"Range of the pitch wheel, which acts as the tune pedal." },
    { "keys","Drum Notes","KEYS",GR::Setup,K::Choice,F::Text,0,1,1,0,false,false,{"Drums + keys","Keys only"},"DRUMS + KEYS: the three notes on the right each hit their own channel. KEYS ONLY: every key plays melodically." },
    { "voices","Voices","VOICES",GR::Setup,K::Int,F::Plain,1,8,1,0,true,false,{},"Voices per channel. 1 is the original behaviour: a new hit takes over the ringing one." },
    { "play","Play Channel","CHANNEL",GR::Setup,K::Choice,F::Text,0,2,1,0,false,false,{"1","1 + 2","2"},"Which channel the keys play. Switching a channel on at the panel sets this back to 1 + 2." },
    };
    return d;
}

static const std::vector<const char*>& targetNames()
{
    static const std::vector<const char*> n = { "TUNE 1","DECAY 1","WIDTH 1","RANGE 1","MIX 1","NOISE 1","FM 1","PAN 1","TUNE 2","DECAY 2","WIDTH 2","RANGE 2","MIX 2","NOISE 2","FM 2","PAN 2","MOD1 RATE","MOD2 RATE","MOD3 RATE","MOD4 RATE","MOD5 RATE","MOD6 RATE","MOD7 RATE","MOD8 RATE","MOD1 DEPTH","MOD2 DEPTH","MOD3 DEPTH","MOD4 DEPTH","MOD5 DEPTH","MOD6 DEPTH","MOD7 DEPTH","MOD8 DEPTH" };
    return n;
}
const char* targetName (int t) { return targetNames()[(size_t) t]; }
int targetFromName (const std::string& n)
{
    for (int t = 0; t < kTargets; ++t) if (n == targetName (t)) return t;
    return n == "SWEEP 1" ? 3 : n == "SWEEP 2" ? 11 : -1; // up to 2.0
}
const std::vector<Def>& modDefs()
{
    static std::deque<std::string> text; // keeps the generated names alive
    static const std::vector<Def> d = []
    {
        auto keep = [] (std::string s) { text.push_back (std::move (s)); return text.back().c_str(); };
        static const char* cell[kTargets] = { "Tune1","Decay1","Width1","Sweep1","Mix1","Noise1","Fm1","Pan1","Tune2","Decay2","Width2","Sweep2","Mix2","Noise2","Fm2","Pan2","MOD1RATE","MOD2RATE","MOD3RATE","MOD4RATE","MOD5RATE","MOD6RATE","MOD7RATE","MOD8RATE","MOD1DEPTH","MOD2DEPTH","MOD3DEPTH","MOD4DEPTH","MOD5DEPTH","MOD6DEPTH","MOD7DEPTH","MOD8DEPTH" };
        static const float shape[kMods] = { 0, 6, 8, 5, 6, 0, 8, 9 }, rate[kMods] = { 17, 7, 21, 21, 4, 12, 21, 17 }, target[kMods] = { 2, 9, 5, 0, 7, 10, 12, 8 };
        std::vector<Def> v; v.reserve (kMods * (NumM + 2));
        for (int m = 0; m < kMods; ++m)
        {
            const auto id = "mod" + std::to_string (m + 1), nm = "MOD " + std::to_string (m + 1) + " ";
            v.push_back ({ keep (id + "Shape"), keep (nm + "Shape"), "SHAPE", GR::Mod, K::Choice, F::Text, 0, 9, shape[m], 0, false, false, { "SINE","TRIANGLE","SAW UP","SAW DOWN","SQUARE","RANDOM","WANDER","FOLLOW","HIT","DICE" }, "How this modulator moves. FOLLOW follows the loudness, HIT falls after every hit, DICE rolls a value per hit." });
            v.push_back ({ keep (id + "Rate"), keep (nm + "Rate"), "RATE", GR::Mod, K::Float, F::Percent, 0, 1, rate[m] / (milkshake::kNumNotes - 1.0f), 0, false, false, {}, "Speed: note values with SYNC, 0.02 to 40 Hz with FREE. For FOLLOW and HIT it is the time to fall." });
            v.push_back ({ keep (id + "Depth"), keep (nm + "Depth"), "DEPTH", GR::Mod, K::Float, F::BiPercent, -1, 1, 0, 0, false, false, {}, "How far the target moves. In the middle nothing moves." });
            v.push_back ({ keep (id + "Target"), keep (nm + "Target"), "TARGET", GR::Mod, K::Choice, F::Text, 0, (float) (kTargets - 1), target[m], 0, false, false, targetNames(), "The control that moves." });
            v.push_back ({ keep (id + "Sync"), keep (nm + "Sync"), "TIMING", GR::Mod, K::Bool, F::Text, 0, 1, 1, 0, false, false, { "Free","Sync" }, "SYNC locks the modulator to the song." });
            for (int t = 0; t < kTargets; ++t) v.push_back ({ keep (id + "To" + cell[t]), keep (nm + "to " + targetNames()[(size_t) t]), targetNames()[(size_t) t], GR::Mod, K::Float, F::BiPercent, -1, 1, 0, 0, false, false, {}, "An extra target from the table." });
        }
        for (int m = 0; m < kMods; ++m) v.push_back ({ keep ("mod" + std::to_string (m + 1) + "On"), keep ("MOD " + std::to_string (m + 1) + " On"), "ON", GR::Mod, K::Bool, F::Text, 0, 1, 1, 0, false, false, { "Off","On" }, "Switches this modulator off and on. Its settings stay." });
        for (int m = 0; m < kMods; ++m) v.push_back ({ keep ("mod" + std::to_string (m + 1) + "Range"), keep ("MOD " + std::to_string (m + 1) + " Range"), "RANGE", GR::Mod, K::Choice, F::Text, 0, 3, 0, 0, false, false, { "100%","200%","300%","400%" }, "Makes this modulator up to four times stronger." });
        return v;
    }();
    return d;
}

std::string fullId (int i)
{
    const int c = channelOf (i);
    return (c < 0 ? std::string() : std::string (c == 0 ? "c1_" : "c2_")) + defOf (i).id;
}
std::string fullName (int i)
{
    const int c = channelOf (i);
    return (c < 0 ? std::string() : std::string (c == 0 ? "CH1 " : "CH2 ")) + defOf (i).name;
}
int indexOfId (const std::string& s)
{
    for (int i = 0; i < kNumParams; ++i) if (fullId (i) == s) return i;
    return -1;
}

static double skewOf (const Def& d)
{
    return d.mid == 0 && d.fmt != Fmt::Db ? 1.0 : std::log (0.5) / std::log ((d.mid - d.lo) / (d.hi - d.lo));
}
float toNorm (const Def& d, float v)
{
    const double p = std::clamp ((double) (v - d.lo) / (d.hi - d.lo), 0.0, 1.0);
    return (float) (d.kind == Kind::Float ? std::pow (p, skewOf (d)) : p);
}
float fromNorm (const Def& d, float n)
{
    double p = std::clamp ((double) n, 0.0, 1.0);
    if (d.kind == Kind::Float) { p = std::pow (p, 1.0 / skewOf (d)); return (float) (d.lo + p * (d.hi - d.lo)); }
    return std::round ((float) (d.lo + p * (d.hi - d.lo)));
}

static double physical (Fmt f, double v)
{
    const double x = v / 10.0;
    switch (f)
    {
        case Fmt::TuneHz:     return tuneHz (x);
        case Fmt::DecayTime:  return decayBase (x) * 1000.0;
        case Fmt::SweepTime:  return sweepSec (x) * 1000.0;
        case Fmt::SweepRange: return sweepOct (x);
        case Fmt::LfoHz:      return lfoHz (x);
        case Fmt::LfoDepth:   return lfoOct (x) * 12.0;
        case Fmt::OutDb:      return x < 0.01 ? -100.0 : 20.0 * std::log10 (outGain (x));
        case Fmt::Percent: case Fmt::BiPercent: return v * 100.0;
        default: return v;
    }
}
static std::string fmtNum (double v, const char* unit, int dec)
{
    char b[48]; std::snprintf (b, sizeof b, "%.*f%s%s", dec, v + 0.0, *unit ? " " : "", unit); return b;
}
static std::string fmtTime (double ms) { return ms >= 1000 ? fmtNum (ms / 1000, "s", 2) : fmtNum (ms, "ms", ms < 10 ? 1 : 0); }
static std::string fmtHz (double h) { return h >= 1000 ? fmtNum (h / 1000, "kHz", 2) : fmtNum (h, "Hz", h < 1 ? 2 : h < 100 ? 1 : 0); }

std::string formatValue (const Def& d, float v)
{
    if (d.kind == Kind::Choice || d.kind == Kind::Bool)
        return d.choices[(size_t) std::clamp ((int) std::lround (v), 0, (int) d.choices.size() - 1)];
    const double p = physical (d.fmt, v);
    switch (d.fmt)
    {
        case Fmt::TuneHz: case Fmt::LfoHz: return fmtHz (p);
        case Fmt::DecayTime: case Fmt::SweepTime: return fmtTime (p);
        case Fmt::SweepRange: return fmtNum (p, "oct", 2);
        case Fmt::LfoDepth: return fmtNum (p, "st", 1);
        case Fmt::Semi: return d.kind == Kind::Int ? fmtNum (p, "st", 0) : fmtNum (p, "st", 1);
        case Fmt::OutDb: return p < -60 ? "-inf dB" : fmtNum (p, "dB", 1);
        case Fmt::Db: return v <= d.lo ? "-inf dB" : fmtNum (p, "dB", 1);
        case Fmt::Percent: case Fmt::BiPercent: return fmtNum (p, "%", 0);
        case Fmt::Note: {
            static const char* n[] = { "C","C#","D","D#","E","F","F#","G","G#","A","A#","B" };
            const int k = (int) std::lround (v); char b[16]; std::snprintf (b, sizeof b, "%s%d", n[k % 12], k / 12 - 2); return b; } // Ableton: 36 = C1
        case Fmt::Plain: return fmtNum (p, "", 0);
        default: return fmtNum (p, "", 1);
    }
}

float parseValue (const Def& d, const std::string& text)
{
    auto lower = [] (std::string s) { for (auto& c : s) c = (char) std::tolower ((unsigned char) c); return s; };
    const std::string t = lower (text);
    if (d.kind == Kind::Choice || d.kind == Kind::Bool)
    {
        for (size_t i = 0; i < d.choices.size(); ++i) if (lower (d.choices[i]) == t) return (float) i;
        for (size_t i = 0; i < d.choices.size(); ++i) if (! t.empty() && lower (d.choices[i]).rfind (t, 0) == 0) return (float) i;
        return std::clamp ((float) std::atof (t.c_str()), d.lo, d.hi);
    }
    if (d.fmt == Fmt::Note && ! t.empty() && std::isalpha ((unsigned char) t[0]))
    {
        static const int semi[] = { 9, 11, 0, 2, 4, 5, 7 };
        if (t[0] >= 'a' && t[0] <= 'g')
        {
            int k = semi[t[0] - 'a']; size_t p = 1;
            if (p < t.size() && t[p] == '#') { ++k; ++p; }
            return std::clamp ((float) (k + 12 * (std::atoi (t.c_str() + p) + 2)), d.lo, d.hi);
        }
    }
    if (t.find ("inf") != std::string::npos) return d.lo;
    double x = std::atof (t.c_str());
    if (d.fmt == Fmt::DecayTime || d.fmt == Fmt::SweepTime) { if (t.find ("ms") == std::string::npos && t.find ('s') != std::string::npos) x *= 1000; }
    if (t.find ("khz") != std::string::npos) x *= 1000;
    // the physical laws are monotonic: invert by bisection
    double a = d.lo, b = d.hi; const bool up = physical (d.fmt, b) > physical (d.fmt, a);
    for (int i = 0; i < 60; ++i) { const double m = 0.5 * (a + b); ((physical (d.fmt, m) < x) == up ? a : b) = m; }
    const float r = (float) (0.5 * (a + b));
    return d.kind == Kind::Int ? std::round (r) : r;
}
}
