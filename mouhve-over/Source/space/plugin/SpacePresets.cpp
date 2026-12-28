#include "SpacePresets.h"
#include "Parameters.h"
#include "shared/PresetText.h"

namespace spaceduck
{
// Amount % | Attack ms | Release ms, danach wahlweise: l = Low Cut, h = High Cut, m = Mix, p = Protect-Bereich, g = Auto Gain, o = Output
static const char* const texts = R"(
# Gentle Glue
Default;
Drums > Everything;30 3 100
Glue Low;25 8 160 h300
Glue High;25 8 160 l3000
Bus Breather;30 12 240 g
No Mids Touched;30 6 160 p400-3000
# Kick & Bass
Kick > Bass;60 2 90 h400
Kick > Bass Tight;85 1 45 h250
Kick > 808;75 1 90 h150
Keep the Growl;80 1 80 h500 p140-260
Protect the Sub;60 2 120 h600 p20-60
808 > Music;50 4 200 h300
808 Harmonics;45 2 120 l100 h900
Mud Remover;60 4 150 l180 h420
Kick > Pad;60 5 260 h900
Two Bulls, One Barn;100 1 70 h350
Earthquake;100 2 240 h200
# Drums & Percussion
Snare > Synth;55 1 110 l150 h8000
Snare Body;60 1 80 l140 h320
Gated Eighties Snare;80 1 280 l120
Ghost Notes;35 1 40 l180 h5000
Hats > Noise;65 1 45 l3000
Crash > Everything;45 2 900 l2500
Cowbell > Everything;60 1 70 l450 h5000
Body Not Click;50 12 140 h2000
Stampede;90 1 90
# Vocals & Speech
Vocal > Music;35 12 220 l180 h9000
Vocal > Music Strong;60 8 200 l160 h10000
Clarity Window;50 8 190 l1500 h4000
Voice > Music;50 15 500 l120 h8000
Voice > Music Broadcast;85 8 600
Audiobook;35 30 900 l150 h6000
Trailer Voice;70 6 380 l70 h9000
Phone Voice;50 8 300 l300 h3400
Long Pauses;55 15 1800 l120 h9000
Cattle Auction;80 2 120 l200 h7000
# Leads, Keys & Guitars
Lead > Pads;40 25 350 l250
Saw Lead;50 8 220 l300 h12000
Acid Lead;55 3 120 l250 h5000
Solo Break;60 8 280 l300 h7000
Bell > Pads;45 2 320 l800
Riser > Everything;50 30 600 l500
Hot Wire;75 3 150 l400 h7000
# Pads & Atmos
Pad > Pad;35 40 600
Drone > Drone;40 80 1200 h600
Slow Bloom High;45 120 1000 l1500
Mid Clearing;45 40 650 l400 h2500
Tidal;60 100 1300
Grazing;30 180 1800 l150
# Reverb & Delay
Vocal > Vocal Reverb;65 5 350 l200
Vocal > Long Hall;80 8 900 l250
Dry First, Slow Tail;90 1 1100
Clean Low Tail;80 2 260 h350
Bright Tail Only;70 3 340 h4000
Dub Echo;85 2 550 l100 h5000
# Heavy Pump
Deep Pump;100 4 320
Boom and Hush;85 2 280
Full Stop;100 1 150
Low Wall;100 1 200 h500
Mid Wall;100 1 200 l300 h4000
High Wall;100 1 200 l4000
Pump, Protect Voice;90 2 240 p300-3400
Pump, Protect Lows;90 2 240 p20-150
Hot Makeup;90 2 200 g o1.5
Slow Motion;90 30 1500
Angry Bull;100 1 100 h9000
Cow Tipping;100 60 260
)";

const std::vector<ducks::PresetManager::Factory>& factoryPresets()
{
    using Factory = ducks::PresetManager::Factory;
    static const std::vector<Factory> list = []
    {
        auto read = [] (Factory& f, const juce::StringArray& words)
        {
            const char* const plain[] { ids::amount, ids::attack, ids::release };
            int position = 0;
            for (auto& w : words)
            {
                const auto value = w.substring (1).getFloatValue();
                switch (w[0])
                {
                    case 'l': f.values[ids::lowCut] = value; break;
                    case 'h': f.values[ids::highCut] = value; break;
                    case 'm': f.values[ids::mix] = value; break;
                    case 'o': f.values[ids::output] = value; break;
                    case 'g': f.values[ids::autoGain] = 1.0f; break;
                    case 'p': f.values[ids::protect] = 1.0f;
                              f.values[ids::protectLow] = value;
                              f.values[ids::protectHigh] = w.fromFirstOccurrenceOf ("-", false, false).getFloatValue(); break;
                    case 0:   break;
                    default:  if (position < 3) f.values[plain[position++]] = w.getFloatValue();
                }
            }
        };
        auto all = ducks::readPresetText (texts, read);
        return all;
    }();
    return list;
}
}
