// HAY-HAT, der ganze Klang, ohne JUCE. Zwei Hihats mit doppelter Abtastrate: sechs verstimmte Rechtecke und ihre Ringprodukte,
// drei Baender mit eigenem Ausklang, Verzerrer hinter der Huellkurve, TAK aus Tick, Holz und Luft, SWIRL (Phaser), dazu ein kleiner Raum.
// Zeile fuer Zeile aus dem Mockup uebernommen und dagegen geprueft: beide liefern dieselben Samples.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>

namespace hay
{
enum { Open, Closed };
constexpr int kTypes = 9;
// Reihenfolge des Drehrads. Die Zahl ist die Nummer im Klangteil
struct Type { const char* name; const char* hint; int id; };
inline const Type kType[kTypes] = { { "808", "DIRTY CLASSIC", 0 }, { "909", "BRIGHT HOUSE", 1 }, { "606", "THIN AND FAST", 6 }, { "SWEAT", "RAW SAMPLER", 5 }, { "SILK", "SMOOTH SINES", 4 }, { "DUST", "DARK TAPE", 3 }, { "BRASS", "RINGING METAL", 2 }, { "TIN", "CHEAP TOY", 7 }, { "RIDE", "LONG BELL", 8 } };
enum { kRide = 8 };

inline double swirlOf (int on, int h) { static const double k[3][2] = { { 1, 0 }, { 1, .4 }, { 0, .8 } }; return k[on][h]; }   // beide: die geschlossene bekommt weniger
struct Layer { int id = 0; double t = .5, d = .5, c = .2, pan = .5, l = 0, q = 1; };   // zweite und dritte Hat auf jedem offenen Schlag. pan: 0 links, 1 rechts. l: LEVEL, 0 = aus. q: CUT, 1 = offen
struct Settings
{
    double ot = .5, od = .55, oc = .1, ox = .5, ow = 0, ol = .75, ct = .5, cd = .2, cc = .3, cx = .6, cw = 0, cl = .75, out = .75, oq = 1, cq = 1, op = .5, cp = .5;   // o: offen, c: zu | t TUNE, d DECAY, c COLOR, x DIRT/TAK, w WIDE, l LEVEL, q CUT (1 = offen), p PAN
    int om = 0, cm = 0, choke = 0, shape = 0, swirlOn = 1;   // swirlOn: 0 nur offen, 1 beide, 2 nur zu
    std::array<Layer, 2> ly {};
    double swirl = 0, li = .125, drunk = 0, stoned = 0;   // li: LFO-Durchlaeufe je Sekunde
};
struct Hit { int h = 0; float vel = 1, tune = 0, dec = 1, pan = 0, mv = 0; bool echo = false, sync = false; double lf = 0; };

// LFO, eine Formel fuer Ton und Bild. ph in Durchlaeufen seit dem Start, Ergebnis -1 bis 1
inline double lfo (int k, double ph)
{
    const double n = std::floor (ph), f = ph - n; auto h = [] (double i) { const double q = std::sin (i * 127.1 + 3.7) * 43758.5453; return (q - std::floor (q)) * 2 - 1; };
    switch (k) { case 1: return 2 * f - 1; case 2: return 1 - 2 * f; case 3: return f < .5 ? 1 : -1; case 4: return h (n); case 5: { const double u = f * f * (3 - 2 * f); return h (n) * (1 - u) + h (n + 1) * u; } default: return std::sin (6.283185 * f); }
}
inline double cutHz (double x) { return 1100 * std::pow (18.0, x); }   // CUT, ab .998 ist es ganz aus dem Weg
inline double lengthOf (int h, int id, double decay) { static const double m[kTypes] = { 1, 1, 1, 1, 1, 1, .8, 1, 3 }; return m[id] * (h ? .02 * std::pow (12.0, decay) : .12 * std::pow (16.0, decay) * (1 + std::pow (decay, 4.0))); }
// Wie schnell CHOKE (0) oder der naechste offene Schlag (1) ausblendet
inline double releaseOf (int i, int id, double decay) { const double q = std::pow (std::max (0.0, decay - .4) / .6, 1.5); return i ? std::max (id == kRide ? .09 : 0.0, .04 * std::pow (12.0, q)) : .04 * std::pow (22.0, q); }

class Engine
{
    static constexpr double tau = 6.28318;
    struct Kit { double sq, ring, noise, f1, q1, g1, f2, q2, g2, fa, ga, top, hp, tune, drive; };
    static const Kit& kit (int i)
    {
        static const Kit k[kTypes] = {
            { 1, .22, .10, 3440, 2.4, .95, 7100, 1.7, 1, 9200, .45, 14500, 4300, 1, .25 }, { .30, .55, .85, 5200, 1.1, .5, 8300, 1.1, 1, 10500, .55, 17000, 5600, 1.12, .08 }, { .25, 1.1, .05, 2750, 3.6, .8, 6200, 3.2, 1, 9000, .40, 15000, 2900, 1.47, .1 },
            { .6, .35, .55, 2500, 1.3, .9, 5200, 1.2, 1, 8000, .12, 8200, 2300, .86, .4 }, { .2, 0, .8, 5200, 1, 1, 8000, 1, 1, 9500, .3, 17500, 3800, 1, .03 }, { .42, .5, .8, 3900, 1.5, .85, 7000, 1.2, 1, 9000, .22, 11500, 2500, .92, .5 },
            { 1, .1, .08, 4200, 1.4, .3, 8600, 1.3, 1, 10500, .6, 17500, 6600, 1.22, .05 }, { .7, .8, .1, 3100, 2.5, .9, 6400, 2, 1, 9000, .3, 13000, 2600, 1.9, .3 }, { .25, .9, .07, 3300, 4, .55, 5600, 2.2, .75, 9000, .45, 16000, 1500, 1.33, .03 } };
        return k[i];
    }
    static double gainOf (int M, int h) { static const double g[kTypes][2] = { { .95, .8 }, { .66, .66 }, { .74, .68 }, { .8, .74 }, { .4, .62 }, { .64, .66 }, { 1, .8 }, { .8, .7 }, { .72, .7 } }; return g[M][h]; }
    static double timeOf (int M) { return M == 6 ? .8 : M == kRide ? 3 : 1; }

