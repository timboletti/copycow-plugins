/* COPYCOW: Jam-Seite. Jede Reihe ist eine Kette: Sequencer, Instrument, bis zu zwei Effekte. Alle Reihen hängen an einer Uhr.
   Der Sequencer spielt das Instrument, die Effekte bearbeiten, was davor kommt. Braucht daten.js und geraet.js, läuft vor seite.js. */
(function () {
  'use strict';
  var C = window.COPYCOW, A = C.klang, stall = document.getElementById('stall'), MAXR = 5;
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
    bpm: 122, t0: 0, get boxen() { return alleB(); },
    darf: function (art, g) { return !art || !g || (EIGEN[art].indexOf(g.id) >= 0) || alleB().length < 2; },
    /* Einstieg immer auf dem nächsten Viertel, Takt und Muster zählen von der gemeinsamen Eins */
    los: function (g) {
      var j = jetzt(); if (!laeuft()) J.t0 = j + .12; verdrahte(); if (g.ort === 's') { g.kommt = true; flaggen(); g.kommt = false; } else flaggen();
      var s = Math.max(0, Math.ceil((j + .05 - J.t0) / g.sek / 4) * 4); g.t0 = J.t0; g.letzt = s - 1; setTimeout(stand, 0); return J.t0 + s * g.sek;
    },
    /* Ein Sequencer gibt seine Note an das Instrument ab. Selbst klingt er im Stall nie, auch nicht ohne Instrument */
    spiele: function (g, art, t, a, dauer, v) {
      var i = g.ort === 's' && g.reihe && g.reihe.i, ok, wer; if (!i) return false; wer = A.wer; A.wer = i;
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

  /* ---------- Reihen und Boxen ---------- */
  function neueReihe() {
    if (reihen.length >= MAXR) return null; var r = { e: el('section', 'reihe'), sp: {} };
    ['s', 'i', 'f'].forEach(function (o) { var s = el('div', 'spalte ' + o, '', r.e); el('h2', 'hand', PLATZ[o].n, s); r.sp[o] = s; if (o === 'f') r.sp.z = s; });
    ORTE.forEach(function (o) { var b = el('button', 'hand frei', PLATZ[o].add, r.sp[o]); b.type = 'button'; if (PLATZ[o].satz) el('small', '', PLATZ[o].satz, b); b.addEventListener('click', function () { oeffne(r, o); }); r['b' + o] = b; });
    var x = r.x = el('button', 'jk hand rweg', 'REMOVE THIS ROW', r.e); x.type = 'button'; x.addEventListener('click', function () { reiheWeg(r); if (!reihen.length) neueReihe(); stand(); });
    stall.appendChild(r.e); reihen.push(r); return r;
  }
  function reiheWeg(r) { ORTE.forEach(function (o) { raus(r, o); }); r.e.remove(); reihen.splice(reihen.indexOf(r), 1); setTimeout(function () { if (r.mix) { r.mix.disconnect(); r.echo.disconnect(); } }, 400); }
  function rein(r, o, id, w) {
    if (PLATZ[o].liste.indexOf(id) < 0 || !C.geraete[id] || C.geraete[id].ohne) return null; if (r[o]) raus(r, o);
    var d = C.geraete[id], box = el('div', 'box'), platz = el('div', 'stand', '', box), g = new C.Geraet(platz, id, document.documentElement.dataset.look), f = el('div', 'platte boxfuss', '', box);
    box.style.setProperty('--lack', d.lack); g.box = box; g.laut = o === 'f' || o === 'z' ? 1 : .8; g.ort = o; g.reihe = r; g.kop = false;
    if (w) { w.v.forEach(function (v, i) { if (i < g.v.length && isFinite(v)) g.setz(i, v / 100); }); if (w.tog && !g.m.direkt) { g.tog = true; g.zeig(); } if (isFinite(w.l)) g.laut = Math.max(0, Math.min(1, w.l / 100)); if (w.s && g.m.sparsam) { g.m.sparsam(); g.sparsam = true; } }
    var neu = g.m.neu; g.m.neu = function () { g.sparsam = false; neu.call(g.m); };
    var a = el('a', 'boxname', d.name, f); a.href = id + '.html'; a.title = d.art + '. Manual and download';
    if (o !== 's') { var l = el('label', 'boxlaut', '', f), q = el('input', '', '', l); q.type = 'range'; q.min = 0; q.max = 100; q.value = Math.round(g.laut * 100); q.title = fx(g) ? 'Dry / wet' : 'Volume'; q.setAttribute('aria-label', d.name + (fx(g) ? ' dry wet' : ' volume')); if (fx(g)) { l.classList.add('nass'); el('small', '', 'dry', l); el('small', '', 'wet', l); } else el('small', '', 'volume', l); q.addEventListener('input', function () { laut(g, q.value / 100); merke(); }); } else el('span', 'boxlaut', DREHT.indexOf(id) < 0 ? 'plays the notes' : 'turns the knobs', f);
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
    mehr.disabled = reihen.length >= MAXR; pegeln(); merke();
  }

  /* ---------- Merken: alles steht in der Adresse, deshalb kann man einen Jam als Link verschicken ---------- */
  var mt; function merke() { clearTimeout(mt); mt = setTimeout(function () { history.replaceState(null, '', adresse()); }, 400); }
  function adresse() { return '#' + J.bpm + reihen.map(function (r) { return '!' + ORTE.filter(function (o) { return r[o]; }).map(function (o) { var g = r[o]; return o + ':' + g.id + ':' + g.v.map(function (v) { return Math.round(v * 100); }).join('.') + ':' + (g.tog && !g.m.direkt ? 1 : 0) + ':' + Math.round(g.laut * 100) + (g.sparsam ? ':1' : ''); }).join('/'); }).join(''); }
  function lies(h) {
    var t = h.replace(/^#/, '').split('!'), b = parseInt(t[0], 10); if (t.length < 2 || !(b >= 60 && b <= 180)) return false; leere(); tempo(b);
    t.slice(1, MAXR + 1).forEach(function (z) { var r = neueReihe(); z.split('/').forEach(function (q) { var o = q[0], b = box(q.slice(2)); if (PLATZ[o]) rein(r, o, b.id, b.w); }); if (r.z && !r.f) rueckt(r); }); return alleB().length > 0;
  }
  function leere() { reihen.slice().forEach(reiheWeg); }

  /* ---------- Fertige Herden ----------
     Je Reihe Sequencer, Instrument, Effekt, zweiter Effekt. Eine Box ist id:Regler:Schalter:Lautstärke:sparsam.
     Der Anfang ist mit Absicht leer und leise, den Rest stellt man selbst dazu. */
  var KICK = 'buck-it:45.45.32.12:0:76', HATS = 'hay-hat:14.12.45.14:0:84:1', CLAP = 'rump-shot:85.0.0.22:0:90:1', RAUM = 'rumi-nate:35.22.25.30:0:100';
  var SYNTHS = ['moochla:42.24.34.8:0:50:1', 'lactic-acid:26.42.34.30:0:52:1'];
  var HERDEN = {
    start: function () { return [122, ['', KICK], ['', HATS, RAUM], ['', CLAP], ['', wahl(SYNTHS)]]; },
    techno: function () { return [128, ['', KICK, 'fat-cow:22.50.62.45:0:60'], ['', HATS, RAUM], ['', CLAP], ['', SYNTHS[1], 'herd-again:45.65.25.50:0:100']]; },
    house: function () { return [122, ['', KICK], ['', HATS], ['', CLAP, RAUM], ['mooseq:50.35.55.20:0:80', 'tri-moo:55.50.30.42:0:66']]; },
    dub: function () { return [112, ['', KICK], ['', HATS], ['', 'nose-ring:15.40.55.50:0:58', 'dub-bull:50.45.52.20:0:100']]; },
    ambient: function () { return [84, ['', 'milky-way:35.30.60.30:0:66', 'rumi-nate:50.60.40.45:0:100'], ['hay-wire:30.60.25.10:0:80', 'nose-ring:12.35.40.45:0:56', 'deja-moo:55.35.40.30:0:100']]; },
    /* Immer dasselbe Gerippe, nur Synth, Effekt und Reglerstellungen wechseln */
    zufall: function () {
      return [Math.round(108 + Math.random() * 22), ['', KICK, wahl(['', '', 'fat-cow:22.50.62.45:0:60'])], ['', HATS, wahl(['', RAUM, 'herd-again:30.45.20.50:0:100'])], ['', wahl([CLAP, CLAP, 'cowa-bongo:50.35.38.15:0:52'])],
        [wahl(['', '', 'mooseq:50.35.50.20:0:80', 'hay-wire:50.35.25.10:0:80']), wahl(SYNTHS.concat(['tri-moo:55.45.30.40:0:60', 'nose-ring:15.40.55.50:0:58'])), wahl(['', 'dub-bull:50.45.45.20:0:100', 'deja-moo:45.30.35.30:0:100', RAUM, 'cow-rus:45.25.70.50:0:100'])]];
    }
  };
  function box(q) { var p = q.split(':'); return { id: p[0], w: p[1] && { v: p[1].split('.').map(Number), tog: p[2] === '1', l: parseInt(p[3], 10), s: p[4] === '1' } }; }
  function herde(n) {
    var an = laeuft(), h = HERDEN[n](); leere(); tempo(h[0]);
    h.slice(1).forEach(function (z) { var r = neueReihe(); z.forEach(function (q, i) { if (!q) return; var b = box(q), g; if (n === 'zufall') b.w.v = b.w.v.map(function (v) { return v ? Math.max(3, Math.min(95, Math.round(v + (Math.random() - .5) * 18))) : 0; }); g = rein(r, ORTE[i], b.id, b.w); if (n === 'zufall' && g && g.ort === 's') g.m.neu(); }); });
    if (an) alle(true); stand();
  }

  /* ---------- Bedienung ---------- */
  var play = id$('j-play'), pwort = id$('j-wort'), zufall = id$('j-zufall'), regler = id$('j-tempo'), zahl = id$('j-bpm'), link = id$('j-link'), wahlf = id$('j-wahl'), mehr = id$('j-rein');
  play.addEventListener('click', function () { alle(!laeuft()); });
  zufall.addEventListener('click', function () { alleB().forEach(function (g) { g.zufall(); }); merke(); });
  regler.addEventListener('input', function () { tempo(+regler.value); merke(); });
  mehr.addEventListener('click', function () { var r = neueReihe(); stand(); if (r) r.e.scrollIntoView({ block: 'center', behavior: matchMedia('(prefers-reduced-motion: reduce)').matches ? 'auto' : 'smooth' }); });
  link.addEventListener('click', function () {
    history.replaceState(null, '', adresse()); var ok = function (w) { link.textContent = w; setTimeout(function () { link.textContent = 'COPY LINK'; }, 1800); }, kopie = navigator.clipboard && navigator.clipboard.writeText(location.href);
    if (kopie) kopie.then(function () { ok('COPIED'); }, function () { ok('IT IS IN THE ADDRESS BAR'); }); else ok('IT IS IN THE ADDRESS BAR');
  });
  document.querySelectorAll('[data-herde]').forEach(function (b) { b.addEventListener('click', function () { herde(b.dataset.herde); }); });
  ['click', 'pointerup', 'keyup'].forEach(function (n) { stall.addEventListener(n, function () { setTimeout(stand, 0); }); });
  addEventListener('keydown', function (o) { if (o.key === ' ' && !wahlf.open && o.target === document.body) { o.preventDefault(); play.click(); } });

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
