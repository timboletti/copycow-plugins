// COWA-BONGO, der Klang. Ohne JUCE. Jeder Schlag ist eine Stimme mit 4-facher Abtastrate:
//   Ton    zwei Sinus (Phasenmodulation), Wavefolder, dann ein Lowpass Gate mit traegem Vactrol: laut heisst auch hell
//   Koerper bis zu vier Eigenschwingungen je Fuellung, vom Schlag angeregt (Prinzip Rings/Elements, eigener Code)
//   FROTH  gefiltertes Rauschen, bei BUTTER als Klatschen aus mehreren Stoessen
// Danach PUNCH (Saettigung, noch mit 4-facher Rate), Abtastrate zurueck, ROOM, LEVEL.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>
#include "hoodsound.h"

namespace cowa
{
constexpr int kCans = 5, kFills = 5, kOver = 4, kVoices = 28, kBlock = 32;
constexpr double kPi = 3.14159265358979323846;
inline float clamp (float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float mix (float a, float b, float k) { return a + (b - a) * k; }

struct Rng
{
    uint32_t s = 1; explicit Rng (uint32_t seed = 1) : s (seed * 2654435761u + 1) {}
    uint32_t next() { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float operator()() { return (float) (next() >> 8) / 16777216.0f; }          // 0 bis 1
    float wide() { return (float) (int32_t) next() / 2147483648.0f; }            // -1 bis 1
};

// Vier Werte auf einmal, laeuft auf Apple Silicon und Intel (Vektoren von clang und gcc)
typedef float F4 __attribute__ ((vector_size (16))); typedef int32_t I4 __attribute__ ((vector_size (16)));
// Sinus aus Umdrehungen, Fehler unter 4e-6
inline F4 sine (F4 x)
{
    const I4 bit = { INT32_MIN, INT32_MIN, INT32_MIN, INT32_MIN }; const F4 half = { .5f, .5f, .5f, .5f }; I4 sign = (I4) x & bit; x -= __builtin_convertvector (__builtin_convertvector (x + (F4) ((I4) half | sign), I4), F4);
    sign = (I4) x & bit; const F4 m = (F4) ((I4) x & ~bit), w = half - m; const I4 low = m < w; const F4 z = (F4) (((low & (I4) m) | (~low & (I4) w)) | sign) * 6.2831853f, q = z * z; return z * (1.0f + q * (-1.0f / 6 + q * (1.0f / 120 + q * (-1.0f / 5040 + q * (1.0f / 362880)))));
}
// tan bis .76, Fehler unter 1e-6
inline float tangent (float x) { const float q = x * x; return x * (945 + q * (-105 + q)) / (945 + q * (-420 + q * 15)); }

//==============================================================================
// Halbbandfilter aus zwei Allpassketten (IIR, praktisch keine Latenz). Entwurf nach Valenzuela/Constantinides
template <int N> struct Half
{
    void design (double transition)
    {
        double k = std::tan ((1 - transition * 2) * kPi / 4); k *= k; const double kk = std::pow (1 - k * k, .25), e = .5 * (1 - kk) / (1 + kk), e4 = e * e * e * e, q = e * (1 + e4 * (2 + e4 * (15 + 150 * e4))); const int order = N * 2 + 1;
        for (int i = 0; i < N; ++i)
        {
            const int c = i + 1; double num = 0, den = 0, t; int j = 1, n = 0; do { t = std::pow (q, n * (n + 1)) * std::sin ((n * 2 + 1) * c * kPi / order) * j; num += t; j = -j; ++n; } while (std::abs (t) > 1e-100);
            j = -1; n = 1; do { t = std::pow (q, n * n) * std::cos (n * 2 * c * kPi / order) * j; den += t; j = -j; ++n; } while (std::abs (t) > 1e-100);
            const double w = num * std::pow (q, .25) / (den + .5), ww = w * w, x = std::sqrt ((1 - ww * k) * (1 - ww / k)) / (1 + ww); a[i] = (1 - x) / (1 + x);
        }
        reset();
    }
    void reset() { for (auto& v : x) v = 0; for (auto& v : y) v = 0; }
    float down (float first, float second)
    {
        double p = second, r = first; for (int i = 0; i < N; ++i) { double& in = i & 1 ? r : p; const double o = x[i] + (in - y[i]) * a[i]; x[i] = in; y[i] = o; in = o; } return (float) (.5 * (p + r));
    }
    double a[N] {}, x[N] {}, y[N] {};
};

//==============================================================================
// Fuellungen
struct Fill
{
    float ratio, index, bright, length, click;                                   // Ton
    int noise; float noiseHz, noiseQ, noiseGain;                                 // Schaum: 0 Tiefpass, 1 Band, 2 Hochpass
    int modes; float freq[4], ring[4], gain[4];                                  // Koerper: Verhaeltnis zum Ton, Abklingzeit relativ, Staerke
};
inline const Fill kFill[kFills] = {
    { 1.0f, .7f, 1.0f, 1.0f, .25f, 1, 2600, .7f, .95f, 2, { 1.0f, 2.31f }, { .55f, .25f }, { .16f, .10f } },                            // MILK: runde Haut
    { .5f, .9f, .45f, 1.7f, .05f, 0, 1500, .8f, 1.1f, 1, { .5f }, { .9f }, { .20f } },                                                   // CREAM: dick
    { 1.5f, .5f, .6f, .42f, .6f, 1, 1500, 1.1f, 1.0f, 1, { 1.52f }, { .18f }, { .18f } },                                                // BUTTER: gedaempft
    { 1.41f, 1.5f, 1.3f, .55f, .9f, 1, 1000, 2.2f, 1.5f, 3, { 1.0f, 2.57f, 4.87f }, { .7f, .38f, .22f }, { .30f, .22f, .14f } },         // CHEESE: Holzkiste
    { 2.76f, 1.15f, 2.2f, 1.9f, .4f, 2, 6200, .8f, .8f, 4, { 1.0f, 2.756f, 5.404f, 8.933f }, { .8f, .65f, .45f, .28f }, { .16f, .22f, .14f, .08f } } };   // ICE: Glas

struct Hit { int can = 0, fill = 0; double hz = 110; float vel = 1, hard = .4f, bend = .3f, decay = .4f, froth = 0, pan = 0, length = 1, stretch = 1, snap = 0, shade = 0, gain = 1; uint32_t seed = 1; };

//==============================================================================
class Voice
{
public:
    void start (const Hit& h, double rate, float charge, float lean)
    {
        const auto& F = kFill[h.fill]; sr = (float) rate; os = sr * kOver; const float loud = h.vel > .9f ? 1.0f : 0.0f; rng = Rng (h.seed); on = true; age = 0; level = h.gain;
        const float hard = clamp (h.hard * .78f + (h.vel - .5f) * .35f + loud * .14f + charge * .12f, 0, 1), froth = h.froth < .015f ? 0 : clamp (h.froth + loud * .06f, 0, 1); bend = clamp ((h.bend * 2 - 1) * (loud > 0 ? 1.4f : 1.0f), -1.2f, 1.2f); fill = h.fill;
        // Vactrol: schnelle Schlaege treffen auf einen noch warmen Lichtsensor, der Ton klingt laenger und heller
        const float dec = .045f * std::pow (28.0f, h.decay) * F.length * h.stretch * h.length * (loud > 0 ? 1.15f : 1.0f) * (1 + charge * .45f); tau = std::max (.0035f, dec * .5f);
        hz = (float) std::min (h.hz, rate * .4); const float toneGain = std::cos (froth * 1.5708f), noiseGain = std::sin (froth * 1.5708f); const float even = std::pow (std::max (1.0f, dec / .25f), -.28f); tone = toneGain < .03f ? 0 : h.vel * .78f * toneGain * even; hiss = noiseGain < .03f ? 0 : h.vel * noiseGain * F.noiseGain * 1.7f * even;
        bendOct = bend < 0 ? -bend * 1.3f : -bend * 1.2f; bendTau = (bend < 0 ? .045f : std::min (.12f, dec * .8f + .03f)) * .34f; index = F.index * (.3f + hard * hard * 5) / F.ratio / 6.2831853f; indexTau = std::max (.004f, dec * .35f); ratio = F.ratio;
        fold = hard * hard; top = clamp ((500 + hz * 1.6f + hard * 7000 + h.shade * 1500) * F.bright, 220, sr * .45f); floorHz = clamp (hz * 1.05f, 90, 4000); v = 1; a = 0; attack = 1 - std::exp (-1 / (sr * mix (.0005f, .00022f, hard)));
        ph = 0; mph = 0; s1 = s2 = 0; n1 = n2 = 0; const float p = clamp (h.pan, -1, 1) * .7854f + .7854f; left = std::cos (p) * 1.4142f; right = std::sin (p) * 1.4142f;
        // Koerper
        for (int i = F.modes; i < 4; ++i) { c1[i] = c2[i] = g[i] = y1[i] = y2[i] = 0; } modes = F.modes; const float body = h.vel * even * (1 - froth * .97f) * mix (.75f, 1.25f, hard); for (int i = 0; i < modes; ++i)
        {
            float f = hz * lean * F.freq[i]; while (f > sr * .42f) f *= .5f; const float t = std::max (.004f, dec * F.ring[i]), r = std::exp (-1 / (os * t * .55f)), w = 6.2831853f * f / os; silent[i] = dec * F.ring[i] * .55f * 12; c1[i] = 2 * r * std::cos (w); c2[i] = -r * r; g[i] = F.gain[i] * body * std::sin (w); y1[i] = 0; y2[i] = 0;
        }
        // Anschlag: kurzer Stoss Rauschen durch ein Band
        click = F.click * (.15f + hard + h.snap * .6f) * h.vel * (1 - froth * .7f) * .85f; clickTau = .0026f + (h.fill == 3 ? .0030f : 0); { const float f = std::tan ((float) kPi * std::min (.24f, (1200 + hard * 3800) / os)); kg = f; kd = 1 / (1 + f * (f + 1.25f)); k1 = k2 = 0; }
        // Schaum
        noiseTau = std::max (.004f, (dec / std::sqrt (F.length) * .75f + .008f) * .45f); clap = h.fill == 2 && froth > .45f; const float nf = F.noiseHz * std::pow (2.0f, h.shade * 2.4f + (hard - .4f) * 1.2f); noiseHz = clamp (nf, 150, 14000); soft = h.fill == 4 && froth > .8f ? .006f : .0006f; ne = 0; setNoise (0);
        total = std::max (std::max (tone > 0 ? tau * 14 : 0.0f, hiss > 0 ? noiseTau * 8 + .05f : 0.0f), .03f); for (int i = 0; i < modes; ++i) total = std::max (total, dec * F.ring[i] * .55f * 7); can = h.can; fade = 1; bendEnv = indexEnv = clickEnv = noiseEnv = 1; auto per = [this] (float t) { return std::exp (-1.0 / ((double) sr * t)); }; bendFall = per (bendTau); indexFall = per (indexTau); clickFall = per (clickTau); noiseFall = per (noiseTau); out_ = (float) per (.0025f); bodyOn = 0; for (int i = 0; i < modes; ++i) bodyOn = std::max (bodyOn, silent[i]);
    }
    void choke() { if (fade > .999f) fade = .9985f; }                             // Stimme wird gebraucht: schnell und ohne Knacks weg

    // n Samples der normalen Abtastrate (hoechstens kBlock), viermal so viele hinein. lean: Verstimmung der Platine, 1 ist keine.
    // Ton, Rauschen und Koerper nacheinander, jeder in seiner Schleife. Was unter -100 dB ausgeklungen ist, wird nicht mehr gerechnet
    void run (float* L, float* R, int n, float lean)
    {
        float out[kBlock * kOver] {}, e[kBlock * kOver]; const float t0 = (float) age / sr; const int64_t first = age; age += n;
        if (tone > 0)
        {
            float v_ = v, a_ = a, p1 = ph, p2 = mph, z1 = s1, z2 = s2, amp = 0; double be = bendEnv, ie = indexEnv; const float base = hz * lean, slow = 1 / (sr * tau), step = 1 / os, dr = (1 + fold * 3.4f) * .25f, wet = std::min (1.0f, fold * 1.3f), dry = 1 - wet, warp = (float) kPi / os, most = (float) kPi * .24f; const F4 at = { 1, 2, 3, 4 };
            for (int j = 0; j < n; ++j)
            {
                v_ -= v_ * slow / (.6f + .95f * (1 - v_)); a_ += (v_ - a_) * attack; amp = tone * a_;
                const float bent = bendOct * (float) be, inc = base * (std::abs (bent) < 1.0e-6f ? 1.0f : std::exp2 (bent)) * step, ix = index * (.06f + .94f * (float) ie), minc = std::min (inc * ratio, .24f), G = tangent (std::min (most, (floorHz + (top - floorHz) * a_ * std::sqrt (a_)) * warp)), G2 = G + 1.05f, D = 1 / (1 + G * G2);
                be *= bendFall; ie *= indexFall; const F4 q = sine (p1 + inc * at + ix * sine (p2 + minc * at)), x = wet > 1.0e-4f ? dry * q + wet * sine (q * dr) : q; p1 += inc * kOver; p2 += minc * kOver; if (p1 > 1) p1 -= 1; if (p2 > 1) p2 -= 1;
                for (int i = 0; i < kOver; ++i) { const float hp = (x[i] - G2 * z1 - z2) * D, u = G * hp, bp = u + z1; z1 = u + bp; const float w = G * bp, lp = w + z2; z2 = w + lp; out[j * kOver + i] = lp * amp; }
            }
            v = v_; a = a_; ph = p1; mph = p2; s1 = z1; s2 = z2; bendEnv = be; indexEnv = ie; if (amp < 1.0e-5f && age > 1000) tone = 0;
        }
        // Stoss: regt den Koerper an und ist selbst als Klick zu hoeren. Dazu der Schaum
        const bool hit = t0 < .03f; if (hit) std::fill (e, e + n * kOver, 0.0f);
        if (hit || hiss > 0)
        {
            float amp = 0; const int kind = kFill[fill].noise; for (int j = 0; j < n; ++j)
            {
                const int64_t now = first + j; const float t = (float) now / sr; float* o = out + j * kOver;
                if (t < .03f) { const float burst = (float) clickEnv; clickEnv *= clickFall; for (int i = 0; i < kOver; ++i) { const float x = rng.wide() * burst * 2.2f, hp = (x - (kg + 1.25f) * k1 - k2) * kd, bp = kg * hp + k1; k1 = kg * hp + bp; const float lp = kg * bp + k2; k2 = kg * bp + lp; o[i] += bp * click; e[j * kOver + i] = now == 0 ? (i == 0 ? 1.5f : 0.0f) : lp * .03f; } }
                if (hiss <= 0) continue;
                float want; if (clap && t < .0345f) { const float u = std::fmod (t, .0115f); want = std::exp (-u / .0036f); } else if (clap) want = std::exp (-(t - .0345f) / noiseTau); else { want = (float) noiseEnv; noiseEnv *= noiseFall; if (t < soft * 20) want *= 1 - std::exp (-t / soft); }
                ne += (want - ne) * .35f; if (((now + 1) & 15) == 0 && t < .2f) setNoise (t); amp = ne * hiss;
                for (int i = 0; i < kOver; ++i) { const float x = rng.wide() * 1.6f, hp = (x - (ng + nq) * n1 - n2) * nd, bp = ng * hp + n1; n1 = ng * hp + bp; const float lp = ng * bp + n2; n2 = ng * bp + lp; o[i] += (kind == 0 ? lp : kind == 1 ? bp * nq : hp) * amp; }
            }
            if (hiss > 0 && amp < 1.0e-5f && t0 > .05f) hiss = 0;
        }
        if (t0 < bodyOn)
        {
            F4 q1 = y1, q2 = y2; for (int i = 0; i < n * kOver; ++i) { F4 y = c1 * q1 + c2 * q2; if (hit) y += g * e[i]; q2 = q1; q1 = y; out[i] += (y[0] + y[1]) + (y[2] + y[3]); } y1 = q1; y2 = q2;
        }
        if (fade < 1) for (int j = 0; j < n; ++j) { level *= out_; if (level < .0004f) { on = false; level = 0; } for (int i = 0; i < kOver; ++i) out[j * kOver + i] *= level; }
        const float gl = (fade < 1 ? 1 : level) * left, gr = (fade < 1 ? 1 : level) * right; for (int i = 0; i < n * kOver; ++i) { L[i] += out[i] * gl; R[i] += out[i] * gr; }
        const float t = (float) age / sr; if (t > total || (tone <= 0 && hiss <= 0 && t > bodyOn && t > .03f)) choke();
    }
    bool on = false; int can = 0; int64_t age = 0; float loudness() const { return level * (tone * v + hiss * ne + .02f); }
private:
    void setNoise (float t) { const float f = noiseHz * std::exp2 (-bend * .8f * std::exp (-t / .018f)); ng = std::tan ((float) kPi * std::min (.24f, f / os)); nq = 1 / kFill[fill].noiseQ; nd = 1 / (1 + ng * (ng + nq)); }
    double bendEnv = 1, bendFall = 1, indexEnv = 1, indexFall = 1, clickEnv = 1, clickFall = 1, noiseEnv = 1, noiseFall = 1;
    Rng rng; int fill = 0, modes = 0; bool clap = false; float sr = 48000, os = 192000, level = 1, fade = 1, bend = 0, tau = .1f, hz = 100, tone = 0, hiss = 0, bendOct = 0, bendTau = .02f, index = 0, indexTau = .1f, ratio = 1, fold = 0, top = 2000, floorHz = 100, v = 0, a = 0, attack = .1f, ph = 0, mph = 0, s1 = 0, s2 = 0, left = 1, right = 1, click = 0, clickTau = .003f, kg = 0, kd = 1, k1 = 0, k2 = 0, noiseTau = .1f, noiseHz = 1000, soft = .001f, ne = 0, ng = 0, nq = 1, nd = 1, n1 = 0, n2 = 0, total = 1, silent[4] {}, bodyOn = 0, out_ = 0; alignas (16) F4 c1 {}, c2 {}, g {}, y1 {}, y2 {};   // ohne alignas stuerzt die Windows-Fassung beim Oeffnen ab, je nachdem, wo die Stimmen im Speicher liegen
};

//==============================================================================
// ROOM: Scheune. Fruehe Reflexionen, dann acht Leitungen ueber eine Hadamard-Matrix
class Room
{
public:
    void prepare (double rate)
    {
        sr = rate; const double ms[8] = { 23.3, 29.9, 34.7, 41.1, 46.3, 53.9, 61.7, 70.3 }; for (int i = 0; i < 8; ++i) { line[i].assign ((size_t) std::max (8.0, ms[i] * rate / 1000), 0); pos[i] = 0; lp[i] = 0; feed[i] = (float) std::pow (10.0, -3.0 * ms[i] / 1000 / 1.35); }
        early.assign ((size_t) (.06 * rate), 0); ep = 0; damp = (float) std::exp (-2 * kPi * 4300 / rate); low = (float) (1 - std::exp (-2 * kPi * 170 / rate)); hl = hr = 0; const double tap[2][4] = { { 7.1, 13.7, 22.3, 37.9 }, { 8.9, 16.1, 26.7, 41.3 } }; for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) taps[c][i] = (int) (tap[c][i] * rate / 1000);
    }
    void clear() { for (int i = 0; i < 8; ++i) { std::fill (line[i].begin(), line[i].end(), 0.0f); lp[i] = 0; } std::fill (early.begin(), early.end(), 0.0f); hl = hr = 0; }
    void run (float inL, float inR, float& outL, float& outR)
    {
        const float in = (inL + inR) * .5f; const int n = (int) early.size(); early[(size_t) ep] = in; float e[2] {}; static const float g[4] = { .62f, -.48f, .37f, -.26f }; for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) { int q = ep - taps[c][i]; if (q < 0) q += n; e[c] += g[i] * early[(size_t) q]; } if (++ep >= n) ep = 0;
        float x[8]; for (int i = 0; i < 8; ++i) { const float o = line[i][(size_t) pos[i]]; lp[i] = o + (lp[i] - o) * damp; x[i] = lp[i] * feed[i]; }
        const float l = x[0] - x[2] + x[4] - x[6], r = x[1] - x[3] + x[5] - x[7]; for (int s = 1; s < 8; s <<= 1) for (int i = 0; i < 8; ++i) if (! (i & s)) { const float p = x[i], q = x[i | s]; x[i] = p + q; x[i | s] = p - q; }
        for (int i = 0; i < 8; ++i) { line[i][(size_t) pos[i]] = x[i] * .35355339f + (i & 1 ? e[1] * .5f + inR * .25f : e[0] * .5f + inL * .25f) + 1e-18f; if (++pos[i] >= (int) line[i].size()) pos[i] = 0; }
        const float L = e[0] * .8f + l * .62f, R = e[1] * .8f + r * .62f; hl += (L - hl) * low; hr += (R - hr) * low; outL = L - hl; outR = R - hr;
    }
private:
    double sr = 48000; std::vector<float> line[8], early; int pos[8] {}, ep = 0, taps[2][4] {}; float lp[8] {}, feed[8] {}, damp = 0, low = 0, hl = 0, hr = 0;
};

//==============================================================================
constexpr float kTrim = .7079458f;   // 3 dB leiser, ganz am Ausgang hinter allem anderen: Regel "Gleicher Pegel" in OFFEN.md. Der Klang bleibt gleich
// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave bei 25 Hz. Nimmt ANALOG, BARN FIND und NOISE das Rumpeln, den Drums nichts.
// Laeuft nur mit, wenn die Platine etwas tut. CLEAN ohne NOISE bleibt Bit fuer Bit gleich
struct LowCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (kPi * 25 / sr); fade = (float) (1 / (.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; } constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j) { mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade); for (int c = 0; c < (r ? 2 : 1); ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; } }
    }
};
struct Bus { float punch = .3f, room = .2f, level = 1; };

