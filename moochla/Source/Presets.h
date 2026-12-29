// 74 Presets. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
#pragma once
namespace moo
{
// Kabel: Quelle l LOOP, c CHAOS, k KEYS, p PRESSURE | Ziel r RATIO w TWIST f FOLD s SKEW a ATTACK d DECAY o TONE b WOOD e SPEED | Staerke in Zehnteln
struct Preset { const char* name; float tune, ratio, twist, fold, skew, attack, decay, tone, wood, speed, drunk, stoned, spaced, room; const char* cables; const char* ring; int scale; bool loop; float stray = 0; int way = 0; const char* shakes = ""; };   // way: 0 vor, 1 zurueck, 2 hin und her, 3 betrunken. shakes: Ziel,Form,Schlaege (unter 0: frei),Prozent je Modulator
struct Bank { const char* name; int size; };
inline const Bank kBanks[] = { { "EASEL", 12 }, { "BASS", 11 }, { "WOOD", 11 }, { "METAL", 10 }, { "SLOW", 10 }, { "BROKEN", 10 }, { "SHAKEN", 10 } };
inline const Preset kPresets[] = {
//                     TUNE  RATIO TWIST FOLD  SKEW  ATT   DECAY TONE  WOOD  SPEED DRUNK STON  SPACE ROOM
    { "FIRST FOLD",     .50f, .18f, .15f, .42f, .50f, .00f, .42f, .85f, .85f, .50f, .00f, .00f, .00f, .25f, "cf3 pw7",     "0..c..7.0.f..a.c", 0, false },
    { "WOODEN UDDER",   .50f, .27f, .30f, .20f, .50f, .00f, .25f, .70f, 1.0f, .50f, .00f, .00f, .00f, .30f, "cr3 po5",     "0c7f0ca70c5f0c37", 0, false },
    { "ACORN BASS",     .50f, .09f, .22f, .50f, .70f, .00f, .38f, .63f, .80f, .50f, .00f, .00f, .00f, .08f, "kf4 pw5",     "0.0.0..30.0..a.7", 0, false },
    { "BUBBLING BROOK", .60f, .55f, .35f, .30f, .40f, .00f, .22f, .85f, .95f, .66f, .35f, .00f, .25f, .40f, "cf5 lw4 cd5", "cfj7m",            0, true },
    { "BERKELEY BARN",  .50f, .64f, .50f, .62f, .35f, .00f, .50f, .82f, .70f, .50f, .00f, .00f, .30f, .50f, "ls6 pf4",     "0.c7.f.",          0, false },
    { "HIPPIE HEIFER",  .50f, .18f, .30f, .55f, .60f, .25f, .70f, .70f, .60f, .50f, .00f, .70f, .20f, .55f, "lo4 kd3",     "c..j..f.",         0, false },
    { "TIN CAN COAST",  .55f, .55f, .60f, .15f, .50f, .00f, .30f, .96f, .75f, .50f, .15f, .00f, .00f, .30f, "cr6 pb6",     "0c7f0ca",          0, false },
    { "FOGHORN",        .25f, .18f, .12f, .80f, .30f, .50f, .85f, .63f, .35f, .50f, .00f, .30f, .00f, .60f, "pf6 ls3",     "0....7.",          0, false },
    { "TAPE ROOM 1963", .65f, .82f, .75f, .50f, .80f, .00f, .28f, .78f, .85f, .55f, .60f, .00f, .60f, .45f, "ce4 cr4 lf4", "o.jm.rh",          0, true },
    { "RUBBER CALF",    .40f, .09f, .55f, .30f, .25f, .00f, .30f, .74f, .90f, .50f, .10f, .35f, .00f, .12f, "pw7 kd4",     "0.0c.30.7.",       0, false },
    { "GLASS PASTURE",  .75f, .73f, .25f, .10f, .50f, .00f, .62f, 1.0f, .55f, .50f, .00f, .00f, .50f, .65f, "cd4 pf4",     "o..j..m.o.r..m..", 0, false },
    { "BROKEN FENCE",   .40f, .27f, .95f, .95f, .75f, .00f, .35f, .85f, .40f, .50f, .40f, .00f, .00f, .15f, "cf6 lw5 ps5", "0030c.0a05",       0, false },

    { "BIG SUR SUB",    .50f, .18f, .08f, .18f, .50f, .00f, .48f, .55f, .55f, .50f, .00f, .00f, .00f, .00f, "pf5",         "0..0..0.0..0.3.5", 0, false },
    { "FAT HOOF",       .25f, .09f, .30f, .46f, .62f, .00f, .40f, .72f, .78f, .50f, .00f, .00f, .00f, .05f, "cf2 pw5",     "c.cc.fc.c.cj.fca", 0, false },
    { "CELLAR DOOR",    .50f, .00f, .40f, .34f, .40f, .00f, .34f, .60f, .90f, .50f, .00f, .00f, .00f, .18f, "co3 pf6",     "0...0.3...0.a.7.", 0, false },
    { "ACID MILK",      .50f, .18f, .05f, .62f, .85f, .00f, .30f, .62f, .85f, .50f, .00f, .25f, .00f, .10f, "co6 pf5",     "00c0f0c300a0c0fa", 0, false },
    { "SLOPPY STEAK",   .50f, .09f, .20f, .38f, .55f, .02f, .44f, .66f, .60f, .50f, .30f, .35f, .00f, .12f, "cf4 kd2",     "0..3..5..7..5..3", 0, false },
    { "TRACTOR IDLE",   .25f, .00f, .55f, .55f, .70f, .00f, .20f, .58f, .50f, .67f, .20f, .00f, .00f, .08f, "lf5 cw3",     "0000c000",         0, true },
    { "UPRIGHT COW",    .50f, .18f, .18f, .22f, .58f, .00f, .50f, .62f, .92f, .50f, .10f, .00f, .00f, .20f, "cw3 po4",     "0.7.c.a.7.5.3.2.", 1, false },
    { "PEDAL STEER",    .50f, .27f, .22f, .30f, .45f, .00f, .36f, .68f, .70f, .50f, .00f, .00f, .00f, .06f, "ks5 pw6",     "0.00.0.00.0.0c0.", 0, false },
    { "MUD WRESTLER",   .25f, .00f, .72f, .66f, .60f, .00f, .32f, .55f, .62f, .50f, .15f, .00f, .00f, .10f, "cw4 pf4",     "c..cc..fc..c..7.", 0, false },
    { "SUNSET DUB",     .50f, .18f, .10f, .28f, .50f, .00f, .55f, .52f, .70f, .50f, .00f, .15f, .22f, .30f, "po6",         "0..0....3..5....", 0, false },
    { "KNUCKLE BASS",   .50f, .36f, .34f, .40f, .66f, .00f, .26f, .74f, 1.0f, .50f, .00f, .00f, .00f, .04f, "cf4 pw6",     "0.c0..c.0.f0..ac", 0, false },

    { "BONGO TREE",     .60f, .27f, .24f, .12f, .50f, .00f, .20f, .74f, 1.0f, .50f, .12f, .00f, .00f, .22f, "cd4 pw5",     "0c.7c.0.f.c7.a.c", 0, false },
    { "HOLLOW LOG",     .50f, .18f, .28f, .16f, .50f, .00f, .24f, .60f, 1.0f, .50f, .00f, .00f, .00f, .38f, "cw4 pf4",     "0..7..c..7..5..7", 0, false },
    { "MARIMBA MOO",    .75f, .82f, .16f, .06f, .50f, .00f, .36f, .80f, .95f, .50f, .00f, .00f, .00f, .30f, "pw5 kd4",     "0c7c3c7ca7f7c7a7", 0, false },
    { "WOODPECKER",     .75f, .45f, .20f, .20f, .40f, .00f, .10f, .90f, 1.0f, .78f, .10f, .00f, .00f, .25f, "cd3 lo3",  "ccc.f.ccc...j...", 0, true },
    { "COCONUT CLOP",   .60f, .36f, .36f, .24f, .30f, .00f, .15f, .72f, 1.0f, .50f, .10f, .00f, .00f, .30f, "cr3 cd3",     "c.fc.fc.c.fc.fcc", 0, false },
    { "REDWOOD KNOCK",  .25f, .27f, .30f, .28f, .50f, .00f, .22f, .66f, 1.0f, .50f, .00f, .00f, .00f, .55f, "cw3 po5",     "c...f.c...a.c.7.", 0, false },
    { "CLAY POT",       .55f, .64f, .22f, .10f, .55f, .00f, .28f, .70f, .98f, .50f, .20f, .00f, .00f, .20f, "cr4 pf3",     "0.7.c7.f.c.7a.7", 0, false },
    { "STICK FIGURE",   .65f, .18f, .12f, .36f, .20f, .00f, .12f, .86f, 1.0f, .50f, .00f, .00f, .00f, .10f, "cf4 pd6",     "0cf0cf0cj0cf0c7a", 0, false },
    { "TEAK TICKLE",    .75f, .55f, .30f, .08f, .50f, .00f, .18f, .82f, .98f, .50f, .00f, .00f, .35f, .30f, "cw4 pd4",     "o.j.m.f.j.",       0, false },
    { "CORK POP",       .50f, .91f, .40f, .05f, .50f, .00f, .14f, .58f, 1.0f, .50f, .15f, .00f, .00f, .16f, "co5 cd3",     "c7.cf.7c.a7",      0, false },
    { "KALIMBA CALF",   .75f, .73f, .20f, .14f, .60f, .00f, .40f, .78f, .90f, .50f, .06f, .00f, .15f, .34f, "cf2 pw4",     "0.7.c.f.j.f.c.7.", 0, false },

    { "TEMPLE TIN",     .50f, .64f, .55f, .12f, .50f, .00f, .72f, .92f, .60f, .50f, .00f, .00f, .00f, .60f, "pw4 cd2",     "0.......c.....7.", 0, false },
    { "GAMELAN GRASS",  .60f, .27f, .50f, .10f, .50f, .00f, .56f, .95f, .72f, .50f, .10f, .00f, .00f, .45f, "cr4 kd4",     "0c5c7c5cac7cfc7c", 0, false },
    { "COWBELL CLOUD",  .75f, .36f, .62f, .20f, .60f, .00f, .34f, .90f, .80f, .50f, .00f, .00f, .45f, .50f, "cw4 pf5",     "c..c..c.c..cf.c.", 0, false },
    { "MUSIC BOX 5AM",  .75f, 1.0f, .14f, .00f, .50f, .00f, .45f, 1.0f, .85f, .50f, .25f, .00f, .20f, .50f, "pw4",         "ojmrojfcmjrjo.m.", 0, false },
    { "PIPE DREAM",     .50f, .55f, .44f, .30f, .45f, .00f, .50f, .88f, .68f, .50f, .00f, .20f, .25f, .55f, "cr5 pf4",     "0.f.c.j.7",        0, false },
    { "RAZOR WIRE",     .50f, .91f, .70f, .40f, .30f, .00f, .30f, .98f, .55f, .50f, .00f, .00f, .00f, .15f, "cw5 ps5",     "0.0f.0.c0.0a.07.", 0, false },
    { "FROZEN TROUGH",  .75f, .64f, .34f, .04f, .50f, .00f, .66f, 1.0f, .50f, .50f, .00f, .00f, .30f, .75f, "cd4 pw4",     "c...j...m...r...", 0, false },
    { "SPOON SOLO",     .65f, .55f, .48f, .08f, .50f, .00f, .24f, .94f, .92f, .50f, .18f, .00f, .00f, .24f, "cr7 pw4",     "0c0f0c0j0c0f0ca7", 0, false },
    { "CHURCH OF COW",  .25f, .45f, .52f, .18f, .50f, .00f, .90f, .86f, .52f, .50f, .00f, .00f, .00f, .80f, "pf4 lw2",     "c.....7.....f...", 0, false },
    { "ANTENNA",        .75f, .82f, .46f, .26f, .70f, .00f, .20f, .92f, .70f, .50f, .10f, .00f, .20f, .20f, "cr5 ce3 pf4", "0j0c0f0m",         0, false },

    { "MORNING MIST",   .50f, .18f, .12f, .24f, .50f, .55f, .80f, .70f, .40f, .30f, .00f, .30f, .00f, .70f, "lf3 po4",     "0..7..c..f..",     0, false },
    { "WHALE COUSIN",   .25f, .09f, .28f, .30f, .40f, .45f, .85f, .60f, .55f, .30f, .20f, .80f, .15f, .70f, "lw4 cf3",     "c...j...f...a...", 0, false },
    { "BOWED FENCE",    .50f, .18f, .36f, .60f, .65f, .40f, .75f, .72f, .45f, .40f, .10f, .20f, .00f, .45f, "ps6 lf3",     "0...3...5...7...", 0, false },
    { "SLOW CHEW",      .50f, .27f, .20f, .45f, .50f, .30f, .70f, .66f, .60f, .20f, .00f, .50f, .00f, .50f, "lf6 cw3",     "0.c.7.f.",         0, true },
    { "HAMMOCK",        .50f, .18f, .10f, .16f, .60f, .35f, .78f, .62f, .50f, .40f, .30f, .60f, .20f, .60f, "lo5",         "c.f.j.f.",         0, false },
    { "SOLAR PANEL",    .75f, .64f, .22f, .12f, .50f, .50f, .82f, .84f, .30f, .40f, .00f, .15f, .40f, .75f, "kw4 pf4",     "0.7.c.7.f.c.",     0, false },
    { "OCEAN BREATH",   .25f, .00f, .60f, .36f, .50f, .60f, .88f, .56f, .40f, .30f, .00f, .40f, .00f, .80f, "lf4 cr3",     "c......f......",   0, false },
    { "SILO CHOIR",     .60f, .45f, .16f, .50f, .22f, .42f, .76f, .74f, .45f, .40f, .20f, .25f, .10f, .70f, "ps5 cf3",     "0.7.c.a.",         0, false },
    { "LAVA COW",       .25f, .18f, .44f, .70f, .55f, .28f, .80f, .54f, .55f, .30f, .00f, .70f, .00f, .40f, "lo4 cf5",     "c...7...a...5...", 0, false },
    { "LAST BUS HOME",  .50f, .36f, .14f, .32f, .50f, .22f, .72f, .68f, .65f, .40f, .10f, .45f, .35f, .55f, "cd4 pw4",     "c..7..a..5..",     0, false },

    { "FENCE SHOCK",    .50f, 1.0f, .90f, .60f, .60f, .00f, .16f, 1.0f, .45f, .50f, .20f, .00f, .00f, .10f, "cw7 pf5",     "00.0c.00f.0.0c.a", 0, false },
    { "RADIO MILK",     .65f, .27f, 1.0f, .50f, .40f, .00f, .28f, .84f, .60f, .60f, .50f, .00f, .20f, .20f, "cr8 co5",     "0.7f.c.",          0, true },
    { "DROPPED CRATE",  .40f, .55f, .80f, .78f, .70f, .00f, .24f, .78f, .75f, .50f, .60f, .00f, .00f, .30f, "cf7 cd6 pw4", "0c.0..7f..0.a.c.", 0, false },
    { "ANGRY WASP",     .75f, .09f, .66f, .85f, .90f, .00f, .12f, .90f, .55f, .90f, .10f, .00f, .00f, .06f, "lf6 cs4",     "c.c.f.c.",         0, true },
    { "MODEM CALF",     .60f, .82f, .85f, .20f, .50f, .00f, .15f, .96f, .50f, .67f, .00f, .00f, .15f, .12f, "cr9 cw5",     "0cfj0m7c",         0, true },
    { "TOO MUCH HAY",   .50f, .18f, .50f, 1.0f, .50f, .00f, .40f, .66f, .70f, .50f, .30f, .00f, .00f, .18f, "cf8 ko4",     "0.0c0.f00.a07.c3", 0, false },
    { "STATIC HERD",    .25f, .91f, 1.0f, .70f, .30f, .00f, .20f, .74f, .85f, .50f, .40f, .00f, .30f, .35f, "cb6 cw4 pd5", "c.f.c..jc.a.c.7.", 0, false },
    { "CURDLED",        .50f, .45f, .74f, .56f, .80f, .05f, .46f, .64f, .60f, .50f, .70f, .50f, .00f, .25f, "ce5 lf5 cr5", "0.3.c.a.7.",       0, true },
    { "HOT GRILL",      .40f, .18f, .35f, .92f, .75f, .00f, .30f, .70f, .50f, .50f, .00f, .00f, .00f, .08f, "co5 pf6",     "0.00c.000.f0a.0c", 0, false },
    { "SHE FELL OVER",  .50f, .64f, .92f, .88f, .95f, .00f, .55f, .82f, .60f, .55f, .80f, .30f, .40f, .40f, "cf6 cr6 lw6", "0f.c.7j..0.",      0, true },

    { "LOST CALF",      .50f, .18f, .16f, .40f, .50f, .00f, .40f, .84f, .86f, .50f, .00f, .00f, .00f, .26f, "cf2 pw5",     "0..c..7.0.f..a.c", 0, false, .45f, 0, "FOLD,0,16,22" },
    { "OPEN GATE",      .50f, .27f, .24f, .18f, .50f, .00f, .26f, .74f, 1.0f, .50f, .06f, .00f, .00f, .30f, "cd3 po4",     "0c.7f.c0.7af0c7.", 0, false, .85f, 0, "TONE,6,8,30" },
    { "SHRINKING HERD", .50f, .55f, .20f, .30f, .50f, .00f, .30f, .82f, .90f, .50f, .00f, .00f, .15f, .30f, "cf3 pw4",     "0c7fcj7m0cafcj7o", 0, false, 0, 0, "STEPS,3,32,80 TWIST,0,6,20" },
    { "TAPE WOBBLE",    .50f, .18f, .14f, .34f, .50f, .00f, .62f, .76f, .70f, .50f, .10f, .10f, .15f, .45f, "pw5",         "0.7.c.f.j.f.c.7.", 0, false, 0, 0, "TUNE,0,-.74,2 TUNE,6,-.55,2 TONE,6,16,18" },
    { "THERE AND BACK", .75f, .82f, .18f, .08f, .50f, .00f, .34f, .82f, .95f, .50f, .00f, .00f, .20f, .34f, "cw3 kd3",     "037acfj",          0, false, 0, 2, "DECAY,0,12,25" },
    { "TWO BEERS",      .50f, .09f, .28f, .44f, .62f, .00f, .34f, .70f, .84f, .50f, .15f, .10f, .00f, .12f, "cf3 pw5",     "0.0c..f0.a.07..3", 0, false, .20f, 3, "SKEW,6,8,30" },
    { "FOLLOW THE HILL", .50f, .18f, .14f, .26f, .50f, .00f, .36f, .80f, .92f, .50f, .00f, .00f, .00f, .28f, "cf2 po3",    "0.c7.f0c.7a.c7f.", 0, false, 0, 0, "PITCH,5,8,70 FOLD,1,32,25" },
    { "SLEEPWALKER",    .50f, .18f, .20f, .36f, .55f, .25f, .74f, .66f, .60f, .40f, .10f, .45f, .10f, .60f, "lf2 cw3",     "0.7.c.f.",         0, false, .55f, 2, "PITCH,6,32,50 ROOM,0,16,20" },
    { "MOVING FENCE",   .60f, .64f, .30f, .22f, .45f, .00f, .24f, .86f, .88f, .50f, .00f, .00f, .00f, .22f, "cr4 pd4",     "0c0f.7c.0ja.c.f7", 0, false, 0, 0, "START,3,16,100 RATIO,5,8,30" },
    { "SHIVER",         .75f, .45f, .16f, .20f, .50f, .10f, .70f, .84f, .55f, .50f, .00f, .15f, .25f, .60f, "pf4",         "c...j...f...o...", 0, false, .25f, 0, "FOLD,0,-.80,10 TONE,0,-.76,8 TUNE,0,-.78,1" },
};
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace moo
