// COPYCOW OCHS - everything that only changes now and then: grid, text, pointers, buttons. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@COMMON
//@@FONT
var P = defaults();
var names = ["","","","","","","",""], linked = [0,0,0,0,0,0,0,0];
var learning = 0, blink = 0, flash = 0, moo = "";
var touched = [null,null,null,null,null,null,null,null], ready = 0;
var blinker = new Task(function () { blink = 1 - blink; mgraphics.redraw(); }, this);
var calm = new Task(function () { for (var i = 0; i < 8; i++) touched[i] = null; flash = 0; mgraphics.redraw(); }, this);
function p(name, v) {
	if (!(name in P)) return;
	if (P[name] === v) return;
	P[name] = v;
	if (ready) {
		var m = /^(depth|base)([1-8])$/.exec(name);
		if (m) { touched[m[2] - 1] = m[1]; calm.cancel(); calm.schedule(1200); }
	}
	mgraphics.redraw();
}
function up() { ready = 1; mgraphics.redraw(); }
function target() { var a = arrayfromargs(arguments), k = a.shift() - 1; names[k] = a.join(" "); mgraphics.redraw(); }
function link(k, v) { linked[k - 1] = v; mgraphics.redraw(); }
function learn(k) { learning = k; blinker.cancel(); blink = 1; if (k) { blinker.interval = 260; blinker.repeat(); } mgraphics.redraw(); }
function mooname() { moo = arrayfromargs(arguments).join(" "); mgraphics.redraw(); }
function hit() { flash = 1; calm.cancel(); calm.schedule(260); mgraphics.redraw(); }
function notifydeleted() { blinker.cancel(); calm.cancel(); }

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
function pointer(x, y, r, v) {
	var g = mgraphics, a = (-135 + 270 * v) * Math.PI / 180, s = Math.sin(a), c = -Math.cos(a);
	g.set_line_cap("round"); g.set_source_rgba(0.965, 0.925, 0.816, 1); g.set_line_width(Math.max(1.8, r * 0.12));
	g.move_to(x + s * r * 0.29, y + c * r * 0.29); g.line_to(x + s * r * 0.64, y + c * r * 0.64); g.stroke();
}
function lit(x, y, r, a) {
	var g = mgraphics, i;
	for (i = 0; i < 6; i++) { g.set_source_rgba(1, 0.16, 0.08, 0.07 * a); g.arc(x, y, r * (1.75 - 0.15 * i), 0, 6.2832); g.fill(); }
	for (i = 0; i < 5; i++) { g.set_source_rgba(1, 0.36 + 0.1 * i, 0.16 + 0.09 * i, 0.4 * a); g.arc(x, y, r * (0.7 - 0.12 * i), 0, 6.2832); g.fill(); }
}
function scan(x, y, w, h) {
	var g = mgraphics; g.set_source_rgba(0, 0, 0, 0.3);
	for (var i = 0; i < h; i += 2) g.rectangle(x, y + i, w, 0.7);
	g.fill();
}
function hz(v) { return v >= 10 ? v.toFixed(1) + "Hz" : v.toFixed(2) + "Hz"; }
function pct(v) { v = Math.round(v); return (v > 0 ? "+" : "") + v + "%"; }
var small = 0, RX = 820;            // small: only the global part, right column moves next to the left one
function size(n) { small = n; RX = n ? 180 : 820; mgraphics.redraw(); }
function paint() {
	var g = mgraphics, i, x, s, mx = RX + 8, D = small ? 0 : 8;
	// display background and grid
	g.set_source_rgba(0.031, 0.024, 0.102, 1); g.rectangle(mx, 130, 110, 26); g.fill();
	if (!small) {
		g.rectangle(CX0, 12, CW * 8, 80); g.fill();
		g.set_source_rgba(0.231, 0.184, 0.471, 0.55);
		for (i = 1; i < 32; i++) if (i % 4) g.rectangle(CX0 + CW * i / 4, 24, 0.6, 56);
		for (i = 0; i < 5; i++) g.rectangle(CX0, 26 + i * 13, CW * 8, 0.6);
		g.fill();
		g.set_source_rgba(0.478, 0.361, 1, 0.5);
		for (i = 1; i < 8; i++) g.rectangle(CX0 + CW * i - 0.5, 12, 1, 80);
		g.fill();
	}
	for (i = 0; i < D; i++) {
		x = CX0 + CW * i;
		if (touched[i]) {
			s = touched[i] == "depth" ? "DEPTH " : "BASE ";
			var nx = txt(s, x + 4, 21, 12, PINK);
			txt(s == "BASE " ? Math.round(P["base" + (i + 1)]) + "%" : pct(P["depth" + (i + 1)]), nx, 21, 12, CYAN);
		} else {
			s = SRC[P["src" + (i + 1)] | 0];
			if (s.length < 13) txt("" + (i + 1), x + CW - 9, 21, 12, VIOLET);
			txt(s, x + 4, 21, 12, PINK);
		}
		if (learning == i + 1) { if (blink) txt("CLICK A KNOB", x + 4, 89, 12, YELLOW); }
		else if (linked[i]) {
			s = names[i]; if (s.length > 14) s = s.substr(0, 13) + "\u2026";
			txt(s, x + 4, 89, 12, CYAN);
		} else txt("NOT MAPPED", x + 4, 89, 12, VIOLET);
	}
	x = txt("RATE ", mx + 3, 140.5, 11, PINK); txt(hz(P.rate), x, 140.5, 11, CYAN);
	s = pct(P.drift); x = txt("DRIFT ", mx + 107 - (6 + s.length) * 4.4, 140.5, 11, PINK); txt(s, x, 140.5, 11, CYAN);
	txt(moo, mx + 3, 152, 11, YELLOW);
	txt("BY " + ((P.driftsrc | 0) + 1), mx + 107 - 17.6, 152, 11, YELLOW);
	if (!small) scan(CX0, 12, CW * 8, 80);
	scan(mx, 130, 110, 26);
	// pointers
	pointer(RATE[0], RATE[1], RATE[2], Math.pow(Math.max(0, (P.rate - RMIN) / (RMAX - RMIN)), 1 / REXP));
	pointer(DRIFT[0], DRIFT[1], DRIFT[2], (P.drift + 100) / 200);
	for (i = 0; i < D; i++) {
		x = CX0 + CW * i;
		pointer(x + 14.5, CY, KR, (P["depth" + (i + 1)] + 100) / 200);
		pointer(x + 41.5, CY, KR, P["base" + (i + 1)] / 100);
		if (learning == i + 1 ? blink : linked[i]) lit(x + 66, CY + 1, 8, 1);
	}
	if (P.hold > 0.5) lit(RX + 37, 74, 15, 1);
	if (flash) lit(RX + 89, 74, 15, 1);
}
