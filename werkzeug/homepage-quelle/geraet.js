/* COPYCOW: spielbare Geräte im Browser. Nachbau zum Anfassen, nicht der Klang der echten Plugins.
   Namen, Farben und Regler stehen in js/daten.js. */
(function () {
  'use strict';
  var D = window.COPYCOW, TAU = Math.PI * 2;
  var F = { bg: '#08061a', grid: '#3b2f78', nul: '#7a5cff', mint: '#7dffe6', rosa: '#ff6ba6', pink: '#ff3d8b', gelb: '#ffe45c', v1: '#33205f', v2: '#5b2f9c' };
  var LOOKS = ['metall', 'holz', 'fell'];
  var ruhig = window.matchMedia && matchMedia('(prefers-reduced-motion: reduce)').matches;
  function kl(v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
  function rnd(a, b) { return a + Math.random() * (b - a); }
  function wahl(a) { return a[Math.floor(Math.random() * a.length)]; }
  function idx(v, n) { return Math.min(n - 1, Math.floor(v * n)); }
  function pz(v) { return Math.round(v * 100) + '%'; }
  function mod(a, n) { return ((a % n) + n) % n; }
  /* Im Jam rastet jeder Ton auf Moll ein, damit alles zusammenpasst, auch nach RANDOM. ton verschiebt von a aus, frei schaltet es ab */
  var MOLL = [0, 0, 2, 2, 4, 5, 5, 7, 7, 9, 9, 11];
  function hz(m) { if (D.jam && !D.jam.frei) { m = Math.round(m); var q = ((m % 12) + 12) % 12; m += MOLL[q] - q + D.jam.ton; } return 440 * Math.pow(2, (m - 69) / 12); }
  var N1 = ['MICROWAVED', 'SLEEPY', 'TURBO', 'SOGGY', 'HOLY', 'DRUNKEN', 'ELECTRIC', 'WOBBLY', 'SECRET', 'GRUMPY', 'COSMIC', 'BUTTERED'],
      N2 = ['SPAGHETTI', 'UDDER', 'TRACTOR', 'HAYSTACK', 'CHEESE', 'PASTURE', 'MILKMAN', 'BARN', 'TURNIP', 'GRAVY', 'CLOVER', 'HOOF'],
      N3 = ['HOTEL', 'DISCO', 'PARADE', 'INCIDENT', 'ENGINE', 'LULLABY', 'PANIC', 'SAUNA', 'CLUB', 'THEORY', 'RODEO', 'TELEGRAM'];

  /* ---------- Klang ---------- */
  var A = {
    ctx: null,
    start: function () {
      if (!A.ctx) {
        var K = window.AudioContext || window.webkitAudioContext; if (!K) return null;
        var c = A.ctx = new K(), n = c.sampleRate, i, d;
        A.aus = c.createGain(); A.aus.gain.value = .55;
        var k = c.createDynamicsCompressor(); k.threshold.value = -14; k.ratio.value = 5;
        A.aus.connect(k); k.connect(c.destination); A.ende = k;
        A.echo = c.createDelay(1); A.echo.delayTime.value = .36; var fb = c.createGain(); fb.gain.value = .38; var tp = c.createBiquadFilter(); tp.frequency.value = 2400;
        var en = c.createGain(); en.gain.value = .32; A.echo.connect(tp); tp.connect(fb); fb.connect(A.echo); tp.connect(en); en.connect(A.aus);
        A.noise = c.createBuffer(1, n, n); d = A.noise.getChannelData(0); for (i = 0; i < n; i++) d[i] = Math.random() * 2 - 1;
        /* kleine Melodie als Futter für MOUH-SAIC */
        A.loop = c.createBuffer(1, n * 4, n); d = A.loop.getChannelData(0);
        [57, 64, 69, 72, 76, 71, 67, 60].forEach(function (m, j) {
          var f = hz(m), s = Math.floor(j * n / 2);
          for (i = 0; i < n * .5; i++) { var t = i / n, e = Math.min(1, t * 200) * Math.exp(-t * 5); d[s + i] += e * .3 * (Math.sin(TAU * f * t) + .5 * Math.sin(TAU * f * 2 * t) * Math.exp(-t * 6) + .3 * Math.sin(TAU * f * 3.01 * t) * Math.exp(-t * 12)); }
        });
      }
      if (A.ctx.state !== 'running') A.ctx.resume(); return A.ctx;
    },
    /* Safari gibt den Ton oft erst beim Loslassen frei, deshalb warten statt verschlucken */
    bereit: function (fn) { var c = A.start(); if (!c) return; if (c.state === 'running') { fn(); return; } c.resume().then(function () { fn(); }); },
    kick: function (t, v, z) { if (A.wer && A.wer.kop) return; if (D.jam && !D.jam.darf('kick', A.wer)) return; var c = A.ctx, o = c.createOscillator(), g = c.createGain(); o.frequency.setValueAtTime(170, t); o.frequency.exponentialRampToValueAtTime(46, t + .09); g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.001, t + .32); o.connect(g); g.connect(z); o.start(t); o.stop(t + .34); },
    rausch: function (t, v, dauer, art, f, z, q) { if (A.wer && A.wer.kop) return; if (D.jam && !D.jam.darf(art === 'highpass' && f >= 7500 ? 'hut' : art === 'bandpass' && f === 1900 ? 'snare' : '', A.wer)) return; var c = A.ctx, s = c.createBufferSource(), b = c.createBiquadFilter(), g = c.createGain(); s.buffer = A.noise; s.loop = true; b.type = art; b.frequency.value = f; b.Q.value = q || .7; g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.001, t + dauer); s.connect(b); b.connect(g); g.connect(z); s.start(t, Math.random() * .8); s.stop(t + dauer + .02); },
    ton: function (t, f, dauer, o) {
      if (A.wer && A.wer.kop) return;
      var c = A.ctx, s = c.createOscillator(), b = c.createBiquadFilter(), g = c.createGain(); s.type = o.typ || 'sawtooth'; s.frequency.value = f;
      b.frequency.setValueAtTime(o.cut || 2500, t); if (o.zu) b.frequency.exponentialRampToValueAtTime(o.zu, t + dauer);
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(o.v || .2, t + .004); g.gain.setValueAtTime(o.v || .2, t + Math.max(.005, dauer - .03)); g.gain.exponentialRampToValueAtTime(.001, t + dauer + .06);
      s.connect(b); b.connect(g); g.connect(o.z); if (o.echo) g.connect(A.wer && A.wer.ec || A.echo); s.start(t); s.stop(t + dauer + .08);
    },
    flaeche: function (noten, cut, z, det) { if (A.wer && A.wer.kop) return { os: [], g: { gain: { value: 0 } }, aus: function () {} }; var c = A.ctx, b = c.createBiquadFilter(), g = c.createGain(), os = []; b.frequency.value = cut; b.Q.value = .8; g.gain.value = .5 / noten.length; noten.forEach(function (m, i) { [-(det || 5), det || 5].forEach(function (d) { var o = c.createOscillator(); o.type = 'sawtooth'; o.frequency.value = hz(m); o.detune.value = d + i; o.connect(b); o.start(); os.push(o); }); }); b.connect(g); g.connect(z); return { os: os, g: g, aus: function () { os.forEach(function (o) { try { o.stop(); } catch (e) {} }); } }; }
  };

  ['mousedown', 'mouseup', 'touchend', 'click', 'keydown'].forEach(function (n) { addEventListener(n, function () { if (A.ctx && A.ctx.state !== 'running' && !document.hidden) A.ctx.resume(); }, true); });

  /* ---------- Zeichnen ---------- */
  function linie(x, pts, farbe, dick) { x.beginPath(); pts.forEach(function (p, i) { i ? x.lineTo(p[0], p[1]) : x.moveTo(p[0], p[1]); }); x.strokeStyle = farbe || '#2df5d0'; x.lineJoin = 'round'; x.globalAlpha = .25; x.lineWidth = (dick || 3) + 5; x.stroke(); x.globalAlpha = 1; x.strokeStyle = farbe || F.mint; x.lineWidth = dick || 3; x.stroke(); }
  function txt(x, s, px, py, farbe, gr, wo) { x.font = (gr || 24) + 'px Display'; x.textAlign = wo || 'left'; x.fillStyle = farbe; x.fillText(s, px, py); return x.measureText(s).width; }
  function nadel(x, px, h, y0) { x.fillStyle = F.pink; x.globalAlpha = .3; x.fillRect(px - 4, y0 || 0, 9, h); x.globalAlpha = 1; x.fillRect(px - 1.5, y0 || 0, 3, h); }

  /* ---------- Die Modelle ----------
     neu()      Muster würfeln        werte()  Anzeige im Display
     an(z)      Dauerklang aufbauen   schritt(n,t)  ein 16tel; t = null heißt: nur Bild
     bild(x,p)  Display zeichnen      pegel()  0..1 für die LEDs                       */
  var M = {};
  var akk = [45, 52, 57, 60, 64];

  M['pitch-fork'] = function (g) {
    var c = [0, .18, .35, .8, .55, .1, -.25, -.62, -.35, 0, .62, .62, -.45, -.45, .3, .9], wand;
    var zyk = [64, 32, 16, 8], zn = ['4 BARS', '2 BARS', '1 BAR', '1/2'];
    function k(ph) { ph = mod(ph, 16); var i = Math.floor(ph), f = ph - i, s = Math.max(.02, g.ev(2)), u = kl((f - (1 - s)) / s); u = u * u * (3 - 2 * u); return c[i] + (c[(i + 1) % 16] - c[i]) * u; }
    function ph(p) { return p / zyk[idx(g.ev(1), 4)] * 16 * (g.tog ? 1.13 : 1); }
    return {
      lage: function (x) { if (x) { c = x[0]; } return [c]; }, neu: function () { var l = 0; c = c.map(function () { l = Math.random() < .3 ? l : Math.round(rnd(-7, 7)) / 7; return l; }); },
      werte: function () { return [['PITCH', '±' + Math.round(g.ev(0) * 12) + ' st'], ['RATE', zn[idx(g.ev(1), 4)]], ['SMOOTH', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var t = A.ctx.createGain(), w = A.ctx.createGain(); t.connect(z); w.connect(z); this.t = t; this.w = w; this.a = A.flaeche(akk, 1500, t); this.b = A.flaeche(akk, 1900, w); },
      aus: function () { if (this.a) { this.a.aus(); this.b.aus(); } },
      schritt: function (n, t) { if (t === null) return; if (n % 4 === 0) A.kick(t, .55, g.z); if (n % 4 === 2) A.rausch(t, .1, .05, 'highpass', 8000, g.z); var m = g.ev(3); this.t.gain.setTargetAtTime(1 - m, t, .02); this.w.gain.setTargetAtTime(m, t, .02); for (var q = 0; q < 4; q++) { var ce = k(ph(n + q / 4)) * Math.round(g.ev(0) * 12) * 100; if (g.kop && this.ps) this.ps.cent(ce, t + q * g.sek / 4, .006); this.b.os.forEach(function (o, i) { o.detune.setTargetAtTime(ce + (i % 2 ? 6 : -6), t + q * g.sek / 4, .006); }); } },
      bild: function (x, p, W, H) {
        var m = 122, h = 78, i, a = mod(ph(p), 16), br = W / 16, s = [];
        for (i = 0; i < 16; i++) { x.fillStyle = Math.floor(a) === i ? 'rgba(255,61,139,.6)' : 'rgba(91,47,156,.62)'; x.fillRect(i * br + 4, Math.min(m, m - c[i] * h), br - 8, Math.abs(c[i] * h)); }
        x.setLineDash([6, 5]); x.strokeStyle = F.nul; x.lineWidth = 1; x.beginPath(); x.moveTo(0, m); x.lineTo(W, m); x.stroke(); x.setLineDash([]);
        for (i = 0; i <= W; i += 4) s.push([i, m - k(i / br) * h]); linie(x, s); nadel(x, a * br, H); x.fillStyle = F.gelb; x.fillRect(a * br - 7, m - k(a) * h - 7, 14, 14);
      },
      pegel: function (p) { return Math.abs(k(ph(p))) * g.ev(0) * 1.3 + .05; },
      tipp: function (x, y) { c[idx(x, 16)] = Math.max(-1, Math.min(1, (122 / 220 - y) / (78 / 220))); }
    };
  };

  M['pump-house'] = function (g) {
    var zyk = [8, 4, 2, 1], zn = ['1/2', '1/4', '1/8', '1/16'];
    function q(p) { return mod(p / (zyk[idx(g.ev(1), 4)] * (g.tog ? 1.09 : 1)) - g.ev(3), 1); }
    function v(p) { return 1 - g.ev(0) * Math.pow(1 - q(p), .4 + g.ev(2) * 4); }
    return {
      neu: function () { g.setz(1, rnd(.05, .8)); g.setz(2, Math.random()); g.setz(3, wahl([0, 0, .25, .5])); g.setz(0, rnd(.5, 1)); },
      werte: function () { return [['RATE', zn[idx(g.ev(1), 4)]], ['AMOUNT', '-' + Math.round(g.ev(0) * 36) + ' dB'], ['SHAPE', pz(g.ev(2))], ['OFFSET', pz(g.ev(3))]]; },
      an: function (z) { this.g = A.ctx.createGain(); this.g.connect(z); this.a = A.flaeche([33, 45, 57, 60, 64, 71], 1700, this.g, 8); this.a.g.gain.value = .16; },
      aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) { if (t === null) return; if (n % 4 === 0) A.kick(t, .7, g.z); if (n % 4 === 2) A.rausch(t, .12, .06, 'highpass', 8000, g.z); for (var i = 0; i < 8; i++) this.g.gain.setTargetAtTime(v(n + i / 8), t + i * g.sek / 8, .004); },
      bild: function (x, p, W, H) { var s = [], i, a = mod(p, 16) / 16 * W; for (i = 0; i <= W; i += 2) s.push([i, 200 - v(i / W * 16) * 150]); x.fillStyle = 'rgba(91,47,156,.45)'; x.beginPath(); x.moveTo(0, 50); s.forEach(function (e) { x.lineTo(e[0], e[1]); }); x.lineTo(W, 50); x.fill(); linie(x, s); nadel(x, a, H); x.fillStyle = F.gelb; x.fillRect(a - 7, 200 - v(mod(p, 16)) * 150 - 7, 14, 14); },
      pegel: function (p) { return 1 - v(mod(p, 16)); }
    };
  };

  M['mouhve-over'] = function (g) {
    var zuletzt = -9, kicks = [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0];
    function at() { return .002 + g.ev(1) * .08; } function re() { return .04 + g.ev(2) * .5; }
    function h(p) { var s = (p - zuletzt) * g.sek; if (s < 0) return 0; return s < at() ? s / at() : Math.exp(-(s - at()) / re() * 2.2); }
    return {
      lage: function (x) { if (x) { kicks = x[0]; } return [kicks]; }, neu: function () { kicks = kicks.map(function (_, i) { return i === 0 || Math.random() < (i % 4 ? .16 : .7) ? 1 : 0; }); },
      werte: function () { return [['DUCK', '-' + Math.round(g.ev(0) * 24) + ' dB'], ['ATTACK', Math.round(at() * 1000) + ' ms'], ['RELEASE', Math.round(re() * 1000) + ' ms'], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, a = this.f1 = c.createBiquadFilter(), b = this.f2 = c.createBiquadFilter(), s = this.solo = c.createGain(); a.type = 'lowshelf'; a.frequency.value = 220; b.type = 'peaking'; b.frequency.value = 700; b.Q.value = .8; a.connect(b); b.connect(s); s.connect(z); this.a = A.flaeche([33, 40, 45, 57, 64], 1300, a); this.a.g.gain.value = .2; },
      aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) { var j = kicks[mod(n, 16)]; if (j) zuletzt = n; if (t === null) return; if (n % 4 === 2) A.rausch(t, .09, .05, 'highpass', 8000, g.z); if (!g.tog || g.b0) { this.solo.gain.cancelScheduledValues(t); this.solo.gain.setTargetAtTime(g.b0 ? 0 : 1, t, .01); } if (j) { A.kick(t, .75, g.z); var d = -g.ev(0) * 24 * g.ev(3); if (g.tog) { var sg = this.solo.gain; sg.setTargetAtTime(g.b0 ? 0 : 1 - g.ev(0) * .9 * g.ev(3), t, at() / 3); sg.setTargetAtTime(g.b0 ? 0 : 1, t + at() + .03, re() / 2.2); } [this.f1, this.f2].forEach(function (f, i) { f.gain.cancelScheduledValues(t); f.gain.setTargetAtTime(i ? d * .6 : d, t, at() / 3); f.gain.setTargetAtTime(0, t + at() + .03, re() / 2.2); }); } },
      bild: function (x, p, W, H) { var e = h(p) * g.ev(0) * g.ev(3), s = [], i; for (i = 0; i <= W; i += 4) { var u = i / W; s.push([i, 58 + e * 150 * (g.tog ? .9 : Math.exp(-Math.pow((u - .3) / .13, 2)) + .5 * Math.exp(-Math.pow((u - .72) / .09, 2)))]); }
        for (i = 0; i < 55; i++) { var b = i / 55, hh = (Math.exp(-Math.pow((b - .3) / .2, 2)) * 90 + 40 * Math.exp(-Math.pow((b - .7) / .2, 2)) + 14) * (.75 + .25 * Math.sin(p * 1.7 + i * 1.9)); x.fillStyle = 'rgba(255,61,139,' + (.18 + h(p) * .4) + ')'; x.fillRect(i * 16 + 2, H - hh * (.35 + h(p) * .75), 12, hh); }
        x.fillStyle = 'rgba(91,47,156,.75)'; x.beginPath(); x.moveTo(0, 0); s.forEach(function (q) { x.lineTo(q[0], q[1]); }); x.lineTo(W, 0); x.fill(); linie(x, s); },
      pegel: function (p) { return h(p) * g.ev(0) * 1.1; }
    };
  };

  M['mouh-saic'] = function (g) {
    var gr = [], kopf = 0, ton = [1, 1, 1.5, 2, .5];
    return {
      lage: function (x) { if (x) { ton = x[0]; } return [ton]; }, neu: function () { ton = [wahl([[1, 1, 1.5, 2, .5], [1, 1.335, 2, .75, 1], [.5, .5, .25, 1, 2], [1, 2, 3, 4, 1.5], [1, 1.02, .98, 1, 2]])][0]; g.setz(0, Math.random()); g.setz(1, rnd(.3, 1)); g.setz(2, Math.random()); g.setz(3, Math.random()); },
      werte: function () { return [['GRAINS', String(gr.length)], ['SIZE', Math.round(20 + g.ev(0) * 380) + ' ms'], ['SHAPE', pz(g.ev(2))], ['TIME', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        if (g.kop && g.bd) g.bd.halt(g.tog); if (!g.tog) kopf = mod(kopf + .5 / 4 * .5, 4); var z = 1 + Math.round(g.ev(1) * 6), i; gr = gr.filter(function (q) { return n - q.p < 15; });
        for (i = 0; i < z; i++) { var ver = Math.random(), l = .02 + g.ev(0) * .38, r = wahl(ton); gr.push({ p: n + ver, l: l / g.sek, y: kl(.5 + Math.log2(r) * .22 + rnd(-.2, .2)), h: Math.random() < .2 }); if (t !== null) korn(t + ver * g.sek, l, r); }
        if (t !== null && n % 8 === 0) A.kick(t, .4, g.z);
      },
      bild: function (x, p, W, H) { gr.forEach(function (q) { var a = (p - q.p) / 16; if (a < 0) return; x.globalAlpha = 1 - a; x.fillStyle = q.h || a < .02 ? F.pink : F.v2; x.fillRect(W - a * W * 1.02 - q.l / 16 * W, 50 + (1 - q.y) * 145, Math.max(8, q.l / 16 * W), 9); }); x.globalAlpha = 1; if (g.tog) txt(x, 'FROZEN', W / 2, 205, F.gelb, 26, 'center'); },
      pegel: function () { return g.ev(1) * .8 + .1 * Math.sin(Date.now() / 90) + .1; }
    };
    function korn(t, l, r) { if (g.kop) { if (g.bd) g.bd.spiel({ t: t, o: .03 + Math.random() * g.ev(3) * 1.8 + Math.max(0, l * (r - 1)), d: l, r: r, g: .5, p: rnd(-.7, .7), a: l * (.02 + .96 * g.ev(2)), z: l * (.98 - .96 * g.ev(2)) }); return; } var c = A.ctx, s = c.createBufferSource(), e = c.createGain(), o = mod(kopf + rnd(-1, 1) * g.ev(3) * 1.8, 3.4), sp = .02 + .96 * g.ev(2); s.buffer = A.loop; s.playbackRate.value = r; e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(.42, t + l * sp); e.gain.linearRampToValueAtTime(0, t + l); s.connect(e); e.connect(g.z); e.connect(g.ec || A.echo); s.start(t, o, l * r + .05); s.stop(t + l + .02); }
  };

  M['electric-cowbell'] = function (g) {
    var h = [-9, -9], jetzt = [0, 0], a = [1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0], b = [0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1], ver = [1, 1.52];
    function f(k) { return 55 * Math.pow(2, g.ev(0) * 4) * ver[k]; } function de() { return .06 + g.ev(2) * g.ev(2) * 1.4; }
    function schlag(k, t) {
      jetzt[k] = Date.now(); if (t === null) return; var c = A.ctx, d = de(), sw = Math.pow(2, g.ev(1) * 4 * (k ? -1 : 1) * .8), w = g.ev(3), e = c.createGain(); e.gain.setValueAtTime(.6, t); e.gain.exponentialRampToValueAtTime(.001, t + d); e.connect(g.z || g.raus || A.aus); e.connect(g.ec || A.echo);
      [['triangle', 1, 1], ['square', 1 + w * 1.48, w * .5]].forEach(function (q) { var o = c.createOscillator(), v = c.createGain(); o.type = q[0]; v.gain.value = q[2]; o.frequency.setValueAtTime(Math.min(9000, f(k) * q[1] * Math.max(sw, 1 / 6)), t); o.frequency.exponentialRampToValueAtTime(f(k) * q[1], t + d * .55); o.connect(v); v.connect(e); o.start(t); o.stop(t + d + .02); });
    }
    return {
      direkt: true,
      schlag: function (t, l) { if (l < 3) return false; schlag(l === 4 ? 0 : 1, t); return true; }, note: function (t, m) { schlag(mod(m, 2), t); },
      taste: function (k) { jetzt[k] = Date.now(); A.bereit(function () { schlag(k, A.ctx.currentTime + .01); }); },
      lage: function (x) { if (x) { a = x[0]; b = x[1]; ver = x[2]; } return [a, b, ver]; }, neu: function () { g.setz(0, Math.random()); g.setz(1, Math.random()); g.setz(2, rnd(.15, .8)); g.setz(3, Math.random()); a = a.map(function () { return Math.random() < .4 ? 1 : 0; }); b = b.map(function () { return Math.random() < .35 ? 1 : 0; }); ver[1] = wahl([1.52, 2, .75, 1.26, 3.1]); },
      werte: function () { return [['TUNE', Math.round(f(0)) + ' Hz'], ['SWEEP', pz(g.ev(1))], ['DECAY', Math.round(de() * 1000) + ' ms'], ['WIDTH', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) { var i = mod(n, 16); if (t === null) { if (i === 0) jetzt[0] = Date.now(); if (i === 8) jetzt[1] = Date.now(); return; } if (a[i] && !g.seq) schlag(0, t); if (b[i] && !g.seq) schlag(1, t); if (i % 4 === 2) A.rausch(t, .07, .04, 'highpass', 8500, g.z); },
      bild: function (x, p, W, H) { [0, 1].forEach(function (k) { var s = [], i, o = k * W / 2 + 10, br = W / 2 - 20, alt = (Date.now() - jetzt[k]) / 1000, le = Math.exp(-alt / (de() + .15) * 1.4); for (i = 0; i <= br; i += 1.5) { var u = i / br, ph = (6 + g.ev(0) * 34) * ver[k] * (u + g.ev(1) * (k ? -.35 : 1.4) * (1 - Math.exp(-u * 5)) / 5), y = Math.sin(TAU * ph); y = y + g.ev(3) * .5 * Math.sign(Math.sin(TAU * ph * 2.48)); s.push([o + i, 124 + y * 58 * Math.exp(-u * (5.5 - g.ev(2) * 4.5)) * (.25 + .75 * le)]); } linie(x, s, null, 2.4); txt(x, 'CH' + (k + 1), o + br - 6, 208, F.rosa, 22, 'right'); }); nadel(x, W / 2, H); },
      pegel: function () { return Math.exp(-(Date.now() - Math.max(jetzt[0], jetzt[1])) / 1000 / (de() + .1)); }
    };
  };

  M['filter-farm'] = function (g) {
    var c = [.5, .8, .3, .95, .6, .2, .7, .45, .9, .55, .25, .75, .5, .85, .35, .65], stumm = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], an = 0, w = [2, 1, .5], wn = ['1/8', '1/16', '1/32'], bass = [33, 33, 45, 33, 36, 33, 43, 40];
    function fr(i) { return 90 * Math.pow(2, g.ev(0) * 3.6 + c[i] * 4); }
    function vor() { an = g.tog ? mod(an + wahl([-2, -1, 1, 1, 2, 3]), 16) : (an + 1) % 16; }
    return {
      lage: function (x) { if (x) { c = x[0]; stumm = x[1]; } return [c, stumm]; }, neu: function () { c = c.map(function () { return rnd(.08, 1); }); g.setz(0, rnd(.15, .7)); g.setz(1, rnd(.2, .95)); },
      werte: function () { return [['STEP', ('0' + (an + 1)).slice(-2) + '/16'], ['CUTOFF', (fr(an) / 1000).toFixed(1) + ' kHz'], ['RESO', pz(g.ev(1))], ['RATE', wn[idx(g.ev(2), 3)]], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var k = A.ctx, f = this.f = k.createBiquadFilter(), t = this.t = k.createGain(), n = this.n = k.createGain(), e = this.e = k.createGain(); e.connect(f); e.connect(t); f.connect(n); n.connect(z); t.connect(z); this.a = A.flaeche([45, 57, 60, 64, 67], 6000, e, 9); this.a.g.gain.value = .11; },
      aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) {
        var r = w[idx(g.ev(2), 3)], q; if (r === 2 && n % 2) q = 0; else q = r === .5 ? 2 : 1;
        for (var i = 0; i < q; i++) { vor(); if (t !== null) { var zt = t + i * g.sek / 2; this.f.Q.setTargetAtTime(1 + g.ev(1) * 17, zt, .01); this.f.frequency.setTargetAtTime(Math.min(12000, fr(an)), zt, .008); this.n.gain.setTargetAtTime(stumm[an] ? 0 : g.ev(3) * .8, zt, .004); this.t.gain.setTargetAtTime(1 - g.ev(3), zt, .01); } }
        if (t !== null) { if (n % 4 === 0) A.kick(t, .65, g.z); if (n % 2 === 0) A.ton(t, hz(bass[mod(n / 2, 8)]), .12, { v: .3, cut: 900, z: this.e }); if (n % 4 === 2) A.rausch(t, .1, .05, 'highpass', 8000, g.z); }
      },
      bild: function (x, p, W, H) { var br = W / 16; c.forEach(function (v, i) { var h = v * 150; var l = i * br + 5, b = br - 10, u = H - 12, o = u - 164, hals = b * .24, da = i === an; h = v * 138;
        var f = new Path2D(); f.moveTo(l + hals, o); f.lineTo(l + hals, o + 16); f.quadraticCurveTo(l, o + 26, l, o + 46); f.lineTo(l, u - 5); f.quadraticCurveTo(l, u, l + 5, u); f.lineTo(l + b - 5, u); f.quadraticCurveTo(l + b, u, l + b, u - 5); f.lineTo(l + b, o + 46); f.quadraticCurveTo(l + b, o + 26, l + b - hals, o + 16); f.lineTo(l + b - hals, o); f.closePath();
        x.save(); x.clip(f); x.fillStyle = '#160e33'; x.fillRect(l, o, b, 164); x.fillStyle = da ? '#ff9cc4' : '#a884d8'; x.fillRect(l, u - h, b, h); x.fillStyle = da ? '#c2467f' : '#6d4aa6'; for (var q = 0; q < Math.round(g.ev(1) * 5); q++) { var bz = (q * .37 + i * .21 + (da ? Date.now() / 1400 : 0)) % 1; x.beginPath(); x.arc(l + b * (.22 + (q * .29 + i * .13) % .6), u - 6 - bz * Math.max(0, h - 12), 2.6, 0, 7); x.fill(); } x.restore();
        x.strokeStyle = da ? F.pink : '#7a5cff'; x.lineWidth = 2; x.stroke(f); x.fillStyle = F.mint; x.fillRect(l + hals - 2, o - 3, b - 2 * hals + 4, 3); }); },
      pegel: function () { return stumm[an] ? 0 : c[an]; },
      tipp: function (x, y) { c[idx(x, 16)] = kl((208 / 220 - y) / (138 / 220)); }
    };
  };

  M['mooseq'] = function (g) {
    var pool = [0, 3, 7, 10, 12, 15, 19, 22], m = [0, 2, 4, 6, 3, 5, 1, 4, 2, 6, 5, 3, 0, 4, 7, 2], an = 0, sp = 0, w = [2, 1, .5], wn = ['1/8', '1/16', '1/32'];
    return {
      lage: function (x) { if (x) { pool = x[0]; m = x[1]; } return [pool, m]; }, neu: function () { var s = Math.random(); m = m.map(function (_, i) { return s < .3 ? i % 8 : s < .5 ? 7 - i % 8 : Math.floor(Math.random() * 8); }); pool = wahl([[0, 3, 7, 10, 12, 15, 19, 22], [0, 5, 7, 12, 14, 17, 19, 24], [0, 4, 7, 11, 12, 16, 19, 23], [0, 2, 7, 9, 12, 14, 19, 21]]); },
      werte: function () { return [['RATE', wn[idx(g.ev(0), 3)]], ['GATE', pz(g.ev(1))], ['CHANCE', pz(g.ev(2))], ['SWING', pz(g.ev(3))], ['MODE', g.b0 ? 'MARBLES' : 'FIX']]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        var r = w[idx(g.ev(0), 3)], q = r === 2 ? (n % 2 ? 0 : 1) : r === .5 ? 2 : 1, i;
        for (i = 0; i < q; i++) { an = (an + 1) % 16; if (g.b0 && Math.random() < .35) m[an] = Math.floor(Math.random() * 8); var ja = Math.random() < g.ev(2); if (ja) sp = Date.now(); if (t !== null && ja && !(D.jam && D.jam.spiele(g, 'note', t + i * g.sek / 2 + (an % 2 ? g.ev(3) * g.sek * r * .6 : 0) + (g.tog ? Math.random() * .04 : 0), 45 + pool[m[an]], .02 + g.ev(1) * g.sek * r * 1.2, .8))) A.ton(t + i * g.sek / 2 + (an % 2 ? g.ev(3) * g.sek * r * .6 : 0) + (g.tog ? Math.random() * .04 : 0), hz(48 + pool[m[an]]), .02 + g.ev(1) * g.sek * r * 1.5, { typ: 'square', v: .13, cut: 3200, zu: 500, z: g.z, echo: true }); }
        if (t !== null && n % 4 === 0) A.kick(t, .5, g.z);
      },
      bild: function (x, p, W, H) { var br = W / 16; m.forEach(function (v, i) { x.fillStyle = i === an ? F.pink : F.v2; x.fillRect(i * br + 3, H - 28 - v * 20, br - 6, 13); }); if (g.b0) m.forEach(function (v, i) { x.beginPath(); x.arc(i * br + br / 2, H - 40 - v * 20 - Math.abs(Math.sin(p * .8 + i)) * 12, 4.5, 0, TAU); x.fillStyle = F.gelb; x.fill(); }); },
      pegel: function () { return Math.exp(-(Date.now() - sp) / 160) * (.35 + m[an] / 12); },
      tipp: function (x, y) { m[idx(x, 16)] = Math.round(kl((.9 - y) / .66) * 7); }
    };
  };

  M['nose-ring'] = function (g) {
    var mel = [0, -1, 7, -1, 12, -1, 3, 10, -1, 7, -1, 15, -1, 12, -1, 5], an = 0, sp = 0, no = 0;
    function de() { return 2.6 * Math.pow(.09, g.ev(2)); }
    function am(k) { return Math.pow(.25 + g.ev(1) * .72, k - 1) * Math.abs(Math.sin(Math.PI * k * (.06 + g.ev(3) * .44))); }
    return {
      lage: function (x) { if (x) { mel = x[0]; } return [mel]; }, neu: function () { mel = mel.map(function () { return Math.random() < .5 ? wahl([0, 3, 5, 7, 10, 12, 15, 19]) : -1; }); mel[0] = 0; [0, 1, 2, 3].forEach(function (i) { g.setz(i, rnd(.05, .95)); }); },
      werte: function () { return [['STRUCTURE', pz(g.ev(0))], ['BRIGHT', pz(g.ev(1))], ['DAMPING', pz(g.ev(2))], ['POSITION', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        an = g.tog ? mod(an + wahl([-1, 1, 1, 2]), 16) : mod(n, 16); var v = mel[an]; if (g.seq || v < 0) return; sp = Date.now(); no = v; if (t === null) return; if (g.kop) { if (g.reso) g.reso(hz(45 + v), de(), am, g.ev(0) * g.ev(0) * .55, t); return; } this.zupf(t, v);
      },
      note: function (t, m) { sp = Date.now(); no = mod(m - 45, 24); this.zupf(t, m - 45); },
      zupf: function (t, v) {
        var f0 = hz(45 + v), d = de(), k, inh = g.ev(0) * g.ev(0) * .55, c = A.ctx;
        for (k = 1; k < 9; k++) { var f = f0 * k * (1 + inh * (k - 1) * .5), a = am(k) * .34; if (f > 9000 || a < .004) continue; var o = c.createOscillator(), e = c.createGain(), l = Math.max(.05, d / (1 + k * .35)); o.frequency.value = f; e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(a, t + .003); e.gain.exponentialRampToValueAtTime(.0006, t + l); o.connect(e); e.connect(g.z); e.connect(g.ec || A.echo); o.start(t); o.stop(t + l + .02); }
        A.rausch(t, .12 * g.ev(1), .02, 'bandpass', 3000, g.z);
      },
      bild: function (x, p, W, H) { var s = [], i, k, alt = (Date.now() - sp) / 1000, le = Math.exp(-alt / de() * 2.6), T = Date.now() / 1000; for (i = 0; i <= W; i += 4) { var y = 0; for (k = 1; k < 8; k++) y += am(k) * Math.sin(Math.PI * k * i / W) * Math.cos(T * (9 + no * .3) * k * (1 + g.ev(0) * .3 * (k - 1))); s.push([i, 125 + y * 62 * le]); } x.globalAlpha = .4; linie(x, s.map(function (q) { return [q[0], 250 - q[1]]; }), F.v2, 2); linie(x, s); var px = (.06 + g.ev(3) * .44) * W; x.fillStyle = F.gelb; x.beginPath(); x.arc(px, 125, 7, 0, TAU); x.fill(); [0, W].forEach(function (q) { x.fillStyle = F.pink; x.fillRect(q - 5, 100, 10, 50); }); },
      pegel: function () { return Math.exp(-(Date.now() - sp) / 1000 / de() * 2.6); }
    };
  };

  function verzerr(k) { var c = new Float32Array(2048), i; for (i = 0; i < 2048; i++) c[i] = k(i / 1023.5 - 1); return c; }
  M['fat-cow'] = function (g) {
    var bass = [28, 28, 40, 28, 31, 28, 43, 38], kopf = new Image(), sp = 0, ks = ''; kopf.src = 'img/kuhkopf_hell.svg';
    function k(x) { var d = 1 + Math.pow(g.ev(0), 2) * (g.tog ? 60 : 22), y = Math.tanh((x + (g.ev(1) - .5) * .5 * g.ev(0)) * d); return g.tog ? y * .6 + .4 * Math.sin(y * 4.5) : y; }
    function roh(u) { return .62 * Math.sin(TAU * u) + .25 * Math.sin(TAU * 2 * u + .6) + .12 * Math.sin(TAU * 3 * u); }
    return {
      lage: function (x) { if (x) { bass = x[0]; } return [bass]; }, neu: function () { g.setz(0, rnd(.3, 1)); g.setz(1, rnd(.2, .8)); g.setz(2, rnd(.25, 1)); bass = bass.map(function (_, i) { return i ? wahl([28, 28, 40, 31, 33, 38, 43]) : 28; }); },
      werte: function () { return [['FAT', pz(g.ev(0))], ['ANIMAL', g.tog ? 'BULL' : 'COW'], ['TONE', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, w = this.w = c.createWaveShaper(), e = this.e = c.createGain(), n = this.n = c.createGain(), t = this.t = c.createGain(), f = this.f = c.createBiquadFilter(); w.oversample = '4x'; e.connect(w); w.connect(f); f.connect(n); e.connect(t); n.connect(z); t.connect(z); ks = ''; },
      aus: function () {},
      schritt: function (n, t) {
        if (n % 2 === 0) sp = Date.now(); if (t === null) return; var q = [g.ev(0).toFixed(2), g.ev(1).toFixed(2), g.tog].join(); if (q !== ks) { ks = q; this.w.curve = verzerr(k); }
        this.n.gain.setTargetAtTime(g.ev(3) * (.4 - g.ev(0) * .2), t, .01); this.t.gain.setTargetAtTime(1 - g.ev(3), t, .01); this.f.frequency.setTargetAtTime(250 * Math.pow(2, g.ev(2) * 5.6), t, .02);
        if (n % 2 === 0) A.ton(t, hz(bass[mod(n / 2, 8)]), .16, { v: .5, cut: 900, z: this.e }); if (n % 8 === 0) A.kick(t, .7, g.z); if (n % 8 === 4) A.rausch(t, .25, .14, 'bandpass', 1900, g.z, .6);
      },
      bild: function (x, p, W, H) {
        var a = [], b = [], i, le = .55 + .45 * Math.exp(-(Date.now() - sp) / 260); for (i = 0; i <= 600; i += 2) { var u = i / 600 * 3 - p * .12, r = roh(u) * le, y = r * (1 - g.ev(3)) + k(r) * g.ev(3) * .95; a.push([i + 12, 128 - r * 62]); b.push([i + 12, 128 - y * 72]); }
        x.globalAlpha = .55; linie(x, a, F.v2, 2); linie(x, b, g.tog ? F.pink : null); var br = 92 + g.ev(0) * 130, ho = 92 + g.ev(0) * 18; if (g.tog) { x.strokeStyle = F.gelb; x.lineWidth = 8; x.lineCap = 'round'; [-1, 1].forEach(function (s) { x.beginPath(); x.moveTo(750 + s * br * .2, 78); x.quadraticCurveTo(750 + s * br * .5, 76, 750 + s * br * .46, 48); x.stroke(); }); x.lineCap = 'butt'; }
        try { x.drawImage(kopf, 750 - br / 2, 126 - ho / 2 + (1 - le) * 10, br, ho); } catch (e) {}
      },
      pegel: function () { return (.25 + g.ev(0) * .8) * Math.exp(-(Date.now() - sp) / 300); }
    };
  };

  M['mad-cow'] = function (g) {
    var folge = [0, 1, 2, 3], N = ['RING', 'CRUSH', 'MOO', 'ZAP'], bass = [33, 33, 45, 33, 40, 33, 36, 43], zf = 110, sp = 0, ks = -1, vok = [[300, 870], [400, 800], [640, 1190], [530, 1840], [270, 2290]];
    function am(i) { return kl(g.ev(i) + (g.tog ? .45 : 0)); }
    function wv(i, y, u, T) { var a = am(i); if (i === 0) return y * (1 - a + a * Math.sin(TAU * (3 + a * 9) * u - T * 3)); if (i === 1) { var s = Math.max(2, 34 * Math.pow(1 - a, 1.6)); return y * (1 - a) + a * Math.round(y * s) / s; } if (i === 2) return y * (1 - a * .5) + a * .5 * Math.sin(TAU * 2 * u + Math.sin(TAU * u * 2 + T * 2) * 2.4); return y * (1 - a * .4) + a * .45 * Math.sin(TAU * 13 * u) * Math.exp(-mod(u * 3, 1) * 3); }
    return {
      lage: function (x) { if (x) { folge = x[0]; } return [folge]; }, neu: function () { folge = folge.slice().sort(function () { return Math.random() - .5; }); [0, 1, 2, 3].forEach(function (i) { g.setz(i, Math.random() < .25 ? 0 : rnd(.15, .85)); }); zf = wahl([82, 110, 147, 165, 220]); },
      werte: function () { return N.map(function (n, i) { return [n, pz(am(i))]; }); },
      an: function (z) {
        var c = A.ctx, e = this.e = c.createGain(), v = e, s = this; this.o = c.createOscillator(); this.o.start();
        function weg() { return { t: c.createGain(), n: c.createGain(), a: c.createGain() }; } s.w = [];
        folge.forEach(function (i) { var w = s.w[i] = weg(); v.connect(w.t); w.t.connect(w.a); w.n.connect(w.a);
          if (i === 0) { var m = c.createGain(); m.gain.value = 0; s.o.connect(m.gain); v.connect(m); m.connect(w.n); }
          else if (i === 1) { s.cr = c.createWaveShaper(); v.connect(s.cr); s.cr.connect(w.n); }
          else if (i === 2) { s.f = [0, 1].map(function () { var f = c.createBiquadFilter(); f.type = 'bandpass'; f.Q.value = 7; v.connect(f); f.connect(w.n); return f; }); }
          else { var d = s.d = c.createDelay(.05), fb = c.createGain(); fb.gain.value = .86; d.delayTime.value = 1 / zf; v.connect(d); d.connect(fb); fb.connect(d); d.connect(w.n); }
          v = w.a; });
        var l = c.createWaveShaper(); l.curve = verzerr(function (x) { return Math.tanh(x * 1.4) * .7; }); v.connect(l); l.connect(z); ks = -1; this.fo = folge;
      },
      aus: function () { try { this.o.stop(); } catch (e) {} },
      schritt: function (n, t) {
        if (n % 2 === 0) sp = Date.now(); if (t === null) return; if (this.fo !== folge) { var s = this; this.e.disconnect(); try { this.o.stop(); } catch (e) {} s.an(g.z); if (g.kop && g.k) g.k.connect(s.e); }
        var w = this.w, i, a; for (i = 0; i < 4; i++) { a = am(i); w[i].n.gain.setTargetAtTime(a * [1, 1, 3.2, .45][i], t, .01); w[i].t.gain.setTargetAtTime(1 - a * [1, 1, .9, .5][i], t, .01); }
        this.o.frequency.setTargetAtTime(30 * Math.pow(2, am(0) * 4.4), t, .02); this.d.delayTime.setTargetAtTime(1 / zf, t, .005); var st = Math.max(2, Math.round(34 * Math.pow(1 - am(1), 1.6))); if (st !== ks) { ks = st; this.cr.curve = verzerr(function (x) { return Math.round(x * st) / st; }); }
        var q = (.5 + .5 * Math.sin(n * .39)) * 3.99, k = Math.floor(q), fr = q - k; this.f.forEach(function (f, j) { f.frequency.setTargetAtTime(vok[k][j] * (1 - fr) + vok[Math.min(4, k + 1)][j] * fr, t, .04); });
        if (n % 2 === 0) A.ton(t, hz(bass[mod(n / 2, 8)]), .17, { v: .4, cut: 2600, zu: 500, z: this.e }); if (n % 8 === 0) A.kick(t, .7, g.z); if (n % 8 === 4) A.rausch(t, .2, .12, 'bandpass', 1900, g.z, .6);
      },
      bild: function (x, p, W, H) {
        var T = Date.now() / 1000, le = .5 + .5 * Math.exp(-(Date.now() - sp) / 300); folge.forEach(function (i, pl) {
          var o = pl * 220, s = [], q, m; x.fillStyle = 'rgba(51,32,95,' + (.25 + am(i) * .5) + ')'; x.fillRect(o + 8, 48, 204, 162);
          for (q = 0; q <= 184; q += 1.5) { var u = q / 184, y = .7 * Math.sin(TAU * 2 * u - T * 4) + .25 * Math.sin(TAU * 4 * u - T * 8); for (m = 0; m <= pl; m++) y = wv(folge[m], y, u, T); s.push([o + 18 + q, 120 - y * 48 * le]); }
          linie(x, s, i === 3 && am(3) > .02 ? F.gelb : null, 2.5); txt(x, N[i], o + 110, 202, F.rosa, 24, 'center'); if (pl) txt(x, '>', o, 128, F.nul, 26, 'center');
        });
      },
      pegel: function () { return (am(0) + am(1) + am(2) + am(3)) / 3 * (.5 + .5 * Math.exp(-(Date.now() - sp) / 260)); }
    };
  };

  M['ochs'] = function (g) {
    var qu = [0, 1, 2, 3, 4, 5, 6, 7], ph = [0, .3, .1, .6, .8, .2, .5, .4], alt = 0, spur = [[], [], [], [], [], [], [], []], ZI = ['CUTOFF', 'PAN', 'ECHO', 'DECAY', 'PITCH', 'RESO', 'VOLUME', 'DETUNE'], mel = [0, 7, 12, 3, 10, 7, 15, 12];
    var N = ['LFO 1', 'LFO 2', 'LFO 3', 'LFO 4', 'LFO 5', 'LFO 6', 'LFO 7', 'LFO 8', 'RECT 1', 'RECT 3', 'MAX 2+3', 'MIN 6+7', 'RND', 'TRIG'];
    function dr(i) { var u = mod(ph[i], 1); return 1 - 4 * Math.abs(u - .5); }
    function lauf() { var j = performance.now() / 1000, d = Math.min(.1, j - alt), f; alt = j; if (g.tog) return; f = .15 * Math.pow(2, g.ev(0) * 6) * Math.pow(2, (g.ev(1) - .5) * 2.4 * dr(5)); for (var i = 0; i < 8; i++) ph[i] += d * f / Math.pow(76, i / 7); }
    function w(s) { var q = qu[s]; if (q < 8) return dr(q); if (q === 8) return Math.abs(dr(0)); if (q === 9) return Math.abs(dr(2)); if (q === 10) return Math.max(dr(1), dr(2)); if (q === 11) return Math.min(dr(5), dr(6)); if (q === 12) return Math.round((dr(0) > 0 ? .5 : -.5) * 2 + (dr(1) > 0 ? .5 : -.5) + (dr(2) > 0 ? .25 : -.25)) / 2; return mod(ph[1], 1) < .12 ? 1 : 0; }
    function aus(s) { return kl(g.ev(3) + w(s) * g.ev(2) * .5); }
    return {
      lage: function (x) { if (x) { qu = x[0]; } return [qu]; }, neu: function () { qu = qu.map(function () { return Math.floor(Math.random() * N.length); }); g.setz(0, rnd(.25, .75)); g.setz(1, Math.random()); },
      werte: function () { return [['RATE', (.15 * Math.pow(2, g.ev(0) * 6)).toFixed(2) + ' Hz'], ['DRIFT', (g.ev(1) >= .5 ? '+' : '') + Math.round((g.ev(1) - .5) * 200) + '%'], ['DEPTH', pz(g.ev(2))], ['BASE', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, f = this.f = c.createBiquadFilter(), v = this.v = c.createGain(), e = this.e = c.createGain(), p = this.p = c.createStereoPanner ? c.createStereoPanner() : c.createGain(); f.connect(p); p.connect(v); v.connect(z); v.connect(e); e.connect(g.ec || A.echo); this.a = A.flaeche([45, 52, 57], 1600, f, 6); this.a.g.gain.value = .1; },
      aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) { if (t === null) return; var d = this; d.f.frequency.setTargetAtTime(150 * Math.pow(2, aus(0) * 5.6), t, .03); d.f.Q.setTargetAtTime(.5 + aus(5) * 13, t, .03); if (d.p.pan) d.p.pan.setTargetAtTime(aus(1) * 1.6 - .8, t, .04); d.e.gain.setTargetAtTime(aus(2) * .9, t, .05); d.v.gain.setTargetAtTime(.45 + aus(6) * .6, t, .05); d.a.os.forEach(function (o, i) { o.detune.setTargetAtTime((i % 2 ? 1 : -1) * (3 + aus(7) * 26), t, .05); });
        if (n % 2 === 0) A.ton(t, hz(57 + mel[mod(Math.floor(n / 2) + Math.round(aus(4) * 5), 8)]), .04 + aus(3) * .25, { v: .2, cut: 6000, z: d.f }); if (n % 4 === 0) A.kick(t, .5, g.z); },
      bild: function (x, p, W, H) { lauf(); var br = W / 8, s, i; for (s = 0; s < 8; s++) { var v = aus(s), sp = spur[s], o = s * br, pt = []; if (!g.tog) { sp.push(v); if (sp.length > 86) sp.shift(); } if (s) { x.fillStyle = F.grid; x.fillRect(o, 38, 1, H); } txt(x, N[qu[s]], o + 8, 62, F.rosa, 20); txt(x, ZI[s], o + 8, 208, F.mint, 20); for (i = 0; i < sp.length; i++) pt.push([o + 8 + i, 182 - sp[i] * 104]); if (pt.length > 1) linie(x, pt, null, 2.4); x.fillStyle = F.pink; x.fillRect(o + 8 + sp.length, 74, 2, 112); x.fillStyle = F.gelb; x.fillRect(o + 4 + sp.length, 178 - v * 104, 9, 9); } },
      pegel: function () { return 0; }, spur: function (l) { return aus(l); }
    };
  };

  /* GRAZE: Logik nach graze/Source/Engine.h, vereinfacht */
  M['graze'] = function (g) {
    var ORT = D.weide, SP = ['KICK', 'SNARE', 'HATS', 'PERC', 'BELL'], kuh = { x: .25, y: .3 }, blitz = [0, 0, 0, 0, 0], an = 0, wx = .1, wy = .2, kopf = new Image(), za = []; kopf.src = 'img/kuhkopf_hell.svg';
    for (var i = 0; i < 80; i++) za.push(Math.random() * 2 - 1);
    function wo(p) { if (!g.wander) return kuh; var f = p * .02 * Math.pow(40, g.ev(11)) / 4, r = g.ev(10) * .6, w = .9 * g.ev(7); return { x: kl(kuh.x + r * (Math.sin(f * .7) + .4 * Math.sin(f * 1.7) + w * .6 * Math.sin(f * 5.3))), y: kl(kuh.y + r * (Math.sin(f * .9) + .4 * Math.sin(f * 1.3) + w * .6 * Math.sin(f * 4.7))) }; }
    function zelle(l, s, q) {
      var d = kl(g.ev(l) + (g.b1 ? .35 : 0)), z = za[l * 16 + s];
      if (g.tog) { var n = 16 - Math.round([0, 0, 1, 3, 5][l] * q.y), k = Math.round(d * d * n), j = mod(s - Math.round([0, 8, 4, 6, 14][l] * q.x), n); return s < n && (j * k) % n < k ? (j ? 6 : 9) : 0; }
      var X = q.x * 2, i = Math.min(1, Math.floor(X)), a = X - i, y = q.y, n4 = [i, i + 1, i + 3, i + 4], w = [(1 - a) * (1 - y), a * (1 - y), (1 - a) * y, a * y], v = 0, top = 0, t, u, sum;
      for (t = 0; t < 16; t++) { sum = 0; for (u = 0; u < 4; u++) sum += ORT[n4[u]][1][l][t] * w[u]; if (t === s) v = sum; if (sum > top) top = sum; }
      v = v * [9, 9, 9, 6, 6][l] / (top || 1) + z * g.ev(5) * 6; return v > .6 && v >= (l > 2 ? 6.4 : 9.4) * (1 - d) ? Math.min(9, Math.max(2.5, v)) : 0;
    }
    function spiel(l, t, v) { if (D.jam && D.jam.spiele(g, 'schlag', t, l, .12, v)) return; var z = g.z; if (l === 0) A.kick(t, .8 * v, z); else if (l === 1) { A.rausch(t, .32 * v, .16, 'bandpass', 1900, z, .6); A.ton(t, 190, .06, { typ: 'triangle', v: .25 * v, z: z }); } else if (l === 2) A.rausch(t, .16 * v, .05, 'highpass', 8500, z); else if (l === 3) A.ton(t, 330, .05, { typ: 'triangle', v: .25 * v, cut: 1800, zu: 300, z: z }); else { A.ton(t, 562, .09, { typ: 'square', v: .07 * v, cut: 4000, zu: 900, z: z, echo: true }); A.ton(t, 845, .09, { typ: 'square', v: .06 * v, cut: 4000, zu: 900, z: z }); } }
    return {
      lage: function (x) { if (x) kuh = { x: kl(x[0]), y: kl(x[1]) }; return [kuh.x, kuh.y]; }, neu: function () { kuh = { x: Math.random(), y: Math.random() }; for (var l = 0; l < 5; l++) g.setz(l, rnd(l < 2 ? .4 : .15, .85)); g.setz(5, Math.random() * .4); },
      werte: function () { return null; }, an: function () {}, aus: function () {},
      schritt: function (n, t) { an = mod(n, 16); var q = wo(n), l; if (an === 0) for (l = 0; l < 80; l++) za[l] = Math.random() * 2 - 1; for (l = 0; l < 5; l++) { var v = zelle(l, an, q); if (!v) continue; blitz[l] = Date.now(); if (t !== null) spiel(l, t + (n % 2 ? g.ev(6) * .5 * g.sek : 0) + Math.random() * g.ev(9) * .022, v / 9 * (1 - Math.random() * g.ev(9) * .4)); } },
      bild: function (x, p, W, H) {
        var q = wo(p), mx = 20, my = 44, mw = 300, mh = 180, i, l, s; x.fillStyle = '#120c30'; x.fillRect(mx, my, mw, mh); x.strokeStyle = F.grid; x.strokeRect(mx, my, mw, mh);
        x.setLineDash([3, 5]); x.beginPath(); x.moveTo(mx + mw / 2, my); x.lineTo(mx + mw / 2, my + mh); x.stroke(); x.setLineDash([]);
        if (g.wander && !ruhig) { var pf = []; for (i = 0; i < 40; i++) { if (p - i * .6 < 0) break; var e = wo(p - i * .6); pf.push([mx + 24 + e.x * (mw - 48), my + 24 + e.y * (mh - 48)]); } x.globalAlpha = .7; linie(x, pf, F.nul, 2); }
        for (i = 0; i < 6; i++) { var ox = (i % 3) / 2, oy = i < 3 ? 0 : 1, nah = Math.max(0, 1 - Math.hypot(ox - q.x, oy - q.y) * 1.6); x.globalAlpha = .45 + nah * .55; txt(x, ORT[i][0], mx + 8 + ox * (mw - 16), oy ? my + mh - 8 : my + 20, nah > .4 ? F.gelb : F.mint, 20, ox === 0 ? 'left' : ox === 1 ? 'right' : 'center'); } x.globalAlpha = 1;
        var kx = mx + 24 + q.x * (mw - 48), ky = my + 24 + q.y * (mh - 48); x.globalAlpha = .35; x.beginPath(); x.arc(kx, ky, 26, 0, TAU); x.fillStyle = F.pink; x.fill(); x.globalAlpha = 1; try { x.drawImage(kopf, kx - 22, ky - 21, 44, 42); } catch (e2) {}
        txt(x, g.name || 'LET THE BEAT WANDER', 20, 30, F.gelb, 22);
        for (l = 0; l < 5; l++) { var y = 46 + l * 36; txt(x, SP[l], 345, y + 21, Date.now() - blitz[l] < 120 ? F.gelb : F.rosa, 22); for (s = 0; s < 16; s++) { var v = zelle(l, s, q); x.fillStyle = v ? (s === an ? F.pink : F.v2) : (s % 4 ? '#140e33' : '#1d1548'); x.fillRect(410 + s * 28, y, 24, 28); if (v) { x.fillStyle = s === an ? '#ffd0e2' : F.mint; x.fillRect(410 + s * 28, y + 28 - v * 3, 24, 2.5); } } }
        x.fillStyle = F.gelb; x.fillRect(410 + an * 28, 38, 24, 3);
      },
      pegel: function () { return 0; }, spur: function (l) { return Math.exp(-(Date.now() - blitz[l]) / 110); },
      tipp: function (x, y) { var kx = (x * 880 - 44) / 252, ky = (y * 250 - 68) / 132; if (kx < 1.15) kuh = { x: kl(kx), y: kl(ky) }; }
    };
  };

  /* ==================== Demos, Teil 2 ====================
     Regler, Taster und Schriftfarben dieser Geräte stehen hier und nicht in daten.js. So bleibt eine Demo auch dann da,
     wenn ein Chat für eine neue Version seine Zeile in daten.js (mit ohne: 1) neu schreibt. */
  var RO = [['RANDOM', 'zufall'], ['ON', 'on']], W1 = '#ffffff', S1 = '#111111';
  var NEU = {
    'buck-it': { regler: [['TUNE', .45], ['SWEEP', .55], ['DECAY', .4], ['DRIVE', .25]], schalter: '808', tinte: [W1, W1, S1], holz: 'nose-ring', fell: 'ochs' },
    'rump-shot': { regler: [['CLAP', .8], ['SNARE', .6], ['RIM', .55], ['ROOM', .35]], schalter: 'HUMAN', tinte: [W1, W1, S1], holz: 'mouh-saic', fell: 'filter-farm' },
    'hay-hat': { regler: [['OPEN', .5], ['CLOSED', .3], ['COLOR', .55], ['SWING', .3]], schalter: 'DRUNK', tinte: [S1, S1, S1], holz: 'fat-cow', fell: 'ochs' },
    'cowa-bongo': { regler: [['TUNE', .45], ['DECAY', .45], ['BUSY', .6], ['SPACE', .3]], schalter: 'DRUNK', tinte: [W1, W1, S1], holz: 'pitch-fork', fell: 'mouhve-over' },
    'lactic-acid': { regler: [['CUTOFF', .4], ['RESO', .7], ['ENV', .6], ['DECAY', .45]], schalter: 'SQUARE', tinte: [S1, S1, S1], holz: 'filter-farm', fell: 'mouh-saic' },
    'tri-moo': { regler: [['BULL', .7], ['COW', .55], ['CALF', .5], ['TONE', .5]], schalter: 'CHASE', tinte: [S1, W1, S1], holz: 'pitch-fork', fell: 'ochs' },
    'milky-way': { regler: [['BRIGHT', .45], ['DRIFT', .4], ['SPACE', .6], ['SUB', .4]], schalter: 'HOLD', tinte: [S1, S1, S1], holz: 'ochs', fell: 'pitch-fork' },
    'moochla': { regler: [['TUNE', .4], ['FOLD', .5], ['DECAY', .45], ['CHAOS', .3]], schalter: 'PATCH', tinte: [W1, S1, S1], holz: 'ochs', fell: 'filter-farm' },
    'hay-wire': { regler: [['SPEED', .55], ['LENGTH', .4], ['HOPS', .4], ['HAYWIRE', .2]], schalter: 'PLUCK', tinte: [W1, W1, S1], holz: 'mouh-saic', fell: 'nose-ring' },
    'cow-lapse': { regler: [['REPEAT', .35], ['SHUFFLE', .45], ['PITCH', .3], ['MIX', 1]], schalter: 'REVERSE', tinte: [W1, W1, S1], holz: 'mouhve-over', fell: 'filter-farm' },
    'cow-rus': { regler: [['DEPTH', .55], ['RATE', .3], ['WIDTH', .8], ['MIX', .6]], schalter: 'TWINS', tinte: [S1, S1, S1], holz: 'mooseq', fell: 'nose-ring' },
    'herd-again': { regler: [['TIME A', .45], ['TIME B', .65], ['REPEATS', .55], ['PITCH', .5]], schalter: 'PONG', tinte: [S1, S1, S1], holz: 'electric-cowbell', fell: 'mouh-saic' },
    'deja-moo': { regler: [['TIME', .4], ['REPEATS', .5], ['SPREAD', .55], ['NEW', .5]], schalter: 'KEEP IT', tinte: [S1, S1, S1], holz: 'mooseq', fell: 'pitch-fork' },
    'dub-bull': { regler: [['TIME', .5], ['HORNS', .45], ['REPEAT', .6], ['DIRT', .35]], schalter: 'THIN', tinte: [W1, W1, S1], holz: 'nose-ring', fell: 'pitch-fork' },
    'rumi-nate': { regler: [['BELLY', .5], ['DIGEST', .5], ['GAS', .4], ['MIX', .5]], schalter: 'HOLD IN', tinte: [W1, W1, S1], holz: 'nose-ring', fell: 'pitch-fork' },
    'pan-cow': { regler: [['PATH', .1], ['TIME', .5], ['WIDTH', .9], ['FLIES', .7]], schalter: 'LINK', tinte: [W1, S1, S1], holz: 'electric-cowbell', fell: 'filter-farm' },
    'moo-bius': { regler: [['TWIST', .1], ['SPEED', .45], ['DEPTH', .8], ['MIX', .8]], schalter: 'DOWN', tinte: [S1, S1, S1], holz: 'filter-farm', fell: 'mouhve-over' },
    'moo-wer': { regler: [['AMOUNT', .7], ['FOCUS', .5], ['SPEED', .5], ['MIX', 1]], schalter: 'DELTA', tinte: [W1, W1, S1], holz: 'mouhve-over', fell: 'mad-cow' },
    'milk-bar': { regler: [['SHAPE', .3], ['RATE', .45], ['DEPTH', .7], ['SMOOTH', .2]], schalter: 'HOLD', tinte: [W1, W1, S1], holz: 'mouhve-over', fell: 'mad-cow' },
    'cow-boy': { regler: [['KNOB 1', .4], ['KNOB 2', .7], ['KNOB 3', .6], ['KNOB 4', .45]], schalter: 'LOCK', taster: [['NEXT COW', 'zufall'], ['ON', 'on']], tinte: [W1, W1, S1], holz: 'pitch-fork', fell: 'mad-cow' }
  };
  var KH = new Image(); KH.src = 'img/kuhkopf_hell.svg';
  function kopfbild(x, cx, cy, b) { try { x.drawImage(KH, cx - b / 2, cy - b * .475, b, b * .95); } catch (e) {} }
  function pan(v, z) { var c = A.ctx, p = c.createStereoPanner ? c.createStereoPanner() : c.createGain(); if (p.pan) p.pan.value = Math.max(-1, Math.min(1, v)); p.connect(z); return p; }
  function gain(v, z) { var q = A.ctx.createGain(); q.gain.value = v; if (z) q.connect(z); return q; }
  function seit(s) { return (Date.now() - s) / 1000; }
  function band(v, a, b) { return a * Math.pow(b / a, v); }
  function beat(n, t, z, l) { l = l || 1; if (n % 4 === 0) A.kick(t, .6 * l, z); if (n % 8 === 4) A.rausch(t, .2 * l, .12, 'bandpass', 1900, z, .6); if (n % 4 === 2) A.rausch(t, .1 * l, .05, 'highpass', 8000, z); }
  /* Eine Kuh aus Linien, beliebig lang */
  function kuh(x, cx, cy, l, h, farbe, T) {
    var a = cx - l / 2, b = cx + l / 2, o = cy - h / 2, u = cy + h / 2, i, r = Math.min(26, l / 4); x.strokeStyle = farbe; x.lineWidth = 3; x.lineCap = 'round'; x.lineJoin = 'round';
    x.beginPath(); x.moveTo(a + r, o); x.quadraticCurveTo(cx, o + 7, b - r, o); x.quadraticCurveTo(b, o, b, o + r); x.lineTo(b, u - r); x.quadraticCurveTo(b, u, b - r, u); x.quadraticCurveTo(cx, u + 9, a + r, u); x.quadraticCurveTo(a, u, a, u - r); x.lineTo(a, o + r); x.quadraticCurveTo(a, o, a + r, o); x.stroke();
    [[a + 14, 0], [a + 34, 1], [b - 34, 2], [b - 14, 3]].forEach(function (f) { x.beginPath(); x.moveTo(f[0], u); x.lineTo(f[0] + Math.sin(T * 3 + f[1] * 1.7) * 6, u + 32); x.stroke(); });
    x.beginPath(); x.moveTo(a, o + 12); x.quadraticCurveTo(a - 24, o + 10, a - 20 + Math.sin(T * 2) * 8, cy + 14); x.stroke();
    x.globalAlpha = .35; x.fillStyle = farbe; for (i = 0; i < 3; i++) { x.beginPath(); x.ellipse(a + l * (.24 + i * .25), cy + (i % 2 ? 8 : -6), l * .07 + 4, h * .17, (i - 1) * .25, 0, TAU); x.fill(); } x.globalAlpha = 1; x.lineCap = 'butt';
    kopfbild(x, b + 16, o + 4, 62);
  }

  M['buck-it'] = function (g) {
    var sp = -9, st = [1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0], ku = null, ks = '';
    function f0() { var f = band(g.ev(0), 34, 78); return D.jam && !D.jam.frei ? hz(69 + 12 * Math.log2(f / 440) - D.jam.ton) : f; } function de() { return (.12 + g.ev(2) * .6) * (g.tog ? 2.2 : 1); } function sw() { return 1 + g.ev(1) * 7; }
    function welle(u) { var ph = f0() * u + f0() * (sw() - 1) * .035 * (1 - Math.exp(-u / .035)), y = Math.sin(TAU * ph) * Math.exp(-u / de() * 3); return Math.tanh(y * (1 + g.ev(3) * 9)); }
    return {
      lage: function (x) { if (x) { st = x[0]; } return [st]; }, neu: function () { [0, 1, 2, 3].forEach(function (i) { g.setz(i, rnd(.08, .92)); }); st = st.map(function (_, i) { return i % 4 === 0 || Math.random() < .12 ? 1 : 0; }); },
      werte: function () { return [['TUNE', Math.round(f0()) + ' Hz'], ['SWEEP', pz(g.ev(1))], ['DECAY', Math.round(de() * 1000) + ' ms'], ['DRIVE', pz(g.ev(3))]]; },
      an: function (z) { var w = this.w = A.ctx.createWaveShaper(); w.oversample = '4x'; w.connect(gain(.75, z)); ks = ''; }, aus: function () {},
      schritt: function (n, t) {
        var i = mod(n, 16); if (st[i] && !g.seq) sp = Date.now(); if (t === null) return; var q = g.ev(3).toFixed(2); if (q !== ks) { ks = q; this.w.curve = verzerr(function (v) { return Math.tanh(v * (1 + g.ev(3) * 9)); }); }
        if (st[i] && !g.seq) this.tritt(t, 1, 1);
        if (n % 4 === 2) A.rausch(t, .1, .05, 'highpass', 8200, g.z); if (n % 8 === 4) A.rausch(t, .1, .1, 'bandpass', 1900, g.z, .6);
      },
      tritt: function (t, h, v) { if (!this.w) return; var c = A.ctx, o = c.createOscillator(), e = c.createGain(), d = de(), f = f0() * h; o.frequency.setValueAtTime(f * sw(), t); o.frequency.setTargetAtTime(f, t, .035); e.gain.setValueAtTime(.0001, t); e.gain.linearRampToValueAtTime(.95 * v, t + .002); e.gain.setTargetAtTime(0, t + .01, d / 3); o.connect(e); e.connect(this.w); o.start(t); o.stop(t + d * 2 + .1); A.rausch(t, (.02 + .14 * g.ev(1)) * v, .012, 'highpass', 2500, g.z); },
      schlag: function (t, l, v) { if (l) return false; sp = Date.now(); this.tritt(t, 1, v); return true; }, note: function (t, m, d, v) { sp = Date.now(); this.tritt(t, Math.pow(2, mod(m - 45, 12) / 12), v); },
      bild: function (x, p, W, H) {
        var s = [], i, le = Math.exp(-seit(sp) * 5), hu = 40 * (1 - Math.min(1, seit(sp) * 5)) * 0 + 34 * Math.min(1, Math.max(0, seit(sp) - .12) * 4) * (seit(sp) < .5 ? 1 : .55);
        x.strokeStyle = F.gelb; x.lineWidth = 4; x.lineJoin = 'round'; x.beginPath(); x.moveTo(70, 46); x.quadraticCurveTo(108, 80, 104, 128 - hu); x.lineTo(98, 172 - hu); x.moveTo(168, 46); x.quadraticCurveTo(150, 90, 146, 128 - hu); x.lineTo(142, 172 - hu); x.stroke();
        x.fillStyle = F.gelb; x.beginPath(); x.moveTo(94, 174 - hu); x.lineTo(146, 174 - hu); x.lineTo(164, 200 - hu); x.lineTo(82, 200 - hu); x.fill(); x.fillStyle = F.grid; x.fillRect(30, 203, 190, 3);
        if (le > .3) { x.strokeStyle = F.pink; x.lineWidth = 3; [[62, 190, 44, 178], [66, 176, 54, 160], [184, 190, 202, 178], [180, 176, 192, 160]].forEach(function (q) { x.beginPath(); x.moveTo(q[0], q[1]); x.lineTo(q[2], q[3]); x.stroke(); }); }
        for (i = 0; i <= 610; i += 1.5) s.push([250 + i, 124 - welle(i / 610 * .62) * (52 + le * 22)]); linie(x, s, null, 2.6);
      },
      pegel: function () { return Math.exp(-seit(sp) / de() * 2); }
    };
  };

  M['rump-shot'] = function (g) {
    var P = [[4, 12], [4, 12], [3, 7, 10, 14]], sp = [-9, -9, -9], N = ['CLAP', 'SNARE', 'RIM'], FA = [F.gelb, F.pink, F.mint];
    function spiel(k, t, z) {
      sp[k] = Date.now(); if (t === null) return; var v = g.ev(k), r = g.ev(3), i, e = gain(1, z), h = g.tog ? 7 : 3; if (r > .02) { var s = gain(r * 1.3); e.connect(s); s.connect(g.ec || A.echo); }
      if (v < .02) return; if (k === 0) { for (i = 0; i < h; i++) A.rausch(t + (g.tog ? Math.random() * .035 : i * .011), .34 * v, .018 + (g.tog ? Math.random() * .03 : 0), 'bandpass', g.tog ? rnd(900, 2100) : 1300, pan(g.tog ? rnd(-.8, .8) : 0, e), 1.1); A.rausch(t + .03, .4 * v, .1 + r * .35, 'bandpass', 1250, e, .8); }
      if (k === 1) { A.ton(t, 185, .07, { typ: 'triangle', v: .4 * v, z: e }); A.rausch(t, .4 * v, .13 + r * .2, 'highpass', 1700, e); } if (k === 2) { A.ton(t, 1720, .012, { typ: 'square', v: .16 * v, cut: 6000, z: e }); A.ton(t, 470, .03, { typ: 'triangle', v: .45 * v, z: e }); }
    }
    return {
      lage: function (x) { if (x) { P = x[0]; } return [P]; }, neu: function () { P[2] = [3, 6, 7, 10, 11, 14, 15].filter(function () { return Math.random() < .45; }); P[0] = wahl([[4, 12], [4, 12, 15], [4, 11, 12], [12]]); P[1] = wahl([[4, 12], [4, 7, 12], [4, 9, 12]]); [0, 1, 2].forEach(function (i) { g.setz(i, rnd(.35, 1)); }); g.setz(3, Math.random()); },
      werte: function () { return [['CLAP', pz(g.ev(0))], ['SNARE', pz(g.ev(1))], ['RIM', pz(g.ev(2))], ['ROOM', pz(g.ev(3))]]; }, an: function () {}, aus: function () {},
      schritt: function (n, t) { var i = mod(n, 16); if (t !== null) { if (n % 4 === 0) A.kick(t, .7, g.z); if (n % 4 === 2) A.rausch(t, .07, .04, 'highpass', 8500, g.z); } if (!g.seq) P.forEach(function (q, k) { if (q.indexOf(i) >= 0) spiel(k, t, g.z); }); },
      sparsam: function () { P = [[12], [12], []]; },
      schlag: function (t, l) { if (l === 1) { spiel(0, t, g.z); spiel(1, t, g.z); } else if (l === 3) spiel(2, t, g.z); else return false; return true; }, note: function (t, m) { spiel(mod(m, 3), t, g.z); },
      bild: function (x, p, W, H) {
        N.forEach(function (w, k) {
          var o = k * W / 3 + 8, b = W / 3 - 16, a = seit(sp[k]), le = Math.exp(-a * 7), i, s = []; x.fillStyle = 'rgba(51,32,95,.35)'; x.fillRect(o, 46, b, 166); kopfbild(x, o + b / 2, 102 - le * 12, 84 + le * 14); x.strokeStyle = FA[k]; x.lineWidth = 3;
          if (le > .15) for (i = 0; i < 7; i++) { var w2 = Math.PI * (1.1 + i * .133), r1 = 58 + a * 90, r2 = r1 + 14; x.globalAlpha = le; x.beginPath(); x.moveTo(o + b / 2 + Math.cos(w2) * r1, 100 + Math.sin(w2) * r1 * .75); x.lineTo(o + b / 2 + Math.cos(w2) * r2, 100 + Math.sin(w2) * r2 * .75); x.stroke(); } x.globalAlpha = 1;
          for (i = 0; i <= b - 24; i += 3) { var u = i / b, y = Math.sin(i * (k === 2 ? .5 : 1.9)) * Math.sin(i * 3.7) * Math.exp(-u * (k === 2 ? 9 : 5 - g.ev(3) * 3)); if (k === 0) y *= u < .12 ? Math.abs(Math.sin(u * 80)) + .3 : 1; s.push([o + 12 + i, 176 - y * 26 * g.ev(k) * (.5 + le)]); } linie(x, s, FA[k], 2); txt(x, w, o + 10, 68, FA[k], 22);
        });
      },
      pegel: function () { return Math.exp(-seit(Math.max(sp[0], sp[1], sp[2])) * 7); },
      tipp: function (u, v, erst) { if (erst) A.bereit(function () { spiel(idx(u, 3), A.ctx.currentTime + .01, g.z || g.raus || A.aus); }); }
    };
  };

  M['hay-hat'] = function (g) {
    var o = [0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0], c = [1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1, 1, 1, 0, 1], an = 0, sp = -9, malt = 0, auf = null;
    function hut(t, offen, v) {
      sp = Date.now(); if (t === null) return; if (auf) { auf.gain.cancelScheduledValues(t); auf.gain.setTargetAtTime(0, t, .008); auf = null; }
      var k = A.ctx, d = offen ? .08 + g.ev(0) * .7 : .015 + g.ev(1) * .12, e = gain(0), f = k.createBiquadFilter(), m = 1 - g.ev(2); f.type = 'highpass'; f.frequency.value = band(m, 7800, 4600); e.gain.setValueAtTime(v, t); e.gain.exponentialRampToValueAtTime(.001, t + d); f.connect(e); e.connect(g.z);
      [2, 3, 4.16, 5.43, 6.79, 8.21].forEach(function (q) { var s = k.createOscillator(), a = gain(.09 * m + .01, f); s.type = 'square'; s.frequency.value = 205 * q * 1.4; s.connect(a); s.start(t); s.stop(t + d + .02); }); A.rausch(t, .3 * g.ev(2) + .03, d, 'highpass', 6500, f); if (offen) auf = e;
    }
    return {
      lage: function (x) { if (x) { o = x[0]; c = x[1]; } return [o, c]; }, neu: function () { var d = rnd(.4, .9); c = c.map(function (_, i) { return Math.random() < (i % 2 ? d * .8 : d) ? 1 : 0; }); o = o.map(function (_, i) { return i % 4 === 2 ? (Math.random() < .75 ? 1 : 0) : Math.random() < .08 ? 1 : 0; }); [0, 1, 2, 3].forEach(function (i) { g.setz(i, Math.random()); }); },
      werte: function () { return [['OPEN', Math.round(80 + g.ev(0) * 700) + ' ms'], ['CLOSED', Math.round(15 + g.ev(1) * 120) + ' ms'], ['COLOR', g.ev(2) < .5 ? 'METAL' : 'NOISE'], ['SWING', Math.round(50 + g.ev(3) * 25) + '%']]; }, an: function () { auf = null; }, aus: function () {},
      sparsam: function () { o = o.map(function (_, i) { return i % 4 === 2 ? 1 : 0; }); c = c.map(function (_, i) { return i % 4 === 0 || i === 7 || i === 15 ? 1 : 0; }); },
      schlag: function (t, l, v) { if (l !== 2 && l !== 4) return false; hut(t, l === 4, v * .7); return true; }, note: function (t, m, d, v) { hut(t, d > .3 || mod(m, 12) > 8, v * .6); },
      schritt: function (n, t) { an = mod(n, 16); var u = t === null ? null : t + (an % 2 ? g.ev(3) * .5 * g.sek : 0) + (g.tog ? Math.random() * .03 : 0), v = (an % 4 === 2 ? .8 : an % 2 ? .4 : .6) * (g.tog ? rnd(.5, 1.1) : 1); if (g.seq) ; else if (o[an]) hut(u, true, v); else if (c[an]) hut(u, false, v); if (t !== null) { if (n % 4 === 0) A.kick(t, .7, g.z); if (n % 8 === 4) A.rausch(t, .22, .12, 'bandpass', 1900, g.z, .6); } },
      bild: function (x, p, W, H) {
        var le = Math.exp(-seit(sp) * 9), i; x.strokeStyle = F.nul; x.lineWidth = 3; x.beginPath(); x.moveTo(80, 60); x.lineTo(80, 200); x.moveTo(50, 208); x.lineTo(80, 178); x.lineTo(110, 208); x.stroke(); [[-1, F.gelb], [1, F.mint]].forEach(function (q) { x.fillStyle = q[1]; x.save(); x.translate(80, 104 + q[0] * (5 + le * 5)); x.rotate(Math.sin(Date.now() / 30) * .07 * le); x.beginPath(); x.ellipse(0, 0, 58, 8, 0, 0, TAU); x.fill(); x.restore(); });
        [[o, 'OPEN', F.gelb, 52], [c, 'CLOSED', F.mint, 130]].forEach(function (r) { txt(x, r[1], 160, r[3] + 40, r[2], 22); for (i = 0; i < 16; i++) { var q = 250 + i * 38.6; x.fillStyle = i === an ? 'rgba(255,61,139,.45)' : i % 4 ? '#140e33' : '#1d1548'; x.fillRect(q, r[3], 33, 66); if (r[0][i]) { x.fillStyle = i === an ? '#ffffff' : r[2]; x.fillRect(q + 4, r[3] + 6, 25, 54); } } });
      },
      pegel: function () { return Math.exp(-seit(sp) * 9) * .9; },
      tipp: function (u, v, erst) { var i = Math.floor((u * 880 - 250) / 38.6); if (i < 0 || i > 15) return; var r = v * 220 < 124 ? o : c; if (erst) malt = r[i] ? 0 : 1; r[i] = malt; }
    };
  };

  M['cowa-bongo'] = function (g) {
    var N = ['BONGO', 'DROP', 'LOG', 'SHAKER', 'GLASS'], FA = ['#ff9ec4', '#ffb35c', '#ffe45c', '#7dffe6', '#b79bff'], m = [.5, .4, .6, .5, .7], sp = [-9, -9, -9, -9, -9], an = 0, s = N.map(function () { return []; });
    function wuerfel() { s = N.map(function (_, k) { var a = []; for (var i = 0; i < 16; i++) a.push(Math.random() < [.35, .25, .28, .5, .2][k] * (i % 2 ? .8 : 1.1) ? rnd(.15, 1) : 0); return a; }); s[0][0] = 1; } wuerfel();
    function schlag(k, t, v) {
      sp[k] = Date.now(); if (t === null) return; var c = A.ctx, f = [190, 300, 420, 0, 1150][k] * Math.pow(2, (m[k] - .5) * 1.6 + (g.ev(0) - .5) * 1.6), d = (.05 + g.ev(1) * .3) * [1, .8, .5, .4, 2][k], z = pan((k - 2) * .35, g.z || g.raus || A.aus), e = gain(1, z); if (g.ev(3) > .02) { var h = gain(g.ev(3)); e.connect(h); h.connect(g.ec || A.echo); }
      if (k === 3) { A.rausch(t, .28 * v, .02 + d * .5, 'highpass', 3500 + m[k] * 5000, e); return; } var o = c.createOscillator(), a = c.createGain(); o.type = k === 2 ? 'triangle' : 'sine'; o.frequency.setValueAtTime(f * (k === 1 ? .6 : 1.5), t); o.frequency.exponentialRampToValueAtTime(k === 1 ? f * 1.9 : f, t + (k === 1 ? .07 : .018)); a.gain.setValueAtTime(.5 * v, t); a.gain.exponentialRampToValueAtTime(.001, t + d); o.connect(a); a.connect(e); o.start(t); o.stop(t + d + .02);
      if (k === 4) A.ton(t, f * 2.76, .03, { typ: 'sine', v: .1 * v, cut: 9000, z: e }); if (k < 3) A.rausch(t, .12 * v, .008, 'bandpass', 2400, e);
    }
    return {
      lage: function (x) { if (x) { m = x[0]; s = x[1]; } return [m, s]; }, neu: function () { wuerfel(); m = m.map(function () { return rnd(.12, .95); }); g.setz(1, rnd(.15, .8)); g.setz(2, rnd(.35, .9)); }, werte: function () { return [['TUNE', (g.ev(0) >= .5 ? '+' : '') + Math.round((g.ev(0) - .5) * 24) + ' st'], ['DECAY', pz(g.ev(1))], ['BUSY', pz(g.ev(2))], ['SPACE', pz(g.ev(3))]]; }, an: function () {}, aus: function () {},
      schlag: function (t, l, v) { if (l < 2) return false; schlag(l === 2 ? 3 : l === 4 ? 4 : wahl([0, 0, 1, 2]), t, v); return true; }, note: function (t, m, d, v) { schlag(mod(m, 5), t, v); },
      schritt: function (n, t) { an = mod(n, 16); if (t !== null && n % 4 === 0) A.kick(t, .5, g.z); if (!g.seq) s.forEach(function (a, k) { if (a[an] > 1 - g.ev(2)) schlag(k, t === null ? null : t + (an % 2 ? .12 * g.sek : 0) + (g.tog ? Math.random() * .035 : 0), .5 + a[an] * .5); }); },
      bild: function (x, p, W, H) {
        N.forEach(function (w, k) {
          var cx = 88 + k * 176, le = Math.exp(-seit(sp[k]) * 8), y = 46 - le * 6, h = 100, i, u = y + h, v = u - 8 - m[k] * 70 + Math.sin(Date.now() / 60) * le * 5; x.save(); var f = new Path2D(); f.moveTo(cx - 20, y); f.lineTo(cx - 20, y + 10); f.quadraticCurveTo(cx - 46, y + 20, cx - 46, y + 38); f.lineTo(cx - 46, u); f.lineTo(cx + 46, u); f.lineTo(cx + 46, y + 38); f.quadraticCurveTo(cx + 46, y + 20, cx + 20, y + 10); f.lineTo(cx + 20, y); f.closePath(); x.clip(f); x.fillStyle = '#160e33'; x.fillRect(cx - 50, y, 100, h); x.fillStyle = FA[k]; x.globalAlpha = .55 + le * .45; x.fillRect(cx - 50, v, 100, u - v); x.restore(); x.strokeStyle = le > .2 ? '#ffffff' : FA[k]; x.lineWidth = 2.5; x.stroke(f); txt(x, w, cx, 170, FA[k], 22, 'center');
          for (i = 0; i < 16; i++) { x.fillStyle = s[k][i] > 1 - g.ev(2) ? (i === an ? '#ffffff' : FA[k]) : i === an ? F.pink : '#241a55'; x.fillRect(cx - 76 + i * 9.6, 184, 7.6, 14); }
        });
      },
      pegel: function () { return Math.exp(-seit(Math.max.apply(null, sp)) * 8) * .9; },
      tipp: function (u, v, erst) { var k = idx(u, 5); if (v * 220 > 155) return; m[k] = kl((138 - v * 220) / 70); if (erst) A.bereit(function () { schlag(k, A.ctx.currentTime + .01, 1); }); }
    };
  };

  M['lactic-acid'] = function (g) {
    var SK = [0, 2, 3, 5, 7, 8, 10, 12, 14, 15], no = [0, 0, 7, 2, 0, -1, 0, 4, 0, 7, -1, 0, 1, 0, 9, 5], ak = [1, 0, 1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0], sl = [0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0], an = 0, sp = -9;
    return {
      lage: function (x) { if (x) { no = x[0]; ak = x[1]; sl = x[2]; } return [no, ak, sl]; }, neu: function () { no = no.map(function (_, i) { return i && Math.random() < .2 ? -1 : Math.random() < .45 ? 0 : Math.floor(Math.random() * 10); }); ak = ak.map(function () { return Math.random() < .3 ? 1 : 0; }); sl = sl.map(function () { return Math.random() < .28 ? 1 : 0; }); g.setz(0, rnd(.15, .65)); g.setz(1, rnd(.45, .95)); g.setz(2, rnd(.3, .9)); g.setz(3, rnd(.15, .8)); },
      werte: function () { return [['CUTOFF', Math.round(band(g.ev(0), 90, 3200)) + ' Hz'], ['RESO', pz(g.ev(1))], ['ENV', pz(g.ev(2))], ['DECAY', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, o = this.o = c.createOscillator(), a = this.f = c.createBiquadFilter(), b = this.f2 = c.createBiquadFilter(), v = this.v = gain(0), w = c.createWaveShaper(); w.curve = verzerr(function (q) { return Math.tanh(q * 2.4) * .55; }); w.oversample = '2x'; o.type = g.tog ? 'square' : 'sawtooth'; o.frequency.value = 55; o.connect(b); b.connect(a); a.connect(v); v.connect(w); w.connect(z); var e = gain(.35); w.connect(e); e.connect(g.ec || A.echo); b.Q.value = .5; o.start(); },
      aus: function () { try { this.o.stop(); } catch (e) {} },
      schritt: function (n, t) {
        an = mod(n, 16); var q = no[an]; if (q >= 0 && !g.seq) sp = Date.now(); if (t === null) return; if (n % 4 === 0) A.kick(t, .7, g.z); if (n % 4 === 2) A.rausch(t, .1, .05, 'highpass', 8200, g.z); if (n % 8 === 4) A.rausch(t, .16, .1, 'bandpass', 1900, g.z, .6);
        this.o.type = g.tog ? 'square' : 'sawtooth'; if (g.seq) return; if (q < 0) { this.v.gain.setTargetAtTime(0, t, .008); return; } var gl = sl[mod(an - 1, 16)] && no[mod(an - 1, 16)] >= 0, a = ak[an], lo = band(g.ev(0), 90, 3200), ho = Math.min(9500, lo * Math.pow(2, g.ev(2) * 3.6 + a * .8)), d = .03 + g.ev(3) * .3, s = this;
        if (gl) s.o.frequency.setTargetAtTime(hz(33 + SK[q]), t, .022); else s.o.frequency.setValueAtTime(hz(33 + SK[q]), t);
        [s.f, s.f2].forEach(function (f, i) { f.Q.setTargetAtTime(i ? 1 + g.ev(1) * 3 : 1 + g.ev(1) * 21, t, .01); if (!gl || a) f.frequency.setValueAtTime(ho, t); f.frequency.setTargetAtTime(lo, t + .003, d / (a ? 3.5 : 2.4)); });
        s.v.gain.setTargetAtTime(a ? .8 : .5, t, .002); if (!sl[an]) s.v.gain.setTargetAtTime(0, t + g.sek * .55, .012);
      },
      bild: function (x, p, W, H) { var br = W / 16, i; function Y(q) { return 196 - q * 15; } for (i = 0; i < 16; i++) { if (i === an) { x.fillStyle = 'rgba(122,92,255,.28)'; x.fillRect(i * br, 40, br, H); } var q = no[i], r = no[(i + 1) % 16], f = ak[i] ? F.pink : F.gelb; if (q < 0) continue; if (sl[i] && r >= 0 && i < 15) { x.strokeStyle = f; x.globalAlpha = .7; x.lineWidth = 11; x.lineCap = 'round'; x.beginPath(); x.moveTo((i + .5) * br, Y(q)); x.bezierCurveTo((i + 1) * br, Y(q), (i + 1) * br, Y(r), (i + 1.5) * br, Y(r)); x.stroke(); x.globalAlpha = 1; x.lineCap = 'butt'; } var gr = i === an ? 13 + 7 * Math.exp(-seit(sp) * 8) : 10; x.fillStyle = i === an ? '#ffffff' : f; x.beginPath(); x.arc((i + .5) * br, Y(q), gr, 0, TAU); x.fill(); } },
      sparsam: function () { no = [0, -1, -1, 0, -1, -1, 5, -1, 0, -1, -1, 2, -1, -1, 7, -1]; ak = [1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0]; sl = no.map(function () { return 0; }); },
      note: function (t, m, d, v) { var s = this, lo = band(g.ev(0), 90, 3200), ho = Math.min(9500, lo * Math.pow(2, g.ev(2) * 3.6)); if (!s.o) return; sp = Date.now(); s.o.frequency.setValueAtTime(hz(m > 50 ? m - 12 : m), t); [s.f, s.f2].forEach(function (f, i) { f.Q.setTargetAtTime(i ? 1 + g.ev(1) * 3 : 1 + g.ev(1) * 21, t, .01); f.frequency.setValueAtTime(ho, t); f.frequency.setTargetAtTime(lo, t + .003, (.03 + g.ev(3) * .3) / 2.4); }); s.v.gain.setTargetAtTime(.65 * v, t, .002); s.v.gain.setTargetAtTime(0, t + Math.max(.04, d), .012); },
      pegel: function () { return g.seq ? Math.exp(-seit(sp) * 5) : no[an] < 0 ? 0 : Math.exp(-seit(sp) * 5) * (ak[an] ? 1 : .65); },
      tipp: function (u, v, erst) { var i = idx(u, 16), q = Math.round((196 - v * 220) / 15); q = Math.max(0, Math.min(9, q)); if (erst && no[i] === q) { if (!ak[i]) ak[i] = 1; else { ak[i] = 0; no[i] = -1; } } else no[i] = q; }
    };
  };

  M['tri-moo'] = function (g) {
    var A1 = [[33, [57, 60, 64]], [29, [57, 60, 65]], [36, [55, 60, 64]], [31, [55, 59, 62]]], b = [1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 1], m = [0, 2, 4, 7, 4, 2, 5, 4], sp = [-9, -9, -9], ty = ['sawtooth', 'sawtooth', 'square'], N = ['BULL', 'COW', 'CALF'], FA = [F.mint, '#b79bff', F.gelb], SK = [0, 3, 5, 7, 10, 12, 15, 17];
    return {
      lage: function (x) { if (x) { A1 = x[0]; b = x[1]; m = x[2]; } return [A1, b, m]; }, neu: function () { A1 = wahl([[[33, [57, 60, 64]], [29, [57, 60, 65]], [36, [55, 60, 64]], [31, [55, 59, 62]]], [[38, [57, 60, 65]], [34, [58, 62, 65]], [36, [55, 60, 64]], [33, [57, 61, 64]]], [[28, [55, 59, 64]], [36, [55, 60, 64]], [31, [55, 59, 62]], [26, [54, 57, 62]]]]); b = b.map(function (_, i) { return i === 0 || Math.random() < .42 ? 1 : 0; }); m = m.map(function () { return Math.floor(Math.random() * 8); }); ty = ty.map(function () { return wahl(['sawtooth', 'square', 'triangle']); }); g.setz(3, rnd(.2, .9)); },
      werte: function () { return [['BULL', pz(g.ev(0))], ['COW', pz(g.ev(1))], ['CALF', pz(g.ev(2))], ['TONE', pz(g.ev(3))]]; }, an: function () {}, aus: function () {},
      schritt: function (n, t) {
        var i = mod(n, 16), a = A1[mod(Math.floor(n / 16), 4)], cu = band(g.ev(3), 300, 6500), s = g.sek; if (b[i]) sp[0] = Date.now(); if (i % 8 === 0 || i === 6) sp[1] = Date.now(); if (i % 2 === 0) sp[2] = Date.now(); if (t === null) return; beat(n, t, g.z, .8); if (g.seq) return;
        if (b[i]) A.ton(t, hz(a[0]), s * .9, { typ: ty[0], v: .42 * g.ev(0), cut: cu, zu: 160, z: g.z }); if (i % 8 === 0 || i === 6) a[1].forEach(function (q, k) { A.ton(t, hz(q), s * (i === 6 ? 1.6 : 4.5), { typ: ty[1], v: .13 * g.ev(1), cut: cu * .8, zu: 300, z: pan((k - 1) * .6, g.z), echo: true }); });
        if (i % 2 === 0) { var z = hz(a[0] % 12 + 72 + SK[m[mod(n / 2, 8)]]); A.ton(t, z, s * .7, { typ: ty[2], v: .11 * g.ev(2), cut: cu * 1.3, zu: 700, z: g.z, echo: true }); if (g.tog) A.ton(t + s, z * 2, s * .5, { typ: ty[2], v: .07 * g.ev(2), cut: cu, z: pan(.5, g.z), echo: true }); }
      },
      bild: function (x, p, W, H) { var T = Date.now() / 1000; N.forEach(function (w, k) { var o = k * W / 3 + 8, br = W / 3 - 16, le = Math.exp(-seit(sp[k]) * 5), i, s = [], f = [2, 4, 8][k]; x.fillStyle = 'rgba(51,32,95,.35)'; x.fillRect(o, 46, br, 166); for (i = 0; i <= br; i += 2) { var u = mod(i / br * f + T * .6, 1), y = ty[k] === 'square' ? (u < .5 ? .8 : -.8) : ty[k] === 'triangle' ? 1 - 4 * Math.abs(u - .5) : 1 - 2 * u; s.push([o + i, 168 - y * 24 * g.ev(k) * (.35 + le * .65)]); } linie(x, s, FA[k], 2.4); kopfbild(x, o + br / 2, 100 - le * 10, [104, 84, 60][k] + le * 8); txt(x, w, o + 10, 68, FA[k], 22); }); },
      note: function (t, m, d, v) { var cu = band(g.ev(3), 300, 6500); sp = [Date.now(), Date.now(), Date.now()]; A.ton(t, hz(m - 12), d, { typ: ty[0], v: .3 * v * g.ev(0), cut: cu, zu: 160, z: g.z }); A.ton(t, hz(m), d * 1.2, { typ: ty[1], v: .2 * v * g.ev(1), cut: cu * .8, zu: 300, z: g.z, echo: true }); A.ton(t, hz(m + 12), d, { typ: ty[2], v: .12 * v * g.ev(2), cut: cu * 1.3, zu: 700, z: pan(rnd(-.5, .5), g.z), echo: true }); },
      pegel: function () { return Math.max(Math.exp(-seit(sp[0]) * 5) * g.ev(0), Math.exp(-seit(sp[1]) * 4) * g.ev(1)); }
    };
  };

  M['milky-way'] = function (g) {
    var AK = [[45, 52, 57, 60, 64, 71], [41, 53, 57, 60, 64, 69], [48, 52, 55, 60, 64, 67], [43, 50, 55, 59, 62, 69]], nr = 0, eig = null, en = 0, stern = []; for (var i = 0; i < 70; i++) stern.push([Math.random(), Math.random(), Math.random()]);
    return {
      lage: function (x) { if (x) { AK = x[0]; } return [AK]; }, neu: function () { var v = Math.round(rnd(-4, 4)); AK = wahl([[[45, 52, 57, 60, 64, 71], [41, 53, 57, 60, 64, 69], [48, 52, 55, 60, 64, 67], [43, 50, 55, 59, 62, 69]], [[38, 50, 57, 60, 65, 72], [34, 50, 53, 58, 65, 69], [41, 53, 57, 60, 64, 72], [36, 52, 55, 60, 64, 67]], [[40, 52, 55, 59, 62, 66], [36, 52, 55, 59, 64, 67], [43, 50, 55, 59, 62, 69], [38, 50, 54, 57, 62, 69]]]).map(function (a) { return a.map(function (q) { return q + v; }); }); g.setz(0, rnd(.15, .85)); g.setz(1, Math.random()); if (this.zeig) this.zeig(); },
      werte: function () { return [['BRIGHT', pz(g.ev(0))], ['DRIFT', pz(g.ev(1))], ['SPACE', pz(g.ev(2))], ['SUB', pz(g.ev(3))]]; },
      an: function (z) { var s = this, c = A.ctx; s.f = c.createBiquadFilter(); s.f.Q.value = 1.2; s.e = gain(0); s.f.connect(z); s.f.connect(s.e); s.e.connect(g.ec || A.echo); s.s = c.createOscillator(); s.sg = gain(0, z); s.s.connect(s.sg); s.s.start(); s.o = AK[nr].map(function (q, i) { return [-1, 1].map(function (d) { var o = c.createOscillator(); o.type = i % 2 ? 'triangle' : 'sawtooth'; o.frequency.value = hz(q); o.connect(gain(i % 2 ? .11 : .055, pan(d * (.3 + i * .12), s.f))); o.start(); return o; }); }); },
      aus: function () { this.o.forEach(function (p) { p.forEach(function (o) { try { o.stop(); } catch (e) {} }); }); try { this.s.stop(); } catch (e) {} },
      schritt: function (n, t) { if (n % 32 === 0 && !g.tog) nr = mod(n / 32, 4); if (t === null) return; if (!g.seq) eig = null; var a = eig || AK[nr], T = n * g.sek, d = g.ev(1); this.o.forEach(function (p, i) { p.forEach(function (o, k) { o.frequency.setTargetAtTime(hz(a[i]), t, .25); o.detune.setTargetAtTime((k ? 1 : -1) * (3 + d * 14) + Math.sin(T * (.3 + i * .13) + k * 2) * d * 22, t, .15); }); }); this.f.frequency.setTargetAtTime(band(g.ev(0), 250, 6000) * (1 + .35 * Math.sin(T * .4)), t, .15); this.e.gain.setTargetAtTime(g.ev(2) * 1.1, t, .1); this.s.frequency.setTargetAtTime(hz(a[0] - 12), t, .1); this.sg.gain.setTargetAtTime(g.ev(3) * .45, t, .1); if (n % 8 === 4 && Math.random() < g.ev(2)) A.ton(t, hz(wahl(a.slice(2)) + 24), .05, { typ: 'sine', v: .06, cut: 9000, z: pan(rnd(-1, 1), g.z), echo: true }); },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, i, s = []; stern.forEach(function (q) { x.globalAlpha = .25 + .75 * Math.abs(Math.sin(T * (.4 + q[2]) + q[0] * 9)) * (.3 + g.ev(0) * .7); x.fillStyle = q[2] > .8 ? F.gelb : '#e8e0ff'; x.fillRect(mod(q[0] - T * .004 * (1 + q[2] * 3), 1) * W, 42 + q[1] * 170, 1.5 + q[2] * 2.5, 1.5 + q[2] * 2.5); }); x.globalAlpha = 1; function Y(u) { return 128 + Math.sin(u * 5 + T * .35) * 34 + Math.sin(u * 11 - T * .5) * 14 * g.ev(1); } for (i = 0; i <= W; i += 6) s.push([i, Y(i / W)]); [26, 14].forEach(function (d) { x.globalAlpha = .16; x.beginPath(); s.forEach(function (q, k) { k ? x.lineTo(q[0], q[1]) : x.moveTo(q[0], q[1]); }); x.strokeStyle = '#b79bff'; x.lineWidth = d * (1 + g.ev(3)); x.stroke(); }); x.globalAlpha = 1; linie(x, s, '#b79bff', 2); for (i = 0; i < 6; i++) { var u = mod(i / 6 + T * .02, 1.1) - .05, gr = [78, 46, 60, 40, 54, 44][i]; x.save(); x.translate(u * W, Y(u) - 26 + Math.sin(T + i * 2) * 8); x.rotate(Math.sin(T * .5 + i) * .35 * (.3 + g.ev(1))); kopfbild(x, 0, 0, gr); x.restore(); } if (g.tog) txt(x, 'HOLD', W - 20, 206, F.gelb, 24, 'right'); },
      note: function (t, m) { if (!eig) eig = AK[nr].slice(); if (eig.indexOf(m) >= 0) return; en = en % 5 + 1; eig[en] = m; if (this.o) this.o[en].forEach(function (o) { o.frequency.setTargetAtTime(hz(m), t, .06); }); A.ton(t, hz(m + 12), .1, { typ: 'triangle', v: .07, cut: 5000, z: g.z, echo: true }); },
      pegel: function () { return .35 + .3 * g.ev(0) + .15 * Math.sin(Date.now() / 700); }
    };
  };

  M['moochla'] = function (g) {
    var SK = [0, 3, 5, 7, 10, 12, 15, 17, 19], ri = [4, 1, 6, 3, 0, 5, 2, 7], an = 0, sp = -9, ch = 0, ks = '';
    function falt(v) { var k = 1 + (g.ev(1) + (g.tog ? ch * .5 : 0)) * 6; return Math.sin(v * k * 1.57); } function de() { return .06 + g.ev(2) * .7; }
    return {
      lage: function (x) { if (x) { ri = x[0]; } return [ri]; }, neu: function () { ri = ri.map(function () { return Math.floor(Math.random() * 9); }); g.setz(0, rnd(.1, .8)); g.setz(1, rnd(.1, 1)); g.setz(2, rnd(.15, .8)); g.setz(3, Math.random()); }, werte: function () { return [['TUNE', Math.round(hz(40 + g.ev(0) * 24)) + ' Hz'], ['FOLD', pz(g.ev(1))], ['DECAY', Math.round(de() * 1000) + ' ms'], ['CHAOS', pz(g.ev(3))]]; },
      an: function (z) { var w = this.w = A.ctx.createWaveShaper(), l = this.l = A.ctx.createBiquadFilter(); w.oversample = '4x'; w.connect(l); l.connect(gain(.5, z)); var e = gain(.4); l.connect(e); e.connect(g.ec || A.echo); ks = ''; }, aus: function () {},
      schritt: function (n, t) {
        if (g.seq) { if (t !== null) this.kurve(); return; } if (n % 2 && Math.random() > g.ev(3) * .7) return; ch = Math.random() * 2 - 1; an = Math.random() < g.ev(3) * .5 ? Math.floor(Math.random() * 8) : (an + 1) % 8; sp = Date.now(); if (t === null) return; if (n % 8 === 0) A.kick(t, .45, g.z);
        this.kurve(); this.ping(t, 40 + Math.round(g.ev(0) * 24) + SK[ri[an]]);
      },
      kurve: function () { var k = (g.ev(1) + (g.tog ? ch * .5 : 0)).toFixed(2); if (k !== ks) { ks = k; this.w.curve = verzerr(falt); } },
      note: function (t, m) { if (!this.w) return; ch = Math.random() * 2 - 1; an = (an + 1) % 8; sp = Date.now(); this.ping(t, m + Math.round((g.ev(0) - .4) * 2) * 12); },
      ping: function (t, no) {
        var c = A.ctx, o = c.createOscillator(), m = c.createOscillator(), mg = c.createGain(), e = c.createGain(), f = hz(no), d = de(); o.type = 'sine'; o.frequency.value = f; m.frequency.value = f * 1.5; mg.gain.setValueAtTime(f * g.ev(3) * 1.8, t); mg.gain.exponentialRampToValueAtTime(1, t + d); m.connect(mg); mg.connect(o.frequency);
        e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(.95, t + .003); e.gain.exponentialRampToValueAtTime(.001, t + d); this.l.frequency.setValueAtTime(7000, t); this.l.frequency.exponentialRampToValueAtTime(500, t + d); o.connect(e); e.connect(this.w); o.start(t); m.start(t); o.stop(t + d + .02); m.stop(t + d + .02);
      },
      bild: function (x, p, W, H) { var s = [], i, le = Math.exp(-seit(sp) / de() * 2), T = Date.now() / 1000; for (i = 0; i <= 560; i += 2) { var u = i / 560 * 3 - T * .3; s.push([16 + i, 126 - falt(Math.sin(TAU * u) * (.35 + le * .65)) * 62]); } linie(x, s, F.gelb, 2.6); var cx = 730, cy = 126, P = ri.map(function (q, k) { var w = k / 8 * TAU - 1.57, r = 26 + q * 6; return [cx + Math.cos(w) * r * 1.35, cy + Math.sin(w) * r]; }); x.strokeStyle = F.grid; x.lineWidth = 1.5; [40, 78].forEach(function (r) { x.beginPath(); x.ellipse(cx, cy, r * 1.35, r, 0, 0, TAU); x.stroke(); }); linie(x, P.concat([P[0]]), null, 2); P.forEach(function (q, k) { x.fillStyle = k === an ? F.pink : F.mint; x.beginPath(); x.arc(q[0], q[1], k === an ? 8 + le * 6 : 5, 0, TAU); x.fill(); }); if (g.tog) { x.strokeStyle = '#ff9a3d'; x.lineWidth = 5; x.beginPath(); x.moveTo(P[an][0], P[an][1]); x.quadraticCurveTo(600, 230, 470, 126); x.stroke(); } },
      pegel: function () { return Math.exp(-seit(sp) / de() * 2); },
      sparsam: function () { ri = [0, 0, 5, 2, 0, 3, 0, 4]; },
      tipp: function (u, v) { var a = (u * 880 - 730) / 1.35, b = v * 220 - 126, r = Math.hypot(a, b); if (r > 95) return; ri[mod(Math.round((Math.atan2(b, a) + 1.57) / TAU * 8), 8)] = Math.max(0, Math.min(8, Math.round((r - 26) / 6))); }
    };
  };

  M['hay-wire'] = function (g) {
    var SK = [0, 3, 5, 7, 10, 12, 15], h = [2, 5, 1, 6, 3, 4, 0, 5], ho = [1, 2, 1, 3, 1, 2, 1, 4], an = 0, rest = 1, sp = -9, von = 0;
    return {
      lage: function (x) { if (x) { h = x[0]; ho = x[1]; } return [h, ho]; }, neu: function () { h = h.map(function () { return Math.floor(Math.random() * 7); }); ho = ho.map(function () { return 1 + Math.floor(Math.random() * 4); }); g.setz(2, Math.random()); g.setz(3, Math.random() * .7); }, werte: function () { return [['SPEED', ['1/4', '1/8', '1/16'][idx(g.ev(0), 3)]], ['LENGTH', pz(g.ev(1))], ['HOPS', pz(g.ev(2))], ['HAYWIRE', pz(g.ev(3))]]; }, an: function () {}, aus: function () {},
      schritt: function (n, t) { var r = [4, 2, 1][idx(g.ev(0), 3)]; if (t !== null) beat(n, t, g.z, .7); if (n % r) return; if (--rest <= 0) { von = an; an = Math.random() < g.ev(3) ? Math.floor(Math.random() * 8) : (an + 1) % 8; rest = 1 + Math.round((ho[an] - 1) * g.ev(2) * 1.6); } else von = an; sp = Date.now(); if (t === null) return; var f = hz(45 + SK[h[an]] + (rest % 2 ? 0 : 12)), l = (.08 + g.ev(1) * 1.2) * r * g.sek; if (D.jam && D.jam.spiele(g, 'note', t, 45 + SK[h[an]] + (rest % 2 ? 0 : 12), l, .8)) return; if (g.tog) A.ton(t, f * 2, Math.min(l, .5), { typ: 'triangle', v: .3, cut: 5000, zu: 500, z: g.z, echo: true }); else A.ton(t, f, l, { typ: 'sawtooth', v: .26, cut: 2600, zu: 350, z: g.z, echo: true }); },
      bild: function (x, p, W, H) { var br = W / 8, d = [4, 2, 1][idx(g.ev(0), 3)] * g.sek, u = kl(seit(sp) / Math.min(.22, d)), i, k; function Y(q) { return 190 - (h[q] + 1) * 12; } for (i = 0; i < 8; i++) { for (k = 0; k <= h[i]; k++) { x.fillStyle = i === an ? '#ffd75c' : '#b98a2e'; x.fillRect(i * br + 14, 191 - (k + 1) * 12, br - 28, 10); x.fillStyle = i === an ? '#c2902a' : '#7d5a18'; x.fillRect(i * br + 30, 191 - (k + 1) * 12, 3, 10); x.fillRect((i + 1) * br - 33, 191 - (k + 1) * 12, 3, 10); } for (k = 0; k < ho[i]; k++) { x.fillStyle = i === an ? F.pink : F.v2; x.fillRect(i * br + br / 2 - ho[i] * 7 + k * 14 + 2, 198, 10, 7); } } var cx = (von + (an - von) * u + .5) * br, cy = Y(von) + (Y(an) - Y(von)) * u - Math.sin(u * Math.PI) * 32; kopfbild(x, cx, cy - 26, 62); },
      pegel: function () { return Math.exp(-seit(sp) * 6) * (.4 + h[an] / 10); }, tipp: function (u, v) { h[idx(u, 8)] = Math.max(0, Math.min(6, Math.round((190 - v * 220) / 12) - 1)); }
    };
  };

  M['cow-lapse'] = function (g) {
    var or = [], pi = [], ho = [], an = 0, sp = -9, roh = [], buf = null, rueck = null, bs = 0; for (var i = 0; i < 16; i++) { or.push(i); pi.push(0); ho.push(Math.random()); }
    function wuerfel() { or = or.map(function () { return Math.floor(Math.random() * 16); }); pi = pi.map(function () { return wahl([-12, -7, -5, 3, 5, 7, 12]); }); ho = ho.map(function () { return Math.random(); }); } wuerfel(); for (i = 0; i < 16; i++) roh.push([1, .3, .55, .35, .9, .4, .6, .3, 1, .45, .5, .7, .9, .3, .65, .5][i]);
    function quelle(i) { return ho[i] < g.ev(1) ? or[i] : i; } function wh(i) { return ho[(i + 5) % 16] < g.ev(0) ? 2 + Math.floor(ho[i] * 3) : 1; } function to(i) { return ho[(i + 9) % 16] < g.ev(2) ? pi[i] : 0; }
    function baue() { var c = A.ctx, n = c.sampleRate, L = Math.round(16 * g.sek * n), i, q, d; buf = c.createBuffer(1, L, n); d = buf.getChannelData(0); function da(s, f) { var a = Math.floor(s * g.sek * n); for (i = 0; i < n * .45 && a + i < L; i++) d[a + i] += f(i / n); } [0, 4, 8, 12].forEach(function (s) { da(s, function (t) { return (D.jam ? 0 : .8) * Math.sin(TAU * (46 * t + 2.6 * (1 - Math.exp(-t * 45)))) * Math.exp(-t * 11); }); }); [4, 12].forEach(function (s) { da(s, function (t) { return (Math.random() - .5) * .8 * Math.exp(-t * 20); }); }); for (q = 0; q < 16; q += 2) da(q, function (t) { return (Math.random() - .5) * .22 * Math.exp(-t * 60); }); [[0, 45], [3, 57], [6, 60], [9, 64], [11, 57], [14, 67]].forEach(function (m) { var f = hz(m[1]); da(m[0], function (t) { return .22 * (2 * mod(f * t, 1) - 1) * Math.exp(-t * 7) + .2 * Math.sin(TAU * f * 2 * t) * Math.exp(-t * 10); }); }); rueck = c.createBuffer(1, L, n); var r = rueck.getChannelData(0); for (i = 0; i < L; i++) r[i] = d[L - 1 - i]; }
    return {
      lage: function (x) { if (x) { or = x[0]; pi = x[1]; ho = x[2]; } return [or, pi, ho]; }, neu: function () { wuerfel(); g.setz(0, Math.random()); g.setz(1, rnd(.2, 1)); g.setz(2, Math.random() * .8); }, werte: function () { return [['REPEAT', pz(g.ev(0))], ['SHUFFLE', pz(g.ev(1))], ['PITCH', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { if (!g.kop && (!buf || bs !== g.sek)) { baue(); bs = g.sek; } this.n = gain(1, z); this.t = gain(0, z); }, aus: function () {},
      schritt: function (n, t) { an = mod(n, 16); sp = Date.now(); if (t === null) return; if (!g.kop && bs !== g.sek) { baue(); bs = g.sek; } this.n.gain.setTargetAtTime(g.ev(3), t, .01); this.t.gain.setTargetAtTime(1 - g.ev(3), t, .01); var s = g.sek, q = quelle(an), w = wh(an), r = Math.pow(2, to(an) / 12), k, c = A.ctx, self = this; if (g.kop) { if (g.bd) { var zu = mod(an - q, 16), du = s / w; if (!zu && (g.tog || r > 1.001)) zu = 16; for (k = 0; k < w; k++) g.bd.spiel({ t: t + k * du, o: zu * s + k * du - (g.tog ? s : 0), d: du, r: g.tog ? -r : r, g: 1, p: 0, a: .003, z: .004 }); } return; } function stueck(b, of, ra, zt, du, z) { var o = c.createBufferSource(), e = c.createGain(); o.buffer = b; o.playbackRate.value = ra; e.gain.setValueAtTime(0, zt); e.gain.linearRampToValueAtTime(1, zt + .002); e.gain.setValueAtTime(1, zt + du - .003); e.gain.linearRampToValueAtTime(0, zt + du); o.connect(e); e.connect(z); o.start(zt, of); o.stop(zt + du + .01); } for (k = 0; k < w; k++) stueck(g.tog ? rueck : buf, g.tog ? (15 - q) * s : q * s, r, t + k * s / w, s / w, self.n); stueck(buf, an * s, 1, t, s, self.t); },
      bild: function (x, p, W, H) { var br = W / 16, i, k, j; for (i = 0; i < 16; i++) { var q = quelle(i), w = wh(i), to2 = to(i), neu = q !== i || w > 1 || to2, a = i === an, o = i * br + 3, b = br - 6, le = a ? Math.exp(-seit(sp) * 6) : 0, y = 124 - to2 * 2.6; x.fillStyle = a ? F.pink : neu ? 'rgba(255,61,139,.38)' : 'rgba(91,47,156,.45)'; x.fillRect(o, y - 56, b, 112); for (k = 0; k < w; k++) for (j = 0; j < b / w - 3; j += 3) { var u = g.tog ? 1 - j / (b / w) : j / (b / w), v = roh[q] * Math.exp(-u * 2.4) * (.6 + .4 * Math.abs(Math.sin(j * 1.7 + q))) * (46 + le * 8); x.fillStyle = a ? '#ffffff' : neu ? '#ffb3d1' : F.mint; x.fillRect(o + k * b / w + j + 2, y - v, 2, v * 2); } txt(x, String(q + 1), i * br + br / 2, 208, neu ? F.gelb : F.nul, 20, 'center'); } },
      pegel: function () { return roh[quelle(an)] * Math.exp(-seit(sp) * 5); }
    };
  };

  M['cow-rus'] = function (g) {
    return {
      neu: function () { g.setz(0, rnd(.2, 1)); g.setz(1, rnd(.05, .8)); g.setz(2, rnd(.3, 1)); g.setz(3, rnd(.4, 1)); }, werte: function () { return [['DEPTH', pz(g.ev(0))], ['RATE', band(g.ev(1), .08, 6).toFixed(1) + ' Hz'], ['WIDTH', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, s = this, n = s.e = gain(1); s.t = gain(1, z); n.connect(s.t); s.v = []; [-1, 1, -1, 1].forEach(function (d, i) { var de = c.createDelay(.06), p = pan(0, z), h = gain(0, p); de.delayTime.value = .012 + i * .004; n.connect(de); de.connect(h); s.v.push({ d: de, p: p, g: h, r: d, i: i }); }); s.a = A.flaeche([45, 57, 60, 64, 69], 2600, n, 2); s.a.g.gain.value = .13; }, aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) { if (t === null) return; var s = this, q, f = band(g.ev(1), .08, 6), m = g.ev(3); beat(n, t, g.z, .5); if (n % 8 === 0) A.ton(t, hz([69, 72, 76, 71][mod(n / 8, 4)]), .3, { typ: 'triangle', v: .25, cut: 5000, z: s.e }); s.t.gain.setTargetAtTime(1 - m * .5, t, .02); s.v.forEach(function (v) { v.g.gain.setTargetAtTime(m * (v.i < 2 ? .85 : g.tog ? .7 : 0), t, .03); if (v.p.pan) v.p.pan.setTargetAtTime(v.r * g.ev(2), t, .03); for (q = 0; q < 4; q++) v.d.delayTime.setTargetAtTime(.014 + v.i * .004 + Math.sin(TAU * f * (n + q / 4) * g.sek + v.i * 1.9) * .0075 * g.ev(0), t + q * g.sek / 4, .012); }); },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, l = 150 + g.ev(2) * 440 * (.45 + .55 * g.ev(3)), f = band(g.ev(1), .08, 6), v = Math.sin(TAU * f * T) * g.ev(0) * 26; if (g.tog) { x.globalAlpha = .45; kuh(x, 430 + v, 118, l, 66, F.rosa, T); x.globalAlpha = .45; kuh(x, 430 - v, 130, l, 66, '#b79bff', T); x.globalAlpha = 1; } kuh(x, 430, 124 + v * .15, l + v, 66, F.mint, T); txt(x, 'L', 18, 206, F.nul, 26); txt(x, 'R', W - 18, 206, F.nul, 26, 'right'); }, pegel: function () { return .2 + g.ev(2) * g.ev(3) * .7; }
    };
  };

  /* Echos werden einzeln gespielt, dadurch darf jedes seine eigene Tonhöhe und Seite haben */
  function zupf(t, f, v, seite, cut) { A.ton(t, f, .09, { typ: 'sawtooth', v: v, cut: cut || 3200, zu: 500, z: seite ? pan(seite, g0.z) : g0.z }); } var g0 = null;
  M['herd-again'] = function (g) {
    var mel = [57, 0, 0, 64, 0, 0, 60, 0, 0, 0, 67, 0, 0, 0, 0, 0], ba = [], sp = -9, ZN = ['1/16', '1/8', '3/16', '1/4', '3/8', '1/2'], Z = [1, 2, 3, 4, 6, 8]; function ze(i) { return Z[idx(g.ev(i), 6)]; } function pt() { return Math.round((g.ev(3) - .5) * 14); }
    return {
      lage: function (x) { if (x) { mel = x[0]; } return [mel]; }, neu: function () { mel = mel.map(function (_, i) { return i === 0 || Math.random() < .2 ? wahl([57, 60, 62, 64, 67, 69]) : 0; }); g.setz(0, Math.random()); g.setz(1, Math.random()); g.setz(2, rnd(.3, .9)); g.setz(3, Math.random() < .5 ? .5 : rnd(.2, .9)); }, werte: function () { return [['A', ZN[idx(g.ev(0), 6)]], ['B', ZN[idx(g.ev(1), 6)]], ['REPEATS', String(Math.round(1 + g.ev(2) * 9))], ['PITCH', (pt() > 0 ? '+' : '') + pt() + ' st']]; }, an: function () {}, aus: function () {},
      schritt: function (n, t) { var m = mel[mod(n, 16)], k, r = Math.round(1 + g.ev(2) * 9); if (t !== null) beat(n, t, g.z, .55); if (t !== null && g.kop && g.echos) g.echos([ze(0) * g.sek, ze(1) * g.sek], .3 + g.ev(2) * .55, pt() * 100, g.tog, t); if (!m) return; sp = Date.now(); g0 = g; ba = ba.filter(function (b) { return Date.now() < b.t + 900; }); if (t !== null) zupf(t, hz(m), .3); [0, 1].forEach(function (s) { var d = ze(s) * g.sek; for (k = 1; k <= r; k++) { var se = (s ? 1 : -1) * (g.tog ? (k % 2 ? 1 : -1) : 1) * .85; ba.push({ t: Date.now() + k * d * 1000, s: se, k: k / r, h: k * pt() }); if (t !== null) zupf(t + k * d, hz(Math.min(100, m + k * pt())), .22 * Math.pow(.45 + g.ev(2) * .4, k), se, 3400 * Math.pow(.86, k)); } }); },
      bild: function (x, p, W, H) { var le = Math.exp(-seit(sp) * 5); [34, 62, 92].forEach(function (r, i) { x.strokeStyle = i % 2 ? F.pink : F.mint; x.globalAlpha = .25 + le * .6; x.lineWidth = 2.5; x.beginPath(); x.arc(440, 126, r + le * 8, i % 2 ? -.9 : 2.2, i % 2 ? .9 : 4.1); x.stroke(); }); x.globalAlpha = 1; x.fillStyle = F.pink; x.beginPath(); x.ellipse(440, 104 - le * 6, 27, 32, 0, 0, TAU); x.fill(); x.strokeStyle = F.gelb; x.lineWidth = 2; x.beginPath(); x.moveTo(420, 126 - le * 6); x.lineTo(428, 152 - le * 6); x.moveTo(460, 126 - le * 6); x.lineTo(452, 152 - le * 6); x.stroke(); kopfbild(x, 440, 160 - le * 6, 38); ba.forEach(function (b) { var a = (Date.now() - b.t) / 1000; if (a < 0 || a > .8) return; var cx = 440 + (b.s < 0 ? -1 : 1) * (100 + b.k * 300), cy = 126 - b.h * 1.6; x.globalAlpha = (1 - a / .8) * (1 - b.k * .55); x.fillStyle = b.s < 0 ? F.mint : '#b79bff'; x.beginPath(); x.ellipse(cx, Math.max(56, Math.min(196, cy)) - a * 16, 17 - b.k * 8 + a * 10, 20 - b.k * 9 + a * 10, 0, 0, TAU); x.fill(); x.globalAlpha = 1; }); txt(x, 'A', 18, 206, F.mint, 26); txt(x, 'B', W - 18, 206, '#b79bff', 26, 'right'); },
      pegel: function () { return Math.exp(-seit(sp) * 2.5) * .9; }
    };
  };

  M['deja-moo'] = function (g) {
    var SK = [-12, -7, -5, 0, 3, 5, 7, 10, 12, 15, 19, 24], mu = [], blitz = [], mel = [57, 0, 0, 0, 0, 0, 0, 0, 64, 0, 0, 0, 0, 0, 60, 0]; function eins() { return { h: Math.floor(Math.random() * 12), s: rnd(-1, 1), z: rnd(-.3, .3), l: Math.random() < .12 }; } for (var i = 0; i < 12; i++) { mu.push(eins()); blitz.push(-9); } function anz() { return Math.round(2 + g.ev(1) * 10); }
    function hoehe(q) { return SK[Math.max(0, Math.min(11, Math.round(3 + (q.h - 3) * g.ev(2) * 1.4)))]; }
    return {
      lage: function (x) { if (x) mu = x.map(function (q) { return { h: q[0], s: q[1], z: q[2], l: !!q[3] }; }); return mu.map(function (q) { return [q.h, q.s, q.z, q.l ? 1 : 0]; }); }, neu: function () { mu = mu.map(eins); }, werte: function () { return [['TIME', Math.round((.5 + g.ev(0) * 2.5) * g.sek * 1000) + ' ms'], ['REPEATS', String(anz())], ['SPREAD', pz(g.ev(2))], ['MEMORY', g.tog ? 'KEPT' : 'ROLLING']]; }, an: function () {}, aus: function () {},
      schritt: function (n, t) { var m = mel[mod(n, 16)], k, d = (.5 + g.ev(0) * 2.5) * g.sek, a = anz(); if (t !== null) beat(n, t, g.z, .55); if (t !== null && g.kop && g.bd) for (k = 0; k < a; k++) { var qm = mu[k], ra = Math.pow(2, hoehe(qm) / 12), le = g.sek + .012; if (!qm.l) g.bd.spiel({ t: t, o: Math.max((k + 1 + qm.z * .5) * d, le * (ra - 1) + .02), d: le, r: ra, g: .55 * Math.pow(.88, k), p: qm.s * .8, a: .012, z: .012 }); } if (!m) return; if (!g.tog) mu = mu.map(function (q) { return Math.random() < g.ev(3) ? eins() : q; }); g0 = g; if (t !== null) zupf(t, hz(m), .32); for (k = 0; k < a; k++) { var q = mu[k], v = (k + 1 + q.z * .5) * d; if (q.l) continue; (function (j, ms) { setTimeout(function () { blitz[j] = Date.now(); }, ms); })(k, v * 1000); if (t !== null) zupf(t + v, hz(m + hoehe(q)), .24 * Math.pow(.9, k), q.s * .8, 4200 * Math.pow(.93, k)); } },
      bild: function (x, p, W, H) { var a = anz(), br = W / a, k; x.fillStyle = F.grid; x.fillRect(0, 187, W, 2); for (k = 0; k < a; k++) { var q = mu[k], le = Math.exp(-seit(blitz[k]) * 5), cx = (k + .5 + q.z * .5) * br, cy = 172 - (hoehe(q) + 12) * 3.1, r = Math.min(19, br * .3) * (1 + le * .5); if (q.l) { x.strokeStyle = F.nul; x.setLineDash([4, 5]); x.lineWidth = 2; x.beginPath(); x.arc(cx, 172, r, 0, TAU); x.stroke(); x.setLineDash([]); continue; } x.strokeStyle = 'rgba(122,92,255,.5)'; x.lineWidth = 2; x.beginPath(); x.moveTo(cx, cy); x.lineTo(cx, 187); x.stroke(); var v = x.createRadialGradient(cx - r * .3, cy - r * .3, 1, cx, cy, r); v.addColorStop(0, '#ffffff'); v.addColorStop(.35, le > .15 ? F.gelb : ['#7dffe6', '#ff8dbb', '#b79bff'][k % 3]); v.addColorStop(1, '#2a1c5c'); x.fillStyle = v; x.beginPath(); x.arc(cx, cy, r, 0, TAU); x.fill(); } },
      pegel: function () { return Math.exp(-seit(Math.max.apply(null, blitz)) * 4); }, tipp: function (u, v, erst) { var k = idx(u, anz()), q = mu[k]; if (erst && v * 220 > 184) { q.l = !q.l; return; } var w = (172 - v * 220) / 3.1 - 12, b = 0; SK.forEach(function (s, i) { if (Math.abs(s - w) < Math.abs(SK[b] - w)) b = i; }); q.h = g.ev(2) > .05 ? 3 + (b - 3) / (g.ev(2) * 1.4) : b; q.l = false; }
    };
  };

  M['dub-bull'] = function (g) {
    var ak2 = [57, 60, 64], sp = -9, ks = '', Z = [2, 3, 4, 6, 8], ZN = ['1/8', '3/16', '1/4', '3/8', '1/2']; function ze() { return Z[idx(g.ev(0), 5)] * g.sek; } function fr() { return band(g.ev(1), 220, 4200); }
    return {
      lage: function (x) { if (x) { ak2 = x[0]; } return [ak2]; }, neu: function () { var v = wahl([-5, -3, 0, 2, 4]); ak2 = wahl([[57, 60, 64], [57, 60, 65], [55, 60, 64]]).map(function (q) { return q + v; }); g.setz(0, Math.random()); g.setz(1, rnd(.15, .85)); g.setz(2, rnd(.4, .85)); g.setz(3, Math.random()); }, werte: function () { return [['TIME', ZN[idx(g.ev(0), 5)]], ['HORNS', Math.round(fr()) + ' Hz'], ['REPEAT', pz(g.ev(2))], ['DIRT', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, s = this; s.e = gain(1); s.d = c.createDelay(2); s.d.delayTime.value = ze(); s.f = c.createBiquadFilter(); s.f.type = 'bandpass'; s.h = c.createBiquadFilter(); s.h.type = 'highpass'; s.w = c.createWaveShaper(); s.r = gain(.5); s.e.connect(s.d); s.d.connect(s.f); s.f.connect(s.h); s.h.connect(s.w); s.w.connect(s.r); s.r.connect(s.d); s.w.connect(gain(.9, z)); ks = ''; }, aus: function () { this.r.gain.value = 0; this.r.disconnect(); },
      schritt: function (n, t) { var i = mod(n, 32), st = i === 6 || i === 22 || i === 26; if (st) sp = Date.now(); if (t === null) return; var s = this, q = g.ev(3).toFixed(2); if (q !== ks) { ks = q; var k = 1 + g.ev(3) * 7; s.w.curve = verzerr(function (v) { return Math.tanh(v * k) / Math.tanh(k) * .92; }); } s.d.delayTime.setTargetAtTime(ze(), t, .12); s.f.frequency.setTargetAtTime(fr(), t, .04); s.f.Q.setTargetAtTime(.7, t, .02); s.h.frequency.setTargetAtTime(g.tog ? 900 : 70, t, .03); var dk = 1 + g.ev(3) * 7; s.r.gain.setTargetAtTime(g.kop ? g.ev(2) * 1.06 * Math.tanh(dk) / dk / .92 : g.ev(2) * 1.12, t, .03);
        if (n % 8 === 0) A.kick(t, .75, g.z); if (n % 16 === 8) { A.rausch(t, .3, .12, 'bandpass', 1700, g.z, .7); if (i > 16) A.rausch(t, .3, .1, 'bandpass', 1700, s.e, .7); } if (n % 4 === 2) A.rausch(t, .07, .04, 'highpass', 8200, g.z); var b = [33, 0, 0, 33, 0, 0, 36, 0, 0, 0, 31, 0, 33, 0, 0, 0][mod(n, 16)]; if (b) A.ton(t, hz(b + ak2[0] - 57), g.sek * 1.5, { typ: 'triangle', v: .5, cut: 500, z: g.z }); if (st) ak2.forEach(function (m) { A.ton(t, hz(m), .09, { typ: 'sawtooth', v: .14, cut: 2200, zu: 700, z: g.z }); A.ton(t, hz(m), .09, { typ: 'sawtooth', v: .2, cut: 2600, zu: 900, z: s.e }); }); },
      bild: function (x, p, W, H) { var a = seit(sp), z = ze(), k, le = Math.exp(-mod(a, z) * 5) * Math.pow(Math.min(.97, g.ev(2)), Math.floor(a / z)); for (k = 0; k < 9; k++) { var u = a - k * z, r = 60 + u * 170; if (u < 0 || u > 2.2) continue; x.globalAlpha = Math.max(0, (1 - u / 2.2) * Math.pow(g.ev(2), k) * .8); x.strokeStyle = k % 2 ? F.pink : F.gelb; x.lineWidth = 4; x.beginPath(); x.ellipse(440, 128, r * 1.6, r * .62, 0, 0, TAU); x.stroke(); } x.globalAlpha = 1; x.save(); x.translate(440, 132); x.rotate((g.ev(1) - .5) * .9); x.strokeStyle = F.gelb; x.lineWidth = 11; x.lineCap = 'round'; [-1, 1].forEach(function (s) { x.beginPath(); x.moveTo(s * 34, -22); x.quadraticCurveTo(s * 100, -24, s * 96, -72); x.stroke(); }); x.lineCap = 'butt'; kopfbild(x, 0, 0, 104 + le * 16); x.restore(); },
      pegel: function () { var a = seit(sp), z = ze(); return Math.exp(-mod(a, z) * 5) * Math.pow(Math.min(.97, g.ev(2)), Math.floor(a / z)); }
    };
  };

  M['rumi-nate'] = function (g) {
    var ks = '', sp = -9, dr = 0, mel = [57, 0, 0, 0, 0, 0, 64, 0, 0, 0, 60, 0, 0, 0, 0, 0]; function la() { return (.4 + g.ev(1) * 3.4) * (g.tog ? 3 : 1); }
    function raum(s) { var c = A.ctx, n = c.sampleRate, l = Math.min(7, la()), L = Math.round(n * l), b = c.createBuffer(2, L, n), k, i, vor = Math.round(g.ev(0) * .05 * n), gl = .15 + (1 - g.ev(2)) * .8; for (k = 0; k < 2; k++) { var d = b.getChannelData(k), m = 0, dicht = .02 + (1 - g.ev(0)) * .3; for (i = vor; i < L; i++) { var u = (i - vor) / n, r = u < .06 && Math.random() > dicht ? 0 : Math.random() * 2 - 1, q = Math.min(.985, gl * .6 + u / l * gl * .55); m += (r - m) * (1 - q); d[i] = m * Math.pow(1 - i / L, 1.2) * Math.exp(-u / la() * 3.5); } } s.c.buffer = b; }
    return {
      lage: function (x) { if (x) { mel = x[0]; } return [mel]; }, neu: function () { [0, 1, 2].forEach(function (i) { g.setz(i, rnd(.05, .95)); }); g.setz(3, rnd(.35, .8)); mel = mel.map(function (_, i) { return i === 0 || Math.random() < .14 ? wahl([57, 60, 62, 64, 67, 69]) : 0; }); }, werte: function () { return [['BELLY', pz(g.ev(0))], ['DIGEST', la().toFixed(1) + ' s'], ['GAS', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var s = this; s.e = gain(1); s.t = gain(1, z); s.c = A.ctx.createConvolver(); s.n = gain(.5, z); s.e.connect(s.t); s.e.connect(s.c); s.c.connect(s.n); ks = ''; }, aus: function () {},
      schritt: function (n, t) { var m = mel[mod(n, 16)]; if (m) sp = Date.now(); if (t === null) return; var s = this, q = [Math.round(g.ev(0) * 7), Math.round(g.ev(1) * 9), Math.round(g.ev(2) * 7), g.tog].join(); if (q !== ks && (ks === '' || (Date.now() - dr > 260 && g.greift < 0 && !g.mod))) { ks = q; dr = Date.now(); raum(s); } s.n.gain.setTargetAtTime(g.ev(3) * 2.2, t, .03); s.t.gain.setTargetAtTime(1 - g.ev(3) * .75, t, .03); if (m) [0, 7].forEach(function (d) { A.ton(t, hz(m + d), .12, { typ: 'sawtooth', v: .2, cut: 3600, zu: 500, z: s.e }); }); if (n % 16 === 8) A.rausch(t, .3, .08, 'bandpass', 1900, s.e, .7); if (n % 8 === 0) A.kick(t, .5, g.z); },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, l = 330 + g.ev(0) * 180, h = 74 + g.ev(0) * 22, le = Math.exp(-seit(sp) / la() * 2.5), i, a = 430 - l / 2; kuh(x, 430, 116, l, h, F.mint, T * .4); for (i = 0; i < 4; i++) { var cx = a + l * (.17 + i * .22), r = (13 + i * 4) * (1 + .08 * Math.sin(T * 1.5 + i)), v = kl(le * 1.5 - i * .15); x.globalAlpha = .25 + v * .75; x.fillStyle = ['#7a5cff', '#4f7dff', '#ff6ba6', '#ffe45c'][i]; x.beginPath(); x.ellipse(cx, 118, r * 1.25, r, 0, 0, TAU); x.fill(); for (var k = 0; k < 3; k++) { x.fillStyle = '#ffffff'; x.globalAlpha = v * .8; x.beginPath(); x.arc(cx + Math.sin(T * (1 + k * .4) + i + k * 2) * r * .7, 118 + Math.cos(T * (1.2 + k * .3) + k) * r * .55, 2.5, 0, TAU); x.fill(); } } x.globalAlpha = 1; },
      pegel: function () { return Math.exp(-seit(sp) / la() * 2.5); }
    };
  };

  M['pan-cow'] = function (g) {
    var PN = ['SWING', 'STAIRS', 'CIRCLE', 'JUMP'], N = ['BASS', 'CHORD', 'HATS', 'LEAD'], FA = [F.mint, F.pink, F.gelb, '#b79bff'], v0 = [1, 1.5, 2, .75], mel = [0, 3, 7, 10, 12, 7, 3, 15]; function anz() { return 1 + idx(g.ev(3), 4); }
    function ort(k, p) { var z = [32, 16, 8, 4][idx(g.ev(1), 4)] / (g.tog ? 1 : v0[k]), u = mod(p / z + k * (g.tog ? .25 : .13), 1), a = idx(g.ev(0), 4), y = a === 0 ? Math.sin(TAU * u) : a === 1 ? (Math.floor((u < .5 ? u : 1 - u) * 2 * 3.99) / 3) * 2 - 1 : a === 2 ? 1 - 4 * Math.abs(u - .5) : u < .5 ? -1 : 1; return y * g.ev(2); }
    return {
      lage: function (x) { if (x) { mel = x[0]; } return [mel]; }, neu: function () { [0, 1, 3].forEach(function (i) { g.setz(i, Math.random()); }); g.setz(2, rnd(.6, 1)); mel = mel.map(function () { return wahl([0, 3, 5, 7, 10, 12, 15]); }); }, werte: function () { return [['PATH', PN[idx(g.ev(0), 4)]], ['TIME', ['2 BARS', '1 BAR', '1/2', '1/4'][idx(g.ev(1), 4)]], ['WIDTH', pz(g.ev(2))], ['FLIES', String(anz())]]; }, an: function (z) { this.p = [0, 1, 2, 3].map(function () { return pan(0, z); }); }, aus: function () {},
      schritt: function (n, t) { if (t === null) return; var P = this.p, i = mod(n, 16), q; P.forEach(function (o, k) { if (o.pan) for (q = 0; q < 4; q++) o.pan.setTargetAtTime(k < anz() ? ort(k, n + q / 4) : 0, t + q * g.sek / 4, .008); }); if (n % 4 === 0) A.kick(t, .6, g.z); if (i % 4 === 2) A.ton(t, 110, g.sek * 1.4, { v: .3, cut: 700, z: P[0] }); if (i % 8 === 3) [57, 60, 64].forEach(function (m) { A.ton(t, hz(m), g.sek * 2, { v: .12, cut: 2200, zu: 600, z: P[1] }); }); A.rausch(t, n % 2 ? .09 : .15, .04, 'highpass', 7500, P[2]); if (n % 2 === 0) A.ton(t, hz(69 + mel[mod(n / 2, 8)]), g.sek * .8, { typ: 'square', v: .09, cut: 3500, z: P[3] }); },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, k; kopfbild(x, 440, 130, 120); for (k = 0; k < 4; k++) { var y = 62 + k * 38, da = k < anz(), cx = 440 + (da ? ort(k, p) : 0) * 320; x.globalAlpha = da ? 1 : .25; x.strokeStyle = FA[k]; x.lineWidth = 1.5; x.setLineDash([3, 6]); x.beginPath(); x.moveTo(440 - 320 * g.ev(2), y); x.lineTo(440 + 320 * g.ev(2), y); x.stroke(); x.setLineDash([]); txt(x, N[k], 16, y + 7, FA[k], 20); y += Math.sin(T * 9 + k) * 3; var fl = 6 + Math.abs(Math.sin(T * 40 + k)) * 9; x.fillStyle = 'rgba(232,224,255,.75)'; x.beginPath(); x.ellipse(cx - 7, y - 8, 5, fl, -.6, 0, TAU); x.ellipse(cx + 7, y - 8, 5, fl, .6, 0, TAU); x.fill(); x.fillStyle = FA[k]; x.beginPath(); x.ellipse(cx, y, 12, 7.5, 0, 0, TAU); x.fill(); } x.globalAlpha = 1; txt(x, 'L', 100, 208, F.nul, 24); txt(x, 'R', W - 24, 208, F.nul, 24, 'right'); }, pegel: function (p) { return Math.abs(ort(0, p)); }
    };
  };

  M['moo-bius'] = function (g) {
    var PN = ['PHASE', 'FLANGE', 'SHIFT', 'RING']; function art() { return idx(g.ev(0), 4); } function ph(T) { return T * band(g.ev(1), .03, 1.2) * (g.tog ? -1 : 1); }
    return {
      neu: function () { g.setz(0, Math.random()); g.setz(1, rnd(.1, .8)); g.setz(2, rnd(.5, 1)); }, werte: function () { return [['TWIST', PN[art()]], ['SPEED', (1 / band(g.ev(1), .03, 1.2)).toFixed(1) + ' s'], ['DEPTH', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, s = this, k; s.e = gain(1); s.t = gain(1, z); s.e.connect(s.t); s.n = gain(0, z); var v = s.e; s.f = []; for (k = 0; k < 6; k++) { var f = c.createBiquadFilter(); f.type = 'peaking'; f.Q.value = 3; v.connect(f); v = f; s.f.push(f); } s.a0 = gain(0, s.n); v.connect(s.a0); s.a1 = gain(0, s.n); s.e.connect(s.a1); s.dl = [0, 1].map(function () { var d = c.createDelay(.03), h = gain(0, s.a1), r = gain(.5); s.e.connect(d); d.connect(h); d.connect(r); r.connect(d); return { d: d, g: h }; }); s.o = c.createOscillator(); s.o.start(); s.a2 = gain(0, s.n); s.rm = gain(0, s.a2); s.rm.gain.value = 0; s.o.connect(s.rm.gain); s.e.connect(s.rm); s.a = A.flaeche([45, 52, 57, 60, 64, 71], 5200, s.e, 7); s.a.g.gain.value = .1; }, aus: function () { this.a.aus(); try { this.o.stop(); } catch (e) {} },
      schritt: function (n, t) { if (t === null) return; var s = this, a = art(), m = g.ev(3), q; beat(n, t, g.z, .5); if (n % 4 === 2) A.rausch(t, .16, .09, 'highpass', 3000, s.e); s.t.gain.setTargetAtTime(1 - m * (a === 1 ? .4 : .95), t, .02); s.n.gain.setTargetAtTime(m, t, .02); s.a0.gain.setTargetAtTime(a === 0 ? 1.1 : 0, t, .02); s.a1.gain.setTargetAtTime(a === 1 ? .7 : 0, t, .02); s.a2.gain.setTargetAtTime(a > 1 ? 1.2 : 0, t, .02);
        for (q = 0; q < 4; q++) { var zt = t + q * g.sek / 4, T = (n + q / 4) * g.sek, p = ph(T); if (a === 0) s.f.forEach(function (f, k) { var u = mod(p + k / 6, 1); f.frequency.setTargetAtTime(band(u, 120, 9000), zt, u < .04 || u > .96 ? .001 : .012); f.gain.setTargetAtTime((k % 2 ? 1 : -1.6) * 17 * g.ev(2) * Math.pow(Math.sin(Math.PI * u), 2), zt, .012); }); if (a === 1) s.dl.forEach(function (d, k) { var u = mod(p + k / 2, 1); d.d.delayTime.setTargetAtTime(band(1 - u, .0005, .011), zt, .01); d.g.gain.setTargetAtTime(Math.pow(Math.sin(Math.PI * u), 2) * g.ev(2) * 1.1, zt, .01); }); if (a === 2) s.o.frequency.setTargetAtTime(3 + g.ev(2) * 40 * (.6 + .4 * Math.sin(TAU * p)), zt, .02); if (a === 3) s.o.frequency.setTargetAtTime(band(g.ev(2), 60, 900) * Math.pow(2, Math.sin(TAU * p) * .8), zt, .02); } },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, P = ph(T), i, FA = [F.mint, F.pink, F.gelb, '#b79bff']; function O(u) { var w = u * TAU; return [440 + Math.sin(w) * 300, 128 + Math.sin(w * 2) * 52]; } for (i = 0; i < 90; i++) { var u = i / 90, a = O(u), dr = Math.cos(u * TAU * .5 + P * 2) * 17, e = O(u + .003), nx = -(e[1] - a[1]), ny = e[0] - a[0], l = Math.hypot(nx, ny) || 1; x.strokeStyle = mod(Math.floor(u * 22 - P * 4), 2) ? FA[art()] : F.v2; x.lineWidth = 15; x.beginPath(); x.moveTo(a[0] + nx / l * dr, a[1] + ny / l * dr); x.lineTo(a[0] - nx / l * dr, a[1] - ny / l * dr); x.stroke(); } var k = O(mod(P * .5, 1)); kopfbild(x, k[0], k[1] - 14, 66); }, pegel: function () { return .3 + g.ev(2) * .6 * Math.abs(Math.sin(Math.PI * mod(ph(Date.now() / 1000) * 2, 1))); }
    };
  };

  M['moo-wer'] = function (g) {
    var R = [[.24, .8], [.46, 1], [.63, .7], [.82, .95]], gier = [0, 0, 0, 0], alt = 0; function fr(u) { return band(u, 60, 12000); } function st(k, T) { return g.kop ? R[k][1] : R[k][1] * (.78 + .22 * Math.sin(T * (.5 + k * .23) + k * 2)); }
    return {
      lage: function (x) { if (x) { R = x[0]; } return [R]; }, neu: function () { var u = rnd(.14, .24); R = R.map(function () { var q = [Math.min(.93, u), rnd(.6, 1)]; u += rnd(.15, .24); return q; }); g.setz(0, rnd(.4, 1)); g.setz(1, Math.random()); }, werte: function () { return [['AMOUNT', pz(g.ev(0))], ['FOCUS', pz(g.ev(1))], ['SPEED', pz(g.ev(2))], ['MIX', g.tog ? 'DELTA' : pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, s = this, v; s.q = gain(1); v = s.q; s.r = R.map(function () { var f = c.createBiquadFilter(); f.type = 'peaking'; f.Q.value = 9; v.connect(f); v = f; return f; }); s.t = gain(0, z); v.connect(s.t); s.dg = gain(0, z); s.d = R.map(function () { var f = c.createBiquadFilter(); f.type = 'bandpass'; f.Q.value = 9; var h = gain(0, s.dg); v.connect(f); f.connect(h); return { f: f, g: h }; }); s.c = R.map(function () { var f = c.createBiquadFilter(); f.type = 'peaking'; v.connect(f); v = f; return f; }); s.n = gain(1, z); v.connect(s.n); s.a = A.flaeche([45, 57, 60, 64, 69], 9000, s.q, 8); s.a.g.gain.value = .045; }, aus: function () { this.a.aus(); },
      schritt: function (n, t) { if (t === null) return; var s = this, T = n * g.sek, m = g.ev(3); if (g.kop && g.suche) g.suche(R); if (n % 4 === 0) A.kick(t, .5, g.z); if (n % 2 === 0) A.rausch(t, .07, .06, 'highpass', 1500, s.q); s.t.gain.setTargetAtTime(g.tog ? 0 : 1 - m, t, .02); s.n.gain.setTargetAtTime(g.tog ? 0 : m, t, .02); s.dg.gain.setTargetAtTime(g.tog ? 1 : 0, t, .02); R.forEach(function (r, k) { var f = fr(r[0]), a = st(k, T) * 19; s.r[k].frequency.setTargetAtTime(f, t, .02); s.r[k].gain.setTargetAtTime(g.kop ? 0 : a, t, .05); s.c[k].frequency.setTargetAtTime(f, t, .02); s.c[k].Q.setTargetAtTime(2 + g.ev(1) * 10, t, .02); s.c[k].gain.setTargetAtTime(-a * g.ev(0) * 1.15, t, .25 - g.ev(2) * .22); s.d[k].f.frequency.setTargetAtTime(f, t, .02); s.d[k].g.gain.setTargetAtTime(g.ev(0) * a / 19, t, .05); }); },
      bild: function (x, p, W, H) { var T = Date.now() / 1000, i, a = [], b = [], dt = Math.min(.1, T - alt); alt = T; R.forEach(function (r, k) { gier[k] += (st(k, T) * g.ev(0) - gier[k]) * Math.min(1, dt * (1.5 + g.ev(2) * 9)); }); for (i = 0; i <= W; i += 3) { var u = i / W, gr = 44 + 20 * Math.sin(u * 3) + 3 * Math.sin(u * 60 + T * 5) - Math.max(0, u - .8) * 130, s1 = 0, s2 = 0; R.forEach(function (r, k) { var d = Math.exp(-Math.pow((u - r[0]) / .016, 2)), e = Math.exp(-Math.pow((u - r[0]) / (.034 - g.ev(1) * .018), 2)); s1 += d * st(k, T) * 96; s2 += e * gier[k] * 96; }); a.push([i, 206 - gr - s1]); b.push([i, 206 - gr - s1 + Math.min(s1, s2 * g.ev(3))]); } R.forEach(function (r, k) { var q = kl(gier[k] * 1.4), cx = r[0] * W; if (q > .05) { x.globalAlpha = Math.min(1, q * 1.5); kopfbild(x, cx, 118 - q * 26 + Math.sin(T * 7 + k) * 2.5, 58 + q * 22); x.globalAlpha = 1; } }); x.fillStyle = 'rgba(8,16,44,.8)'; x.beginPath(); x.moveTo(0, H); b.forEach(function (q) { x.lineTo(q[0], q[1]); }); x.lineTo(W, H); x.fill(); x.fillStyle = 'rgba(125,255,230,.55)'; x.beginPath(); a.forEach(function (q, j) { j ? x.lineTo(q[0], q[1]) : x.moveTo(q[0], q[1]); }); b.slice().reverse().forEach(function (q) { x.lineTo(q[0], q[1]); }); x.fill(); linie(x, a, '#8f8ab8', 1.5); linie(x, b, '#ffffff', 2.5); },
      pegel: function () { return (gier[0] + gier[1] + gier[2] + gier[3]) / 3; }, tipp: function (u) { var b = 0; R.forEach(function (r, k) { if (Math.abs(r[0] - u) < Math.abs(R[b][0] - u)) b = k; }); R[b][0] = Math.max(.08, Math.min(.94, u)); }
    };
  };

  M['milk-bar'] = function (g) {
    var SN = ['SINE', 'RAMP', 'SQUARE', 'STEPS', 'WANDER'], art = [0, 1, 2, 3, 4, 0, 3, 1], ZI = ['CUTOFF', 'PAN', 'ECHO', 'LENGTH', 'PITCH', 'RESO', 'VOLUME', 'DETUNE'], ra = [1, .5, 2, 1.5, .25, .75, 3, 1], zu = []; for (var i = 0; i < 128; i++) zu.push(Math.random() * 2 - 1); var w = [0, 0, 0, 0, 0, 0, 0, 0], sp = [[], [], [], [], [], [], [], []], T0 = 0, alt = 0, mel = [0, 7, 12, 3, 10, 7, 15, 12];
    function form(a, u, k) { var f = mod(u, 1), q = Math.floor(u * 4) + k * 13; if (a === 0) return Math.sin(TAU * f); if (a === 1) return 1 - 2 * f; if (a === 2) return f < .5 ? 1 : -1; if (a === 3) return zu[mod(q, 128)]; var v = mod(u * 2, 1), p = Math.floor(u * 2) + k * 13; v = v * v * (3 - 2 * v); return zu[mod(p, 128)] * (1 - v) + zu[mod(p + 1, 128)] * v; }
    function lauf() { var j = performance.now() / 1000, d = Math.min(.1, j - alt); alt = j; if (g.tog) return; T0 += d * band(g.ev(1), .1, 4); for (var k = 0; k < 8; k++) { var z = form((art[k] + idx(g.ev(0), 5)) % 5, T0 * ra[k], k); w[k] += (z - w[k]) * Math.min(1, d * band(1 - g.ev(3), 2, 90)); } } function aus(k) { return kl(.5 + w[k] * g.ev(2) * .5); }
    return {
      lage: function (x) { if (x) { art = x[0]; ra = x[1]; } return [art, ra]; }, neu: function () { art = art.map(function () { return Math.floor(Math.random() * 5); }); ra = ra.map(function () { return wahl([.25, .5, .75, 1, 1.5, 2, 3]); }); g.setz(1, rnd(.2, .8)); }, werte: function () { return [['SHAPE', '+' + idx(g.ev(0), 5)], ['RATE', band(g.ev(1), .1, 4).toFixed(2) + ' Hz'], ['DEPTH', pz(g.ev(2))], ['SMOOTH', pz(g.ev(3))]]; },
      an: function (z) { M.ochs(g).an.call(this, z); }, aus: function () { if (this.a) this.a.aus(); },
      schritt: function (n, t) { if (t === null) return; var d = this; d.f.frequency.setTargetAtTime(band(aus(0), 180, 6500), t, .02); d.f.Q.setTargetAtTime(.5 + aus(5) * 12, t, .02); if (d.p.pan) d.p.pan.setTargetAtTime(aus(1) * 1.7 - .85, t, .03); d.e.gain.setTargetAtTime(aus(2) * .9, t, .04); d.v.gain.setTargetAtTime(.35 + aus(6) * .7, t, .03); d.a.os.forEach(function (o, i) { o.detune.setTargetAtTime((i % 2 ? 1 : -1) * (3 + aus(7) * 30), t, .04); }); if (n % 2 === 0) A.ton(t, hz(57 + mel[mod(Math.floor(n / 2) + Math.round(aus(4) * 5), 8)]), .04 + aus(3) * .25, { v: .2, cut: 6000, z: d.f }); beat(n, t, g.z, .6); },
      bild: function (x, p, W, H) { lauf(); var br = W / 4, k, i, pt; for (k = 0; k < 8; k++) { var o = (k % 4) * br, y = 42 + (k > 3 ? 88 : 0), v = aus(k), s = sp[k]; if (!g.tog) { s.push(v); if (s.length > 100) s.shift(); } x.fillStyle = 'rgba(51,32,95,.35)'; x.fillRect(o + 5, y, br - 10, 82); txt(x, SN[(art[k] + idx(g.ev(0), 5)) % 5], o + 12, y + 19, F.rosa, 18); txt(x, ZI[k], o + br - 12, y + 19, F.mint, 18, 'right'); pt = []; for (i = 0; i < s.length; i++) pt.push([o + 12 + i * 1.86, y + 74 - s[i] * 46]); if (pt.length > 1) linie(x, pt, null, 2); x.fillStyle = F.gelb; x.fillRect(o + 9 + s.length * 1.86, y + 70 - v * 46, 8, 8); } },
      pegel: function () { return 0; }, spur: function (l) { return aus(l); }
    };
  };

  /* COW-BOY: nimmt die anderen Demos und legt die vier Knöpfe auf sie */
  M['cow-boy'] = function (g) {
    var K = ['lactic-acid', 'buck-it', 'dub-bull', 'milky-way', 'moochla', 'moo-bius'], nr = 0, S = K.map(function (id) { return NEU[id].regler.map(function (r) { return r[1]; }); }), sch = { tog: false, b0: false, greift: -1, ev: function (i) { return g.ev(i); }, setz: function () {}, get z() { return g.z; }, get sek() { return g.sek; }, get seq() { return g.seq; }, get ec() { return g.ec; }, get mod() { return g.mod; } }, m = M[K[0]](sch);
    return {
      note: function (t, a, d, v) { if (m.note) m.note(t, a, d, v); }, schlag: function (t, l, v) { return m.schlag ? m.schlag(t, l, v) : false; },
      lage: function (x) { if (x && x[0] !== nr && K[x[0]]) { if (g.on) m.aus(); nr = x[0]; m = M[K[nr]](sch); if (g.on) m.an(g.z); } return [nr]; }, neu: function () { if (g.tog) return; S[nr] = g.v.slice(); if (g.on) m.aus(); nr = (nr + 1) % K.length; m = M[K[nr]](sch); S[nr].forEach(function (v, i) { g.setz(i, v); }); if (g.on) m.an(g.z); }, sagt: function () { return g.tog ? 'LOCKED ON ' + D.geraete[K[nr]].name : D.geraete[K[nr]].name; },
      werte: function () { return m.werte(); }, an: function (z) { m.an(z); }, aus: function () { m.aus(); }, schritt: function (n, t) { m.schritt(n, t); },
      bild: function (x, p, W, H) { var N = NEU[K[nr]].regler, i, r; txt(x, 'ON THE LEASH', 22, 66, F.nul, 20); txt(x, D.geraete[K[nr]].name, 22, 98, F.gelb, 32); K.forEach(function (id, k) { txt(x, D.geraete[id].name, 22, 126 + k * 15, k === nr ? F.mint : F.nul, 17); }); for (i = 0; i < 4; i++) { var cx = 330 + i * 150, cy = 118, v = g.ev(i), FA = [F.mint, F.pink, F.gelb, '#b79bff'][i]; for (r = 0; r < 13; r++) { var w = 2.36 + r / 12 * 4.71, an = r / 12 <= v + .001; x.fillStyle = an ? FA : '#2a1f60'; x.beginPath(); x.arc(cx + Math.cos(w) * 46, cy + Math.sin(w) * 46, an ? 5.5 : 4, 0, TAU); x.fill(); } txt(x, pz(v), cx, cy + 9, '#e8e0ff', 26, 'center'); txt(x, N[i][0], cx, 196, FA, 24, 'center'); } }, pegel: function (p) { return m.pegel ? m.pegel(p) : 0; }
    };
  };

  Object.keys(NEU).forEach(function (id) { var d = D.geraete[id], q = NEU[id]; if (!d) return; d.regler = q.regler; d.taster = q.taster || RO; d.schalter = q.schalter; d.tinte = q.tinte; d.holz = q.holz; d.fell = q.fell; d.ohne = 0; d.hinweis = 'PRESS ON FOR SOUND'; d.satz = 'Hover over the picture to see the real ' + d.name + '.'; });

  /* ---------- Effekte im Jam ----------
     g.ein ist der Eingang aus dem Stall, g.kop heißt: eigenen Klang weglassen und den Eingang bearbeiten.
     A.schieber ändert die Tonhöhe im Lauf (zwei Verzögerungen im Wechsel), A.bandNeu nimmt mit und spielt Stücke davon ab. */
  A.schieber = function (von) {
    var c = A.ctx, i, L = Math.round(.09 * c.sampleRate), q = A.saege; if (!q) {
      var a = c.createBuffer(1, L, c.sampleRate), b = c.createBuffer(1, L, c.sampleRate), x = a.getChannelData(0), y = b.getChannelData(0); for (i = 0; i < L; i++) { x[i] = i / L - .5; y[i] = 1 - Math.abs(2 * i / L - 1); }
      var t = c.currentTime + .02; q = A.saege = [0, .045].map(function (o) { return [a, b].map(function (u) { var s = c.createBufferSource(); s.buffer = u; s.loop = true; s.start(t, o); return s; }); });
    }
    var aus = gain(1), tiefe = [], teile = q.map(function (s) { var d = c.createDelay(.2), h = gain(0, aus), w = gain(0); d.delayTime.value = .05; von.connect(d); d.connect(h); s[0].connect(w); w.connect(d.delayTime); s[1].connect(h.gain); tiefe.push(w); return [s, w, h]; });
    return { aus: aus, cent: function (ce, t, wie) { var v = .09 * (1 - Math.pow(2, Math.max(-1300, Math.min(1200, ce)) / 1200)); tiefe.forEach(function (w) { w.gain.setTargetAtTime(v, t, wie || .02); }); }, weg: function () { teile.forEach(function (e) { e[0][0].disconnect(e[1]); e[0][1].disconnect(e[2].gain); }); } };
  };
  var BAND = 'registerProcessor("copycow-band",class extends AudioWorkletProcessor{constructor(){super();this.L=Math.ceil(sampleRate*10);this.b=[new Float32Array(this.L),new Float32Array(this.L)];this.w=this.L;this.v=[];this.port.onmessage=e=>{const d=e.data;if("h"in d)this.h=d.h;else if(d.x)this.x=1;else{d.f=Math.round(d.t*sampleRate);d.N=Math.max(8,Math.round(d.d*sampleRate));this.v.push(d)}}}process(I,O){if(this.x)return false;const i=I[0],o=O[0],n=o[0].length,L=this.L,B=this.b,w=this.w;if(!this.h){for(let s=0;s<n;s++){const p=(w+s)%L;B[0][p]=i[0]?i[0][s]:0;B[1][p]=i[1]?i[1][s]:B[0][p]}this.w+=n}for(const q of this.v){let s=Math.max(0,q.f-currentFrame);if(s>=n)continue;if(q.p0===undefined){q.p0=(this.h?w:w+s)-q.o*sampleRate;q.k=0;q.A=Math.max(1,q.a*sampleRate);q.Z=Math.max(1,q.z*sampleRate);q.l=q.g*Math.cos((q.p+1)*Math.PI/4)*1.2;q.e=q.g*Math.sin((q.p+1)*Math.PI/4)*1.2}for(;s<n&&q.k<q.N;s++,q.k++){const p=q.p0+q.k*q.r,j=Math.floor(p),f=p-j,a=((j%L)+L)%L,b=(a+1)%L,h=Math.min(1,q.k/q.A,(q.N-q.k)/q.Z);o[0][s]+=(B[0][a]*(1-f)+B[0][b]*f)*h*q.l;if(o[1])o[1][s]+=(B[1][a]*(1-f)+B[1][b]*f)*h*q.e}}this.v=this.v.filter(q=>!(q.k>=q.N));return true}});';
  A.bandLaden = function () { if (A.bandDa !== undefined || !A.ctx || !A.ctx.audioWorklet) return; A.bandDa = false; var u = URL.createObjectURL(new Blob([BAND], { type: 'text/javascript' })); A.ctx.audioWorklet.addModule(u).then(function () { A.bandDa = true; }, function () {}); };
  A.bandNeu = function (von, nach) { if (!A.bandDa) return null; var n = new AudioWorkletNode(A.ctx, 'copycow-band', { outputChannelCount: [2] }), h = false; von.connect(n); n.connect(nach); return { spiel: function (q) { n.port.postMessage(q); }, halt: function (an) { if (an !== h) { h = an; n.port.postMessage({ h: an }); } }, weg: function () { n.port.postMessage({ x: 1 }); n.disconnect(); } }; };

  var REIN = { 'pump-house': 'g', 'mouhve-over': 'f1', 'filter-farm': 'e', 'fat-cow': 'e', 'mad-cow': 'e', 'cow-rus': 'e', 'moo-bius': 'e', 'rumi-nate': 'e', 'dub-bull': 'e', 'moo-wer': 'q' };
  function koppel(g) {
    var c = A.ctx, m = g.m, z = g.z, k = g.k = gain(1), weg = [], id = g.id; g.ein.connect(k); g.ent = function () { g.ein.disconnect(k); weg.forEach(function (f) { f(); }); };
    function mitBand(nach) { g.bd = A.bandNeu(k, nach); if (g.bd) { var b = g.bd; weg.push(function () { b.weg(); }); } else { k.connect(z); var w = setInterval(function () { if (!A.bandDa) return; clearInterval(w); if (g.k !== k) return; k.disconnect(z); g.bd = A.bandNeu(k, nach); var b = g.bd; weg.push(function () { b.weg(); }); }, 60); weg.push(function () { clearInterval(w); }); } }
    if (REIN[id]) k.connect(m[REIN[id]]);
    if (id === 'dub-bull') k.connect(z);
    if (id === 'pitch-fork') { k.connect(m.t); m.ps = A.schieber(k); m.ps.aus.connect(m.w); weg.push(m.ps.weg); }
    if (id === 'mouh-saic') { mitBand(z); k.connect(gain(.45, z)); }
    if (id === 'cow-lapse') { mitBand(m.n); k.connect(m.t); }
    if (id === 'deja-moo') { mitBand(z); k.connect(gain(.9, z)); }
    if (id === 'herd-again') {
      k.connect(z); var e = [0, 1].map(function (s) { var d = c.createDelay(2.5), p = A.schieber(d); k.connect(gain(.7)).connect(d); p.aus.connect(gain(.75, pan(s ? .85 : -.85, z))); weg.push(p.weg); return { d: d, p: p }; }), f = e.map(function (q, s) { var ei = gain(0, q.d), kr = gain(0, e[1 - s].d); q.p.aus.connect(ei); q.p.aus.connect(kr); return [ei, kr]; });
      g.echos = function (ze, fb, ce, pong, t) { e.forEach(function (q, s) { q.d.delayTime.setTargetAtTime(Math.max(.01, ze[s] - .05), t, .03); q.p.cent(ce, t); f[s][0].gain.setTargetAtTime(pong ? 0 : fb, t, .02); f[s][1].gain.setTargetAtTime(pong ? fb : 0, t, .02); }); }; weg.push(function () { f.forEach(function (q) { q[0].disconnect(); q[1].disconnect(); }); });
    }
    if (id === 'pan-cow') { var BD = [[0, 180], [180, 900], [900, 4500], [4500, 0]]; BD.forEach(function (b, i) { var v = k; b.forEach(function (fr, j) { if (!fr) return; var q = c.createBiquadFilter(); q.type = j ? 'lowpass' : 'highpass'; q.frequency.value = fr; q.Q.value = .5; v.connect(q); v = q; }); v.connect(m.p[i]); }); }
    if (id === 'nose-ring') {
      k.connect(gain(.35, z)); var R = [1, 2, 3, 4, 5, 6, 7, 8].map(function (n) { var b = c.createBiquadFilter(), h = gain(0, z); b.type = 'bandpass'; k.connect(b); b.connect(h); return { b: b, h: h, n: n }; });
      g.reso = function (f0, d, am, inh, t) { R.forEach(function (q) { var fr = Math.min(9500, f0 * q.n * (1 + inh * (q.n - 1) * .5)), Q = Math.max(4, Math.min(140, fr * d / (1 + q.n * .35) / 3)); q.b.frequency.setTargetAtTime(fr, t, .004); q.b.Q.setTargetAtTime(Q, t, .01); q.h.gain.setTargetAtTime(am(q.n) * (1 + Math.sqrt(Q) * .55), t, .01); }); };
    }
    if (id === 'moo-wer') {
      var an = c.createAnalyser(), b = new Float32Array(1024), wo = 0; an.fftSize = 2048; k.connect(an);
      g.suche = function (P) { if (++wo % 2) return; an.getFloatFrequencyData(b); var li = [], i, j, hf = c.sampleRate / 2048; for (i = 4; i < 460; i++) { if (!(b[i] > -75) || b[i] < b[i - 1] || b[i] < b[i + 1]) continue; var s = 0, n = 0, w = Math.max(3, Math.round(i * .3)); for (j = Math.max(1, i - w); j <= i + w && j < 1024; j++) { s += Math.max(-110, b[j]); n++; } li.push([Math.log(i * hf / 60) / Math.log(200), kl((b[i] - s / n) / 26)]); } li.sort(function (p, q) { return q[1] - p[1]; }); var ne = []; li.forEach(function (q) { if (ne.length < 4 && q[0] > .05 && !ne.some(function (r) { return Math.abs(r[0] - q[0]) < .08; })) ne.push(q); }); ne.sort(function (p, q) { return p[0] - q[0]; }); P.forEach(function (r, i) { if (ne[i]) { r[0] += (ne[i][0] - r[0]) * .5; r[1] += (ne[i][1] - r[1]) * .5; } else r[1] *= .7; }); };
    }
  }

  /* ---------- Gerät ---------- */
  function el(n, k, e) { var a = document.createElement(n); if (k) a.className = k; if (e) e.appendChild(a); return a; }
  function platz(a, x, y, w, h) { a.style.cssText += ';left:calc(' + x + '*var(--u));top:calc(' + y + '*var(--u));width:calc(' + w + '*var(--u));height:calc(' + h + '*var(--u))'; return a; }
  function pfad(t, k) { return '<svg class="' + (k || '') + '" viewBox="' + t.b + '" aria-hidden="true"><path d="' + t.d + '"/></svg>'; }

  function Geraet(ziel, id, look) {
    var g = this, d = g.d = D.geraete[id], gz = id === 'graze'; g.id = id; g.bpm = D.jam ? D.jam.bpm : d.bpm || 118; g.sek = 60 / g.bpm / 4; g.H = gz ? 774 : 650;
    g.v = d.regler.map(function (r) { return r[1]; }); g.tog = g.mod = g.b0 = g.b1 = g.on = g.wander = false; if (gz) g.wander = true; g.gr = 1; g.zeiger = []; g.aus = [];
    ziel.innerHTML = ''; var e = g.e = el('div', 'dev', ziel); e.setAttribute('role', 'group'); e.setAttribute('aria-label', d.name + ', playable demo'); e.style.aspectRatio = '960/' + g.H;
    var innen = g.i = el('div', 'dev-i', e);
    g.bild = platz(el('img', 'dev-b', innen), 0, 0, 960, g.H); g.bild.alt = '';
    var ti = platz(el('div', 'dev-t', innen), 40, 25, d.titel.w * .054, d.titel.h * .054); ti.innerHTML = pfad(d.titel);
    var su = el('div', 'dev-s hand', innen); su.textContent = d.zusatz; platz(su, 40, 68, 600, 30);
    var lo = platz(el('img', '', innen), 718, 36, 174, 46); lo.src = 'img/logo_dunkel.svg'; lo.alt = 'COPYCOW';
    var ca = g.ca = platz(el('canvas', 'dev-d', innen), 40, 130, 880, gz ? 250 : 220); g.dh = gz ? 250 : 220; ca.setAttribute('aria-hidden', 'true');
    ca.addEventListener('pointerdown', function (o) { if (!g.m.tipp) return; ca.setPointerCapture(o.pointerId); g.tippt = true; tp(o, true); }); ca.addEventListener('pointermove', function (o) { if (g.tippt) tp(o); }); ca.addEventListener('pointerup', function () { g.tippt = false; }); ca.addEventListener('pointercancel', function () { g.tippt = false; });
    function tp(o, erst) { var vor = D.jam && JSON.stringify(g.lage()), r = ca.getBoundingClientRect(); g.m.tipp(kl((o.clientX - r.left) / r.width), kl((o.clientY - r.top) / r.height), erst); if (D.jam && JSON.stringify(g.lage()) !== vor) g.nr = (g.nr || 0) + 1; }

    var std = !gz, plan = gz ? { k: [[96, 482, 54], [222, 482, 54], [348, 482, 54], [474, 482, 54], [600, 482, 54], [84, 624, 29], [160, 624, 29], [634, 624, 40], [236, 624, 29], [312, 624, 29], [722, 624, 29], [800, 624, 29], [872, 624, 29]], ly: function (r) { return r === 54 ? 547 : r === 40 ? 676 : 664; }, lg: function (r) { return r === 54 ? 22 : r === 40 ? 22 : 18; }, led: [144, 270, 396, 522, 648].map(function (x) { return [x, 436, 8]; }), tog: [384, 630], ty: 689, bt: [[718, 480, 34], [801, 480, 34], [884, 480, 34], [532, 622, 34]], fy: 741 }
      : { k: [115, 243, 371, 499].map(function (x) { return [x, 463, 51]; }), ly: function () { return 545; }, lg: function () { return 28; }, led: [598, 640, 682, 724, 766, 808, 850, 892].map(function (x) { return [x, 418, 10]; }), tog: [745, 487], ty: 551, bt: [[632, 487, 40], [858, 487, 40]], fy: 621 };

    function an(x, y, w, h, rund) { var a = platz(el('div', 'dev-an' + (rund ? ' rund' : ''), innen), x - w / 2, y - h / 2, w, h); a.style.backgroundImage = 'url(img/' + (gz ? 'an_graze.webp' : 'an.webp') + ')'; var bw = gz ? 900 : 375, bh = gz ? 310 : 205, ox = gz ? 30 : 575, oy = gz ? 405 : 385; a.style.backgroundSize = 'calc(' + bw + '*var(--u)) calc(' + bh + '*var(--u))'; a.style.backgroundPosition = 'calc(' + (ox - x + w / 2) + '*var(--u)) calc(' + (oy - y + h / 2) + '*var(--u))'; return a; }
    function wort(s, x, y, gr, kl2) { if (gr === 28 && s.length > 5) gr = s.length > 8 ? 23 : 25; var a = el('div', 'hand dev-l ' + (kl2 || ''), innen); a.textContent = s; platz(a, x - 90, y - 16, 180, 32); a.style.fontSize = 'calc(' + gr + '*var(--u))'; return a; }
    g.leds = plan.led.map(function (l) { return an(l[0], l[1], l[2] * 4.4, l[2] * 4.4, true); });

    plan.k.forEach(function (k, i) {
      var r = d.regler[i], b = platz(el('div', 'dev-k', innen), k[0] - k[2], k[1] - k[2], k[2] * 2, k[2] * 2), z = el('i', '', b); g.zeiger.push(z);
      b.tabIndex = 0; b.setAttribute('role', 'slider'); b.setAttribute('aria-label', r[0]); b.setAttribute('aria-valuemin', 0); b.setAttribute('aria-valuemax', 100); g.aus.push(b);
      var sy, sv; b.addEventListener('pointerdown', function (o) { o.preventDefault(); b.focus({ preventScroll: true }); b.setPointerCapture(o.pointerId); sy = o.clientY - o.clientX; sv = g.v[i]; g.greift = i; });
      b.addEventListener('pointermove', function (o) { if (g.greift === i) g.setz(i, sv - (o.clientY - o.clientX - sy) / (o.shiftKey ? 900 : 190)); });
      ['pointerup', 'pointercancel'].forEach(function (n) { b.addEventListener(n, function () { g.greift = -1; }); });
      b.addEventListener('dblclick', function () { g.setz(i, r[1]); });
      b.addEventListener('keydown', function (o) { var s = { ArrowUp: .04, ArrowRight: .04, ArrowDown: -.04, ArrowLeft: -.04, PageUp: .2, PageDown: -.2, Home: -1, End: 1 }[o.key]; if (s) { o.preventDefault(); g.setz(i, g.v[i] + s); } });
      wort(r[0], k[0], plan.ly(k[2]), plan.lg(k[2]));
    });
    /* rote Taster */
    var akt = gz ? ['zufall', 'b1', 'on', 'wander'] : d.taster.map(function (t) { return t[1]; });
    g.tb = plan.bt.map(function (b, i) {
      var name = gz ? ['RANDOM', 'FILL', 'ON', 'WANDER'][i] : d.taster[i][0], a = akt[i], bi = an(b[0], b[1], b[2] * 2.7, b[2] * 2.7, true), k = platz(el('button', 'dev-r', innen), b[0] - b[2], b[1] - b[2], b[2] * 2, b[2] * 2); k.type = 'button'; k.setAttribute('aria-label', name);
      if (a === 'on') { k.classList.add('dev-on'); g.onT = k; }
      if (a === 'b1' || a === 'halt') { var f = a === 'b1' ? 'b1' : 'b0'; k.addEventListener('pointerdown', function () { g[f] = true; g.zeig(); }); ['pointerup', 'pointerleave', 'pointercancel', 'blur'].forEach(function (n) { k.addEventListener(n, function () { g[f] = false; g.zeig(); }); }); k.addEventListener('keydown', function (o) { if (o.key === ' ' || o.key === 'Enter') { g[f] = true; g.zeig(); } }); k.addEventListener('keyup', function () { g[f] = false; g.zeig(); }); }
      else if (a === 'hit0' || a === 'hit1') { var h = a === 'hit1' ? 1 : 0; k.addEventListener('pointerdown', function () { g.m.taste(h); g.blink[i] = Date.now(); }); k.addEventListener('keydown', function (o) { if ((o.key === ' ' || o.key === 'Enter') && !o.repeat) { g.m.taste(h); g.blink[i] = Date.now(); } }); }
      else k.addEventListener('click', function () { if (a === 'zufall') { g.zufall(); g.blink[i] = Date.now(); } else if (a === 'on') g.schalte(!g.on); else { g[a] = !g[a]; g.zeig(); } });
      wort(name, b[0], gz ? (i === 3 ? 682 : 538) : 551, gz ? 21 : 28); return { a: a, e: bi, k: k };
    });
    g.blink = [0, 0, 0, 0];
    g.tgB = an(plan.tog[0], plan.tog[1] + (gz ? 4 : 0), 66, gz ? 104 : 96);
    var tg = g.tg = platz(el('button', 'dev-r', innen), plan.tog[0] - 32, plan.tog[1] - 46, 64, 92); tg.type = 'button'; tg.setAttribute('aria-label', d.schalter); tg.addEventListener('click', function () { g.tog = !g.tog; if (g.m.direkt) g.schalte(g.tog); g.zeig(); }); wort(d.schalter, plan.tog[0] - (gz ? 9 : 0), plan.ty, gz ? 18 : 28);
    /* Fußzeile: SIZE, LOOKS, MOD */
    var fy = plan.fy; function fuss(s, x) { var a = el('div', 'hand dev-f', innen); a.textContent = s; platz(a, x - 120, fy - 14, 120, 28); }
    fuss('SIZE', 88); fuss('LOOKS', 463); fuss('MOD', 868);
    function mini(x, z, titel, fn) { var b = platz(el('button', 'dev-m', innen), x - 15, fy - 16, 30, 32); b.type = 'button'; b.title = titel; b.setAttribute('aria-label', titel); b.innerHTML = pfad(D.zeichen[z]); b.addEventListener('click', fn); return b; }
    function gross(s) { g.gr = Math.max(.7, Math.min(1.1, g.gr + s)); e.style.setProperty('--gr', g.gr); g.sage('SIZE ' + Math.round(g.gr * 90) + '%'); }
    mini(108, '-', 'Smaller', function () { gross(-.1); }); mini(140, '+', 'Bigger', function () { gross(.1); });
    g.lk = [['1', 'Metal'], ['2', 'Wood'], ['3', 'Cowhide']].map(function (l, i) { return mini(483 + i * 32, l[0], l[1], function () { window.COPYCOW.look(LOOKS[i]); }); });
    g.moB = platz(el('img', 'dev-mod', innen), 872, fy - 35, 56, 66); g.moB.alt = ''; var mk = g.mk = platz(el('button', 'dev-r', innen), 878, fy - 26, 44, 50); mk.type = 'button'; mk.title = 'MILK-SHAKE: the knobs move by themselves'; mk.setAttribute('aria-label', 'MOD, the knobs move by themselves'); mk.addEventListener('click', function () { g.mod = !g.mod; g.sage(g.mod ? 'MILK-SHAKE ON' : 'MILK-SHAKE OFF'); g.zeig(); });

    g.m = M[id](g); g.t0 = performance.now() / 1000; g.letzt = -1; g.look(look); g.zeig(); g.lauf = true; var self = g; (function rf() { if (!self.lauf) return; self.male(); requestAnimationFrame(rf); })();
  }
  Geraet.prototype = {
    ev: function (i) { var v = this.v[i]; if (this.mod) v += .24 * Math.sin(performance.now() / 1000 * (.55 + (i % 5) * .31) + i * 2.1); if (this.zieht) v += this.zieht(i); return kl(v); },
    setz: function (i, v) { this.v[i] = kl(v); this.aus[i].setAttribute('aria-valuenow', Math.round(this.v[i] * 100)); if (this.greift === i || document.activeElement === this.aus[i]) this.sage(this.d.regler[i][0] + ' ' + pz(this.v[i]), 700); },
    sage: function (s, ms) { this.wort = s; this.wortBis = Date.now() + (ms || 1400); },
    /* Muster lesen oder setzen. Von außen (Link) kommen nur Zahlen in der bekannten Form hinein */
    lage: function (x) {
      var m = this.m; if (!m.lage) return null; if (!x) return JSON.parse(JSON.stringify(m.lage(), function (k, v) { return typeof v === 'number' ? Math.round(v * 1000) / 1000 : v; }));
      (function () { function form(a, n) { if (Array.isArray(a)) return Array.isArray(n) ? n.slice(0, 64).map(function (q, i) { return form(a[i] !== undefined ? a[i] : a[0] !== undefined ? a[0] : 0, q); }) : a; return typeof n === 'number' && isFinite(n) ? Math.max(-200, Math.min(200, n)) : typeof a === 'number' ? a : 0; } m.lage(form(m.lage(), x)); })();
    },
    zufall: function () { this.nr = (this.nr || 0) + 1; this.m.neu(); this.name = this.m.sagt ? this.m.sagt() : wahl(N1) + ' ' + wahl(N2) + ' ' + wahl(N3); this.sage(this.name, 2600); },
    look: function (l) { this.lo = l; var g = this; g.bild.src = 'img/geraete/' + (g.d[l] || g.id) + '-' + l + '.webp'; g.e.style.setProperty('--tinte', g.d.tinte[LOOKS.indexOf(l)]); g.lk.forEach(function (b, i) { b.setAttribute('aria-pressed', LOOKS[i] === l); }); },
    zeig: function () { var g = this; g.tb.forEach(function (t) { if (t.a === 'on') t.k.setAttribute('aria-pressed', g.on); if (t.a === 'b0' || t.a === 'wander') t.k.setAttribute('aria-pressed', !!g[t.a]); }); g.tgB.style.opacity = g.tog ? 1 : 0; g.tg.setAttribute('aria-pressed', g.tog); g.moB.src = 'img/hebel_' + (g.mod ? 'unten' : 'oben') + '.webp'; g.mk.setAttribute('aria-pressed', g.mod); g.e.classList.toggle('laeuft', g.on); },
    schalte: function (an) {
      var g = this; if (an === g.on) return;
      if (an) { if (!A.start()) return; if (g.rest) g.rest(); var los = D.jam ? D.jam.los(g) : 0; g.z = A.ctx.createGain(); g.z.gain.setValueAtTime(0, A.ctx.currentTime); g.z.gain.setValueAtTime(0, Math.max(A.ctx.currentTime, los)); g.z.gain.linearRampToValueAtTime(1, Math.max(A.ctx.currentTime, los) + (los ? .01 : .05)); g.z.connect(g.raus || A.aus); A.wer = g; g.m.an(g.z); A.wer = null; if (g.kop && g.ein) koppel(g); if (!los) { g.t0 = A.ctx.currentTime + .08; g.letzt = -1; } g.on = true; g.uhr = setInterval(function () { g.plane(); }, 25); g.plane(); }
      else { g.on = false; clearInterval(g.uhr); var z = g.z, m = g.m; z.gain.setTargetAtTime(0, A.ctx.currentTime, .03); var ent = g.ent; g.ent = null; g.rest = function () { clearTimeout(uhr); g.rest = null; m.aus(); if (ent) ent(); z.disconnect(); }; var uhr = setTimeout(g.rest, 220); g.z = null; g.t0 = performance.now() / 1000; g.letzt = -1; if (g.m.direkt) g.tog = false; }
      g.zeig();
    },
    plane: function () { var g = this, j = A.ctx.currentTime; if ((j - g.t0) / g.sek - g.letzt > 12) g.letzt = Math.floor((j - g.t0) / g.sek); while (g.on && g.t0 + (g.letzt + 1) * g.sek < j + .12) { g.letzt++; A.wer = g; g.m.schritt(g.letzt, Math.max(j, g.t0 + g.letzt * g.sek)); A.wer = null; } },
    pos: function () { return this.on ? Math.max(0, (A.ctx.currentTime - this.t0) / this.sek) : ruhig ? 6 : (performance.now() / 1000 - this.t0) / this.sek; },
    male: function () {
      var g = this, r = g.ca.getBoundingClientRect(); if (r.bottom < 0 || r.top > innerHeight || !r.width) return;
      var q = Math.min(2, devicePixelRatio || 1), w = Math.round(r.width * q), h = Math.round(r.height * q); if (g.ca.width !== w || g.ca.height !== h) { g.ca.width = w; g.ca.height = h; }
      var p = g.pos(), i; if (!g.on) { if (p - g.letzt > 12) g.letzt = Math.floor(p) - 1; while (g.letzt < Math.floor(p)) { g.letzt++; g.m.schritt(g.letzt, null); } }
      var x = g.ca.getContext('2d'), W = 880, H = g.dh; x.setTransform(w / W, 0, 0, h / H, 0, 0); x.globalAlpha = 1; x.clearRect(0, 0, W, H); x.fillStyle = F.bg; x.globalAlpha = .86; x.fillRect(0, 0, W, H); x.globalAlpha = 1;
      x.strokeStyle = F.grid; x.lineWidth = 1; x.globalAlpha = .7; x.beginPath(); for (i = 55; i < W; i += 55) { x.moveTo(i + .5, 0); x.lineTo(i + .5, H); } for (i = 40; i < H; i += 41) { x.moveTo(0, i + .5); x.lineTo(W, i + .5); } x.stroke(); x.globalAlpha = 1;
      g.m.bild(x, p, W, H);
      var ws = g.m.werte(); if (ws) { x.fillStyle = 'rgba(8,6,26,.72)'; x.fillRect(0, 0, W, 38); var sp = (W - 44) / (ws.length - 1); x.font = '24px Display'; ws.forEach(function (a, k) { var b1 = x.measureText(a[0] + ' ').width, b2 = x.measureText(a[1]).width, l = 22 + k * sp - (b1 + b2) * k / (ws.length - 1); txt(x, a[0], l, 28, F.rosa); txt(x, a[1], l + b1, 28, F.mint); }); }
      var s = g.wortBis > Date.now() ? g.wort : !g.on && !g.warAn && Math.floor(Date.now() / 900) % 3 ? g.d.hinweis : null; if (g.on) g.warAn = true;
      if (s) { x.font = '30px Display'; var sb = x.measureText(s).width; x.fillStyle = 'rgba(8,6,26,.88)'; if (g.id === 'graze') { x.fillRect(404, 4, 460, 32); txt(x, s, 856, 28, F.gelb, 26, 'right'); } else { x.fillRect(W / 2 - sb / 2 - 14, H - 46, sb + 28, 36); txt(x, s, W / 2, H - 19, F.gelb, 30, 'center'); } }
      x.fillStyle = 'rgba(0,0,0,.32)'; for (i = 0; i < H; i += 3) x.fillRect(0, i, W, 1);
      for (i = 0; i < g.zeiger.length; i++) g.zeiger[i].style.transform = 'rotate(' + (-135 + g.ev(i) * 270) + 'deg)';
      var le = g.m.spur ? 0 : kl(g.m.pegel(p)) * (g.on || g.m.direkt ? 1 : .55); g.leds.forEach(function (l, k) { l.style.opacity = g.m.spur ? g.m.spur(k) : kl(le * 8 - k); });
      g.tb.forEach(function (t, k) { var o = t.a === 'on' ? g.on : t.a === 'zufall' || t.a.indexOf('hit') === 0 ? kl(1.3 - (Date.now() - g.blink[k]) / 260) : t.a === 'halt' ? g.b0 : g[t.a]; t.e.style.opacity = +o; });
    },
    weg: function () { this.schalte(false); this.lauf = false; }
  };
  D.Geraet = Geraet; D.LOOKS = LOOKS; D.klang = A;
})();
