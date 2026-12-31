/* COPYCOW: Jam-Seite. Mehrere Demos in einem Stall, alle an einer Uhr. Braucht daten.js und geraet.js, läuft vor seite.js. */
(function () {
  'use strict';
  var C = window.COPYCOW, A = C.klang, stall = document.getElementById('stall'), MAX = 8;
  function el(t, k, x, z) { var n = document.createElement(t); if (k) n.className = k; if (x) n.textContent = x; if (z) z.appendChild(n); return n; }
  function id$(i) { return document.getElementById(i); }
  function wahl(a) { return a[Math.floor(Math.random() * a.length)]; }

  /* ---------- Gemeinsame Uhr ---------- */
  /* Fast jede Demo bringt Kick, Snare und Hi-Hat zum Vorführen mit. Im Stall spielt sie nur eine, und zwar die, die dafür da ist */
  var EIGEN = { kick: ['buck-it', 'graze'], snare: ['rump-shot', 'graze', 'electric-cowbell'], hut: ['hay-hat', 'graze', 'electric-cowbell', 'cowa-bongo'] }, erster = {};
  var J = C.jam = {
    bpm: 122, t0: 0, boxen: [],
    darf: function (art, g) {
      if (!art || !g) return true; if (EIGEN[art].indexOf(g.id) >= 0) return true;
      if (J.boxen.some(function (b) { return b.on && EIGEN[art].indexOf(b.id) >= 0; })) return false;
      if (!erster[art] || !erster[art].on || J.boxen.indexOf(erster[art]) < 0) erster[art] = g; return erster[art] === g;
    },
    /* Einstieg immer auf dem nächsten Viertel, Takt und Muster zählen von der gemeinsamen Eins */
    los: function (g) {
      var j = A.ctx.currentTime; if (!J.boxen.some(function (b) { return b.on; })) { J.t0 = j + .1; A.echo.delayTime.value = 3 * 15 / J.bpm; } kanal(g);
      var s = Math.max(0, Math.ceil((j + .05 - J.t0) / g.sek / 4) * 4); g.t0 = J.t0; g.letzt = s - 1; setTimeout(stand, 0); return J.t0 + s * g.sek;
    },
    look: function (l) { J.boxen.forEach(function (g) { g.look(l); }); }
  };
  function kanal(g) { if (g.raus || !A.ctx) return; g.raus = A.ctx.createGain(); g.ec = A.ctx.createGain(); g.raus.connect(A.aus); g.ec.connect(A.echo); laut(g, g.laut); }
  function laut(g, v) { g.laut = v; if (g.raus) [g.raus, g.ec].forEach(function (k) { k.gain.setTargetAtTime(v * v * 1.6, A.ctx.currentTime, .02); }); }
  function summe() { if (A.ctx) A.aus.gain.setTargetAtTime(.6 / Math.sqrt(Math.max(1, J.boxen.length / 1.6)), A.ctx.currentTime, .1); }
  function tempo(b) {
    var neu = 15 / b, alt = 15 / J.bpm, j; J.bpm = b; if (A.ctx) { j = A.ctx.currentTime; J.t0 = j - (j - J.t0) / alt * neu; A.echo.delayTime.setTargetAtTime(3 * neu, j, .05); }
    J.boxen.forEach(function (g) { var u = performance.now() / 1000; g.t0 = g.on ? J.t0 : u - (u - g.t0) / g.sek * neu; g.sek = neu; g.bpm = b; });
    regler.value = b; zahl.textContent = b + ' BPM'; regler.setAttribute('aria-valuetext', b + ' beats per minute');
  }

  /* ---------- Stall ---------- */
  function rein(id, w) {
    if (!C.geraete[id] || C.geraete[id].ohne || J.boxen.length >= MAX) return null;
    var d = C.geraete[id], box = el('div', 'box'), platz = el('div', 'stand', '', box), g = new C.Geraet(platz, id, document.documentElement.dataset.look), f = el('div', 'platte boxfuss', '', box);
    box.style.setProperty('--lack', d.lack); g.box = box; g.laut = .8; g.jd = 1;
    if (w) { w.v.forEach(function (v, i) { if (i < g.v.length && isFinite(v)) g.setz(i, v / 100); }); if (w.tog && !g.m.direkt) { g.tog = true; g.zeig(); } if (isFinite(w.l)) g.laut = w.l / 100; }
    var a = el('a', 'boxname', d.name, f); a.href = id + '.html'; a.title = d.art + '. Manual and download';
    var l = el('label', 'boxlaut', '', f); el('span', '', 'Volume', l); var r = el('input', '', '', l); r.type = 'range'; r.min = 0; r.max = 100; r.value = Math.round(g.laut * 100); r.setAttribute('aria-label', d.name + ' volume'); r.addEventListener('input', function () { laut(g, r.value / 100); merke(); });
    var x = el('button', 'boxweg', '', f); x.type = 'button'; x.setAttribute('aria-label', 'Take ' + d.name + ' out'); x.title = 'Take it out'; x.addEventListener('click', function () { raus(g); });
    J.boxen.push(g); stall.insertBefore(box, leer); kanal(g); return g;
  }
  function raus(g) { var i = J.boxen.indexOf(g); if (i < 0) return; g.weg(); g.box.remove(); J.boxen.splice(i, 1); setTimeout(function () { if (g.raus) { g.raus.disconnect(); g.ec.disconnect(); } }, 1500); stand(); }
  function laeuft() { return J.boxen.some(function (g) { return g.on; }); }
  function alle(an) { J.boxen.forEach(function (g) { g.schalte(an); }); stand(); }
  function stand() {
    var an = laeuft(), n = J.boxen.length; play.classList.toggle('an', an); play.setAttribute('aria-label', an ? 'Stop all' : 'Play all'); pwort.textContent = an ? 'STOP' : 'PLAY'; play.disabled = zufall.disabled = !n;
    stall.classList.toggle('eng', n > 3); leer.hidden = n >= MAX; leer.querySelector('small').textContent = n ? n + ' of ' + MAX + ' stalls taken' : 'The barn is empty'; summe(); merke();
    document.querySelectorAll('.auswahl [data-id]').forEach(function (b) { b.setAttribute('aria-pressed', drin(b.dataset.id)); b.disabled = n >= MAX && !drin(b.dataset.id); });
  }
  function drin(id) { return J.boxen.some(function (g) { return g.id === id; }); }

  /* ---------- Merken: alles steht in der Adresse, deshalb kann man einen Jam als Link verschicken ---------- */
  var mt; function merke() { clearTimeout(mt); mt = setTimeout(function () { history.replaceState(null, '', adresse()); }, 400); }
  function adresse() { return '#' + J.bpm + '/' + J.boxen.map(function (g) { return g.id + ':' + g.v.map(function (v) { return Math.round(v * 100); }).join('.') + ':' + (g.tog && !g.m.direkt ? 1 : 0) + ':' + Math.round(g.laut * 100); }).join('/'); }
  function lies(h) { var t = h.replace(/^#/, '').split('/'), b = parseInt(t[0], 10); if (t.length < 2 || !(b >= 60 && b <= 180)) return false; tempo(b); t.slice(1, MAX + 1).forEach(function (q) { var p = q.split(':'); rein(p[0], p[1] && { v: p[1].split('.').map(Number), tog: p[2] === '1', l: parseInt(p[3], 10) }); }); return J.boxen.length > 0; }

  /* ---------- Fertige Herden ---------- */
  var HERDEN = {
    techno: [128, ['buck-it', 'hay-hat', 'lactic-acid', 'dub-bull']],
    house: [122, ['graze', 'tri-moo', 'cowa-bongo', 'mooseq']],
    dub: [112, ['buck-it', 'dub-bull', 'hay-hat', 'rumi-nate']],
    ambient: [84, ['milky-way', 'herd-again', 'nose-ring', 'cowa-bongo']]
  };
  function herde(n) {
    var an = laeuft(), h = HERDEN[n] || [Math.round(84 + Math.random() * 60), [wahl(['buck-it', 'graze']), wahl(['hay-hat', 'rump-shot', 'electric-cowbell', 'cowa-bongo']), wahl(['lactic-acid', 'tri-moo', 'milky-way', 'moochla', 'mooseq', 'hay-wire']), wahl(['dub-bull', 'mouh-saic', 'herd-again', 'deja-moo', 'cow-lapse', 'pitch-fork', 'rumi-nate', 'filter-farm'])]];
    J.boxen.slice().forEach(raus); tempo(h[0]); h[1].forEach(function (i) { var g = rein(i); if (g && !HERDEN[n]) g.zufall(); }); if (an) alle(true); stand();
  }

  /* ---------- Bedienung ---------- */
  var play = id$('j-play'), pwort = id$('j-wort'), zufall = id$('j-zufall'), regler = id$('j-tempo'), zahl = id$('j-bpm'), link = id$('j-link'), wahlf = id$('j-wahl'), leer = id$('j-leer');
  play.addEventListener('click', function () { alle(!laeuft()); });
  zufall.addEventListener('click', function () { J.boxen.forEach(function (g) { g.zufall(); }); merke(); });
  regler.addEventListener('input', function () { tempo(+regler.value); merke(); });
  link.addEventListener('click', function () {
    history.replaceState(null, '', adresse()); var ok = function (w) { link.textContent = w; setTimeout(function () { link.textContent = 'COPY LINK'; }, 1800); }, kopie = navigator.clipboard && navigator.clipboard.writeText(location.href);
    if (kopie) kopie.then(function () { ok('COPIED'); }, function () { ok('IT IS IN THE ADDRESS BAR'); }); else ok('IT IS IN THE ADDRESS BAR');
  });
  document.querySelectorAll('[data-herde]').forEach(function (b) { b.addEventListener('click', function () { herde(b.dataset.herde); }); });
  ['click', 'pointerup', 'keyup'].forEach(function (n) { stall.addEventListener(n, function () { setTimeout(stand, 0); }); });
  addEventListener('keydown', function (o) { if (o.key === ' ' && !wahlf.open && (o.target === document.body || o.target === stall)) { o.preventDefault(); play.click(); } });

  /* Auswahl: Gruppen und Bilder kommen von der Startseite, neue Plugins sind also von selbst dabei */
  var geholt = false, dabei = {};
  function hole() {
    if (geholt) return; geholt = true; var ziel = id$('j-gruppen');
    fetch('index.html').then(function (x) { if (!x.ok) throw 0; return x.text(); }).then(function (h) {
      new DOMParser().parseFromString(h, 'text/html').querySelectorAll('.weide .gruppe').forEach(function (gr) { gruppe(gr.querySelector('.vo').textContent, [].map.call(gr.querySelectorAll('a.tier'), function (a) { return a.getAttribute('href').replace('.html', ''); })); });
    }).catch(function () { ziel.textContent = ''; gruppe('THE HERD', Object.keys(C.geraete)); }).then(stand);
    function gruppe(name, ids) {
      var b = el('section', '', '', ziel), g; el('h3', 'hand', name, b); g = el('div', 'auswahl', '', b);
      ids.forEach(function (id) {
        var d = C.geraete[id]; if (!d || d.ohne || dabei[id]) return; dabei[id] = 1; var k = el('button', '', '', g), i = el('img', '', '', k); k.type = 'button'; k.dataset.id = id; i.src = 'img/geraete/' + (d.metall || id) + '-metall.webp'; i.alt = ''; i.loading = 'lazy'; el('b', '', d.name, k); el('small', '', d.art, k);
        k.addEventListener('click', function () { var da = J.boxen.filter(function (q) { return q.id === id; })[0]; if (da) raus(da); else { var an = laeuft(), n = rein(id); if (n && an) n.schalte(true); } stand(); });
      });
    }
  }
  function oeffne() { hole(); if (wahlf.showModal) wahlf.showModal(); else wahlf.setAttribute('open', ''); stand(); }
  leer.addEventListener('click', oeffne); id$('j-rein').addEventListener('click', oeffne);
  id$('j-fertig').addEventListener('click', function () { wahlf.close(); }); wahlf.addEventListener('click', function (o) { if (o.target === wahlf) wahlf.close(); });

  tempo(J.bpm); if (!lies(location.hash)) herde('techno'); stand();
  addEventListener('hashchange', function () { var an = laeuft(); J.boxen.slice().forEach(raus); if (!lies(location.hash)) herde('techno'); if (an) alle(true); stand(); });
  addEventListener('pagehide', function () { alle(false); });
})();
