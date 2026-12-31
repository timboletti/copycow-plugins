// CC COW-TION - the display in the device and the pop-up. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@FONT
//@@GEO
var FLOAT = jsarguments.length > 1 && jsarguments[1] == "float", W = FLOAT ? 330 : GEO.W, H = FLOAT ? 112 : 169;
var rows = [], next = [], count = 0, mood = 0, master = 1, knows = 0, P = { m: 1, db: 0, trim: 0, a: "MASTER", b: "" };
var AMBER = [1, 0.76, 0.1], RED = [1, 0.23, 0.15], GREEN = [0.56, 0.72, 0.62], WHITE = [1, 1, 1], GREY = [0.66, 0.64, 0.71], BLACK = [0.09, 0.075, 0.04];
function soon() { mgraphics.redraw(); }
function amount(n) { count = n; next = []; }
function place(v) { if (v !== master) { master = v; soon(); } }
function learned(v) { knows = v; soon(); }
function feel(v) { mood = v; soon(); }
function split(n, s) { return [s.substr(0, n), s.substr(n)]; }
function row(i, m, st, db, n) { var s = split(n, arrayfromargs(arguments).slice(5).join(" ")); next[i] = { m: m, st: st, db: db, a: s[0], b: s[1] }; }
function done() { rows = next; soon(); }
function fixed() { P.fix = 1; soon(); }
function pop(m, db, t, n) { var s = split(n, arrayfromargs(arguments).slice(4).join(" ")); P = { m: m, db: db, trim: t, a: s[0], b: s[1] }; soon(); }
function wideOf(s, z) { return s.length * z * 0.4; }
function txt(s, x, y, z, c, a) {
	var g = mgraphics, k = z / 1000;
	g.set_source_rgba(c[0], c[1], c[2], a === undefined ? 1 : a);
	for (var i = 0; i < s.length; i++, x += 400 * k) {
		var gl = FONT[s.charAt(i)]; if (gl === undefined) gl = FONT["?"];
		for (var n = 0; n < gl.length; n++) { var q = gl[n]; g.move_to(x + q[0] * k, y - q[1] * k); for (var m = 2; m < q.length; m += 2) g.line_to(x + q[m] * k, y - q[m + 1] * k); g.close_path(); }
		if (gl.length) g.fill();
	}
	return x;
}
function fit(s, w, z) { var n = Math.floor(w / (z * 0.4)); return n < 1 ? "" : s.length > n ? s.substr(0, Math.max(1, n - 1)) + "." : s; }
function rect(x, y, w, h, c, a) { var g = mgraphics; g.set_source_rgba(c[0], c[1], c[2], a); g.rectangle(x, y, w, h); g.fill(); }
function db(v) { return (v < 0 ? "-" : "+") + Math.abs(v).toFixed(1); }
// the face, 140 x 130 units. M move, Q curve, L line, Z close
var FACE = [["M",44,34],["Q",28,28,30,9],["M",96,34],["Q",112,28,110,9],["M",38,42],["Q",14,34,7,50],["Q",20,62,38,56],["M",102,42],["Q",126,34,133,50],["Q",120,62,102,56],["M",38,56],["Q",36,32,70,32],["Q",104,32,102,56],["L",97,82],["Q",112,90,104,106],["Q",96,121,70,121],["Q",44,121,36,106],["Q",28,90,43,82],["Z"]];
var SLEEP = [["M",49,62],["Q",55,68,61,62],["M",79,62],["Q",85,68,91,62]], MOUTH = [["M",62,108],["L",78,108]];
function path(p, x, y, k, w, c) {
	var g = mgraphics, i, s, px = 0, py = 0, a, b, e, f;
	g.set_source_rgba(c[0], c[1], c[2], 1); g.set_line_width(w * k); g.set_line_cap("round"); g.set_line_join("round");
	for (i = 0; i < p.length; i++) {
		s = p[i];
		if (s[0] == "M") { g.move_to(x + s[1] * k, y + s[2] * k); px = s[1]; py = s[2]; }
		else if (s[0] == "L") { g.line_to(x + s[1] * k, y + s[2] * k); px = s[1]; py = s[2]; }
		else if (s[0] == "Z") g.close_path();
		else { a = px + (s[1] - px) * 2 / 3; b = py + (s[2] - py) * 2 / 3; e = s[3] + (s[1] - s[3]) * 2 / 3; f = s[4] + (s[2] - s[4]) * 2 / 3; g.curve_to(x + a * k, y + b * k, x + e * k, y + f * k, x + s[3] * k, y + s[4] * k); px = s[3]; py = s[4]; }
	}
	g.stroke();
}
function oval(cx, cy, rx, ry, x, y, k, c, w) { var g = mgraphics; g.set_source_rgba(c[0], c[1], c[2], 1); g.ellipse(x + (cx - rx) * k, y + (cy - ry) * k, 2 * rx * k, 2 * ry * k); if (w) { g.set_line_width(w * k); g.stroke(); } else g.fill(); }
function cow(x, y, w, m) {
	var k = w / 140, c = m == 2 ? RED : m ? AMBER : GREEN;
	path(FACE, x, y, k, 5, c); oval(56, 94.5, 3.6, 3.9, x, y, k, c); oval(84, 94.5, 3.6, 3.9, x, y, k, c);
	if (m == 2) { oval(55, 61, 7, 7, x, y, k, c, 5); oval(85, 61, 7, 7, x, y, k, c, 5); oval(70, 108, 8, 5, x, y, k, c, 5); return; }
	path(MOUTH, x, y, k, 5, c); if (m) { oval(55, 61.5, 5.5, 6, x, y, k, c); oval(85, 61.5, 5.5, 6, x, y, k, c); } else path(SLEEP, x, y, k, 5, c);
}
function paint() { if (FLOAT) window_(); else device_(); }
function device_() {
	var L = GEO.lcd, x = L[0] + 138, r = L[0] + L[2] - 12, i, q, y, c, e;
	cow(L[0] + 17, L[1] + (L[3] - 95) / 2, 102, rows.length ? mood : 0);
	if (!master) { txt("PUT ME ON THE MASTER", x, L[1] + L[3] / 2 - 2, 17, AMBER); txt("I STILL WATCH, BUT LESS EXACTLY", x, L[1] + L[3] / 2 + 14, 12, GREY); if (!rows.length) return; }
	if (!rows.length) { txt("ALL GOOD", x + (r - x - wideOf("ALL GOOD", 17)) / 2, L[1] + L[3] / 2 + 5, 17, GREEN); if (!knows) txt("LEARNING LEVELS. JUST PLAY.", x + (r - x - wideOf("LEARNING LEVELS. JUST PLAY.", 12)) / 2, L[1] + L[3] - 9, 12, GREY); return; }
	if (!master) rect(x - 8, L[1] + 3, L[2] - 134, L[3] - 6, [0.043, 0.04, 0.063], 1);
	for (i = 0; i < rows.length; i++) {
		q = rows[i]; y = rowY(i); c = q.st ? GREY : q.m ? RED : AMBER; e = txt(fit(q.a.toUpperCase(), (r - x - 50) * 0.5, 16), x, y + 19, 16, q.st ? GREY : WHITE); if (q.st) q.b = q.st == 2 ? "ALLOWED" : "FIXED";
		txt(fit(q.b, r - 48 - e - 8, 16), e + 7, y + 19, 16, q.st == 1 ? GREEN : GREY); txt(db(q.db), r - wideOf(db(q.db), 16), y + 19, 16, c); rect(x, y + 28, r - x, 0.8, WHITE, 0.14);
	}
	if (count > 4) txt("+" + (count - 4) + " MORE", x, L[1] + L[3] - 6, 12, GREY);
}
function rowY(i) { return GEO.lcd[1] + 3 + i * 30; }
function keys() { return P.fix ? [] : P.trim ? [["show", "SHOW", 96, 62], ["trim", "-1 dB", 164, 62], ["allow", "ALLOW", 232, 70]] : [["show", "SHOW", 96, 62], ["allow", "ALLOW", 164, 70]]; }
function window_() {
	var c = P.fix ? GREEN : P.m ? RED : AMBER, k = keys(), i; rect(0, 0, W, H, [0.09, 0.082, 0.1], 1); cow(14, 25, 66, P.fix ? 0 : P.m ? 2 : 1);
	txt(fit(P.a.toUpperCase(), 140, 23), 96, 31, 23, c); if (P.fix) { txt("FIXED", 96, 56, 23, WHITE); return; }
	txt(db(P.db) + " dB", W - 12 - wideOf(db(P.db) + " dB", 23), 31, 23, c); txt(fit(P.b.toUpperCase(), W - 108, 16), 96, 52, 16, WHITE);
	for (i = 0; i < k.length; i++) { rect(k[i][2], 66, k[i][3], 32, i ? [0.23, 0.215, 0.25] : [0.914, 0.69, 0.12], 1); txt(k[i][1], k[i][2] + (k[i][3] - wideOf(k[i][1], 17)) / 2, 87, 17, i ? WHITE : BLACK); }
}
function inside(r, x, y) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; }
function onclick(x, y) {
	var i, L = GEO.lcd;
	if (FLOAT) { var k = keys(); for (i = 0; i < k.length; i++) if (inside([k[i][2], 66, k[i][3], 32], x, y)) { outlet(0, "click", k[i][0], 0); return; } return; }
	for (i = 0; i < 3; i++) if (inside(GEO.keys[i], x, y)) { outlet(0, "click", "mode", i); return; }
	if (inside(GEO.clear, x, y)) { outlet(0, "click", "clear", 0); return; }
	if (x > L[0] + 130 && x < L[0] + L[2]) for (i = 0; i < rows.length; i++) if (y >= rowY(i) && y < rowY(i) + 29) { outlet(0, "click", "row", i); return; }
}
