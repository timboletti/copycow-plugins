// COPYCOW OCHS - mapping, random and housekeeping. Runs in js (message thread only, no audio).
// outlet 0: gen~   1: both displays   2: "k id N" to live.remote~   3: "k id N" to the memory (live.observer)   4: "name value" to the controls   5: thispatcher   6: live.thisdevice
autowatch = 0; inlets = 1; outlets = 7;
//@@COMMON
//@@MOO
//@@GEO
var ids = [0,0,0,0,0,0,0,0], ready = 0, active = 1, learning = 0, own = "";
function clean(s) { return String(s).replace(/"/g, ""); }
function init() {
	ready = 1;
	own = clean(new LiveAPI("this_device").path);
	for (var k = 1; k <= 8; k++) assign(k, ids[k - 1]);
	outlet(1, "up");
	dress();
}
function isActive(v) { active = v; if (ready) for (var k = 1; k <= 8; k++) remote(k); }
function moved() { if (!ready) return; own = clean(new LiveAPI("this_device").path); for (var k = 1; k <= 8; k++) { outlet(2, k, "id", 0); remote(k); } }
function remote(k) { outlet(2, k, "id", active ? ids[k - 1] : 0); }
// an id comes back from the memory: after loading the set, after mapping, or 0 when the target was deleted
function memory(k) { var n = arguments[arguments.length - 1]; n = Number(n) || 0; if (!ready) { ids[k - 1] = n; return; } if (n !== ids[k - 1]) assign(k, n); }
function range(n) {
	var a = new LiveAPI("id " + n), nm = a.get("name"), lo = parseFloat(a.get("min")), hi = parseFloat(a.get("max")), v = parseFloat(a.get("value"));
	if (isNaN(lo) || isNaN(hi)) return null;
	return { name: clean(nm instanceof Array ? nm.join(" ") : nm), lo: lo, hi: hi, v: v };
}
function assign(k, n) {
	var r = n ? range(n) : null;
	ids[k - 1] = r ? n : 0;
	if (r) { outlet(0, "mn" + k, r.lo); outlet(0, "rg" + k, r.hi - r.lo); }
	outlet(1, "target", k, r ? r.name : "-");
	outlet(1, "link", k, r ? 1 : 0);
	remote(k);
	return r;
}
function map(k) {
	if (!ready) return;
	if (learning == k) learning = 0;
	else if (ids[k - 1]) { learning = 0; assign(k, 0); outlet(3, k, "id", 0); }
	else learning = k;
	outlet(1, "learn", learning);
}
// the user clicked a parameter somewhere in Live
function selected() {
	var n = Number(arguments[arguments.length - 1]) || 0, k = learning;
	if (!k || !n || !ready) return;
	var path = clean(new LiveAPI("id " + n).path);
	if (own && path.indexOf(own + " ") === 0) return;      // not onto itself
	for (var j = 1; j <= 8; j++) if (ids[j - 1] === n) { assign(j, 0); outlet(3, j, "id", 0); }
	learning = 0; outlet(1, "learn", 0);
	var r = range(n);
	if (!r) return;
	if (r.hi > r.lo) outlet(4, "base" + k, 100 * (r.v - r.lo) / (r.hi - r.lo));  // swing around where the knob stands now
	assign(k, n);
	outlet(3, k, "id", n);
}
function rnd(n) { return Math.floor(Math.random() * n); }
function random() {
	outlet(1, "hit");
	outlet(4, "rate", 0.1 * Math.pow(40, Math.random()));
	outlet(4, "drift", Math.random() < 0.35 ? 0 : Math.round(Math.random() * 120 - 60));
	outlet(4, "driftsrc", rnd(8));
	for (var k = 1; k <= 8; k++) outlet(4, "src" + k, Math.random() < 0.5 ? rnd(8) : 8 + rnd(16));
	outlet(0, "shake", Math.random());
	outlet(4, "moo", rnd(MOO_A.length * MOO_B.length));
}
function moo(v) { v = Math.max(0, Math.round(v)) % (MOO_A.length * MOO_B.length); outlet(1, "mooname", MOO_A[v % MOO_A.length] + " " + MOO_B[Math.floor(v / MOO_A.length)]); }

// --- look and size: only what you see, nothing that sounds
var look = 0, small = 0, LOOKS = ["metall", "holz", "fell"];
function setlook(v) { look = (v === 1 || v === 2) ? v : 0; if (ready) dress(); }
function setsize(v) { small = v === 1 ? 1 : 0; if (ready) dress(); }
function pick(name, v) { outlet(4, name, v); }
function place(name, r) { outlet(5, "script", "sendbox", name, "presentation_rect", r[0], r[1], r[2], r[3]); }
function dress() {
	var on = (small ? "klein_" : "voll_") + LOOKS[look], i, k, n;
	outlet(5, "script", "show", on);
	for (i = 0; i < 3; i++) for (k = 0; k < 2; k++) { n = (k ? "klein_" : "voll_") + LOOKS[i]; if (n !== on) outlet(5, "script", "hide", n); }
	for (i = 0; i < SLOTBOXES.length; i++) outlet(5, "script", small ? "hide" : "show", SLOTBOXES[i]);
	var g = GEO[small];
	place("Hold", g.hold); place("Random", g.random); place("Drift By", g.driftby);
	outlet(1, "size", small);
	outlet(6, "setwidth", g.width);
}
