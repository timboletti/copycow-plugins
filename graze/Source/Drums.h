// Eingebaute Drumsounds, komplett gerechnet, keine Samples. Je Spur ein Klang nach Art der 808 oder der 909.
#pragma once
#include <algorithm>
#include <cmath>
#include <cstdint>

namespace graze {
// Alle Klaenge, ihre Verzerrung und die Summe laufen mit doppelter Abtastrate, damit tanh und Rechtecke nicht spiegeln.
// Ohne Verzoegerung: Die Stimmen rechnen "ahead" Schritte voraus, der Filter zurueck auf die normale Rate liegt mittig.
// Kommt ein Schlag dazu, wird nur dieses kurze vorausgerechnete Stueck angepasst.
class Drums
{
public:
    void prepare (double sr)
    {
        rate = 2.0f * (float) sr; dcCoeff = std::exp (-6.2831853f * 12.0f / rate); chokeStep = std::exp (-1.0f / (0.006f * rate)); tailStep = std::exp (-1.0f / (0.0015f * rate));
        double sum = 0; for (int i = 0; i < taps; ++i) { const double k = 2 * i + 1, x = k / (ahead + 1); half[i] = (float) (std::sin (1.5707963267948966 * k) / (3.141592653589793 * k) * bessel (6.8 * std::sqrt (1.0 - x * x)) / bessel (6.8)); sum += half[i]; }
        for (auto& h : half) h = (float) (h * 0.25 / sum);   // tiefe Frequenzen genau in Originallautstaerke
        glide = 1.0f - std::exp (-1.0f / (0.005f * rate)); std::copy (level, level + 11, smooth); reset();
    }
    void reset()
    {
        for (int l = 0; l < 11; ++l) { voices[l] = {}; std::fill (raw[l], raw[l] + ring, 0.0f); std::fill (clean[l], clean[l] + ring, 0.0f); } std::fill (mp, mp + 6, 0.0f); std::fill (hissAt, hissAt + ring, (int64_t) -1); std::fill (steelAt, steelAt + ring, (int64_t) -1); loudTo = -1000;
        std::fill (shaped, shaped + ring, 0.0f); std::fill (hiss, hiss + ring, 0.0f); std::fill (steel, steel + ring, 0.0f); std::fill (white, white + ring, 0.0f);
        now = head = 0; seed = 420; for (int i = 0; i < taps; ++i) white[at (i)] = noise();   // Rauschen laeuft dem Filter voraus
        render (ahead + 1);
    }

    // Der Schlag beginnt genau auf dem naechsten Sample, das next() liefert
    void trigger (int lane, float velocity, bool nine)
    {
        auto& v = voices[lane]; const float tail = raw[lane][at (now - 1)];
        v = {}; v.gain = velocity; v.nine = nine; v.active = true; v.tail = tail;                       // tail: alter Ausklang wird weich uebergeben
        for (int64_t m = now; m < head; ++m) voice (lane, m);
        if (lane == 7 && voices[8].active && voices[8].choke <= 0)                                      // geschlossene Hi-Hat stoppt die offene
        {
            auto& o = voices[8]; o.choke = 1; for (int64_t m = now; m < head; ++m) { o.choke *= chokeStep; raw[8][at (m)] *= o.choke; blockDc (8, m); }
        }
        for (int64_t m = now; m < head; ++m) shape (m);
    }

    void setLevel (int lane, float gain) { level[lane] = gain; }   // 1 = wie gerechnet
    void setBend (int lane, float ratio) { bend[lane] = ratio; }    // Tonhoehe, 1 = wie gestimmt

