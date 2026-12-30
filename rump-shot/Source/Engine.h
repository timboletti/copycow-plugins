// RUMP-SHOT, der Klang: Clap, Snare und Rim parallel, eine Note loest alle aus. Ohne JUCE. Doppelte Abtastrate, mit HQ vierfache.
// CLAP: 1 bis 8 Haende (CROWD bis 32), jede mit eigenem Rauschen, Filter und Zeitpunkt. SNARE: Fellmoden mit Tonhoehenknick plus Teppich. RIM: Holz- und Metallmoden plus Stock-Klick.
// Danach gemeinsam DRIVE, SNAP, COMP und ein kleiner Raum mit GATE. Bei 48 kHz ohne HQ dieselben Zahlen wie das Mockup (design/rs6.js), Tests/vergleich.js prueft das.
// Alle Stimmen teilen sich einen Zufall: Die Reihenfolge der rnd()-Aufrufe gehoert zum Klang.
#pragma once
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <vector>
#include "Tables.h"

namespace rump
{
enum { Clap, Rim, Snare };          // Reihen im Klangteil. Am Geraet von links: CLAP, SNARE, RIM
constexpr double kPi = 3.14159265358979323846, kLate = .06;
constexpr int kLatency = 35;        // Samples, mit und ohne HQ gleich

struct Settings
{
    int type[3] { 0, 0, 0 };        // Clap 0 bis 17, Rim und Snare 0 bis 8
    double tune[3] { .5, .5, .5 }, decay[3] { .4, .5, .5 }, body[3] { .4, .5, .5 }, edge[3] { .5, .5, .5 }, level[3] { .75, .75, .75 }, late[3] {}, vary[3] { .2, .1, .1 };   // body: HANDS, BODY, WIRES. edge: Haende auseinander (1 - SYNC), CLICK, CRACK
    double spread = 0, hicut = 1, snap = 0, drive = 0, comp = 0, room = 0, size = .4, wide = .3, trim = 1, out = .75; bool gate = false, hq = false; bool on[3] { true, true, true };
};

inline double clamp01 (double x) { return std::max (0.0, std::min (1.0, x)); }
inline double levelGain (double x) { return x < .001 ? 0 : std::pow (x / .75, 2.4); }
inline int handsAt (double c, int t) { return CK[t][19] > 0 ? (int) std::floor (std::pow (32.0, c) + .5) : 1 + (int) std::floor (c * 7 + .5); }
inline double gapAt (int t, double e) { return CK[t][19] > 0 ? CK[t][10] * std::pow (e, 1.5) : CK[t][10] * (e < .02 ? 0 : std::pow (e * 2, 1.5)); }   // Sekunden zwischen zwei Haenden, bei der Menge die ganze Spanne
inline double tailAt (int t, double d) { return .022 * std::pow (27.0, d) * CK[t][13]; }
inline double ringAt (double d) { return .3 * std::pow (11.0, d); }
inline const Body& drum (int h, int t) { return h == Rim ? RK[t] : SK[t]; }
inline double hiCutHz (double x) { return 900 * std::pow (20.0, x); }
inline double roomSeconds (double s) { return .16 * std::pow (16.0, s); }
// Laenge in Sekunden, auch fuers Display
inline double lengthOf (int h, const Settings& s)
{
    const int t = s.type[h]; if (h == Clap) return tailAt (t, s.decay[0]) + (CK[t][19] > 0 ? 1 : handsAt (s.body[0], t) - 1) * gapAt (t, s.edge[0]);
    const auto& b = drum (h, t); double m = b.k[6] > 0 ? b.k[7] * .8 : 0; for (int i = 0; i < b.n; ++i) m = std::max (m, b.m[i][2]); return m * ringAt (s.decay[h]) * 3;
}

class Engine
{
public:
    float peaks[6] {};              // je Sound links und rechts, hinter LEVEL gemessen. Leert, wer liest

