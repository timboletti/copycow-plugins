/*  COPYCOW Platine unter der Plakette, der Klang. Fassung 1 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    CLEAN und NOISE 0 geben das Signal Bit fuer Bit unveraendert weiter und kosten nichts.
    ANALOG:    waermer, lebendig und ein Hauch ungenau.   BARN FIND: leiert, ist verstimmt und klingt dumpf. Beide ohne Rauschen und Knacken.
    NOISE:     weiches Rauschen, folgt der Lautstaerke und schweigt in Pausen. Geht in jeder Stellung.

    Einbau, ohne JUCE, keine Speicheranforderung im Audio-Teil:
        prepare (sampleRate);
        begin (mode, noise, n);        einmal je Stueck, hoechstens 64 Samples
        wobble (l, r, n);              das Leiern. Bei Effekten nur auf den Effektanteil, bei Instrumenten auf alles
        finish (l, r, n);              Waerme, Hoehen, Rauschen. Ganz am Ende. r darf nullptr sein (mono)
    Instrumente koennen statt wobble() je Stimme cents (stimme) auf die Tonhoehe geben, das klingt am echtesten.
    Leiern verschiebt den Effektanteil um 1 (ANALOG) bis 9 ms (BARN FIND). Das wird nicht als Latenz gemeldet.          */
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <vector>

namespace copycow
{
/** Die Stellung der Platine. Gehoert in den Prozessor, je Instanz, kein Parameter: Presets, RANDOM und MILK-SHAKE fassen sie nicht an.
    save in getStateInformation, load in setStateInformation. Alte Projekte haben den Eintrag nicht und bleiben CLEAN. */
struct HoodState
{
    std::atomic<int> mode { 0 }; std::atomic<float> noise { 0 };
    template <class Tree> void save (Tree& t) const { t.setProperty ("hoodMode", mode.load(), nullptr); t.setProperty ("hoodNoise", noise.load(), nullptr); }
    template <class Tree> void load (const Tree& t) { mode = std::clamp ((int) t.getProperty ("hoodMode", 0), 0, 2); const float n = (float) t.getProperty ("hoodNoise", 0.0f); noise = n > 0 ? std::min (1.0f, n) : 0.0f; }
};

class HoodSound
{
public:
    enum { Clean, Analog, BarnFind, kModes };

    void prepare (double sampleRate)
    {
        sr = sampleRate; line[0].assign (size(), 0.0f); line[1] = line[0]; at = 0;
        now = {}; fresh = true; amount = noiseNow = 0; base = 0; for (auto& c : ch) c = {}; env = gate = 0; sag = sagTo = 0; sagLeft = (int) (2.0 * sr); wowPhase = flutPhase = 0; random = 22222;
        for (int i = 0; i < kSlow; ++i) slow[(size_t) i] = {};
        for (int i = 0; i < 16; ++i) fixed[(size_t) i] = bi();
    }

    /** true, wenn gerade ueberhaupt etwas zu tun ist. */
    bool active() const noexcept { return amount > 0 || noiseNow > 0 || base > 0; }

    void begin (int mode, float noise, int n)
    {
        mode = std::clamp (mode, 0, kModes - 1); noise = std::clamp (noise, 0.0f, 1.0f); const float dt = (float) (n / sr);
        amountTo = mode ? 1.0f : 0.0f; noiseTo = 0.174f * noise * noise * (float) std::sqrt (sr / 48000);
        if (fresh && mode == 0) { amount = 0; base = 0; }
        if (mode) { const auto& w = character (mode); const float k = fresh || (amount <= 0) ? 1.0f : 1 - std::exp (-dt / 0.05f); for (size_t i = 0; i < now.size(); ++i) now[i] += (w[i] - now[i]) * k; }
        fresh = false;
        if (! mode && amount <= 0 && base <= 0) { cent = 0; return; }

        // Das gemeinsame Leiern in Cent: langsames Eiern, etwas Zittern, ab und zu sackt das Band kurz ab
        wowPhase += 0.55f * dt; wowPhase -= std::floor (wowPhase); flutPhase += 6.3f * dt; flutPhase -= std::floor (flutPhase);
        for (int i = 0; i < kSlow; ++i) slow[(size_t) i].next (*this, 0.5f + 0.06f * (float) (i % 7), dt);
        if ((sagLeft -= n) <= 0) { if (sagTo == 0) { sagTo = -(0.5f + uni() * 0.6f); sagLeft = (int) (sr * (0.12 + 0.15 * uni())); } else { sagTo = 0; sagLeft = (int) (sr * (1.6 + 2.6 * uni())); } }
        sag += (sagTo - sag) * (1 - std::exp (-dt / (sagTo < 0 ? 0.11f : 0.19f)));
        cent = (now[Wow] * (std::sin (6.2831853f * wowPhase) * 0.6f + slow[0].v * 0.7f) + now[Flutter] * std::sin (6.2831853f * flutPhase) + now[Sag] * sag) * (mode ? 1.0f : 0.0f);
    }

