function clip(x, a, b) { return x < a ? a : (x > b ? b : x); }
function row(st, a, n) { var r = [], i; for (i = 0; i < n; i++) r.push([st, a + i]); return r; }
function many(st, l) { var r = [], i; for (i = 0; i < l.length; i++) r.push([st, l[i]]); return r; }
// left four columns of a wide mixer are page 1, right four are page 2. Three knob rows and the faders are the four rows
function wide(st, a, b, c, d) { var r = [], p, q, k, z = [a, b, c, d]; for (p = 0; p < 2; p++) for (q = 0; q < 4; q++) for (k = 0; k < 4; k++) r.push([st, z[q][p * 4 + k]]); return r; }
// t: knobs   b: buttons   g: buttons for page 1 and 2   rel: how many of the knobs are endless   fb: the knobs can be set from here
var CTL = [
	{ name: "MF TWISTER", t: row(176, 0, 32), b: row(177, 0, 32), g: row(179, 0, 4), fb: 1, color: 177, bank: 179, learn: 1 },
	{ name: "XONE:K1 K2 K3", t: row(190, 0, 16), also: [1], b: many(158, [52, 53, 54, 55, 48, 49, 50, 51, 44, 45, 46, 47, 40, 41, 42, 43]), g: row(158, 36, 2), rel: 4 },
	{ name: "LAUNCH CTRL XL", t: wide(184, [13,14,15,16,17,18,19,20], [29,30,31,32,33,34,35,36], [49,50,51,52,53,54,55,56], [77,78,79,80,81,82,83,84]), b: many(152, [41,42,43,44,57,58,59,60,73,74,75,76,89,90,91,92]), g: [], also: [-8] },
	{ name: "LAUNCH CTRL XL3", t: wide(191, [13,14,15,16,17,18,19,20], [21,22,23,24,25,26,27,28], [29,30,31,32,33,34,35,36], [5,6,7,8,9,10,11,12]), b: row(191, 37, 16), g: [] },
	{ name: "AKAI MIDIMIX", t: wide(176, [16,20,24,28,46,50,54,58], [17,21,25,29,47,51,55,59], [18,22,26,30,48,52,56,60], [19,23,27,31,49,53,57,61]), b: many(144, [1,4,7,10,13,16,19,22,3,6,9,12,15,18,21,24]), g: [] },
	{ name: "X-TOUCH MINI", t: row(186, 1, 8).concat(row(186, 11, 8)), b: row(154, 0, 8).concat(row(154, 24, 8)), g: row(154, 8, 2), fb: 1 },
	{ name: "BEATSTEP", t: many(176, [10,74,71,76,77,93,73,75,114,18,19,16,17,91,79,72]), b: row(144, 44, 8).concat(row(144, 36, 8)), g: [] },
	{ name: "NANOKONTROL2", t: row(176, 16, 8).concat(row(176, 0, 8)), b: row(176, 32, 8).concat(row(176, 48, 8)), g: row(176, 58, 2) }
];
// buttons that only work while they are held
var MOMENT = { "Boing": 1, "Fill Go": 1, "Fill": 1, "Spill": 1, "Say Moo": 1, "Swat": 1, "Tape Stop": 1, "Last Note": 1, "Moo": 1, "Pluck": 1 };
var COL = [[0.33, 0.52, 1], [0.21, 0.85, 1], [1, 0.82, 0.24], [0.43, 1, 0.56], [0.75, 0.55, 1], [1, 0.29, 0.2]];