    void prepare (double sampleRate, int seedValue = 420)
    {
        sr = sampleRate; seed = (uint32_t) seedValue; size_t need = 1; while ((double) need < sr * .075) need <<= 1; for (auto& d : lines) d.assign (need, 0.0f); mask = (int64_t) need - 1;
        auto bes = [] (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0 * k * k); s += t; } return s; };
        double sum = 0; for (int i = 0; i < T; ++i) { const int k = 2 * i + 1; const double x = (double) k / (2 * T); hb[i] = std::sin (kPi / 2 * k) / (kPi * k) * bes (6.8 * std::sqrt (1 - x * x)) / bes (6.8); sum += hb[i]; } for (auto& x : hb) x *= .25 / sum;
        gc = std::tan (kPi * 110 / sr); gx = std::tan (kPi * 260 / sr); setFactor (p.hq ? 4 : 2); reset();
    }
    void reset()
    {
        count = 0; for (int i = 0; i < kVoices; ++i) { voices[i].dead = true; order[i] = i; } for (auto& x : ring) x = {}; for (auto& x : fine) x = {}; for (auto& x : pad) x = 0; w = f = pw = 0; clearRoom(); settle(); for (auto& x : hc) x = 0; quiet = 0; lc = 0; pm = cg = fl = sl2 = 0; cq = cs = 1;
    }
    void set (const Settings& n) { p = n; if ((n.hq ? 4 : 2) != os && count == 0) setFactor (n.hq ? 4 : 2); }
    bool asleep() const { return count == 0 && quiet > (int) (sr * .1); }   // Stille kostet nichts
    int factor() const { return os; }
    void bendTo (int h, float cents) { wob[h] = cents == 0 ? 1 : std::exp2 (cents / 1200.0); }   // Platine: verstimmt einen Sound. Der Schlag bleibt puenktlich

    // only: -1 alles, was ON ist, sonst nur dieser Sound, auch wenn er schlaeft
    void trigger (double vel, int only = -1)
    {
        if (asleep()) wake(); quiet = 0; gt = 0; while (count > 26) drop (0);
        for (int h = 0; h < 3; ++h)
        {
            if (only < 0 ? ! p.on[h] : only != h) continue; const int M = p.type[h]; const double vy = p.vary[h]; const Body* B = h ? &drum (h, M) : nullptr; const double* K = h ? B->k : CK[M];
            for (int i = 0; i < count; ++i) { auto& o = voices[order[i]]; if (o.h == h) o.fade = std::exp (-1 / ((h ? .002 : .006) * fs)); }
            // WIDE: ein zweiter, eigener Schlag statt einer Kopie, einer links, einer rechts. Nichts laeuft phasengleich, darum loescht sich in Mono nichts aus
            static constexpr double WG[3] = { 1, .3, .6 }; const double wi = p.wide * WG[h]; const int tw = p.wide > .01 ? 2 : 1; const int late = rnd() > 0 ? 1 : 0; const double two = std::min (1.0, p.wide * 4), lev = tw > 1 ? 1 / std::sqrt (1 + two * two) : 1;
            const double vt = rnd() * vy * 1.6, vl = 1 - std::abs (rnd()) * vy * .35, dec = 1 + rnd() * vy * .35;
            for (int k = 0; k < tw; ++k)
            {
                const double off = tw > 1 ? (k ? 1 : -1) * wi : 0, r = std::pow (2.0, ((p.tune[h] - .5) * 24 + vt + off * (h ? .22 : .5)) / 12), rb = r * wob[h], D = (h ? K[8] : K[14]) * .5, g = 1 + D * D * 15 + D * 1.5;
                if (count >= kVoices) drop (0);
                Voice& v = voices[order[count++]]; v.h = h; v.K = K; v.B = B; v.dead = false; v.t = 0; for (auto& x : v.s) x = 0; v.hc = h == Snare && p.hicut < .985 ? G (hiCutHz (p.hicut)) : 0; v.sc = 1; v.sv = v.s2 = 0; v.dg = g; v.bi = .22 * D; v.b0 = std::tanh (v.bi); v.dn = 1.1 / std::pow (g, .58); v.bits = 0; v.nh = 0;
                v.wait = (p.late[h] * kLate + (tw > 1 && k == late ? .0015 + (h ? .004 : .012) * wi : 0)) * fs; v.v = std::pow (vel, 1.4) * vl * LG[h][M] * lev * (k ? two : 1); v.k0 = 1; v.fade = 0; v.pan = off == 0 ? 0 : (off > 0 ? 1 : -1) * std::pow (std::abs (off), .6);
                v.gh = G ((h ? K[9] : K[7]) * std::pow (rb, .8)); v.gl = G ((h ? K[10] : K[8]) * (.6 + .4 * vel) * std::pow (rb, .4));
                if (h == Clap) clap (v, M, k, rb, vy, dec); else drumStart (v, h, r, dec);
            }
        }
    }

    void run (float* L, float* R, int n)
    {
        const double sT = std::pow (p.room, 1.4) * 1.5, goal = levelGain (p.out) * p.trim; const double GN[3] { levelGain (p.level[0]), levelGain (p.level[1]), levelGain (p.level[2]) };
        if (asleep()) { for (int i = 0; i < n; ++i) L[i] = R[i] = 0; return; }
        for (int i = 0; i < n; ++i)
        {
            ++lc; dvs += (p.drive - dvs) * c002; if (dvs != dvOf) { dvOf = dvs; dg = 1 + dvs * dvs * 13 + dvs * 1.6; dn = 1 / std::pow (dg, .62); db = .2 * dvs; d0 = std::tanh (db); } for (int h = 0; h < 3; ++h) gn[h] += (GN[h] - gn[h]) * c01;
            for (int z = 0; z < os; ++z)
            {
                double l = 0, r = 0; for (int j = 0; j < count; ++j) { auto& v = voices[order[j]]; if (v.dead) continue; double yr = 0; const double g = gn[v.h], a = vox (v, yr) * g, b = yr * g, q = v.pan * .85, al = a * (1 - q), br = b * (1 + q); l += al; r += br; float* pk = peaks + v.h * 2; pk[0] = std::max (pk[0], (float) std::abs (al)); pk[1] = std::max (pk[1], (float) std::abs (br)); }
                if (dvs > .002) { const double m = std::min (1.0, dvs * 8); l += (dn * (bend (dg * l + db) - d0) - l) * m; r += (dn * (bend (dg * r + db) - d0) - r) * m; }
                if (os == 4) { f = (f + 1) & 127; fine[f] = { l, r }; if ((z & 1) == 0) continue; const auto q = halve (fine, f); l = q.l; r = q.r; }
                w = (w + 1) & 127; ring[w] = { l, r };
            }
            for (int j = count; --j >= 0;) if (voices[order[j]].dead) drop (j);
            auto q = halve (ring, w); if (os == 2) { pad[pw] = q.l; pad[pw + 16] = q.r; pw = (pw + 1) & 15; const int a = (pw - 1 - 12) & 15; q = { pad[a], pad[a + 16] }; } double l = q.l, r = q.r;   // ohne HQ zwoelf Samples warten, damit die Verzoegerung gleich bleibt
            // SNAP: hebt nur den Anschlag. COMP: drueckt zusammen und holt den Ausklang hoch
            const double pk = std::max (std::abs (l), std::abs (r)); fl += (pk - fl) * (pk > fl ? c2 : 1 / (.012 * sr)); sl2 += (pk - sl2) * (pk > sl2 ? 1 / (.012 * sr) : 1 / (.06 * sr)); sm += (p.snap - sm) * c001; cm += (p.comp - cm) * c001;
            const double tr = std::max (0.0, (fl - sl2) / (fl + sl2 + .002)), sg = 1 + sm * (1.5 * tr - .22 * (1 - tr)); l *= sg; r *= sg;
            if (cm > .002)
            {
                pm = std::max (pm, pk * sg); if ((lc & 7) == 0) { const double k = std::max (0.0, 20 * std::log10 (std::max (pm, 1e-5)) + 26) * .72 * cm; pm = 0; cg += (k - cg) * std::min (1.0, 8 / ((k > cg ? .0035 : .085) * sr)); cq = std::pow (10.0, (cm * 9.5 - cg) / 20); }
                cs += (cq - cs) * c06; l *= cs; r *= cs;
            }
            // Raum: acht Verzoegerungen im Kreis, SIZE streckt sie weich, GATE klappt ihn nach dem Schlag zu
            const double S = p.size; if (sz < 0) sz = S; sz += (S - sz) * c0002; send += (sT - send) * c001; pre[dp & 2047] = (l + r) * .5; double wet = 0;
            if (send > .0005)
            {
                static constexpr double LN[8] = { .0113, .0151, .0187, .0229, .0277, .0331, .0397, .0461 };
                double x = pre[(dp - (int64_t) std::floor (.004 * sr + .5)) & 2047]; { double b, lp; x = svf (hx, x, gx, 1.2, b, lp); } const double st = .45 + sz * 1.1;
                if ((lc & 7) == 0 || xg == 0) { const double rt = roomSeconds (sz); xg = 1 - std::exp (-6.28318 * (8200 - 3800 * sz) / sr); for (int j = 0; j < 8; ++j) rg[j] = std::pow (10.0, -3 * LN[j] * st / rt); }
                double sum = 0; for (int j = 0; j < 8; ++j) { const double dl = LN[j] * st * sr, a = std::floor (dl), fr = dl - a; const auto& D = lines[j]; const double u = D[(size_t) ((dp - (int64_t) a) & mask)], y = u + (D[(size_t) ((dp - (int64_t) a - 1) & mask)] - u) * fr; dm[j] += (y - dm[j]) * xg; sum += dm[j]; } sum *= .25;
                for (int j = 0; j < 8; ++j) lines[j][(size_t) (dp & mask)] = (float) ((dm[j] - sum) * rg[j] + x * (j & 1 ? -1 : 1));
                gt += 1 / sr; const double open = ! p.gate || gt < .07 + .3 * sz ? 1 : 0; ga += (open - ga) * (open > 0 ? c02 : 1 / (.009 * sr)); const double k = send * ga * (p.gate ? 1.25 : 1) * .5; l += (dm[0] + dm[2] - dm[5] - dm[7]) * k; r += (dm[1] + dm[3] - dm[4] - dm[6]) * k; wet = std::abs (dm[0]) + std::abs (dm[3]) + std::abs (dm[6]);
            }
            ++dp; { double b, lp; l = svf (hc, l, gc, 1.414, b, lp); r = svf (hc + 2, r, gc, 1.414, b, lp); } og += (goal - og) * c002; l *= og; r *= og; quiet = count > 0 || std::abs (l) + std::abs (r) > 1e-6 || wet > 1e-6 ? 0 : quiet + 1;
            L[i] = (float) soft (l); R[i] = (float) soft (r);
        }
    }

