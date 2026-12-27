// CC MILK-BAR - text, tables, menus, pointers and buttons: everything that only changes now and then. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@COMMON
//@@FONT
var P = defaults(), names = [], used = [], small = 0, RX = @RX0@;
var mode = "normal", who = 0, learning = 0, adding = 0, blink = 0, flash = "", moo = "", note = "", bpm = 120, dirty = 0;
for (var q0 = 0; q0 <= OWN; q0++) { names.push(""); used.push(0); }
var blinker = new Task(function () { blink = 1 - blink; mgraphics.redraw(); }, this);
var calm = new Task(function () { flash = ""; note = ""; mgraphics.redraw(); }, this);
var later = new Task(function () { dirty = 0; mgraphics.redraw(); }, this);
function redrawSoon() { if (!dirty) { dirty = 1; later.schedule(15); } }
function anything(v) { if (messagename in P && P[messagename] !== v) { P[messagename] = v; redrawSoon(); } }
function setsmall(n) { small = n; RX = n ? @RX1@ : @RX0@; redrawSoon(); }
function target() { var a = arrayfromargs(arguments), k = a.shift(); used[k] = a.shift(); names[k] = a.join(" "); redrawSoon(); }
function view(m, w) { mode = m; who = w; redrawSoon(); }
function learn(k, add) { learning = k; adding = add; blinker.cancel(); blink = 1; if (k) { blinker.interval = 260; blinker.repeat(); } mgraphics.redraw(); }
function mooname() { moo = arrayfromargs(arguments).join(" "); redrawSoon(); }
function press(n) { flash = n; calm.cancel(); calm.schedule(220); mgraphics.redraw(); }
function say() { note = arrayfromargs(arguments).join(" "); calm.cancel(); calm.schedule(1800); mgraphics.redraw(); }
function tempo(v) { v = Math.round(v); if (v !== bpm) { bpm = v; redrawSoon(); } }
function notifydeleted() { blinker.cancel(); calm.cancel(); later.cancel(); }

function wide(s, size) { return s.length * size * 0.4; }
function cut(s, n) { return s.length > n ? s.substr(0, n - 1) + "\u2026" : s; }
function txt(s, x, y, size, c, a) {
	var g = mgraphics, k = size / 1000;
	g.set_source_rgba(c[0], c[1], c[2], a === undefined ? 1 : a);
	for (var i = 0; i < s.length; i++, x += 400 * k) {
		var gl = FONT[s.charAt(i)];
		if (gl === undefined) gl = FONT["?"];
		for (var n = 0; n < gl.length; n++) {
			var q = gl[n];
			g.move_to(x + q[0] * k, y - q[1] * k);
			for (var m = 2; m < q.length; m += 2) g.line_to(x + q[m] * k, y - q[m + 1] * k);
			g.close_path();
		}
		if (gl.length) g.fill();
	}
	return x;
}
function right(s, x, y, size, c, a) { txt(s, x - wide(s, size), y, size, c, a); }
function mid(s, x, y, size, c, a) { txt(s, x - wide(s, size) / 2, y, size, c, a); }
function rect(x, y, w, h, c, a) { var g = mgraphics; g.set_source_rgba(c[0], c[1], c[2], a); g.rectangle(x, y, w, h); g.fill(); }
function frame(x, y, w, h, c, a) { rect(x, y, w, 0.8, c, a); rect(x, y + h - 0.8, w, 0.8, c, a); rect(x, y, 0.8, h, c, a); rect(x + w - 0.8, y, 0.8, h, c, a); }
function pointer(x, y, r, v) {
	var g = mgraphics, a = (-135 + 270 * v) * Math.PI / 180, s = Math.sin(a), c = -Math.cos(a);
	g.set_line_cap("round"); g.set_source_rgba(0.965, 0.925, 0.816, 1); g.set_line_width(Math.max(1.6, r * 0.12));
	g.move_to(x + s * r * 0.29, y + c * r * 0.29); g.line_to(x + s * r * 0.64, y + c * r * 0.64); g.stroke();
}
function lit(x, y, r) {
	var g = mgraphics, i;
	for (i = 0; i < 6; i++) { g.set_source_rgba(1, 0.16, 0.08, 0.07); g.arc(x, y, r * (1.75 - 0.15 * i), 0, 6.2832); g.fill(); }
	for (i = 0; i < 5; i++) { g.set_source_rgba(1, 0.36 + 0.1 * i, 0.16 + 0.09 * i, 0.4); g.arc(x, y, r * (0.7 - 0.12 * i), 0, 6.2832); g.fill(); }
}
function scan(x, y, w, h) { var g = mgraphics; g.set_source_rgba(0, 0, 0, 0.3); for (var i = 0; i < h; i += 2) g.rectangle(x, y + i, w, 0.7); g.fill(); }
function pct(v) { v = Math.round(v); return (v > 0 ? "+" : "") + v + "%"; }
function rateText(i) {
	var s = P["shape" + i], r = P["rate" + i], f, ms;
	if (s == 9) return "PER HIT";
	if (P["sync" + i]) return NOTES[clip(Math.round(r * 15), 0, 15)];
	f = 0.02 * Math.pow(2000, r);
	if (s == 7 || s == 8) { ms = 1000 / f; return ms < 1000 ? ms.toFixed(0) + " ms" : (ms / 1000).toFixed(1) + " s"; }
	return f < 1 ? f.toFixed(2) + " Hz" : f.toFixed(1) + " Hz";
}
function targetName(k) { return k == 0 ? "NO TARGET" : (k == NR ? "NEXT RATE" : (k == ND ? "NEXT DEPTH" : names[k])); }
function button(s, x, y, w, on) { if (on) rect(x, y, w, 13, [0.357, 0.184, 0.612], 1); else frame(x, y, w, 13, [0.478, 0.361, 1], 1); mid(s, x + w / 2, y + 10, 11.5, on ? WHITE : CYAN); }

