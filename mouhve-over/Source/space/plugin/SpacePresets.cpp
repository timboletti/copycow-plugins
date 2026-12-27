#include "SpacePresets.h"
#include "Parameters.h"
#include "shared/PresetText.h"

namespace spaceduck
{
// Amount % | Attack ms | Release ms, danach wahlweise: l = Low Cut, h = High Cut, m = Mix, p = Protect-Bereich, g = Auto Gain, o = Output
static const char* const part1 = R"(
# Kick & Bass
Kick > Bass;60 2 90 h400
Kick > Bass Tight;85 1 45 h250
Kick > Bass Soft;35 4 110 h350
Kick > Bass Medium;50 3 100 h300
Kick > Bass Hard;95 1 80 h300
Fundamental Only;70 1 70 h110
Knock Only;55 1 60 l90 h260
Rolling Bassline;65 1.5 55 h320
Offbeat Bass;40 2 60 h280
Reese Room;60 3 130 l30 h600
Acid Line;50 1 70 l40 h900
Growl Bass;55 2 95 h1200
Synth Bass Full;60 2 100 h2500
Pluck Bass;70 1 40 h500
Bass Guitar;45 4 120 l35 h450
Picked Bass;50 3 85 l40 h700
Upright Bass;30 8 160 l40 h350
Fretless;35 10 180 l40 h400
Moog Low End;65 2 110 h220
FM Bass;55 1 65 h1500
Dub Bass;45 6 200 h180
Stepper;75 1 100 h200
Breaks & Bass;60 1 50 h350
Tech Rumble;90 1 140 h160
Long Kick, Long Bass;55 5 240 h300
Short Kick, Short Bass;80 1 30 h300
Keep the Growl;80 1 80 h500 p140-260
Keep the Attack;70 18 90 h400
Two Bulls, One Barn;100 1 70 h350
Polite Bull;25 5 100 h250
# Kick & Music
Kick > Music;45 2 120 h500
Kick > Music Wide;50 2 130
Kick > Loop;55 2 100 h800
Kick > Sample;60 2 110 h600
Kick > Full Mix;30 3 110 h300
Kick > Chords;55 3 140 h1000
Kick > Stabs;60 1 80 h1200
Kick > Strings;40 8 220 h700
Kick > Brass;45 4 130 h800
Kick > Organ;50 3 120 h600
Kick > Piano;40 4 140 h500
Kick > Arp;50 1 75 l80 h1500
Kick > Pad;60 5 260 h900
Kick > Drone;65 6 300 h500
Kick > Noise;70 1 120 l2000
Click Space;45 1 35 l2000 h7000
Beater Space;40 1 45 l1500 h5000
Low Mids Out;50 2 110 l120 h500
Mud Remover;60 4 150 l180 h420
Four on the Floor;65 1.5 160
Half Time Kick;50 3 340
Double Time Kick;55 1 60
Festival Kick;80 1 180
Basement Kick;70 2 200 h2000
Radio Kick;35 2 90 h1500
Warm Kick;40 6 150 h400
Boom and Hush;85 2 280
Kick Shadow;25 2 90
Hoof Print;60 1 120 h350 m80
Open Barn Door;75 1 210 h12000
# 808 & Sub
Kick > 808;75 1 90 h150
Kick > 808 Clean;100 1 60 h120
Kick > 808 Long;60 2 180 h160
Kick > 808 Punch;90 1 45 h200
Kick > Sub;80 1 80 h90
Kick > Sub Gentle;45 3 110 h90
Kick > Sub Instant;100 1 35 h100
808 > Bass;65 3 150 h250
808 > Music;50 4 200 h300
808 > Pads;60 6 280 h400
808 > Everything;40 3 180
808 > Sample;55 3 160 h350
808 Glide Room;50 5 260 h220
808 Harmonics;45 2 120 l100 h900
Sub > Low Mids;50 4 140 l80 h300
Sub > Synths;55 5 200 h200
Sub Sweep Up;65 3 150 l30 h70
Trap Low End;85 1 70 h180
Drill Slide;70 1 110 h240
Phonk Cowbell Room;60 1 90 l400 h1200
Bounce;75 2 130 h260
Slow Jam Sub;40 8 320 h150
Deep House Sub;55 3 120 h120
Garage Sub;70 1 65 h140
Jungle Sub;75 1 50 h130
Dubstep Sub;80 2 160 h110
Protect the Sub;60 2 120 h600 p20-60
Earthquake;100 2 240 h200
Subway;70 4 190 h100
Belly Rub;30 10 260 h180
# Snare & Clap
Snare > Synth;55 1 110 l150 h8000
Snare > Bass;45 1 70 l120 h600
Snare > Music;45 1 100 l150
Snare > Guitars;50 1 110 l180 h9000
Snare > Vocals;25 2 80 l200 h6000
Snare > Pads;60 2 180 l150
Snare > Loop;55 1 90 l140
Snare Body;60 1 80 l140 h320
Snare Crack;55 1 60 l1800 h6000
Snare Air;45 1 90 l6000
Snare Tail;40 8 260 l200
Rimshot;50 1 40 l700 h4000
Sidestick;40 1 45 l500 h3500
Ghost Notes;35 1 40 l180 h5000
Backbeat;65 1 150 l120
Gated Eighties Snare;80 1 280 l120
Trap Snare;65 1 90 l200 h12000
Breakbeat Snare;60 1 55 l160 h9000
Rock Snare;50 2 130 l150 h7000
Brush Snare;30 4 120 l300 h8000
Clap > Synth;55 1 90 l600 h9000
Clap > Music;45 1 100 l500
Clap > Pads;65 2 200 l500
Clap > Vocals;25 2 70 l800 h5000
Clap Stack;70 1 110 l400 h12000
Snap > Everything;45 1 50 l1000 h9000
Big Clap, Small Room;80 1 220 l300
Snare Roll;50 1 25 l150
Fill the Gap;55 3 170 l150 h10000
Tail Slap;90 1 75 l130
# Hats & Percussion
Hats > Synth;40 1 35 l5000
Hats > Pads;50 1 50 l4000
Hats > Noise;65 1 45 l3000
Hats > Vocals;20 1 30 l7000
Hats > Guitars;40 1 40 l4500
Open Hat > Pads;55 1 140 l4000
Open Hat > Everything;45 1 120 l5000
Closed Hat Tick;60 1 15 l6000
Shaker > Synth;35 1 40 l3500
Shaker Shimmer;45 2 60 l5000
Ride > Pads;40 2 180 l3000
Crash > Everything;45 2 900 l2500
Tambourine;40 1 55 l4000
Tambourine Soft;25 2 70 l5000
Conga > Music;50 1 80 l150 h1500
Bongo > Synth;50 1 60 l250 h2500
Tom > Bass;60 2 140 h300
Tom > Music;55 2 180 h900
Tom Fill;70 1 220 h1200
Cowbell > Everything;60 1 70 l450 h5000
Clave;45 1 30 l1500 h5000
Woodblock;45 1 35 l800 h3500
Triangle;35 1 200 l5000 h16000
Djembe;55 1 100 h2000
Tabla;50 1 75 l80 h3000
Foley Clicks;40 1 25 l1500
Percussion Loop > Pads;45 1 60 l200
Percussion Loop > Synth;40 1 50 l300 h10000
Metal Bucket;65 1 110 l700
Flies Around the Tail;55 1 20 l7000
# Drum Bus
Drums > Everything;30 3 100
Drums > Synths;40 2 90
Drums > Bass;45 2 80 h500
Drums > Pads;55 3 180
Drums > Guitars;40 2 110 l100 h9000
Drums > Piano;35 3 120
Drums > Strings;40 6 200
Drums > Brass;40 3 130 h7000
Drums > Keys;40 2 100 l100
Drums > Sample;50 2 95
Drums > Atmos;60 5 260
Drums > Vocal Chops;35 1 70 l200
Drum Room;45 4 220 l200 h6000
Breakbeat > Bass;60 1 50 h400
Breakbeat > Pads;65 1 110
Breakbeat > Everything;45 1 65
Live Kit;30 5 150
Live Kit Loud;50 3 140
Jazz Kit;18 10 200
Rock Kit;40 3 130
Metal Kit;55 1 60 l60
Lo-Fi Kit;50 4 160 h6000
Electro Kit;60 1 75
Programmed Tight;65 1 45
Halftime Drums;50 3 280
Transients First;60 1 25
Body Not Click;50 12 140 h2000
Drums Up Front;70 2 120
Drums in the Back;15 4 110
Stampede;90 1 90
# Vocals
Vocal > Music;35 12 220 l180 h9000
Vocal > Music Subtle;20 15 260 l200 h8000
Vocal > Music Strong;60 8 200 l160 h10000
Vocal > Guitars;40 12 240 l200 h6000
Vocal > Piano;35 14 260 l200 h5000
Vocal > Pads;50 15 320 l180 h9000
Vocal > Synths;45 10 220 l200 h10000
Vocal > Strings;40 18 340 l250 h7000
Vocal > Brass;40 10 220 l250 h5000
Vocal > Drums;18 6 120 l250 h6000
Vocal > Beat;30 8 180 l150 h8000
Vocal > Full Mix;25 12 240 l250 h6000
Rap > Beat;40 4 110 l180 h7000
Rap > Sample;50 5 130 l200 h7000
Rap Double Time;45 2 70 l200 h7000
Singer Songwriter;25 18 320 l220 h5000
Ballad;30 25 450 l200 h7000
Choir;35 30 500 l250 h8000
Male Voice;40 12 220 l110 h5000
Female Voice;40 12 220 l220 h8000
Whisper;45 6 180 l2500 h12000
Shout;50 4 150 l500 h5000
Presence Only;45 8 180 l2000 h5000
Clarity Window;50 8 190 l1500 h4000
Warmth Window;40 15 260 l180 h600
Sibilance Space;45 2 70 l5000 h11000
Backing Vocals Down;45 10 250 l200
Lead > Backings;55 6 200 l250 h12000
Vocal Chop > Synth;55 2 90 l250
Farmer at the Mic;65 5 170 l150 h9000
# Speech & Podcast
Voice > Music;50 15 500 l120 h8000
Voice > Music Soft;30 25 700 l150 h7000
Voice > Music Strong;75 10 450 l100 h10000
Voice > Music Broadcast;85 8 600
Voice > Atmos;40 20 600 l150 h9000
Voice > Effects;45 5 250 l150 h9000
Voice > Room Tone;35 15 400 l200 h6000
Interview;45 12 420 l130 h8000
Two Hosts;40 10 350 l130 h8000
Audiobook;35 30 900 l150 h6000
Trailer Voice;70 6 380 l70 h9000
Radio Jingle;80 4 260
Station ID;75 3 300 l80
Documentary;40 30 1000 l150 h7000
News Bed;60 8 500 l150 h9000
Tutorial;50 12 450 l150 h8000
Livestream;65 6 400 l100 h10000
Game Commentary;55 4 280 l150 h9000
Meditation;25 60 1600 l150 h6000
Bedtime Story;30 50 1400 l120 h5000
Phone Voice;50 8 300 l300 h3400
Megaphone;65 4 220 l500 h4000
Announcer;70 5 350 l100 h9000
Children's Voice;45 10 380 l250 h9000
Deep Voice;45 14 420 l80 h5000
Consonants Only;50 3 140 l2500 h9000
Vowels Only;45 20 350 l200 h1500
Long Pauses;55 15 1800 l120 h9000
Quick Talker;50 4 160 l150 h8000
Cattle Auction;80 2 120 l200 h7000
# Leads & Synths
Lead > Pads;40 25 350 l250
Lead > Chords;45 12 240 l250 h9000
Lead > Arp;45 8 180 l300
Lead > Bass;35 8 180 l100 h800
Lead > Drums;18 5 100 l400 h8000
Lead > Music;35 12 260 l250 h10000
Lead > Everything;30 10 240 l200
Solo > Band;45 10 300 l250 h7000
Saw Lead;50 8 220 l300 h12000
Square Lead;45 8 200 l250 h6000
Sine Lead;40 12 260 l300 h2500
Pluck Lead;50 2 110 l300
Acid Lead;55 3 120 l250 h5000
Supersaw > Pads;60 10 300 l200
Hoover;65 5 220 l150 h6000
Arp > Pads;45 3 130 l300
Arp > Chords;40 3 110 l300 h9000
Sequence > Drone;55 2 140 l200
Stab > Pads;60 1 180 l200
Bell > Pads;45 2 320 l800
Bell > Keys;35 3 260 l900 h12000
Flute > Strings;30 20 380 l400 h6000
Theremin;40 25 420 l300 h4000
Chiptune;50 1 60 l250 h9000
FM Bells;45 1 280 l1000
Riser > Everything;50 30 600 l500
Lead Tight;60 1 70 l300 h9000
Lead Lazy;35 45 700 l250 h9000
Hot Wire;75 3 150 l400 h7000
Milk Shimmer;50 15 420 l3000
# Pads & Atmos
Pad > Pad;35 40 600
Pad > Strings;30 50 700 l200
Pad > Texture;45 30 500 l400
Pad > Noise;50 25 450 l1500
Atmos > Music;25 60 900 l250
Field Recording > Pads;35 30 600 l300 h9000
Rain > Pads;30 40 800 l1500
Drone > Drone;40 80 1200 h600
Drone > Everything;25 80 1200
Texture > Chords;30 35 550 l600
Slow Bloom;45 120 1000
Slow Bloom Low;45 120 1000 h500
Slow Bloom High;45 120 1000 l1500
Breathing Room;50 60 700
Fog;35 90 1500 l200 h5000
Mist;25 90 1500 l3000
Haze;30 70 1100 l500 h6000
Horizon;40 150 1900
Tidal;60 100 1300
Glacier;55 200 2000
Aurora;45 110 1600 l1200
Cathedral;40 60 1700 l250
Underwater;55 50 900 h700
Upper Sky;40 60 1000 l5000
Mid Clearing;45 40 650 l400 h2500
Low Clearing;50 40 700 h300
Gentle Wake;20 45 800
Morning Dew;25 30 650 l4000 h15000
Pasture at Dawn;35 100 1400 l200 h9000
Grazing;30 180 1800 l150
)";
static const char* const part2 = R"(
# Guitars & Keys
Guitar > Guitar;35 8 200 l200 h6000
Guitar > Piano;35 10 220 l200 h5000
Guitar > Synths;40 8 210 l200 h7000
Guitar > Bass;30 8 170 l80 h500
Acoustic > Pads;40 10 280 l200 h9000
Acoustic > Strings;35 14 300 l250 h8000
Acoustic Strum;40 4 140 l300 h10000
Fingerpicking;35 3 180 l200 h7000
Electric Rhythm;45 5 160 l250 h5000
Electric Lead;50 8 240 l400 h6000
Power Chords;50 5 180 l120 h4000
Clean Funk;45 1 70 l400 h8000
Slide Guitar;40 18 320 l300 h5000
Solo Break;60 8 280 l300 h7000
Piano > Pads;45 6 320 l150 h8000
Piano > Strings;40 8 340 l200 h7000
Piano > Guitars;35 6 220 l200 h6000
Piano Left Hand;40 8 240 l60 h350
Piano Right Hand;40 6 230 l400 h6000
Rhodes > Pads;40 8 300 l150 h4000
Wurli > Guitars;40 6 200 l200 h4000
Organ > Pads;35 12 260 l150 h5000
Organ > Guitars;35 10 200 l200 h4000
Clavinet;50 1 80 l250 h7000
Harpsichord;40 1 110 l400 h9000
Accordion;40 15 260 l250 h5000
Banjo;45 1 90 l300 h8000
Strings > Pads;35 25 420 l200
Horns > Guitars;45 5 180 l250 h5000
Barn Dance;60 3 130 l150 h9000
# Reverb & Delay
Vocal > Vocal Reverb;65 5 350 l200
Vocal > Vocal Delay;75 3 250 l200
Vocal > Long Hall;80 8 900 l250
Vocal > Plate;60 4 280 l300
Vocal > Throw Delay;95 2 400 l200
Snare > Reverb;70 1 200 l180
Snare > Big Reverb;85 1 450 l150
Drums > Reverb;60 1 160
Drums > Room;45 2 140 l200
Kick > Reverb;80 1 220 h500
Kick > Delay;75 1 180 h600
Lead > Delay;70 3 300 l250
Lead > Reverb;60 5 400 l250
Guitar > Delay;65 4 320 l200
Guitar > Reverb;55 6 380 l200
Piano > Reverb;50 8 500 l200
Synth > Reverb;60 4 360 l200
Synth > Delay;70 2 280 l200
Dry First;90 1 300
Dry First, Slow Tail;90 1 1100
Clean Low Tail;80 2 260 h350
Clean Mid Tail;65 4 320 l250 h3000
Bright Tail Only;70 3 340 h4000
Dark Tail Only;70 3 340 l2500
Shimmer Control;60 10 600 l4000
Dub Echo;85 2 550 l100 h5000
Tape Echo Duck;70 4 420 l150 h7000
Ambient Wash;45 20 1300
Reverb Behind the Voice;55 6 650 l300 h8000
Echo in the Silo;100 2 750
# Gentle Glue
Default;
Glue 10;10 8 150
Glue 15;15 8 160
Glue 20;20 8 170
Glue 25;25 8 180
Glue Low;25 8 160 h300
Glue Mid;25 8 160 l300 h3000
Glue High;25 8 160 l3000
Glue Fast;22 2 60
Glue Slow;22 25 500
Glue Very Slow;22 60 1200
Barely There;6 5 120
Feather;12 3 90 l200
Velvet;18 20 300 l150 h9000
Butter;28 15 260
Cream;32 20 340 l100 h10000
Soft Focus;20 30 450 l1000 h6000
Stem > Stem;24 6 140
Stem > Stem Low;28 6 150 h400
Stem > Stem High;24 4 110 l2000
Bus Breather;30 12 240 g
Level Keeper;40 8 180 g
Quiet Helper;14 10 220 l250 h5000
Mastering Touch;8 12 250 l60 h12000
Half Mix;45 6 160 m50
Parallel Soft;60 8 200 m35
Parallel Fast;80 2 70 m30
No Mids Touched;30 6 160 p400-3000
No Lows Touched;30 6 160 l250
Friendly Nudge;26 5 130 l80 h14000
# Heavy Pump
Deep Pump;100 4 320
Full Stop;100 1 150
Full Stop Long;100 1 600
Full Stop Short;100 1 50
Brick;100 1 250 h5000
Low Wall;100 1 200 h500
Mid Wall;100 1 200 l300 h4000
High Wall;100 1 200 l4000
Big Room;90 2 260
Bigger Room;95 2 360
Techno Weight;90 1 190 h1000
Industrial;100 1 110 l100
Hardstyle;95 1 130 h2000
Trance Breath;80 3 380
French Pump;85 5 300 l100
Sucking Air;90 1 480 l2000
Vacuum;100 3 800
Slam;95 1 85
Slam Low;95 1 95 h300
Slam High;95 1 85 l2500
Pump with Makeup;85 3 270 g
Hot Makeup;90 2 200 g o1.5
Pump, Protect Voice;90 2 240 p300-3400
Pump, Protect Lows;90 2 240 p20-150
Pump, Protect Air;90 2 240 p8000-20000
Parallel Slam;100 1 120 m55
Slow Motion;90 30 1500
Rubber Wall;80 20 220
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
        auto all = ducks::readPresetText (part1, read);
        for (auto& f : ducks::readPresetText (part2, read)) all.push_back (f);
        return all;
    }();
    return list;
}
}
