#include "TimePresets.h"
#include "Curve.h"
#include "TimeProcessor.h"
#include "shared/PresetText.h"

namespace timeduck
{
// Amount %, danach wahlweise: Länge (1/4, 1/8D, 1/8T, 2Bars) oder Tempo (0.5hz = Free), Kurvenform,
// k = Skew, p = Phase, s = Smooth ms, l = Low Cut, h = High Cut, o = Output,
// [X..x] = gezeichnetes Muster über einen Zyklus: X duckt ganz, x halb, Zahl dahinter = Länge der Erholung in Schritten
static const char* const part1 = R"(
# Classic Pump
Default;
Pump 25;25
Pump 40;40
Pump 55;55
Pump 70;70
Pump 90;90
Pump 100;100
Early Bird;85 k-35
Late Bloomer;85 k40
Very Late;90 k75
Snappy;90 k-60 s2
Rounded;80 s15
Extra Round;80 s35
Ramp Up;85 up
Ramp Up Late;90 up k35
Ramp Up Early;80 up k-30
Dip;75 tri
Smooth Dip;70 sine
Pump Eighths;80 1/8
Pump Eighths Light;45 1/8
Pump Halves;80 1/2
Pump Halves Late;85 1/2 k45
Pump Bars;75 1/1
Offbeat Pump;80 p50
Ahead of the Beat;80 p6
Behind the Beat;80 p94
Pump and Lift;80 o1.5
Tight and Loud;95 k-45 s2 o1
Soft Landing;65 k25 s25
Fresh Milk;78 k10 s8
# Bass Pump
Bass Pump;100 k20
Bass Pump Light;60 k20
Bass Pump Tight;100 k-30 s2
Bass Pump Late;100 k50
Bass Pump Round;95 k20 s18
Rolling Bass;100 up k-20
Rolling Bass Late;100 up k25
Offbeat Bass;100 sq p0 k-5 s4
Offbeat Bass Soft;100 tri k10 s8
Reese Pump;90 k30 s10
Reese Tide;80 1/2 k20 s15
Acid Pump;75 k-20 s3
Acid Eighths;70 1/8 s3
Growl Pump;95 1/4D k10
Sixteenth Roll;100 up k-40 s1.5
Bassline Bounce;90 1/8 k15 s4
Bassline Dotted;90 1/8D k10 s4
Bass Guitar Pump;50 k10 s12
Fretless Pump;40 k15 s20
Moog Pump;95 k35 s6
FM Pump;90 k-10 s2.5
Wobble Halves;90 1/2 sine
Wobble Quarters;90 sine
Wobble Eighths;90 1/8 sine
Wobble Triplets;90 1/8T sine
Bass Holds Back;100 hold
Bass Holds Longer;100 hold k40
Bass Snap;100 k-70 s1.5
Bass and Growl Apart;95 h700 k15
Bovine Bass;88 k28 s7 o1
# Sub & Low End
Low End Only;100 h160 k25
Low End Light;55 h160 k20
Low End Tight;100 h140 k-30 s3
Low End Late;100 h160 k55
Low End Hold;100 h150 hold
Sub Only;100 h80 k25
Sub Only Tight;100 h80 k-20
Sub Halves;100 h90 1/2 k20
Sub Eighths;95 h90 1/8 s5
Sub Offbeat;100 h100 p50 k10
Warm Low Pump;80 h300 k15 s12
Low Mid Pump;75 l120 h500 k10
Mud Pump;80 l180 h450 k15
Bass Keeps Attack;85 l110 h2000 k20
808 Pump;100 h200 k30 s6
808 Long Pump;100 h200 1/2 k40 s10
808 Trap Pocket;100 h180 [X.....X...X.....] 3 1/1 s4
808 Drill Pocket;100 h180 [X..X..X...X..X..] 2.5 1/1 s4
Kick Pocket 4x4;100 h220 [X...X...X...X...] 2.5 1/1 s3
Kick Pocket Broken;100 h220 [X.....X.X...X...] 2.5 1/1 s3
Low Ramp;100 h250 up
Low Ramp Late;100 h250 up k30
Low Sine;80 h200 sine
Low Tide;70 h200 1Bar sine s30
Low Swell;85 h300 1/2 up s15
Deep Breath;75 h120 2Bars sine s60
Rumble Shape;90 l30 h140 k45 s15
Dub Weight;95 h130 1/2 hold s15
Club Floor;100 h110 k35 s5
Heavy Udder;100 h180 k48 s9
# House & Techno
House Pump;80 k10 s6
House Pump Deep;65 k20 s15
House Pump Hard;100 k5 s3
Deep House Chords;60 k25 s22
Tech House Bounce;85 1/4 hold k-20
Tech House Stab;75 1/8 k-15 s3
French House;95 k35 s8 o1
Filter House;90 l300 k30 s8
Jackin;80 1/8 k20 s4
Garage Shuffle;80 [X..x..X..x..X.x.] 2 1/1 s4
Disco Lift;70 k-15 s8 o1
Minimal Tick;50 1/16 k10 s2
Minimal Dip;60 1/2 k-60 s4
Techno Pump;95 k0 s3
Techno Rumble;100 k60 s6 h400
Techno Ramp;100 up k10 s2
Techno Hold;100 hold k15 s3
Warehouse;100 hold k35 s5
Peak Time;100 k15 s2 o1
Hypnotic Eighths;65 1/8 sine s6
Hypnotic Dotted;65 1/8D sine s6
Acid House;70 k-25 s3 l150
Detroit Chords;60 1/4D k15 s12
Dub Techno;55 1/2 k35 s35
Industrial Punch;100 sq k-25 s1.5
Schranz;100 1/8 k-20 s1
Hard Groove;85 [X..x..X.X..x..X.] 1.8 1/1 s3
Breaks Pocket;85 [X.....X..x..X...] 2 1/1 s3
After Hours;60 1/2 sine s30
Barn Rave;97 k22 s4 o1.5
# Trance & Big Room
Trance Pump;90 k30 s6
Trance Pump Soft;65 k30 s14
Trance Ramp;95 up k5 s4
Uplifting;85 k45 s8
Uplifting Pads;75 up k20 s18
Psy Bass;100 [X...X...X...X...] 1 1/1 s1
Psy Pads;85 1/8 up s3
Psy Triplet;85 1/8T up s2
Progressive;70 k35 s12
Progressive Long;75 1/2 k40 s18
Big Room;100 k40 s4
Big Room Hold;100 hold k25 s4
Big Room Wide;100 l200 k35 s5
Festival Lead;80 k20 s4 l150
Festival Chords;95 k38 s6
Festival Drop;100 k50 s3 o1.5
Mainstage;100 hold k45 s6 o1
Breakdown;50 k40 s30
Breakdown Swell;80 1Bar up s25
Build Eighths;80 1/8 up s4
Build Sixteenths;85 1/16 up s2
Build Thirty-Seconds;90 1/32 up s1
Supersaw Breath;85 k42 s10 l120
Hardstyle Tail;100 k55 s2
Hardstyle Reverse;95 1/2 down s5
Eurodance;85 sq k-10 s4
Italo Bounce;75 [X.X.X.X.X.X.X.X.] 1.4 1/1 s3
Hands in the Air;88 k32 s7 l250 o1
Laser Show;90 1/16 k-10 s1.5 l800
Cow Over the Moon;92 k36 s12 o1
# Lo-Fi & Hip-Hop
Lo-Fi Breath;45 k30 s25
Lo-Fi Wobble;30 1/2 sine s40
Lo-Fi Keys;40 k20 s20 l150
Dusty Pump;55 k35 s15 h6000
Tape Sag;35 1/2 k50 s45
Sleepy Beat;50 [X.....X...X.....] 4 1/1 s18
Study Session;35 [X.....x.X.......] 4 1/1 s22
Boom Bap Pocket;75 [X......XX.......] 2.5 1/1 s6
Boom Bap Snare;60 [....X.......X...] 2.5 1/1 s5
Boom Bap Both;70 [X...x..XX...x...] 2.5 1/1 s6
Head Nod;65 1/2 k20 s10
Lazy Kick;70 1/2 k30 p97 s12
Drunk Kick;70 [X......X..X....x] 2.5 1/1 s10
Trap Pocket;80 [X.....X.....X...] 2.5 1/1 s4
Trap Halftime;80 1/1 k-35 s6
Drill Bounce;80 [X..X..x...X..X..] 2 1/1 s4
Phonk;95 k25 s5 h9000
Cloud Rap;55 1/2 k40 s35
R&B Pocket;50 [X.....X..X......] 3 1/1 s14
Neo Soul;40 [X..x....X.x.....] 3 1/1 s16
Sample Chop;90 1/8 sq s3
Vinyl Stop and Go;85 1/2 sq s8
Snare Space;65 1/2 p50 k-20 s6
Memphis;85 1/4 hold s6
Jersey Club;95 [X...X...X..X..X.] 1.8 1/1 s3
Reggaeton;80 [X..x..X.X..x..X.] 2.2 1/1 s5
Afrobeat;65 [X..x...X..x.X...] 2.2 1/1 s7
Dancehall;75 [X..X..X.........] 2.5 1/1 s6
Late Bus Home;38 1/1 sine s50
Milk Crate;60 [X..X....x.X.....] 2.5 1/1 s9
# Pads & Strings
Gentle Pads;45 s20
Gentle Pads Late;45 k40 s25
Pads in Halves;55 1/2 s30
Pads in Bars;60 1/1 s45
Pad Wave;50 1/2 sine s25
Pad Wave Slow;50 1/1 sine s40
Pad Wave Very Slow;55 2Bars sine s60
Pad Triangle;50 1/2 tri s25
Pad Lift;60 1/1 up s30
Pad Fall;60 1/1 down s35
Pad Heartbeat;55 [X..x............] 3 1/1 s25
Pad Highs Move;60 l2000 1/2 sine s25
Pad Lows Move;60 h400 1/2 sine s30
Pad Mids Move;55 l400 h2500 1/2 sine s30
Strings Breathe;40 1/1 sine s50
Strings Pulse;50 1/8 s12
Strings Tremolo;40 1/16 sine s6
Strings Fast Tremolo;45 1/32 sine s3
Choir Pump;50 k35 s28 l150
Organ Pulse;60 1/8 sine s8
Synthwave Pad;75 k30 s14
Synthwave Eighths;55 1/8 k10 s10
Glass Pad;50 l1500 1/4 sine s18
Dark Pad;70 h1200 k40 s30
Warm Blanket;35 k45 s45
Slow Bow;65 1/2 up k30 s40
Dotted Air;50 1/4D sine s22
Triplet Air;50 1/4T sine s18
Evening Meadow;42 2Bars tri s70
Sleeping Herd;36 4Bars sine s90
)";
static const char* const part2 = R"(
# Swells & Reverse
Offbeat Swell;85 tri s10
Swell Eighth;85 1/8 up s6
Swell Half;85 1/2 up s15
Swell Bar;90 1/1 up s20
Swell Two Bars;90 2Bars up s25
Swell Four Bars;95 4Bars up s30
Swell Late;95 1/1 up k50 s15
Swell Very Late;100 1/1 up k80 s10
Swell Early;80 1/1 up k-40 s20
Reverse Quarter;90 down s6
Reverse Eighth;85 1/8 down s4
Reverse Half;90 1/2 down s10
Reverse Bar;90 1/1 down s15
Reverse Two Bars;90 2Bars down s20
Reverse Snap;100 down k60 s2
Reverse Pluck;95 1/8 down k-50 s2
Pluck Quarter;95 down k-55 s2
Pluck Sixteenth;95 1/16 down k-30 s1
Rise and Fall;85 1/1 tri s15
Rise and Fall Half;85 1/2 tri s10
Rise Late, Fall Fast;90 1/1 tri k55 s8
Rise Fast, Fall Slow;90 1/1 tri k-55 s8
Highs Swell;95 1/1 up l1500 s20
Lows Swell;95 1/1 up h500 s20
Into the One;100 1/1 up k65 s5 o1
Out of the One;85 1/1 down k-35 s10
Dotted Swell;85 1/4D up s10
Triplet Swell;85 1/4T up s8
Suction;100 1/2 up k60 s6 l200
Cow Jumps In;100 2Bars up k75 s4
# Gates & Chops
Gate 1/16;100 sq 1/16 s2
Gate 1/8;100 sq 1/8 s2
Gate 1/4;100 sq s2
Gate 1/2;100 sq 1/2 s3
Gate 1/32;100 sq 1/32 s1
Gate 1/16 Soft;65 sq 1/16 s5
Gate 1/8 Soft;65 sq 1/8 s7
Gate 1/8 Short;100 sq 1/8 k50 s2
Gate 1/8 Long;100 sq 1/8 k-50 s2
Gate 1/16 Short;100 sq 1/16 k45 s1
Gate 1/16 Long;100 sq 1/16 k-45 s1
Gate Offbeat;100 sq 1/8 p50 s2
Gate 1/4 Long;100 sq k-60 s3
Gate 1/4 Stab;100 sq k60 s3
Trance Gate A;100 [X.X.XX.X.X.XX.X.] 1 1/1 s2
Trance Gate B;100 [X..X..X.X..X.X..] 1 1/1 s2
Trance Gate C;100 [XX.X.XX.X.X.X...] 1 1/1 s2
Trance Gate D;100 [X.XX..X.XX..X.X.] 1 1/1 s2
Chop Shop;100 [X..XX...X..X....] 1 1/1 s1.5
Stutter End;100 [X...X...X.X.XXXX] 1 1/1 s1.5
Stutter Start;100 [XXXX..X...X...X.] 1 1/1 s1.5
Helicopter;85 1/32 tri s1.5
Tremolo Classic;60 1/8 sine s6
Tremolo Surf;75 1/16 sine s3
Highs Chopped;100 sq 1/16 l2000 s2
Lows Chopped;100 sq 1/8 h400 s4
Vocal Chop;95 [X.X..X..X.X.X...] 1 1/1 s3
Morse Code;100 [X.X.X...XX.XX...] 1 1/1 s1.5
Butcher Block;100 1/16 down s1
Fence Posts;100 [X...X...X...X.X.] 1.5 1/1 s1.5
# Triplets & Dotted
Triplet Chop;90 down 1/8T s3
Triplet Pump;85 1/4T
Triplet Pump Fast;80 1/8T
Triplet Pump Soft;50 1/4T s15
Triplet Pump Half;85 1/2T s8
Triplet Gate;100 sq 1/8T s2
Triplet Gate Fast;100 sq 1/16T s1
Triplet Gate Slow;100 sq 1/4T s3
Triplet Ramp;90 up 1/4T s4
Triplet Ramp Fast;90 up 1/8T s3
Triplet Wave;75 sine 1/4T s6
Triplet Wave Fast;70 sine 1/8T s4
Triplet Wave Half;75 sine 1/2T s12
Dotted Pump;85 1/8D
Dotted Pump Quarter;85 1/4D
Dotted Pump Half;85 1/2D s10
Dotted Pump Fast;80 1/16D s3
Dotted Gate;100 sq 1/8D s2
Dotted Gate Fast;100 sq 1/16D s1.5
Dotted Gate Quarter;100 sq 1/4D s3
Dotted Ramp;90 up 1/8D s4
Dotted Wave;75 sine 1/8D s6
Dotted Pluck;95 down 1/8D k-40 s2
Shuffle Pump;80 [X.....X...X.X.....X...X.] 4 1/1 s5
Shuffle Light;50 [X...x.X...x.X...x.X...x.] 2 1/1 s6
Twelve Eight;80 [X..X..X..X..] 2.5 1/1 s6
Six Eight;80 [X..x..] 2.5 1/2 s6
Waltzing Heifer;80 [X.x.x.] 1.6 1/2D s8
Three Against Four;85 [X...X...X...] 3 1/1 s5
Gallop;85 [X.xX.xX.xX.x] 1 1/1 s4
# Long Hold
Long Hold;90 hold
Long Hold Light;50 hold
Long Hold Full;100 hold s6
Long Hold Late;95 hold k45
Long Hold Early;90 hold k-40
Long Hold Smooth;85 hold s25
Hold Half;90 1/2 hold s8
Hold Half Late;95 1/2 hold k40 s10
Hold Bar;90 1/1 hold s12
Hold Bar Late;95 1/1 hold k45 s15
Hold Two Bars;90 2Bars hold s20
Hold Four Bars;90 4Bars hold s30
Hold Eighth;85 1/8 hold s4
Hold Sixteenth;85 1/16 hold s2
Hold Dotted;90 1/8D hold s4
Hold Triplet;90 1/4T hold s4
Hold Offbeat;90 hold p50 s5
Hold Lows;100 hold h250 s6
Hold Mids;85 hold l250 h3000 s6
Hold Highs;90 hold l3000 s4
Hold and Snap;100 sq k-15 s3
Hold and Glide;90 hold k20 s45
Room for the Kick;95 hold k-55 s3
Room for the Snare;80 1/2 hold p50 k-50 s4
Room for the Tail;100 hold k60 s8
Closed Until Three;100 1/1 sq s8
Closed Until Four;100 1/1 sq k-55 s8
Silence, Then Moo;100 2Bars sq k-60 s10
Chewing the Cud;70 1/1 hold k-30 s35
Standing Still;97 1/2 hold k65 s12
# Custom Grooves
Three and Free;95 1/2 [X.X.X...] 1
Three and Rest;95 [X...X...X.......] 3 1/1
Two and Rest;95 [X...X...........] 3 1/1
One and Rest;95 [X...............] 4 1/1
Skip the One;90 [....X...X...X...] 3 1/1
Skip the Two;90 [X.......X...X...] 3 1/1
Skip the Three;90 [X...X.......X...] 3 1/1
Tresillo;85 [X..X..X.] 2.5 1/2
Tresillo Long;85 [X.....X.....X...] 4 1/1 s8
Cinquillo;80 [X.XX.XX.] 1 1/2 s3
Son Clave;85 [X..X..X...X.X...] 2 1/1
Rumba Clave;85 [X..X...X..X.X...] 2 1/1
Bossa;65 [X..X..X...X..X..] 2 1/1 s8
Samba;75 [X..xX..xX..xX..x] 1 1/1 s4
Funky Drummer;80 [X.X...X...X..X..] 1.8 1/1 s4
Amen Pocket;85 [X.X.......XX....] 1.8 1/1 s4
Two Step;85 [X.........X.....] 3 1/1 s4
Two Step Snares;75 [X...x.....X.x...] 3 1/1 s4
Push and Pull;80 [X..X.X..X..X.X..] 1.8 1/1 s4
Syncopated Lift;80 [X.....X....X....] 3 1/1 s6
Four Plus Ghosts;85 [X..xX...X..xX...] 2 1/1 s4
Offbeat Ghosts;75 [X.x.X.x.X.x.X.x.] 1.6 1/1 s4
Accent on One;90 [X...x...x...x...] 3 1/1 s5
Accent on Three;85 [x...x...X...x...] 3 1/1 s5
Euclid 5 of 8;85 [X.XX.XX.] 1.2 1/1 s5
Euclid 7 of 16;85 [X..X.X.X..X.X.X.] 1.5 1/1 s4
Euclid 5 of 16;85 [X..X..X..X..X...] 2.4 1/1 s5
Last Bar Fill;90 [X...X...X...X.XX] 1 1/1 s3
Marching Hooves;80 [X.x.X.x.] 1.6 1/2 s5
Hoedown;85 [X..xX.X.X..xX.X.] 1 1/1 s4
# Free & Slow
Slow Tide, Free;60 0.12hz sine s40
Slow Tide, Deep;90 0.12hz sine s40
Ocean;55 0.08hz sine s80
Deep Ocean;85 0.05hz sine s100
Drift;40 0.2hz tri s60
Drift Fast;45 0.6hz tri s30
Breathe In, Breathe Out;65 0.25hz sine s50
Calm Breath;45 0.18hz sine s70
Heartbeat 60;70 1hz [X..x........] 2.5 s12
Heartbeat 90;75 1.5hz [X..x........] 2.5 s10
Resting Pulse;50 1.1hz s20
Free Pump 1 Hz;80 1hz
Free Pump 2 Hz;80 2hz
Free Pump 3 Hz;80 3hz s5
Tremolo 4 Hz;60 4hz sine s6
Tremolo 6 Hz;60 6hz sine s5
Tremolo 8 Hz;60 8hz sine s4
Tremolo Shallow;25 5hz sine s6
Leslie Slow;35 0.8hz sine s25 l800
Leslie Fast;40 6.7hz sine s5 l800
Flutter 12 Hz;65 12hz tri s2
Flutter 18 Hz;70 18hz tri s1.5
Broken Radio;95 9hz sq s1
Searchlight;80 0.3hz up k40 s30
Lighthouse;85 0.15hz tri k60 s40
Slow Leak;75 0.1hz down s60
Slow Fill;75 0.1hz up s60
Highs Come and Go;80 0.15hz sine l2000 s50
Lows Come and Go;80 0.15hz sine h300 s60
Passing Cloud;50 0.07hz hold s120
# Weird Cow Stuff
Four Stomachs;90 [X...x...X..x..x.] 2 1/1 s8
Hiccup;95 [X..XX...........] 1 1/1 s2
Udder Chaos;90 [X..x.X..xX..x.X.] 1 1/1 s3
Mad Cow;100 [XxX.x.XX..x.X.x.] 1 1/2 s1.5
Tipsy Cow;75 [X....x..X.....x.] 2.8 1/1 s20
Cowbell Fever;90 1/16D k-30 s2 l700
Electric Fence;100 24hz sq s0.5
Milking Machine;90 1.3hz [X.X.] 0.9 s15
Tractor Idle;80 11hz k-20 s3 h800
Tractor Won't Start;95 [X.X.X.XXX.......] 0.9 1/1 s3
Tail vs Flies;85 1/32 k-40 s1 l3000
Moo;85 1/2 tri k-35 s45 h900
Moo Backwards;85 1/2 tri k35 s45 h900
Rodeo;95 [X.XX.X.X..XX.X..] 1 1/1 s2
Stampede;95 1/16T k10 s2
Alien Abduction;100 2Bars up k85 s3 l300
Crop Circles;80 1/4T sine p25 s10
Haunted Barn;70 0.35hz [X..x.x....] 1.5 s40
Butter Churn;65 2.4hz sine k35 s12
Yoghurt;40 1/2D sine k-45 s70
Sour Milk;85 1/8D tri k70 s4
Cheese Holes;100 [X..X.....X.X...X] 0.8 1/1 s3
Broken Tail Light;100 [X.XX......X....X] 0.7 1/1 s1
Grass-Fed Glitch;100 1/32 sq k35 s0.8
Jurassic Cow;95 1/1 hold p12 k30 s10 h500
Disco Bull;92 [X.x.X.x.X.x.XxX.] 1 1/1 s4
Cosmic Heifer;80 4Bars tri k40 s60 l400
Seven Legged Cow;85 [X...X.X...X...] 1.7 1/2D s5
Rocket Udder;100 1/4 up k90 s1.5 o1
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
        auto all = ducks::readPresetText (part1, read);
        for (auto& f : ducks::readPresetText (part2, read)) all.push_back (f);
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
