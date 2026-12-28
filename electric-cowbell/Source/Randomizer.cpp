#include "Randomizer.h"
#include "dsp/Engine.h"
#include <memory>

namespace zap
{
const char* soundName (Sound c)
{
    static const char* n[] = { "Any sound","Kick","Tom","Electro percussion","Laser","Sci-Fi","Metallic","Industrial","Experimental","Noise percussion" };
    return n[(int) c];
}
int keepGroupOf (int p)
{
    const auto& d = channelDefs()[(size_t) p]; if (! d.rnd) return -1;
    switch (d.group) { case Group::Tune: return kKeepTune; case Group::Env: return kKeepDecay; case Group::Osc: case Group::Filter: return kKeepTone; default: return kKeepMove; }
}

float Randomizer::loudness (const State& s, int channel)
{
    constexpr double fs = 48000; constexpr int block = 960;
    auto e = std::make_unique<Engine>();
    e->prepare (fs);
    State t = s; t.gl (gMaster) = 0; t.ch (channel, pMute) = 0; t.ch (channel, pSense) = 5; t.ch (channel, pPan) = 0; t.ch (channel, pOutput) = 7;
    e->setState (t); e->hit (channel, 1.0f);
    std::vector<float> L (block), R (block); float best = 0;
    for (int b = 0; b < 30; ++b)
    {
        e->render (L.data(), R.data(), block);
        double sum = 0; for (float x : L) sum += x * x;
        best = std::max (best, (float) std::sqrt (sum / block));
    }
    return best;
}

State Randomizer::generate (const State& base, const RandomRequest& rq)
{
    State out = base; const float far = std::min (1.0f, rq.amount / 0.8f), wild = rq.sound == Sound::Any ? std::max (0.0f, (rq.amount - 0.8f) / 0.2f) : 0.0f;
    for (int c = 0; c < 2; ++c)
    {
        if (! rq.channel[c]) continue;
        State bestTry = base; float bestLoud = -1;
        for (int attempt = 0; attempt < 10; ++attempt)
        {
            State target = base;
            if (rq.sound != Sound::Any) rollSound (target, c, rq.sound); else if (chance (wild)) rollWild (target, c); else rollMusical (target, c);
            State mixed = base;
            for (int p = 0; p < NumP; ++p)
            {
                const auto& d = channelDefs()[(size_t) p]; const int k = keepGroupOf (p), i = chParam (c, p);
                if (k < 0 || rq.keep[k] || far <= 0) continue;
                if (d.kind == Kind::Float) { const float a = toNorm (d, base.v[i]), b = toNorm (d, target.v[i]); mixed.v[i] = fromNorm (d, a + far * (b - a)); }
                else if (chance (far < 0.3f ? far * 0.3f : far)) mixed.v[i] = target.v[i]; // small steps rarely flip a switch
            }
            const float l = loudness (mixed, c);
            if (l > bestLoud) { bestLoud = l; bestTry = mixed; }
            if (l > 0.03f) break; // audible: take it
        }
        for (int p = 0; p < NumP; ++p) out.ch (c, p) = bestTry.ch (c, p);
    }
    return out;
}

void Randomizer::rollWild (State& t, int c) // no musical rules: everything goes, the ends of every range preferred
{
    auto set = [&] (int p, float v) { const auto& d = channelDefs()[(size_t) p]; t.ch (c, p) = std::clamp (v, d.lo, d.hi); };
    for (int p = 0; p < NumP; ++p)
    {
        const auto& d = channelDefs()[(size_t) p];
        if (! d.rnd) continue;
        if (d.kind == Kind::Float) set (p, fromNorm (d, edge (0, 1)));
        else set (p, std::floor (uni (0, (float) d.choices.size() - 0.001f)));
    }
    if (chance (0.8f)) set (pMode, (float) pick ({ 0.3f, 1.5f, 0.8f, 1.2f, 1.6f, 0.4f }));
    if (chance (0.75f)) set (pSwRange, uni (6, 10));
    if (chance (0.6f)) { set (pLfoDepth, uni (5, 10)); set (pLfoSpeed, uni (6, 10)); }
}
void Randomizer::rollMusical (State& t, int c) // anything, but with sensible relations
{
    auto set = [&] (int p, float v) { const auto& d = channelDefs()[(size_t) p]; t.ch (c, p) = std::clamp (v, d.lo, d.hi); };
    for (int p = 0; p < NumP; ++p) if (channelDefs()[(size_t) p].rnd) set (p, channelDefs()[(size_t) p].def);
    const int m = pick ({ 1.1f, 1.2f, 1.0f, 0.9f, 0.9f, 0.6f });
    set (pMode, (float) m);
    const float tune = uni (0.8f, 8.5f);
    set (pTune, tune);
    set (pDecay, uni (3.0f, 8.8f));
    set (pWidth, m == 5 ? uni (2, 9) : uni (0.5f, 9));
    set (pSwDir, chance (0.3f) ? kUp : kDown); set (pSwSpeed, uni (3.5f, 9));
    if (chance (0.8f)) set (pSwRange, t.ch (c, pSwDir) == kDown ? uni (0.8f, std::min (9.0f, 2.0f + tune)) : uni (0.5f, 5)); // room to fall needs a high start
    set (pLfoWave, chance (0.5f) ? kSquare : kTriangle); set (pLfoSpeed, uni (1, 10));
    if (chance (0.5f)) set (pLfoDepth, uni (0.8f, 6.5f));
    set (pSH, chance (0.18f) ? 1.0f : 0.0f);
    if (chance (0.4f)) set (xWave, (float) pick ({ 0, 1, 1, 1, 1 }));
    if (chance (0.3f)) set (xMix, uni (-0.8f, 0.8f));
    if (chance (0.35f)) set (xDetune, uni (-14, 14));
    if (chance (0.3f)) set (xFM, uni (0.1f, 0.7f));
    if (chance (0.25f)) set (xNoise, uni (0.05f, 0.5f));
}

void Randomizer::rollSound (State& t, int c, Sound what)
{
    auto set = [&] (int p, float v) { const auto& d = channelDefs()[(size_t) p]; t.ch (c, p) = std::clamp (v, d.lo, d.hi); };
    auto r = [&] (int p, float a, float b) { set (p, uni (a, b)); };
    auto sweep = [&] (float up, float lo, float hi) { set (pSwDir, chance (up) ? kUp : kDown); r (pSwRange, lo, hi); };
    auto lfo = [&] (float lo, float hi, float depthLo, float depthHi) { set (pLfoWave, chance (0.5f) ? kSquare : kTriangle); r (pLfoSpeed, lo, hi); r (pLfoDepth, depthLo, depthHi); };
    for (int p = 0; p < NumP; ++p) if (channelDefs()[(size_t) p].rnd) set (p, channelDefs()[(size_t) p].def);
    set (pSH, 0); r (pLfoSpeed, 1, 9);
    switch (what)
    {
        case Sound::Kick: // starts at 85-210 Hz, falls to 35-65 Hz
        {
            set (pMode, (float) pick ({ 5, 0.5f, 0, 1, 0, 0 }));
            r (pTune, 2.5f, 4.7f); set (pSwDir, kDown);
            const double endHz = uni (36, 62); set (pSwRange, (float) (2.0 * std::log2 (tuneHz (t.ch (c, pTune) * 0.1) / endHz)));
            if (t.ch (c, pMode) == 3) r (pTune, 0.4f, 1.3f);
            r (pSwSpeed, 5.6f, 7.8f); r (pDecay, 5.8f, 8.3f); r (pWidth, 0.5f, 4); if (chance (0.3f)) r (xNoise, 0.03f, 0.15f); if (chance (0.3f)) set (xWave, 1);
            break;
        }
        case Sound::Tom:
            set (pMode, (float) pick ({ 4, 0.8f, 1, 2, 0, 0 }));
            r (pTune, t.ch (c, pMode) == 3 ? 1.2f : 2.6f, t.ch (c, pMode) == 3 ? 4.0f : 6.0f); sweep (0, 0.6f, 2.6f); r (pSwSpeed, 3.8f, 6.5f); r (pDecay, 5.6f, 8.0f); r (pWidth, 1, 5);
            if (chance (0.4f)) r (xNoise, 0.03f, 0.2f);
            break;
        case Sound::Electro:
            set (pMode, (float) pick ({ 2, 1.5f, 2, 1.5f, 0.7f, 0.7f }));
            r (pTune, 4, 8.6f); sweep (0.2f, 0.5f, 5); if (chance (0.15f)) set (pSwRange, 0); r (pSwSpeed, 6, 9); r (pDecay, 3.2f, 6.2f); r (pWidth, 2, 8); set (pSH, chance (0.2f) ? 1.0f : 0.0f);
            if (chance (0.4f)) set (xWave, (float) pick ({ 0, 1, 1, 1, 1 })); if (chance (0.3f)) r (xFM, 0.1f, 0.5f);
            break;
        case Sound::Laser: // the wide, audible glide is the sound
            set (pMode, (float) pick ({ 2.5f, 2, 1, 0, 1.2f, 0 }));
            r (pTune, 7.6f, 10); sweep (0.17f, 6, 10); if (t.ch (c, pSwDir) == kUp) r (pTune, 2, 4.5f);
            r (pSwSpeed, 2.6f, 6); r (pDecay, 6.4f, 9); r (pWidth, 4, 10);
            if (chance (0.25f)) lfo (7, 10, 1.5f, 5);
            if (chance (0.4f)) r (xFM, 0.1f, 0.5f); if (chance (0.3f)) set (xWave, (float) pick ({ 0, 1, 1, 1, 1 }));
            break;
        case Sound::SciFi:
            set (pMode, (float) pick ({ 1, 2, 1, 0.7f, 1.5f, 0 }));
            r (pTune, 3.5f, 8.8f); sweep (0.5f, 2, 7); r (pSwSpeed, 1.5f, 5.5f); r (pDecay, 7, 9.4f); r (pWidth, 3, 9);
            lfo (4, 10, 3, 8); set (pSH, chance (0.4f) ? 1.0f : 0.0f); if (chance (0.4f)) r (xFM, 0.1f, 0.6f);
            break;
        case Sound::Metallic: // interaction of both oscillators
            set (pMode, (float) pick ({ 0, 2, 1.6f, 0.4f, 2.5f, 0 }));
            r (pTune, 4.8f, 9); sweep (0.4f, 0, 1.2f); r (pSwSpeed, 4, 8); r (pDecay, 5.5f, 8.8f); r (pWidth, 5, 10);
            if (chance (0.3f)) lfo (8.5f, 10, 1, 4);
            r (xDetune, -11, 11); if (chance (0.7f)) r (xFM, 0.2f, 0.75f); if (chance (0.3f)) set (xWave, 3);
            break;
        case Sound::Industrial:
            set (pMode, (float) pick ({ 0.3f, 2, 0.7f, 1, 2.2f, 1 }));
            r (pTune, 1.2f, 6); sweep (0.25f, 0.5f, 4.5f); r (pSwSpeed, 4.5f, 8.5f); r (pDecay, 5, 8); r (pWidth, 5, 10);
            if (chance (0.5f)) { lfo (8.5f, 10, 2, 7); set (pLfoWave, kSquare); }
            r (xNoise, 0, 0.6f); if (chance (0.7f)) set (xWave, (float) pick ({ 0, 0, 1, 1, 1.5f })); if (chance (0.6f)) r (xFM, 0.2f, 0.9f);
            break;
        case Sound::NoisePerc:
            set (pMode, (float) pick ({ 0, 0, 0, 0, 1, 6 }));
            r (pTune, 2.5f, 9.5f); sweep (0.35f, 0, 6); r (pSwSpeed, 4, 9); r (pDecay, 3.4f, 7.6f); r (pWidth, 2, 9); if (chance (0.2f)) lfo (6, 10, 2, 6);
            break;
        default: // Experimental
            if (chance (0.5f)) rollWild (t, c); else rollMusical (t, c);
            if (chance (0.5f)) set (pSH, 1);
            break;
    }
}
}
