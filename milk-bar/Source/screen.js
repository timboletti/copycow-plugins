// CC MILK-BAR - the moving part: milk glasses, curves, LEDs. Runs in jsui, 25 frames per second.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@COMMON
var OX = CX0 - 8, P = defaults(), small = 0, mode = "normal", tables = {};
var out = [0,0,0,0,0,0,0,0], phase = [0,0,0,0,0,0,0,0], level = [0,0,0,0,0,0,0,0], speed = [0,0,0,0,0,0,0,0], hist = [], n0, m0;
for (n0 = 0; n0 < 8; n0++) { hist.push([]); for (m0 = 0; m0 < 30; m0++) hist[n0].push(0); }
function anything(v) { if (messagename in P) P[messagename] = v; }
function setsmall(n) { small = n; mgraphics.redraw(); }
function view(m) { mode = m; mgraphics.redraw(); }
function setout(i, v) { out[i - 1] = v; }
function setphase(i, v) { phase[i - 1] = v; }
function tick() {
	for (var i = 0; i < 8; i++) {
		hist[i].push(out[i]); hist[i].shift();
		var s = P["shape" + (i + 1)], goal = (s == 7 || s == 8) ? out[i] : 0.5 + 0.5 * out[i];
		speed[i] = speed[i] * 0.72 + (goal - level[i]) * 0.3; level[i] = clip(level[i] + speed[i], 0, 1);
	}
	mgraphics.redraw();
}
function curve(s, x) {
	switch (s) {
		case 0: return Math.sin(6.2831853 * x);
		case 1: x = (x + 0.25) % 1; return 1 - 4 * Math.abs(x - 0.5);
		case 2: return 2 * x - 1;
		case 3: return 1 - 2 * x;
		case 4: return x < 0.5 ? 1 : -1;
	}
	return 0;
}
function line(pts, a) {
	var g = mgraphics, p, j;
	for (p = 0; p < 2; p++) {
		if (p == 0) { g.set_source_rgba(0.176, 0.961, 0.816, 0.22 * a); g.set_line_width(4); } else { g.set_source_rgba(0.49, 1, 0.902, a); g.set_line_width(1.3); }
		g.move_to(pts[0][0], pts[0][1]); for (j = 1; j < pts.length; j++) g.line_to(pts[j][0], pts[j][1]); g.stroke();
	}
}
// a milkshake glass: the fill level is the modulator, the surface tilts when it moves fast
function glass(x, y, w, h, v, tilt, a) {
	var g = mgraphics, t = 3.2, f = clip(v, 0, 1), top = y + h - 2 - f * (h - 6), k = (y + h - top) / h, l = x + t * (1 - k), r = x + w - t * (1 - k), d = clip(tilt * 26, -3.2, 3.2);
	if (f > 0.02) {
		var hl = clip(top - d, y + 1.5, y + h - 1.5), hr = clip(top + d, y + 1.5, y + h - 1.5);
		g.set_source_rgba(1, 0.62, 0.71, a); g.move_to(l + 1, hl); g.line_to(r - 1, hr); g.line_to(x + w - t - 0.8, y + h - 1.2); g.line_to(x + t + 0.8, y + h - 1.2); g.close_path(); g.fill();
		g.set_source_rgba(1, 0.93, 0.95, a); g.set_line_width(1.8); g.move_to(l + 1.4, hl); g.line_to(r - 1.4, hr); g.stroke();
	}
	g.set_source_rgba(1, 0.239, 0.545, a); g.set_line_width(1.6); g.move_to(x + w * 0.45, y + h - 4); g.line_to(x + w * 0.8, y - 3.5); g.line_to(x + w * 1.08, y - 4.5); g.stroke();
	g.set_source_rgba(0.72, 0.68, 1, 0.9 * a); g.set_line_width(1.1);
	g.move_to(x, y); g.line_to(x + t, y + h); g.line_to(x + w - t, y + h); g.line_to(x + w, y); g.stroke();
}
function paint() {
	if (small) return;
	var g = mgraphics, i, j, x, s, a, pts, v, top, c0, w = 48, h = 23, y = 41.5;
	g.translate(-OX, 0); g.set_line_join("round"); g.set_line_cap("round");
	for (i = 0; i < 8; i++) {
		x = CX0 + CW * i; s = P["shape" + (i + 1)]; a = P["on" + (i + 1)] > 0 ? 1 : 0.35;
		if (mode == "normal") {
			glass(x + 5, 30, 14, 25, level[i], speed[i], a);
			c0 = x + 27; pts = [];
			if (s < 5) {
				for (j = 0; j <= 40; j++) pts.push([c0 + w * j / 40, y - h / 2 * curve(s, Math.min(0.9999, j / 40))]);
				line(pts, 0.75 * a); g.set_source_rgba(1, 0.894, 0.361, a); g.arc(c0 + w * phase[i], y - h / 2 * out[i], 2.3, 0, 6.2832); g.fill();
			} else {
				for (j = 0; j < 30; j++) { v = hist[i][j]; if (s == 7 || s == 8) v = 2 * v - 1; pts.push([c0 + w * j / 29, y - h / 2 * clip(v, -1, 1)]); }
				line(pts, a); g.set_source_rgba(1, 0.894, 0.361, a); g.arc(c0 + w, pts[29][1], 2.3, 0, 6.2832); g.fill();
			}
		}
		top = P["on" + (i + 1)] > 0 ? Math.min(1, Math.abs(out[i]) * strongest(P, i + 1) / 100 * 1.15) : 0;
		if (top > 0.02) {
			for (j = 0; j < 4; j++) { g.set_source_rgba(1, 0.16, 0.08, top * (0.1 + 0.05 * j)); g.arc(x + 12, 116, 8 - 1.7 * j, 0, 6.2832); g.fill(); }
			g.set_source_rgba(1, 0.42, 0.3, top); g.arc(x + 12, 116, 2.4, 0, 6.2832); g.fill();
		}
	}
}
