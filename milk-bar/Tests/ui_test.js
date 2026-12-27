// Bedienung ohne Ableton: zuweisen, loesen, Tabelle, Menues, RANDOM, CLEAR, Laden, Looks
const fs = require('fs'), A = require('assert'), B = __dirname + '/../build/', Harness = require('./harness.js'), G = require('./genexpr.js');
const src = {}; for (const n of ['map', 'panel', 'screen', 'touch']) src[n] = fs.readFileSync(B + 'milkbar_' + n + '.js', 'utf8');
const calls = { n: 0 }, gfx = new Proxy({}, { get: () => () => { calls.n++; }, set: () => true });
const neu = () => { const g = G(B + 'engine.genexpr', () => Math.random() * 2 - 1, 48000), h = Harness(src, g, gfx); h.gen = g;
	[['FILTER FREQ', 20, 135, 77.5], ['DRY WET', 0, 1, 0.25], ['SEND A', 0, 1, 0.5]].forEach((p, i) => h.live[11 + i] = { path: 'live_set tracks 1 devices 0 parameters ' + (i + 1), name: p[0], min: p[1], max: p[2], value: p[3] });
	for (let i = 20; i < 40; i++) h.live[i] = { path: 'live_set tracks 2 devices 0 parameters ' + i, name: 'P' + i, min: 0, max: 1, value: 0.5 };
	h.live[99] = { path: 'live_set tracks 0 devices 0 parameters 2', name: 'Shake', min: 0, max: 200, value: 100 }; return h; };
