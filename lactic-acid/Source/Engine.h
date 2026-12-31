// Klang: Stimme mit Diodenleiter, SUB, DRIVE, PHASER, ECHO, REVERB. Uebertragen aus dem Mockup, Filter und Verzerrer laufen hier vierfach.
// Der Hall folgt der Griesinger-Schaltung aus Mutable Instruments Rings/Clouds (reverb.h):
//
// Copyright 2014 Emilie Gillet.
//
// Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files (the "Software"),
// to deal in the Software without restriction, including without limitation the rights to use, copy, modify, merge, publish, distribute, sublicense,
// and/or sell copies of the Software, and to permit persons to whom the Software is furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS
// IN THE SOFTWARE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>
#include "hoodsound.h"

namespace acid
{
constexpr double kTau = 6.283185307179586;
// Schnelle Ersatzfunktionen, auf etwa neun Stellen genau. Sparen gegenueber den eingebauten den groessten Teil der CPU
inline double pow2 (double x)
{
    if (x < -1000) return 0; const int n = (int) (x + 1024.5) - 1024; const double y = (x - n) * .6931471805599453; const std::int64_t b = (std::int64_t) (n + 1023) << 52; double k; std::memcpy (&k, &b, 8);
    const double q = y * y, w = q * q; return k * (((1 + y) + q * (1 / 2.0 + y * (1 / 6.0))) + w * ((1 / 24.0 + y * (1 / 120.0)) + q * (1 / 720.0 + y * (1 / 5040.0))) + w * w * (1 / 40320.0));
}
inline double soft (double x) { const double a = std::abs (x); if (! (a < 18)) return x > 0 ? 1 : x < 0 ? -1 : x; return std::copysign (1 - 2 / (pow2 (a * 2.8853900817779268) + 1), x); }   // tanh
inline double wave (double t)   // Sinus, t in Runden
{
    t -= (double) (std::int64_t) (t + (t < 0 ? -.5 : .5)); if (t > .25) t = .5 - t; else if (t < -.25) t = -.5 - t; const double x = t * kTau, q = x * x;
    return x * (1 - q * (1 / 6.0 - q * (1 / 120.0 - q * (1 / 5040.0 - q * (1 / 362880.0 - q * (1 / 39916800.0 - q * (1 / 6227020800.0)))))));
}
inline double warp (double x) { if (x > .5) return std::tan (x); const double q = x * x; return x * (945 - q * (105 - q)) / (945 - q * (420 - q * 15)); }   // tan
constexpr int kUnits = 8;
// Exemplare: Cutoff, Resonanz, Decay, Accent, Stimmung und Drift in Halbtoenen, ENV, Pegel ins Filter, Bass-Grenze, Lautheit in dB (gemessen und angeglichen)
struct Unit { const char* date; double v[10]; };
inline const Unit kUnit[kUnits] = {
    { "03.03.83", { 1, 1, 1, 1, 0, 0, 1, 1, 1, 0 } },                          // neutral
    { "24.12.82", { .62, 1.0, 1.5, 1.3, -.06, .05, .72, 1.6, .6, -3.0 } },        // dunkel und fett
    { "11.11.84", { 1.9, .84, .55, .7, .05, .02, 1.1, .6, 2.6, 4.3 } },          // hell, duenn, kurz
    { "01.04.85", { .92, 1.12, 1.7, 1.9, .03, .24, 1.4, 1, 1, 0.1 } },           // schwankt, lange Bogen
    { "07.07.87", { 2.5, 1.08, .5, 1.5, -.05, .05, 1.25, 1.1, 3, 0.9 } },     // scharf und bissig
    { "29.02.88", { .5, .78, 2.1, .4, .08, .08, .6, .65, .6, 2.6 } },            // muede und rund
    { "31.10.89", { 1.15, 1.16, .8, 2.2, -.08, .15, 1.6, 2.4, 1.3, -4.6 } },      // schreit
    { "06.12.90", { .75, .98, 1.2, .9, .03, .42, .9, 1.3, 1, -1.6 } } };          // leiert

struct Tone   // was die Regler gerade sagen
{
    float cut = .34f, res = .72f, env = .58f, dec = .38f, acc = .7f, drv = .15f, sub = .25f, slide = 4.0f / 11, pitch = 0, squeeze = 0, snap = 0, cents = 0;   // squeeze: ACCENT gehalten, 0 bis 1
    bool square = false, subSquare = false, moo = false; int character = 0, type = 0, unit = 0; double mooHz = 110;
    float phaser = .25f, echo = .25f, reverb = .2f, room = .4f; double phaserHz = .5, lowCut = 200, echoSeconds = .3, master = 1;
};
inline double slideMs (float s) { return 63 * std::pow (12.5, s - .363); }

//==============================================================================
struct Voice
{
    void prepare (double rate)
    {
        sr = rate; os = sr < 60000 ? 4 : sr < 120000 ? 2 : 1; R = sr * os; *this = Voice (*this, 0); const double fc = std::min (20500.0, sr * .45) / R, tw = kTau;
        taps = os > 1 ? 32 * os : 1; fir.assign ((size_t) taps, 1); ring[0].assign ((size_t) taps * 2, 0); ring[1] = ring[0]; double sum = 0;
        if (os > 1) for (int i = 0; i < taps; ++i) { const double x = i - (taps - 1) * .5, w = .35875 - .48829 * std::cos (tw * i / (taps - 1)) + .14128 * std::cos (2 * tw * i / (taps - 1)) - .01168 * std::cos (3 * tw * i / (taps - 1)); sum += fir[(size_t) i] = (float) (std::sin (tw * fc * 1.06 * x) / (kTau * .5 * x) * w); }
        if (os > 1) for (auto& f : fir) f /= (float) sum;
        cAt = 1 - ex (.0025); cRe = 1 - ex (.004); cAs = 1 - ex (.018); cAr = 1 - ex (.11); cV = ex (1.9); cPe = ex (.0045); cPa = 1 - ex (.0004); cSm = 1 - std::exp (-1 / (sr * .012)); cLo = kTau * 140 / R; cSubAt = 1 - ex (.006); cSubRe = 1 - ex (.012); cSub = 1 - std::exp (-kTau * 140 * 2.3 / R);   // vier Stufen zusammen -3 dB bei 140 Hz
        cBl = 1 - std::exp (-kTau * 5200 / R);
    }
    void on (double hz, bool accent, bool slides)
    {
        tf = std::log2 (hz); if (! slides || ! gate) { if (! slides) { lf = tf; va *= .3; } e = 1; } if (! slides) d2 = pe = 1; ac = accent ? 1 : 0; gate = true;
    }
    void off() { gate = false; }
    bool silent() const { return ! gate && va < 1e-5 && vs < 1e-5 && std::abs (sl[3]) < 1e-6 && mm < 1e-4 && std::abs (y4) < 1e-6; }