    /** Verstimmung einer Stimme in Cent, fuer Instrumente anstelle von wobble(). */
    float cents (int voice) const noexcept { return cent + (now[Drift] * slow[(size_t) (1 + voice % (kSlow - 1))].v + now[Offset] * fixed[(size_t) (voice & 15)]) * amount; }

    void wobble (float* l, float* r, int n)
    {
        float* x[2] = { l, r }; const int M = size() - 1; const bool on = amountTo > 0;
        if (! on && base <= 0) { if (! idle) { for (auto& b : line) std::fill (b.begin(), b.end(), 0.0f); idle = true; } for (auto& c : ch) c.late = 0; return; }
        idle = false; const float baseTo = on ? now[Room] * 0.001f * (float) sr : 0.0f, leak = 1 / (0.45f * (float) sr), glide = 0.02f;   // Platz schaffen oder abbauen, dabei hoechstens 35 Cent
        for (int j = 0; j < n; ++j)
        {
            base = baseTo > base ? std::min (baseTo, base + glide) : std::max (baseTo, base - glide);
            const int p = (at + j) & M;
            for (int c = 0; c < 2; ++c)
            {
                if (x[c] == nullptr) continue;
                auto& q = ch[(size_t) c];
                // Tonhoehe ist, wie schnell sich die Verspaetung aendert. Ein Leck holt sie immer wieder zurueck
                q.late += -(cent + now[Drift] * 0.3f * slow[(size_t) (1 + c)].v) * 0.00057779f - q.late * leak; const float room = std::max (base * 0.94f, 1.0e-3f), d = base + room * soften (q.late / room);
                line[(size_t) c][(size_t) p] = x[c][j]; const float back = std::max (0.0f, d); const int i = (int) back; const float f = back - (float) i; auto& b = line[(size_t) c];
                const float y1 = b[(size_t) ((p - i) & M)], y2 = b[(size_t) ((p - i - 1) & M)];
                if (i < 1) x[c][j] = y1 + (y2 - y1) * f;
                else { const float y0 = b[(size_t) ((p - i + 1) & M)], y3 = b[(size_t) ((p - i - 2) & M)], c1 = 0.5f * (y2 - y0), c2 = y0 - 2.5f * y1 + 2 * y2 - 0.5f * y3, c3 = 0.5f * (y3 - y0) + 1.5f * (y1 - y2); const float cubic = ((c3 * f + c2) * f + c1) * f + y1, line2 = y1 + (y2 - y1) * f, w = std::min (1.0f, back - 1); x[c][j] = line2 + (cubic - line2) * w; }
            }
        }
        at = (at + n) & M;
    }

