// CC COW-BOY - the display in the device and the floating window (SHOW). Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@COMMON
//@@FONT
var FLOAT = jsarguments.length > 1 && jsarguments[1] == "float";
var X = @X@, Y = @Y@, W = @W@, H = @H@, CX = @CX@, CY = @CY@, CW = @CW@, LX = @LX@, LY = @LY@;
if (FLOAT) { X = 0; Y = 0; W = 420; H = 300; }
var menu = 0, alive = 0, last = "", title = "", note = "", page = 0, mapOn = 0, armed = -1, locked = 0, open = 0, ctl = "", port = 0, surf = 0, S = [], dirty = 0, i0;
for (i0 = 0; i0 < 32; i0++) S.push({ n: "", p: "", on: 0, c: 0, own: 0, v: 0, w: -1 });
var later = new Task(function () { dirty = 0; mgraphics.redraw(); }, this), calm = new Task(function () { for (var i = 0; i < 32; i++) S[i].w = -1; soon(); }, this);
function soon() { if (!dirty) { dirty = 1; later.schedule(25); } }
function notifydeleted() { later.cancel(); calm.cancel(); }
function words(a) { a = arrayfromargs(a); return a.join(" "); }
function say() { note = words(arguments); soon(); }
function settitle() { title = words(arguments); soon(); }
function setpage(v) { page = v; soon(); }
function setmap(a, b) { mapOn = a; armed = b; soon(); }
function setlock(v) { locked = v; soon(); }
function setshown(v) { open = v; soon(); }
function controller() { ctl = words(arguments); soon(); }
function setport(v) { port = v; soon(); }
function surface(v) { surf = v; soon(); }
function signal(v) { alive = v; if (!v) last = ""; soon(); }
function came(st, no, v) { last = "CH" + (st % 16 + 1) + (st < 160 ? " NOTE" : " CC") + no + "=" + v; soon(); }
function slot(i, n, p, on, c, own) { S[i] = { n: n == "-" ? "" : String(n), p: p == "-" ? "" : String(p), on: on, c: c, own: own, v: S[i].v, w: -1 }; soon(); }
function val(i, v) { S[i].v = v; S[i].w = -1; if (i >= 16 * page && i < 16 * page + 16) soon(); }
function wait(i, v) { S[i].w = v; calm.cancel(); calm.schedule(1500); soon(); }
function pressed(i) {}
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
function fit(s, w, z) { var n = Math.floor(w / (z * 0.4)); return s.length > n ? s.substr(0, Math.max(1, n - 1)) + "." : s; }
function rect(x, y, w, h, c, a) { var g = mgraphics; g.set_source_rgba(c[0], c[1], c[2], a); g.rectangle(x, y, w, h); g.fill(); }
function frame(x, y, w, h, c, a) { rect(x, y, w, 0.8, c, a); rect(x, y + h - 0.8, w, 0.8, c, a); rect(x, y, 0.8, h, c, a); rect(x + w - 0.8, y, 0.8, h, c, a); }
var PINK = [1, 0.42, 0.651], CYAN = [0.49, 1, 0.902], YELLOW = [1, 0.894, 0.361], WHITE = [1, 1, 1], INK = [0.03, 0.02, 0.1], VIOLET = [0.357, 0.184, 0.612], RED = [1, 0.54, 0.46];
var TOP = FLOAT ? 26 : 19, GAP = 3;
function buttons() { return FLOAT ? [["page", X + W - 66, 60]] : [["map", X + W - 142, 32], ["show", X + W - 107, 38], ["page", X + W - 66, 60]]; }
function cell(i) { var cw = (W - 12 - 3 * GAP) / 4, ch = (H - TOP - 6 - 3 * GAP) / 4; return [X + 6 + (i % 4) * (cw + GAP), Y + TOP + Math.floor(i / 4) * (ch + GAP), cw, ch]; }
function paint() {
	var g = mgraphics, i, s, r, b, k, c, t, z = FLOAT ? 17 : 12.5, a, st;
	if (FLOAT) rect(0, 0, W, H, INK, 1);
	if (menu) { pick(); lcd(); return; }
	b = buttons();
	for (i = 0; i < b.length; i++) {
		k = b[i][0]; a = (k == "map" && mapOn) || (k == "show" && open); t = k == "page" ? "PAGE " + (page + 1) + "/2" : k.toUpperCase();
		rect(b[i][1], Y + 4, b[i][2], TOP - 7, a ? WHITE : VIOLET, 1); txt(t, b[i][1] + (b[i][2] - wideOf(t, FLOAT ? 15 : 12)) / 2, Y + TOP - (FLOAT ? 8.5 : 6.2), FLOAT ? 15 : 12, a ? INK : WHITE);
	}
	z = FLOAT ? 20 : 14; r = txt(title, X + 7, Y + TOP - (FLOAT ? 7 : 6), z, YELLOW);
	st = mapOn ? (armed >= 0 ? "NOW CLICK A PARAMETER" : "TOUCH A KNOB") : note ? note : locked ? "LOCKED" : "";
	txt(fit(st, b[0][1] - r - 14, FLOAT ? 15 : 12), r + 8, Y + TOP - (FLOAT ? 7.5 : 6), FLOAT ? 15 : 12, mapOn ? WHITE : PINK);
	z = FLOAT ? 17 : 12.5;
	for (i = 0; i < 16; i++) {
		s = S[i + 16 * page]; r = cell(i); c = COL[s.c];
		rect(r[0], r[1], r[2], r[3], [0.086, 0.06, 0.2], s.n || s.p ? 1 : 0.45);
		if (s.n) {
			rect(r[0], r[1], r[2], FLOAT ? 2.5 : 1.6, c, s.on ? 1 : 0.25);
			txt(fit(s.n.toUpperCase(), r[2] - 6 - (s.own ? 11 : 0), z), r[0] + 4, r[1] + (FLOAT ? 19 : 11), z, s.on ? WHITE : [0.6, 0.55, 0.7], s.on ? 1 : 0.7);
			if (s.on) { rect(r[0], r[1] + r[3] - (FLOAT ? 5 : 2.4), r[2] * s.v, FLOAT ? 5 : 2.4, c, 0.95); if (s.w >= 0) rect(r[0] + r[2] * s.w - 1, r[1] + r[3] - (FLOAT ? 10 : 6), 2, FLOAT ? 10 : 6, WHITE, 1); }
			else txt("?", r[0] + r[2] - 9, r[1] + r[3] - 4, z, YELLOW);
			if (s.own) txt(mapOn ? "X" : "M", r[0] + r[2] - 8, r[1] + (FLOAT ? 19 : 11), z, mapOn ? RED : WHITE);
		}
		if (s.p) txt(fit(s.p.toUpperCase(), r[2] - 6, z - 2), r[0] + 4, r[1] + (FLOAT ? 36 : 20.5), z - 2, RED, 0.95);
		if (mapOn) frame(r[0], r[1], r[2], r[3], WHITE, armed == i + 16 * page ? 1 : 0.3);
	}
	if (!FLOAT) lcd();
}
function lcd() {
	txt(fit(ctl, CW - 8, 13), CX + 5, CY + 12, 13, CYAN);
	txt(!surf ? "NOT SET UP" : last ? last : alive ? "READY" : "TURN A KNOB", CX + 5, CY + 23, 11, !surf ? YELLOW : alive ? COL[3] : PINK);
}
// all controllers at once: one click picks one
function pick() {
	var i, r, me, t;
	txt("PICK YOUR CONTROLLER", X + 7, Y + TOP - 6, 14, YELLOW);
	r = shut(); rect(r[0], r[1], r[2], r[3], VIOLET, 1); txt("CLOSE", r[0] + (r[2] - wideOf("CLOSE", 12)) / 2, Y + TOP - 6.2, 12, WHITE);
	for (i = 0; i < CTL.length; i++) {
		r = cell(i); me = CTL[i].name == ctl; rect(r[0], r[1], r[2], r[3], me ? CYAN : [0.13, 0.09, 0.3], 1);
		txt(fit(CTL[i].name, r[2] - 6, 12.5), r[0] + 4, r[1] + r[3] / 2 + 4, 12.5, me ? INK : WHITE);
	}
	r = cell(8); t = r[1] + 13;
	if (!surf) {
		txt("ONCE IN LIVE: SETTINGS, TEMPO + MIDI, CONTROL SURFACE:", r[0] + 2, t, 12.5, YELLOW);
		txt("MAXFORLIVE. INPUT AND OUTPUT: YOUR CONTROLLER.", r[0] + 2, t + 13, 12.5, YELLOW);
	} else txt(alive ? "SIGNAL IS COMING IN: " + last : "CONNECTED. NOW TURN A KNOB.", r[0] + 2, t, 12.5, alive ? COL[3] : PINK);
	r = cell(12); rect(r[0], r[1] + 4, r[2], r[3] - 8, VIOLET, 1); txt("PORT " + (port ? port : "AUTO"), r[0] + 4, r[1] + r[3] / 2 + 4, 12.5, WHITE);
	txt("ONLY FOR TWO CONTROLLERS AT ONCE", r[0] + r[2] + 8, r[1] + r[3] / 2 + 4, 12.5, [0.6, 0.55, 0.7]);
}
function shut() { return [X + W - 50, Y + 4, 44, TOP - 7]; }
function inside(r, x, y) { return x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]; }
function onclick(x, y) {
	var b = buttons(), i, r;
	if (!FLOAT && x >= CX && x < CX + CW && y >= CY && y < CY + 40) { menu = 1 - menu; soon(); return; }
	if (menu) {
		for (i = 0; i < CTL.length; i++) if (inside(cell(i), x, y)) { menu = 0; soon(); outlet(0, "click", "controller", i); return; }
		if (inside(cell(12), x, y)) outlet(0, "click", "surface", 0);
		else if (inside(shut(), x, y)) { menu = 0; soon(); }
		return;
	}
	for (i = 0; i < b.length; i++) if (x >= b[i][1] && x < b[i][1] + b[i][2] && y >= Y + 2 && y < Y + TOP - 1) { outlet(0, "click", b[i][0], 0); return; }
	for (i = 0; i < 16; i++) {
		r = cell(i);
		if (x >= r[0] && x < r[0] + r[2] && y >= r[1] && y < r[1] + r[3]) { outlet(0, "click", mapOn && S[i + 16 * page].own && x > r[0] + r[2] - 14 ? "clear" : "cell", i + 16 * page); return; }
	}
	if (FLOAT) return;
	if (Math.abs(x - LX) < 24 && Math.abs(y - LY) < 24) outlet(0, "click", "lock", 0);
}
