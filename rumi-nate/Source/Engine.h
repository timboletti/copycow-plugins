// RUMI-NATE: Klang. Vier Maegen = vier Raeume, danach sieben Extras im Hall, zum Schluss Mischung mit dem Original.
// Rechnen ohne Speicheranforderung. Ereignisse sitzen samplegenau am Songtakt.
#pragma once
#include "CowDsp.h"
#include "hoodsound.h"

namespace rumi {

enum Room { Rumen, Reticulum, Omasum, Abomasum, kRooms };
enum Knob { Gulp, Belly, Digest, Gas, Mood, Chew, Burp, Moo, Flick, Hiccup, Herd, Night, LowCut, HighCut, Level, kKnobs };
inline const char* const kRoomNames[kRooms] = { "RUMEN", "RETICULUM", "OMASUM", "ABOMASUM" };
inline const char* const kRoomKinds[kRooms] = { "DEEP SPACE", "SPRING", "PLATE", "70S DIGITAL" };
inline const char* const kKnobNames[kKnobs] = { "DRY/WET", "BELLY", "DIGEST", "GAS", "MOOD", "CHEW", "BURP", "MOO", "TAIL FLICK", "HICCUP", "HERD", "NIGHT", "LOW CUT", "HIGH CUT", "LEVEL" };

struct Settings { std::array<float, kKnobs> v {}; int room = 0; bool hold = false, tip = false, on = true; int hood = 0; float noise = 0; };   // hood, noise: Platine unter der Plakette
struct Clock { double beat = 0, bpm = 120; };

inline double decaySeconds (float digest, int room) { static const double k[] = { 1.7, 0.7, 1.0, 1.0 }; return 0.4 * std::pow (60.0, (double) digest) * k[room]; }
// Schnitte nur im Hall. LOW CUT ganz links und HIGH CUT ganz rechts sind aus
inline double lowCutHz (double v) { return 20 * std::pow (50.0, v); }
inline double highCutHz (double v) { return 1000 * std::pow (20.0, v); }
// LEVEL fuer die Summe: Mitte 0 dB, links bis -24, rechts bis +12
inline double levelDb (double v) { return v < 0.5 ? (v - 0.5) * 48 : (v - 0.5) * 24; }
inline double sizeFactor (float belly) { return 0.35 * std::pow (4.6, (double) belly); }
inline double sizeMetres (float belly) { return 3 * std::pow (30.0, (double) belly); }

//==============================================================================
struct Ring
{
    std::vector<float> b; int mask = 0, w = 0;
    void prepare (int longest) { int n = 16; while (n < longest + 8) n <<= 1; b.assign ((size_t) n, 0.0f); mask = n - 1; w = 0; }
    void clear() { std::fill (b.begin(), b.end(), 0.0f); }
    void put (float x) { b[(size_t) w] = x; w = (w + 1) & mask; }
    float at (int d) const { return b[(size_t) ((w - d) & mask)]; }                       // 1 = zuletzt geschrieben
    float linear (double d) const { const int i = (int) d; const float f = (float) (d - i); return at (i) + (at (i + 1) - at (i)) * f; }
    float cubic (double d) const                                                         // d >= 2. Ganzzahlig: exakt
    {
        const int i = (int) d; const float f = (float) (d - i); if (f == 0.0f) return at (i);
        const float a = at (i - 1), y = at (i), c = at (i + 1), e = at (i + 2), c1 = 0.5f * (c - a), c2 = a - 2.5f * y + 2 * c - 0.5f * e, c3 = 0.5f * (e - a) + 1.5f * (y - c); return ((c3 * f + c2) * f + c1) * f + y;
    }
};
struct Allpass
{
    Ring r; int n = 1; void prepare (double samples) { n = juce::jmax (1, (int) std::lround (samples)); r.prepare (n); }
    float tick (float x, float g) { const float d = r.at (n), v = x + g * d; r.put (v); return d - g * v; }
};
struct Glide { double v = 0, c = 1; void set (double seconds, double sr) { c = 1 - std::exp (-1 / (seconds * sr)); } double to (double target) { v += (target - v) * c; return v; } };

//==============================================================================
// Ein Magen. Drei Raeume sind ein Netz aus 8 oder 16 Leitungen (Hadamard-Rueckkopplung, Allpass in jeder Leitung),
// der Netzmagen besteht aus acht Federn mit eigenem Umlauf.
class Tank
{
public:
    int room = 0; double fade = 0, fadeTo = 0, fadeStep = 0;                              // Ausklang beim Umschalten
    void prepare (double sampleRate)
    {
        sr = sampleRate; for (int i = 0; i < 16; ++i) line[i].prepare ((int) (0.4 * sr)); for (int c = 0; c < 2; ++c) { pre[c].prepare ((int) (0.1 * sr)); early[c].prepare ((int) (0.25 * sr)); }
        for (int r = 0; r < kRooms; ++r) { for (int i = 0; i < 16; ++i) loop[r][i].prepare (spec (r).loop[i] * 0.001 * sr); for (int c = 0; c < 2; ++c) for (int i = 0; i < 4; ++i) diff[r][c][i].prepare (spec (r).diff[i] * (c ? 1.083 : 1.0) * 0.001 * sr); }
        for (int s = 0; s < 8; ++s) for (int i = 0; i < 4; ++i) coil[s][i].prepare (std::array<double, 4> { 3.1, 4.7, 6.9, 9.7 }[(size_t) i] * (1 + 0.047 * s) * 0.001 * sr);
        start (0);
    }
    void start (int newRoom)                                                             // leer beginnen
    {
        room = newRoom; for (auto& w : was) w = {}; for (auto& l : line) l.clear(); for (auto& c : pre) c.clear(); for (auto& c : early) c.clear(); for (auto& l : loop[room]) l.r.clear(); for (auto& c : diff[room]) for (auto& a : c) a.r.clear(); if (room == Reticulum) for (auto& c : coil) for (auto& a : c) a.r.clear();
        lp.fill (0); lo.fill (0); fresh = true; held = false; sweep = pull = 0; quant = 0; for (int c = 0; c < 2; ++c) { cut[c] = cow::Svf(); top[c] = cow::Svf(); in1[c] = in2[c] = cow::Lowpass1(); } for (int i = 0; i < 16; ++i) { cosine[i] = std::cos (i * 2.4); sine[i] = std::sin (i * 2.4); swingI[i] = 0; }
    }
    static int lines (int r) { return r == Abomasum ? 8 : r == Reticulum ? 8 : 16; }

