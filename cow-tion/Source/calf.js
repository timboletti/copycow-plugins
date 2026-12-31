// CC COW-TION CALF - stands behind a device and tells COW-TION when that device is too loud. Runs in jsui.
autowatch = 0; inlets = 1; outlets = 1;
mgraphics.init(); mgraphics.relative_coords = 0; mgraphics.autofill = 0;
//@@FONT
//@@GEO
var ready = 0, me = null, tid = 0, did = 0, name = "", hold = -200, held = 0, n = 0, shown = "";
function clean(s) { if (s instanceof Array) s = s.join(" "); return String(s).replace(/"/g, ""); }
function idsOf(l) { var o = [], i; if (!(l instanceof Array)) return o; for (i = 0; i < l.length; i++) if (l[i] !== "id" && Number(l[i])) o.push(Number(l[i])); return o; }
function init() { ready = 1; look(); mgraphics.redraw(); }
function look() {                                            // who stands in front of me, and on which track
	var a = new LiveAPI("this_device"), id = Number(a.id), p = clean(a.path), up = p.slice(0, p.lastIndexOf(" devices ")), l = idsOf(new LiveAPI(up).get("devices")), i, t = p.match(/^live_set (tracks \d+|return_tracks \d+|master_track)/);
	did = 0; for (i = 1; i < l.length; i++) if (l[i] === id) did = l[i - 1];
	name = did ? clean(new LiveAPI("id " + did).get("name")) : ""; tid = t ? Number(new LiveAPI(t[0]).id) || 0 : 0;
}
function peak(l, r) {
	if (!ready) return;
	var p = Math.max(Math.abs(l), Math.abs(r || 0)), d = p > 0.00001 ? 20 * Math.log(p) / Math.LN10 : -200, s;
	if (++n % 20 === 0) look();
	if (d >= hold || --held < 1) { hold = d; held = 15; }
	if (d > 0.05) outlet(0, "calf", tid, did, d, name || "INPUT");
	s = name + (hold > -100 ? hold.toFixed(1) : "-"); if (s !== shown) { shown = s; mgraphics.redraw(); }
}
function txt(s, x, y, z, c) {
	var g = mgraphics, k = z / 1000; g.set_source_rgba(c[0], c[1], c[2], 1);
	for (var i = 0; i < s.length; i++, x += 400 * k) { var gl = FONT[s.charAt(i)]; if (gl === undefined) gl = FONT["?"]; for (var n_ = 0; n_ < gl.length; n_++) { var q = gl[n_]; g.move_to(x + q[0] * k, y - q[1] * k); for (var m = 2; m < q.length; m += 2) g.line_to(x + q[m] * k, y - q[m + 1] * k); g.close_path(); } if (gl.length) g.fill(); }
}
function paint() {
	var L = GEO.calf, s = hold > -100 ? (hold < 0 ? "-" : "+") + Math.abs(hold).toFixed(1) : "--", c = hold > 0.05 ? [1, 0.23, 0.15] : [0.56, 0.72, 0.62], w = Math.floor((L[2] - 20) / 6), t = (name || "PUT ME BEHIND A DEVICE").toUpperCase();
	txt(t.length > w ? t.substr(0, w - 1) + "." : t, L[0] + 10, L[1] + 24, 15, [1, 1, 1]);
	txt(s, L[0] + 10, L[1] + 66, 38, c); txt("dB", L[0] + L[2] - 26, L[1] + 66, 17, [0.66, 0.64, 0.71]);
}