class Engine
{
public:
    void prepare (double r) { rate = r; for (auto& c : strip) c.reset(); room.prepare (r); for (auto& v : voices) v.on = false; charge.fill (0); lean.fill (1); quiet = 1 << 30; smooth = {}; fresh = true; peak[0] = peak[1] = 0; }
    void strike (const Hit& h)
    {
        Voice* best = &voices[0]; float low = 1e9f; for (auto& v : voices) { if (! v.on) { best = &v; break; } const float l = v.loudness(); if (l < low) { low = l; best = &v; } }
        auto& c = charge[(size_t) h.can]; best->start (h, rate, c, lean[(size_t) h.can]); quiet = 0; c += (1 - c) * .4f * h.vel; int count = 0; for (auto& v : voices) count += v.on; if (count > kVoices - 5) { Voice* old = nullptr; float q = 1e9f; for (auto& v : voices) if (v.on && &v != best && v.loudness() < q) { q = v.loudness(); old = &v; } if (old) old->choke(); }
    }
    // aux: je Kanne ein eigener Ausgang oder nullptr. Wer einen hat, fehlt im Hauptausgang, der ROOM bleibt dort
    void run (float* L, float* R, int n, const Bus& want, float* const (*aux)[2] = nullptr)
    {
        if (fresh) { smooth = want; fresh = false; } const float k = 1 - (float) std::exp (-1 / (.012 * rate)), cool = (float) std::exp (-1 / (.38 * rate));
        // Drei Sekunden nach dem letzten Ton ist auch der Raum leer: bis zum naechsten Schlag gibt es nichts zu rechnen
        bool any = false; for (auto& v : voices) any |= v.on; if (any) quiet = 0; else if (quiet > (int) (3 * rate)) { if (quiet < 1 << 30) { quiet = 1 << 30; for (auto& s : strip) s.reset(); room.clear(); charge.fill (0); } smooth = want; std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f); if (aux) for (int c = 0; c < kCans; ++c) for (int s = 0; s < 2; ++s) if (aux[c][s]) std::fill (aux[c][s], aux[c][s] + n, 0.0f); return; } else quiet += n;
        for (int from = 0; from < n; from += kBlock) { const int m = std::min (kBlock, n - from); float x[kCans + 1][2][kBlock * kOver]; const int used = aux ? kCans + 1 : 1; for (int q = 0; q < used; ++q) for (auto& c : x[q]) std::fill (c, c + m * kOver, 0.0f);
        for (auto& v : voices) if (v.on) { const int q = aux && aux[v.can][0] ? v.can + 1 : 0; v.run (x[q][0], x[q][1], m, lean[(size_t) v.can]); }
        for (int j = 0; j < m; ++j)
        {
            const int i = from + j; smooth.punch += (want.punch - smooth.punch) * k; smooth.room += (want.room - smooth.room) * k; smooth.level += (want.level - smooth.level) * k; for (auto& c : charge) c *= cool;
            const float p = smooth.punch * smooth.punch, in = .85f + p * 5.2f, bias = .10f * std::min (1.0f, p * 2), base = std::tanh (bias), back = .74f / (1 + p * 1.75f); float y[2], send[2]; for (int c = 0; c < 2; ++c) send[c] = y[c] = strip[0].run (x[0][c] + j * kOver, c, in, bias, base, back);
            if (aux) for (int k = 0; k < kCans; ++k) if (aux[k][0]) for (int c = 0; c < 2; ++c) { const float s = strip[(size_t) k + 1].run (x[k + 1][c] + j * kOver, c, in, bias, base, back); send[c] += s; aux[k][c][i] = limit (s * smooth.level); }
            float rl, rr; room.run (send[0], send[1], rl, rr); const float wet = smooth.room * (.35f + smooth.room * .9f); y[0] = (y[0] + rl * wet) * smooth.level; y[1] = (y[1] + rr * wet) * smooth.level;
            for (int c = 0; c < 2; ++c) y[c] = limit (y[c]); L[i] = y[0]; R[i] = y[1];
        } }
    }
    std::array<float, kCans> lean { 1, 1, 1, 1, 1 };   // Verstimmung je Kanne, setzt die Platine
    std::atomic<float> peak[2] { { 0 }, { 0 } };
private:
    static float limit (float s) { const float m = std::abs (s); return m > .8f ? std::copysign (.8f + .19f * std::tanh ((m - .8f) / .19f), s) : s; }
    // PUNCH: weiche Roehre mit etwas Schieflage, laute Stellen werden dicht statt laut. Danach zurueck auf die normale Abtastrate
    struct Strip
    {
        Half<4> a[2]; Half<8> b[2]; float dc[2] {}; void reset() { for (int c = 0; c < 2; ++c) { a[c].design (.12); b[c].design (.035); dc[c] = 0; } }
        float run (float* x, int c, float in, float bias, float base, float back) { for (int i = 0; i < kOver; ++i) x[i] = (std::tanh (x[i] * in + bias) - base) * back; const float u = a[c].down (x[0], x[1]), w = a[c].down (x[2], x[3]), y = b[c].down (u, w); dc[c] += (y - dc[c]) * .0006f; return y - dc[c]; }
    };
    std::array<Strip, kCans + 1> strip;
    double rate = 48000; std::array<Voice, kVoices> voices; std::array<float, kCans> charge {}; Room room; Bus smooth; bool fresh = true; int quiet = 1 << 30;
};
} // namespace cowa
