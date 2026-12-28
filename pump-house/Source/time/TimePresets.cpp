#include "TimePresets.h"
#include "Curve.h"
#include "TimeProcessor.h"
#include "shared/PresetText.h"

namespace timeduck
{
// Amount %, danach wahlweise: Länge (1/4, 1/8D, 1/8T, 2Bars) oder Tempo (0.5hz = Free), Kurvenform,
// k = Skew, p = Phase, s = Smooth ms, l = Low Cut, h = High Cut, o = Output,
// [X..x] = gezeichnetes Muster über einen Zyklus: X duckt ganz, x halb, Zahl dahinter = Länge der Erholung in Schritten
static const char* const texts = R"(
# Classic Pump
Default;
Late Bloomer;85 k40
Snappy;90 k-60 s2
Ramp Up;85 up
Smooth Dip;70 sine
Offbeat Pump;80 p50
Pump Eighths;80 1/8
Pump Halves;80 1/2
Pump Bars;75 1/1
Triplet Pump;85 1/4T
Bassline Dotted;90 1/8D k10 s4
# Bass & Low End
Rolling Bass;100 up k-20
Offbeat Bass;100 sq p0 k-5 s4
Bass Keeps Attack;85 l110 h2000 k20
Low End Only;100 h160 k25
Low Ramp;100 h250 up
Low Tide;70 h200 1Bar sine s30
808 Trap Pocket;100 h180 [X.....X...X.....] 3 1/1 s4
Wobble Eighths;90 1/8 sine
Wobble Halves;90 1/2 sine
# Club
Industrial Punch;100 sq k-25 s1.5
Schranz;100 1/8 k-20 s1
Garage Shuffle;80 [X..x..X..x..X.x.] 2 1/1 s4
Hypnotic Dotted;65 1/8D sine s6
Psy Bass;100 [X...X...X...X...] 1 1/1 s1
Hardstyle Reverse;95 1/2 down s5
Breakdown Swell;80 1Bar up s25
Build Sixteenths;85 1/16 up s2
# Beats & Grooves
Three and Free;95 1/2 [X.X.X...] 1
Boom Bap Pocket;75 [X......XX.......] 2.5 1/1 s6
Drill Bounce;80 [X..X..x...X..X..] 2 1/1 s4
Jersey Club;95 [X...X...X..X..X.] 1.8 1/1 s3
Dancehall;75 [X..X..X.........] 2.5 1/1 s6
Sleepy Beat;50 [X.....X...X.....] 4 1/1 s18
Snare Space;65 1/2 p50 k-20 s6
Vinyl Stop and Go;85 1/2 sq s8
Tresillo;85 [X..X..X.] 2.5 1/2
Son Clave;85 [X..X..X...X.X...] 2 1/1
Funky Drummer;80 [X.X...X...X..X..] 1.8 1/1 s4
Two Step;85 [X.........X.....] 3 1/1 s4
Shuffle Pump;80 [X.....X...X.X.....X...X.] 4 1/1 s5
Three Against Four;85 [X...X...X...] 3 1/1 s5
Euclid 7 of 16;85 [X..X.X.X..X.X.X.] 1.5 1/1 s4
# Pads & Strings
Gentle Pads;45 s20
Pads in Halves;55 1/2 s30
Pad Wave Slow;50 1/1 sine s40
Pad Triangle;50 1/2 tri s25
Pad Lift;60 1/1 up s30
Pad Highs Move;60 l2000 1/2 sine s25
Pad Mids Move;55 l400 h2500 1/2 sine s30
Strings Tremolo;40 1/16 sine s6
Strings Fast Tremolo;45 1/32 sine s3
# Swells & Reverse
Offbeat Swell;85 tri s10
Swell Two Bars;90 2Bars up s25
Swell Four Bars;95 4Bars up s30
Highs Swell;95 1/1 up l1500 s20
Suction;100 1/2 up k60 s6 l200
Reverse Quarter;90 down s6
Reverse Bar;90 1/1 down s15
Pluck Sixteenth;95 1/16 down k-30 s1
Rise and Fall;85 1/1 tri s15
Rise Late, Fall Fast;90 1/1 tri k55 s8
# Gates & Chops
Gate 1/16;100 sq 1/16 s2
Gate 1/8;100 sq 1/8 s2
Gate 1/32;100 sq 1/32 s1
Gate 1/8 Short;100 sq 1/8 k50 s2
Gate Offbeat;100 sq 1/8 p50 s2
Triplet Chop;90 down 1/8T s3
Triplet Gate;100 sq 1/8T s2
Dotted Gate;100 sq 1/8D s2
Trance Gate A;100 [X.X.XX.X.X.XX.X.] 1 1/1 s2
Trance Gate C;100 [XX.X.XX.X.X.X...] 1 1/1 s2
Stutter End;100 [X...X...X.X.XXXX] 1 1/1 s1.5
Helicopter;85 1/32 tri s1.5
Highs Chopped;100 sq 1/16 l2000 s2
Lows Chopped;100 sq 1/8 h400 s4
Fence Posts;100 [X...X...X...X.X.] 1.5 1/1 s1.5
# Long Hold
Long Hold;90 hold
Hold Bar;90 1/1 hold s12
Hold Mids;85 hold l250 h3000 s6
Hold and Glide;90 hold k20 s45
Room for the Snare;80 1/2 hold p50 k-50 s4
Closed Until Three;100 1/1 sq s8
Silence, Then Moo;100 2Bars sq k-60 s10
Chewing the Cud;70 1/1 hold k-30 s35
# Free & Slow
Slow Tide, Free;60 0.12hz sine s40
Ocean;55 0.08hz sine s80
Searchlight;80 0.3hz up k40 s30
Slow Leak;75 0.1hz down s60
Highs Come and Go;80 0.15hz sine l2000 s50
Leslie Slow;35 0.8hz sine s25 l800
Leslie Fast;40 6.7hz sine s5 l800
Tremolo 8 Hz;60 8hz sine s4
Flutter 18 Hz;70 18hz tri s1.5
Broken Radio;95 9hz sq s1
# Weird Cow Stuff
Hiccup;95 [X..XX...........] 1 1/1 s2
Mad Cow;100 [XxX.x.XX..x.X.x.] 1 1/2 s1.5
Milking Machine;90 1.3hz [X.X.] 0.9 s15
Tractor Won't Start;95 [X.X.X.XXX.......] 0.9 1/1 s3
Tail vs Flies;85 1/32 k-40 s1 l3000
Moo;85 1/2 tri k-35 s45 h900
Rodeo;95 [X.XX.X.X..XX.X..] 1 1/1 s2
Alien Abduction;100 2Bars up k85 s3 l300
Crop Circles;80 1/4T sine p25 s10
Butter Churn;65 2.4hz sine k35 s12
Cheese Holes;100 [X..X.....X.X...X] 0.8 1/1 s3
Electric Fence;100 24hz sq s0.5
The Last Moo;100 4Bars down k60 s25
)";