    void run (float* out, int count, const Tone& knobs)
    {
        Tone p = knobs; if (const float z = p.squeeze; z > 0) { p.acc = std::max (p.acc, .8f) + .45f * z; p.res = std::min (1.0f, p.res + (1 - p.res) * .75f * z); p.env = std::min (1.0f, p.env + .3f * z); p.drv = std::min (1.0f, p.drv + .3f * z); p.cut = std::min (1.0f, p.cut + .42f * z); }
        const double lift = std::pow (10, .28 * p.squeeze);   // der Lautheitsausgleich vom DRIVE soll es nicht wieder leise machen
        const auto& U = kUnit[p.unit].v; const auto& m = kChar[p.character]; const double tap = kTap[p.unit], ug = std::pow (10, (U[9] + (m.shape == 5 ? kTrim[p.unit] : 0)) / 20), cSl = 1 - ex (.022 * .4 * std::pow (12.5, p.slide));
        if (! p.moo && mr > .5 && silent()) { bool rest = true; for (float x : ring[0]) if (std::abs (x) > 1e-7f) rest = false; if (rest) { std::fill (out, out + count, 0.0f); advance (p); wd = std::fmod (wd + kTau * .13 / sr * count, kTau); return; } }
        for (int i = 0; i < count; ++i)
        {
            glide (P.cut, p.cut); glide (P.res, p.res); glide (P.env, p.env); glide (P.dec, p.dec); glide (P.acc, p.acc); glide (P.drv, p.drv); glide (P.sub, p.sub); glide (P.snap, p.snap); glide (sw, p.subSquare ? 1.0f : 0.0f); glide (P.pitch, p.pitch); glide (sq, p.square ? 1.0f : 0.0f);
            if (const int now = p.character * 100 + p.type * 10 + p.unit; now != was.now) { was = {}; was.now = now; }   // nur neu rechnen, was sich bewegt hat
            if (P.dec != was.dec) { was.dec = P.dec; was.cE = ex (.16 * pow2 (P.dec * 3.4594316186372973) * m.decay * U[2]); was.cEa = ex (.16 * m.decay * U[2]); } if (P.res != was.res) { was.res = P.res; was.k = m.reso * std::pow ((double) P.res, .75) * U[1]; } if (P.cut != was.cut) { was.cut = P.cut; was.base = 95 * pow2 (P.cut * 4.700439718141092) * m.cut * U[0]; } if (P.drv != was.drv) { was.drv = P.drv; was.sg = level (p.character, p.type, P.drv); }
            const double cE = ac > 0 ? was.cEa : was.cE, k = was.k * (1 - mm) + 10.5 * mm, dr = m.in * U[7] * (1 + P.drv * 3), base = was.base, em = (.4 + P.env * 4.1) * m.env * U[6], sg = was.sg, dm = std::min (1.0, P.drv * 5.0);
            wd += kTau * .13 / sr; if (wd > kTau) wd -= kTau; const double tu = (U[4] + U[5] * wave (wd / kTau) + U[5] * .5 * wave ((wd * 3 + 1) / kTau) + P.pitch + p.cents * .01) / 12;
            // MOO: die Stimme verlaesst die Line, M (zu) nach OO (offen), die Tonhoehe steigt an und faellt beim Loslassen ab
            if (p.moo) { if (mr > 0) mt = mr = 0; mt += 1 / sr; } else mr += 1 / sr;
            const bool mo = p.moo || mr < .34; mm += ((mo ? 1 : 0) - mm) * (mo ? .0016 : .0009) * 48000 / sr; if (! mo && mm < 1e-5) mm = 0;
            double open = 0, mp = lf, mfc = 230; if (mm > 0) { const double mup = 1 - std::exp (-mt / .16), fall = p.moo ? 0 : std::min (1.0, mr / .34); mp = std::log2 (p.mooHz) + (-4 * std::exp (-mt / .07) + std::sin (mt * 32) * .12 * mup - fall * 5) / 12; open = std::clamp ((mt - .1) / .28, 0.0, 1.0) * (1 - fall * .75); mfc = 230 * pow2 (open * 1.75); }
            const double f = pow2 (lf + (mp - lf) * mm + tu * (1 - mm)), d = f / R;
            double fc = base * pow2 (em * (e - .22) + as * (1 + P.res * 1.6) * U[3]); if (p.character == 4) fc = pow2 (std::round (std::log2 (fc) * 5) / 5); if (mm > .001) fc = std::exp (std::log (fc) * (1 - mm) + std::log (mfc) * mm); if (P.snap > .001f) fc *= pow2 (P.snap * 2.2 * pe * (1 - mm)); fc = std::clamp (fc, 25.0, 16000.0);   // SNAP: ein Tick zu Beginn jeder Note, lauter und heller. Slides bleiben glatt
            // Diodenleiter: vier gekoppelte Stufen, erster Kondensator halb so gross, implizit geloest
            const double gNew = warp (kTau * .5 * std::min (.45, fc / R)), gStep = started ? (gNew - gNow) / os : 0; if (! started) { gNow = gNew; started = true; }
            for (int s = 0; s < os; ++s)
            {
                lf += (tf - lf) * cSl; ph += d; if (ph >= 1) ph -= 1; sp += d * .5; if (sp >= 1) sp -= 1;
                double x = 1 - 2 * ph + blep (ph, d); if (sq > .001f) { double h = ph + .5; if (h >= 1) h -= 1; x += ((x - (1 - 2 * h + blep (h, d))) * .85 - x) * sq; }
                const double sine = m.sub > 0 || (P.sub > .001f && sw < .999f) ? wave (sp) : 0; if (m.sub > 0) x = x * .8 + sine * m.sub;
                e *= cE; d2 *= cV; pe *= cPe; const double A = ac * P.acc; as += (e * A - as) * (e * A > as ? cAs * (1.5 - P.res) : cAr); gNow += gStep;
                const double g = gNow, g2 = g * 2, a1 = 1 + g2, a2 = a1, gg = g * g, n2 = a2 * a1 - g * g2, n3 = a2 * n2 - gg * a1, n4 = a2 * n3 - gg * n2, i1 = 1 / a1, i2 = a1 / n2, i3 = n2 / n3, i4 = n3 / n4,   // Kehrwerte unabhaengig voneinander, die laufen gleichzeitig
                    b2 = g * i2, r1 = y1 * i1, r2 = (y2 + g * r1) * i2, b3 = g * i3, r3 = (y3 + g * r2) * i3, S = (y4 + g * r3) * i4, c1 = g2 * i1, c2 = g * c1 * i2, c3 = g * c2 * i3, G = g * c3 * i4, b1 = c1, X = x * dr * .5 + k * lp;
                double u = guess + guess - before; for (int j = 0; j < 4; ++j) { const double v = X - k * (S + G * u), th = soft (v), du = (u - th) / (1 + k * G * (1 - th * th)); u -= du; if (std::abs (du) < 2e-5) break; } before = guess; guess = u;   // Start: Verlauf fortgesetzt, dann reichen meist ein, zwei Schritte
                const double v4 = S + G * u, v3 = r3 + c3 * u + b3 * v4, v2 = r2 + c2 * u + b2 * v3, v1 = r1 + c1 * u + b1 * v2;
                y1 = 2 * v1 - y1; y2 = 2 * v2 - y2; y3 = 2 * v3 - y3; y4 = 2 * v4 - y4; lp += (v4 - lp) * kTau * 90 / R;
                va += gate ? (d2 - va) * (cAt + (cPa - cAt) * P.snap) : -va * cRe; double z = (m.shape == 5 ? v4 * (1 - .5 * std::min (1.0, tap)) + (v3 - v4) * tap + (v2 - v3) * 3 * tap : v4) * (3.2 + k * .22) * (va * (1 - mm) + mm * .8 * (.45 + .55 * open)) * (1 + as * 1.1 * (1 - mm)); if (P.snap > .001f) z *= 1 + 1.6 * P.snap * pe * (1 - mm);
                h1 += (z - h1) * kTau * 28 * U[8] / R; z -= h1;
                switch (m.shape) { case 1: z = soft (z * .9) * 1.1; break; case 2: z = soft (z * 1.5 + .25) - .245; break; case 3: z = soft (z * 3.4 + .35); z -= .28 * z * z * z; break; case 5: z = soft (z * .35) * 2; break; default: z = soft (z); }   // Faerbung des Charakters
                if (P.drv > .001f)   // WARM: weiche Roehre, BITE: harte Dioden nur auf Mitten und Hoehen, FOLD: Wellenfalter. Der Bass laeuft bei BITE und FOLD daneben mit
                {
                    lo += (z - lo) * cLo; double y;
                    if (p.type == 0) { const double q = P.drv * .3; y = soft (z * (1 + P.drv * 5) + q) - soft (q); }
                    else if (p.type == 1) { y = std::clamp ((z - lo) * (1 + P.drv * 34) + P.drv * .12, -.85, 1.0); bl += (y - bl) * cBl; y = bl * .8 + lo * (1.4 + P.drv * .5); }
                    else y = wave ((z - lo * .5) * (1.5 + P.drv * 9) / kTau) * .85 + lo * (.9 + P.drv * .3);
                    z += (y - z) * dm;
                }
                push (0, z);
                double low = 0;   // SUB: eine Oktave tiefer, an Filter und DRIVE vorbei. Eigene weiche Huellkurve und 24 dB/Oktave ab 140 Hz, sonst kratzt SQUARE und jede neue Note knackt
                if (P.sub > .001f)
                {
                    vs += gate ? (d2 - vs) * cSubAt : -vs * cSubRe; double w = 0; if (sw > .001f) { double h = sp + .5; if (h >= 1) h -= 1; w = (sp < .5 ? 1 : -1) + blep (sp, d * .5) - blep (h, d * .5); }
                    low = (sine * (1 - sw) + w * .8 * sw) * vs * (1 - mm); for (auto& q : sl) { q += (low - q) * cSub; low = q; }
                }
                push (1, low); at = at + 1 == taps ? 0 : at + 1;
            }
            double o = pull (0); if (p.character == 4) { hc += 1; if (hc >= sr / 14000) { hc -= sr / 14000; hold = std::round (o * 22) / 22; } o = hold; }
            dcy = o - dcx + .998 * dcy; dcx = o; out[i] = (float) (dcy * sg * m.gain * ug * lift * .475 + (P.sub > 0 ? pull (1) * P.sub * .52 : 0));
        }
    }

private:
    struct Character { double in, reso, cut, env, decay, sub; int shape; double gain; };
    static constexpr Character kChar[6] = { { .9, 15.5, 1, 1, 1, 0, 0, 1.2 }, { .7, 11.5, .8, .75, 1.6, .75, 1, 1 }, { 1.5, 20.5, 1.5, 1.3, .55, 0, 2, .78 }, { 2.6, 15, .9, 1.1, .9, .35, 3, .7 }, { 1, 15, 1.1, 1.05, .8, 0, 4, 1.15 }, { .45, 11.5, 1.2, 1.25, 1.5, 0, 5, 1 } };
    // WHEY hoert auch in der Mitte des Filters ab, das laesst mehr Hoehen durch. Wie viel, ist bei jedem Exemplar anders
    static constexpr double kTap[kUnits] = { 1, .5, 1.5, 1.2, 2, .25, .9, .7 }, kTrim[kUnits] = { 0.0, 3.2, -2.3, -0.6, -3.4, 7.2, 0.8, 1.7 };
    // Lautheit gemessen und angeglichen: je Charakter, DRIVE-Art und Stellung
    static double level (int character, int type, float d)
    {
        constexpr double X[] = { 0, .05, .15, .5, 1 };
        static constexpr double D[6][3][5] = { { { 3.9, 2.4, -2.0, -8.2, -9.6 }, { 3.8, 1.5, -5.0, -10.2, -12.5 }, { 3.8, 1.4, -4.1, -9.5, -6.7 } }, { { 3.0, 1.6, -2.2, -7.1, -8.1 }, { 3.0, 0.8, -4.7, -9.9, -12.3 }, { 3.0, 0.5, -4.9, -8.6, -5.4 } }, { { 1.6, 0.6, -2.0, -5.5, -6.3 }, { 1.5, -0.3, -4.6, -8.8, -10.8 }, { 1.5, -0.4, -4.5, -5.2, -7.1 } }, { { -1.4, -1.7, -3.2, -5.5, -5.9 }, { -1.5, -2.6, -5.2, -7.9, -9.3 }, { -1.5, -2.8, -6.0, -7.0, -1.6 } }, { { 3.4, 1.9, -2.2, -8.1, -9.3 }, { 3.4, 1.1, -5.3, -10.1, -12.5 }, { 3.3, 0.9, -4.5, -9.2, -6.3 } }, { { -1.4, -2.5, -5.2, -8.4, -8.8 }, { -1.5, -2.9, -7.2, -11.4, -14.6 }, { -1.5, -3.1, -7.0, -7.8, -8.5 } } };
        int k = 0; while (k < 3 && d > X[k + 1]) ++k; const auto& q = D[character][type];
        return std::pow (10, (q[k] + (q[k + 1] - q[k]) * std::clamp ((d - X[k]) / (X[k + 1] - X[k]), 0.0, 1.0)) / 20);
    }
    static double blep (double t, double d) { if (t < d) { t /= d; return t + t - t * t - 1; } if (t > 1 - d) { t = (t - 1) / d; return t * t + t + t + 1; } return 0; }
    double ex (double t) const { return std::exp (-1 / (R * t)); }
    void glide (float& a, float b) const { a += (b - a) * (float) cSm; if (std::abs (b - a) < 1e-6f) a = b; }
    void advance (const Tone& p) { P = p; sw = p.subSquare ? 1.0f : 0.0f; sq = p.square ? 1.0f : 0.0f; }
    void push (int r, double v) { ring[r][(size_t) at] = ring[r][(size_t) (at + taps)] = (float) v; }
    double pull (int r) const { const float *a = ring[r].data() + at, *b = fir.data(); float s[8] = {}; int i = 0; for (; i + 8 <= taps; i += 8) for (int j = 0; j < 8; ++j) s[j] += a[i + j] * b[i + j]; float t = 0; for (; i < taps; ++i) t += a[i] * b[i]; return t + ((s[0] + s[1]) + (s[2] + s[3])) + ((s[4] + s[5]) + (s[6] + s[7])); }
    Voice (const Voice& o, int) : sr (o.sr), R (o.R), os (o.os) {}   // nur die Rate bleibt
public:
    Voice() = default;
private:
    double sr = 44100, R = 176400; int os = 4, taps = 1, at = 0; std::vector<float> fir, ring[2]; Tone P; struct { int now = -1; float dec = -1, res = -1, cut = -1, drv = -1; double cE = 0, cEa = 0, k = 0, base = 0, sg = 0; } was; float sw = 0, sq = 0; bool gate = false, started = false;
    double pe = 0, cPe = 0, cPa = 0, cAt = 0, cRe = 0, cAs = 0, cAr = 0, cV = 0, cSm = 0, cLo = 0, cBl = 0, y1 = 0, y2 = 0, y3 = 0, y4 = 0, lp = 0, ph = 0, sp = 0, lf = 5.5, tf = 5.5, e = 0, va = 0, ac = 0, as = 0, h1 = 0, hold = 0, hc = 0, d2 = 0, dcx = 0, dcy = 0, mm = 0, mt = 0, mr = 9, lo = 0, bl = 0, vs = 0, cSub = 0, cSubAt = 0, cSubRe = 0, wd = 0, gNow = 0, guess = 0, before = 0; double sl[4] {};
};

//==============================================================================
struct Effects
{
    void prepare (double rate)
    {
        sr = rate; const int n[10] = { 150, 214, 319, 527, 2182, 2690, 4501, 2525, 2197, 6312 }; for (size_t i = 0; i < 10; ++i) { len[i] = (int) std::lround (n[i] * sr / 48000); buf[i].assign ((size_t) len[i] + 1, 0); pos[i] = 0; }
        size = (int) std::ceil (sr * 6.2); eL.assign ((size_t) size, 0); eR = eL; ew = 0; et = 0; eh = e1 = e2 = wo = l1 = l2 = rl = rh = fbL = fbR = q1 = q2 = cL = cR = cP = 0; ea = ra = pa = 0; rt = .4; zL.fill (0); zR.fill (0); tick = 0;
    }
    // L kommt mono herein. seconds: laufende Zeit fuer den PHASER, damit Bild und Ton zusammenpassen
    void run (float* L, float* R, int count, const Tone& p, double turn)
    {
        const double fL = 1 - std::exp (-kTau * 3400 / sr), fH = kTau * 190 / sr, hR = kTau * 150 / sr, sm = 1 / (sr * .05), want = std::clamp (p.echoSeconds * sr, 64.0, size - 400.0); if (et == 0) et = want;
        const double lowC = 1 - std::exp (-kTau * std::max (1.0, p.lowCut) / sr); if (cP == 0) cP = lowC;
        for (int i = 0; i < count; ++i)
        {
            const double x0 = L[i]; ea += (p.echo - ea) * sm; ra += (p.reverb * 1.1 - ra) * sm; rt += (p.room - rt) * sm; et += (want - et) * sm * .35; wo += kTau * .7 / sr; if (wo > kTau) wo -= kTau;
            // PHASER: sechs Allpaesse je Seite, rechts eine Viertelrunde versetzt. LOW CUT: alles darunter laeuft trocken vorbei
            double xl = x0, xr = x0; cP += (lowC - cP) * sm; q1 += (x0 - q1) * cP; q2 += (q1 - q2) * cP; pa += (p.phaser - pa) * sm;
            if (pa > .001 || p.phaser > 0)
            {
                if ((tick++ & 7) == 0) { const double u = turn + i / sr * p.phaserHz; cL += (sweep (u) - cL) * .08; cR += (sweep (u + .25) - cR) * .08; }
                const double h = x0 - q2, w = pa * .5, n = 1 + pa * .16; fbL = chain (zL, h + soft (fbL) * pa * .62, cL); fbR = chain (zR, h + soft (fbR) * pa * .62, cR); xl = q2 + (h * (1 - w) + fbL * w) * n; xr = q2 + (h * (1 - w) + fbR * w) * n;
            }
            const double x = (xl + xr) * .5, w = wave (wo / kTau) * sr * .00035, dl = read (eL, et + w), dr = read (eR, et - w), fb = .22 + .5 * ea;
            eh += (x - eh) * fH; e1 += (dr - e1) * fL; e2 += (dl - e2) * fL; eL[(size_t) ew] = (float) (soft (((x - eh) * .9 + e1 * fb) * 1.1) / 1.1); eR[(size_t) ew] = (float) (e2 * (.45 + fb * .55)); if (++ew >= size) ew = 0;
            const double l = xl + dl * ea * 1.05, r = xr + dr * ea * 1.05; double wl = 0, wr = 0;
            {
                rl += (l + r - rl) * hR; const double krt = .35 + .55 * rt; rh += kTau * .3 / sr; if (rh > kTau) rh -= kTau;
                double a = (l + r - rl) * .2 + 1e-18; for (int k = 0; k < 4; ++k) a = allpass (k, a, .625);
                auto &D1 = buf[6], &D2 = buf[9]; const int n2 = len[9]; double tp = pos[9] - (n2 - 52 * sr / 48000 + 50 * sr / 48000 * (.5 + .5 * wave (rh / kTau + .25))); while (tp < 0) tp += n2; const int t0 = std::min (n2 - 1, (int) tp); const double late = D2[(size_t) t0] + (D2[(size_t) ((t0 + 1) % n2)] - D2[(size_t) t0]) * (tp - t0), early = D1[(size_t) pos[6]];
                l1 += (a + late * krt - l1) * .7; const double v = allpass (5, allpass (4, l1, -.625), .625); l2 += (a + early * krt - l2) * .7; const double u = allpass (8, allpass (7, l2, .625), -.625);
                D1[(size_t) pos[6]] = (float) v; if (++pos[6] >= len[6]) pos[6] = 0; D2[(size_t) pos[9]] = (float) u; if (++pos[9] >= n2) pos[9] = 0; wl = v * 2; wr = u * 2;
            }
            L[i] = (float) (l + wl * ra); R[i] = (float) (r + wr * ra);
        }
    }

private:
    double sweep (double u) const { const double t = std::tan (kTau * .5 * std::min (.45, 260 * std::pow (2, (.5 - .5 * std::cos (kTau * u)) * 3.7) / sr)); return (t - 1) / (t + 1); }
    static double chain (std::array<double, 6>& z, double x, double c) { for (auto& s : z) { const double y = c * x + s; s = x - c * y; x = y; } return x + 1e-18; }
    double read (const std::vector<float>& b, double t) const { double a = ew - t; if (a < 0) a += size; const int k = std::min (size - 1, (int) a); const double f = a - k; return b[(size_t) k] + (b[(size_t) (k + 1 >= size ? 0 : k + 1)] - b[(size_t) k]) * f; }
    double allpass (int i, double x, double g) { auto& b = buf[(size_t) i]; int& q = pos[(size_t) i]; const double d = b[(size_t) q], v = x + g * d; b[(size_t) q] = (float) v; if (++q >= len[(size_t) i]) q = 0; return d - g * v; }
    double sr = 44100; std::vector<float> buf[10], eL, eR; std::array<int, 10> len {}, pos {}; std::array<double, 6> zL {}, zR {}; int size = 1, ew = 0; unsigned tick = 0;
    double et = 0, eh = 0, e1 = 0, e2 = 0, wo = 0, l1 = 0, l2 = 0, rl = 0, rh = 0, fbL = 0, fbR = 0, q1 = 0, q2 = 0, cL = 0, cR = 0, cP = 0, ea = 0, ra = 0, rt = .4, pa = 0;
};

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave ab 20 Hz, damit ANALOG, BARN FIND und NOISE nicht rumpeln. Steht still, solange sie nichts tut
struct LowCut
{
    void prepare (double sr) { *this = {}; g = std::tan (kTau * .5 * 20 / sr); fade = (float) (1 / (.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0;
};

struct Engine
{
    void prepare (double rate) { sr = rate; voice.prepare (rate); fx.prepare (rate); hood.prepare (rate); low.prepare (rate); lift = circuit == 2 ? 1.33f : circuit == 1 ? 1.15f : 1.0f; gain = -1; }
    // turn: Stellung des PHASERs in Runden
    void run (float* l, float* r, int n, const Tone& tone, double turn)
    {
        Tone t = tone; hood.begin (circuit, noise, n); t.cents = hood.active() ? hood.cents (0) : 0;   // Platine unter der Plakette: das Leiern sitzt auf der Tonhoehe der Stimme, der Rest vor MASTER
        voice.run (l, n, t); fx.run (l, r, n, t, turn); hood.finish (l, r, n); if (const float to = circuit == 2 ? 1.33f : circuit == 1 ? 1.15f : 1.0f; lift != to || to != 1.0f) { float next = lift + (to - lift) * std::min (1.0f, (float) (n / (.05 * sr))); if (std::abs (to - next) < .0005f) next = to; for (int i = 0; i < n; ++i) { const float g = lift + (next - lift) * (float) (i + 1) / (float) n; l[i] *= g; r[i] *= g; } lift = next; }   // die Platine macht laute Lines etwas leiser, das gleicht es aus
        low.run (l, r, n, hood.active()); if (gain < 0) gain = t.master; const double c = 1 - std::exp (-1 / (sr * .02)); float a = 0, b = 0;
        for (int i = 0; i < n; ++i) { gain += (t.master - gain) * c; l[i] = roof ((float) (l[i] * gain)); r[i] = roof ((float) (r[i] * gain)); a = std::max (a, std::abs (l[i])); b = std::max (b, std::abs (r[i])); }
        for (int k = 0; k < 2; ++k) { float old = peak[k].load(); while (old < (k ? b : a) && ! peak[k].compare_exchange_weak (old, k ? b : a)) {} }
    }
    static float roof (float x) { const float a = std::abs (x); return a < .8f ? x : std::copysign (.8f + .199f * std::tanh ((a - .8f) / .199f), x); }   // nie ueber 0 dB
    Voice voice; Effects fx; copycow::HoodSound hood; LowCut low; int circuit = 0; float noise = 0, lift = 1; std::atomic<float> peak[2] {}; double sr = 44100, gain = -1;
};
}
