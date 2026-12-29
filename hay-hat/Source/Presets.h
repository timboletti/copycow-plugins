// Presets. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen.
// Muster: x Schlag, X Accent, o leise, 2 bis 4 Roll, . Pause. Typen nach dem Drehrad: 0 808, 1 909, 2 606, 3 SWEAT, 4 SILK, 5 DUST, 6 BRASS, 7 TIN, 8 RIDE
#pragma once
#include "Beat.h"
namespace hay
{
struct PresetLayer { int type = 0; float t = .5f, d = .5f, c = .2f, pan = .5f, l = 0; };
struct Preset { const char* name; const char* open; const char* closed; int ot, ct; float swing, human; float o[4], c[4]; float ow, cw; float drunk, stoned, spaced; int fill; PresetLayer ly[2] = {}; };   // o: TUNE DECAY COLOR DIRT, c: TUNE DECAY COLOR TAK, dann WIDE
struct Bank { const char* name; int size; };
inline const Bank kBanks[] = { { "HOUSE", 14 }, { "TECHNO", 14 }, { "MACHINE", 12 }, { "BROKEN", 12 }, { "ODD", 12 }, { "LAYERS", 12 } };
inline const Preset kPresets[] = {
    // HOUSE
    { "FIRST HAY",        "..X...X...X...X.", "xo.oxo.oxo.oxo.x", 3, 4, .30f, .12f, { .44f, .50f, .30f, .60f }, { .52f, .36f, .35f, .50f }, .25f, .10f, 0, 0, 0, 0 },
    { "OFFBEAT BARN",     "..X...X...X...X.", "xx.xxx.xxx.xxx.x", 3, 4, .15f, .08f, { .50f, .45f, .15f, .50f }, { .55f, .30f, .30f, .55f }, .30f, .10f, 0, 0, 0, 0 },
    { "SHUFFLE STABLE",   "..x...x...x...x.", "XxxxXxxxXxxxXxxx", 3, 5, .85f, .15f, { .52f, .40f, .35f, .35f }, { .55f, .34f, .50f, .40f }, .20f, .20f, 0, 0, 0, 1 },
    { "NINE O MOO",       "..X...X...X...X.", "x.xxx.xxx.xxx.xx", 1, 1, .30f, .05f, { .50f, .50f, .36f, .25f }, { .50f, .39f, .36f, .35f }, .40f, .10f, 0, 0, 0, 2 },
    { "ROLLING SILK",     "..........x.....", "XoxXoxXoxXoxXo22", 3, 4, .20f, .10f, { .42f, .55f, .30f, .50f }, { .60f, .30f, .20f, .35f }, .30f, .35f, 0, 0, 0, 0 },
    { "SUNDAY MILKING",   "..X...X...X...X.", "o.xoo.xoo.xoo.xo", 1, 4, .55f, .20f, { .46f, .42f, .20f, .30f }, { .50f, .28f, .40f, .25f }, .35f, .25f, 0, 0, 0, 2 },
    { "DISCO HEIFER",     "..X...X...X...X.", "XoxoXoxoXoxoXoxo", 1, 1, .10f, .10f, { .54f, .44f, .22f, .15f }, { .56f, .26f, .20f, .30f }, .45f, .15f, 0, 0, 0, 2 },
    { "DEEP TROUGH",      "......x.......x.", "..x...x...x...xo", 5, 5, .40f, .18f, { .40f, .60f, .25f, .35f }, { .42f, .34f, .35f, .30f }, .40f, .20f, 0, .15f, 0, 0 },
    { "GARAGE CALF",      "..X....x..X...x.", "x.xx.xx.x.xx.x2x", 1, 4, .78f, .15f, { .52f, .36f, .24f, .30f }, { .60f, .22f, .30f, .60f }, .30f, .20f, 0, 0, 0, 1 },
    { "VELVET UDDER",     "..x...x...x...x.", "ooxoooxoooxoooxo", 4, 4, .35f, .14f, { .44f, .52f, .30f, .20f }, { .50f, .30f, .30f, .10f }, .60f, .40f, 0, 0, 0, 2 },
    { "PIANO COW",        "..X...X...X...X2", "x.x.x.x.x.x.x.xx", 1, 2, .20f, .06f, { .55f, .48f, .18f, .20f }, { .52f, .30f, .20f, .40f }, .35f, .10f, 0, 0, 0, 0 },
    { "HAYLOFT LOVE",     "..X...X..oX...X.", "xoxoxo2oxoxoxoxo", 3, 3, .48f, .22f, { .40f, .46f, .35f, .55f }, { .48f, .30f, .40f, .40f }, .20f, .15f, 0, 0, 0, 4 },
    { "SLOW DANCE",       "......X.......X.", "x.ooX.oox.ooX.oo", 0, 5, .60f, .16f, { .45f, .56f, .20f, .35f }, { .46f, .40f, .35f, .30f }, .30f, .10f, 0, 0, 0, 0 },
    { "LATE SHIFT",       "..x...X...x...X.", "xo.xxo.xxo.xxo.x", 5, 4, .42f, .20f, { .42f, .50f, .30f, .50f }, { .54f, .30f, .30f, .45f }, .25f, .20f, 0, 0, .25f, 0 },
    // TECHNO
    { "WAREHOUSE SWEAT",  "..X...X...X..xX.", "xoxoxoxXxoxoxo2X", 3, 4, .42f, .20f, { .38f, .60f, .45f, .75f }, { .46f, .34f, .40f, .60f }, .10f, 0, 0, 0, 0, 4 },
    { "STEAM MILKER",     "X.......X.......", ".xxx.xxx.xxx.xx2", 1, 0, 0, .05f, { .30f, .95f, .26f, .95f }, { .40f, .28f, .60f, .50f }, .60f, .10f, 0, 0, 0, 0 },
    { "PEAK TIME PEN",    "..X...X...X...X.", "xxxxxxxxxxxxxxxx", 1, 1, 0, .04f, { .58f, .46f, .22f, .60f }, { .60f, .22f, .16f, .60f }, .30f, .10f, 0, 0, 0, 0 },
    { "TUNNEL HERD",      "......x.........", "..x...x...x...x.", 5, 4, .10f, .08f, { .36f, .70f, .30f, .60f }, { .44f, .36f, .30f, .40f }, .50f, .30f, 0, 0, .40f, 3 },
    { "HARD FENCE",       "..X...X...X...X.", "X.xxX.xxX.xxX.x3", 0, 0, 0, .03f, { .60f, .40f, .10f, .95f }, { .62f, .20f, .10f, .90f }, .20f, .05f, 0, 0, 0, 4 },
    { "RIDE THE BULL",    "X.x.X.x.X.x.X.x.", ".x.x.x.x.x.x.x.x", 8, 4, 0, .10f, { .50f, .30f, .10f, .30f }, { .60f, .24f, .30f, .40f }, .40f, .10f, 0, 0, 0, 0 },
    { "ACID MEADOW",      "..x...x...x..xx.", "xoxxoxxoxxoxxoxx", 2, 2, .12f, .06f, { .54f, .44f, .10f, .50f }, { .58f, .24f, .10f, .55f }, .30f, .15f, 0, 0, 0, 0 },
    { "SMOKE BARN",       "..X.......X.....", "ooxoooxoooxooox2", 5, 5, .22f, .15f, { .34f, .66f, .35f, .55f }, { .40f, .30f, .45f, .35f }, .55f, .25f, 0, .20f, 0, 3 },
    { "METAL TROUGH",     "...x...X...x...X", "x.x.x.x.x.x.x.x.", 6, 6, 0, .05f, { .42f, .44f, .05f, .50f }, { .50f, .20f, .05f, .70f }, .35f, .10f, 0, 0, 0, 1 },
    { "DUB PASTURE",      "......X.........", "..o...x...o...x.", 5, 5, .18f, .12f, { .40f, .64f, .30f, .40f }, { .46f, .34f, .35f, .30f }, .50f, .20f, 0, .15f, .65f, 3 },
    { "DETROIT COWBOY",   "..X..x..X..x..X.", "xxoxxxoxxxoxxxox", 1, 0, .24f, .10f, { .52f, .42f, .15f, .35f }, { .54f, .28f, .10f, .40f }, .30f, .10f, 0, 0, 0, 2 },
    { "FIVE AM FIELD",    "..x...x...x...x.", "XoxoxoxoXoxoxoxo", 4, 4, .15f, .10f, { .48f, .62f, .25f, .25f }, { .56f, .26f, .25f, .25f }, .70f, .40f, 0, 0, .20f, 2 },
    { "RAW HIDE",         "..X...X...X...X.", "x.xox.xox.xox.xo", 3, 3, .36f, .24f, { .36f, .54f, .30f, .95f }, { .44f, .30f, .30f, .70f }, 0, 0, 0, 0, 0, 4 },
    { "HYPNO HEN",        ".......x........", "x.xx.x.xx.xx.x.x", 2, 4, .08f, .05f, { .62f, .40f, .15f, .30f }, { .62f, .24f, .25f, .45f }, .45f, .30f, 0, 0, 0, 1 },
    // MACHINE
    { "EIGHT O HAY",      "......x.......X.", "x.x.x.x.x.x.x.x.", 0, 0, 0, 0, { .50f, .60f, 0, .10f }, { .50f, .44f, 0, .25f }, 0, 0, 0, 0, 0, 0 },
    { "ELECTRO UDDER",    "....x.....x...x.", "X.xxX.xxX.xxX.xx", 2, 6, 0, 0, { .62f, .30f, 0, .60f }, { .70f, .26f, 0, .80f }, .40f, .30f, 0, 0, 0, 4 },
    { "TAK TAK TAK",      "................", "X.xxX.xxX.xxX.x2", 3, 5, 0, .05f, { .50f, .40f, .10f, .50f }, { .60f, .22f, .20f, .95f }, .20f, .20f, 0, 0, 0, 0 },
    { "TIN SOLDIER",      "..x...x...x...x.", "xxxxxxxxxxxxxxxx", 7, 7, 0, 0, { .50f, .40f, 0, .40f }, { .55f, .22f, 0, .50f }, .30f, .10f, 0, 0, 0, 0 },
    { "SIX O SIX PACK",   "..X...X...X...X.", "x.x.x.x.x.x.x.x.", 2, 2, 0, 0, { .50f, .46f, 0, .20f }, { .50f, .30f, 0, .30f }, 0, 0, 0, 0, 0, 0 },
    { "NEON MILK",        "....X.......X...", "x.xxx.xxx.xxx.xx", 4, 4, 0, .04f, { .56f, .50f, .40f, .20f }, { .64f, .24f, .30f, .30f }, .80f, .50f, 0, 0, 0, 2 },
    { "ROBOT FARMER",     "...x..x....x..x.", "X..xX..xX..xX..x", 7, 2, 0, 0, { .60f, .34f, .05f, .50f }, { .66f, .20f, 0, .70f }, .30f, .10f, 0, 0, 0, 4 },
    { "COPPER WIRE",      "..x.....x.x.....", "xoxoxoxoxoxoxoxo", 6, 6, .10f, .05f, { .56f, .36f, 0, .30f }, { .60f, .20f, 0, .50f }, .50f, .25f, 0, 0, 0, 1 },
    { "BOOM BAP BALE",    "......x.......x.", "x.xxx.x.x.xxx.x2", 3, 3, .62f, .26f, { .40f, .40f, .30f, .60f }, { .42f, .30f, .30f, .45f }, 0, 0, 0, 0, 0, 4 },
    { "CLEAN PLATE",      "..x...x...x...x.", "x.x.x.x.x.x.x.x.", 1, 1, 0, .06f, { .50f, .42f, .15f, 0 }, { .50f, .28f, .15f, .10f }, .30f, .10f, 0, 0, 0, 0 },
    { "SPRINKLER",        "................", "ooxoooxoooxooox4", 3, 4, 0, .08f, { .50f, .40f, .30f, .30f }, { .68f, .16f, .40f, .30f }, .20f, .60f, 0, 0, 0, 0 },
    { "CASH REGISTER",    ".......X.......X", "x...x..xx...x..x", 7, 6, 0, 0, { .70f, .36f, 0, .30f }, { .72f, .20f, 0, .80f }, .40f, .20f, 0, 0, 0, 3 },
    // BROKEN
    { "TRAP DOOR",        "..........x.....", "x.x2x.x.x3x.x.4x", 2, 4, 0, .05f, { .55f, .40f, .10f, .40f }, { .62f, .28f, .15f, .75f }, .50f, .10f, 0, 0, 0, 2 },
    { "BROKEN FENCE",     "...x......X..x..", "x.x.xx.xx.x.x.xx", 0, 5, .35f, .20f, { .45f, .42f, .10f, .65f }, { .50f, .34f, .25f, .60f }, .30f, .10f, 0, 0, 0, 3 },
    { "RUSTY GATE",       "..........X.....", "x.x.x.x.x...x.x.", 0, 5, 0, .12f, { .40f, .78f, 0, .85f }, { .45f, .34f, .10f, .70f }, .10f, 0, 0, 0, 0, 3 },
    { "JUNGLE COW",       "..x....x..x...x.", "x.xxoxx.x.xxoxxx", 1, 1, .20f, .18f, { .58f, .34f, .20f, .45f }, { .60f, .24f, .20f, .55f }, .25f, .10f, 0, 0, 0, 4 },
    { "HALF TIME HOOF",   "......x.........", "x.x.x.x2x.x.x3x.", 3, 4, .10f, .08f, { .42f, .58f, .30f, .60f }, { .56f, .24f, .25f, .70f }, .30f, .10f, 0, 0, 0, 0 },
    { "DRILL BIT",        ".........x......", "x..x..x.x..x..4x", 2, 4, 0, .06f, { .60f, .36f, .10f, .40f }, { .66f, .20f, .20f, .80f }, .50f, .20f, 0, 0, 0, 1 },
    { "STUMBLE STEP",     "...X.....x..X...", "x.x..x.xx.x..x.2", 5, 5, .45f, .22f, { .44f, .44f, .25f, .50f }, { .50f, .30f, .30f, .50f }, .30f, .20f, .15f, 0, 0, 4 },
    { "THREE LEGS",       "......X.....x...", "X..x..X..x..X.x.", 1, 0, 0, .10f, { .48f, .40f, .20f, .40f }, { .54f, .30f, .10f, .60f }, .35f, .15f, 0, 0, 0, 1 },
    { "FOOTWORK FOAL",    "..x..x..x..x..x.", "xx.xx.xx.xx.xx22", 7, 4, 0, .05f, { .60f, .24f, .10f, .50f }, { .66f, .16f, .20f, .70f }, .30f, .20f, 0, 0, 0, 0 },
    { "CROOKED MILE",     "....x..X......x.", "xo.xo.xoxo.xo.x2", 3, 3, .50f, .30f, { .38f, .46f, .30f, .75f }, { .46f, .28f, .35f, .60f }, .10f, 0, .20f, 0, 0, 4 },
    { "LIQUID GRASS",     "..x.......x.....", "xoxoxoxoxoxoxo2o", 4, 1, .15f, .14f, { .54f, .46f, .30f, .15f }, { .58f, .24f, .20f, .20f }, .60f, .30f, 0, 0, .20f, 2 },
    { "RATTLE SNACK",     "...............X", "3.x.2.x.3.x.2.x.", 0, 6, 0, .06f, { .52f, .52f, .05f, .60f }, { .62f, .18f, 0, .70f }, .40f, .30f, 0, 0, 0, 0 },
    // ODD
    { "MINIMAL MEADOW",   "......x.........", "..x....x..x....2", 4, 4, .40f, .20f, { .60f, .30f, .20f, .30f }, { .70f, .20f, .40f, .80f }, .60f, .40f, 0, 0, 0, 4 },
    { "LAST ROUND",       "..x...x...x...X.", "x.xxx.xxx.xxx.xx", 1, 1, .40f, .25f, { .48f, .50f, .08f, .60f }, { .50f, .38f, .12f, .50f }, .50f, .20f, .60f, 0, 0, 4 },
    { "SLOW COOKED HAY",  "......X.......x.", "x...x...x...x.x.", 5, 5, .50f, .15f, { .35f, .62f, .25f, .45f }, { .40f, .44f, .40f, .40f }, .70f, .30f, 0, .60f, 0, 2 },
    { "COWS IN ORBIT",    "......X......x..", "x..x..x...x..x..", 6, 6, .10f, .10f, { .66f, .40f, .30f, .30f }, { .72f, .26f, .30f, .60f }, .90f, .60f, 0, 0, .60f, 1 },
    { "RIDE HOME",        "..X...X...X...X.", "xoxoxoxoxoxoxoxo", 8, 2, .25f, .15f, { .50f, .35f, .10f, .15f }, { .60f, .30f, .20f, .45f }, .45f, .10f, 0, 0, 0, 0 },
    { "FULL PASTURE",     "..x....x..X...x.", "x.x2x.x.x.x3x.xx", 6, 1, .30f, .30f, { .58f, .55f, .20f, .70f }, { .62f, .34f, .12f, .70f }, .80f, .40f, .60f, .60f, .60f, 4 },
    { "WOBBLY STOOL",     "..x...x...x...x.", "xoxxoxxoxoxxoxxo", 0, 7, .30f, .20f, { .40f, .60f, .10f, .40f }, { .50f, .26f, .10f, .50f }, .40f, .20f, .90f, 0, 0, 1 },
    { "MOON LANDING",     "X...............", "......x.......x.", 4, 4, 0, .05f, { .40f, .80f, .30f, .20f }, { .64f, .26f, .40f, .20f }, .90f, .70f, 0, 0, .85f, 2 },
    { "TAPE WORM",        "..x...x...x...x.", "x.x.x.x.x.x.x.x.", 5, 5, .20f, .20f, { .30f, .64f, .30f, .70f }, { .34f, .40f, .30f, .50f }, .30f, .20f, .20f, .80f, 0, 3 },
    { "WIND CHIMES",      "..x.....x....x..", "x...x.x...x...x.", 8, 6, .10f, .25f, { .80f, .30f, 0, .05f }, { .85f, .40f, 0, .10f }, .80f, .60f, 0, 0, .45f, 1 },
    { "CRICKET NIGHT",    "................", "3..3..2...3..2..", 4, 4, 0, .30f, { .60f, .40f, .30f, .20f }, { .90f, .16f, .10f, .05f }, .50f, .80f, 0, 0, .30f, 4 },
    { "BEE SWARM",        "................", "2323232323232324", 7, 7, 0, .20f, { .60f, .30f, .10f, .40f }, { .80f, .14f, .05f, .30f }, .50f, .90f, .30f, 0, 0, 0 },
    // LAYERS
    { "TWO COWS WIDE",    "..X...X...X...X.", "xo.oxo.oxo.oxo.x", 0, 4, .20f, .10f, { .48f, .50f, .15f, .50f }, { .54f, .30f, .30f, .50f }, 0, .10f, 0, 0, 0, 0, { { 1, .46f, .46f, .20f, .05f, .55f }, { 1, .55f, .46f, .20f, .95f, .55f } } },
    { "BELL TOWER",       "..X...X...X...X.", "x.xxx.xxx.xxx.xx", 3, 1, .25f, .08f, { .42f, .42f, .25f, .60f }, { .52f, .28f, .20f, .40f }, .15f, .10f, 0, 0, 0, 2, { { 8, .55f, .42f, .05f, .35f, .48f }, {} } },
    { "RUST AND SILK",    "......X.......X.", "xoxxoxxoxoxxoxxo", 0, 5, .30f, .12f, { .38f, .55f, .10f, .90f }, { .48f, .32f, .30f, .50f }, .10f, .10f, 0, 0, 0, 0, { { 4, .60f, .62f, .30f, .30f, .60f }, { 7, .62f, .20f, .10f, .72f, .45f } } },
    { "TIN ROOF RAIN",    "..x..x..x...x.x.", "ooxoooxoooxooox2", 5, 7, .10f, .18f, { .44f, .40f, .30f, .40f }, { .60f, .20f, .10f, .30f }, .20f, .40f, 0, 0, .20f, 4, { { 7, .70f, .24f, .05f, .15f, .50f }, { 6, .66f, .28f, .05f, .85f, .45f } } },
    { "MAINROOM MOO",     "..X...X...X...X.", "xxxxxxxxxxxxxxxx", 1, 1, 0, .05f, { .50f, .50f, .25f, .45f }, { .58f, .22f, .20f, .50f }, .20f, .10f, 0, 0, 0, 0, { { 0, .40f, .54f, .10f, .50f, .55f }, { 4, .66f, .60f, .60f, .50f, .50f } } },
    { "CATHEDRAL CALF",   "X.......X.......", "....x.......x...", 4, 4, 0, .06f, { .40f, .78f, .35f, .20f }, { .60f, .30f, .40f, .20f }, .40f, .50f, 0, 0, .40f, 2, { { 8, .36f, .60f, .05f, .20f, .45f }, { 6, .30f, .62f, .10f, .80f, .42f } } },
    { "DIRTY HALO",       "..X...X...X..xX.", "xoxoxoxXxoxoxo2X", 3, 3, .40f, .20f, { .38f, .48f, .30f, .95f }, { .44f, .30f, .30f, .65f }, 0, 0, 0, 0, 0, 4, { { 4, .70f, .50f, .10f, .10f, .52f }, { 4, .74f, .50f, .10f, .90f, .52f } } },
    { "COPPER SHUFFLE",   "..x...x...x...x.", "XxxxXxxxXxxxXxxx", 2, 2, .80f, .14f, { .52f, .42f, .10f, .30f }, { .56f, .28f, .10f, .40f }, .20f, .15f, 0, 0, 0, 1, { { 6, .58f, .36f, .05f, .28f, .50f }, {} } },
    { "FOG MACHINE",      "..X.......X.....", "..o...x...o...x.", 5, 5, .20f, .14f, { .34f, .66f, .35f, .45f }, { .42f, .34f, .35f, .30f }, .50f, .20f, 0, .20f, 0, 3, { { 4, .34f, .72f, .90f, .20f, .55f }, { 1, .30f, .66f, .95f, .80f, .45f } } },
    { "TOY PARADE",       "..x.x...x.x...x.", "x.xxx.x.x.xxx.x2", 7, 7, .15f, .08f, { .60f, .32f, .05f, .30f }, { .66f, .20f, .05f, .40f }, .30f, .20f, 0, 0, 0, 1, { { 2, .72f, .30f, 0, .05f, .50f }, { 6, .76f, .26f, 0, .95f, .48f } } },
    { "BROKEN CHANDELIER", "...X..x...X..x..", "x.x.xx.xx.x.x.xx", 6, 5, .30f, .22f, { .56f, .46f, .05f, .50f }, { .50f, .30f, .25f, .60f }, .30f, .10f, .20f, 0, .25f, 3, { { 8, .74f, .34f, 0, .15f, .46f }, { 7, .80f, .40f, 0, .85f, .42f } } },
    { "THICK CREAM",      "..X...X...X...X.", "x.x.x.x.x.x.x.x.", 0, 0, .10f, .08f, { .44f, .58f, .15f, .70f }, { .48f, .38f, .10f, .40f }, .20f, .10f, 0, 0, 0, 0, { { 5, .36f, .60f, .30f, .40f, .60f }, { 3, .52f, .50f, .25f, .60f, .55f } } } };
constexpr int kNumPresets = (int) (sizeof (kPresets) / sizeof (kPresets[0]));
} // namespace hay