/** Muster "X..x" als Kurve. Jeder Schlag duckt und erholt sich über length Schritte. */
static Curve patternCurve (const juce::String& steps, float length)
{
    const auto n = (float) steps.length();
    std::vector<int> hits;
    for (int i = 0; i < steps.length(); ++i) if (steps[i] != '.') hits.push_back (i);
    std::vector<CurvePoint> p;
    if (hits.empty() || hits.front() > 0) p.push_back ({ 0, 1, 0 });
    for (size_t i = 0; i < hits.size(); ++i)
    {
        const auto start = (float) hits[i] / n, end = i + 1 < hits.size() ? (float) hits[i + 1] / n : 1.0f;
        if (i == 0 && hits[i] > 0) p.push_back ({ start, 1, 0 });
        p.push_back ({ start, steps[hits[i]] == 'X' ? 0.0f : 0.5f, 0.3f });
        const auto back = start + juce::jmin (end - start, length / n) * 0.92f;
        p.push_back ({ back, 1, 0 });
        p.push_back ({ end, 1, 0 });
    }
    return Curve (p);
}

const std::vector<ducks::PresetManager::Factory>& factoryPresets()
{
    using Factory = ducks::PresetManager::Factory;
    static const std::vector<Factory> list = []
    {
        auto read = [] (Factory& f, const juce::StringArray& words)
        {
            static const juce::StringArray shapes { "pump", "hold", "sine", "tri", "up", "down", "sq" };
            juce::StringArray lengths;
            for (auto& d : divisions()) lengths.add (juce::String (d.name).removeCharacters (" "));
            juce::String pattern;
            float recovery = 2.0f;
            for (int i = 0; i < words.size(); ++i)
            {
                const auto& w = words[i];
                const auto value = w.substring (1).getFloatValue();
                const auto length = lengths.indexOf (w == "1Bar" ? juce::String ("1/1") : w);
                if (w.isEmpty()) continue;
                if (i == 0)                          f.values[ids::amount] = w.getFloatValue();
                else if (length >= 0)                f.values[ids::division] = (float) length;
                else if (shapes.contains (w))        f.values[ids::shape] = (float) shapes.indexOf (w);
                else if (w.endsWith ("hz"))          { f.values[ids::sync] = 0; f.values[ids::rate] = w.getFloatValue(); }
                else if (w[0] == '[')                pattern = w.removeCharacters ("[]");
                else if (w[0] == 'k')                f.values[ids::skew] = value;
                else if (w[0] == 'p')                f.values[ids::phase] = value;
                else if (w[0] == 's')                f.values[ids::smooth] = value;
                else if (w[0] == 'l')                f.values[ids::lowCut] = value;
                else if (w[0] == 'h')                f.values[ids::highCut] = value;
                else if (w[0] == 'o')                f.values[ids::output] = value;
                else                                 recovery = w.getFloatValue();
            }
            if (pattern.isNotEmpty())
            {
                f.values[ids::shape] = (float) (int) Shape::custom;
                f.extra = patternCurve (pattern, recovery).toString();
            }
        };
        auto all = ducks::readPresetText (texts, read);
        // Dieses Preset gab es schon vor der großen Sammlung, seine Kurve bleibt genau wie damals
        for (auto& f : all)
            if (f.name == "Three and Free")
            {
                std::vector<CurvePoint> p;
                for (int i = 0; i < 3; ++i) { const auto x = (float) i * 0.25f; p.push_back ({ x, 0, 0.3f }); p.push_back ({ x + 0.2f, 1, 0 }); p.push_back ({ x + 0.25f, 1, 0 }); }
                p.push_back ({ 1, 1, 0 });
                f.extra = Curve (p).toString();
                f.values[ids::division] = 2;
            }
        return all;
    }();
    return list;
}
}