    // Einmal je Teilstueck
    void update (const Settings& s, int n)
    {
        const auto& q = spec (room); const int N = lines (room); const double size = sizeFactor (s.v[Belly]), rt = decaySeconds (s.v[Digest], room), gas = s.v[Gas], mood = s.v[Mood], ease = fresh ? 1 : 1 - std::exp (-n / (0.02 * sr));
        const double hiRatio = juce::jmap (std::pow (mood, 0.8), q.hiLow, q.hiHigh), fc = juce::jlimit (400.0, 0.42 * sr, q.damp * std::pow (2.0, (mood - 0.5) * 3)); shelf = (float) cow::Shelf::coef (fc, sr); low = (float) cow::Shelf::coef (220, sr); double loss = 0;
        for (int i = 0; i < N; ++i)
        {
            const double want = juce::jmin (0.38 * sr, q.time[i] * 0.001 * sr * size); if (! s.hold) { length[i] = want; if (fresh) len[i] = want; } else if (! held) length[i] = std::round (len[i]);
            const double total = (len[i] + (room == Reticulum ? 0.0244 * (1 + 0.047 * i) * sr : loop[room][i].n)) / sr; const bool changed = total != was[i].total || rt != was[i].rt || hiRatio != was[i].hi;   // nur neu rechnen, wenn sich etwas bewegt hat
            if (changed) was[i] = { total, rt, hiRatio, std::pow (10.0, -3 * total / rt), std::pow (10.0, -3 * total * (1 / (rt * hiRatio) - 1 / rt)), std::pow (10.0, -3 * total * (1 / (rt * q.bass) - 1 / rt)) }; const double g = was[i].g, h = was[i].h, b = was[i].b; loss += 1 - g * g;
            gain[i] += ((s.hold ? 1 : g) - gain[i]) * ease; high[i] += ((s.hold ? 1 : h) - high[i]) * ease; bass[i] += ((s.hold ? 1 : juce::jmin (b, 0.9999 / g)) - bass[i]) * ease; if (s.hold && std::abs (gain[i] - 1) < 1.0e-4) gain[i] = high[i] = bass[i] = 1;
            const double rate = q.rate * (0.6 + 0.8 * std::fmod (i * 0.618, 1.0)) * 2 * cow::pi / sr; turnC[i] = std::cos (rate); turnS[i] = std::sin (rate);
        }
        depth = s.hold ? 0 : juce::jmin (size * 6.0, 1.0) * q.depth * (0.12 + 0.88 * gas * gas) * 0.001 * sr; if (fresh) swing = depth;
        const double k = std::sqrt (juce::jmax (1.0e-5, loss / N)); feed += ((s.hold ? 0 : q.trim * std::pow (k, 0.82)) - feed) * (s.hold ? 1 - std::exp (-n / (0.006 * sr)) : ease);
        diffusion = (float) (0.22 + 0.52 * std::pow (gas, 0.7)); inner = (float) (0.15 + 0.45 * std::pow (gas, 0.7)); preLen = juce::jmax (1, (int) (q.pre * std::sqrt (size) * 0.001 * sr)); earlyGain = (float) q.early; for (int i = 0; i < 8; ++i) tap[i] = juce::jmax (1, (int) (q.earlyTime[i] * juce::jmin (1.5, size) * 0.001 * sr));
        const double cutHz = q.cut; cutC.set (cutHz, sr, 0.707); topC.set (juce::jlimit (900.0, 0.45 * sr, q.top * std::pow (2.0, (mood - 0.5) * 2.4)), sr, 0.65); held = s.hold; fresh = false; inC = cow::Shelf::coef (9500, sr);
    }
    void hit() { sweep = 1; }

