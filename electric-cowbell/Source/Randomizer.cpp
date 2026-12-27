#include "Randomizer.h"
#include "dsp/Engine.h"
#include <memory>

namespace zap
{
const char* characterName (Character c)
{
    static const char* n[] = { "Kick","Tom","Electro percussion","Laser","Sci-Fi","Metallic","Industrial","Experimental","Noise percussion" };
    return n[(int) c];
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

State Randomizer::generate (const State& base, const RandomRequest& rq, const Locks& locks)
{
    State out = base;
    for (int c = 0; c < 2; ++c)
    {
        if (! rq.channel[c]) continue;
        State bestTry = base; float bestLoud = -1;
        for (int attempt = 0; attempt < 10; ++attempt)
        {
            State target = base;
            rollChannel (target, base, c, rq);
            State mixed = base;
            for (int p = 0; p < NumP; ++p)
            {
                const auto& d = channelDefs()[(size_t) p];
                const int i = chParam (c, p);
                if (! d.rnd || locks.isLocked (i)) continue;
                if (d.kind == Kind::Float)
                {
                    const float a = toNorm (d, base.v[i]), b = toNorm (d, target.v[i]);
                    if (rq.amount > 0) mixed.v[i] = fromNorm (d, a + rq.amount * (b - a));
                }
                else if (chance (rq.amount)) mixed.v[i] = target.v[i];
            }
            const float l = loudness (mixed, c);
            if (l > bestLoud) { bestLoud = l; bestTry = mixed; }
            if (l > 0.03f) break; // audible: take it
        }
        for (int p = 0; p < NumP; ++p) out.ch (c, p) = bestTry.ch (c, p);
    }
    return out;
}

void Randomizer::rollChannel (State& t, const State& base, int c, const RandomRequest& rq)
{
    auto set = [&] (int p, float v) { const auto& d = channelDefs()[(size_t) p]; t.ch (c, p) = std::clamp (v, d.lo, d.hi); };
    if (rq.style == RandomStyle::Character) { rollCharacter (t, c, rq.character); return; }

    if (rq.style == RandomStyle::Subtle)
    {
        std::normal_distribution<float> g (0.0f, 0.07f);
        for (int p = 0; p < NumP; ++p)
        {
            const auto& d = channelDefs()[(size_t) p];
            if (! d.rnd) continue;
            if (d.kind == Kind::Float)
            {
                if (d.ext && std::abs (base.ch (c, p) - d.def) < 1e-6f) continue; // leave unused extras unused
                set (p, fromNorm (d, toNorm (d, base.ch (c, p)) + g (rng)));
            }
            else if (p == pLfoWave && base.ch (c, p) != 1.0f && chance (0.1f)) set (p, 2.0f - base.ch (c, p));
        }
        return;
    }

    if (rq.style == RandomStyle::Extreme)
    {
        for (int p = 0; p < NumP; ++p) // no musical rules: everything goes, the ends of every range preferred
        {
            const auto& d = channelDefs()[(size_t) p];
            if (! d.rnd) continue;
            if (d.kind == Kind::Float) set (p, fromNorm (d, edge (0, 1)));
            else set (p, std::floor (uni (0, (float) d.choices.size() - 0.001f)));
        }
        if (chance (0.8f)) set (pMode, (float) pick ({ 0.3f, 1.5f, 0.8f, 1.2f, 1.6f, 0.4f }));
        if (chance (0.75f)) { set (pSwDir, chance (0.5f) ? 0.0f : 2.0f); set (pSwRange, uni (6, 10)); }
        if (chance (0.6f)) { set (pLfoWave, chance (0.5f) ? 0.0f : 2.0f); set (pLfoDepth, uni (5, 10)); set (pLfoSpeed, uni (6, 10)); }
        if (chance (0.8f)) set (xAttack, uni (0, 5));
        if (chance (0.5f)) { set (xFType, (float) pick ({ 0, 1, 0.8f, 1.4f })); set (xFRes, uni (0.75f, 1)); set (xFCut, fromNorm (channelDefs()[xFCut], uni (0.3f, 0.85f))); }
        return;
    }

    // FULL: anything, but with sensible relations
    const int m = pick ({ 1.1f, 1.2f, 1.0f, 0.9f, 0.9f, 0.6f });
    set (pMode, (float) m);
    const float tune = uni (0.8f, 8.5f);
    set (pTune, tune);
    set (pDecay, uni (3.0f, 8.8f));
    set (pWidth, m == 5 ? uni (2, 9) : uni (0.5f, 9));
    const int dir = pick ({ 0.25f, 0.2f, 0.55f });
    set (pSwDir, (float) dir);
    set (pSwRange, dir == 2 ? uni (0.8f, std::min (9.0f, 2.0f + tune)) : uni (0.5f, 5)); // room to fall needs a high start
    set (pSwSpeed, uni (3.5f, 9));
    set (pLfoWave, (float) pick ({ 0.25f, 0.5f, 0.25f }));
    set (pLfoSpeed, uni (1, 10)); set (pLfoDepth, uni (0.8f, 6.5f));
    set (pSH, chance (0.18f) ? 1.0f : 0.0f);
    for (int p = xWave1; p < NumP; ++p) if (channelDefs()[(size_t) p].rnd) set (p, channelDefs()[(size_t) p].def);
    if (chance (0.3f)) set (xWave1, (float) pick ({ 0, 1, 1, 1, 1 }));
    if (chance (0.3f)) set (xWave2, (float) pick ({ 0, 1, 1, 1, 1 }));
    if (chance (0.3f)) set (xMix, uni (-0.8f, 0.8f));
    if (chance (0.35f)) set (xDetune, uni (-14, 14));
    if (chance (0.3f)) set (xFM, uni (0.1f, 0.7f));
    if (chance (0.25f)) set (xNoise, uni (0.05f, 0.5f));
    if (chance (0.3f)) set (xPhase, 1);
    if (chance (0.12f)) set (xAttack, uni (2, 40));
    if (chance (0.25f)) set (xHold, uni (5, 90));
    if (chance (0.4f)) set (xCurve, uni (-0.8f, 0.8f));
    if (chance (0.4f)) { set (xPAmt, uni (4, 36) * (chance (0.85f) ? 1.0f : -1.0f)); set (xPTime, uni (3, 60)); }
    if (chance (0.4f)) { set (xFType, (float) (1 + pick ({ 1, 0.7f, 0.9f }))); set (xFCut, fromNorm (channelDefs()[xFCut], uni (0.3f, 0.85f))); set (xFRes, uni (0.1f, 0.85f)); set (xFEnv, uni (-2, 3.5f)); if (chance (0.5f)) set (xFDrive, uni (0.1f, 0.7f)); }
    if (chance (0.35f)) { set (xL2Wave, (float) pick ({ 1, 1, 1, 1, 1, 1 })); set (xL2Rate, fromNorm (channelDefs()[xL2Rate], uni (0.3f, 0.95f))); set (xL2Depth, uni (0.1f, 0.6f)); set (xL2Dest, (float) pick ({ 1, 1, 1, 0.7f, 0.5f })); }
    if (chance (0.2f)) set (xSHMode, 1);
    set (xSHAmt, uni (0.3f, 2));
    set (xDrift, uni (0, 0.35f));
    if (chance (0.4f)) set (xSat, uni (0.1f, 0.6f));
    if (chance (0.25f)) set (xClip, uni (0.1f, 0.6f));
    if (chance (0.3f)) set (xSpread, uni (0.15f, 0.8f));
}

void Randomizer::rollCharacter (State& t, int c, Character ch)
{
    auto set = [&] (int p, float v) { const auto& d = channelDefs()[(size_t) p]; t.ch (c, p) = std::clamp (v, d.lo, d.hi); };
    auto r = [&] (int p, float a, float b) { set (p, uni (a, b)); };
    auto cut = [&] (float loHz, float hiHz) { set (xFCut, loHz * std::pow (hiHz / loHz, uni (0, 1))); };
    for (int p = 0; p < NumP; ++p) if (channelDefs()[(size_t) p].rnd) set (p, channelDefs()[(size_t) p].def);
    set (pLfoWave, 1); set (pSH, 0); r (pLfoSpeed, 1, 9); r (pLfoDepth, 1, 5);
    switch (ch)
    {
        case Character::Kick: // starts at 85-210 Hz, falls to 35-65 Hz
        {
            set (pMode, (float) pick ({ 5, 0.5f, 0, 1, 0, 0 }));
            r (pTune, 2.5f, 4.7f); set (pSwDir, 2);
            const double endHz = uni (36, 62); set (pSwRange, (float) (2.0 * std::log2 (tuneHz (t.ch (c, pTune) * 0.1) / endHz)));
            if (t.ch (c, pMode) == 3) r (pTune, 0.4f, 1.3f);
            r (pSwSpeed, 5.6f, 7.8f); r (pDecay, 5.8f, 8.3f); r (pWidth, 0.5f, 4);
            { if (chance (0.6f)) { r (xPAmt, 6, 26); r (xPTime, 4, 22); } set (xPhase, 1); if (chance (0.6f)) r (xSat, 0.1f, 0.5f); if (chance (0.4f)) r (xClip, 0.1f, 0.5f); if (chance (0.4f)) r (xHold, 5, 60); r (xCurve, -0.4f, 0.6f); }
            break;
        }
        case Character::Tom:
            set (pMode, (float) pick ({ 4, 0.8f, 1, 2, 0, 0 }));
            r (pTune, t.ch (c, pMode) == 3 ? 1.2f : 2.6f, t.ch (c, pMode) == 3 ? 4.0f : 6.0f); set (pSwDir, 2); r (pSwRange, 0.6f, 2.6f); r (pSwSpeed, 3.8f, 6.5f); r (pDecay, 5.6f, 8.0f); r (pWidth, 1, 5);
            { if (chance (0.4f)) r (xNoise, 0.03f, 0.2f); if (chance (0.4f)) r (xSat, 0.05f, 0.35f); r (xDrift, 0, 0.3f); if (chance (0.3f)) r (xSpread, 0.1f, 0.4f); }
            break;
        case Character::Electro:
            set (pMode, (float) pick ({ 2, 1.5f, 2, 1.5f, 0.7f, 0.7f }));
            r (pTune, 4, 8.6f); set (pSwDir, (float) pick ({ 0.3f, 0.25f, 1 })); r (pSwRange, 0.5f, 5); r (pSwSpeed, 6, 9); r (pDecay, 3.2f, 6.2f); r (pWidth, 2, 8); set (pSH, chance (0.2f) ? 1.0f : 0.0f);
            { if (chance (0.4f)) { r (xPAmt, 5, 30); r (xPTime, 2, 20); } if (chance (0.4f)) { set (xFType, 3); cut (400, 5000); r (xFRes, 0.3f, 0.7f); } if (chance (0.3f)) r (xSat, 0.1f, 0.5f); }
            break;
        case Character::Laser: // the wide, audible glide is the sound
            set (pMode, (float) pick ({ 2.5f, 2, 1, 0, 1.2f, 0 }));
            r (pTune, 7.6f, 10); set (pSwDir, (float) pick ({ 0.2f, 0, 1 })); if (t.ch (c, pSwDir) == 0) r (pTune, 2, 4.5f);
            r (pSwRange, 6, 10); r (pSwSpeed, 2.6f, 6); r (pDecay, 6.4f, 9); r (pWidth, 4, 10);
            if (chance (0.25f)) { set (pLfoWave, chance (0.5f) ? 0.0f : 2.0f); r (pLfoSpeed, 7, 10); r (pLfoDepth, 1.5f, 5); }
            { if (chance (0.4f)) r (xFM, 0.1f, 0.5f); if (chance (0.4f)) { set (xFType, 1); cut (1500, 9000); r (xFRes, 0.4f, 0.8f); } if (chance (0.4f)) r (xSpread, 0.2f, 0.7f); }
            break;
        case Character::SciFi:
            set (pMode, (float) pick ({ 1, 2, 1, 0.7f, 1.5f, 0 }));
            r (pTune, 3.5f, 8.8f); set (pSwDir, (float) pick ({ 1, 0.4f, 1 })); r (pSwRange, 2, 7); r (pSwSpeed, 1.5f, 5.5f); r (pDecay, 7, 9.4f); r (pWidth, 3, 9);
            set (pLfoWave, chance (0.5f) ? 0.0f : 2.0f); r (pLfoSpeed, 4, 10); r (pLfoDepth, 3, 8); set (pSH, chance (0.4f) ? 1.0f : 0.0f);
            { set (xSHMode, chance (0.4f) ? 1.0f : 0.0f); if (chance (0.6f)) { set (xL2Wave, (float) pick ({ 1, 1, 1, 1, 1, 1.5f })); set (xL2Rate, uni (3, 40)); r (xL2Depth, 0.2f, 0.6f); set (xL2Dest, (float) pick ({ 0.6f, 1, 1, 0.8f, 0.6f })); } r (xSpread, 0.2f, 0.8f); }
            break;
        case Character::Metallic: // interaction of both oscillators
            set (pMode, (float) pick ({ 0, 2, 1.6f, 0.4f, 2.5f, 0 }));
            r (pTune, 4.8f, 9); set (pSwDir, (float) pick ({ 0.25f, 1, 0.35f })); r (pSwRange, 0.1f, 1.2f); r (pSwSpeed, 4, 8); r (pDecay, 5.5f, 8.8f); r (pWidth, 5, 10);
            if (chance (0.3f)) { set (pLfoWave, chance (0.5f) ? 0.0f : 2.0f); r (pLfoSpeed, 8.5f, 10); r (pLfoDepth, 1, 4); }
            { r (xDetune, -11, 11); if (chance (0.7f)) r (xFM, 0.2f, 0.75f); if (chance (0.5f)) { set (xFType, (float) (2 + pick ({ 1, 1 }))); cut (900, 6000); r (xFRes, 0.3f, 0.8f); } if (chance (0.3f)) set (xWave1, 3); r (xSpread, 0, 0.6f); }
            break;
        case Character::Industrial:
            set (pMode, (float) pick ({ 0.3f, 2, 0.7f, 1, 2.2f, 1 }));
            r (pTune, 1.2f, 6); set (pSwDir, (float) pick ({ 0.3f, 0.5f, 1 })); r (pSwRange, 0.5f, 4.5f); r (pSwSpeed, 4.5f, 8.5f); r (pDecay, 5, 8); r (pWidth, 4, 10);
            if (chance (0.5f)) { set (pLfoWave, 0); r (pLfoSpeed, 8.5f, 10); r (pLfoDepth, 2, 7); }
            { r (xSat, 0.4f, 1); r (xClip, 0.2f, 0.8f); r (xNoise, 0, 0.5f); if (chance (0.6f)) { set (xFType, (float) (1 + pick ({ 1, 0.3f, 1 }))); cut (300, 4000); r (xFRes, 0.3f, 0.85f); r (xFDrive, 0.3f, 1); } if (chance (0.5f)) r (xFM, 0.2f, 0.8f); }
            break;
        case Character::NoisePerc:
            set (pMode, (float) pick ({ 0, 0, 0, 0, 1, 6 }));
            r (pTune, 2.5f, 9.5f); set (pSwDir, (float) pick ({ 0.4f, 0.5f, 1 })); r (pSwRange, 1, 6); r (pSwSpeed, 4, 9); r (pDecay, 3.4f, 7.6f); r (pWidth, 2, 9);
            { if (chance (0.75f)) { set (xFType, (float) (1 + pick ({ 0.3f, 1, 1 }))); cut (500, 9000); r (xFRes, 0.1f, 0.8f); r (xFEnv, -2, 2); } if (chance (0.3f)) { set (xL2Wave, 4); set (xL2Rate, uni (15, 90)); r (xL2Depth, 0.4f, 1); set (xL2Dest, 3); } r (xSpread, 0, 0.7f); }
            break;
        default: // Experimental
        {
            RandomRequest q; q.style = chance (0.5f) ? RandomStyle::Extreme : RandomStyle::Full;
            rollChannel (t, t, c, q);
            if (chance (0.5f)) set (pSH, 1);
            break;
        }
    }
}
}
