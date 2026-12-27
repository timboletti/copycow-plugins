var SHAPES = @SHAPES@, NOTES = @NOTES@, OWN = 12, NR = 13, ND = 14;
var CX0 = @CX0@, CW = @CW@, DY = 11, DH = 86;
var PINK = [1, 0.42, 0.651], CYAN = [0.49, 1, 0.902], VIOLET = [0.56, 0.47, 1], YELLOW = [1, 0.894, 0.361], WHITE = [1, 1, 1], MILK = [1, 0.88, 0.9];
function defaults() {
	var o = { shake: 100, look: 0, size: 0, moo: 25 }, i, k;
	for (i = 1; i <= 8; i++) {
		o["shape" + i] = @FSHAPE@[i - 1]; o["sync" + i] = 1; o["rate" + i] = @FRATE@[i - 1]; o["depth" + i] = 0; o["target" + i] = 0; o["on" + i] = 1;
		for (k = 1; k <= ND; k++) o["x" + i + "_" + k] = 0;
	}
	for (k = 1; k <= OWN; k++) o["base" + k] = 50;
	return o;
}
function clip(x, a, b) { return x < a ? a : (x > b ? b : x); }
// amount of modulator i on target k in percent, without ON
function amount(P, i, k) { return clip((P["target" + i] == k ? P["depth" + i] : 0) + P["x" + i + "_" + k], -100, 100); }
function strongest(P, i) { var t = 0, k; for (k = 1; k <= ND; k++) t = Math.max(t, Math.abs(amount(P, i, k))); return t; }
function extras(P, i) { var n = 0, k; for (k = 1; k <= ND; k++) if (k != P["target" + i] && P["x" + i + "_" + k] !== 0) n++; return n; }