const at = (h, col, x, y) => { h.touch('onclick', 80 * (col - 1) + x, y - 11); h.touch('ondrag', 80 * (col - 1) + x, y - 11, 0); };
const paint = h => { h.panel('paint'); h.screen('tick'); h.screen('paint'); h.touch('paint'); };
let h = neu(), v = h.values; h.map('init'); paint(h);
A.equal(h.log.width, 978);
// MAP: Regler anklicken
at(h, 3, 35, 87); h.click(99); A.equal(v.target3, undefined, 'nicht auf sich selbst'); h.click(11);
A.equal(v.target3, 1); A.equal(v.depth3, 40); A.equal(Math.round(v.base1), 50); A.equal(h.log.remote[1], 11); A.equal(h.log.memory[1], 11);
A.equal(h.gen.P.mn1, 20); A.equal(h.gen.P.rg1, 115);
// + : zweites Ziel, und ein zweiter Modulator auf demselben Regler
at(h, 3, 60, 87); h.click(12); A.equal(v.x3_2, 40); at(h, 5, 35, 87); h.click(11); A.equal(v.target5, 1); A.equal(h.log.remote[3] || 0, 0);
paint(h);
// ON aus und an, SYNC, Form
at(h, 3, 14, 87); A.equal(v.on3, 0); at(h, 3, 14, 87); A.equal(v.on3, 1); at(h, 3, 14, 62); A.equal(v.sync3, 0);
at(h, 3, 14, 40); paint(h); h.touch('onclick', 10, 20); A.equal(v.shape3, 0);
// BASE ziehen, danach kein Menue
h.touch('onclick', 170, 61); h.touch('ondrag', 170, 41, 1); h.touch('ondrag', 170, 41, 0); A.equal(Math.round(v.base1), 70);
// Ziel wechseln ueber die Liste, NEXT RATE
at(h, 5, 10, 73); paint(h); h.touch('onclick', 128 * 3 + 5, 12 + 24 * 2 + 5); A.equal(v.target5, 13);
// Tabelle: Feld setzen, ziehen, doppelklicken
h.map('grid'); paint(h); const cell = (i, k) => [52 + 42 * (k - 1) + 10, 22.5 + 8.2 * (i - 1) + 3 - 11];
h.touch('onclick', ...cell(6, 2)); A.equal(v.target6, 2); A.equal(v.depth6, 40); h.touch('ondrag', cell(6, 2)[0], cell(6, 2)[1] - 25, 1); A.equal(v.depth6, 65); h.touch('ondrag', cell(6, 2)[0], cell(6, 2)[1] - 25, 0);
h.touch('ondblclick', ...cell(3, 2)); A.equal(v.x3_2, 0); A.equal(h.log.remote[2], 12, 'Modulator 6 braucht es noch');
h.touch('onclick', ...cell(1, 9)); A.equal(v.target1, undefined, 'leere Spalte tut nichts'); h.map('grid');
// loesen gibt den Regler frei
at(h, 6, 10, 73); h.touch('onclick', 5, 17); A.equal(v.target6, 0); A.equal(h.log.remote[2], 0); A.equal(h.log.memory[2], 0);
// Ziel in Live geloescht
h.map('memory', 1, 0); A.equal(v.target3, 0);
// 12 Plaetze, der dreizehnte wird abgelehnt
h = neu(); v = h.values; h.map('init'); for (let k = 0; k < 13; k++) { at(h, 1 + k % 8, k < 8 ? 35 : 60, 87); h.click(20 + k); }
A.equal(new Set(Object.values(h.log.remote).filter(Boolean)).size, 12);
// RANDOM laesst Mappings und BASE stehen, CLEAR die Hauptziele
const b = JSON.stringify([1,2,3,4,5,6,7,8].map(i => [v['target' + i], v['base' + i]])); for (let k = 0; k < 50; k++) { h.map('random'); paint(h); } A.equal(JSON.stringify([1,2,3,4,5,6,7,8].map(i => [v['target' + i], v['base' + i]])), b);
h.map('clear'); for (let i = 1; i <= 8; i++) A.equal(v['depth' + i], 0); A.equal(Object.values(h.log.remote).filter(Boolean).length, 8);
// Laden: erst Werte und Speicher, dann init
let l = neu(); l.control('target2', 4); l.control('depth2', -30); l.map('memory', 4, 'id', 13); l.control('look', 2); l.control('size', 1); l.map('init'); A.equal(l.log.remote[4], 13); A.equal(l.values.depth2, -30); A.equal(l.log.width, 314); A.equal(l.log.show.klein_fell, true); A.equal(l.log.show['Depth 1'], false); paint(l);
l.map('isActive', 0); A.equal(l.log.remote[4], 0); l.map('isActive', 1); A.equal(l.log.remote[4], 13);
// alle Looks und Groessen: genau ein Gehaeuse
for (let k = 0; k < 6; k++) { l.map('pick', 'look', k % 3); l.map('pick', 'size', k > 2 ? 1 : 0); A.deepEqual(Object.keys(l.log.show).filter(n => /^(voll|klein)_/.test(n) && l.log.show[n]), [(k > 2 ? 'klein_' : 'voll_') + ['metall', 'holz', 'fell'][k % 3]]); }
// Kette bis zum Regler: Modulator bewegt den Zielwert im Reglerbereich
h = neu(); h.map('init'); at(h, 1, 35, 87); h.click(11); h.control('depth1', 100); h.control('sync1', 0); h.control('rate1', 0.8); let lo = 1e9, hi = -1e9; for (let t = 0; t < 48000 * 2; t++) { const o = h.gen.step()[1]; if (t > 100) { lo = Math.min(lo, o); hi = Math.max(hi, o); } }
A.ok(lo > 20 - 1e-6 && lo < 22 && hi < 135 + 1e-6 && hi > 133, lo + ' ' + hi);
h.control('shake', 0); for (let t = 0; t < 99; t++) h.gen.step(); A.ok(Math.abs(h.gen.O[1] - 77.5) < 1e-6);
// HIT und VELO
h.control('shake', 100); h.control('shape1', 7); h.gen.P.velo = 0.5; h.gen.P.hit = 1; let top = 0; for (let t = 0; t < 4000; t++) { h.gen.step(); top = Math.max(top, h.gen.O[13]); } A.ok(top > 0.45 && top <= 0.5, top);
console.log('Bedienung in Ordnung,', calls.n, 'Zeichenbefehle ohne Fehler');