    struct Voice
    {
        int M = 0, id = 0, l = -1; bool h = false, echo = false, dead = true, cut = false; const Kit* K = nullptr;
        double bp[3], bf[3], ba[3], bk[3], sc = 1, sv = 0, sr = 0, wait = 0, dm = 1, et = 1, kt = 0, t = 0, at = 0, f[6], ph[6], s[14], c = 0, x = 0, e1 = 1, e2 = 1, e3 = 1, k1 = 0, k2 = 0, k3 = 0, ch = 0, kc = 0, wd = 0;
        double kw = -1, kq = -1, r1 = 1, r2 = 1, G1 = 0, G2 = 0, G3 = 0, GH = 0, GL = 0, h1 = 0, h2 = 0, h3 = 0, hh = 0, hl = 0, hq = 0, g1 = 0, g2 = 0, g3 = 0, g4 = 0, gh = 0, gl = 0, tf = 0, tp = 0, dg = 1, bi = 0, b0 = 0, dn = 1, v = 0, k = 1, fade = 0, pan = 0, end = 0;
    };
public:
    static constexpr int kVoices = 48;
    Settings p;
    void prepare (double rate)
    {
        sr = rate; fs = sr * 2; step = 1 / fs; hiss = std::sqrt (fs / 96000); const double k = 48000 / sr; auto same = [k] (double a) { return 1 - std::pow (1 - a, k); }; aWb = same (.01); aGlue = same (.02); aSlow = same (.01); aRoom = same (.45); aOut = same (.002); aLay = same (.004);
        auto bes = [] (double x) { double s = 1, t = 1; for (int i = 1; i < 30; ++i) { t *= x * x / (4.0 * i * i); s += t; } return s; }; double sum = 0;
        for (int i = 0; i < T; ++i) { const double n = 2 * i + 1, x = n / (2 * T); hb[i] = std::sin (1.5707963267948966 * n) / (3.141592653589793 * n) * bes (6.8 * std::sqrt (1 - x * x)) / bes (6.8); sum += hb[i]; } for (int i = 0; i < T; ++i) hf[T + i] = hf[T - 1 - i] = hb[i] * .25 / sum;
        gc = std::tan (3.141592653589793 * 1000 / sr); const double ms[] = { 6.7, 13.1, 23.9, 8.3, 15.7, 28.1 }; for (int i = 0; i < 6; ++i) tap[i] = (int) (ms[i] * sr / 1000);
        for (int i = 0; i < 4; ++i) cutSet (i, cutTo (i));
        for (auto& v : V) v.dead = true; count = 0; w = 0; dp = 0; seed = 420; lc = 0; lp = ls = wt = da = sa = 0; wz = wb = 1; og = level (p.out); B = LP = 0; SD[0] = SD[1] = 0; quiet = 1 << 30;
        for (auto& x : rM) x = 0; for (auto& x : rS) x = 0; for (auto& x : cM) x = 0; for (auto& x : cS) x = 0; for (auto& x : DL) x = 0; for (auto& x : DW) x = 0; for (auto& x : Z) x = 0; for (auto& x : hc) x = 0; for (auto& x : PZ) x = 0; for (auto& x : PC) x = 0; lod = p.od; lcd = p.cd; for (int i = 0; i < 2; ++i) { const auto& y = p.ly[(size_t) i]; layD[i] = y.d; LL[i] = level (y.l); place (y.pan, LM[i], LS[i]); } for (int i = 0; i < 2; ++i) spot (i ? p.cp : p.op, HM[i], HS[i], HW[i]);
    }
    int voices() const { return count; }
    void stopAll() { for (int i = 0; i < count; ++i) V[(size_t) order[i]].fade = std::exp (-1 / (.004 * fs)); }

