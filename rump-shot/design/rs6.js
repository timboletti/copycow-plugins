/* RUMP-SHOT: Clap, Snare und Rim klingen parallel, eine Note loest alle aus. Doppelte Abtastrate.
   CLAP: 1 bis 8 Haende, jede mit eigenem Rauschen, Filter und Zeitpunkt. SNARE: Fellmoden mit Tonhoehenknick plus Teppich. RIM: Holz- und Metallmoden plus Stock-Klick.
   Danach gemeinsam DRIVE, SNAP, COMP und ein kleiner Raum mit GATE. */
function RS(sr) {
  const p = { ot: .5, od: .4, oc: .4, ol: .75, oa: 0, oe: .5, ow: 0, oy: .2, ct: .5, cd: .5, cc: .5, cl: .75, ca: 0, ce: .5, cy: .1, nt: .5, nd: .5, nc: .5, nl: .75, na: 0, ne: .5, ny: .1, nw: 1, wi: .3, dv: 0, tr: 1, out: .75, om: 0, cm: 0, nm: 0, on: [1, 1, 1], sn: 0, co: 0, rm: 0, rs: .4, gate: 0 }, fs = sr * 2, V = []; let seed = 420, og = 1, w = 0;
  const T = 24, hb = new Float64Array(T); { const bes = x => { let s = 1, t = 1; for (let k = 1; k < 30; k++) { t *= x * x / (4 * k * k); s += t; } return s; }; let sum = 0; for (let i = 0; i < T; i++) { const k = 2 * i + 1, x = k / (2 * T); hb[i] = Math.sin(Math.PI / 2 * k) / (Math.PI * k) * bes(6.8 * Math.sqrt(1 - x * x)) / bes(6.8); sum += hb[i]; } for (let i = 0; i < T; i++) hb[i] *= .25 / sum; }
  const pkv = new Float64Array(6), rL = new Float64Array(128), rR = new Float64Array(128);
  // CLAP: Band 1 Hz, Guete, Pegel | Band 2 Hz, Guete, Pegel | Luft | Hochpass, Hoehen bis | Schlag s, Abstand s, Unruhe | Ausklang Pegel, Laenge | Grundzerre | Handteller Hz, Pegel | Stufen | Eigenheit der Haende
  // 0 bis 8 SYNTH: eine Rauschquelle, Hammer im festen Raster, wie in alten Drummachines. 9 bis 17 HUMAN: jede Hand ist eine Person mit eigener Groesse, Woelbung, Kraft und eigenem Timing
  const CK = [
    [1020, 1.7, 1, 2300, 1.2, .32, .05, 560, 9500, .0052, .0105, .06, .55, 1, .12, 0, 0, 0, .1],       // 808
    [1180, 1.2, 1, 3100, .9, .55, .16, 700, 13500, .0040, .0098, .04, .42, 1.15, .22, 0, 0, 0, .1],    // 909
    [1500, 1.5, 1, 4200, 1, .45, .12, 900, 12000, .0028, .0070, .10, .30, .55, .1, 0, 0, 90, .1],      // 707
    [1320, 1, .9, 2700, .8, .6, .10, 480, 11000, .0062, .0125, .15, .50, .8, .15, 640, .25, 220, .2],  // LINN
    [900, .9, 1, 1900, .8, .5, .02, 330, 5200, .0075, .0120, .3, .6, 1.2, .6, 420, .3, 150, .2],       // DUST
    [1900, .8, .7, 4800, .8, .9, .30, 1100, 17000, .0022, .0060, .08, .40, .7, .3, 0, 0, 0, .1],       // CRACK
    [1450, 5, 1.7, 2900, 4, .9, .03, 700, 14000, .0060, .0090, .02, .35, .7, .35, 1450, .7, 0, .05],   // ZAP
    [2600, .5, .6, 6200, .6, 1, .55, 1500, 18000, .0016, .0080, .02, .60, 1.3, .1, 0, 0, 0, .05],      // HISS
    [1100, 2, 1.2, 2200, 2, .7, .05, 500, 8000, .0045, .0110, 0, .45, .8, .4, 0, 0, 14, .05],          // CHIP
    [1150, 2.4, 1, 2050, 1.6, .5, .08, 420, 12500, .0045, .0140, .75, .28, .8, .05, 780, .5, 0, .8],   // PALMS
    [620, 4.5, 1.7, 1500, 2, .35, .03, 260, 9000, .0065, .0150, .7, .18, .7, .04, 560, 1.1, 0, .7],    // CUPPED
    [1750, 1.6, 1, 3400, 1.3, .8, .16, 700, 15500, .0026, .0130, .7, .22, .6, .06, 0, 0, 0, .8],       // FLAT
    [2500, 2.2, .9, 4300, 1.6, .8, .10, 1100, 16000, .0018, .0110, .8, .12, .45, .03, 0, 0, 0, .7],    // FINGERS
    [2300, 7, 1.5, 3600, 5, .5, .02, 900, 12000, .0055, .0300, .2, .10, .45, .02, 1750, 1.1, 0, .5],   // SNAP
    [430, 2.6, 1.6, 1700, 1.4, .55, .05, 170, 9500, .0085, .0200, .6, .22, .6, .08, 300, 1.2, 0, .6],  // THIGH, Schlag aufs Bein
    [700, 1.6, 1.3, 1250, 1.2, .4, .01, 280, 3800, .0090, .0160, .7, .25, .7, .02, 380, .5, 0, .6],    // GLOVES
    [1420, 2.2, 1, 2350, 1.6, .42, .03, 400, 9000, .0017, .2550, 1, .13, 1.6, .04, 700, .3, 0, 1.15, 1], // CROWD: die erste Hand sitzt auf der Note und in der Mitte, alle anderen fallen frei verteilt danach, bis zu 32
    [760, 6, 1.6, 1240, 7, 1.1, .01, 260, 8000, .0090, .0460, .25, .12, .6, .15, 610, 1.3, 0, .5]];    // HOOF
  // RIM: Moden [Hz, Pegel, Ausklang s] tief nach hoch | Klick Hz, Guete, Pegel, Laenge | Knick | Teppich Pegel, Laenge | Grundzerre | Hochpass, Hoehen bis | Pegel
  const RK = [
    [[[455, .8, .030], [1667, 1, .026]], 3800, 1, .10, .0010, .25, 0, .1, .35, 300, 15000, 1],                                        // 808
    [[[221, .8, .042], [500, 1, .034], [1010, .75, .022]], 4200, .8, .30, .0016, .5, 0, .1, .7, 240, 16000, 1],                       // 909
    [[[830, .7, .024], [1710, 1, .018], [2680, .5, .012]], 5200, 1, .35, .0022, .1, 0, .1, .2, 500, 12500, 1],                        // 707
    [[[395, 1, .060], [815, .55, .036], [1730, .7, .020], [2950, .3, .010]], 3400, 1, .5, .0030, .15, 0, .1, .1, 220, 11000, 1],      // CROSS
    [[[205, 1, .110], [338, .8, .080], [1790, .7, .034], [3320, .45, .020]], 4300, .7, .8, .0040, .6, .55, .15, .45, 130, 15500, 1],  // SHOT
    [[[1240, .12, .030], [2490, 1, .070], [5060, .16, .024]], 6000, 1, .12, .0010, .03, 0, .1, .02, 700, 17000, 1],                   // CLAVE
    [[[790, 1, .056], [1475, .7, .030], [2360, .35, .016]], 3000, 1.4, .3, .0020, .12, 0, .1, .08, 380, 12000, 1],                    // WOOD
    [[[1920, .7, .014], [3140, 1, .012], [4710, .6, .009]], 6500, 1.2, .8, .0016, .05, 0, .1, .1, 1100, 17500, 1],                    // STICKS
    [[[611, .7, .150], [1012, .8, .190], [1687, 1, .130], [2741, .6, .090], [4380, .4, .060]], 5400, 1, .4, .0014, .04, 0, .1, .15, 340, 16000, 1]]; // PAIL, der Rand vom Milcheimer
  // SNARE: wie RIM, hinten zusaetzlich die Mitte des Teppichs in Hz
  const SK = [
    [[[178, 1, .100], [330, .6, .060]], 3600, 1, .15, .0010, .18, .80, .160, .10, 120, 7800, 1, 2700],                               // 808
    [[[186, 1, .085], [342, .7, .050]], 3900, .8, .32, .0018, .40, 1, .180, .20, 110, 9500, 1, 3100],                                // 909
    [[[210, .9, .060], [410, .5, .035]], 3900, 1, .38, .0020, .16, .80, .115, .10, 160, 8200, 1, 3000],                              // 707
    [[[195, 1, .070], [290, .5, .060], [620, .25, .030]], 2800, .8, .55, .0032, .20, .90, .165, .25, 130, 7000, 1, 2200],            // LINN
    [[[262, 1, .045], [498, .6, .028], [880, .3, .015]], 4300, .9, .55, .0016, .22, .70, .070, .15, 190, 10000, 1, 3700],            // TIGHT
    [[[168, 1, .090], [301, .6, .060]], 2200, .8, .30, .0040, .15, 1.1, .210, .60, 120, 4800, 1, 1800],                              // DUST
    [[[232, .9, .050], [430, .5, .030]], 5000, .7, .80, .0015, .34, 1.2, .180, .30, 200, 12500, 1, 4500],                            // TRAP
    [[[190, .25, .050], [350, .15, .030]], 2600, .7, .10, .0080, .05, 1.1, .270, .02, 220, 7500, 1, 2500],                           // BRUSH
    [[[305, 1, .120], [560, .8, .080], [905, .5, .050], [1490, .3, .030]], 3900, .8, .75, .0022, .15, .90, .100, .10, 200, 10000, 1, 3500]]; // MARCH
  const TB = [CK, RK, SK], PF = 'ocn', WG = [1, .3, .6];
  const LG = [[1.532, 0.986, 1.638, 1.018, 0.938, 0.754, 1.357, 0.531, 1.327, 1.469, 1.327, 1.153, 1.372, 1.279, 0.931, 1.431, 2.872, 1.145], [0.412, 0.412, 0.648, 0.457, 0.491, 0.737, 0.65, 0.513, 0.219], [0.603, 0.569, 0.762, 0.732, 0.597, 0.59, 0.626, 1.366, 0.393]];
  const rnd = () => (seed = (Math.imul(seed, 1664525) + 1013904223) | 0) / 2147483648, lv = x => x < .001 ? 0 : Math.pow(x / .75, 2.4), G = f => Math.tan(Math.PI * Math.min(f, fs * .42) / fs), ex = t => Math.exp(-1 / (Math.max(.0001, t) * fs));
  const clamp1 = x => Math.max(0, Math.min(1, x)); let B = 0, LP = 0, YR = 0; const svf = (s, i, x, g, r) => { const h = 1 / (1 + r * g + g * g), hp = (x - (r + g) * s[i] - s[i + 1]) * h, b = g * hp + s[i]; s[i] = g * hp + b; const l = g * b + s[i + 1]; s[i + 1] = g * b + l; B = b; LP = l; return hp; };
  // Laengen in Sekunden, auch fuer das Bild
  const hands = (c, M) => CK[M][19] ? Math.round(Math.pow(32, c)) : 1 + Math.round(c * 7), gap = (M, e) => CK[M][19] ? CK[M][10] * Math.pow(e, 1.5) : CK[M][10] * (e < .02 ? 0 : Math.pow(e * 2, 1.5)), tail = (M, d) => .06 * Math.pow(13, d) * CK[M][13], rk = d => .3 * Math.pow(11, d);
  const len = (h, M) => h ? TB[h][M][0].reduce((m, q) => Math.max(m, q[2]), TB[h][M][6] ? TB[h][M][7] * .8 : 0) * rk(p[PF[h] + 'd']) * 3 : tail(M, p.od) + (CK[M][19] ? 1 : hands(p.oc, M) - 1) * gap(M, p.oe);
  let pm = 0, cq = 1, cs = 1, xg = 0, rg = LNk(); function LNk() { return new Float64Array(8); } let lc = 0, dv = 0;
  const vox = v => {
    if (v.wait > 0) { v.wait--; YR = 0; return 0; } const t = v.t; v.t += 1 / fs; let y = 0, y2 = 0; const K = v.K, s = v.s;
    if (!v.h) {
      for (let i = 0; i < v.H.length; i++) { const q = v.H[i]; if (t < q.at) continue; if (!q.last && !q.mic && q.e < .0006) continue; const n = rnd(), a = t - q.at; q.e *= q.kb; if (q.mic && a > q.mic) { q.e += q.me; q.mic = 0; } if (q.last) q.t *= v.kt; const on = Math.min(1, a / .00025), e = (q.e + (q.last ? q.t * K[12] : 0)) * on * q.g, x = n * e; svf(q.s, 0, x, q.g1, 1 / K[1]); let z = B / K[1] * K[2]; svf(q.s, 2, x, q.g2, 1 / K[4]); z += B / K[4] * K[5] + x * K[6]; if (K[16]) { q.ph += q.f; z += Math.sin(6.28318 * q.ph) * q.e * q.e * K[16] * .32 * on * q.g; } y += z * (1 - q.pn); y2 += z * (1 + q.pn); }
    } else {
      const kn = 1 + K[5] * Math.exp(-t / .0016), on = Math.min(1, t / .00012); for (let i = 0; i < v.a.length; i++) { v.ph[i] += v.f[i] * kn; y += Math.sin(6.28318 * v.ph[i]) * v.a[i]; v.a[i] *= v.k[i]; } y *= on * .62;
      const n = rnd(); v.ce *= v.kc; svf(s, 4, n * v.ce, v.g1, 1 / K[2]); y += B * v.ca * on; if (K[6]) { v.se *= v.ks; svf(s, 6, n * v.se, v.g2, 1.1); y += (B * .85 + n * v.se * (v.h === 2 ? .1 : .25)) * K[6] * v.sg * Math.min(1, t / .0012); }
    }
    if (v.bits) { v.sc += 26000 / fs; if (v.sc >= 1) { v.sc -= 1; v.sv = Math.round(y * v.bits) / v.bits; } y = v.sv * .75 + y * .25; if (!v.h) { if (v.sc < 26000 / fs) v.s2 = Math.round(y2 * v.bits) / v.bits; y2 = v.s2 * .75 + y2 * .25; } }
    const g = v.dg; y = (Math.tanh(g * y + v.bi) - v.b0) * v.dn; y = svf(s, 0, y, v.gh, 1.1); svf(s, 2, y, v.gl, 1.2); y = LP; if (!v.h) { y2 = (Math.tanh(g * y2 + v.bi) - v.b0) * v.dn; y2 = svf(s, 4, y2, v.gh, 1.1); svf(s, 6, y2, v.gl, 1.2); y2 = LP; } else { if (v.hc) { svf(s, 10, y, v.hc, 1.848); y = LP; svf(s, 8, y, v.hc, .765); y = LP; } y2 = y; }
    if (v.fade) { v.k0 *= v.fade; if (v.k0 < .0005) v.dead = 1; } if (t > v.end) v.dead = 1; YR = y2 * v.v * v.k0; return y * v.v * v.k0;
  };
  // Raum: acht Verzoegerungen im Kreis, SIZE streckt sie weich, GATE klappt ihn nach dem Schlag zu
  const LN = [.0113, .0151, .0187, .0229, .0277, .0331, .0397, .0461], ND = 1 << Math.ceil(Math.log2(sr * .075)), DB = LN.map(() => new Float32Array(ND)), dm = new Float64Array(8), o8 = new Float64Array(8), PD = new Float32Array(2048), hx = new Float64Array(4); let dp = 0, sz = -1, gt = 0, ga = 0, send = 0, fl = 0, sl2 = 0, cg = 0, sm = 0, cm = 0;
  const hc = new Float64Array(4), gc = Math.tan(Math.PI * 110 / sr), gx = Math.tan(Math.PI * 260 / sr);
  return {
    p, pkv, TB, LG, hands, gap, len, tail, n: () => V.length, trig(m) {
      gt = 0; while (V.length > 26) V.shift();
      for (let h = 0; h < 3; h++) {
        if (m.only === undefined ? !p.on[h] : m.only !== h) continue; const P = k => p[PF[h] + k], M = P('m') | 0, K = TB[h][M], vy = P('y');
        V.forEach(o => { if (o.h === h) o.fade = Math.exp(-1 / ((h ? .002 : .006) * fs)); });
        // WIDE: ein zweiter, eigener Schlag statt einer Kopie, einer links, einer rechts. Nichts laeuft phasengleich, darum loescht sich in Mono nichts aus
        const wi = p.wi * WG[h], tw = p.wi > .01 ? 2 : 1, late = rnd() > 0 ? 1 : 0, two = Math.min(1, p.wi * 4), lev = tw > 1 ? 1 / Math.sqrt(1 + two * two) : 1, vt = rnd() * vy * 1.6, vl = 1 - Math.abs(rnd()) * vy * .35, dec = 1 + rnd() * vy * .35;
        for (let k = 0; k < tw; k++) {
          const off = tw > 1 ? (k ? 1 : -1) * wi : 0, r = Math.pow(2, ((P('t') - .5) * 24 + vt + off * (h ? .22 : .5)) / 12), D = (h ? K[8] : K[14]) * .5, g = 1 + D * D * 15 + D * 1.5, bi = .22 * D;
          const v = { h, K, t: 0, s: new Float64Array(12), hc: h === 2 && p.nw < .985 ? G(900 * Math.pow(20, p.nw)) : 0, sc: 1, sv: 0, s2: 0, dg: g, bi, b0: Math.tanh(bi), dn: 1.1 / Math.pow(g, .58), wait: (P('a') * .06 + (tw > 1 && k === late ? .0015 + (h ? .004 : .012) * wi : 0)) * fs, v: Math.pow(m.vel, 1.4) * vl * LG[h][M] * lev * (k ? two : 1), k0: 1, fade: 0, dead: 0, pan: Math.sign(off) * Math.pow(Math.abs(off), .6), gh: G((h ? K[9] : K[7]) * Math.pow(r, .8)), gl: G((h ? K[10] : K[8]) * (.6 + .4 * m.vel) * Math.pow(r, .4)) };
          if (!h) {
            const N = hands(clamp1(p.oc + rnd() * vy * .12), M), cr = K[19], gp = gap(M, p.oe), d = tail(M, p.od) * dec, un = K[11], ow = K[18], sy = Math.min(1, p.oe * 2), nm = Math.pow(N, .5 - .36 * sy); let at = 0; v.bits = K[17]; v.kt = ex(d / 5.5); v.H = [];
            // Jede Hand hat feste Eigenheiten. VARY wuerfelt sie bei jedem Schlag neu, ganz links bleibt der Clap immer gleich
            const own = (i, j) => { const f = Math.sin((i + 1) * 127.1 + j * 311.7 + k * 74.7 + M * 9.3) * 43758.5453, x = (f - Math.floor(f)) * 2 - 1; return x + (rnd() - x) * Math.min(1, vy * 1.6); };
            if (cr) for (let i = 0; i < N; i++) { const a = (own(i, 5) + 1) / 2, q = Math.pow(2, own(i, 0) * (.06 + ow * .5)); v.H.push({ pn: i ? own(i, 6) * p.ow : 0, at: i ? a * gp : 0, last: !i, e: 1, t: 1, kb: ex(K[9] * (.8 + .4 * p.od) * (1 + .3 * own(i, 2))), mic: .0012 + .0008 * (1 + own(i, 3)), me: .3 + .25 * own(i, 4), g: (i ? .64 + .36 * own(i, 1) : 1) / Math.pow(N, .3), s: new Float64Array(4), g1: G(K[0] * r * q), g2: G(K[3] * r * q * (1 + .15 * own(i, 1))), f: K[15] * r * q / fs, ph: 0 }); }
            else for (let i = 0; i < N; i++) {
              const last = i === N - 1, q = Math.pow(2, own(i, 0) * (.06 + ow * .5)), big = own(i, 1), hum = M > 8;
              // SPREAD: die Haende stehen abwechselnd links und rechts. Die letzte klatscht zu zweit, damit auch der Ausklang breit wird. Links plus rechts bleibt immer gleich, darum fehlt in Mono nichts
              const sp = p.ow, side = i & 1 ? 1 : -1; for (let z = 0, two = last && sp > .01 ? 2 : 1; z < two; z++) v.H.push({ pn: two > 1 ? (z ? 1 : -1) * sp * .92 : side * sp * (.55 + .4 * Math.abs(own(i, 6))), at, last, e: 1, t: 1, kb: ex(K[9] * (.8 + .4 * p.od) * (1 + ow * .35 * own(i, 2))), mic: hum ? .0012 + .0011 * (1 + own(i, 3)) : 0, me: hum ? .3 + .25 * own(i, 4) : 0, g: (last ? 1 : .74 + .2 * i / N + big * .3 * ow) / nm / (two > 1 ? 1 + .41 * Math.min(1, sp * 4) : 1), s: new Float64Array(4), g1: G(K[0] * r * q), g2: G(K[3] * r * q * (1 + ow * .15 * big)), f: K[15] * r * q / fs, ph: 0 });
              at += Math.max(0, gp * (1 + own(i, 5) * un * .85));
            }
            if (cr) at = gp;
            v.end = at + d * 1.1 + .04;
          } else {
            const b = P('c'), q = rk(P('d')) * dec, n = K[0].length; v.ph = K[0].map(() => 0); v.f = K[0].map(z => z[0] * r / fs); v.a = K[0].map((z, i) => z[1] * (h === 2 ? Math.min(1.25, 1.75 - 1.5 * b) : 1 + (b - .5) * 1.7 * (1 - 2 * i / (n - 1)))); v.k = K[0].map(z => ex(z[2] * q * .5)); v.ce = 1; v.kc = ex(K[4] * (.7 + .6 * P('d'))); v.ca = K[3] * (h === 2 ? 1 : 1.7 - 1.4 * b) * Math.pow(P('e') * 2, 1.6); v.g1 = G(K[1] * Math.pow(r, .6)); v.se = 1; v.sg = h === 2 ? .04 + 1.9 * b * b + b * .5 : 1; v.ks = ex(K[7] * q * .35); v.g2 = G((K[12] || 2600) * Math.pow(r, .5));
            v.end = Math.max(...K[0].map(z => z[2] * 4), K[6] ? K[7] * 2.4 : 0) * q + .03;
          }
          V.push(v);
        }
      }
    },
    run(L, R, n, i0) {
      const sT = Math.pow(p.rm, 1.4) * 1.5, GN = [lv(p.ol), lv(p.cl), lv(p.nl)], o = lv(p.out) * p.tr;
      for (let i = i0 || 0; i < n; i++) {
        lc++; dv += (p.dv - dv) * .002; const dg = 1 + dv * dv * 13 + dv * 1.6, dn = 1 / Math.pow(dg, .62), db = .2 * dv, d0 = Math.tanh(db);
        for (let z = 0; z < 2; z++) { let l = 0, r = 0; for (let j = 0; j < V.length; j++) { const v = V[j]; if (v.dead) continue; const g = GN[v.h], a = vox(v) * g, b = YR * g, q = v.pan * .85; const al = a * (1 - q), br = b * (1 + q), hx2 = v.h * 2; l += al; r += br; pkv[hx2] = Math.max(pkv[hx2], Math.abs(al)); pkv[hx2 + 1] = Math.max(pkv[hx2 + 1], Math.abs(br)); } if (dv > .002) { l += (dn * (Math.tanh(dg * l + db) - d0) - l) * Math.min(1, dv * 8); r += (dn * (Math.tanh(dg * r + db) - d0) - r) * Math.min(1, dv * 8); } w = (w + 1) & 127; rL[w] = l; rR[w] = r; }
        for (let j = V.length; j--;) if (V[j].dead) V.splice(j, 1);
        let l = .5 * rL[(w - 2 * T + 1) & 127], r = .5 * rR[(w - 2 * T + 1) & 127]; for (let j = 0; j < T; j++) { const a = (w - 2 * T - 2 * j) & 127, b = (w - 2 * T + 2 + 2 * j) & 127; l += hb[j] * (rL[a] + rL[b]); r += hb[j] * (rR[a] + rR[b]); }
        // SNAP: hebt nur den Anschlag. COMP: drueckt zusammen und holt den Ausklang hoch
        const pk = Math.max(Math.abs(l), Math.abs(r)); fl += (pk - fl) * (pk > fl ? .2 : 1 / (.012 * sr)); sl2 += (pk - sl2) * (pk > sl2 ? 1 / (.012 * sr) : 1 / (.06 * sr)); sm += (p.sn - sm) * .001; cm += (p.co - cm) * .001;
        const tr = Math.max(0, (fl - sl2) / (fl + sl2 + .002)), sg = 1 + sm * (1.5 * tr - .22 * (1 - tr)); l *= sg; r *= sg; if (cm > .002) { pm = Math.max(pm, pk * sg); if ((lc & 7) === 0) { const k = Math.max(0, 20 * Math.log10(Math.max(pm, 1e-5)) + 26) * .72 * cm; pm = 0; cg += (k - cg) * Math.min(1, 8 / ((k > cg ? .0035 : .085) * sr)); cq = Math.pow(10, (cm * 9.5 - cg) / 20); } cs += (cq - cs) * .06; l *= cs; r *= cs; }
        // Raum
        const S = p.rs; if (sz < 0) sz = S; sz += (S - sz) * .0002; send += (sT - send) * .001; PD[dp & 2047] = (l + r) * .5; if (send > .0005) {
          let x = PD[(dp - Math.round(.004 * sr)) & 2047]; x = svf(hx, 0, x, gx, 1.2); const st = .45 + sz * 1.1; if ((lc & 7) === 0 || !xg) { const rt = .16 * Math.pow(16, sz); xg = 1 - Math.exp(-6.28318 * (8200 - 3800 * sz) / sr); for (let j = 0; j < 8; j++) rg[j] = Math.pow(10, -3 * LN[j] * st / rt); } const dc = xg; let sum = 0;
          for (let j = 0; j < 8; j++) { const dl = LN[j] * st * sr, a = Math.floor(dl), f = dl - a, D = DB[j], u = D[(dp - a) & (ND - 1)], y = u + (D[(dp - a - 1) & (ND - 1)] - u) * f; dm[j] += (y - dm[j]) * dc; o8[j] = dm[j]; sum += dm[j]; } sum *= .25;
          for (let j = 0; j < 8; j++) DB[j][dp & (ND - 1)] = (o8[j] - sum) * rg[j] + x * (j & 1 ? -1 : 1);
          gt += 1 / sr; const open = !p.gate || gt < .07 + .3 * sz ? 1 : 0; ga += (open - ga) * (open ? .02 : 1 / (.009 * sr)); const q = send * ga * (p.gate ? 1.25 : 1) * .5; l += (o8[0] + o8[2] - o8[5] - o8[7]) * q; r += (o8[1] + o8[3] - o8[4] - o8[6]) * q;
        } dp = (dp + 1) & 0x3fffffff;
        l = svf(hc, 0, l, gc, 1.414); r = svf(hc, 2, r, gc, 1.414); og += (o - og) * .002; l *= og; r *= og;
        L[i] = Math.abs(l) < .75 ? l : Math.sign(l) * (.75 + .24 * Math.tanh((Math.abs(l) - .75) / .24)); R[i] = Math.abs(r) < .75 ? r : Math.sign(r) * (.75 + .24 * Math.tanh((Math.abs(r) - .75) / .24));
      }
    }
  };
}
