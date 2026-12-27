// CC MILK-BAR - the brain behind the display: mapping, menus, table, RANDOM, CLEAR. Runs in js (message thread, no audio).
// outlet 0: gen~   1: displays   2: "k id N" to live.remote~   3: "k id N" to the memory (live.observer)   4: "name value" to the controls   5: thispatcher   6: live.thisdevice
autowatch = 0; inlets = 1; outlets = 7;
//@@COMMON
//@@MOO
//@@GEO
var P = defaults(), ids = [], nm = [], ready = 0, active = 1, own = "", learning = 0, adding = 0, mode = "normal", who = 0, grab = null, z;
for (z = 0; z <= OWN; z++) { ids.push(0); nm.push(""); }
function clean(s) { return String(s).replace(/"/g, ""); }
function anything(v) {
	if (!(messagename in P)) return;
	P[messagename] = v;
	if (messagename == "moo") mooName();
	if ((messagename == "look" || messagename == "size") && ready) dress();
}
function set(name, v) { P[name] = v; outlet(4, name, v); }

// --- targets in Live
function init() {
	ready = 1; own = clean(new LiveAPI("this_device").path);
	for (var k = 1; k <= OWN; k++) assign(k, ids[k]);
	mooName(); dress(); view("normal", 0);
}
function isActive(v) { active = v; if (ready) for (var k = 1; k <= OWN; k++) remote(k); }
function moved() { if (!ready) return; own = clean(new LiveAPI("this_device").path); for (var k = 1; k <= OWN; k++) { outlet(2, k, "id", 0); remote(k); } }
function remote(k) { outlet(2, k, "id", active ? ids[k] : 0); }
function range(n) {
	var a = new LiveAPI("id " + n), name = a.get("name"), lo = parseFloat(a.get("min")), hi = parseFloat(a.get("max")), v = parseFloat(a.get("value"));
	if (isNaN(lo) || isNaN(hi)) return null;
	return { name: clean(name instanceof Array ? name.join(" ") : name).toUpperCase(), lo: lo, hi: hi, v: v };
}
function assign(k, n) {
	var r = n ? range(n) : null;
	ids[k] = r ? n : 0; nm[k] = r ? r.name : "";
	if (r) { outlet(0, "mn" + k, r.lo); outlet(0, "rg" + k, r.hi - r.lo); }
	outlet(1, "target", k, r ? 1 : 0, nm[k] || "-");
	remote(k);
}
// an id comes back from the memory: after loading the set, after mapping, or 0 when the target was deleted in Live
function memory(k) {
	var n = Number(arguments[arguments.length - 1]) || 0;
	if (!ready) { ids[k] = n; return; }
	if (n === ids[k]) return;
	assign(k, n);
	if (!n) forget(k);
}
function forget(k) { for (var i = 1; i <= 8; i++) { if (P["target" + i] == k) set("target" + i, 0); if (P["x" + i + "_" + k] !== 0) set("x" + i + "_" + k, 0); } }
function release(k) { assign(k, 0); outlet(3, k, "id", 0); }
function inUse(k) { for (var i = 1; i <= 8; i++) if (P["target" + i] == k || P["x" + i + "_" + k] !== 0) return true; return false; }
function tidy() { for (var k = 1; k <= OWN; k++) if (ids[k] && !inUse(k)) release(k); }

// --- modulators
function hasEffect(i) { return strongest(P, i) > 0; }
function setMain(i, k) {
	var idle = !hasEffect(i);
	if (k && P["x" + i + "_" + k] !== 0) set("x" + i + "_" + k, 0);
	set("target" + i, k);
	if (k) { if (idle || P["depth" + i] === 0) set("depth" + i, 40); set("on" + i, 1); }
	tidy();
}
function addTarget(i, k) {
	if (!hasEffect(i) || !P["target" + i]) return setMain(i, k);
	if (P["target" + i] != k && P["x" + i + "_" + k] === 0) set("x" + i + "_" + k, 40);
	set("on" + i, 1);
}
function power(i) {
	if (!hasEffect(i) && P["target" + i]) { set("on" + i, 1); set("depth" + i, 40); }
	else set("on" + i, P["on" + i] ? 0 : 1);
}
function learn(i, add) { if (learning == i && adding == add) i = 0; learning = i; adding = add; outlet(1, "learn", learning, adding); }
// the user clicked a parameter somewhere in Live
function selected() {
	var n = Number(arguments[arguments.length - 1]) || 0, i = learning, k, free = 0, path, r;
	if (!i || !n || !ready) return;
	path = clean(new LiveAPI("id " + n).path);
	if (own && path.indexOf(own + " ") === 0) return;        // not onto itself
	for (k = OWN; k >= 1; k--) { if (ids[k] === n) { free = k; break; } if (!ids[k] && !inUse(k)) free = k; }
	if (!free) { learn(0, 0); outlet(1, "say", "ALL 12 GLASSES FULL"); return; }
	if (ids[free] !== n) {
		r = range(n); if (!r) return;
		if (r.hi > r.lo) set("base" + free, 100 * (r.v - r.lo) / (r.hi - r.lo));   // swing around where the knob stands now
		assign(free, n); outlet(3, free, "id", n);
	}
	k = adding; learn(0, 0);
	if (k) addTarget(i, free); else setMain(i, free);
}

// --- mouse in the display
function view(m, w) { mode = m; who = w; outlet(1, "view", m, w); }
function grid() { learn(0, 0); view(mode == "grid" ? "normal" : "grid", 0); }
function cellGet(i, k) { return P["target" + i] == k ? P["depth" + i] : P["x" + i + "_" + k]; }
function cellSet(i, k, v) { v = Math.round(clip(v, -100, 100)); set(P["target" + i] == k ? "depth" + i : "x" + i + "_" + k, v); }
function gridAt(x, y) {
	var k = Math.floor((x - CX0 - 52) / 42) + 1, i = Math.floor((y - 22.5) / 8.2) + 1;
	if (k < 1 || k > ND || (k <= OWN && !ids[k])) return null;
	if (y >= 88) return k <= OWN ? { base: k } : null;
	return i >= 1 && i <= 8 ? { i: i, k: k } : null;
}
function down(x, y) {
	var i = clip(Math.floor((x - CX0) / CW) + 1, 1, 8), u = x - CX0 - CW * (i - 1), c, k, list;
	grab = null;
	if (mode == "shape" || mode == "target") {
		if (y >= DY + 12) {
			c = Math.floor((x - CX0) / (CW * 8 / 5)); 
			if (mode == "shape") { k = c + 5 * Math.floor((y - DY - 12) / 36); if (k >= 0 && k < SHAPES.length) set("shape" + who, k); }
			else { k = c + 5 * Math.floor((y - DY - 12) / 24); if (k < 0 || k > ND || (k >= 1 && k <= OWN && !ids[k])) return; if (k === 0) set("depth" + who, 0); setMain(who, k); }
		}
		view("normal", 0); return;
	}
	if (mode == "grid") {
		if (x < CX0 + 52 && y < 22) { tidy(); view("normal", 0); return; }
		c = gridAt(x, y); if (!c) return;
		if (c.base) { grab = { base: c.base, y: y, v: P["base" + c.base] }; return; }
		if (cellGet(c.i, c.k) === 0 && !(P["target" + c.i] == c.k)) { if (hasEffect(c.i) && P["target" + c.i]) cellSet(c.i, c.k, 40); else setMain(c.i, c.k); }
		else if (cellGet(c.i, c.k) === 0) cellSet(c.i, c.k, 40);
		grab = { i: c.i, k: c.k, y: y, v: cellGet(c.i, c.k) }; return;
	}
	if (y < 57) { learn(0, 0); view("shape", i); }
	else if (y < 68) { if (P["shape" + i] != 9) set("sync" + i, P["sync" + i] ? 0 : 1); }
	else if (y < 79.5) { k = P["target" + i]; grab = { menu: i, base: k >= 1 && k <= OWN ? k : 0, y: y, v: k >= 1 && k <= OWN ? P["base" + k] : 0 }; }
	else if (u < 25.5) power(i);
	else if (u < 52.5) learn(i, 0);
	else if (u < 68) learn(i, 1);
	else grid();
}
function move(x, y, fine) {
	if (!grab) return;
	var d = grab.y - y;
	if (!grab.moved && Math.abs(d) < 3) return;
	grab.moved = 1; d *= fine ? 0.2 : 1;
	if (grab.base) { set("base" + grab.base, clip(grab.v + d, 0, 100)); outlet(1, "say", "BASE " + Math.round(P["base" + grab.base]) + "%"); }
	else if (grab.k) cellSet(grab.i, grab.k, grab.v + d);
}
function up() { var g = grab; grab = null; if (g && g.menu && !g.moved) { learn(0, 0); view("target", g.menu); } else if (g && g.k && g.moved) tidy(); }
function twice(x, y) { grab = null; if (mode != "grid") return; var c = gridAt(x, y); if (c && c.k) { cellSet(c.i, c.k, 0); tidy(); } else if (c && c.base) set("base" + c.base, 50); }

// --- buttons
function rnd(n) { return Math.floor(Math.random() * n); }
function press(n) { outlet(1, "press", n); }
function random() {
	var i, next, sync, notes = [3, 5, 6, 8, 8, 9, 11, 11, 13];
	press("random");
	for (i = 1; i <= 8; i++) {
		sync = Math.random() < 0.8;
		set("shape" + i, rnd(SHAPES.length)); set("sync" + i, sync ? 1 : 0); set("rate" + i, sync ? notes[rnd(notes.length)] / 15 : 0.15 + 0.5 * Math.random());
		if (P["target" + i] > OWN) set("target" + i, 0);
		if (P["target" + i]) { set("depth" + i, (Math.random() < 0.3 ? -1 : 1) * (20 + rnd(50))); set("on" + i, 1); }
	}
	for (i = 1; i <= 8; i++) {                              // idle modulators may shake their neighbour
		next = i % 8 + 1;
		if (!P["target" + i] && P["target" + next] && P["target" + next] <= OWN && Math.random() < 0.5) { set("target" + i, Math.random() < 0.5 ? NR : ND); set("depth" + i, 25 + rnd(45)); set("on" + i, 1); }
	}
	set("moo", rnd(MOO_A.length * MOO_B.length)); mooName();
}
function clear() {
	press("clear");
	for (var i = 1; i <= 8; i++) { set("depth" + i, 0); for (var k = 1; k <= ND; k++) if (P["x" + i + "_" + k] !== 0) set("x" + i + "_" + k, 0); }
	tidy();
}
function mooName() { var v = Math.max(0, Math.round(P.moo)) % (MOO_A.length * MOO_B.length); outlet(1, "mooname", MOO_A[v % MOO_A.length] + " " + MOO_B[Math.floor(v / MOO_A.length)]); }

// --- look and size: only what you see
var LOOKS = ["metall", "holz", "fell"];
function pick(name, v) { set(name, v); if (ready) dress(); }
function place(name, r) { outlet(5, "script", "sendbox", name, "presentation_rect", r[0], r[1], r[2], r[3]); }
function dress() {
	var s = P.size === 1 ? 1 : 0, l = (P.look === 1 || P.look === 2) ? P.look : 0, on = (s ? "klein_" : "voll_") + LOOKS[l], i, k, n, g = GEO[s];
	outlet(5, "script", "show", on);
	for (i = 0; i < 3; i++) for (k = 0; k < 2; k++) { n = (k ? "klein_" : "voll_") + LOOKS[i]; if (n !== on) outlet(5, "script", "hide", n); }
	for (i = 0; i < WIDEONLY.length; i++) outlet(5, "script", s ? "hide" : "show", WIDEONLY[i]);
	place("Random", g.random); place("Clear", g.clear); place("version", g.badge);
	if (s) { learn(0, 0); view("normal", 0); }
	outlet(1, "setsmall", s);
	outlet(6, "setwidth", g.width);
}
