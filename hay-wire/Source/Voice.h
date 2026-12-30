// Vier einfache eingebaute Klaenge zum Vorhoeren: PLUCK weich gezupft, BASS warm, KEYS wie ein E-Piano, BELL wie ein Gloeckchen
#pragma once
#include <array>
#include <cmath>

namespace hay
{
enum Tone { Pluck, Bass, Keys, Bell, kTones };
inline const char* kToneNames[] = { "PLUCK", "BASS", "KEYS", "BELL" };

class Voices
{
public:
    void prepare (double sampleRate) { rate = (float) sampleRate; for (auto& v : voice) v = {}; }
    static constexpr int count = 16; std::array<float, count> bend = even();      // Verstimmung je Stimme von der Platine, 1 = genau
    int tone = Pluck;      // gilt ab der naechsten Note
    void on (int note, float velocity) { auto& v = voice[(size_t) (turn = (turn + 1) % count)]; v = {}; v.tone = tone; v.hit = velocity; v.note = note; v.step = 440.0f * std::pow (2.0f, ((float) note - 69.0f) / 12.0f) / rate; v.pure = v.step; const float hz = v.step * rate; v.gain = (0.16f + velocity * 0.2f) * std::min (1.0f, std::pow (330.0f / hz, 0.35f)); v.base = 220.0f + hz * 1.6f; v.bright = 1300.0f * velocity * velocity; v.env = 1; v.held = true; v.level = std::min (1.0f, tone == Bass ? std::pow (220.0f / hz, 0.3f) : tone == Bell ? std::pow (330.0f / hz, 0.25f) : std::pow (330.0f / hz, 0.3f)); }
    void off (int note) { for (auto& v : voice) if (v.note == note) v.held = false; }
    void silence() { for (auto& v : voice) v.held = false; }
    float next()
    {
        float sum = 0;
        for (size_t i = 0; i < voice.size(); ++i)
        {
            auto& v = voice[i]; if (v.note < 0) continue; v.step = v.pure * bend[i];
            if (v.tone != Pluck) { sum += other (v); continue; }
            v.amp += (v.held ? 1.0f - v.amp : -v.amp) * (v.held ? 140.0f : 28.0f) / rate; v.env *= 1.0f - 7.0f / rate; v.pluck += (0.4f - v.pluck) * 5.0f / rate;
            if (! v.held && v.amp < 0.0005f) { v.note = -1; continue; }
            v.phase += v.step; if (v.phase >= 1) v.phase -= 1; v.sub += v.step * 0.5f; if (v.sub >= 1) v.sub -= 1;
            const float x = 0.5f * sine (v.phase) + 0.42f * (4.0f * std::abs (v.phase - 0.5f) - 1.0f) + 0.2f * sine (v.sub);
            const float g = std::tan (3.14159f * std::min (0.4f, (v.base + v.bright * v.env) / rate)), k = 1.4f, a = 1 / (1 + g * (g + k)), hp = (x - (k + g) * v.s1 - v.s2) * a, bp = g * hp + v.s1; v.s1 = g * hp + bp; const float lp = g * bp + v.s2; v.s2 = g * bp + lp;
            sum += lp * v.amp * v.pluck * v.gain;
        }
        return std::tanh (sum) * 0.9f;
    }
private:
    static std::array<float, count> even() { std::array<float, count> a {}; a.fill (1.0f); return a; }
    struct V { int note = -1, tone = Pluck; float hit = 0, mod = 0, tine = 0, ring = 1; float phase = 0, sub = 0.25f, step = 0, pure = 0, level = 1, amp = 0, env = 0, gain = 0, bright = 0, base = 0, pluck = 1, s1 = 0, s2 = 0; bool held = false; };
    static float sine (float p) { return std::sin (6.2831853f * p); }
    static float turnBy (float& p, float step) { p += step; p -= (float) (int) p; return p; }
    static float saw (float p, float d)                                      // mit geglaetteter Kante, sonst klirrt es oben
    {
        float x = 2 * p - 1; if (p < d) { const float t = p / d; x -= t + t - t * t - 1; } else if (p > 1 - d) { const float t = (p - 1) / d; x -= t * t + t + t + 1; } return x;
    }
    float other (V& v)
    {
        const bool bell = v.tone == Bell; const float open = v.tone == Bass ? 260.0f : 420.0f, close = bell ? 5.0f : v.tone == Keys ? 16.0f : 30.0f;
        v.amp += (v.held ? 1.0f - v.amp : -v.amp) * (v.held ? open : close) / rate; if (! v.held && v.amp < 0.0005f) { v.note = -1; return 0; }
        turnBy (v.phase, v.step); const float hz = v.step * rate, level = 0.5f + 0.5f * v.hit;
        if (v.tone == Bass)
        {
            v.env *= 1.0f - 9.0f / rate; turnBy (v.sub, v.step); const float x = 0.5f * saw (v.phase, v.step) + 0.5f * sine (v.sub);
            const float g = std::tan (3.14159f * std::min (0.4f, (150.0f + hz * 1.3f + 1500.0f * v.hit * v.env) / rate)), k = 1.1f, a = 1 / (1 + g * (g + k)), hp = (x - (k + g) * v.s1 - v.s2) * a, bp = g * hp + v.s1; v.s1 = g * hp + bp; const float lp = g * bp + v.s2; v.s2 = g * bp + lp;
            return lp * v.amp * level * 0.32f * v.level;
        }
        if (bell)
        {
            v.env *= 1.0f - 5.0f / rate; v.ring *= 1.0f - 2.6f / rate; turnBy (v.mod, v.step * 3.5f); turnBy (v.tine, v.step * 2.0f);
            return (sine (v.phase + 0.22f * v.env * v.hit * sine (v.mod)) + 0.22f * v.env * sine (v.tine)) * v.amp * v.ring * level * 0.2f * v.level;
        }
        v.env *= 1.0f - 6.0f / rate; v.ring *= 1.0f - 1.3f / rate; turnBy (v.mod, v.step); turnBy (v.tine, v.step * 7.0f);
        return (sine (v.phase + (0.05f + 0.2f * v.env * v.hit) * sine (v.mod)) + (hz * 7 < rate * 0.4f ? 0.09f * v.env * v.env * v.hit * sine (v.tine) : 0.0f)) * v.amp * v.ring * level * 0.31f * v.level;
    }
    std::array<V, count> voice {}; int turn = 0; float rate = 44100;
};
} // namespace hay
