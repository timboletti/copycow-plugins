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
  function hz(m) { return 440 * Math.pow(2, (m - 69) / 12); }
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
        A.aus.connect(k); k.connect(c.destination);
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
    kick: function (t, v, z) { var c = A.ctx, o = c.createOscillator(), g = c.createGain(); o.frequency.setValueAtTime(170, t); o.frequency.exponentialRampToValueAtTime(46, t + .09); g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.001, t + .32); o.connect(g); g.connect(z); o.start(t); o.stop(t + .34); },
    rausch: function (t, v, dauer, art, f, z, q) { var c = A.ctx, s = c.createBufferSource(), b = c.createBiquadFilter(), g = c.createGain(); s.buffer = A.noise; s.loop = true; b.type = art; b.frequency.value = f; b.Q.value = q || .7; g.gain.setValueAtTime(v, t); g.gain.exponentialRampToValueAtTime(.001, t + dauer); s.connect(b); b.connect(g); g.connect(z); s.start(t, Math.random() * .8); s.stop(t + dauer + .02); },
    ton: function (t, f, dauer, o) {
      var c = A.ctx, s = c.createOscillator(), b = c.createBiquadFilter(), g = c.createGain(); s.type = o.typ || 'sawtooth'; s.frequency.value = f;
      b.frequency.setValueAtTime(o.cut || 2500, t); if (o.zu) b.frequency.exponentialRampToValueAtTime(o.zu, t + dauer);
      g.gain.setValueAtTime(0, t); g.gain.linearRampToValueAtTime(o.v || .2, t + .004); g.gain.setValueAtTime(o.v || .2, t + Math.max(.005, dauer - .03)); g.gain.exponentialRampToValueAtTime(.001, t + dauer + .06);
      s.connect(b); b.connect(g); g.connect(o.z); if (o.echo) g.connect(A.echo); s.start(t); s.stop(t + dauer + .08);
    },
    flaeche: function (noten, cut, z, det) { var c = A.ctx, b = c.createBiquadFilter(), g = c.createGain(), os = []; b.frequency.value = cut; b.Q.value = .8; g.gain.value = .5 / noten.length; noten.forEach(function (m, i) { [-(det || 5), det || 5].forEach(function (d) { var o = c.createOscillator(); o.type = 'sawtooth'; o.frequency.value = hz(m); o.detune.value = d + i; o.connect(b); o.start(); os.push(o); }); }); b.connect(g); g.connect(z); return { os: os, g: g, aus: function () { os.forEach(function (o) { try { o.stop(); } catch (e) {} }); } }; }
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
      neu: function () { var l = 0; c = c.map(function () { l = Math.random() < .3 ? l : Math.round(rnd(-7, 7)) / 7; return l; }); },
      werte: function () { return [['PITCH', '±' + Math.round(g.ev(0) * 12) + ' st'], ['RATE', zn[idx(g.ev(1), 4)]], ['SMOOTH', pz(g.ev(2))], ['MIX', pz(g.ev(3))]]; },
      an: function (z) { var t = A.ctx.createGain(), w = A.ctx.createGain(); t.connect(z); w.connect(z); this.t = t; this.w = w; this.a = A.flaeche(akk, 1500, t); this.b = A.flaeche(akk, 1900, w); },
      aus: function () { if (this.a) { this.a.aus(); this.b.aus(); } },
      schritt: function (n, t) { if (t === null) return; if (n % 4 === 0) A.kick(t, .55, g.z); if (n % 4 === 2) A.rausch(t, .1, .05, 'highpass', 8000, g.z); var m = g.ev(3); this.t.gain.setTargetAtTime(1 - m, t, .02); this.w.gain.setTargetAtTime(m, t, .02); for (var q = 0; q < 4; q++) { var ce = k(ph(n + q / 4)) * Math.round(g.ev(0) * 12) * 100; this.b.os.forEach(function (o, i) { o.detune.setTargetAtTime(ce + (i % 2 ? 6 : -6), t + q * g.sek / 4, .006); }); } },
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
      neu: function () { kicks = kicks.map(function (_, i) { return i === 0 || Math.random() < (i % 4 ? .16 : .7) ? 1 : 0; }); },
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
      neu: function () { ton = [wahl([[1, 1, 1.5, 2, .5], [1, 1.335, 2, .75, 1], [.5, .5, .25, 1, 2], [1, 2, 3, 4, 1.5], [1, 1.02, .98, 1, 2]])][0]; g.setz(0, Math.random()); g.setz(1, rnd(.3, 1)); g.setz(2, Math.random()); g.setz(3, Math.random()); },
      werte: function () { return [['GRAINS', String(gr.length)], ['SIZE', Math.round(20 + g.ev(0) * 380) + ' ms'], ['SHAPE', pz(g.ev(2))], ['TIME', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        if (!g.tog) kopf = mod(kopf + .5 / 4 * .5, 4); var z = 1 + Math.round(g.ev(1) * 6), i; gr = gr.filter(function (q) { return n - q.p < 15; });
        for (i = 0; i < z; i++) { var ver = Math.random(), l = .02 + g.ev(0) * .38, r = wahl(ton); gr.push({ p: n + ver, l: l / g.sek, y: kl(.5 + Math.log2(r) * .22 + rnd(-.2, .2)), h: Math.random() < .2 }); if (t !== null) korn(t + ver * g.sek, l, r); }
        if (t !== null && n % 8 === 0) A.kick(t, .4, g.z);
      },
      bild: function (x, p, W, H) { gr.forEach(function (q) { var a = (p - q.p) / 16; if (a < 0) return; x.globalAlpha = 1 - a; x.fillStyle = q.h || a < .02 ? F.pink : F.v2; x.fillRect(W - a * W * 1.02 - q.l / 16 * W, 50 + (1 - q.y) * 145, Math.max(8, q.l / 16 * W), 9); }); x.globalAlpha = 1; if (g.tog) txt(x, 'FROZEN', W / 2, 205, F.gelb, 26, 'center'); },
      pegel: function () { return g.ev(1) * .8 + .1 * Math.sin(Date.now() / 90) + .1; }
    };
    function korn(t, l, r) { var c = A.ctx, s = c.createBufferSource(), e = c.createGain(), o = mod(kopf + rnd(-1, 1) * g.ev(3) * 1.8, 3.4), sp = .02 + .96 * g.ev(2); s.buffer = A.loop; s.playbackRate.value = r; e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(.42, t + l * sp); e.gain.linearRampToValueAtTime(0, t + l); s.connect(e); e.connect(g.z); e.connect(A.echo); s.start(t, o, l * r + .05); s.stop(t + l + .02); }
  };

  M['electric-cowbell'] = function (g) {
    var h = [-9, -9], jetzt = [0, 0], a = [1, 0, 0, 1, 0, 0, 1, 0, 1, 0, 0, 1, 0, 0, 1, 0], b = [0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 1, 1], ver = [1, 1.52];
    function f(k) { return 55 * Math.pow(2, g.ev(0) * 4) * ver[k]; } function de() { return .06 + g.ev(2) * g.ev(2) * 1.4; }
    function schlag(k, t) {
      jetzt[k] = Date.now(); if (t === null) return; var c = A.ctx, d = de(), sw = Math.pow(2, g.ev(1) * 4 * (k ? -1 : 1) * .8), w = g.ev(3), e = c.createGain(); e.gain.setValueAtTime(.6, t); e.gain.exponentialRampToValueAtTime(.001, t + d); e.connect(g.z || A.aus); e.connect(A.echo);
      [['triangle', 1, 1], ['square', 1 + w * 1.48, w * .5]].forEach(function (q) { var o = c.createOscillator(), v = c.createGain(); o.type = q[0]; v.gain.value = q[2]; o.frequency.setValueAtTime(Math.min(9000, f(k) * q[1] * Math.max(sw, 1 / 6)), t); o.frequency.exponentialRampToValueAtTime(f(k) * q[1], t + d * .55); o.connect(v); v.connect(e); o.start(t); o.stop(t + d + .02); });
    }
    return {
      direkt: true,
      taste: function (k) { jetzt[k] = Date.now(); A.bereit(function () { schlag(k, A.ctx.currentTime + .01); }); },
      neu: function () { g.setz(0, Math.random()); g.setz(1, Math.random()); g.setz(2, rnd(.15, .8)); g.setz(3, Math.random()); a = a.map(function () { return Math.random() < .4 ? 1 : 0; }); b = b.map(function () { return Math.random() < .35 ? 1 : 0; }); ver[1] = wahl([1.52, 2, .75, 1.26, 3.1]); },
      werte: function () { return [['TUNE', Math.round(f(0)) + ' Hz'], ['SWEEP', pz(g.ev(1))], ['DECAY', Math.round(de() * 1000) + ' ms'], ['WIDTH', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) { var i = mod(n, 16); if (t === null) { if (i === 0) jetzt[0] = Date.now(); if (i === 8) jetzt[1] = Date.now(); return; } if (a[i]) schlag(0, t); if (b[i]) schlag(1, t); if (i % 4 === 2) A.rausch(t, .07, .04, 'highpass', 8500, g.z); },
      bild: function (x, p, W, H) { [0, 1].forEach(function (k) { var s = [], i, o = k * W / 2 + 10, br = W / 2 - 20, alt = (Date.now() - jetzt[k]) / 1000, le = Math.exp(-alt / (de() + .15) * 1.4); for (i = 0; i <= br; i += 1.5) { var u = i / br, ph = (6 + g.ev(0) * 34) * ver[k] * (u + g.ev(1) * (k ? -.35 : 1.4) * (1 - Math.exp(-u * 5)) / 5), y = Math.sin(TAU * ph); y = y + g.ev(3) * .5 * Math.sign(Math.sin(TAU * ph * 2.48)); s.push([o + i, 124 + y * 58 * Math.exp(-u * (5.5 - g.ev(2) * 4.5)) * (.25 + .75 * le)]); } linie(x, s, null, 2.4); txt(x, 'CH' + (k + 1), o + br - 6, 208, F.rosa, 22, 'right'); }); nadel(x, W / 2, H); },
      pegel: function () { return Math.exp(-(Date.now() - Math.max(jetzt[0], jetzt[1])) / 1000 / (de() + .1)); }
    };
  };

  M['filter-farm'] = function (g) {
    var c = [.5, .8, .3, .95, .6, .2, .7, .45, .9, .55, .25, .75, .5, .85, .35, .65], stumm = [0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0], an = 0, w = [2, 1, .5], wn = ['1/8', '1/16', '1/32'], bass = [33, 33, 45, 33, 36, 33, 43, 40];
    function fr(i) { return 90 * Math.pow(2, g.ev(0) * 3.6 + c[i] * 4); }
    function vor() { an = g.tog ? mod(an + wahl([-2, -1, 1, 1, 2, 3]), 16) : (an + 1) % 16; }
    return {
      neu: function () { c = c.map(function () { return rnd(.08, 1); }); g.setz(0, rnd(.15, .7)); g.setz(1, rnd(.2, .95)); },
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
      neu: function () { var s = Math.random(); m = m.map(function (_, i) { return s < .3 ? i % 8 : s < .5 ? 7 - i % 8 : Math.floor(Math.random() * 8); }); pool = wahl([[0, 3, 7, 10, 12, 15, 19, 22], [0, 5, 7, 12, 14, 17, 19, 24], [0, 4, 7, 11, 12, 16, 19, 23], [0, 2, 7, 9, 12, 14, 19, 21]]); },
      werte: function () { return [['RATE', wn[idx(g.ev(0), 3)]], ['GATE', pz(g.ev(1))], ['CHANCE', pz(g.ev(2))], ['SWING', pz(g.ev(3))], ['MODE', g.b0 ? 'MARBLES' : 'FIX']]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        var r = w[idx(g.ev(0), 3)], q = r === 2 ? (n % 2 ? 0 : 1) : r === .5 ? 2 : 1, i;
        for (i = 0; i < q; i++) { an = (an + 1) % 16; if (g.b0 && Math.random() < .35) m[an] = Math.floor(Math.random() * 8); var ja = Math.random() < g.ev(2); if (ja) sp = Date.now(); if (t !== null && ja) A.ton(t + i * g.sek / 2 + (an % 2 ? g.ev(3) * g.sek * r * .6 : 0) + (g.tog ? Math.random() * .04 : 0), hz(48 + pool[m[an]]), .02 + g.ev(1) * g.sek * r * 1.5, { typ: 'square', v: .13, cut: 3200, zu: 500, z: g.z, echo: true }); }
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
      neu: function () { mel = mel.map(function () { return Math.random() < .5 ? wahl([0, 3, 5, 7, 10, 12, 15, 19]) : -1; }); mel[0] = 0; [0, 1, 2, 3].forEach(function (i) { g.setz(i, rnd(.05, .95)); }); },
      werte: function () { return [['STRUCTURE', pz(g.ev(0))], ['BRIGHT', pz(g.ev(1))], ['DAMPING', pz(g.ev(2))], ['POSITION', pz(g.ev(3))]]; },
      an: function () {}, aus: function () {},
      schritt: function (n, t) {
        an = g.tog ? mod(an + wahl([-1, 1, 1, 2]), 16) : mod(n, 16); var v = mel[an]; if (v < 0) return; sp = Date.now(); no = v; if (t === null) return;
        var f0 = hz(45 + v), d = de(), k, inh = g.ev(0) * g.ev(0) * .55, c = A.ctx;
        for (k = 1; k < 9; k++) { var f = f0 * k * (1 + inh * (k - 1) * .5), a = am(k) * .34; if (f > 9000 || a < .004) continue; var o = c.createOscillator(), e = c.createGain(), l = Math.max(.05, d / (1 + k * .35)); o.frequency.value = f; e.gain.setValueAtTime(0, t); e.gain.linearRampToValueAtTime(a, t + .003); e.gain.exponentialRampToValueAtTime(.0006, t + l); o.connect(e); e.connect(g.z); e.connect(A.echo); o.start(t); o.stop(t + l + .02); }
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
      neu: function () { g.setz(0, rnd(.3, 1)); g.setz(1, rnd(.2, .8)); g.setz(2, rnd(.25, 1)); bass = bass.map(function (_, i) { return i ? wahl([28, 28, 40, 31, 33, 38, 43]) : 28; }); },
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
      neu: function () { folge = folge.slice().sort(function () { return Math.random() - .5; }); [0, 1, 2, 3].forEach(function (i) { g.setz(i, Math.random() < .25 ? 0 : rnd(.15, .85)); }); zf = wahl([82, 110, 147, 165, 220]); },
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
        if (n % 2 === 0) sp = Date.now(); if (t === null) return; if (this.fo !== folge) { var s = this; this.e.disconnect(); try { this.o.stop(); } catch (e) {} s.an(g.z); }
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
      neu: function () { qu = qu.map(function () { return Math.floor(Math.random() * N.length); }); g.setz(0, rnd(.25, .75)); g.setz(1, Math.random()); },
      werte: function () { return [['RATE', (.15 * Math.pow(2, g.ev(0) * 6)).toFixed(2) + ' Hz'], ['DRIFT', (g.ev(1) >= .5 ? '+' : '') + Math.round((g.ev(1) - .5) * 200) + '%'], ['DEPTH', pz(g.ev(2))], ['BASE', pz(g.ev(3))]]; },
      an: function (z) { var c = A.ctx, f = this.f = c.createBiquadFilter(), v = this.v = c.createGain(), e = this.e = c.createGain(), p = this.p = c.createStereoPanner ? c.createStereoPanner() : c.createGain(); f.connect(p); p.connect(v); v.connect(z); v.connect(e); e.connect(A.echo); this.a = A.flaeche([45, 52, 57], 1600, f, 6); this.a.g.gain.value = .1; },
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
    function spiel(l, t, v) { var z = g.z; if (l === 0) A.kick(t, .8 * v, z); else if (l === 1) { A.rausch(t, .32 * v, .16, 'bandpass', 1900, z, .6); A.ton(t, 190, .06, { typ: 'triangle', v: .25 * v, z: z }); } else if (l === 2) A.rausch(t, .16 * v, .05, 'highpass', 8500, z); else if (l === 3) A.ton(t, 330, .05, { typ: 'triangle', v: .25 * v, cut: 1800, zu: 300, z: z }); else { A.ton(t, 562, .09, { typ: 'square', v: .07 * v, cut: 4000, zu: 900, z: z, echo: true }); A.ton(t, 845, .09, { typ: 'square', v: .06 * v, cut: 4000, zu: 900, z: z }); } }
    return {
      neu: function () { kuh = { x: Math.random(), y: Math.random() }; for (var l = 0; l < 5; l++) g.setz(l, rnd(l < 2 ? .4 : .15, .85)); g.setz(5, Math.random() * .4); },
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

  /* ---------- Gerät ---------- */
  function el(n, k, e) { var a = document.createElement(n); if (k) a.className = k; if (e) e.appendChild(a); return a; }
  function platz(a, x, y, w, h) { a.style.cssText += ';left:calc(' + x + '*var(--u));top:calc(' + y + '*var(--u));width:calc(' + w + '*var(--u));height:calc(' + h + '*var(--u))'; return a; }
  function pfad(t, k) { return '<svg class="' + (k || '') + '" viewBox="' + t.b + '" aria-hidden="true"><path d="' + t.d + '"/></svg>'; }

  function Geraet(ziel, id, look) {
    var g = this, d = g.d = D.geraete[id], gz = id === 'graze'; g.id = id; g.bpm = d.bpm || 118; g.sek = 60 / g.bpm / 4; g.H = gz ? 774 : 650;
    g.v = d.regler.map(function (r) { return r[1]; }); g.tog = g.mod = g.b0 = g.b1 = g.on = g.wander = false; if (gz) g.wander = true; g.gr = 1; g.zeiger = []; g.aus = [];
    ziel.innerHTML = ''; var e = g.e = el('div', 'dev', ziel); e.setAttribute('role', 'group'); e.setAttribute('aria-label', d.name + ', playable demo'); e.style.aspectRatio = '960/' + g.H;
    var innen = g.i = el('div', 'dev-i', e);
    g.bild = platz(el('img', 'dev-b', innen), 0, 0, 960, g.H); g.bild.alt = '';
    var ti = platz(el('div', 'dev-t', innen), 40, 25, d.titel.w * .054, d.titel.h * .054); ti.innerHTML = pfad(d.titel);
    var su = el('div', 'dev-s hand', innen); su.textContent = d.zusatz; platz(su, 40, 68, 600, 30);
    var lo = platz(el('img', '', innen), 718, 36, 174, 46); lo.src = 'img/logo_dunkel.svg'; lo.alt = 'COPYCOW';
    var ca = g.ca = platz(el('canvas', 'dev-d', innen), 40, 130, 880, gz ? 250 : 220); g.dh = gz ? 250 : 220; ca.setAttribute('aria-hidden', 'true');
    ca.addEventListener('pointerdown', function (o) { if (!g.m.tipp) return; ca.setPointerCapture(o.pointerId); g.tippt = true; tp(o); }); ca.addEventListener('pointermove', function (o) { if (g.tippt) tp(o); }); ca.addEventListener('pointerup', function () { g.tippt = false; }); ca.addEventListener('pointercancel', function () { g.tippt = false; });
    function tp(o) { var r = ca.getBoundingClientRect(); g.m.tipp(kl((o.clientX - r.left) / r.width), kl((o.clientY - r.top) / r.height)); }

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
    ev: function (i) { return this.mod ? kl(this.v[i] + .24 * Math.sin(performance.now() / 1000 * (.55 + (i % 5) * .31) + i * 2.1)) : this.v[i]; },
    setz: function (i, v) { this.v[i] = kl(v); this.aus[i].setAttribute('aria-valuenow', Math.round(this.v[i] * 100)); if (this.greift === i || document.activeElement === this.aus[i]) this.sage(this.d.regler[i][0] + ' ' + pz(this.v[i]), 700); },
    sage: function (s, ms) { this.wort = s; this.wortBis = Date.now() + (ms || 1400); },
    zufall: function () { this.m.neu(); this.name = wahl(N1) + ' ' + wahl(N2) + ' ' + wahl(N3); this.sage(this.name, 2600); },
    look: function (l) { this.lo = l; var g = this; g.bild.src = 'img/geraete/' + g.id + '-' + l + '.webp'; g.e.style.setProperty('--tinte', g.d.tinte[LOOKS.indexOf(l)]); g.lk.forEach(function (b, i) { b.setAttribute('aria-pressed', LOOKS[i] === l); }); },
    zeig: function () { var g = this; g.tb.forEach(function (t) { if (t.a === 'on') t.k.setAttribute('aria-pressed', g.on); if (t.a === 'b0' || t.a === 'wander') t.k.setAttribute('aria-pressed', !!g[t.a]); }); g.tgB.style.opacity = g.tog ? 1 : 0; g.tg.setAttribute('aria-pressed', g.tog); g.moB.src = 'img/hebel_' + (g.mod ? 'unten' : 'oben') + '.webp'; g.mk.setAttribute('aria-pressed', g.mod); g.e.classList.toggle('laeuft', g.on); },
    schalte: function (an) {
      var g = this; if (an === g.on) return;
      if (an) { if (!A.start()) return; g.z = A.ctx.createGain(); g.z.gain.setValueAtTime(0, A.ctx.currentTime); g.z.gain.linearRampToValueAtTime(1, A.ctx.currentTime + .05); g.z.connect(A.aus); g.m.an(g.z); g.t0 = A.ctx.currentTime + .08; g.letzt = -1; g.on = true; g.uhr = setInterval(function () { g.plane(); }, 25); g.plane(); }
      else { g.on = false; clearInterval(g.uhr); var z = g.z, m = g.m; z.gain.setTargetAtTime(0, A.ctx.currentTime, .03); setTimeout(function () { m.aus(); z.disconnect(); }, 220); g.z = null; g.t0 = performance.now() / 1000; g.letzt = -1; if (g.m.direkt) g.tog = false; }
      g.zeig();
    },
    plane: function () { var g = this, j = A.ctx.currentTime; if ((j - g.t0) / g.sek - g.letzt > 12) g.letzt = Math.floor((j - g.t0) / g.sek); while (g.on && g.t0 + (g.letzt + 1) * g.sek < j + .12) { g.letzt++; g.m.schritt(g.letzt, Math.max(j, g.t0 + g.letzt * g.sek)); } },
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
  D.Geraet = Geraet; D.LOOKS = LOOKS;
})();
