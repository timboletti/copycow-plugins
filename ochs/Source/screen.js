// COPYCOW OCHS - moving part of the display: curves and LEDs. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@COMMON
var OX = CX0 - 8, OY = 0;             // position of this box inside the device
var ph = [0,0,0,0,0,0,0,0];
var P = defaults();
var linked = [0,0,0,0,0,0,0,0];
var N = 44, HEAD = 0.8;           // points per curve, position of "now"
function phase(k, v) { ph[k - 1] = v; }
function link(k, v) { linked[k - 1] = v; }
function p(name, v) { if (name in P) P[name] = v; }
function tick() { mgraphics.redraw(); }
function tri(x) { x = x - Math.floor(x); return 1 - 4 * Math.abs(x - 0.5); }
function curFreq() {
	if (P.hold > 0.5) return 0;
	return P.rate * Math.pow(2, P.drift * 0.03 * tri(ph[P.driftsrc | 0]));
}
// value of source s, dt seconds away from now
function source(s, dt, f, gate) {
	function q(k) { var x = ph[k - 1] + Math.min(f * RATIO[k - 1], 200) * dt; return x - Math.floor(x); }
	function t(k) { return tri(q(k)); }
	function g(k) { return q(k) < Math.min(0.5, gate * P.rate * RATIO[k - 1]) ? 1 : 0; }
	function r(a, b, c, d) { return 0.5 * (((t(a) > 0 ? 8 : 0) + (t(b) > 0 ? 4 : 0) + (t(c) > 0 ? 2 : 0) + (t(d) > 0 ? 1 : 0)) / 7.5 - 1); }
	if (s < 8) return 0.5 * t(s + 1);
	switch (s) {
		case 8: return Math.abs(t(1));
		case 9: return Math.abs(t(3));
		case 10: return Math.abs(t(5));
		case 11: return Math.abs(t(7));
		case 12: return 0.5 * Math.max(t(2), t(3));
		case 13: return 0.5 * Math.min(t(2), t(3));
		case 14: return 0.5 * Math.max(t(6), t(7));
		case 15: return 0.5 * Math.min(t(6), t(7));
		case 16: return g(2);
		case 17: return Math.max(g(2), g(4));
		case 18: return Math.max(g(2), g(4), g(6));
		case 19: return Math.max(g(2), g(4), g(6), g(8));
		case 20: return r(1, 2, 3, 4);
		case 21: return r(5, 6, 7, 8);
		case 22: return r(1, 3, 5, 7);
		case 23: return r(2, 4, 6, 8);
	}
	return 0;
}
var MAIN = [1,2,3,4,5,6,7,8, 1,3,5,7, 2,2,6,6, 2,2,2,2, 2,6,3,4];
function clamp01(x) { return x < 0 ? 0 : (x > 1 ? 1 : x); }
function value(i, dt, f, gate) {
	return clamp01(P["base" + (i + 1)] * 0.01 + P["depth" + (i + 1)] * 0.01 * source(P["src" + (i + 1)] | 0, dt, f, gate));
}
var small = 0;
function size(n) { small = n; mgraphics.redraw(); }
function paint() {
	if (small) return;
	var g = mgraphics, i, j;
	g.translate(-OX, -OY);
	g.set_line_join("round"); g.set_line_cap("round");
	var f = curFreq();
	for (i = 0; i < 8; i++) {
		var x0 = CX0 + CW * i + 3, w = CW - 7, y0 = 26, h = 52;
		var win = 2.4 / Math.max(1e-6, P.rate * RATIO[MAIN[P["src" + (i + 1)] | 0] - 1]);
		var gate = Math.max(0.05, win / N * 1.5);
		var ff = f > 0 ? f : P.rate;  // HOLD: curve stands still but stays visible
		var ys = [];
		for (j = 0; j < N; j++) ys.push(y0 + h * (1 - value(i, (j / (N - 1) - HEAD) * win, ff, gate)));
		var on = linked[i] > 0, a = on ? 1 : 0.45, hx = Math.round(HEAD * (N - 1));
		var now = value(i, 0, ff, 0.05), ny = y0 + h * (1 - now), nx = x0 + w * HEAD;
		// base line
		g.set_source_rgba(0.478, 0.361, 1, 0.75 * a);
		var by = y0 + h * (1 - clamp01(P["base" + (i + 1)] * 0.01));
		for (j = 0; j < 12; j++) { g.rectangle(x0 + j * w / 12, by - 0.4, w / 24, 0.8); }
		g.fill();
		// glow and curve
		for (var pass = 0; pass < 2; pass++) {
			if (pass == 0) { g.set_source_rgba(0.176, 0.961, 0.816, 0.22 * a); g.set_line_width(4.5); }
			else { g.set_source_rgba(0.49, 1, 0.902, a); g.set_line_width(1.4); }
			g.move_to(x0, ys[0]);
			for (j = 1; j <= hx; j++) g.line_to(x0 + w * j / (N - 1), ys[j]);
			g.stroke();
		}
		// the near future, faint
		g.set_source_rgba(0.49, 1, 0.902, 0.3 * a); g.set_line_width(1);
		g.move_to(x0 + w * hx / (N - 1), ys[hx]);
		for (j = hx + 1; j < N; j++) g.line_to(x0 + w * j / (N - 1), ys[j]);
		g.stroke();
		// now
		g.set_source_rgba(1, 0.239, 0.545, 0.55 * a); g.rectangle(nx - 0.5, y0 - 1, 1, h + 2); g.fill();
		g.set_source_rgba(1, 0.894, 0.361, on ? 1 : 0.6); g.rectangle(nx - 2, ny - 2, 4, 4); g.fill();
		// LED
		if (on) {
			var lx = CX0 + CW * i + 66, ly = CY - 16, r;
			for (r = 0; r < 4; r++) { g.set_source_rgba(1, 0.16, 0.08, now * (0.1 + 0.05 * r)); g.arc(lx, ly, 8 - 1.7 * r, 0, 6.2832); g.fill(); }
			g.set_source_rgba(1, 0.42, 0.3, now); g.arc(lx, ly, 2.4, 0, 6.2832); g.fill();
		}
	}
}