    void tick (float l, float r, float& outL, float& outR)
    {
        float x[2] = { l * (float) feed, r * (float) feed };
        for (int c = 0; c < 2; ++c)
        {
            if (room == Abomasum)   // Wandler der 70er: Bandgrenze und grobe Stufen, die dem Pegel folgen
            {
                x[c] = (float) in2[c].tick (in1[c].tick (x[c], inC), inC); quant = juce::jmax ((double) std::abs (x[c]), quant * 0.9995); const float step = (float) (quant / 220 + 1.0e-7); x[c] = step * std::floor (x[c] / step + 0.5f);
            }
            early[c].put (x[c]); pre[c].put (x[c]); x[c] = pre[c].at (preLen); if (room != Reticulum) for (auto& a : diff[room][c]) x[c] = a.tick (x[c], diffusion);
        }
        float y[2]; const float direct = (float) (spec (room).direct * (1 - (double) (gain[0] * gain[0]) * 0.3)) * 0.5f; if (room == Reticulum) springs (x, y); else if (room == Abomasum) net<8> (x, y); else net<16> (x, y);
        y[0] += x[0] * direct; y[1] += x[1] * direct;   // der verwischte Anfang, bis das Netz dicht ist
        if (earlyGain > 0) for (int c = 0; c < 2; ++c) { float e = 0; static const float a[8] = { 1, -0.86f, 0.77f, 0.66f, -0.6f, 0.52f, -0.44f, 0.38f }; for (int i = 0; i < 8; ++i) e += a[i] * early[(c + i) & 1].at (juce::jmax (1, tap[i] + (c ? 1 : -1) * (tap[i] >> 5))); y[c] += e * earlyGain; }
        for (int c = 0; c < 2; ++c) { double a, b, h, t; cut[c].tick (y[c], cutC, a, b, h); top[c].tick (h, topC, t, a, b); y[c] = (float) t; }
        if (fade != fadeTo) { fade += fadeStep; if ((fadeStep > 0) == (fade > fadeTo)) fade = fadeTo; } const float f = (float) (fade * fade * (3 - 2 * fade)); outL = y[0] * f; outR = y[1] * f;
    }
    void fadeIn (double seconds) { fadeTo = 1; fadeStep = 1 / (seconds * sr); } void fadeOut (double seconds) { fadeTo = 0; fadeStep = -1 / (seconds * sr); }

private:
    struct Spec { double time[16], loop[16], diff[4], pre, early, earlyTime[8], damp, hiLow, hiHigh, bass, rate, depth, cut, top, trim, direct; };
    static const Spec& spec (int r)
    {
        static const Spec s[kRooms] = {
         { { 61.3, 68.9, 74.7, 83.1, 89.9, 97.3, 104.9, 113.7, 121.1, 130.3, 139.7, 149.9, 161.3, 173.9, 187.1, 201.7 }, { 11.3, 12.7, 13.9, 15.1, 16.7, 17.9, 19.3, 20.9, 12.1, 13.3, 14.7, 16.1, 17.3, 18.7, 20.3, 22.1 }, { 5.3, 12.7, 27.1, 49.9 },
           22, 0.05, { 19, 31, 43, 59, 71, 89, 107, 127 }, 4200, 0.10, 0.75, 1.25, 0.21, 2.6, 38, 11000, 1.75, 0.5 },
         { { 33.1, 38.3, 42.9, 47.7, 52.3, 36.1, 40.7, 57.1 }, { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 1, 1, 1, 1 }, 3, 0, { 1, 1, 1, 1, 1, 1, 1, 1 }, 3400, 0.22, 0.8, 0.55, 5.1, 0.34, 150, 5200, 1.0, 0 },
         { { 23.3, 26.9, 30.1, 33.7, 37.3, 40.9, 44.3, 47.9, 51.7, 55.3, 59.1, 62.9, 67.3, 71.9, 76.7, 81.1 }, { 5.3, 5.9, 6.7, 7.3, 7.9, 8.9, 9.7, 10.3, 6.1, 7.1, 8.3, 9.1, 10.9, 11.5, 12.1, 13.1 }, { 1.9, 3.7, 6.1, 9.7 },
           1, 0, { 1, 1, 1, 1, 1, 1, 1, 1 }, 9000, 0.16, 0.9, 0.85, 0.57, 0.85, 95, 15000, 2.05, 0.7 },
         { { 37.1, 43.3, 49.7, 56.9, 64.1, 73.3, 83.9, 96.7 }, { 5.3, 6.1, 7.3, 8.3, 9.1, 10.1, 11.3, 12.1, 1, 1, 1, 1, 1, 1, 1, 1 }, { 4.7, 7.9, 12.1, 18.7 },
           17, 0.30, { 11, 19, 27, 38, 47, 58, 69, 83 }, 5200, 0.14, 0.7, 1.15, 0.83, 1.5, 55, 7400, 1.15, 0.25 } };
        return s[r];
    }
    double move (int i) { swingI[i] += (swing - swingI[i]) * 0.0006; const double c = cosine[i] * turnC[i] - sine[i] * turnS[i], s = cosine[i] * turnS[i] + sine[i] * turnC[i], e = 1.5 - 0.5 * (c * c + s * s); cosine[i] = c * e; sine[i] = s * e; return s; }
    double reach (int i, double extra)                                                    // aktuelle Laenge, bei HOLD ganzzahlig und damit verlustfrei
    {
        len[i] += (length[i] - len[i]) * glide; const double m = move (i);
        if (held) { if (std::abs (length[i] - len[i]) < 0.01) len[i] = length[i]; swingI[i] *= 0.9992; if (swingI[i] < 0.004) swingI[i] = 0; }
        return juce::jmax (3.0, len[i] + swingI[i] * (1 + m) + extra);
    }
    template <int N> void net (const float* x, float* y)
    {
        // In Schritten ueber alle Leitungen statt Leitung fuer Leitung: dieselben Rechnungen, aber der Prozessor schafft mehrere auf einmal
        float v[N], a[N], p0[N], p1[N], p2[N], p3[N], fr[N]; double at[N]; y[0] = y[1] = 0; swing = depth; glide = 1 / (0.11 * sr); const float in = N == 8 ? 0.5f : 0.3536f, out = N == 8 ? 0.3536f : 0.25f;
        if (held) for (int i = 0; i < N; ++i) at[i] = reach (i, 0);
        else
        {
            const double sw = swing, gl = glide; double turned[N]; for (int i = 0; i < N; ++i) { swingI[i] += (sw - swingI[i]) * 0.0006; const double c = cosine[i] * turnC[i] - sine[i] * turnS[i], s = cosine[i] * turnS[i] + sine[i] * turnC[i], e = 1.5 - 0.5 * (c * c + s * s); cosine[i] = c * e; sine[i] = s * e; turned[i] = s; }
            for (int i = 0; i < N; ++i) { len[i] += (length[i] - len[i]) * gl; at[i] = juce::jmax (3.0, len[i] + swingI[i] * (1 + turned[i])); }
        }
        for (int i = 0; i < N; ++i) { const auto& r = line[i]; const int k = (int) at[i], q = r.w - k; const float* m = r.b.data(); fr[i] = (float) (at[i] - k); p0[i] = m[(size_t) ((q + 1) & r.mask)]; p1[i] = m[(size_t) (q & r.mask)]; p2[i] = m[(size_t) ((q - 1) & r.mask)]; p3[i] = m[(size_t) ((q - 2) & r.mask)]; }
        for (int i = 0; i < N; ++i) { const float c1 = 0.5f * (p2[i] - p0[i]), c2 = p0[i] - 2.5f * p1[i] + 2 * p2[i] - 0.5f * p3[i], c3 = 0.5f * (p3[i] - p0[i]) + 1.5f * (p1[i] - p2[i]); a[i] = ((c3 * fr[i] + c2) * fr[i] + c1) * fr[i] + p1[i]; }
        static const float pl[16] = { 1, 1, -1, 1, -1, -1, 1, -1, 1, -1, -1, 1, 1, 1, -1, -1 }, pr[16] = { 1, -1, 1, 1, 1, -1, -1, -1, -1, 1, 1, 1, -1, 1, 1, -1 }; for (int i = 0; i < N; ++i) { y[0] += a[i] * pl[i]; y[1] += a[i] * pr[i]; }
        { const float sh = shelf, lw = low; for (int i = 0; i < N; ++i) { float z = a[i]; lp[(size_t) i] += (z - lp[(size_t) i]) * sh; z = lp[(size_t) i] + (float) high[i] * (z - lp[(size_t) i]); lo[(size_t) i] += (z - lo[(size_t) i]) * lw; z += ((float) bass[i] - 1) * lo[(size_t) i]; a[i] = z * (float) gain[i]; } }
        for (int i = 0; i < N; ++i) v[i] = loop[room][i].tick (a[i], inner);
        if constexpr (N == 16)   // derselbe Weg in derselben Reihenfolge, als 4 x 4 gelegt, damit je vier auf einmal gehen
        {
            float t[4][4], z[4][4]; for (int i = 0; i < 16; ++i) t[i & 3][i >> 2] = v[i];
            for (int k = 0; k < 4; ++k) { const float a0 = t[0][k] + t[1][k], a1 = t[0][k] - t[1][k], a2 = t[2][k] + t[3][k], a3 = t[2][k] - t[3][k]; t[0][k] = a0 + a2; t[2][k] = a0 - a2; t[1][k] = a1 + a3; t[3][k] = a1 - a3; }
            for (int i = 0; i < 16; ++i) z[i >> 2][i & 3] = t[i & 3][i >> 2];
            for (int k = 0; k < 4; ++k) { const float a0 = z[0][k] + z[1][k], a1 = z[0][k] - z[1][k], a2 = z[2][k] + z[3][k], a3 = z[2][k] - z[3][k]; z[0][k] = a0 + a2; z[2][k] = a0 - a2; z[1][k] = a1 + a3; z[3][k] = a1 - a3; }
            for (int i = 0; i < 16; ++i) v[i] = z[i >> 2][i & 3];
        }
        else for (int h = 1; h < N; h <<= 1) for (int i = 0; i < N; i += h * 2) for (int j = i; j < i + h; ++j) { const float a = v[j], b = v[j + h]; v[j] = a + b; v[j + h] = a - b; }
        const float norm = N == 8 ? 0.35355339f : 0.25f; for (int i = 0; i < N; ++i) line[i].put (v[i] * norm + x[i & 1] * ((i >> 1) & 1 ? -in : in)); y[0] *= out; y[1] *= out;
    }
    // Feder: kurzer Umlauf mit vier Allpaessen. Ein Anschlag zieht sie auseinander, dadurch das Boing
    void springs (const float* x, float* y)
    {
        y[0] = y[1] = 0; swing = depth; glide = 1 / (0.05 * sr); sweep *= sweepC(); pull += ((held ? 0 : sweep * 0.0052 * sr) - pull) * 0.006 * 48000 / sr;
        for (int i = 0; i < 8; ++i)
        {
            float a = line[i].cubic (reach (i, pull * (1 + 0.13 * i))); const int c = i & 1; y[c] += a * (i & 4 ? -0.44f : 0.44f); y[1 - c] += a * (i & 2 ? -0.11f : 0.11f);
            lp[i] += (a - lp[i]) * shelf; a = lp[i] + (float) high[i] * (a - lp[i]); lo[i] += (a - lo[i]) * low; a += ((float) bass[i] - 1) * lo[i]; a *= (float) gain[i];
            const float k = 0.35f + 0.6f * inner; for (auto& p : coil[i]) a = p.tick (a, i & 2 ? -k : k); line[i].put (a + (x[c] * 0.8f + x[1 - c] * 0.2f) * (i & 2 ? -0.7f : 0.7f));
        }
    }
    struct Was { double total = -1, rt = 0, hi = 0, g = 0, h = 0, b = 0; } was[16];
    double pull = 0; double sweepC() const { return 1 - 1 / (0.055 * sr); }
    double sr = 44100, len[16] {}, length[16] {}, gain[16] {}, high[16] {}, bass[16] {}, cosine[16] {}, sine[16] {}, turnC[16] {}, turnS[16] {}, swingI[16] {}, depth = 0, swing = 0, glide = 0.001, feed = 0, sweep = 0, quant = 0, inC = 0.5; 
    float shelf = 0.5f, low = 0.02f, diffusion = 0.5f, inner = 0.4f, earlyGain = 0; int preLen = 1, tap[8] {}; bool fresh = true, held = false;
    Ring line[16], pre[2], early[2]; Allpass loop[kRooms][16], diff[kRooms][2][4], coil[8][4]; std::array<float, 16> lp {}, lo {}; cow::Svf cut[2], top[2]; cow::Coef cutC, topC; cow::Lowpass1 in1[2], in2[2];
};

//==============================================================================
// Sanfter Tiefschnitt hinter der Platine, 25 Hz mit 12 dB je Oktave. Laeuft nur mit, wenn sie etwas tut, und blendet weich ein. Vorlage: HAY-HAT
struct SubCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (cow::pi * 25 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j) { mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade); for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; } }
    }
};