function drawNormal() {
	var i, x, a, on, n;
	for (i = 1; i <= 8; i++) {
		x = CX0 + CW * (i - 1); on = P["on" + i] > 0; a = on ? 1 : 0.42;
		if (i > 1) rect(x - 0.5, DY, 1, DH, [0.478, 0.361, 1], 0.5);
		txt("" + i, x + 4, 21, 12, YELLOW, a); txt(SHAPES[P["shape" + i]], x + 12, 21, 12, CYAN, a);
		right(pct(strongestSigned(i)), x + CW - 3, 21, 11, PINK, a);
		n = P["shape" + i] == 9 ? x + 4 : txt(P["sync" + i] ? "SYNC " : "FREE ", x + 4, 66, 12, PINK, a);
		txt(rateText(i), n, 66, 12, CYAN, a);
		if (learning == i) { if (blink) txt("CLICK A KNOB", x + 4, 77, 12, WHITE); }
		else txt(cut(targetName(P["target" + i]), 15), x + 4, 77, 12, P["target" + i] ? YELLOW : VIOLET, a);
		if (on) button("ON", x + 4, 81, 20, 1); else { frame(x + 4, 81, 20, 13, [0.478, 0.361, 1], 0.8); mid("OFF", x + 14, 91, 11.5, WHITE); }
		if (learning == i && !adding && blink) { rect(x + 27, 81, 24, 13, [1, 0.239, 0.545], 1); mid("MAP", x + 39, 91, 11.5, WHITE); } else button("MAP", x + 27, 81, 24, 0);
		if (learning == i && adding && blink) { rect(x + 54, 81, 12, 13, [1, 0.239, 0.545], 1); mid("+", x + 60, 91, 11.5, WHITE); } else button("+", x + 54, 81, 12, 0);
		n = extras(P, i); if (n) txt("" + n, x + 69, 91, 12, PINK);
	}
}
function strongestSigned(i) { var k, v = 0, a; if (P["target" + i] && P["depth" + i] !== 0) return amount(P, i, P["target" + i]); for (k = 1; k <= ND; k++) { a = amount(P, i, k); if (Math.abs(a) > Math.abs(v)) v = a; } return v; }
function head(s) { rect(CX0, DY, CW * 8, 12, [0.2, 0.125, 0.373], 1); txt(s, CX0 + 5, 20.5, 12, YELLOW); right("CLOSE", CX0 + CW * 8 - 5, 20.5, 12, PINK); }
function cells(list, cols, h, cur) {
	for (var i = 0; i < list.length; i++) {
		var w = CW * 8 / cols, x = CX0 + w * (i % cols), y = DY + 12 + h * Math.floor(i / cols);
		if (i == cur) rect(x + 2, y + 2, w - 4, h - 3, [1, 0.239, 0.545], 0.8);
		else if (list[i]) frame(x + 2, y + 2, w - 4, h - 3, [0.231, 0.184, 0.471], 1);
		if (list[i]) mid(cut(list[i], 22), x + w / 2, y + h / 2 + 4.5, 13, i == cur ? WHITE : CYAN);
	}
}
function drawGrid() {
	var i, k, x, y, v, w = 42, x0 = CX0 + 52, main;
	rect(CX0, DY, CW * 8, 11, [0.2, 0.125, 0.373], 1); txt("< BACK", CX0 + 4, 20, 11.5, PINK);
	for (k = 1; k <= ND; k++) {
		x = x0 + w * (k - 1); y = k > OWN || used[k];
		mid(y ? cut(k == NR ? "NEXT RT" : (k == ND ? "NEXT DP" : names[k]), 9) : "-", x + w / 2, 19.5, 10.5, y ? YELLOW : VIOLET, y ? 1 : 0.5);
		rect(x, DY, 0.6, DH, [0.231, 0.184, 0.471], 1);
	}
	for (i = 1; i <= 8; i++) {
		y = 22.5 + 8.2 * (i - 1); rect(CX0, y + 7.8, CW * 8, 0.4, [0.231, 0.184, 0.471], 0.9);
		txt(i + " " + SHAPES[P["shape" + i]], CX0 + 4, y + 6.8, 9.8, P["on" + i] > 0 ? CYAN : VIOLET);
		for (k = 1; k <= ND; k++) {
			v = amount(P, i, k); main = P["target" + i] == k; if (v === 0 && !main) continue;
			x = x0 + w * (k - 1) + w / 2;
			rect(v < 0 ? x + v / 100 * (w / 2 - 1) : x, y + 0.6, Math.abs(v) / 100 * (w / 2 - 1), 6.8, v < 0 ? [0.227, 0.424, 1] : [1, 0.239, 0.545], P["on" + i] > 0 ? 0.6 : 0.22);
			mid("" + Math.round(v), x, y + 6.8, 9.8, main ? YELLOW : WHITE, P["on" + i] > 0 ? 1 : 0.5);
		}
	}
	txt("BASE", CX0 + 4, 95.8, 10.5, PINK);
	for (k = 1; k <= OWN; k++) if (used[k]) mid(Math.round(P["base" + k]) + "%", x0 + w * (k - 0.5), 95.8, 10.5, CYAN);
}
function paint() {
	var i, x, mx = RX + 8, list, b;
	rect(mx, 130, 110, 26, [0.031, 0.024, 0.102], 1);
	if (!small) {
		rect(CX0, DY, CW * 8, DH, [0.031, 0.024, 0.102], 1);
		if (mode == "shape") { head("MOD " + who + "  SHAPE"); cells(SHAPES, 5, 36, P["shape" + who]); }
		else if (mode == "target") {
			head("MOD " + who + "  TARGET"); list = ["RELEASE"];
			for (i = 1; i <= OWN; i++) list.push(used[i] ? names[i] : "");
			list.push("NEXT RATE"); list.push("NEXT DEPTH"); cells(list, 5, 24, P["target" + who] || -1);
		}
		else if (mode == "grid") drawGrid();
		else drawNormal();
		scan(CX0, DY, CW * 8, DH);
		for (i = 1; i <= 8; i++) { x = CX0 + CW * (i - 1); pointer(x + 21.5, 133, 10, P["rate" + i]); pointer(x + 54, 127.5, 15, (P["depth" + i] + 100) / 200); }
	}
	txt(note || moo, mx + 3, 140.5, 11, note ? PINK : YELLOW);
	b = txt("SHAKE ", mx + 3, 152, 11, PINK); txt(Math.round(P.shake) + "%", b, 152, 11, CYAN);
	if (!small) { x = mx + 82; if (mode == "grid") rect(x, 143.5, 26, 11, [1, 0.239, 0.545], 1); else rect(x, 143.5, 26, 11, [0.357, 0.184, 0.612], 1); mid("GRID", x + 13, 152, 11, WHITE); }
	scan(mx, 130, 110, 26);
	pointer(51, 88, 27, P.shake / 200);
	if (flash == "hit") lit(129, 88, 19);
	if (flash == "random") lit(RX + 37, 74, 15);
	if (flash == "clear") lit(RX + 89, 74, 15);
}
