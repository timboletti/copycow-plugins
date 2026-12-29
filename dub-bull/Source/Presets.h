// Projekte finden ihr Preset ueber den Namen: neue Zeilen dazu ist erlaubt, vorhandene nicht umbenennen. Namen hoechstens 21 Zeichen
// HORNS -100 dunkel bis 100 duenn, TIME als Notenwert, dann DIRT MOO CHEW TAIL DRUNK STONED SPACED OUT in Prozent, SEQ, BARS, Schritte
#pragma once
struct Recipe { const char* name; int horns, time, v[7]; int seq, bars; const char* steps[3]; };
struct Bank { const char* name; std::vector<Recipe> r; };
enum { n64, n32, n16T, n16, n8T, n16D, n8, n4T, n8D, n4, n4D, n2, nBar };
inline const char* const kSnares = "....x.......x...";
inline const Bank kBanks[] = {
 { "THROWS", {
  { "MATADOR",               0, n8D,  { 20, 0,  0,  40 },              1, 2, { ".x.........x....", ".............xx.", "..............xx" } },
  { "SNARE TOSS",            0, n8D,  { 35, 0,  0,  50, 0,  0,  20 },  1, 1, { kSnares, "", "..............x." } },
  { "LAST HIT",              0, n4,   { 15, 0,  0,  30 },              1, 2, { "..............x.", "", "" } },
  { "ONE WORD",              0, n4D,  { 10, 0,  0,  70, 0,  0,  35 },  1, 4, { ".......x........", "", "" } },
  { "UPSET STOMACH",         0, n8T,  { 45, 60, 0,  30 },              1, 1, { "......x.......x.", "", "" } },
  { "TOSSED SALAD",          0, n16D, { 30, 0,  0,  80 },              1, 1, { "...x..x....x..x.", "", "" } },
  { "BY HAND",               0, n8D,  { 25, 0,  0,  35 },              0, 1, { kSnares, "", "" } } } },
 { "DARK", {
  { "DUB SHED",            -52, n8D,  { 20, 0,  0,  35 },              0, 1, { kSnares, "", "" } },
  { "DARK HOOVES",         -76, n4,   { 45, 0,  0,  0,  0,  35 },      0, 1, { kSnares, "", "" } },
  { "CELLAR BULL",         -88, n8D,  { 30, 0,  0,  20 },              0, 2, { "", "............xxxx", "" } },
  { "HEAVY RAIN",          -60, n16D, { 25, 0,  0,  55, 0,  0,  60 },  0, 1, { kSnares, "", "" } },
  { "STEP BACK",           -44, n4T,  { 15, 0,  0,  45 },              0, 1, { kSnares, "", "" } },
  { "RUBBER BULL",         -46, n4D,  { 35, 0,  0,  50 },              0, 1, { kSnares, "", "" } },
  { "UNDER THE BARN",      -97, n8,   { 20, 0,  0,  0 },               0, 1, { "", "", "" } },
  { "SOFT MUD",            -30, n4,   { 5,  0,  0,  20, 0,  20, 15 },  0, 1, { kSnares, "", "" } } } },
 { "THIN", {
  { "THIN AIR",             60, n8,   { 10, 0,  0,  60, 0,  0,  45 },  0, 1, { kSnares, "", "" } },
  { "RUSTY GATE",           66, n16D, { 85, 0,  40, 50 },              0, 1, { kSnares, "", "" } },
  { "HAY FEVER",            82, n8D,  { 15, 0,  0,  70 },              0, 1, { kSnares, "", "" } },
  { "DRY GRASS",            40, n16,  { 25, 0,  0,  40 },              0, 1, { kSnares, "", "" } },
  { "RADIO PASTURE",        72, n8D,  { 65, 0,  0,  25, 25 },          0, 1, { kSnares, "", "" } },
  { "SILVER BELLS",         55, n4T,  { 0,  0,  0,  80, 0,  0,  70 },  0, 1, { kSnares, "", "" } },
  { "HISSING FENCE",        95, n8D,  { 40, 0,  0,  50 },              0, 1, { "", "", "" } } } },
 { "FARM", {
  { "MOO RETURN",          -56, n4,   { 15, 90, 0,  20 },              0, 1, { kSnares, "", "" } },
  { "HERD CHOIR",          -70, n2,   { 10, 100, 0, 40, 30, 0,  80 },  0, 1, { kSnares, "", "" } },
  { "CUD CHEWER",          -60, n4,   { 30, 0,  90, 40 },              0, 1, { kSnares, "", "" } },
  { "FLY SWATTER",          50, n8D,  { 10, 0,  0,  100 },             0, 1, { kSnares, "", "" } },
  { "TALKING COW",         -38, n8D,  { 25, 75, 55, 30 },              0, 1, { kSnares, "", "" } },
  { "LUNCH BREAK",          44, n4T,  { 20, 0,  100, 60 },             0, 1, { kSnares, "", "" } },
  { "CALF CALL",            36, n16D, { 10, 85, 0,  50 },              0, 1, { kSnares, "", "" } } } },
 { "MOOD", {
  { "LAST ROUND",          -50, n8D,  { 25, 0,  0,  30, 70 },          0, 1, { kSnares, "", "" } },
  { "HAZY MEADOW",         -64, n4D,  { 20, 0,  0,  0,  0,  85, 40 },  0, 1, { kSnares, "", "" } },
  { "MILKY ORBIT",          44, n8D,  { 0,  0,  0,  80, 0,  0,  100 }, 0, 1, { kSnares, "", "" } },
  { "SEASICK",              30, n4,   { 10, 0,  0,  60, 100 },         0, 1, { kSnares, "", "" } },
  { "MELTING CLOCK",       -40, n2,   { 15, 0,  0,  35, 25, 100 },     0, 1, { kSnares, "", "" } },
  { "CLOUD FACTORY",       -34, n16,  { 0,  0,  0,  30, 0,  20, 100 }, 0, 1, { kSnares, "", "" } },
  { "FOUR AM",             -58, n4T,  { 35, 0,  0,  45, 55, 55, 55 },  0, 1, { kSnares, "", "" } } } },
 { "RODEO", {
  { "GALLOP",               56, n16,  { 35, 0,  60, 70 },              1, 2, { "x.......x.......", "", "......xx....xxxx" } },
  { "RED RAG",             -90, n8D,  { 70, 25, 0,  30, 15 },          1, 4, { "..x...x...x...x.", ".......x.......x", "" } },
  { "TIN COWSHED",         -40, n64,  { 50, 35, 0,  40, 20 },          0, 1, { kSnares, "", "" } },
  { "HOOF ROLL",             0, n8,   { 20, 0,  0,  50 },              1, 1, { "............x...", "", "............xxxx" } },
  { "VANISHING ACT",       -36, n8D,  { 20, 0,  0,  60, 0,  0,  30 },  1, 2, { "", "............xxxx", "" } },
  { "BROKEN FENCE",         34, n16T, { 60, 0,  30, 90, 40 },          1, 1, { "..x....x..x....x", "", ".......x........" } },
  { "ROBOT CALF",           30, n32,  { 30, 70, 0,  60 },              0, 1, { kSnares, "", "" } },
  { "STAMPING GROUND",     -48, n8,   { 40, 0,  0,  35 },              1, 1, { "", "", "..........xxxx.." } } } } };
