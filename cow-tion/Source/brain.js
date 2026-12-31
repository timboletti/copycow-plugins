// CC COW-TION - the brain: watches the meters of all tracks. Runs in js (message thread, no audio).
// inlet 0: messages   outlet 0: display and window   1: stored pop-up mode   2: thispatcher   3: window (pcontrol)   4: window (thispatcher)   5: deferlow, back into this script
autowatch = 0; inlets = 1; outlets = 5 + 1;
var ready = 0, me = 0, mode = 1, tracks = [], clips = [], at = 0, lastList = "", listDirty = 1, scale = { z: 0.92, k: 75, ok: 0 }, pairs = [], own = [], ownPeak = 0, onMaster = 0, lastInRow = 0, masterT = null, state = 0, shownPop = 0, popClip = null, home = "", seq = 0;
var ticker = new Task(tick, this), hider = new Task(next, this), song = null, fixing = 0;
var STEP = 100, PER = 16, LIMIT = 0.05, QUIET = 3000, CALM = 8000, THANKS = 1500;
function now() { return new Date().getTime(); }
function clean(s) { if (s instanceof Array) s = s.join(" "); return String(s).replace(/"/g, ""); }
function idsOf(l) { var o = [], i; if (!(l instanceof Array)) return o; for (i = 0; i < l.length; i++) if (l[i] !== "id" && Number(l[i])) o.push(Number(l[i])); return o; }
function num(a, k) { var v = a.get(k); return Number(v instanceof Array ? v[0] : v) || 0; }
function init() {
	if (ready) return;
	try { var p = String(this.patcher.filepath); home = p.indexOf("/") >= 0 ? p.slice(0, p.lastIndexOf("/") + 1) : ""; } catch (e) { home = ""; }
	me = Number(new LiveAPI("this_device").id) || 0; recall(); song = new LiveAPI("live_set"); ready = 1; census(); showMode(); draw(); ticker.schedule(STEP);
}
function notifydeleted() { ready = 0; ticker.cancel(); hider.cancel(); }

// --- which tracks are there. Looked at again every two seconds, that is cheap and never misses anything
function census() {
	var s = new LiveAPI("live_set"), t = idsOf(s.get("tracks")), r = idsOf(s.get("return_tracks")), m = Number(new LiveAPI("live_set master_track").id) || 0, all = t.concat(r), key, i, old = {}, a, home_;
	if (m) all.push(m);
	key = all.join();
	if (key !== lastList) {
		lastList = key; for (i = 0; i < tracks.length; i++) old[tracks[i].id] = tracks[i];
		tracks = []; masterT = null;
		for (i = 0; i < all.length; i++) {
			a = old[all[i]] || { id: all[i], api: new LiveAPI("id " + all[i]), vol: null, name: "", group: 0, last: 0, audio: 1 };
			a.master = all[i] === m ? 1 : 0; if (a.master) masterT = a;
			if (!a.vol) a.vol = new LiveAPI(clean(a.api.path) + " mixer_device volume");
			tracks.push(a);
		}
		for (i = clips.length - 1; i >= 0; i--) if (!find(clips[i].t.id)) { clips.splice(i, 1); listDirty = 1; }
	}
	for (i = 0; i < tracks.length; i++) {
		a = tracks[i]; home_ = clean(a.api.get("name")); if (home_ !== a.name) { a.name = home_; listDirty = 1; }
		a.audio = a.master ? 1 : num(a.api, "has_audio_output"); a.group = a.master ? 0 : idsOf(a.api.get("group_track"))[0] || 0;
	}
	home_ = clean(new LiveAPI("this_device").path); i = home_.indexOf(" devices "); onMaster = home_.indexOf("live_set master_track") === 0 ? 1 : 0; lastInRow = 0;
	if (onMaster && masterT) { a = idsOf(masterT.api.get("devices")); lastInRow = a[a.length - 1] === me ? 1 : 0; }
	outlet(0, "place", onMaster);
}
function find(id) { for (var i = 0; i < tracks.length; i++) if (tracks[i].id === id) return tracks[i]; return null; }

// --- levels
function faderDb(t) { var s = clean(t.vol.call("str_for_value", t.vol.get("value"))); return /inf/i.test(s) ? -200 : parseFloat(s) || 0; }
function meterDb(v) { return v <= 0 ? -200 : (v - scale.z) * scale.k; }
// Live gives its meters as 0 to 1 without saying what that means. On the master this device hears the same signal itself, so it compares both and learns the scale
function learn(v, db) {
	if (v < 0.5 || v >= 0.999 || db < -20 || db > 6) return;
	pairs.push([v, db]); if (pairs.length > 80) pairs.shift(); if (pairs.length < 12) return;
	var n = pairs.length, i, mx = 0, my = 0, xx = 0, xy = 0, k = scale.k, z, e = [], d, lo = 99, hi = -99;
	for (i = 0; i < n; i++) { mx += pairs[i][0] / n; my += pairs[i][1] / n; lo = Math.min(lo, pairs[i][1]); hi = Math.max(hi, pairs[i][1]); }
	for (i = 0; i < n; i++) { xx += Math.pow(pairs[i][0] - mx, 2); xy += (pairs[i][0] - mx) * (pairs[i][1] - my); }
	if (hi - lo > 0.8 && xx > 0) k = xy / xx;
	if (!(k > 15 && k < 200)) return;
	z = mx - my / k;
	for (i = n - 1; i >= 0; i--) if (n > 30 && Math.abs((pairs[i][0] - z) * k - pairs[i][1]) > 1.5) { pairs.splice(i, 1); d = 1; } if (d) return;       // strays out, next time again
	for (i = 0; i < n; i++) e.push(Math.abs((pairs[i][0] - z) * k - pairs[i][1])); e.sort(function (a, b) { return a - b; });
	d = e[Math.floor(n * 0.8)]; if (d > (hi - lo > 3 ? 0.5 : 0.15) || (hi < -8 && !scale.ok)) return;
	if (!scale.ok || Math.abs(z - scale.z) * k > 0.1 || Math.abs(k - scale.k) > 2) { scale = { z: z, k: k, ok: 1 }; outlet(0, "learned", 1); keep(); }
}
function keep() { if (!home) return; try { var f = new File(home + "COW-TION meter.txt", "write", "TEXT"); if (!f.isopen) return; f.eof = 0; f.writestring(JSON.stringify(scale)); f.close(); } catch (e) {} }
function recall() { try { if (home) { var f = new File(home + "COW-TION meter.txt", "read", "TEXT"), o; if (f.isopen) { o = JSON.parse(f.readstring(500)); f.close(); if (o.ok && o.k > 15 && o.k < 200) scale = o; } } } catch (e) {} outlet(0, "learned", scale.ok); }
// peaks of the last 100 ms, straight from the signal
function peak(l, r) {
	if (!ready) return;
	var p = Math.max(Math.abs(l), Math.abs(r || 0)), m = 0, i, db, v; own.push(p); if (own.length > 14) own.shift();
	if (!onMaster || !lastInRow || !masterT) return;
	db = p > 0.000001 ? 20 * Math.log(p) / Math.LN10 : -200; if (db > -200) { v = db + faderDb(masterT); if (v > LIMIT) hit(masterT, v, "sum", "SUM TOO HOT", 0); }
	if (++seq % 7 === 0 && own.length === 14) {                     // Live holds its peak for one second, so look back the same time, and only when the peak is safely inside
		for (i = 0; i < 14; i++) if (own[i] > own[m]) m = i;
		if (m > 6 && m < 13 && own[m] > 0.05) learn(num(masterT.api, "output_meter_level"), 20 * Math.log(own[m]) / Math.LN10 + faderDb(masterT));
	}
}
function tick() {
	if (!ready) return;
	var n = Math.min(PER, tracks.length), i, t, v, db, f, k = now(), s = 0;
	for (i = 0; i < n; i++) {
		at = (at + 1) % tracks.length; t = tracks[at]; if (!t.audio) continue;
		if (t.master && onMaster && lastInRow) continue;                 // measured exactly in peak()
		v = num(t.api, "output_meter_level"); db = meterDb(v);
		if (db <= (scale.ok ? 0.1 : 0.5)) continue;
		if (t.master) { hit(t, db, "sum", "SUM TOO HOT", 0); continue; }
		t.last = k; if (childHot(t.id, k)) continue;
		if (told(t)) continue;
		f = faderDb(t); if (db - f > 0) hit(t, db, "dev", culprit(t), 0); else hit(t, db, "fad", "FADER", 0);
	}
	settle();
	for (i = 0; i < clips.length; i++) if (live(clips[i])) s = Math.max(s, clips[i].t.master ? 2 : 1);
	if (s !== state) { state = s; outlet(0, "feel", s); }
	if (shownPop && !fixing && (!popClip || clips.indexOf(popClip) < 0)) next();
	if (listDirty) draw();
	if (++seqT % 20 === 0) census();
	ticker.schedule(STEP);
}
var seqT = 0;
// a group only counts when none of its tracks is the reason
function childHot(id, k) { for (var i = 0, t, g; i < tracks.length; i++) { t = tracks[i]; g = t.group; for (var j = 0; g && j < 8; j++) { if (g === id && t.id !== id && (k - t.last < 1500 || meterDb(num(t.api, "output_meter_level")) > 0)) return true; var u = find(g); g = u ? u.group : 0; } } return false; }
// Live has no meters between devices. With one device the case is clear, otherwise a CALF behind a device tells
function told(t) { for (var i = clips.length - 1; i >= 0; i--) if (clips[i].t === t && clips[i].kind === "calf" && now() - clips[i].seen < QUIET) { for (var j = clips.length - 1; j >= 0; j--) if (clips[j].t === t && clips[j].kind === "dev") { clips.splice(j, 1); listDirty = 1; } return true; } return false; }
function culprit(t) {
	var c, i, d, a, n = [];
	d = idsOf(t.api.get("devices")); for (i = 0; i < d.length; i++) { a = new LiveAPI("id " + d[i]); if (/COW-TION/i.test(clean(a.get("name")))) continue; if (num(a, "type") !== 4) n.push(clean(a.get("name"))); }
	return n.length === 1 ? n[0].toUpperCase() : n.length ? "1 OF " + n.length + " DEVICES" : num(t.api, "is_foldable") ? "GROUP SUM" : "CLIP GAIN";
}
// from a CALF: track, device in front of it, its name, level in dB
function calf(tid, did, db) { if (!ready) return; var t = find(Number(tid)), n = arrayfromargs(arguments).slice(3).join(" "); if (t && db > LIMIT) hit(t, db, "calf", n.toUpperCase(), Number(did)); }
// a clip stays open until its track had signal for eight seconds without going over. A stopped song fixes nothing
function live(c) { return c.open && !c.ok ? 1 : 0; }
function settle() {
	var i, c, sig, on = num(song, "is_playing");
	for (i = 0; i < clips.length; i++) {
		c = clips[i]; if (!c.open) continue;
		sig = meterDb(num(c.t.api, "output_meter_level")) > -50; c.calm += sig ? STEP : on ? STEP / 3 : 0;
		if (c.calm >= CALM) { c.open = 0; listDirty = 1; if (popClip === c && shownPop && !fixing) { fixing = 1; outlet(0, "fixed"); hider.cancel(); hider.schedule(THANKS); } }
	}
}
function hit(t, db, kind, why, did) {
	var c = null, i, isnew = 0;
	for (i = 0; i < clips.length; i++) if (clips[i].t === t && (kind === "calf") === (clips[i].kind === "calf") && (kind !== "calf" || clips[i].why === why)) c = clips[i];
	if (!c) { c = { t: t, kind: kind, why: why, did: did, db: db, seen: 0, calm: 0, open: 0, ok: 0 }; clips.push(c); }
	if (!c.open) { c.open = 1; if (!c.ok) c.db = db; isnew = 1; listDirty = 1; }
	if (c.kind !== kind || c.why !== why) { c.kind = kind; c.why = why; listDirty = 1; }
	if (db > c.db + 0.05) { c.db = db; listDirty = 1; }
	c.seen = now(); c.calm = 0; c.did = did || c.did;
	if (c.ok && db > c.ok + 3) { c.ok = 0; isnew = 1; listDirty = 1; }                  // allowed, but now a lot louder than that
	if (isnew && wants(c)) pop(c); else if (shownPop && !fixing && popClip === c && listDirty) tellPop();
}
function draw() {
	listDirty = 0; clips.sort(function (a, b) { return live(b) - live(a) || b.t.master - a.t.master || b.db - a.db; });
	outlet(0, "amount", clips.length);
	for (var i = 0; i < Math.min(4, clips.length); i++) outlet(0, "row", i, clips[i].t.master, clips[i].ok ? 2 : clips[i].open ? 0 : 1, clips[i].db, clips[i].t.name.length || 1, (clips[i].t.name || "?") + clips[i].why);
	outlet(2, "script", clips.length ? "show" : "hide", "clear_on"); outlet(0, "done");
}

// --- pop-up
function wants(c) { return live(c) && mode && (c.t.master || mode === 2); }
function pop(c) {
	if (shownPop && !fixing && popClip !== c && popClip && wants(popClip) && (popClip.t.master || !c.t.master)) return;       // one after the other, the master first
	fixing = 0; hider.cancel(); popClip = c; shownPop = 1; tellPop(); outlet(3, "open"); outlet(4, "window", "flags", "float"); outlet(4, "window", "flags", "nogrow"); outlet(4, "window", "exec");
}
function next() { var i, b = null; fixing = 0; for (i = 0; i < clips.length; i++) if (wants(clips[i]) && (!b || clips[i].t.master > b.t.master || (clips[i].t.master === b.t.master && clips[i].db > b.db))) b = clips[i]; popClip = null; if (b) { shownPop = 0; pop(b); } else hide(); }
function loudest() { var b = null, i, v, m = 0; for (i = 0; i < tracks.length; i++) { if (tracks[i].master || !tracks[i].audio || num(tracks[i].api, "is_foldable")) continue; v = num(tracks[i].api, "output_meter_level"); if (v > m) { m = v; b = tracks[i]; } } return b ? b.name : ""; }
function tellPop() { var c = popClip, l; if (!c) return; l = c.t.master ? loudest() : ""; outlet(0, "pop", c.t.master, c.db, canTrim(c), (c.t.name || "?").length, (c.t.name || "?") + (c.t.master ? (l ? "LOUDEST: " + l : "SUM TOO HOT") : c.why)); }
function canTrim(c) { return c.kind === "sum" || c.kind === "fad" ? 1 : 0; }
function hide() { hider.cancel(); fixing = 0; popClip = null; if (shownPop) { shownPop = 0; outlet(3, "close"); } }

// --- clicks
function popup(v) { v = Math.max(0, Math.min(2, Math.round(v))); mode = v; if (ready) { showMode(); if (!popClip || !wants(popClip)) next(); } }
function showMode() { for (var i = 0; i < 3; i++) outlet(2, "script", i === mode ? "show" : "hide", "key" + i); }
function goTo(c) {
	var v = new LiveAPI("live_set view");
	v.set("selected_track", "id", c.t.id);
	if (c.did && Number(new LiveAPI("id " + c.did).id)) { v.call("select_device", "id", c.did); new LiveAPI("live_app view").call("show_view", "Detail/DeviceChain"); }
}
function click(what, i) {
	if (what == "mode") { popup(i); outlet(1, i); }
	else if (what == "clear") { clips = []; hide(); draw(); }
	else if (what == "row") { if (clips[i]) goTo(clips[i]); }
	else if (what == "show") { if (popClip) goTo(popClip); }
	else if (what == "trim") { if (popClip && !fixing) trim(popClip); }
	else if (what == "allow") { if (popClip && !fixing) { popClip.ok = Math.max(popClip.db, 0.1); next(); draw(); } }
}
// one dB down. Ask Live for the right fader value instead of guessing its curve
function trim(c) {
	if (!c) return; var a = c.t.vol, v = num(a, "value"), want = faderDb(c.t) - 1, lo = 0, hi = v, m, s, i; if (want < -60) return;
	for (i = 0; i < 24; i++) { m = (lo + hi) / 2; s = clean(a.call("str_for_value", m)); s = /inf/i.test(s) ? -200 : parseFloat(s); if (s < want) lo = m; else hi = m; }
	a.set("value", hi); c.db = Math.max(0.1, c.db - 1); c.calm = 0; tellPop(); listDirty = 1;
}
