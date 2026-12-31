// CC COW-BOY - the brain: follows the clicked device, talks to the controller. Runs in js (message thread, no audio).
// outlet 0: display and floating window   1: "name value" to the stored parameters   2: thispatcher   3: floating window (pcontrol)   4: floating window (thispatcher)   5: stored own mappings   6: deferlow, back into this script
autowatch = 0; inlets = 1; outlets = 7;
//@@COMMON
//@@MAPS
var ready = 0, me = 0, devId = 0, cow = "", title = "", lock = 0, page = 0, mapOn = 0, armed = -1, shown = 1, kind = 0, port = 0;
var slots = [], pushes = [], vals = [], raw = [], sync = [], touched = [], own = {}, hidden = 0;
var knobApi = [], pushApi = [], ctlApi = [], surf = null, surfNo = -1, queue = [], waiting = 0, lastTick = [], lost = [], accu = [], steps = {}, parWatch = null, parList = "", fresher = 0, heardIt = 0, tch = {}, bch = [-1, -1, -1, -1], pst = [0, 0, 0, 0], off = [0, 0], sys = -1, zero = null, notes = [], relRun = 0, relOn = 0, i0;
for (i0 = 0; i0 < 32; i0++) { slots.push(0); pushes.push(0); vals.push(0); raw.push(-1); sync.push(0); touched.push(0); lastTick.push(0); lost.push(0); accu.push(0); }
function now() { return new Date().getTime(); }
function clean(s) { if (s instanceof Array) s = s.join(" "); return String(s).replace(/"/g, ""); }
function key(s) { return clean(s).toUpperCase().replace(/[^A-Z0-9]/g, ""); }
function idOf(a) { a = arrayfromargs(a); return Number(a[a.length - 1]) || 0; }
function say() { outlet(0, "say", arrayfromargs(arguments).join(" ")); }
function store(n, v) { outlet(1, n, v); }

// --- start
function init() {
	if (ready) return;
	var i; me = Number(new LiveAPI("this_device").id) || 0;
	for (i = 0; i < 32; i++) { knobApi.push(watcher(i)); pushApi.push(switcher(i)); }
	parWatch = new LiveAPI(function (a) { if (a[0] == "parameters" && !fresher) { fresher = 1; outlet(6, "fresh"); } }, "live_set");
	findHome.call(this); recall(); openLog.call(this); ready = 1; outlet(0, "controller", CTL[kind].name); outlet(0, "setport", port); outlet(0, "setlock", lock); connect(); show(shown); refresh(); scan();
}
function watcher(i) {
	return new LiveAPI(function (a) { if (a[0] == "value") heard(i, Number(a[1])); }, "live_set");
}
function switcher(i) {
	return new LiveAPI(function (a) { if (a[0] == "value" && pushes[i]) { pushes[i].on = Number(a[1]) > pushes[i].lo ? 1 : 0; if (/bypass/i.test(pushes[i].name)) pushes[i].on = 1 - pushes[i].on; light(i); } }, "live_set");
}
// restored by Live
function controller(v) { v = Math.max(0, Math.min(CTL.length - 1, Math.round(v))); if (v === kind && ready) { return; } kind = v; outlet(0, "controller", CTL[kind].name); if (ready) { connect(); feedbackAll(); } }
function surface(v) { v = Math.round(v); if (v === port) return; port = v; if (ready) { connect(); feedbackAll(); } }
// Every bank, even every knob of the Twister may have its own MIDI channel. That is found out while playing, and kept with the project (these two are left from 1.2)
function turnch(v) {}
function pressch(v) {}
// pst: how the push of each bank arrives (176 to 191 CC, 144 to 159 note). The Twister takes its colours on exactly that message, and nowhere else
// sys: the channel for the banks, 4 unless it was changed. A bank change looks like this: the old bank goes to 0, right after that the new one to 127
function isBank(i, v, ch) {
	var z = zero, t = now();
	if (ch !== chanOf(i) && (ch === sys || (sys < 0 && ch === 3 && (v === 0 || v === 127)))) { if (i < 4 && v === 127) { if (sys < 0) { sys = ch; remember(); } bank(i); } return true; }
	if (i > 3 || ch === chanOf(i)) return false;
	if (v === 0) { zero = [i, ch, t]; return false; }
	if (v === 127 && z && z[1] === ch && z[0] !== i && t - z[2] < 60) { sys = ch; zero = null; pst = [pst[0] % 16 === ch ? 0 : pst[0], pst[1] % 16 === ch ? 0 : pst[1], pst[2] % 16 === ch ? 0 : pst[2], pst[3] % 16 === ch ? 0 : pst[3]]; remember(); bank(i); return true; }
	return false;
}
function bank(i) { off[i % 2] = i > 1 ? 32 : 0; setpage(i % 2); hint(); }
function hint() { if (cow && !hidden) say(CTL[kind].learn && heardIt && !pst[0] && !pst[1] && !pst[2] && !pst[3] ? "PRESS A KNOB FOR LIGHTS" : ""); }
// a bank that was not pushed yet: most likely it is set like the others
function colorOf(cc) { return pst[cc >> 4] || pst[0] || pst[1] || pst[2] || pst[3] || CTL[kind].color; }
function chanOf(cc) { return tch[cc] !== undefined ? tch[cc] : bch[cc >> 4]; }
function showing(v) { v = v ? 1 : 0; if (v === shown) return; shown = v; if (ready) show(v); }
function setlock(v) { lock = v ? 1 : 0; outlet(0, "setlock", lock); outlet(2, "script", lock ? "show" : "hide", "lock_on"); }
function memory() { var s = arrayfromargs(arguments).join(" "); try { var o = JSON.parse(decodeURIComponent(s)); if (o && typeof o == "object") own = o; if (own._push instanceof Array && own._push.length == 4) pst = own._push; if (typeof own._sys == "number") sys = own._sys; if (own._turn instanceof Array && own._turn.length == 4) bch = own._turn; } catch (e) {} if (ready && devId) load(devId); }
function remember() { own._push = pst; own._turn = bch; own._sys = sys; if (ready) keep(); outlet(5, encodeURIComponent(JSON.stringify(own))); }

// --- the channels of the controller are also kept in a file next to COW-BOY, so that every new project knows them
var home = "", keeper = new Task(keepNow, this);
function findHome() { try { var p = String(this.patcher.filepath); home = p.indexOf("/") >= 0 ? p.slice(0, p.lastIndexOf("/") + 1) : ""; } catch (e) { home = ""; } }
function keep() { if (home) keeper.schedule(1000); }
function keepNow() { try { var f = new File(home + "COW-BOY controller.txt", "write", "TEXT"); if (!f.isopen) return; f.eof = 0; f.writestring(JSON.stringify({ kind: kind, turn: bch, push: pst, bank: sys })); f.close(); } catch (e) {} }
function recall() {
	try {
		if (!home || pst[0] || pst[1] || pst[2] || pst[3]) return;
		var f = new File(home + "COW-BOY controller.txt", "read", "TEXT"), o; if (!f.isopen) return; o = JSON.parse(f.readstring(2000)); f.close();
		if (o.kind !== kind || o.push.length != 4 || o.turn.length != 4) return;
		pst = o.push; bch = o.turn; sys = o.bank;
	} catch (e) {}
}

// --- knobs moved in a plugin window: Live does not select that device, so COW-BOY watches the values of all Cows
// Only a device that was quiet before counts, and never automation. So nothing that moves by itself takes over.
var seen = {}, lastMove = {}, hopTo = 0, toWatch = [], watchman = new Task(watchSome, this);
function idsOf(l) { var o = [], i; for (i = 0; i < l.length; i++) if (l[i] !== "id" && Number(l[i])) o.push(Number(l[i])); return o; }
function watch(d) { if (!d || d === me || seen[d]) return; var a = new LiveAPI("id " + d), l = idsOf(a.get("parameters")), i; if (l.length > 140) return; seen[d] = 1; for (i = 1; i < l.length; i++) toWatch.push([d, l[i]]); if (toWatch.length) watchman.schedule(20); }
function watchSome() { for (var k = 0, w; k < 24 && (w = toWatch.shift()); k++) watchOne(w[0], w[1]); if (toWatch.length) watchman.schedule(20); }
function watchOne(d, p) {
	var a = new LiveAPI(function (m) { if (m[0] == "value" && a && a.armed) moved(d, a); }, "id " + p);
	a.armed = 0; a.property = "value"; a.armed = 1; seen[p] = a;
}
function moved(d, a) {
	var t = now(), quiet = t - (lastMove[d] || 0); lastMove[d] = t;
	if (d === devId || quiet < 400 || lock || mapOn) return;
	if (Number(a.get("automation_state")) === 1) return;
	hopTo = d; outlet(6, "hop");
}
function hop() { var d = hopTo; hopTo = 0; if (!d || d === devId || lock || mapOn) return; if (logTo) note("hop", d); load(d); }
function scan() {
	var s = new LiveAPI("live_set"), t = idsOf(s.get("tracks")).concat(idsOf(s.get("return_tracks"))), i, n = Number(new LiveAPI("live_set master_track").id); if (n) t.push(n);
	for (i = 0; i < t.length; i++) scanIn(t[i], 0);
}
function scanIn(n, deep) {
	var l = idsOf(new LiveAPI("id " + n).get("devices")), i, j, a, c;
	for (i = 0; i < l.length; i++) {
		a = new LiveAPI("id " + l[i]);
		if (whichCow([a.get("class_display_name"), a.get("name")])) watch(l[i]);
		if (deep < 4 && Number(a.get("can_have_chains"))) { c = idsOf(a.get("chains")); for (j = 0; j < c.length; j++) scanIn(c[j], deep + 1); }
	}
}

// --- protocol: only when a file with this name lies next to COW-BOY
var logTo = "", logBuf = [], logman = new Task(logOut, this);
function openLog() {
	try {
		var p = String(this.patcher.filepath), f; p = p.slice(0, p.lastIndexOf("/") + 1) + "COW-BOY log.txt"; f = new File(p, "read"); if (!f.isopen) return; f.close(); logTo = p; note("start");
	} catch (e) { logTo = ""; }
}
function note() { logBuf.push(now() % 10000000 + " " + arrayfromargs(arguments).join(" ")); if (logBuf.length === 1) logman.schedule(400); }
function logOut() {
	try { var f = new File(logTo, "readwrite", "TEXT"), l; if (!f.isopen) return; f.position = f.eof; logBuf.push("  " + title + " page " + page + " turn " + bch + " push " + pst + " bank " + sys + " surface " + surfNo); while (logBuf.length) { l = logBuf.shift(); f.writeline(l); } f.close(); } catch (e) { logBuf = []; }
}

// --- which device
function device() {                                         // from live.path: the device that is selected in Live
	var n = idOf(arguments);
	if (!ready || !n || n === me || lock || armed >= 0 || n === devId) return;
	load(n);
}
function refresh() {
	var a = new LiveAPI("live_set view selected_track view selected_device"), n = Number(a.id) || 0;
	if (n && n !== me && !lock) load(n); else if (!devId) blank();
}
function blank() { devId = 0; if (parWatch) { parWatch.property = ""; parWatch.id = 0; } cow = ""; title = "CLICK A PLUGIN"; hidden = 0; for (var i = 0; i < 32; i++) bind(i, 0, 0, "", "", 0, 0); paintAll(); }
// Configure added or removed parameters in Live: read the device again
function fresh() { fresher = 0; if (devId && String(new LiveAPI("id " + devId).get("parameters")) !== parList) load(devId); }
function whichCow(names) {
	var best = "", c, k, j;
	for (j = 0; j < names.length; j++) for (c in COWS) { k = key(c); if (key(names[j]).indexOf(k) >= 0 && c.length > best.length) best = c; }
	return best;
}
function load(n) {
	var d = new LiveAPI("id " + n), names = [], list, ids = [], pn = {}, order = [], i, a, k, m, u, kn, pu, kid, pid, isown, lab;
	if (!Number(d.id)) return;
	devId = n; names.push(d.get("class_display_name")); names.push(d.get("name"));
	cow = whichCow(names); title = cow || clean(names[1]).toUpperCase();
	list = d.get("parameters"); parList = String(list);
	if (Number(parWatch.id) !== n) { parWatch.property = ""; parWatch.id = n; parWatch.property = "parameters"; }
	for (i = 0; i < list.length; i++) if (list[i] !== "id") ids.push(Number(list[i]));
	for (i = 0; i < ids.length; i++) { a = new LiveAPI("id " + ids[i]); k = clean(a.get("name")); order.push([k, ids[i]]); if (!(key(k) in pn)) pn[key(k)] = ids[i]; }
	m = cow ? COWS[cow] : null; u = own[cow || key(names[0])] || {}; hidden = 0; steps = {};
	for (i = 0; i < 32; i++) {
		kn = m ? m.k[i] : (order[i + 1] ? order[i + 1][0] : ""); pu = m ? m.p[i] : ""; isown = 0; lab = kn;
		kid = m ? (kn ? pn[key(kn)] || 0 : 0) : (order[i + 1] ? order[i + 1][1] : 0);
		if (kn && !kid) hidden++;
		if (u[i]) {
			isown = 1; lab = u[i].n;
			if (u[i].path) { a = new LiveAPI(u[i].path); kid = Number(a.id) || 0; } else kid = pn[key(u[i].n)] || 0;
		}
		pid = pu ? pn[key(pu)] || 0 : 0;
		if (i === 15 && !pid && order.length) { pid = order[0][1]; pu = "Device On"; }     // Live's own switch, every device has it
		bind(i, kid, pid, lab, pu, m && !isown ? m.c[i] : 0, isown);
	}
	paintAll(); feedbackAll(); watch(n); lastMove[n] = now();
	if (!order.length || (order.length < 2 && !m)) say("PRESS CONFIGURE IN LIVE"); else if (hidden) say(hidden + " HIDDEN: SEE MANUAL"); else hint();
}
function bind(i, kid, pid, name, pname, col, isown) {
	var a = knobApi[i], r;
	a.property = ""; slots[i] = null; pushes[i] = null; sync[i] = 0; raw[i] = -1; accu[i] = 0;
	if (kid) {
		a.id = kid;
		slots[i] = { id: kid, name: name, lo: Number(a.get("min")), hi: Number(a.get("max")), q: Number(a.get("is_quantized")) || 0 };
		r = slots[i].hi - slots[i].lo; vals[i] = r ? (Number(a.get("value")) - slots[i].lo) / r : 0;
	} else { a.id = 0; vals[i] = 0; }
	a = pushApi[i]; a.property = "";
	if (pid) { a.id = pid; pushes[i] = { id: pid, name: pname, on: 0, lo: Number(a.get("min")) + 0.02 * (Number(a.get("max")) - Number(a.get("min"))) }; a.property = "value"; } else a.id = 0;
	a = knobApi[i];
	outlet(0, "slot", i, name || "-", pid ? pname : "-", kid ? 1 : 0, col, isown); outlet(0, "val", i, vals[i]);
	if (kid) a.property = "value";
}
function paintAll() { outlet(0, "settitle", title); outlet(0, "setpage", page); outlet(0, "setmap", mapOn, armed); }
// the parameter moved, by whatever hand
function heard(i, v) {
	var s = slots[i], r; if (!s) return;
	r = s.hi - s.lo; vals[i] = r ? clip((v - s.lo) / r, 0, 1) : 0; outlet(0, "val", i, vals[i]);
	if (now() - touched[i] > 250) { sync[i] = 0; feedback(i); }
}
function put(i, x) {                                        // x: 0 to 1
	var s = slots[i], v; if (!s) return;
	x = clip(x, 0, 1); v = s.lo + x * (s.hi - s.lo); if (s.q) v = Math.round(v);
	touched[i] = now(); knobApi[i].set("value", v); vals[i] = x; outlet(0, "val", i, x);
}

// --- controller
// Lights go out one by one: a burst of messages can stop a controller. Nothing goes out before the controller has spoken.
// The controls are only listened to and never grabbed: grabbing makes Live send a zero to every one of them.
var mail = [], mailKey = {}, posting = 0, postman = new Task(post_one, this);
function send(st, no, v) {
	if (!surf || (CTL[kind].learn && !heardIt)) return;
	var k = st + "_" + no; if (mailKey[k] === undefined) mail.push([st, no]);
	mailKey[k] = v; if (!posting) { posting = 1; postman.schedule(6); }
}
function post_one() {
	var m = mail.shift(), k; if (!m || !surf) { posting = 0; return; }
	k = m[0] + "_" + m[1]; surf.call("send_midi", m[0], m[1], mailKey[k]); if (logTo) note("out", m[0], m[1], mailKey[k]); delete mailKey[k];
	if (mail.length) postman.schedule(6); else posting = 0;
}
function status() { if (surfNo < 0) say("SET UP MAXFORLIVE IN LIVE"); }
function connect() {
	var i, n, a, c = CTL[kind], found = [], h;
	for (i = 0; i < ctlApi.length; i++) ctlApi[i].property = "";
	for (i = 0; i < ctlApi.length; i++) ctlApi[i].id = 0;
	ctlApi = []; notes = []; mail = []; mailKey = {}; shade = {}; surf = null; surfNo = -1;
	n = Number(new LiveAPI("live_app").getcount("control_surfaces")) || 0;
	for (i = 0; i < n; i++) { a = new LiveAPI("control_surfaces " + i); if (Number(a.id) && /maxforlive/i.test(clean(a.type))) found.push([i, a]); }
	if (port > 0) { for (i = 0; i < found.length; i++) if (found[i][0] === port - 1) { surf = found[i][1]; surfNo = port - 1; } }
	else if (found.length) { surf = found[0][1]; surfNo = found[0][0]; }
	outlet(0, "surface", surfNo + 1);
	if (!surf) { status(); return; }
	h = [0].concat(c.also || []);                                    // some come on one of two MIDI channels
	if (c.learn) {
		for (n = 0; n < 16; n++) {
			for (i = 0; i < 64; i++) { grab(176 + n, i, "?", i, n); notes.push([144 + n, i]); }     // 4 banks; a push may be set to send a note
		}
		noteman.schedule(300); say(""); return;
	}
	for (n = 0; n < h.length; n++) {
		for (i = 0; i < c.t.length; i++) grab(c.t[i][0] + h[n], c.t[i][1], "t", i);
		for (i = 0; i < c.b.length; i++) grab(c.b[i][0] + h[n], c.b[i][1], "b", i);
		for (i = 0; i < c.g.length; i++) grab(c.g[i][0] + h[n], c.g[i][1], "g", i);
	}
	say("");
}
// i: CC 0 to 63, banks 3 and 4 do the same as 1 and 2. Values between the ends can only come from turning, a jump to 127 on another channel is a press
function learn(i, v, ch) {
	if (isBank(i, v, ch)) return;
	var b = i >> 4, pg = b % 2, was = chanOf(i), s = i % 32, isnew = 0;
	if (!(v > 0) && ch !== was && !down[i]) return;          // a zero without a push before it
	if (v > 0 && v < 127 && was !== ch) { tch[i] = ch; if (bch[b] < 0) { bch[b] = ch; remember(); } isnew = 1; }
	else if (was < 0 && ch !== 1) return;                    // unclear, wait for the next one
	if (off[pg] !== (b > 1 ? 32 : 0)) { off[pg] = b > 1 ? 32 : 0; isnew = 1; }
	if (pg !== page) setpage(pg); else if (isnew) feedbackAll(); if (isnew) hint();          // the display always shows the bank you are playing
	if (ch === chanOf(i)) {                                  // a Twister set to relative only sends 63 and 65
		if (v === 63 || v === 65) { if (++relRun > 2) relOn = 1; } else { relRun = 0; relOn = 0; }
		if (relOn) nudge(s, v - 64);
		else if (!relRun || (raw[s] >= 0 && Math.abs(raw[s] - v) <= 6)) turn(s, v);     // 63 or 65 out of nowhere: wait and see
	} else pushed(i, v, 176 + ch);
}
// the notes are registered in small portions, so that Live does not stop
var noteman = new Task(moreNotes, this);
function moreNotes() { for (var k = 0, n; k < 32 && (n = notes.shift()); k++) grab(n[0], n[1], "n", n[1], n[0] - 144); if (notes.length) noteman.schedule(20); }
var down = {};
function pushed(i, v, st) {
	var b = i >> 4;
	down[i] = v > 0 ? 1 : 0;
	if (v > 0 && pst[b] !== st) { pst[b] = st; remember(); feedbackAll(); say(""); }
	if (b % 2 !== page) setpage(b % 2);
	press(i % 32, v);
}
function settle() { connect(); feedbackAll(); }
function grab(st, no, what, i, ch) {
	var name = "cow_" + st + "_" + no, id = lastId(surf.call("get_control", name)), a;
	if (!id) id = lastId(surf.call("register_midi_control", name, st, no));
	if (!id) return;
	a = new LiveAPI(function (m) { if (m[0] == "value" && a && a.armed && !isNaN(Number(m[1]))) { queue.push([what, i, Number(m[1]), ch, st, no]); if (!waiting) { waiting = 1; outlet(6, "work"); } } }, "id " + id);
	a.cowName = name; a.armed = 0; a.property = "value"; a.armed = 1; ctlApi.push(a);     // the first report is only the old state
}
function lastId(r) { if (r === null || r === undefined) return 0; return r instanceof Array ? Number(r[r.length - 1]) || 0 : Number(String(r).replace(/[^0-9]/g, "")) || 0; }
function work() { var q = queue, i; queue = []; waiting = 0; if (q.length) { i = q[q.length - 1]; if (!heardIt) { heardIt = 1; outlet(0, "signal", 1); if (!CTL[kind].learn) feedbackAll(); } outlet(0, "came", i[4], i[5], i[2]); if (logTo) for (i = 0; i < q.length; i++) note("in", q[i][4], q[i][5], q[i][2]); } for (i = 0; i < q.length; i++) { if (q[i][0] == "n") { if (chanOf(q[i][1]) >= 0) pushed(q[i][1], q[i][2], q[i][4]); } else if (q[i][0] == "?") learn(q[i][1], q[i][2], q[i][3]); else if (q[i][0] == "t") turn(q[i][1], q[i][2]); else if (q[i][0] == "b") press(q[i][1], q[i][2]); else if (q[i][2] > 0) { setpage(q[i][1] % 2); } } }
function where(i) { return CTL[kind].t.length > 16 ? i : i + 16 * page; }              // 32 knobs show both pages at once
function nudge(s, d) {
	var t = now(), i = s % 32;
	if (mapOn) { arm(s); return; }
	if (!slots[s]) return;
	d *= (t - lastTick[i] < 45 ? 0.03 : 0.0085); lastTick[i] = t;
	if (slots[s].q) { accu[s] += d * 6; if (Math.abs(accu[s]) < 0.15) return; d = (accu[s] > 0 ? 1 : -1) / Math.max(1, slots[s].hi - slots[s].lo); accu[s] = 0; }
	put(s, vals[s] + d); raw[s] = -1; feedback(s);
}
function turn(i, v) {
	var s = where(i), rel = CTL[kind].rel && i < CTL[kind].rel, d, t = now(), x, was;
	if (mapOn) { arm(s); return; }
	if (!slots[s]) return;
	if (rel) {                                              // endless: 1 is right, 127 is left
		d = v < 64 ? v : v - 128; d *= (t - lastTick[i] < 45 ? 0.03 : 0.0085); lastTick[i] = t;
		if (slots[s].q) { accu[s] += d * 6; if (Math.abs(accu[s]) < 0.15) return; d = (accu[s] > 0 ? 1 : -1) / Math.max(1, slots[s].hi - slots[s].lo); accu[s] = 0; }
		put(s, vals[s] + d); return;
	}
	x = v / 127; was = raw[s]; raw[s] = v;
	if (!sync[s]) {                                         // pick up: wait until the knob passes the real value
		if (Math.abs(x - vals[s]) <= 0.03 || (was >= 0 && (was / 127 - vals[s]) * (x - vals[s]) <= 0)) sync[s] = 1;
		else { outlet(0, "wait", s, x); return; }
	} else if (was >= 0 && Math.abs(x - vals[s]) > 0.3) { sync[s] = 0; if (++lost[s] < 3) feedback(s); return; }
	lost[s] = 0; put(s, x);
}
function press(i, v) {
	var s = CTL[kind].b.length > 16 || CTL[kind].t.length > 16 ? i : i + 16 * page, p = pushes[s], a, x, lo, hi, l, k, j;
	if (mapOn) { if (v > 0) arm(s); return; }
	if (!(v > 0)) { shade[s] = null; light(s); }                   // the Twister shows its own colour while you press, so paint it again
	if (!p) return;
	a = pushApi[s];
	lo = Number(a.get("min")); hi = Number(a.get("max"));
	if (MOMENT[p.name] && !(p.name == "Moo" && cow != "LACTIC-ACID")) { a.set("value", v > 0 ? hi : lo); return; }
	if (!(v > 0)) return;
	x = Number(a.get("value")); l = stepsOf(p, a, lo, hi); k = 0;
	for (j = 0; j < l.length; j++) if (Math.abs(l[j] - x) < Math.abs(l[k] - x)) k = j;
	a.set("value", l[(k + 1) % l.length]); outlet(0, "pressed", s);
}
// a switch may have more than two positions: ask Live for the names between bottom and top
function stepsOf(p, a, lo, hi) {
	if (steps[p.id]) return steps[p.id];
	var l = [], first = [], t, n, j, x;
	for (j = 0; j <= 48; j++) { x = lo + (hi - lo) * j / 48; t = clean(a.call("str_for_value", x)); if (!l.length || t !== n) { l.push({ a: x, b: x }); n = t; } else l[l.length - 1].b = x; }
	if (l.length < 2 || l.length > 12) first = [lo, hi]; else for (j = 0; j < l.length; j++) first.push(j === 0 ? lo : j === l.length - 1 ? hi : (l[j].a + l[j].b) / 2);
	return steps[p.id] = first;
}
function feedback(s) {
	var c = CTL[kind], v, cc, ch, i = c.t.length > 16 ? s : s - 16 * page;
	if (!surf || !c.fb || i < 0 || i >= c.t.length) return;
	v = slots[s] ? Math.round(vals[s] * 127) : 0;
	if (c.learn) { cc = i + off[i >> 4]; ch = chanOf(cc); if (ch < 0) return; if (raw[s] !== v) send(176 + ch, cc, v); raw[s] = v; }
	else if (raw[s] !== v) { send(c.t[i][0], c.t[i][1], v); raw[s] = v; }
	sync[s] = 1;
}
// Twister: the light under each knob. Colour says what it is, bright says that its push function is on, dark means nothing is there
var shade = {}, HUE = [1, 32, 66, 50, 108, 85];                    // own, time, tune, tone, moods, out
function light(s) {
	var c = CTL[kind], m, use, key_, no, br, st;
	if (!surf || !c.color || s >= c.t.length) return;
	m = cow ? COWS[cow] : null; use = slots[s] || pushes[s] ? 1 : 0; no = c.t[s][1] + (c.learn ? off[s >> 4] : 0);
	br = armed === s ? 13 : !use ? 17 : !pushes[s] ? 38 : pushes[s].on ? 47 : 25;
	key_ = (use ? HUE[m ? m.c[s] : 0] : 0) + "," + br + "," + (slots[s] ? 95 : 65);
	st = c.learn ? colorOf(no) : c.color; if (!st) return;
	if (shade[s] === key_) return;
	shade[s] = key_;
	send(st, no, use ? HUE[m ? m.c[s] : 0] : 0); send(c.color + 1, no, br); send(c.color + 4, no, slots[s] ? 95 : 65);
}
function lightAll() { for (var i = 0; i < 32; i++) light(i); }
function feedbackAll() { shade = {}; for (var i = 0; i < 32; i++) { raw[i] = -1; feedback(i); } lightAll(); }

// --- clicks in the display
function setpage(n) { n = n ? 1 : 0; page = n; for (var i = 0; i < 32; i++) sync[i] = 0; outlet(0, "setpage", page); feedbackAll(); }
function click(what, i) {
	if (what == "lock") { setlock(!lock); store("lock", lock); if (!lock) refresh(); }
	else if (what == "page") { setpage(1 - page); if (CTL[kind].bank && surf) send(CTL[kind].learn && sys >= 0 ? 176 + sys : CTL[kind].bank, page + (off[page] ? 2 : 0), 127); }
	else if (what == "show") { show(1 - shown); store("showing", shown); }
	else if (what == "map") { mapOn = 1 - mapOn; armed = -1; outlet(0, "setmap", mapOn, armed); lightAll(); if (!mapOn) refresh(); }
	else if (what == "cell") { if (mapOn) arm(i); }
	else if (what == "clear") { forget(i); }
	else if (what == "controller") { if (!CTL[i]) return; kind = i; heardIt = 0; relRun = relOn = 0; tch = {}; bch = [-1, -1, -1, -1]; pst = [0, 0, 0, 0]; sys = -1; down = {}; off = [0, 0]; outlet(0, "signal", 0); store("controller", kind); outlet(0, "controller", CTL[kind].name); connect(); feedbackAll(); }
	else if (what == "surface") { port = (port + 1) % 7; store("surface", port); outlet(0, "setport", port); connect(); feedbackAll(); }
}
function show(v) { shown = v ? 1 : 0; outlet(0, "setshown", shown); if (shown) { outlet(3, "open"); outlet(4, "window", "flags", "float"); outlet(4, "window", "exec"); outlet(4, "front"); } else outlet(3, "close"); }
function arm(i) { if (!devId) return; armed = i; outlet(0, "setmap", mapOn, armed); lightAll(); }
function mine() { var d; if (cow) return cow; d = new LiveAPI("id " + devId); return key(d.get("class_display_name")); }
function forget(i) { var k = mine(); if (own[k]) { delete own[k][i]; remember(); load(devId); } }
// the user clicked a parameter somewhere in Live
function selected() {
	var n = idOf(arguments), a, d, path, dp, k;
	if (!ready || !mapOn || armed < 0 || !n || !devId) return;
	a = new LiveAPI("id " + n); path = clean(a.path); d = clean(new LiveAPI("id " + devId).path);
	if (path.indexOf(clean(new LiveAPI("this_device").path) + " ") === 0) return;
	k = mine(); if (!own[k]) own[k] = {};
	own[k][armed] = path.indexOf(d + " ") === 0 ? { n: clean(a.get("name")) } : { n: clean(a.get("name")), path: path };
	armed = -1; remember(); load(devId);
}
function bye() { postman.cancel(); noteman.cancel(); logman.cancel(); keeper.cancel(); watchman.cancel(); for (var d in seen) if (seen[d] !== 1) seen[d].property = ""; for (var i = 0; i < ctlApi.length; i++) ctlApi[i].property = ""; }
function notifydeleted() { bye(); }