    void trigger (const Hit& m)
    {
        if (m.sync) lp = m.lf; if (count == 0) for (int i = 0; i < 4; ++i) cutSet (i, cutTo (i)); const double mv = m.mv; const int h = m.h == Closed ? 1 : 0; quiet = 0;
        if (! m.echo) for (int i = 0; i < count; ++i) { auto& o = V[(size_t) order[i]]; if (o.echo || ! (o.id == h || (p.choke && h && m.vel > .5f && ! o.h && o.M < kRide && o.t > .02))) continue;
            const double lo = std::pow (std::max (0.0, p.od - .4) / .6, 1.5), T0 = o.id != h ? .04 * std::pow (22.0, lo) : o.h ? (o.M == kRide ? .09 : .0015) : std::max (o.M == kRide ? .09 : 0.0, .04 * std::pow (12.0, lo)), f = std::exp (-1 / (T0 * fs)); o.fade = o.fade > 0 && o.fade < f ? o.fade : f; }
        // WIDE: zweite, eigene Hat statt einer Kopie: andere Tonhoehe, anderer Zeitpunkt, anderer Ausklang, eigene Schwingung.
        // Eine links, eine rechts, mal ist die eine zuerst da, mal die andere. Nichts laeuft phasengleich, darum loescht sich nichts aus
        struct Set { int id; double t, d, c, w; int l; }; std::array<Set, 3> sets { Set { h ? p.cm : p.om, h ? p.ct : p.ot, h ? p.cd : p.od, h ? p.cc : p.oc, h ? p.cw : p.ow, -1 } }; int many = 1; if (! h) for (int i = 0; i < 2; ++i) { const auto& y = p.ly[(size_t) i]; if (y.l > .01) sets[(size_t) many++] = { y.id, y.t, y.d, y.c, 0, i }; }
        for (int q = 0; q < many; ++q)
        {
        const auto& Q0 = sets[(size_t) q]; const int M = Q0.id; const Kit& K = kit (M); const double wi = m.echo ? 0 : Q0.w; const int tw = wi > .01 ? 2 : 1, late = rnd() > 0 ? 1 : 0; const double two = std::min (1.0, wi * 4), lev = tw > 1 ? 1 / std::sqrt (1 + two * two) : 1;
        for (int k = 0; k < tw; ++k)
        {
            const double off = tw > 1 ? (k ? wi : -wi) : 0; const bool lag = tw > 1 && k == late;
            const double r = std::pow (2.0, ((Q0.t - .5) * 24 + m.tune + rnd() * .22 + off * .3) / 12), Q = std::pow (r, .6), D = h ? .12 + K.drive * .5 - (M == 4 ? .1 : 0) : std::min (1.0, p.ox + K.drive * p.ox * .4);
            const double d = curve (h, Q0.d) * timeOf (M) * m.dec * (1 + rnd() * .04 + off * .1), g = 1 + D * D * 13 + D * 1.5, bi = .28 * D, b0 = std::tanh (bi), vel = m.vel;
            auto* fresh = take(); if (fresh == nullptr) return; Voice& v = *fresh; v = Voice(); v.dead = false; v.M = M; v.id = h; v.l = Q0.l; v.h = h == 1; v.echo = m.echo; v.K = &K;
            const double bh[3] = { 1187, 1934, 3371 }, bl[3] = { .16, .15, .11 }, bd[3] = { .8, .55, .3 }; for (int i = 0; i < 3; ++i) { v.bp[i] = .3 * i; v.bf[i] = bh[i] * std::pow (r, .8) / fs; v.ba[i] = bl[i]; v.bk[i] = dk (d * bd[i]); }
            v.sr = 27500 * std::sqrt (r) / fs; v.wait = lag ? (.003 + .012 * wi) * (h ? .6 : 1) * (.85 + .15 * rnd()) * fs : 0; v.dm = timeOf (M) * m.dec * (1 + off * .1); v.kt = dk (d * 2); v.at = h ? .00008 : .0004;
            static const double F[6] = { 205.3, 304.4, 369.6, 522.7, 540, 800 }; for (int i = 0; i < 6; ++i) v.f[i] = F[i] * r * K.tune * (M == 4 ? 9 : 1) * (1 + rnd() * .003) / fs; for (auto& x : v.ph) x = (rnd() + 1) / 2; for (auto& x : v.s) x = 0; v.kw = -1;
            v.c = std::max (0.0, std::min (1.0, Q0.c + mv * .3)); v.x = h ? p.cx * (lag ? .4 : 1) : 0; decays (v, d); v.ch = h ? .5 : .55; v.kc = std::exp (-1 / ((h ? .0025 : .007) * fs)); v.wd = wi;
            v.g1 = G (K.f1 * Q); v.g2 = G (K.f2 * Q); v.g3 = G (K.fa * Q); v.g4 = G (4600 * Q); v.gh = G ((h ? std::max (3200.0, K.hp * 1.1) * (1 - .35 * p.cx) : K.hp * (1.15 - .5 * D)) * Q); v.gl = G (std::pow (2.0, mv * .8) * K.top * (.72 + .28 * vel) * (1 + off * .07));
            v.tf = 1750 * Q; v.dg = g; v.bi = bi; v.b0 = b0; v.dn = 1.15 / std::pow (g, .62); v.v = std::pow (vel, 1.5) * gainOf (M, h) * lev * (k ? two : 1); v.pan = m.pan + (off < 0 ? -1 : off > 0 ? 1 : 0) * std::pow (std::abs (off), .6); v.end = d * (h ? 1.35 : 2.4) + .03;
        }
        }
    }
    // Schreibt L und R, liefert false, wenn alles still ist
    bool process (float* L, float* R, int n)
    {
        // DECAY wirkt sofort, auch auf eine Hat, die gerade ausklingt
        if (p.od != lod || p.cd != lcd || p.ly[0].d != layD[0] || p.ly[1].d != layD[1]) { lod = p.od; lcd = p.cd; layD[0] = p.ly[0].d; layD[1] = p.ly[1].d; for (int i = 0; i < count; ++i) { auto& v = V[(size_t) order[i]]; const double d = curve (v.h ? 1 : 0, v.l < 0 ? (v.h ? p.cd : p.od) : p.ly[(size_t) v.l].d) * v.dm; decays (v, d); v.kt = dk (d * 2); const double bd[3] = { .8, .55, .3 }; for (int j = 0; j < 3; ++j) v.bk[j] = dk (d * bd[j]); v.end = std::max (v.end, v.t + d * (v.h ? 1.35 : 2.4) + .03); } }
        double lt[2][3]; for (int i = 0; i < 2; ++i) { lt[i][0] = level (p.ly[(size_t) i].l); place (p.ly[(size_t) i].pan, lt[i][1], lt[i][2]); }
        double ht[2][3]; for (int i = 0; i < 2; ++i) spot (i ? p.cp : p.op, ht[i][0], ht[i][1], ht[i][2]);
        const double oL = level (p.ol), cL = level (p.cl), o = level (p.out);
        if (count == 0 && quiet > (int) sr) { for (int i = 0; i < n; ++i) L[i] = R[i] = 0; lp += p.li * n / sr; wt += n / sr; og = o; return false; }   // zwischen den Noten kostet es nichts
        for (int i = 0; i < n; ++i)
        {
            double W = 0; for (int j = 0; j < 2; ++j) { LL[j] += (lt[j][0] - LL[j]) * aLay; LM[j] += (lt[j][1] - LM[j]) * aLay; LS[j] += (lt[j][2] - LS[j]) * aLay; HM[j] += (ht[j][0] - HM[j]) * aLay; HS[j] += (ht[j][1] - HS[j]) * aLay; HW[j] += (ht[j][2] - HW[j]) * aLay; } lp += p.li / sr; wb += (wz - wb) * aWb; if ((lc++ & 7) == 0) control();
            for (int z = 0; z < 2; ++z)
            {
                double m = 0, s = 0, m1 = 0, s1 = 0; for (int j = 0; j < count; ++j) { auto& v = V[(size_t) order[j]]; if (v.dead) continue; double y = voice (v) * (v.h ? cL : oL), pn = y * v.pan * .8 * std::min (1.0, v.t * 200); if (v.l >= 0) { y *= LL[v.l]; pn = y * v.pan * .8 * std::min (1.0, v.t * 200) + y * LS[v.l]; y *= LM[v.l]; } else { const int h = v.id; pn = pn * HW[h] + y * HS[h]; y *= HM[h]; } W += y * v.wd * .5 * HW[v.id]; if (v.h) { m1 += y; s1 += pn; } else { m += y; s += pn; } }
                const double l = phase (0, 0, m + s) + phase (1, 0, m1 + s1), r = phase (0, 1, m - s) + phase (1, 1, m1 - s1); if (z) { w = (w + 1) & 63; rM[w] = rM[w + 64] = (l + r) * .5; rS[w] = rS[w + 64] = (l - r) * .5; } else { cM[(w + 1) & 63] = (l + r) * .5; cS[(w + 1) & 63] = (l - r) * .5; }
            }
            for (int j = count; j--;) if (V[(size_t) order[j]].dead) { for (int q = j; q < count - 1; ++q) order[q] = order[q + 1]; --count; }
            double x = .5 * cM[(w - T + 1) & 63], s = .5 * cS[(w - T + 1) & 63]; { const double *a = rM + ((w + 1 - 2 * T) & 63), *b = rS + ((w + 1 - 2 * T) & 63); double x4[4] = {}, s4[4] = {}; for (int j = 0; j < 2 * T; j += 4) for (int q = 0; q < 4; ++q) { x4[q] += hf[j + q] * a[j + q]; s4[q] += hf[j + q] * b[j + q]; } x += x4[0] + x4[1] + x4[2] + x4[3]; s += s4[0] + s4[1] + s4[2] + s4[3]; }
            // Kleber, nur ganz leicht, damit die eine Hat die andere nicht wegdrueckt
            const double e = std::abs (x); Z[0] = e > Z[0] ? Z[0] + (e - Z[0]) * aGlue : Z[0] * (1 - 1 / (.06 * sr)); { const double k = .96 + .2 / (1 + 4 * Z[0]); x *= k; s *= k; }
            // kleiner Raum, nur ein paar fruehe Reflexionen. In die Breite geht nur, was WIDE hat
            DL[dp] = x; DW[dp] = W; auto tp = [this] (const std::array<double, kRoom>& D, int k) { return D[(size_t) ((dp - tap[k]) & (kRoom - 1))]; };
            Z[1] += (tp (DL, 0) + tp (DL, 1) * .7 + tp (DL, 2) * .45 - Z[1]) * aRoom; Z[2] += (tp (DW, 3) + tp (DW, 4) * .7 + tp (DW, 5) * .45 - tp (DW, 0) - tp (DW, 1) * .7 - tp (DW, 2) * .45 - Z[2]) * aRoom; s += Z[2] * .07; dp = (dp + 1) & (kRoom - 1);
            const double cl = svf (hc.data(), 0, x + s + Z[1] * .07, gc, 1.414), cr = svf (hc.data(), 2, x - s + Z[1] * .07, gc, 1.414); og += (o - og) * aOut; L[i] = (float) lid (cl * og); R[i] = (float) lid (cr * og);
        }
        quiet = count ? 0 : quiet < (1 << 29) ? quiet + n : quiet; return true;
    }
private:
    static constexpr int T = 24, kRoom = 8192;
    static double lid (double x) { const double a = std::abs (x); return a < .75 ? x : (x < 0 ? -1 : 1) * (.75 + .24 * std::tanh ((a - .75) / .24)); }
    // CUT: Hoehen weg mit 24 dB je Oktave. Der Tiefschnitt der Hat rutscht mit nach unten, sonst bliebe nichts uebrig. 0 offen, 1 zu, 2 und 3 die Layer
    double cutTo (int i) const { return i == 0 ? p.oq : i == 1 ? p.cq : p.ly[(size_t) (i - 2)].q; }
    void cutSet (int i, double x) { QS[i] = x; QG[i] = x > .998 ? 0 : G (cutHz (x)); QX[i] = std::min (3.9999, x * 4); }
    // Ausgleich je Typ, offen und zu, bei CUT 0, 1/4, 1/2, 3/4, 1: dumpf soll nicht leise heissen. Gemessen, nicht geschaetzt
    static double makeup (int M, bool h, double u) { static const double t[kTypes][2][5] = { { { 4.02, 1.49, 1, 1, 1 }, { 5.26, 1.29, 1.06, 1, 1 } }, { { 8, 4.14, 2.09, 1.18, 1 }, { 8, 3.26, 1.97, 1.2, 1 } }, { { 4.42, 1.46, 1.19, .96, 1 }, { 5.94, 1.71, 1.25, .96, 1 } }, { { 4.76, 1.61, 1.14, .97, 1 }, { 4.7, 1.48, 1.23, .96, 1 } }, { { 8, 1.51, 1.09, .96, 1 }, { 8, 1.41, 1.1, .95, 1 } }, { { 4.56, 2.24, 1.38, 1, 1 }, { 3.78, 2.03, 1.51, 1.01, 1 } }, { { 4.3, 2.56, 1.33, 1.11, 1 }, { 5.72, 1.7, .95, 1.09, 1 } }, { { 4.19, 1.63, 1.1, .96, 1 }, { 4.35, 1.72, 1.15, .96, 1 } }, { { 2.72, 1.41, 1.06, .97, 1 }, { 3.85, 1.82, 1.17, .96, 1 } } }; const auto& a = t[M][h ? 1 : 0]; const int j = (int) u; return a[j] + (a[j + 1] - a[j]) * (u - j); }
    // Die Nenner der Filter je Stimme. Sie aendern sich nur, wenn DRUNK, STONED oder CUT sich bewegt
    void tune (Voice& v, double qg)
    {
        const Kit& K = *v.K; v.kw = wb; v.kq = qg; auto h = [] (double g, double r) { return 1 / (1 + r * g + g * g); }; const bool on = qg > 0; v.r1 = 1 / K.q1; v.r2 = 1 / K.q2;
        if (v.M == 4) { v.G1 = on ? std::min (v.g1 * wb, qg * .6) : v.g1 * wb; v.h1 = h (v.G1, .5); v.h2 = h (v.G1, .9); } else { v.G1 = v.g1 * wb; v.G2 = v.g2 * wb; v.G3 = v.g3 * std::min (1.1, wb); v.h1 = h (v.G1, v.r1); v.h2 = h (v.G2, v.r2); v.h3 = h (v.G3, 1.2); }
        v.GH = on ? std::min (v.gh, qg * .6) : v.gh; v.GL = on ? std::min (v.gl, qg) : v.gl; v.hh = h (v.GH, v.h ? 1 : .85); v.hl = h (v.GL, 1.15); v.hq = h (qg, 1.1);
    }
    static double level (double x) { return x < .001 ? 0 : std::pow (x / .75, 2.4); }
    // Sinus einer Phase in Umdrehungen, Fehler unter einem Hunderttausendstel, viel schneller als std::sin
    static double wave (double u) { u -= std::floor (u); double x = u < .25 ? u : u < .75 ? .5 - u : u - 1; x *= 6.283185307179586; const double q = x * x; return x * (1 + q * (-1.0 / 6 + q * (1.0 / 120 + q * (-1.0 / 5040 + q * (1.0 / 362880))))); }
    // tanh als Bruch, ab 4.97 am Anschlag, Fehler unter einem Zehntausendstel
    static double squash (double x) { if (x > 4.97) return 1; if (x < -4.97) return -1; const double q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
    double rnd() { seed = (int32_t) ((uint32_t) seed * 1664525u + 1013904223u); return seed / 2147483648.0; }
    double G (double f) const { return std::tan (3.141592653589793 * std::min (f, fs * .42) / fs); }
    double dk (double t) const { return std::exp (-6.9 / (std::max (.002, t) * fs)); }
    static double curve (int h, double x) { return h ? .02 * std::pow (12.0, x) : .12 * std::pow (16.0, x) * (1 + std::pow (x, 4.0)); }
    // Panorama mit gleicher Leistung, als Mitte und Seite
    static void place (double pan, double& mid, double& side) { const double a = pan * 1.5707963, x = std::cos (a) * 1.4142136, y = std::sin (a) * 1.4142136; mid = (x + y) / 2; side = (x - y) / 2; }
    // PAN der offenen und der geschlossenen. Je weiter aussen, desto mehr rueckt die Breite aus WIDE zusammen, sonst fehlte ganz aussen die zweite Hat. Mitte ist genau 1
    static void spot (double pan, double& mid, double& side, double& wide) { mid = 1; side = 0; wide = 1; if (std::abs (pan - .5) < 1e-6) return; place (pan, mid, side); wide = 1 - std::abs (2 * pan - 1); }
    void decays (Voice& v, double d) const { v.k1 = dk (d * (v.h ? .7 : .75) * (v.M == 5 ? .85 : 1)); v.k2 = dk (d * (v.M == 5 ? .95 : 1.1)); v.k3 = dk (d * .6); }
    Voice* take()
    {
        if (count == kVoices) { for (int i = 0; i < kVoices - 1; ++i) order[(size_t) i] = order[(size_t) i + 1]; --count; }   // die aelteste weicht
        bool used[kVoices] = {}; for (int i = 0; i < count; ++i) used[order[(size_t) i]] = true;
        for (int i = 0; i < kVoices; ++i) if (! used[i]) { order[(size_t) count++] = i; return &V[(size_t) i]; }
        return nullptr;
    }
    double svf (double* s, int i, double x, double g, double r) { return svf (s, i, x, g, r, 1 / (1 + r * g + g * g)); }
    double svf (double* s, int i, double x, double g, double r, double h) { const double hp = (x - (r + g) * s[i] - s[i + 1]) * h, b = g * hp + s[i]; s[i] = g * hp + b; const double l = g * b + s[i + 1]; s[i + 1] = g * b + l; B = b; LP = l; return hp; }
    // SWIRL: Phaser mit sechs Stufen je Hat, die offene bekommt viel, die geschlossene wenig
    double phase (int h, int o, double x) { const double d = SD[h]; if (d < .001) return x; const int b = h * 14 + o * 7; const double a = PC[h * 2 + o]; double y = x + PZ[b + 6] * d * .74; for (int i = b; i < b + 6; ++i) { const double u = a * y + PZ[i]; PZ[i] = y - a * u; y = u; } PZ[b + 6] = y; const double m = std::min (1.0, d * 2) * .5; return (x * (1 - m) + y * m) * (1 + m * 1.25 - d * d * .36); }
    // DRUNK und STONED leiern an allem, was gerade klingt, stufenlos
    void control()
    {
        wt += 8 / sr; da += (p.drunk - da) * aSlow; sa += (p.stoned - sa) * aSlow; wz = da + sa < 1e-9 ? 1 : std::pow (2.0, (da * (1.3 * std::sin (wt * 7.3) + 1.1 * std::sin (wt * 4.1 + 1) + .7 * std::sin (wt * 11.9)) + sa * 1.1 * std::sin (wt * 2.3)) / 12);
        for (int i = 0; i < 4; ++i) { const double a = cutTo (i), d = a - QS[i]; if (d != 0) cutSet (i, std::abs (d) < .0005 ? a : QS[i] + d * aGlue); }
        ls += (lfo (p.shape, lp) - ls) * std::min (1.0, 8 / (.004 * sr));
        for (int h = 0; h < 2; ++h) { SD[h] += (p.swirl * swirlOf (p.swirlOn, h) - SD[h]) * aSlow; if (SD[h] > .0005) for (int o = 0; o < 2; ++o) { const double t = std::tan (3.141592653589793 * std::min (fs * .45, (h ? 4600 : 3300) * std::pow (2.0, ls * 1.5 + (o ? .55 : -.55) * (h ? p.cw : p.ow))) / fs); PC[h * 2 + o] = (t - 1) / (t + 1); } }
    }
    double voice (Voice& v)
    {
        if (v.wait > 0) { v.wait -= 1; return 0; } const double t = v.t; v.t += step; const int M = v.M; double S = 0, q[6]; const Kit& K = *v.K; double* s = v.s; const int qi = v.l < 0 ? v.id : 2 + v.l; const double qg = QG[qi]; if (wb != v.kw || qg != v.kq) tune (v, qg);
        for (int i = 0; i < 6; ++i)
        {
            const double d = v.f[i] * wb; double u = v.ph[i] + d; if (u >= 1) u -= 1; v.ph[i] = u; if (M == 4) { S += q[i] = wave (u); continue; }
            double y = u < .5 ? 1 : -1, a = u; if (a < d) { a /= d; y += a + a - a * a - 1; } else if (a > 1 - d) { a = (a - 1) / d; y += a * a + a + a + 1; } a = u + .5; if (a >= 1) a -= 1; if (a < d) { a /= d; y -= a + a - a * a - 1; } else if (a > 1 - d) { a = (a - 1) / d; y -= a * a + a + a + 1; } q[i] = y; S += y;
        }
        const double n = rnd() * hiss, c = v.c, X = q[0] * q[3] + q[1] * q[4] + q[2] * q[5], on = std::min (1.0, t / v.at); double x = (S * .34 * K.sq + X * .5 * K.ring) * (1 - c) + n * (K.noise + c * 1.1);
        // drei Baender, jedes klingt anders aus: oben schnell, Mitte lang. Offen haengt dahinter ein langer, leiser Schweif
        if (t > 0) { v.e1 *= v.k1; v.e2 *= v.k2; v.e3 *= v.k3; v.et *= v.kt; } v.ch *= v.kc; const double boost = 1 + v.ch, E2 = v.h ? v.e2 : v.e2 * .8 + v.et * .2, ee = E2 + 1e-6; double y;
        if (M == 4) { x = S * .3 * (1 - c) + n * (.42 + .4 * c); y = svf (s, 0, x, v.G1, .5, v.h1); y = svf (s, 2, y, v.G1, .9, v.h2) * E2 * 1.1 * boost * on; }
        else { svf (s, 0, x, v.G1, v.r1, v.h1); y = B * v.r1 * K.g1 * v.e1; svf (s, 2, x, v.G2, v.r2, v.h2); y += B * v.r2 * K.g2 * E2 * 1.15; const double air = svf (s, 4, x, v.G3, 1.2, v.h3) * K.ga * v.e3; y = (y + air) * boost * on * (v.h ? 1.7 : 1); }
        if (M == kRide) for (int i = 0; i < 3; ++i) { v.bp[i] += v.bf[i]; y += wave (v.bp[i]) * v.ba[i]; v.ba[i] *= v.bk[i]; }
        if (M == 7) { v.sc += v.sr * .42; if (v.sc >= 1) { v.sc -= 1; v.sv = std::floor (y / ee * 11 + .5) / 11 * ee; } y = v.sv; }
        if (M == 5) { y *= v.h ? 1 : .5 + .5 * std::min (1.0, t / .024); v.sc += v.sr; if (v.sc >= 1) { v.sc -= 1; v.sv = std::floor (y / ee * 420 + .5) / 420 * ee; } y = v.sv * .8 + y * .2; }
        if (v.h && t < .03 && v.x > .01)
        {
            // TAK: Tick, kurzer Holzton, der nach unten schnappt, und ein Luftstoss
            const double f = v.tf * (1 + 1.5 * std::exp (-t / .0007)); v.tp += f / fs; const double wood = std::sin (tau * v.tp) * std::exp (-t / .0026), tick = t < .00012 ? 1 : 0; svf (s, 10, n * std::exp (-t / .0016) * 1.6 + tick * 2, v.g4, .7); y += v.x * (wood * .5 + B * .62) * std::min (1.0, t / .00006);
        }
        // Verzerrer hinter der Huellkurve, leicht schief wie ein Transistor
        y = (squash (v.dg * y + v.bi) - v.b0) * v.dn; if (M == 1) y = y * .7 + std::floor (y / ee * 48 + .5) / 48 * ee * .3; y = svf (s, 6, y, v.GH, v.h ? 1 : .85, v.hh); svf (s, 8, y, v.GL, 1.15, v.hl); y = LP;
        if (qg > 0) { if (! v.cut) { v.cut = true; s[12] = 0; s[13] = y; } svf (s, 12, y, qg, 1.1, v.hq); y = LP * makeup (M, v.h, QX[qi]); } else v.cut = false;
        if (v.fade > 0) { v.k *= v.fade; if (v.k < .0005) v.dead = true; } if (t > v.end) v.dead = true; return y * v.k * v.v;
    }
    double sr = 48000, fs = 96000, step = 1.0 / 96000, hiss = 1, aWb = .01, aGlue = .02, aSlow = .01, aRoom = .45, aOut = .002, aLay = .004, gc = 0, B = 0, LP = 0, og = 1, lod = 0, lcd = 0, lp = 0, ls = 0, wt = 0, wz = 1, wb = 1, da = 0, sa = 0; int32_t seed = 420; uint32_t lc = 0; int w = 0, dp = 0, count = 0, quiet = 1 << 30, tap[6] = {};
    double QS[4] = { 1, 1, 1, 1 }, QG[4] = {}, QX[4] = { 3.9999, 3.9999, 3.9999, 3.9999 }, layD[2] = {}, LL[2] = {}, LM[2] = { 1, 1 }, LS[2] = {}, HM[2] = { 1, 1 }, HS[2] = {}, HW[2] = { 1, 1 }, hb[T] = {}, hf[2 * T] = {}, rM[128] = {}, rS[128] = {}, cM[64] = {}, cS[64] = {}, SD[2] = {}; std::array<double, kRoom> DL {}, DW {}; std::array<double, 4> hc {}, PC {}; std::array<double, 28> PZ {}; std::array<double, 4> Z {}; std::array<Voice, kVoices> V {}; std::array<int, kVoices> order {};
};
} // namespace hay
