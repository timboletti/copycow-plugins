/* COPYCOW: Jam-Seite. Jede Reihe ist eine Kette: Sequencer, Instrument, bis zu zwei Effekte. Alle Reihen hängen an einer Uhr.
   Der Sequencer spielt das Instrument, die Effekte bearbeiten, was davor kommt. Braucht daten.js und geraet.js, läuft vor seite.js. */
(function () {
  'use strict';
  var C = window.COPYCOW, A = C.klang, stall = document.getElementById('stall'), MAXR = 8;
  function el(t, k, x, z) { var n = document.createElement(t); if (k) n.className = k; if (x) n.textContent = x; if (z) z.appendChild(n); return n; }
  function id$(i) { return document.getElementById(i); }
  function wahl(a) { return a[Math.floor(Math.random() * a.length)]; }
  function jetzt() { return A.ctx.currentTime; }

  /* Welche Kuh wohin gehört. Alles andere ist ein Effekt. Die Modulatoren drehen an den Reglern des Instruments */
  var SEQ = ['graze', 'mooseq', 'hay-wire', 'ochs', 'milk-bar'], DREHT = ['ochs', 'milk-bar'], INS = ['buck-it', 'rump-shot', 'hay-hat', 'electric-cowbell', 'cowa-bongo', 'lactic-acid', 'nose-ring', 'tri-moo', 'milky-way', 'moochla', 'cow-boy'];
  var FX = Object.keys(C.geraete).filter(function (i) { return !C.geraete[i].ohne && SEQ.indexOf(i) < 0 && (INS.indexOf(i) < 0 || i === 'nose-ring'); });
  var PLATZ = { s: { n: 'SEQUENCER', add: 'ADD A SEQUENCER', satz: 'It plays the instrument', liste: SEQ }, i: { n: 'INSTRUMENT', add: 'ADD AN INSTRUMENT', satz: 'It makes the sound', liste: INS }, f: { n: 'EFFECT', add: 'ADD AN EFFECT', satz: 'It bends the instrument', liste: FX }, z: { n: 'SECOND EFFECT', add: 'ADD A SECOND EFFECT', satz: '', liste: FX } }, ORTE = ['s', 'i', 'f', 'z'];

  /* ---------- Gemeinsame Uhr ---------- */
  /* Die Demos bringen zum Vorführen Kick, Snare und Hi-Hat mit. Laufen mehrere, bleibt das weg, dann hört man nur, was im Stall steht */
  var EIGEN = { kick: ['graze'], snare: ['graze'], hut: ['graze', 'cowa-bongo'] }, reihen = [];
  function alleB() { var a = []; reihen.forEach(function (r) { ORTE.forEach(function (o) { if (r[o]) a.push(r[o]); }); }); return a; }
  var J = C.jam = {
    bpm: 122, t0: 0, ton: 0, frei: false, get boxen() { return alleB(); },
    darf: function (art, g) { return !art || !g || (EIGEN[art].indexOf(g.id) >= 0) || alleB().length < 2; },
    /* Einstieg immer auf dem nächsten Viertel, Takt und Muster zählen von der gemeinsamen Eins */
    los: function (g) {
      var j = jetzt(); if (!laeuft()) J.t0 = j + .12; verdrahte(); if (g.ort === 's') { g.kommt = true; flaggen(); g.kommt = false; } else flaggen();
      var s = Math.max(0, Math.ceil((j + .05 - J.t0) / g.sek / 4) * 4); g.t0 = J.t0; g.letzt = s - 1; setTimeout(stand, 0); return J.t0 + s * g.sek;
    },
    /* Ein Sequencer gibt seine Note an das Instrument ab. Selbst klingt er im Stall nie, auch nicht ohne Instrument */
    spiele: function (g, art, t, a, dauer, v) {
      var i = g.ort === 's' && g.reihe && g.reihe.i, ok, wer; if (!i || !isFinite(a)) return false; wer = A.wer; A.wer = i;
      if (art === 'note') { ok = !!i.m.note; if (ok && i.on) i.m.note(t, a, dauer, v); }
      else if (i.m.schlag) ok = i.on ? i.m.schlag(t, a, v) : false;
      else { var N = { 0: 33, 3: 57, 4: 69 }[a]; ok = !!N && !!i.m.note; if (ok && i.on) i.m.note(t, N, .14, v); }
      A.wer = wer; return ok;
    },
    look: function (l) { alleB().forEach(function (g) { g.look(l); }); }
  };
  function flaggen() {
    reihen.forEach(function (r) {
      var q = r.s, an = q && (q.on || q.kommt), dreht = q && DREHT.indexOf(q.id) >= 0;   /* kop heißt: kein eigener Ton. Den macht nur das Instrument */
      if (r.i) { r.i.seq = !!(an && !dreht); r.i.zieht = an && dreht ? function (i) { return (q.m.spur(i) - .5) * .9; } : null; }
      if (q) q.kop = true;
      ['f', 'z'].forEach(function (o) { if (r[o]) r[o].soll = true; });
    });
  }

  /* ---------- Kabel ---------- */
  function gain(v) { var g = A.ctx.createGain(); g.gain.value = v; return g; }
  function verdrahte() {
    if (!A.ctx) return; A.bandLaden();
    if (!J.summe) { J.summe = gain(1); J.summe.connect(A.aus); }
    flaggen();
    reihen.forEach(function (r) {
      if (!r.mix) {   /* jede Reihe hat ihr eigenes Echo, damit auch das durch die Effekte geht */
        var c = A.ctx, fb = gain(.38), tp = c.createBiquadFilter(), en = gain(.32); r.mix = gain(1); r.echo = c.createDelay(2); tp.frequency.value = 2400; r.echo.delayTime.value = 45 / J.bpm; r.echo.connect(tp); tp.connect(fb); fb.connect(r.echo); tp.connect(en); en.connect(r.mix);
      }
      ORTE.forEach(function (o) {
        var g = r[o]; if (!g || g.raus) return; g.raus = gain(0); laut(g, g.laut);
        if (o === 's' || o === 'i') { g.ec = gain(0); laut(g, g.laut); g.raus.connect(r.mix); g.ec.connect(r.echo); }
        else { g.ein = gain(1); g.byp = gain(1); g.nach = gain(1); g.ein.connect(g.byp); g.byp.connect(g.nach); g.raus.connect(g.nach); }
      });
      var n = r.mix; n.disconnect(); ['f', 'z'].forEach(function (o) { var g = r[o]; if (!g) return; n.connect(g.ein); n = g.nach; n.disconnect(); }); n.connect(J.summe);
      ['f', 'z'].forEach(function (o) { var g = r[o]; if (!g || g.kop === g.soll) return; var lief = g.on; if (lief) g.schalte(false); g.kop = g.soll; if (lief) g.schalte(true); });
    });
  }
  /* Bei Instrumenten und Sequencern Lautstärke, bei Effekten dry/wet: links nur das Signal davor, rechts nur der Effekt */
  function fx(g) { return g.ort === 'f' || g.ort === 'z'; }
  var HOLT = { 'mad-cow': 1.9, 'nose-ring': 1.7, 'pitch-fork': 1.35, 'cow-lapse': 1.35, 'mouh-saic': 1.35, 'filter-farm': 1.2, 'rumi-nate': 1.2, 'dub-bull': .8, 'herd-again': .8 };   /* gleicht aus, was ein Effekt leiser oder lauter macht */
  function laut(g, v) { g.laut = v; if (!A.ctx) return; if (fx(g)) { if (g.raus) g.raus.gain.setTargetAtTime(v * (HOLT[g.id] || 1), jetzt(), .02); trocken(g); return; } [g.raus, g.ec].forEach(function (k) { if (k) k.gain.setTargetAtTime(v * v * 1.6, jetzt(), .02); }); }
  function trocken(g) { if (g.byp) g.byp.gain.setTargetAtTime(g.on && g.kop ? 1 - g.laut : 1, jetzt(), .02); }
  function pegeln() {
    if (!A.ctx) return; var n = reihen.filter(function (r) { return ORTE.some(function (o) { return r[o]; }); }).length; A.aus.gain.setTargetAtTime(.62 / Math.sqrt(Math.max(1, n)), jetzt(), .1);
    reihen.forEach(function (r) { ['f', 'z'].forEach(function (o) { var g = r[o]; if (g) trocken(g); }); });
  }
  function tempo(b) {
    var neu = 15 / b, alt = 15 / J.bpm, j; J.bpm = b; if (A.ctx) { j = jetzt(); J.t0 = j - (j - J.t0) / alt * neu; reihen.forEach(function (r) { if (r.echo) r.echo.delayTime.setTargetAtTime(3 * neu, j, .05); }); }
    alleB().forEach(function (g) { var u = performance.now() / 1000; g.t0 = g.on ? J.t0 : u - (u - g.t0) / g.sek * neu; g.sek = neu; g.bpm = b; });
    regler.value = b; zahl.textContent = b + ' BPM'; regler.setAttribute('aria-valuetext', b + ' beats per minute');
  }

  function tonart(k) { J.frei = k === 'x'; var n = parseInt(k, 10); J.ton = !J.frei && n >= -5 && n <= 6 ? n : 0; id$('j-ton').value = J.frei ? 'x' : String(J.ton); }

  /* ---------- Reihen und Boxen ---------- */
  var rz = 0;
  function neueReihe(nr, vor) {
    if (reihen.length >= MAXR) return null; var r = { nr: nr || ++rz, e: el('section', 'reihe'), sp: {} };
    ['s', 'i', 'f'].forEach(function (o) { var s = el('div', 'spalte ' + o, '', r.e); el('h2', 'hand', PLATZ[o].n, s); r.sp[o] = s; if (o === 'f') r.sp.z = s; });
    ORTE.forEach(function (o) { var b = el('button', 'hand frei', PLATZ[o].add, r.sp[o]); b.type = 'button'; if (PLATZ[o].satz) el('small', '', PLATZ[o].satz, b); b.addEventListener('click', function () { oeffne(r, o); }); r['b' + o] = b; });
    var x = r.x = el('button', 'jk hand rweg', 'REMOVE THIS ROW', r.e); x.type = 'button'; x.addEventListener('click', function () { reiheWeg(r); if (!reihen.length) neueReihe(); stand(); });
    if (vor) { stall.insertBefore(r.e, vor.e); reihen.splice(reihen.indexOf(vor), 0, r); } else { stall.appendChild(r.e); reihen.push(r); } return r;
  }
  function reiheWeg(r) { ORTE.forEach(function (o) { raus(r, o); }); r.e.remove(); reihen.splice(reihen.indexOf(r), 1); setTimeout(function () { if (r.mix) { r.mix.disconnect(); r.echo.disconnect(); } }, 400); }
  function rein(r, o, id, w) {
    if (PLATZ[o].liste.indexOf(id) < 0 || !C.geraete[id] || C.geraete[id].ohne) return null; if (r[o]) raus(r, o);
    var d = C.geraete[id], box = el('div', 'box'), platz = el('div', 'stand', '', box), g = new C.Geraet(platz, id, document.documentElement.dataset.look), f = el('div', 'platte boxfuss', '', box);
    box.style.setProperty('--lack', d.lack); g.box = box; g.laut = o === 'f' || o === 'z' ? 1 : .8; g.ort = o; g.reihe = r; g.kop = false;
    if (w) { w.v.forEach(function (v, i) { if (i < g.v.length && isFinite(v)) g.setz(i, v / 100); }); if (w.tog && !g.m.direkt) { g.tog = true; g.zeig(); } if (isFinite(w.l)) g.laut = Math.max(0, Math.min(1, w.l / 100)); if (w.s && g.m.sparsam) g.m.sparsam(); if (w.m) g.lage(w.m); g.nr = w.nr || 0; }
    var a = el('a', 'boxname', d.name, f); a.href = id + '.html'; a.title = d.art + '. Manual and download';
    if (o !== 's') { var l = el('label', 'boxlaut', '', f), q = g.schieber = el('input', '', '', l); q.type = 'range'; q.min = 0; q.max = 100; q.value = Math.round(g.laut * 100); q.title = fx(g) ? 'Dry / wet' : 'Volume'; q.setAttribute('aria-label', d.name + (fx(g) ? ' dry wet' : ' volume')); if (fx(g)) { l.classList.add('nass'); el('small', '', 'dry', l); el('small', '', 'wet', l); } else el('small', '', 'volume', l); q.addEventListener('input', function () { laut(g, q.value / 100); merke(); }); } else el('span', 'boxlaut', DREHT.indexOf(id) < 0 ? 'plays the notes' : 'turns the knobs', f);
    var x = el('button', 'boxweg', '', f); x.type = 'button'; x.setAttribute('aria-label', 'Take ' + d.name + ' out'); x.title = 'Take it out'; x.addEventListener('click', function () { var wo = g.ort; raus(r, wo); if (wo === 'f' && r.z) rueckt(r); stand(); });
    r[o] = g; r['b' + o].before(box); return g;
  }
  /* Fliegt der erste Effekt raus, rückt der zweite nach */
  function rueckt(r) { r.f = r.z; r.z = null; r.f.ort = 'f'; r.bf.before(r.f.box); }
  function raus(r, o) { var g = r[o]; if (!g) return; g.weg(); g.box.remove(); r[o] = null; setTimeout(function () { [g.raus, g.ec, g.ein, g.nach, g.byp].forEach(function (k) { if (k) k.disconnect(); }); }, 400); }
  function laeuft() { return alleB().some(function (g) { return g.on; }); }
  function alle(an) { if (an) alleB().forEach(function (g) { g.schalte(true); }); else alleB().forEach(function (g) { g.schalte(false); }); stand(); }
  function stand() {
    verdrahte(); var an = laeuft(), n = alleB().length; play.classList.toggle('an', an); play.setAttribute('aria-label', an ? 'Stop all' : 'Play all'); pwort.textContent = an ? 'STOP' : 'PLAY'; play.disabled = zufall.disabled = !n;
    reihen.forEach(function (r) { ORTE.forEach(function (o) { r['b' + o].hidden = !!r[o] || (o === 'z' && !r.f); }); r.bi.querySelector('small').textContent = !r.i && (r.s || r.f) ? 'No sound without it' : PLATZ.i.satz; r.x.hidden = reihen.length < 2 && !ORTE.some(function (o) { return r[o]; }); });
    mehr.disabled = reihen.length >= MAXR; pegeln(); merke(); schritt();
  }

  /* ---------- Merken: alles steht in der Adresse, deshalb kann man einen Jam als Link verschicken ---------- */
  var mt; function merke() { clearTimeout(mt); mt = setTimeout(function () { history.replaceState(null, '', adresse()); }, 400); }
  /* z beschreibt den ganzen Jam: Tempo, Reihen, je Platz id, Regler v, Schalter t, Lautstärke l, Muster m */
  function lage() { return { bpm: J.bpm, k: J.frei ? 'x' : J.ton, name: name, r: reihen.map(function (r) { var q = { nr: r.nr }; ORTE.forEach(function (o) { var g = r[o]; if (g) q[o] = { id: g.id, v: g.v.map(function (v) { return Math.round(v * 100); }), tog: !!(g.tog && !g.m.direkt), l: Math.round(g.laut * 100), m: g.lage(), nr: g.nr || 0 }; }); return q; }) }; }
  function text(z) { return z.bpm + (z.k ? 'k' + z.k : '') + z.r.map(function (r) { return '!' + ORTE.filter(function (o) { return r[o]; }).map(function (o) { var b = r[o]; return [o, b.id, b.v.join('.'), b.tog ? 1 : 0, b.l].join(':') + (b.m ? ':' + JSON.stringify(b.m).replace(/\[/g, '(').replace(/\]/g, ')').replace(/,/g, '_') : ''); }).join('/'); }).join('') + (z.name ? '!n:' + encodeURIComponent(z.name) : ''); }
  function adresse() { return '#' + text(lage()); }
  function packe(z) { return location.href.split(/[?#]/)[0] + '#j=' + btoa(text(z)).replace(/\+/g, '-').replace(/\//g, '_').replace(/=+$/, ''); }
  function box(q) { var p = q.split(':'), m = null; if (p[4] && p[4][0] === '(') try { m = JSON.parse(p[4].replace(/\(/g, '[').replace(/\)/g, ']').replace(/_/g, ',')); } catch (e) {} return { id: p[0], w: p[1] && { v: p[1].split('.').map(Number), tog: p[2] === '1', l: parseInt(p[3], 10), s: p[4] === '1', m: m } }; }
  function lies(h) {
    h = h.replace(/^#/, ''); try { if (h.slice(0, 2) === 'j=') h = atob(h.slice(2).replace(/-/g, '+').replace(/_/g, '/')); } catch (e) { return false; }
    var t = h.split('!'), b = parseInt(t[0], 10); if (t.length < 2 || !(b >= 60 && b <= 180)) return false; leere(); tempo(b); tonart(t[0].split('k')[1] || '0'); name = '';
    t.slice(1, MAXR + 2).forEach(function (z) { if (z.slice(0, 2) === 'n:') { try { name = decodeURIComponent(z.slice(2)).slice(0, 40); } catch (e) {} return; } var r = neueReihe(); if (!r) return; z.split('/').forEach(function (q) { var b = box(q.slice(2)); if (PLATZ[q[0]]) rein(r, q[0], b.id, b.w); }); if (r.z && !r.f) rueckt(r); });
    zeigName(); return alleB().length > 0;
  }

  /* ---------- Undo und Redo ---------- */
  /* Verglichen wird ohne das, was sich von selbst bewegt (wandernde Kuh, neue Murmeln). nr zählt Würfeln und Malen */
  var spur = [], wo = -1, still = false;
  function kern(z) { return z.bpm + 'k' + z.k + JSON.stringify(z.r, function (k, v) { return k === 'm' ? undefined : v; }); }
  function schritt() { if (still) return; var z = lage(), k = kern(z); if (wo < 0 || spur[wo].k !== k) { spur = spur.slice(Math.max(0, wo - 79), wo + 1); spur.push({ k: k, z: z }); wo = spur.length - 1; } pfeile(); }
  function pfeile() { undo.disabled = wo < 1; redo.disabled = wo >= spur.length - 1; }
  function geh(d) { if (d < 0) schritt(); if (!spur[wo + d]) return; wo += d; still = true; setze(spur[wo].z); stand(); still = false; pfeile(); }
  /* Setzt nur um, was anders ist, damit der Rest ohne Lücke weiterspielt */
  function setze(z) {
    var an = laeuft(); if (z.bpm !== J.bpm) tempo(z.bpm); tonart(z.k);
    reihen.slice().forEach(function (r) { if (!z.r.some(function (q) { return q.nr === r.nr; })) reiheWeg(r); });
    z.r.forEach(function (q, i) {
      var r = reihen[i]; if (!r || r.nr !== q.nr) r = neueReihe(q.nr, r);
      ORTE.forEach(function (o) {
        var b = q[o], g = r[o]; if (!b) { raus(r, o); return; }
        if (!g || g.id !== b.id) { g = rein(r, o, b.id, { v: b.v, tog: b.tog, l: b.l, m: b.m, nr: b.nr }); if (an && g) g.schalte(true); return; }
        if (g.nr !== b.nr && b.m) g.lage(b.m); g.nr = b.nr; b.v.forEach(function (v, k) { if (Math.round(g.v[k] * 100) !== v) g.setz(k, v / 100); });
        if (!g.m.direkt && g.tog !== b.tog) { g.tog = b.tog; g.zeig(); } if (Math.round(g.laut * 100) !== b.l) { laut(g, b.l / 100); if (g.schieber) g.schieber.value = b.l; }
      });
    });
  }
  function leere() { reihen.slice().forEach(reiheWeg); }

  /* ---------- Fertige Herden ----------
     Je Reihe Sequencer, Instrument, Effekt, zweiter Effekt. Eine Box ist id:Regler:Schalter:Lautstärke:sparsam.
     Der Anfang ist mit Absicht leer und leise, den Rest stellt man selbst dazu. */
  var KICK = 'buck-it:45.45.32.12:0:76', HATS = 'hay-hat:14.12.45.14:0:84:1', CLAP = 'rump-shot:85.0.0.22:0:90:1', RAUM = 'rumi-nate:35.22.25.30:0:100';
  var SYNTHS = ['moochla:42.24.34.8:0:50:1', 'lactic-acid:26.42.34.30:0:52:1'];
  var HERDEN = {
    start: function () { return [122, ['', KICK], ['', HATS, RAUM], ['', CLAP], ['', wahl(SYNTHS)]]; },
    techno: function () { return [130, ['', KICK, 'fat-cow:22.50.62.45:0:60'], ['', HATS, RAUM], ['', CLAP], ['', SYNTHS[1], 'herd-again:45.65.25.50:0:100']]; },
    house: function () { return [120, ['', KICK], ['', HATS], ['', CLAP, RAUM], ['mooseq:50.35.55.20:0:80', 'tri-moo:55.50.30.42:0:66']]; },
/* Gebrochener Beat ohne Hats: zwei GRAZE an derselben Stelle zwischen DUB und HIPHOP spielen dasselbe Muster, eine die Kick, eine Snare und Rim */
    dub: function () {
      var G = 'graze:58.56.0.34.0.0.30.0.100.25.0.50.0:0:80:(0.85_0.3)';
      return [100, [G, 'buck-it:30.38.52.18:0:78'], [G, 'rump-shot:0.55.80.30:0:78', 'rumi-nate:60.48.30.42:0:100'],
        ['', 'lactic-acid:12.12.12.85:0:74:((0_-1_-1_0_-1_-1_4_-1_-1_-1_0_-1_2_-1_-1_-1)_(0_0_0_0_0_0_0_0_0_0_0_0_0_0_0_0)_(0_0_0_0_0_0_0_0_0_0_0_0_0_0_0_0))'],
        ['', 'tri-moo:0.80.0.34:0:72:(((33_(57_60_64))_(33_(57_60_64))_(31_(55_59_62))_(33_(57_60_64)))_(1_0_0_0_0_0_0_0_0_0_0_0_0_0_0_0)_(0_0_0_0_0_0_0_0))', 'dub-bull:30.46.70.24:0:100']];
    },
    ambient: function () { return [80, ['', 'milky-way:35.30.60.30:0:66', 'rumi-nate:50.60.40.45:0:100'], ['hay-wire:30.60.25.10:0:80', 'nose-ring:12.35.40.45:0:56', 'deja-moo:55.35.40.30:0:100']]; },
    /* Immer dasselbe Gerippe, nur Synth, Effekt und Reglerstellungen wechseln */
    zufall: function () {
      return [Math.round(108 + Math.random() * 22), ['', KICK, wahl(['', '', 'fat-cow:22.50.62.45:0:60'])], ['', HATS, wahl(['', RAUM, 'herd-again:30.45.20.50:0:100'])], ['', wahl([CLAP, CLAP, 'cowa-bongo:50.35.38.15:0:52'])],
        [wahl(['', '', 'mooseq:50.35.50.20:0:80', 'hay-wire:50.35.25.10:0:80']), wahl(SYNTHS.concat(['tri-moo:55.45.30.40:0:60', 'nose-ring:15.40.55.50:0:58'])), wahl(['', 'dub-bull:50.45.45.20:0:100', 'deja-moo:45.30.35.30:0:100', RAUM, 'cow-rus:45.25.70.50:0:100'])]];
    }
  };
  function herde(n) {
    var an = laeuft(), h = HERDEN[n](); name = ''; zeigName(); leere(); tempo(h[0]);
    h.slice(1).forEach(function (z) { var r = neueReihe(); z.forEach(function (q, i) { if (!q) return; var b = box(q), g; if (n === 'zufall') b.w.v = b.w.v.map(function (v) { return v ? Math.max(3, Math.min(95, Math.round(v + (Math.random() - .5) * 18))) : 0; }); g = rein(r, ORTE[i], b.id, b.w); if (n === 'zufall' && g && g.ort === 's') g.m.neu(); }); });
    if (an) alle(true); stand();
  }

  /* ---------- Bedienung ---------- */
  var play = id$('j-play'), pwort = id$('j-wort'), zufall = id$('j-zufall'), regler = id$('j-tempo'), zahl = id$('j-bpm'), link = id$('j-link'), wahlf = id$('j-wahl'), mehr = id$('j-rein'), undo = id$('j-undo'), redo = id$('j-redo'), name = '';
  play.addEventListener('click', function () { alle(!laeuft()); });
  zufall.addEventListener('click', function () { alleB().forEach(function (g) { g.zufall(); }); stand(); });
  regler.addEventListener('input', function () { tempo(+regler.value); merke(); }); regler.addEventListener('change', schritt); id$('j-ton').addEventListener('change', function () { tonart(this.value); stand(); });
  undo.addEventListener('click', function () { geh(-1); }); redo.addEventListener('click', function () { geh(1); });
  addEventListener('keydown', function (o) { if (!(o.metaKey || o.ctrlKey) || o.altKey || /^(text|search)$/.test(o.target.type || '') || document.querySelector('dialog[open]')) return; var k = o.key.toLowerCase(); if (k === 'z' || k === 'y') { o.preventDefault(); geh(k === 'y' || o.shiftKey ? 1 : -1); } });
  mehr.addEventListener('click', function () { var r = neueReihe(); stand(); if (r) r.e.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' }); });

  /* ---------- Speichern und teilen ---------- */
  /* Gespeicherte Jams liegen nur in diesem Browser. Im Link steckt der ganze Jam, es wird nichts hochgeladen */
  var teil = id$('j-teil'), nf = id$('j-nfeld'), liste = id$('j-liste'), sende = id$('j-sende'), kopier = id$('j-kopier'), merkk = id$('j-merk'), mld = id$('j-meldung');
  function zeigName() { var n = id$('j-name'); n.hidden = !name; n.textContent = name ? 'Now in the barn: ' + name : ''; }
  function namen() { return wahl(['Midnight', 'Muddy', 'Golden', 'Lazy', 'Electric', 'Velvet', 'Foggy', 'Salty', 'Lunar', 'Rusty']) + ' ' + wahl(['Milk', 'Meadow', 'Hoof', 'Barn', 'Hay', 'Cowbell', 'Pasture', 'Tail', 'Udder Groove', 'Stampede']); }
  function hol() { try { var a = JSON.parse(localStorage.getItem('copycow-jams')); return Array.isArray(a) ? a : []; } catch (e) { return []; } }
  function leg(a) { try { localStorage.setItem('copycow-jams', JSON.stringify(a)); return true; } catch (e) { return false; } }
  function taufe() { name = nf.value.trim().slice(0, 40) || namen(); nf.value = name; zeigName(); merke(); return lage(); }
  function liesListe() {
    var a = hol(); liste.textContent = ''; id$('j-lkopf').hidden = !a.length;
    a.forEach(function (q, i) {
      if (!q || typeof q.t !== 'string') return; var z = el('li', '', '', liste), b = el('button', 'jname', q.n, z), x = el('button', 'jk hand', 'DELETE', z); b.type = x.type = 'button'; b.title = 'Open this jam';
      b.addEventListener('click', function () { var an = laeuft(); if (lies(q.t)) { if (an) alle(true); stand(); teil.close(); } });
      x.addEventListener('click', function () { if (!x.sicher) { x.sicher = true; x.textContent = 'SURE?'; setTimeout(function () { x.sicher = false; x.textContent = 'DELETE'; }, 2500); return; } var c = hol(); c.splice(i, 1); leg(c); liesListe(); });
    });
  }
  sende.hidden = !navigator.share;
  link.addEventListener('click', function () { nf.value = name || namen(); mld.textContent = ''; liesListe(); if (teil.showModal) teil.showModal(); else teil.setAttribute('open', ''); });
  sende.addEventListener('click', function () { var z = taufe(); navigator.share({ title: z.name + ', a COPYCOW barn jam', text: 'I made a barn jam: ' + z.name, url: packe(z) }).catch(function () {}); });
  kopier.addEventListener('click', function () {
    var u = packe(taufe()), hand = function () { var t = el('textarea', '', '', teil); t.value = u; t.select(); var ok = false; try { ok = document.execCommand('copy'); } catch (e) {} t.remove(); mld.textContent = ok ? 'Link copied. Paste it anywhere.' : 'Your browser does not let me copy. The address bar has the same jam.'; };
    if (navigator.clipboard && navigator.clipboard.writeText) navigator.clipboard.writeText(u).then(function () { mld.textContent = 'Link copied. Paste it anywhere.'; }, hand); else hand();
  });
  merkk.addEventListener('click', function () { var z = taufe(), a = hol().filter(function (q) { return q && q.n !== z.name; }); a.unshift({ n: z.name, t: text(z) }); mld.textContent = leg(a.slice(0, 60)) ? 'Saved in this browser.' : 'Your browser does not let me save. Copy the link instead.'; liesListe(); });
  id$('j-tzu').addEventListener('click', function () { teil.close(); }); teil.addEventListener('click', function (o) { if (o.target === teil) teil.close(); });
  document.querySelectorAll('[data-herde]').forEach(function (b) { b.addEventListener('click', function () { herde(b.dataset.herde); }); });
  ['click', 'pointerup', 'keyup'].forEach(function (n) { stall.addEventListener(n, function () { setTimeout(stand, 0); }); });
  addEventListener('keydown', function (o) { if (o.key === ' ' && !document.querySelector('dialog[open]') && o.target === document.body) { o.preventDefault(); play.click(); } });

  /* Auswahl für genau einen Platz: antippen setzt die Box ein und schließt */
  var gruppen = id$('j-gruppen'), titel = id$('j-titel');
  function oeffne(r, o) {
    titel.textContent = PLATZ[o].add; gruppen.textContent = ''; var g = el('div', 'auswahl', '', gruppen);
    PLATZ[o].liste.forEach(function (id) {
      var d = C.geraete[id]; if (!d || d.ohne) return; var k = el('button', '', '', g), i = el('img', '', '', k); k.type = 'button'; i.src = 'img/geraete/' + (d.metall || id) + '-metall.webp'; i.alt = ''; i.loading = 'lazy'; el('b', '', d.name, k); el('small', '', o === 'i' && id === 'nose-ring' ? 'Resonator synth' : d.art, k);
      k.addEventListener('click', function () { var an = laeuft(), n = rein(r, o, id); wahlf.close(); if (n && an) n.schalte(true); stand(); });
    });
    if (wahlf.showModal) wahlf.showModal(); else wahlf.setAttribute('open', ''); wahlf.scrollTop = 0;
  }
  id$('j-fertig').addEventListener('click', function () { wahlf.close(); }); wahlf.addEventListener('click', function (o) { if (o.target === wahlf) wahlf.close(); });

  tempo(J.bpm); if (!lies(location.hash)) herde('start'); stand();
  addEventListener('hashchange', function () { var an = laeuft(); if (!lies(location.hash)) herde('start'); if (an) alle(true); stand(); });
  addEventListener('pagehide', function () { alle(false); });
})();
