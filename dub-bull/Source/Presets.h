// Projekte finden ihr Preset ueber den Namen: neue Zeilen dazu ist erlaubt, vorhandene nicht umbenennen. Namen hoechstens 21 Zeichen
// HORNS -100 dunkel bis 100 duenn, TIME als Notenwert, dann REPEAT DIRT MOO DRUNK SPACED OUT in Prozent
// how: kSeq Sequencer laeuft. LENGTH in Schritten, Hits (1 bis 9 duenn, a bis i dunkel), DECAY. HORNS 0 ist zu, dann klingen nur die Hits
#pragma once
enum { kSeq = 1 };
struct Recipe { const char* name; int horns, time, v[5]; int how = 0, length = 16; const char* lane = "....7.......7..."; int decay = 54; };
struct Bank { const char* name; std::vector<Recipe> r; };
enum { n64, n32, n16T, n16, n8T, n16D, n8, n4T, n8D, n4, n4D, n2, nBar };
inline const Bank kBanks[] = {
 { "HITS", {
  { "MATADOR",               0, n8D,  { 63, 20, 0,   0,  18 },  kSeq,  16, ".7.........f....", 54 },
  { "SNARE TOSS",            0, n8D,  { 63, 35, 0,   0,  23 },  kSeq,  16, "....6.......6...", 54 },
  { "HORN SECTION",          0, n8D,  { 63, 20, 0,   0,  16 },  kSeq,  16, "...hh.8....g..99", 54 },
  { "LAST HIT",              0, n4,   { 63, 15, 0,   0,  14 },  kSeq,  32, "............................5...", 66 },
  { "ONE WORD",              0, n4D,  { 66, 10, 0,   0,  35 },  kSeq,  64, "............................c...................................", 54 },
  { "UPSET STOMACH",         0, n8T,  { 63, 45, 60,  0,  14 },  kSeq,  16, "......f.......f.", 54 },
  { "TOSSED SALAD",          0, n16D, { 63, 30, 0,   0,  36 },  kSeq,  16, "...7..d....7..d.", 54 },
  { "BY HAND",               0, n8D,  { 63, 25, 0,   0,  16 },  kSeq,  16, "....4.......4...", 54 },
  { "ZIG ZAG",               0, n16D, { 63, 25, 0,   0,  14 },  kSeq,  16, "h.8.h.8.i.9.hh88", 42 },
  { "DOOR SLAM",             0, n8,   { 55, 55, 0,   0,  10 },  kSeq,  16, "....h.......h...", 48 },
  { "THREE LEGS",            0, n8D,  { 62, 25, 0,   0,  20 },  kSeq,  12, "4.....7.....", 60 },
  { "LUCKY SEVEN",           0, n16,  { 58, 30, 0,   0,  25 },  kSeq,  7, "4..8...", 48 } } },
 { "DARK", {
  { "DUB SHED",            -52, n8D,  { 56, 20, 0,   0,  16 } },
  { "DARK HOOVES",         -76, n4,   { 71, 45, 0,   32, 0 } },
  { "CELLAR BULL",         -88, n8D,  { 79, 30, 0,   0,  9 } },
  { "HEAVY RAIN",          -60, n16D, { 61, 25, 0,   0,  60 } },
  { "STEP BACK",           -44, n4T,  { 50, 15, 0,   0,  20 } },
  { "RUBBER BULL",         -46, n4D,  { 52, 35, 0,   0,  23 } },
  { "UNDER THE BARN",      -92, n8,   { 58, 20, 0,   0,  0 } },
  { "SOFT MUD",            -30, n4,   { 40, 5,  0,   18, 15 } } } },
 { "THIN", {
  { "THIN AIR",             60, n8,   { 61, 10, 0,   0,  45 } },
  { "RUSTY GATE",           66, n16D, { 65, 85, 0,   0,  23 },  kSeq,  16, "..e...e...e...e.", 36 },
  { "HAY FEVER",            82, n8D,  { 75, 15, 0,   0,  32 } },
  { "DRY GRASS",            40, n16,  { 47, 25, 0,   0,  18 } },
  { "RADIO PASTURE",        72, n8D,  { 69, 65, 0,   25, 11 } },
  { "SILVER BELLS",         55, n4T,  { 58, 0,  0,   0,  70 } },
  { "HISSING FENCE",        95, n8D,  { 80, 40, 0,   0,  23 } } } },
 { "FARM", {
  { "MOO RETURN",          -56, n4,   { 58, 15, 90,  0,  9 } },
  { "HERD CHOIR",          -70, n2,   { 68, 10, 100, 30, 80 } },
  { "CUD CHEWER",          -60, n4,   { 61, 30, 0,   0,  18 },  kSeq,  16, "6..6..6..6..6..6", 24 },
  { "FLY SWATTER",          50, n8D,  { 54, 10, 0,   0,  45 } },
  { "TALKING COW",         -38, n8D,  { 46, 25, 75,  0,  14 },  kSeq,  16, "..5...5..5....5.", 42 },
  { "LUNCH BREAK",          44, n4T,  { 50, 20, 0,   0,  27 },  kSeq,  16, "g..g..g..g..g..g", 24 },
  { "CALF CALL",            36, n16D, { 44, 10, 85,  0,  23 } } } },
 { "MOOD", {
  { "LAST ROUND",          -50, n8D,  { 54, 25, 0,   70, 14 } },
  { "HAZY MEADOW",         -64, n4D,  { 64, 20, 0,   77, 40 } },
  { "MILKY ORBIT",          44, n8D,  { 50, 0,  0,   0,  100 } },
  { "SEASICK",              30, n4,   { 40, 10, 0,   100, 27 } },
  { "MELTING CLOCK",       -40, n2,   { 47, 15, 0,   90, 16 } },
  { "CLOUD FACTORY",       -34, n16,  { 43, 0,  0,   18, 100 } },
  { "FOUR AM",             -58, n4T,  { 60, 35, 0,   55, 55 } } } },
 { "RODEO", {
  { "GALLOP",               56, n16,  { 58, 35, 0,   0,  32 },  kSeq,  16, "9.......9.......", 54 },
  { "RED RAG",             -90, n8D,  { 80, 70, 25,  15, 14 },  kSeq,  16, "..8...8...8...8.", 54 },
  { "SWINGING GATE",         0, n8D,  { 63, 30, 0,   0,  30 },  kSeq,  32, "bbddffhhhhffddbb2244668888664422", 72 },
  { "TIN COWSHED",         -40, n64,  { 47, 50, 35,  20, 18 } },
  { "HOOF ROLL",             0, n8,   { 63, 20, 0,   0,  23 },  kSeq,  16, "............6677", 54 },
  { "VANISHING ACT",       -36, n8D,  { 44, 20, 0,   0,  30 },  kSeq,  32, "........................iiiiiiii", 66 },
  { "BROKEN FENCE",         34, n16T, { 43, 60, 0,   40, 40 },  kSeq,  16, "..9....g..9....g", 54 },
  { "ROBOT CALF",           30, n32,  { 40, 30, 70,  0,  27 } },
  { "STAMPING GROUND",     -48, n8,   { 53, 40, 0,   0,  16 },  kSeq,  16, "f.f.......f.f...", 54 },
  { "LIMPING OX",          -46, n8,   { 56, 30, 0,   20, 20 },  kSeq,  15, "8......6...", 48 },
  { "FIVE STEPS HOME",      28, n8T,  { 55, 20, 0,   0,  35 },  kSeq,  20, "i....g....e....c", 66 } } } };