    void finish (float* l, float* r, int n)
    {
        if (amount <= 0 && amountTo <= 0 && noiseNow <= 0 && noiseTo <= 0) { for (auto& c : ch) c.reset(); env = gate = 0; return; }
        float* x[2] = { l, r }; const float fade = 1 / (0.03f * (float) sr), follow = 1 - (float) std::exp (-6.2831853 * 4 / sr), hiss = 1 - (float) std::exp (-0.6349 * 48000 / sr);
        const float split = 1 - (float) std::exp (-6.2831853 * 1520 / sr), slowDc = 1 - (float) std::exp (-6.2831853 * 11 / sr), vol = 1 + slow[0].v * now[Level], k = now[Drive], a = now[Asym], a0 = a / std::sqrt (1 + a * a), top = now[Top], gain = now[Gain] * vol / k;
        const float cut[2] = { 1 - (float) std::exp (-6.2831853 * std::min ((double) top, sr * 0.45) / sr), 1 - (float) std::exp (-6.2831853 * std::min ((double) top * (now[Room] > 4 ? 0.92 : 0.98), sr * 0.45) / sr) };
        if (amount <= 0) for (auto& c : ch) { c.u = a; c.F = std::sqrt (1 + (double) a * a); }
        for (int j = 0; j < n; ++j)
        {
            amount = amountTo > amount ? std::min (amountTo, amount + fade) : std::max (amountTo, amount - fade); if (std::abs (noiseTo - noiseNow) < 1.0e-6f) noiseNow = noiseTo; else noiseNow += (noiseTo - noiseNow) * fade; float loud = 0;
            for (int c = 0; c < 2; ++c)
            {
                if (x[c] == nullptr) continue;
                auto& q = ch[(size_t) c]; const float in = x[c][j]; float y = in;
                if (amount > 0)
                {
                    // Hoehen zuruecknehmen, unsymmetrisch saettigen, Hoehen wieder anheben. Die Saettigung ist ueber die Stammfunktion gerechnet, das spart Ueberabtasten
                    q.low += (in - q.low) * split; const double u = (double) (q.low + (in - q.low) * 0.6f) * k + a, F = std::sqrt (1 + u * u), du = u - q.u; const float s = (float) (std::abs (du) > 1.0e-3 ? (F - q.F) / du : (u + q.u) * 0.5 / std::sqrt (1 + (u + q.u) * (u + q.u) * 0.25)) - a0; q.u = u; q.F = F;
                    q.mid += (s - q.mid) * split; float v = q.mid + (s - q.mid) * 1.66f; q.dc += (v - q.dc) * slowDc; v -= q.dc; q.t1 += (v - q.t1) * cut[c]; q.t2 += (q.t1 - q.t2) * cut[c]; y = in + (q.t2 * gain - in) * amount;
                }
                loud += std::abs (y); if (noiseNow > 0) { q.hiss += (bi() - q.hiss) * hiss; }
                x[c][j] = y;
            }
            if (noiseNow > 0) { env += (loud * (r ? 0.5f : 1.0f) - env) * follow; gate += (std::min (1.0f, env * 14) - gate) * follow * 6; for (int c = 0; c < 2; ++c) if (x[c] != nullptr) x[c][j] += ch[(size_t) c].hiss * gate * noiseNow; }
        }
        if (amount <= 0) for (auto& c : ch) { const float keep = c.hiss; c.reset(); c.hiss = keep; }
        if (noiseNow <= 0) env = gate = 0;
        for (auto& c : ch) if (! std::isfinite (c.low + c.mid + c.dc + c.t1 + c.t2)) c.reset();
    }

private:
    enum { Wow, Flutter, Sag, Drift, Offset, Drive, Asym, Top, Level, Room, Gain, kValues }; using Values = std::array<float, kValues>;
    static const Values& character (int m) { static const Values v[2] = { { 2.6f, 0.4f, 0, 3.6f, 1.5f, 1.15f, 0.12f, 13000, 0.015f, 1.2f, 1.02f }, { 24, 2.6f, 42, 12, 15, 3.0f, 0.28f, 3900, 0.10f, 9, 1.24f } }; return v[m - 1]; }
    struct Slow { float v = 0, to = 0, left = 0; void next (HoodSound& h, float rate, float dt) { if ((left -= dt) <= 0) { left = (0.5f + h.uni()) / rate; to = h.bi(); } v += (to - v) * (1 - std::exp (-1.6f * rate * dt)); } };
    struct Channel { float low = 0, mid = 0, dc = 0, t1 = 0, t2 = 0, hiss = 0, late = 0; double u = 0, F = 1; void reset() { const float keep = late; *this = {}; late = keep; } };   // late gehoert zu wobble()
    static float soften (float x) { return x / std::sqrt (1 + x * x); }
    float uni() { random ^= random << 13; random ^= random >> 17; random ^= random << 5; return (float) (random >> 8) / 16777216.0f; }
    float bi() { return uni() * 2 - 1; }
    int size() const { int n = 256; while (n < (int) (0.022 * sr) + 8) n *= 2; return n; }

    static constexpr int kSlow = 17; double sr = 48000; std::vector<float> line[2]; int at = 0, sagLeft = 0; std::array<Channel, 2> ch; std::array<Slow, kSlow> slow; std::array<float, 16> fixed {}; Values now {};
    float amount = 0, amountTo = 0, noiseNow = 0, noiseTo = 0, base = 0, cent = 0, sag = 0, sagTo = 0, wowPhase = 0, flutPhase = 0, env = 0, gate = 0; uint32_t random = 22222; bool fresh = true, idle = true;
};
}