class Engine
{
public:
    void prepare (double sampleRate)
    {
        sr = sampleRate; hood.prepare (sr); subCut.prepare (sr); for (auto& t : tank) t.prepare (sr); for (int c = 0; c < 2; ++c) { herd[c].prepare ((int) (0.06 * sr)); chew[c].prepare ((int) (3.2 * sr)); hic[c].prepare ((int) (2.5 * sr)); night[c].prepare ((int) (8.2 * sr)); burp[c].prepare ((int) (0.8 * sr)); tipR[c].prepare ((int) (0.7 * sr)); dc[c] = 0; dcIn[c] = 0; chewLow[c] = cow::Lowpass1(); burpLow[c] = cow::Svf(); for (auto& f : vowel[c]) f = cow::Svf(); }
        for (auto& g : am) g.set (0.006, sr); dry.set (0.008, sr); wet.set (0.008, sr); gain.set (0.008, sr); active = 0; tank[0].fade = 0; tank[1].fade = tank[1].fadeTo = 0; first = true; cutWas[0] = cutWas[1] = -1; free = 0; lastStep = -1; segLast = 0; segPos = 0; lastSeg = -1; burpPos = -1; tipPos = -1; hicPos = -1; flickPos = 1.0e9; envIn = envSlow = 0; armed = false; quiet = 0; wasTip = false; wasHold = false; sinceHit = 1.0e9; chewLen = chewOld = 0; chewMix = 1; tapPos = 0; for (auto& c : cutF) for (auto& f : c) f = cow::Svf(); levelS = 0; outS = 0; inS = 0; for (int i = 0; i < 4; ++i) herdPhase[i] = i * 1.7;
        burpC.set (2400, sr, 0.9); chewC = cow::Shelf::coef (1500, sr);
    }
    // position: Songposition in Vierteln am Anfang des Stuecks. Steht der Song, laeuft eine eigene Uhr im Tempo weiter
    void process (float* l, float* r, int n, const Settings& s, bool playing, Clock clock)
    {
        jassert (n <= (int) wetL.size());
        const double inc = clock.bpm / 60 / sr, spb = 60 * sr / clock.bpm; double beat = playing ? clock.beat : free; free = beat + n * inc; const auto& v = s.v;
        // Magen wechseln: der alte klingt aus, der neue beginnt leer
        if (first) { tank[active].start (s.room); tank[active].fade = tank[active].fadeTo = 1; for (int i = 0; i < kKnobs; ++i) am[i].v = amount (s, i); mixTargets (s); dry.v = dryTo; wet.v = wetTo; gain.v = gainTo; first = false; }
        else if (s.room != tank[active].room && ! s.hold)
        {
            auto& other = tank[1 - active]; if (other.fade > 0) { if (other.fadeStep > -1 / (0.02 * sr)) other.fadeOut (0.012); }
            else { tank[active].fadeOut (juce::jlimit (0.25, 1.4, decaySeconds (v[Digest], tank[active].room) * 0.35)); other.start (s.room); other.fade = 0; other.fadeIn (0.01); active = 1 - active; }
        }
        auto t = s; t.room = tank[active].room; tank[active].update (t, n); auto& old = tank[1 - active]; if (old.fade > 0) { auto o = s; o.room = old.room; o.hold = false; old.update (o, n); } mixTargets (s);
        if (s.tip && ! wasTip && tipPos < 0) { tipPos = 0; tipCount.fetch_add (1); } wasTip = s.tip; if (wasHold && ! s.hold && v[Burp] > 0.01f) startBurp(); wasHold = s.hold;
        // CHEW: der Notenwert, der 1,4 Sekunden am naechsten kommt
        double chewBeats = 1, best = 1.0e9; for (double b : { 0.5, 0.75, 1.0, 1.5, 2.0, 3.0, 4.0, 6.0, 8.0 }) if (const double d = std::abs (std::log (b * 60 / clock.bpm / 1.4)); d < best) { best = d; chewBeats = b; }
        const int chewWant = juce::jmin ((int) (3.1 * sr), (int) std::lround (chewBeats * spb)); if (chewLen == 0) chewLen = chewOld = chewWant; else if (std::abs (chewWant - chewLen) > 2 && chewMix >= 1) { chewOld = chewLen; chewLen = chewWant; chewMix = 0; } chewSeconds.store ((float) (chewLen / sr), std::memory_order_relaxed);
        const double vow = 0.5 - 0.5 * std::cos (2 * cow::pi * std::fmod (beat / 8, 1.0)); vowelNow.store ((float) vow, std::memory_order_relaxed); vc[0].set (210 + 310 * vow, sr, 3.2); vc[1].set (560 + 420 * vow, sr, 4.5); vc[2].set (2250 + 250 * vow, sr, 6);
        static const double herdSpeed[] = { 0.37, 0.53, 0.29, 0.61 }; double hs[4] {}, hc[4] {}, hrs[4] {}, hrc[4] {}; const bool herding = amount (s, Herd) > 0 || am[Herd].v > 0.001;   // am Anfang des Stuecks genau, dazwischen gedreht
        if (herding) for (int k = 0; k < 4; ++k) { const double w = 2 * cow::pi * herdSpeed[k] / sr; hs[k] = std::sin (herdPhase[k]); hc[k] = std::cos (herdPhase[k]); hrs[k] = std::sin (w); hrc[k] = std::cos (w); }
        const int fadeN = (int) (0.006 * sr); double peakOut = 0, peakIn = 0;

        for (int i = 0; i < n; ++i, beat += inc)
        {
            const float in[2] = { l[i], r[i] }; double a[kKnobs]; for (int k = Chew; k < kKnobs; ++k) a[k] = am[k].to (amount (s, k)); const double level = juce::jmax (std::abs (in[0]), std::abs (in[1])); peakIn = juce::jmax (peakIn, level);
            // Anschlag und Stille im Eingang
            envIn = juce::jmax (level, envIn * relEnv()); envSlow += (envIn - envSlow) * 40 / sr; sinceHit += 1;
            if (envIn > 0.02 && envIn > envSlow * 1.7 && sinceHit > 0.09 * sr) { sinceHit = 0; tank[active].hit(); hitSize.store ((float) juce::jmin (1.0, envIn * 1.6), std::memory_order_relaxed); hits.fetch_add (1, std::memory_order_relaxed); }
            if (envIn > 0.03) { armed = true; quiet = 0; } else if (armed && envIn < 0.008 && ++quiet > 0.09 * sr) { armed = false; if (a[Burp] > 0.01 && ! s.hold && levelS > 1.0e-4) startBurp(); }

            float w[2] = { 0, 0 }, x[2]; for (int c = 0; c < 2; ++c) { const double y = in[c] - dcIn[c] + 0.9995 * dc[c]; dcIn[c] = in[c]; dc[c] = y; x[c] = (float) y; }
            { float p, q; tank[active].tick (x[0], x[1], w[0], w[1]); if (old.fade > 0) { old.tick (0, 0, p, q); w[0] += p; w[1] += q; } }

            // HERD: vier verstimmte Halle, weit verteilt
            for (int c = 0; c < 2; ++c) herd[c].put (w[c]);
            if (a[Herd] > 0.001)
            {
                float side[2] = { 0, 0 }; static const double base[] = { 0.0131, 0.0193, 0.0247, 0.0311 };
                for (int k = 0; k < 4; ++k) { herdPhase[k] += 2 * cow::pi * herdSpeed[k] / sr; if (herdPhase[k] > 2 * cow::pi) herdPhase[k] -= 2 * cow::pi; { const double c = hc[k] * hrc[k] - hs[k] * hrs[k]; hs[k] = hs[k] * hrc[k] + hc[k] * hrs[k]; hc[k] = c; } const float h = herd[k & 1].linear ((base[k] + 0.0042 * hs[k]) * sr); side[k & 1 ? 0 : 1] += h * 0.62f; side[k & 1] += h * (k & 2 ? -0.22f : 0.22f); }
                const float z = (float) a[Herd]; for (int c = 0; c < 2; ++c) w[c] = w[c] * (1 - 0.38f * z) + side[c] * z;
            }
            // MOO: Vokalfilter von M ueber U nach O
            if (a[Moo] > 0.001) for (int c = 0; c < 2; ++c) { double m = 0, p, b, h; static const double g[] = { 1.5, 1.35, 0.35 }; for (int k = 0; k < 3; ++k) { vowel[c][k].tick (w[c], vc[k], p, b, h); m += b * vc[k].k * g[k]; } w[c] = (float) (w[c] * (1 - 0.94 * a[Moo]) + m * 1.75 * a[Moo]); }
            // CHEW: die Fahne kommt wieder hoch, jedes Mal leiser und dunkler
            { if (chewMix < 1) chewMix = juce::jmin (1.0, chewMix + 1 / (0.08 * sr)); for (int c = 0; c < 2; ++c) { double e = chew[c].at (chewLen); if (chewMix < 1) e = e * chewMix + chew[c].at (chewOld) * (1 - chewMix); e = chewLow[c].tick (e, chewC); chew[c].put ((float) (w[c] + e * 0.55 * a[Chew])); w[c] += (float) (e * 1.15 * a[Chew]); } }
            // Raster in Sechzehnteln
            const auto step = (long long) std::floor (beat * 4 + 1.0e-9);
            if (step != lastStep)
            {
                const int in4 = (int) (((step % 4) + 4) % 4); if (in4 == 2 && a[Flick] > 0.01) { flickPos = 0; flicks.fetch_add (1, std::memory_order_relaxed); }
                if (in4 == 3 && a[Hiccup] > 0.01 && hicPos < 0 && levelS > 1.0e-5) { auto h = (unsigned) step * 2654435761u; h ^= h >> 15; h *= 2246822519u; h ^= h >> 13; if ((h & 1023) < 1024 * (0.15 + 0.6 * a[Hiccup])) { hicPos = 0; hicLoop = juce::jlimit ((int) (0.03 * sr), (int) (0.4 * sr), (int) (spb / 4 * (h & 4096 ? 0.5 : 0.75))); hicEnd = (int) (spb / 4 * (a[Hiccup] > 0.6 ? 4 : 3)); hiccups.fetch_add (1, std::memory_order_relaxed); } }
                lastStep = step;
            }
            // HICCUP: das letzte Stueck bleibt haengen
            for (int c = 0; c < 2; ++c) hic[c].put (w[c]);
            if (hicPos >= 0)
            {
                const int at = hicPos % hicLoop, back = hicPos - at; const float e = (float) (juce::jmin (1.0, (double) hicPos / fadeN) * juce::jlimit (0.0, 1.0, (double) (hicEnd - hicPos) / fadeN) * juce::jmin (1.0, a[Hiccup] * 1.6));
                for (int c = 0; c < 2; ++c) { float h = hic[c].at (juce::jmin (hicLoop + back + 1, hic[c].mask)); if (at < fadeN && back > 0) { const float z = (float) at / (float) fadeN; h = h * z + hic[c].at (juce::jmin (back + 1, hic[c].mask)) * (1 - z); } w[c] = w[c] * (1 - e) + h * e; }
                if (++hicPos >= hicEnd) hicPos = -1;
            }
            // TAIL FLICK: der Schwanz wedelt den Hall weg
            if (flickPos < 1.0e8) { flickPos += 1; const double z = flickPos / (spb / 4), g = z < 0.12 ? 1 - z / 0.12 : z < 0.9 ? 0 : juce::jmin (1.0, (z - 0.9) / 0.6), q = 1 - a[Flick] * (1 - g * g * (3 - 2 * g)); if (z > 1.5) flickPos = 1.0e9; for (auto& y : w) y *= (float) q; }
            // NIGHT: das vorige Stueck rueckwaerts, es atmet auf den naechsten Schlag zu
            {
                const auto seg = (long long) std::floor (beat / 2 + 1.0e-9); for (int c = 0; c < 2; ++c) night[c].put (w[c]); if (seg != lastSeg) { segLast = juce::jmin (segPos, (int) (4 * sr), (int) (2 * spb) + 64); segPos = 0; lastSeg = seg; nights.fetch_add (1, std::memory_order_relaxed); }
                if (a[Night] > 0.001) { const float z = (float) a[Night]; float e = 0; if (segPos < segLast) e = (float) (juce::jmin (1.0, segPos / (double) fadeN) * juce::jlimit (0.0, 1.0, (segLast - segPos) / (double) fadeN)); for (int c = 0; c < 2; ++c) w[c] = w[c] * (1 - 0.93f * z) + (e > 0 ? night[c].at (juce::jmin (night[c].mask, 2 * segPos + 2)) * e : 0.0f) * z * 1.15f; }
                ++segPos; nightPos.store ((float) (segPos * inc / 2), std::memory_order_relaxed);
            }
            // BURP: der Hall schwillt an und faellt in der Tonhoehe
            for (int c = 0; c < 2; ++c) burp[c].put (w[c]);
            if (burpPos >= 0)
            {
                const double z = burpPos / (1.15 * sr), lag = 1 + 0.42 * sr * z * z, up = z < 0.2 ? z / 0.2 : 1 - (z - 0.2) / 0.8, e = up * up * (3 - 2 * up);
                for (int c = 0; c < 2; ++c) { double p, b, h; burpLow[c].tick (burp[c].linear (lag), burpC, p, b, h); w[c] = (float) (w[c] * (1 - 0.7 * a[Burp] * e) + p * e * 2.6 * a[Burp]); } if (++burpPos >= 1.15 * sr) burpPos = -1;
            }
            for (auto& y : w) y = soft (y);
            // Umkippen: der Hall leiert herunter, kippt zur Seite und richtet sich wieder auf
            for (int c = 0; c < 2; ++c) tipR[c].put (w[c]);
            if (tipPos >= 0)
            {
                const double z = tipPos / sr, k = z < 1.1 ? z * z / 1.21 : z < 1.7 ? 1 : 1 - (z - 1.7) / 1.6, lag = 1 + 0.42 * sr * juce::jmax (0.0, z < 1.7 ? k : k * k * (3 - 2 * k)), pan = juce::jlimit (0.0, 1.0, k) * 0.85;
                const float p = tipR[0].linear (lag), q = tipR[1].linear (lag); w[0] = (float) (p * (1 - pan)); w[1] = (float) (q + p * pan * 0.7); if (++tipPos >= 3.3 * sr) tipPos = -1;
            }
            // LOW CUT und HIGH CUT, 12 dB je Oktave. Die Filter laufen immer mit, darum knackt das Einschalten nicht
            if ((tapPos & 7) == 0 && (a[LowCut] != cutWas[0] || a[HighCut] != cutWas[1])) { cutWas[0] = a[LowCut]; cutWas[1] = a[HighCut]; cutC[0].set (lowCutHz (a[LowCut]), sr, 0.7071); cutC[1].set (juce::jmin (0.45 * sr, highCutHz (1 - a[HighCut])), sr, 0.7071); }
            for (int c = 0; c < 2; ++c) { double p, b, h; cutF[c][0].tick (w[c], cutC[0], p, b, h); w[c] += (float) ((h - w[c]) * juce::jmin (1.0, a[LowCut] * 25)); cutF[c][1].tick (w[c], cutC[1], p, b, h); w[c] += (float) ((p - w[c]) * juce::jmin (1.0, a[HighCut] * 25)); }
            const double m = juce::jmax (std::abs (w[0]), std::abs (w[1])); levelS += (m - levelS) * (m > levelS ? 0.02 : 0.0004);
            inTap.put (tapPos, (in[0] + in[1]) * 0.5); wetTap.put (tapPos, (w[0] + w[1]) * 0.5); ++tapPos; wetL[(size_t) i] = w[0]; wetR[(size_t) i] = w[1];
        }
        // Platine: es leiert nur der Hall, gefaerbt wird die Summe
        hood.begin (s.on ? s.hood : 0, s.on ? s.noise : 0.0f, n); hood.wobble (wetL.data(), wetR.data(), n);
        for (int i = 0; i < n; ++i) { const double d = near_ (dry, dryTo), z = near_ (wet, wetTo), q = near_ (gain, gainTo); l[i] = (float) ((l[i] * d + wetL[(size_t) i] * z) * q); r[i] = (float) ((r[i] * d + wetR[(size_t) i] * z) * q); }
        hood.finish (l, r, n); subCut.run (l, r, n, hood.active()); for (int i = 0; i < n; ++i) peakOut = juce::jmax (peakOut, (double) std::abs (l[i]), (double) std::abs (r[i]));
        inS = juce::jmax (peakIn, inS * std::exp (-n / (0.09 * sr))); inLevel.store ((float) inS, std::memory_order_relaxed); outS = juce::jmax (peakOut, outS * std::exp (-n / (0.09 * sr))); outLevel.store ((float) outS, std::memory_order_relaxed); wetLevel.store (s.on ? (float) levelS : 0.0f, std::memory_order_relaxed); tapNow.store (tapPos, std::memory_order_relaxed);
    }
    // fuer die Anzeige
    double rate() const { return sr; }
    std::atomic<float> inLevel { 0 }, outLevel { 0 }, wetLevel { 0 }, vowelNow { 0 }, nightPos { 0 }, chewSeconds { 1.5f }, hitSize { 0 }; std::atomic<int> hits { 0 }, burps { 0 }, flicks { 0 }, hiccups { 0 }, nights { 0 }, tipCount { 0 }, tapNow { 0 }; cow::Tap inTap, wetTap;
    copycow::HoodSound hood; SubCut subCut;

private:
    static double amount (const Settings& s, int k) { const double v = k == HighCut ? 1 - s.v[HighCut] : s.v[(size_t) k]; return v < 0.015 ? 0 : v; }
    void mixTargets (const Settings& s) { const double g = s.on ? s.v[Gulp] : 0; dryTo = g <= 0 ? 1 : std::cos (g * cow::pi / 2); wetTo = g <= 0 ? 0 : std::sin (g * cow::pi / 2); if (g >= 1) dryTo = 0; gainTo = s.on ? std::pow (10.0, levelDb (s.v[Level]) / 20) : 1; }
    static double near_ (Glide& g, double to) { if (std::abs (to - g.v) < 1.0e-5) return g.v = to; return g.to (to); }
    static float soft (float x) { const float a = std::abs (x); return a < 0.8f ? x : std::copysign (0.8f + 0.7f * std::tanh ((a - 0.8f) / 0.7f), x); }
    double relEnv() const { return 1 - 1 / (0.03 * sr); }
    void startBurp() { if (burpPos >= 0) return; burpPos = 0; burps.fetch_add (1, std::memory_order_relaxed); }
    double cutWas[2] { -1, -1 };
    std::array<float, 32> wetL {}, wetR {};
    double sr = 44100, free = 0, dryTo = 1, gainTo = 1, outS = 0, wetTo = 0, envIn = 0, envSlow = 0, sinceHit = 0, flickPos = 1.0e9, chewMix = 1, levelS = 0, inS = 0, chewC = 0.1, herdPhase[4] {}, dc[2] {}, dcIn[2] {}; Glide am[kKnobs], dry, wet, gain; Tank tank[2]; int active = 0, burpPos = -1, tipPos = -1, hicPos = -1, hicLoop = 1000, hicEnd = 0, segPos = 0, segLast = 0, quiet = 0, chewLen = 0, chewOld = 0, tapPos = 0; long long lastStep = -1, lastSeg = -1; bool first = true, armed = false, wasTip = false, wasHold = false;
    Ring herd[2], chew[2], hic[2], night[2], burp[2], tipR[2]; cow::Lowpass1 chewLow[2]; cow::Svf vowel[2][3], burpLow[2], cutF[2][2]; cow::Coef vc[3], burpC, cutC[2];
};
} // namespace rumi