private:
    static constexpr int kVoices = 40, kHands = 34, T = 24;
    struct Two { double l = 0, r = 0; };
    struct Hand { double pn, at, e, t, kb, mic, me, g, s[4], g1, g2, f, ph; bool last; };
    struct Voice
    {
        int h = 0; const double* K = nullptr; const Body* B = nullptr; bool dead = true; double t = 0, s[12] {}, hc = 0, sc = 1, sv = 0, s2 = 0, dg = 1, bi = 0, b0 = 0, dn = 1, wait = 0, v = 1, k0 = 1, fade = 0, pan = 0, gh = 0, gl = 0, end = 0, bits = 0;
        double kt = 0; int nh = 0; Hand H[kHands]; double ph[5] {}, f[5] {}, a[5] {}, k[5] {}, ce = 0, kc = 0, ca = 0, g1 = 0, se = 0, sg = 1, ks = 0, g2 = 0;
    };

    double rnd() { seed = seed * 1664525u + 1013904223u; return (double) (int32_t) seed / 2147483648.0; }
    double G (double hz) const { return std::tan (kPi * std::min (hz, fs * .42) / fs); }
    double ex (double t) const { return std::exp (-1 / (std::max (.0001, t) * fs)); }
    static double svf (double* s, double x, double g, double r, double& bp, double& lp) { const double hp = (x - (r + g) * s[0] - s[1]) / (1 + r * g + g * g), b = g * hp + s[0]; s[0] = g * hp + b; const double l = g * b + s[1]; s[1] = g * b + l; bp = b; lp = l; return hp; }
    // tanh auf 100 dB genau, viel schneller
    static double bend (double x) { if (std::abs (x) > 3) return std::tanh (x); const double q = x * x; return x * (135135 + q * (17325 + q * (378 + q))) / (135135 + q * (62370 + q * (3150 + q * 28))); }
    static double soft (double x) { const double a = std::abs (x); return a < .75 ? x : (x < 0 ? -1 : 1) * (.75 + .24 * std::tanh ((a - .75) / .24)); }
    // Sinus einer Phase in Umdrehungen, Reihe auf der Viertelwelle
    static double sine (double p) { p -= std::floor (p); double x = p > .75 ? p - 1 : p > .25 ? .5 - p : p; x *= 2 * kPi; const double q = x * x; return x * (1 + q * (-1.0 / 6 + q * (1.0 / 120 + q * (-1.0 / 5040 + q * (1.0 / 362880 + q * (-1.0 / 39916800)))))); }
    Two halve (const std::array<Two, 128>& b, int at) const { const auto& m = b[(size_t) ((at - 2 * T + 1) & 127)]; double l = .5 * m.l, r = .5 * m.r; for (int j = 0; j < T; ++j) { const auto& x = b[(size_t) ((at - 2 * T - 2 * j) & 127)]; const auto& y = b[(size_t) ((at - 2 * T + 2 + 2 * j) & 127)]; l += hb[j] * (x.l + y.l); r += hb[j] * (x.r + y.r); } return { l, r }; }
    void drop (int j) { const int v = order[j]; for (int i = j; i + 1 < count; ++i) order[i] = order[i + 1]; order[--count] = v; voices[v].dead = true; }
    void setFactor (int o) { os = o; fs = sr * os; nz = std::sqrt (fs / 96000); auto c = [this] (double x) { return 1 - std::pow (1 - x, 48000 / sr); }; c002 = c (.002); c01 = c (.01); c2 = c (.2); c001 = c (.001); c06 = c (.06); c0002 = c (.0002); c02 = c (.02); for (auto& x : ring) x = {}; for (auto& x : fine) x = {}; }
    // Nach der Stille beginnt jeder Schlag gleich, egal wie lange sie war und wie gross die Bloecke sind
    void wake() { clearRoom(); setFactor (p.hq ? 4 : 2); settle(); for (auto& x : pad) x = 0; for (auto& x : hc) x = 0; lc = 0; pm = fl = sl2 = 0; }
    void clearRoom() { for (auto& d : lines) std::fill (d.begin(), d.end(), 0.0f); for (auto& x : dm) x = 0; for (auto& x : pre) x = 0; hx[0] = hx[1] = 0; ga = 0; xg = 0; }
    void settle() { dvs = p.drive; sm = p.snap; cm = p.comp; sz = p.size; send = std::pow (p.room, 1.4) * 1.5; og = levelGain (p.out) * p.trim; for (int h = 0; h < 3; ++h) gn[h] = levelGain (p.level[h]); cg = 0; cs = cq = std::pow (10.0, cm * 9.5 / 20); xg = 0; }

    // Jede Hand hat feste Eigenheiten. VARY wuerfelt sie bei jedem Schlag neu, ganz links bleibt der Clap immer gleich
    double own (int i, int j, int k, int M, double vy) { const double q = std::sin ((i + 1) * 127.1 + j * 311.7 + k * 74.7 + M * 9.3) * 43758.5453, x = (q - std::floor (q)) * 2 - 1; return x + (rnd() - x) * std::min (1.0, vy * 1.6); }
    void clap (Voice& v, int M, int k, double r, double vy, double dec)
    {
        const double* K = CK[M]; const int N = handsAt (clamp01 (p.body[0] + rnd() * vy * .12), M); const bool crowd = K[19] > 0; const double gp = gapAt (M, p.edge[0]), d = tailAt (M, p.decay[0]) * dec, un = K[11], ow = K[18], sy = std::min (1.0, p.edge[0] * 2), nm = std::pow ((double) N, .5 - .36 * sy), sp = p.spread; double at = 0;
        v.bits = K[17]; v.kt = ex (d / 5.5); auto o = [&] (int i, int j) { return own (i, j, k, M, vy); };
        auto put = [&] (int i, Hand q, double tone, double big) { fresh (q); q.g1 = G (K[0] * r * tone); q.g2 = G (K[3] * r * tone * (1 + (crowd ? .15 : ow * .15) * big)); q.f = K[15] * r * tone / fs; (void) i; if (v.nh < kHands) v.H[v.nh++] = q; };
        if (crowd)   // Die erste Hand sitzt auf der Note und in der Mitte, alle anderen fallen frei danach
        {
            for (int i = 0; i < N; ++i) { Hand q {}; const double a = (o (i, 5) + 1) / 2, tone = std::pow (2.0, o (i, 0) * (.06 + ow * .5)); q.pn = i ? o (i, 6) * sp : 0; q.at = i ? a * gp : 0; q.last = i == 0; q.kb = ex (K[9] * (.8 + .4 * p.decay[0]) * (1 + .3 * o (i, 2))); q.mic = .0012 + .0008 * (1 + o (i, 3)); q.me = .3 + .25 * o (i, 4); q.g = (i ? .64 + .36 * o (i, 1) : 1) / std::pow ((double) N, .3); put (i, q, tone, o (i, 1)); }
            at = gp;
        }
        else for (int i = 0; i < N; ++i)
        {
            const bool last = i == N - 1, hum = M >= kSynth; const double tone = std::pow (2.0, o (i, 0) * (.06 + ow * .5)), big = o (i, 1);
            // SPREAD: die Haende stehen abwechselnd links und rechts. Die letzte klatscht zu zweit, damit auch der Ausklang breit wird. Links plus rechts bleibt immer gleich, darum fehlt in Mono nichts
            const int side = i & 1 ? 1 : -1, two = last && sp > .01 ? 2 : 1;
            for (int z = 0; z < two; ++z)
            {
                Hand q {}; q.pn = two > 1 ? (z ? 1 : -1) * sp * .92 : side * sp * (.55 + .4 * std::abs (o (i, 6))); q.at = at; q.last = last; q.kb = ex (K[9] * (.8 + .4 * p.decay[0]) * (1 + ow * .35 * o (i, 2)));
                q.mic = hum ? .0012 + .0011 * (1 + o (i, 3)) : 0; q.me = hum ? .3 + .25 * o (i, 4) : 0; q.g = (last ? 1 : .74 + .2 * i / N + big * .3 * ow) / nm / (two > 1 ? 1 + .41 * std::min (1.0, sp * 4) : 1); put (i, q, tone, big);
            }
            at += std::max (0.0, gp * (1 + o (i, 5) * un * .85));
        }
        v.end = at + d * 1.1 + .04;
    }
    static void fresh (Hand& q) { q.e = q.t = 1; q.ph = 0; for (auto& x : q.s) x = 0; }
    void drumStart (Voice& v, int h, double r, double dec)
    {
        const auto& B = *v.B; const double* K = B.k; const double b = p.body[h], q = ringAt (p.decay[h]) * dec; double longest = 0;
        for (int i = 0; i < B.n; ++i) { v.ph[i] = 0; v.f[i] = B.m[i][0] * r / fs; v.a[i] = B.m[i][1] * (h == Snare ? std::min (1.25, 1.75 - 1.5 * b) : 1 + (b - .5) * 1.7 * (1 - 2.0 * i / (B.n - 1))); v.k[i] = ex (B.m[i][2] * q * .5); longest = std::max (longest, B.m[i][2] * 4); }
        v.ce = 1; v.kc = ex (K[4] * (.7 + .6 * p.decay[h])); v.ca = K[3] * (h == Snare ? 1 : 1.7 - 1.4 * b) * std::pow (p.edge[h] * 2, 1.6); v.g1 = G (K[1] * std::pow (r, .6)); v.se = 1; v.sg = h == Snare ? .04 + 1.9 * b * b + b * .5 : 1; v.ks = ex (K[7] * q * .35); v.g2 = G (K[12] * std::pow (r, .5));
        v.end = std::max (longest, K[6] > 0 ? K[7] * 2.4 : 0) * q + .03;
    }
    double vox (Voice& v, double& yr)
    {
        if (v.wait > 0) { v.wait -= 1; return 0; } const double t = v.t; v.t += 1 / fs; double y = 0, y2 = 0, bp, lp; const double* K = v.K; double* s = v.s;
        if (v.h == Clap)
        {
            for (int i = 0; i < v.nh; ++i)
            {
                auto& q = v.H[i]; if (t < q.at) continue; if (! q.last && q.mic == 0 && q.e < .0006) continue; const double n = rnd() * nz, a = t - q.at; q.e *= q.kb; if (q.mic > 0 && a > q.mic) { q.e += q.me; q.mic = 0; } if (q.last) q.t *= v.kt;
                const double on = std::min (1.0, a / .00025), e = (q.e + (q.last ? q.t * K[12] : 0)) * on * q.g, x = n * e; svf (q.s, x, q.g1, 1 / K[1], bp, lp); double z = bp / K[1] * K[2]; svf (q.s + 2, x, q.g2, 1 / K[4], bp, lp); z += bp / K[4] * K[5] + x * K[6];
                if (K[16] > 0 && q.e > .0003) { q.ph += q.f; if (q.ph >= 1) q.ph -= 1; z += sine (q.ph) * q.e * q.e * K[16] * .32 * on * q.g; } y += z * (1 - q.pn); y2 += z * (1 + q.pn);
            }
        }
        else
        {
            const double kn = t > .03 ? 1 : 1 + K[5] * std::exp (-t / .0016), on = std::min (1.0, t / .00012); for (int i = 0; i < v.B->n; ++i) { if (std::abs (v.a[i]) < 1e-6) continue; v.ph[i] += v.f[i] * kn * wob[v.h]; if (v.ph[i] >= 1) v.ph[i] -= 1; y += sine (v.ph[i]) * v.a[i]; v.a[i] *= v.k[i]; } y *= on * .62;
            const double n = rnd() * nz; v.ce *= v.kc; svf (s + 4, n * v.ce, v.g1, 1 / K[2], bp, lp); y += bp * v.ca * on; if (K[6] > 0) { v.se *= v.ks; svf (s + 6, n * v.se, v.g2, 1.1, bp, lp); y += (bp * .85 + n * v.se * (v.h == Snare ? .1 : .25)) * K[6] * v.sg * std::min (1.0, t / .0012); }
        }
        if (v.bits > 0) { v.sc += 26000 / fs; const bool now = v.sc >= 1; if (now) { v.sc -= 1; v.sv = std::floor (y * v.bits + .5) / v.bits; } y = v.sv * .75 + y * .25; if (v.h == Clap) { if (v.sc < 26000 / fs) v.s2 = std::floor (y2 * v.bits + .5) / v.bits; y2 = v.s2 * .75 + y2 * .25; } }
        const double g = v.dg; y = (bend (g * y + v.bi) - v.b0) * v.dn; y = svf (s, y, v.gh, 1.1, bp, lp); svf (s + 2, y, v.gl, 1.2, bp, y);
        if (v.h == Clap) { y2 = (bend (g * y2 + v.bi) - v.b0) * v.dn; y2 = svf (s + 4, y2, v.gh, 1.1, bp, lp); svf (s + 6, y2, v.gl, 1.2, bp, y2); }
        else { if (v.hc > 0) { svf (s + 10, y, v.hc, 1.848, bp, y); svf (s + 8, y, v.hc, .765, bp, y); } y2 = y; }
        if (v.fade > 0) { v.k0 *= v.fade; if (v.k0 < .0005) v.dead = true; } if (t > v.end) v.dead = true; yr = y2 * v.v * v.k0; return y * v.v * v.k0;
    }

    Settings p; double sr = 48000, fs = 96000, nz = 1, hb[T] {}; int os = 2, count = 0, order[kVoices] {}, w = 0, f = 0, pw = 0, quiet = 0; uint32_t seed = 420; Voice voices[kVoices]; std::array<Two, 128> ring {}, fine {}; double pad[32] {}, pre[2048] {};
    std::vector<float> lines[8]; int64_t mask = 0, dp = 0, lc = 0; double dm[8] {}, rg[8] {}, hx[2] {}, hc[4] {}, gc = 0, gx = 0, xg = 0, sz = -1, gt = 0, ga = 0, send = 0, fl = 0, sl2 = 0, sm = 0, cm = 0, cg = 0, cq = 1, cs = 1, pm = 0, dvs = 0, og = 1, gn[3] { 1, 1, 1 }, wob[3] { 1, 1, 1 };
    double c002 = .002, c01 = .01, c2 = .2, c001 = .001, c06 = .06, c0002 = .0002, c02 = .02, dvOf = -1, dg = 1, dn = 1, db = 0, d0 = 0;
};
}
