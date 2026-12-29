#include "Modulation.h"

namespace pitchfork
{
void ModulationEngine::prepare (double sr) { fs = sr; reset(); }

void ModulationEngine::reset()
{
    freeBeats = freePos = lfoPos = seconds = trigPos = frozenPos = hostStartCycle = 0;
    expectedPpq = -1; trigCount = 0; lastCycle = 0;
    triggered = wasFrozen = wasPlaying = false; first = true;
    envL = envR = {}; moodL = moodR = {}; lastL = lastR = incL = incR = fast = slow = 0; hold = counter = 0;
}

float ModulationEngine::quantise (float st, Scale s)
{
    if (s == Scale::off) return st;
    static constexpr int masks[] = { 0, 0xFFF, 0b101010110101, 0b010110101101, 0b001010010101, 0b000010000001 };
    const int mask = masks[(size_t) s];
    float best = 0, dist = 1.0e9f;
    for (int k = (int) std::floor (st) - 7; k <= (int) std::ceil (st) + 7; ++k)
        if ((mask >> (((k % 12) + 12) % 12)) & 1)
            if (const float d = std::abs (st - (float) k); d < dist) { dist = d; best = (float) k; }
    return best;
}

/** Stetiges Rauschen von -1 bis 1, je Einheit von t ein neuer Wert. */
static float smoothNoise (uint32_t seed, uint32_t id, double t)
{
    const double k = std::floor (t); const auto u = (float) (t - k), s = u * u * (3 - 2 * u); const auto i = (uint32_t) (int64_t) k;
    return randBi (seed, id, i) * (1 - s) + randBi (seed, id, i + 1) * s;
}

float ModulationEngine::target (const ModParams& p, double pos, double beats, double secs, bool& active) const
{
    float y = 0;
    const double cyc = std::floor (pos);
    const auto cycle = (uint32_t) (int64_t) cyc;
    float x = (float) (pos - cyc);
    const int every = std::max (1, p.every);
    const auto idx = (int64_t) cyc;
    active = ((idx % every) + every) % every == every - 1; // "Every 4": im jeweils letzten der vier Zyklen
    if (active)
    {
        if (p.humanize > 0) x = std::clamp (x + 0.03f * p.humanize * randBi (p.seed, 41, cycle) * std::min (1.0f, 8 * std::min (x, 1 - x)), 0.0f, 1.0f);
        // STONED bleibt in manchen Vierteln des Durchlaufs haengen, DRUNK torkelt vor und hinter den Beat. Anfang und Ende bleiben stehen.
        if (p.stoned > 0) if (const auto q = (uint32_t) std::min (3, (int) (x * 4)); rand01 (p.seed, 51, cycle * 4 + q) < 0.4f * p.stoned) x = 0.25f * (float) q + 0.001f;
        if (p.drunk > 0) x = std::clamp (x + 0.07f * p.drunk * smoothNoise (p.seed, 52, pos * 3) * std::min (1.0f, 6 * std::min (x, 1 - x)), 0.0f, 1.0f);
        y = evaluateMutated (curve, x, p.mutate, p.seed);
        const auto cell = (uint32_t) std::min (7, (int) (x * 8));
        if (p.stepChance > 0 && rand01 (p.seed, 42, cycle * 8 + cell) < p.stepChance) y = randBi (p.seed, 43, cycle * 8 + cell);
        if (p.humanize > 0) y *= 1.0f + 0.4f * p.humanize * randBi (p.seed, 44, cycle * 8 + cell);
        y *= p.depth;
    }
    if (p.lfoDepth > 0)
    {
        const double lp = p.lfoSync ? beats / p.lfoBeats : lfoPos;
        const float t = (float) (lp - std::floor (lp));
        float l = 0;
        switch (p.lfoShape)
        {
            case 0: l = std::sin (6.2831853f * t); break;
            case 1: l = t < .25f ? 4 * t : t < .75f ? 2 - 4 * t : 4 * t - 4; break;
            case 2: l = 1 - 2 * t; break;
            case 3: l = t < .5f ? 1.0f : -1.0f; break;
            default: l = randBi (p.seed, 45, (uint32_t) (int64_t) std::floor (lp)); break;
        }
        y += p.lfoDepth * l;
    }
    float st = y * p.range;
    if (p.drift > 0) // langsames Bandleiern, bis +-60 Cent
    {
        const double d = secs * 0.7, k = std::floor (d); const auto t = (float) (d - k), u = t * t * (3 - 2 * t);
        st += 0.6f * p.drift * (randBi (p.seed, 46, (uint32_t) (int64_t) k) * (1 - u) + randBi (p.seed, 46, (uint32_t) (int64_t) k + 1) * u);
    }
    if (active && p.spaced > 0) // einzelne Viertel springen eine Oktave hoch und schweben zurueck
    {
        const float x4 = std::min (3.9999f, (float) (pos - cyc) * 4); const auto q = (uint32_t) x4;
        if (rand01 (p.seed, 53, cycle * 4 + q) < 0.55f * p.spaced) { const float t = std::clamp ((x4 - (float) q - 0.3f) / 0.7f, 0.0f, 1.0f); st += 12 * (1 - t * t * (3 - 2 * t)); }
    }
    return st * p.motion;
}

float ModulationEngine::sway (const ModParams& p, double pos, double secs, int ch) const
{
    float st = 0;
    if (p.drunk > 0) // schwankt und trifft ab und zu daneben
    {
        st += 0.45f * p.drunk * smoothNoise (p.seed, 54, secs * 1.6);
        const auto cell = (uint32_t) (int64_t) std::floor (pos * 8); if (rand01 (p.seed, 55, cell) < 0.3f) st += 0.9f * p.drunk * randBi (p.seed, 56, cell);
    }
    if (p.stoned > 0) st -= p.stoned * (0.35f + 0.35f * smoothNoise (p.seed, 57, secs * 0.4));
    if (p.spaced > 0) st += (ch == 0 ? -1.0f : 1.0f) * p.spaced * (0.12f + 0.25f * smoothNoise (p.seed, 58, secs * 0.35));
    return st * p.motion;
}

float ModulationEngine::stagger (Mood& m, float x, const ModParams& p) const
{
    const float dt = (float) (controlStep / fs);
    if (p.stoned > 0) { m.lag += (x - m.lag) * (1 - std::exp (-dt / (0.22f * p.stoned))); x = m.lag; } else m.lag = x;
    if (p.drunk > 0)  // Feder: schiesst rund ein Drittel ueber das Ziel und pendelt sich ein
    {
        constexpr float w = 26, damping = 0.33f; m.v += dt * (w * w * (x - m.y) - 2 * damping * w * m.v); m.y += dt * m.v;
        x += std::min (1.0f, 1.5f * p.drunk) * (m.y - x);
    }
    else { m.y = x; m.v = 0; }
    return x;
}

float ModulationEngine::envelope (Env& e, float x, const ModParams& p) const
{
    const float dt = (float) (controlStep * 1000.0 / fs);
    auto coef = [dt] (float ms) { return ms <= 0.01f ? 1.0f : 1.0f - std::exp (-dt / ms); };
    e.y += (x - e.y) * coef (std::abs (x) > std::abs (e.y) ? p.attackMs : p.releaseMs);
    const float s = coef (0.5f * p.smoothMs);
    e.s1 += (e.y - e.s1) * s;
    e.s2 += (e.s1 - e.s2) * s;
    if (std::abs (e.s2) < 1.0e-5f && std::abs (e.s1) < 1.0e-5f && x == 0.0f && std::abs (e.y) < 1.0e-5f) e = {};
    return e.s2;
}

void ModulationEngine::process (const ModParams& params, const Transport& t, const float* in, float* L, float* R, uint8_t* resync, int n)
{
    ModParams p = params;
    const float smoothing = 1.0f - std::exp (-(float) controlStep / (float) ((params.fast ? 0.004 : 0.012) * fs));
    auto glide = [&] (float& state, float target) { state = first || std::abs (target - state) < 1.0e-4f ? target : state + (target - state) * smoothing; return state; };
    const double bpm = t.bpm > 1 ? t.bpm : 120.0, beatInc = bpm / 60.0 / fs;
    // Transportsprung oder Start: freie Position an den Host angleichen
    if (t.playing)
    {
        if (! wasPlaying) { hostStartCycle = p.sync ? std::floor (t.ppq / p.cycleBeats) : 0; hostStartPpq = t.ppq; if (! p.sync) freePos = 0; }
        freeBeats = t.ppq;
    }
    wasPlaying = t.playing;

    const float aFast = 1.0f - std::exp (-1.0f / (float) (0.001 * fs)), aSlow = 1.0f - std::exp (-1.0f / (float) (0.06 * fs));

    for (int i = 0; i < n; ++i)
    {
        resync[i] = 0;
        if (p.trigger == Trigger::audio)
        {
            const float a = std::abs (in[i]);
            fast += (a - fast) * aFast; slow += (a - slow) * aSlow;
            if (hold > 0) --hold;
            else if (fast > p.triggerThreshold * 0.5f && fast > 2.0f * slow)
            {
                triggered = true; trigPos = 0; ++trigCount; hold = (int) (0.05 * fs); resync[i] = 1;
                counter = 0;
            }
        }
        if (counter == 0)
        {
            p.range = glide (sm.range, params.range); p.offset = glide (sm.offset, params.offset); p.depth = glide (sm.depth, params.depth);
            p.motion = glide (sm.motion, params.motion); p.mutate = glide (sm.mutate, params.mutate);
            const double inc = p.sync ? beatInc / p.cycleBeats : p.cycleHz / fs;
            if (p.rateMoves && p.sync) hostStartCycle = std::floor (hostStartPpq / p.cycleBeats);
            double pos;
            bool ended = false;
            if (p.trigger == Trigger::audio)
            {
                // Zyklen ab Trigger; vor dem ersten Trigger ruht die Kurve an ihrem Ende
                double q = triggered ? trigPos : 0.999999;
                if (! p.loop && q >= 1.0) { q = 0.999999; ended = true; }
                pos = q + p.phase;
                // "Every" zaehlt hier die Trigger
                if (p.every > 1) pos = (pos - std::floor (pos)) + (double) (trigCount - 1);
            }
            else
            {
                double q = p.sync ? freeBeats / p.cycleBeats : freePos;
                if (! p.loop && q - (t.playing ? hostStartCycle : 0) >= 1.0) { q = (t.playing ? hostStartCycle : 0) + 0.999999; ended = true; }
                pos = ended ? q : q + p.phase;
            }
            if (p.freeze) { if (! wasFrozen) frozenPos = pos; pos = frozenPos; }
            wasFrozen = p.freeze;

            pos += 1.0e-9; // Rundungsfehler der Host-Position duerfen den Zyklusanfang nicht verschieben
            const long cyc = (long) std::floor (pos);
            // Springt Rate auf einen anderen Notenwert, aendert sich die Zyklusnummer mitten in der Kurve. Das ist kein neuer Zyklus.
            const bool jumped = p.rateMoves && p.sync && p.trigger == Trigger::host && p.cycleBeats != lastBeats && (pos - std::floor (pos)) * p.cycleBeats > 1.5 * controlStep * beatInc;
            if (! first && cyc != lastCycle && ! jumped) resync[i] = 1;
            lastCycle = cyc; lastBeats = p.cycleBeats;

            bool active = true, activeR = true;
            const float a = target (p, pos, freeBeats, seconds, active);
            const float b = p.stereoPhase > 0 ? target (p, pos + p.stereoPhase, freeBeats, seconds, activeR) : a;
            displayPhase = (float) (pos - std::floor (pos)); displayActive = active;

            float qa = quantise (a, p.scale) + p.offset, qb = quantise (b, p.scale) + p.offset;
            const bool mood = p.drunk > 0 || p.stoned > 0 || p.spaced > 0;
            if (mood) { qa += sway (p, pos, seconds, 0); qb += sway (p, pos, seconds, 1); }
            if (first) { envL = { qa, qa, qa }; envR = { qb, qb, qb }; moodL = { qa, qa, 0 }; moodR = { qb, qb, 0 }; }
            const float sp = 0.5f * p.stereoSpread;
            const float nl = stagger (moodL, envelope (envL, qa, p), p) - sp, nr = stagger (moodR, envelope (envR, qb, p), p) + sp;
            if (first) { lastL = nl; lastR = nr; first = false; }
            incL = (nl - lastL) / controlStep; incR = (nr - lastR) / controlStep;
            // Endwerte exakt treffen, damit "0" wirklich 0 bleibt
            if (nl == lastL) incL = 0;
            if (nr == lastR) incR = 0;
            trigPos += inc * controlStep; 
            counter = controlStep;
            targetL = nl; targetR = nr;
        }
        lastL += incL; lastR += incR;
        if (--counter == 0) { lastL = targetL; lastR = targetR; }
        L[i] = lastL; R[i] = lastR;

        freeBeats += beatInc;
        if (! p.freeze) { if (! p.sync) freePos += p.cycleHz / fs; }
        lfoPos += p.lfoHz / fs;
        seconds += 1.0 / fs;
    }
}
} // namespace pitchfork