    float next()
    {
        if (now - loudTo > ahead) { now += 2; render (2); return 0.0f; }   // im ganzen Filter ist Stille
        float y = 0.5f * shaped[at (now)]; for (int i = 0; i < taps; ++i) y += half[i] * (shaped[at (now - 2 * i - 1)] + shaped[at (now + 2 * i + 1)]);
        now += 2; render (2); return y;
    }

private:
    float level[11] { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, smooth[11] { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, glide = 0.002f;
    float bend[11] { 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1 }, pull = 1;
    static constexpr int ring = 256, taps = 24, ahead = 2 * taps - 1;
    struct Voice { int n = 0; float gain = 0, tail = 0, choke = 0; float p[4] {}, f1 = 0, f2 = 0, g1 = 0, g2 = 0, fHz = -1, fG = 0, gHz = -1, gG = 0; bool nine = false, active = false, ringing = false; };

    static int at (int64_t m) { return (int) (m & (ring - 1)); }
    static double bessel (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= x * x / (4.0 * k * k); s += t; } return s; }

    void render (int count)
    {
        for (; count > 0; --count, ++head)
        {
            // Rauschen: jedes zweite Sample neu gewuerfelt, dazwischen glatt ergaenzt, so bleibt seine Farbe gleich
            const int64_t i = head >> 1;
            if ((head & 1) == 0) white[at (i + taps)] = noise();
            metalStep (head); for (int l = 0; l < 11; ++l) smooth[l] += (level[l] - smooth[l]) * glide;
            for (int l = 0; l < 11; ++l) voice (l, head);
            shape (head);
        }
    }

    // Rauschen und Blech werden erst gerechnet, wenn eine Trommel sie braucht. Wuerfel und Phasen laufen immer weiter, darum klingt es Bit fuer Bit gleich
    float hissFor (int64_t m)
    {
        const int j = at (m); if (hissAt[j] == m) return hiss[j]; hissAt[j] = m; const int64_t i = m >> 1;
        if ((m & 1) == 0) return hiss[j] = white[at (i)];
        float s = 0; for (int k = 0; k < taps; ++k) s += half[k] * (white[at (i - k)] + white[at (i + 1 + k)]); return hiss[j] = 2.0f * s;
    }
    float steelFor (int64_t m)
    {
        const int j = at (m); if (steelAt[j] == m) return steel[j]; steelAt[j] = m; float s = 0; for (int i = 0; i < 6; ++i) s += edge (phases[j][i], metalHz[i] * 1.72f / rate); return steel[j] = s * 0.30f;
    }
    static bool needsHiss (int l, bool nine) { return nine ? l != 5 : (l >= 1 && l <= 4) || l == 6; }
    static bool needsSteel (int l, bool nine) { return nine ? l >= 7 : l >= 7 && l <= 9; }

    void voice (int l, int64_t m)
    {
        auto& v = voices[l]; const int i = at (m);
        if (! v.active) { raw[l][i] = 0; if (v.ringing) blockDc (l, m); else clean[l][i] = 0; return; }
        metal = needsSteel (l, v.nine) ? steelFor (m) : 0; const float air = needsHiss (l, v.nine) ? hissFor (m) : 0; first = v.n == 0; pull = bend[l];
        const float t = (float) v.n / rate; float s = v.nine ? nine (l, v, t, air) : eight (l, v, t, air);
        s *= std::min (1.0f, t / 0.0004f) * v.gain;
        if (std::abs (v.tail) > 1.0e-5f) { s += v.tail; v.tail *= tailStep; }
        if (v.choke > 0) { v.choke *= chokeStep; s *= v.choke; if (v.choke < 0.002f) v.active = false; }
        const float len = length (l, v.nine); if (t > len - 0.02f) s *= std::max (0.0f, (len - t) / 0.02f);
        if (t >= len) v.active = false;
        ++v.n; v.ringing = true; raw[l][i] = s; blockDc (l, m);
    }
    void blockDc (int l, int64_t m)   // Gleichanteil weg
    {
        const float y = raw[l][at (m)] - raw[l][at (m - 1)] + dcCoeff * clean[l][at (m - 1)]; clean[l][at (m)] = y;
        if (! voices[l].active && std::abs (y) < 1.0e-6f) voices[l].ringing = false;
    }
    void shape (int64_t m) { float s = 0; for (int l = 0; l < 11; ++l) s += clean[l][at (m)] * smooth[l]; shaped[at (m)] = s == 0 ? 0.0f : std::tanh (s * 0.75f); if (s != 0) loudTo = std::max (loudTo, m); }

    static float length (int l, bool nine)
    {
        static constexpr float a[11] = { 1.1f, 0.35f, 0.7f, 0.55f, 0.45f, 0.09f, 0.45f, 0.12f, 0.6f, 1.8f, 0.6f }, b[11] = { 0.55f, 0.35f, 0.6f, 0.5f, 0.42f, 0.1f, 0.4f, 0.14f, 0.6f, 2.0f, 1.4f };
        return nine ? b[l] : a[l];
    }
    static float env (float t, float tau) { return std::exp (-t / tau); }

    float eight (int l, Voice& v, float t, float n)
    {
        switch (l)
        {
            case 0: { const float s = osc (v.p[0], 47.0f + 55.0f * env (t, 0.008f) + 5.0f * env (t, 0.09f)); return std::tanh ((s * env (t, 0.30f) + 0.35f * env (t, 0.0012f)) * 1.35f) * 0.95f; }
            case 1: return (osc (v.p[0], 182.0f + 40.0f * env (t, 0.006f)) * env (t, 0.055f) * 0.55f + osc (v.p[1], 334.0f) * env (t, 0.032f) * 0.38f) + high (v, n, 1800.0f, 0.9f) * env (t, 0.058f) * 0.42f;
            case 2: case 3: case 4:
            {
                static constexpr float hz[3] = { 86.0f, 122.0f, 172.0f }, tau[3] = { 0.17f, 0.13f, 0.10f }; const int i = l - 2;
                return osc (v.p[0], hz[i] * (1.0f + 0.16f * env (t, 0.045f))) * env (t, tau[i]) * 0.72f + band (v, n, 700.0f, 0.8f) * env (t, 0.03f) * 0.10f;
            }
            case 5: return std::tanh ((osc (v.p[0], 1690.0f) * 0.7f + osc (v.p[1], 465.0f) * 0.8f) * env (t, 0.0085f) * 1.6f) * 0.5f;
            case 6: return band (v, n, 1050.0f, 0.42f) * clap (t, 0.075f) * 1.5f;
            case 7: return high (v, metal, 7600.0f, 0.75f) * env (t, 0.020f) * 1.09f;
            case 8: return high (v, metal, 7200.0f, 0.75f) * env (t, 0.13f) * 0.83f;
            case 9: { const float h = high (v, metal, 5200.0f, 0.8f); return h * (0.55f * env (t, 0.05f) + 0.45f * env (t, 0.42f)) * 0.77f; }
            default: return band (v, sq (v.p[0], 541.0f) + sq (v.p[1], 803.0f), 900.0f, 0.9f) * (0.6f * env (t, 0.015f) + 0.4f * env (t, 0.11f)) * 0.25f;   // Kuhglocke
        }
    }
    float nine (int l, Voice& v, float t, float n)
    {
        switch (l)
        {
            case 0: { const float s = osc (v.p[0], 49.0f + 190.0f * env (t, 0.011f) + 55.0f * env (t, 0.045f)); return std::tanh ((s * std::min (1.0f, env (std::max (0.0f, t - 0.05f), 0.095f)) + band (v, n, 3000.0f, 0.8f) * env (t, 0.004f) * 0.45f) * 1.8f) * 0.92f; }
            case 1: return (tri (v.p[0], 186.0f + 110.0f * env (t, 0.012f)) * 0.62f + tri (v.p[1], 330.0f + 60.0f * env (t, 0.012f)) * 0.30f) * env (t, 0.048f) + high (v, n, 1100.0f, 0.8f) * (0.65f * env (t, 0.075f) + 0.5f * env (t, 0.012f)) * 0.48f;
            case 2: case 3: case 4:
            {
                static constexpr float hz[3] = { 84.0f, 124.0f, 176.0f }, tau[3] = { 0.15f, 0.12f, 0.095f }; const int i = l - 2; const float f = hz[i] * (1.0f + 0.55f * env (t, 0.035f));
                return (osc (v.p[0], f) * 0.72f + osc (v.p[1], f * 1.5f) * 0.22f * env (t, 0.05f) + osc (v.p[2], f * 2.3f) * 0.12f * env (t, 0.02f)) * env (t, tau[i]) * 0.85f + band (v, n, 1400.0f, 0.8f) * env (t, 0.014f) * 0.2f;
            }
            case 5: return std::tanh ((osc (v.p[0], 222.0f) * 0.5f + osc (v.p[1], 503.0f) * 0.9f + osc (v.p[2], 1005.0f) * 0.7f) * env (t, 0.0105f) * 2.2f) * 0.5f;
            case 6: return band (v, n, 1250.0f, 0.55f) * clap (t, 0.055f) * 1.55f + high2 (v, n, 3500.0f) * clap (t, 0.03f) * 0.10f;
            case 7: return high (v, n * 0.55f + metal * 0.75f, 8200.0f, 0.7f) * env (t, 0.024f) * 0.66f;
            case 8: return high (v, n * 0.60f + metal * 0.70f, 7600.0f, 0.7f) * env (t, 0.15f) * 0.56f;
            case 9: return high (v, n * 0.80f + metal * 0.50f, 4600.0f, 0.75f) * (0.5f * env (t, 0.06f) + 0.5f * env (t, 0.5f)) * 0.42f;
            default: return band (v, metal * 1.1f + n * 0.15f, 5200.0f, 0.55f) * (0.45f * env (t, 0.03f) + 0.4f * env (t, 0.33f)) * 0.59f + osc (v.p[0], 3420.0f) * env (t, 0.09f) * 0.05f;
        }
    }

    // vier schnelle Schlaege, dann der Raum
    static float clap (float t, float room)
    {
        if (t < 0.033f) { const float q = t - 0.011f * std::floor (t / 0.011f); return env (q, 0.0042f); }
        return env (t - 0.033f, 0.012f) * 0.45f + env (t - 0.033f, room) * 0.55f;
    }
    // Der erste Schritt zaehlt doppelt: so liegt die Schwingung genau wie bei normaler Rate
    float step (float hz) const { return hz / rate * (first ? 2.0f : 1.0f) * pull; }
    float osc (float& p, float hz) { p += step (hz); p -= std::floor (p); return std::sin (p * 6.2831853f); }
    float tri (float& p, float hz) { p += step (hz); p -= std::floor (p); return 4.0f * std::abs (p - 0.5f) - 1.0f; }
    // Rechteck mit geglaetteten Kanten, damit nichts scharf spiegelt
    float sq (float& p, float hz)
    {
        const float d = hz / rate; p += step (hz); p -= std::floor (p); return edge (p, d);
    }
    static float edge (float p, float d)
    {
        float s = p < 0.5f ? 1.0f : -1.0f; float q = p + 0.5f; q -= std::floor (q); return s + blep (p, d) - blep (q, d);
    }
    static float blep (float t, float d) { if (t < d) { t /= d; return t + t - t * t - 1.0f; } if (t > 1.0f - d) { t = (t - 1.0f) / d; return t * t + t + t + 1.0f; } return 0; }
    static constexpr float metalHz[6] = { 205.3f, 304.4f, 369.6f, 522.7f, 540.0f, 800.0f };
    void metalStep (int64_t m) { first = m == 0; pull = bend[7]; auto* q = phases[at (m)]; for (int i = 0; i < 6; ++i) { float p = mp[i] + step (metalHz[i] * 1.72f); p -= p >= 1.0f ? 1.0f : 0.0f; q[i] = mp[i] = p; } }
    float noise() { seed = seed * 1664525u + 1013904223u; return (float) (int32_t) seed / 2147483648.0f; }

    // Zustandsfilter, bleibt bei jeder Abtastrate stabil
    void svf (float& tuned, float& g0, float& a, float& b, float in, float hz, float damp, float& lo, float& bp, float& hi)
    {
        if (tuned != hz) { tuned = hz; g0 = std::tan (3.1415927f * std::min (hz, rate * 0.45f) / rate); } const float g = g0, k = 2.0f * damp, h = 1.0f / (1.0f + g * (g + k));
        hi = (in - (g + k) * a - b) * h; bp = g * hi + a; a = g * hi + bp; lo = g * bp + b; b = g * bp + lo;
    }
    float band (Voice& v, float in, float hz, float damp) { float l, b, h; svf (v.fHz, v.fG, v.f1, v.f2, in, hz, damp, l, b, h); return b * 2.0f * damp; }
    float high (Voice& v, float in, float hz, float damp) { float l, b, h; svf (v.fHz, v.fG, v.f1, v.f2, in, hz, damp, l, b, h); return h; }
    float high2 (Voice& v, float in, float hz) { float l, b, h; svf (v.gHz, v.gG, v.g1, v.g2, in, hz, 0.8f, l, b, h); return h; }

    Voice voices[11];
    float raw[11][ring] {}, clean[11][ring] {}, shaped[ring] {}, hiss[ring] {}, steel[ring] {}, white[ring] {}, half[taps] {}, phases[ring][6] {};
    int64_t hissAt[ring] {}, steelAt[ring] {}, loudTo = -1000;
    float rate = 88200, metal = 0, mp[6] {}, dcCoeff = 0.998f, chokeStep = 0, tailStep = 0;
    int64_t now = 0, head = 0;   // in doppelter Rate: naechste Ausgabe, naechster zu rechnender Schritt
    uint32_t seed = 420; bool first = false;
};
}
