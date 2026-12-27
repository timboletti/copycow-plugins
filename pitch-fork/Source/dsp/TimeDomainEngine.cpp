#include "PitchEngines.h"

namespace pitchfork
{
void TimeDomainEngine::prepare (double sr)
{
    fs = sr;
    auto ms = [sr] (double v) { return v * sr / 1000.0; };
    lo = std::max (ms (cfg.minMs), (double) SincReader::ahead + 2);
    hiSearch = ms (cfg.maxMs);
    nominal = (int) std::lround ((lo + hiSearch) / 2);
    hi = cfg.tape ? ms (6000.0) : hiSearch;
    fadeLen = std::max (16, (int) ms (cfg.fadeMs));
    corr = (int) ms (8.0);
    minJump = (int) ms (2.0);
    stride = std::max (2, (int) std::lround (sr / 12000.0));
    neutralWait = (int) ms (cfg.tape ? 250.0 : 5.0);
    for (auto& r : ring) r.prepare ((size_t) (hi * 1.2 + hiSearch * 2 + corr + 8 * fadeLen + 1024));
    SincReader::get();
    start();
}

void TimeDomainEngine::start()
{
    // Ringpuffer bleibt gefuellt: Altes wird waehrend der Vorlaufzeit der Voice nicht hoerbar.
    w = 0;
    for (auto& h : head) { h = {}; h.d = nominal; }
}

double TimeDomainEngine::similarity (double a, double b, int step, int mask) const
{
    const int64_t pa = w - (int64_t) a, pb = w - (int64_t) b;
    float xy = 0, yy = 1.0e-9f;
    for (int k = 0; k < corr; k += step)
    {
        float x = 0, y = 0;
        if (mask & 1) { x += ring[0][pa - k]; y += ring[0][pb - k]; }
        if (mask & 2) { x += ring[1][pa - k]; y += ring[1][pb - k]; }
        xy += x * y; yy += y * y;
    }
    return xy / std::sqrt (yy);
}

double TimeDomainEngine::search (double from, double a, double b, int mask) const
{
    double best = -1.0e30, pos = (a + b) / 2;
    const double far = std::max (std::abs (a - from), std::abs (b - from)) + 1.0;
    for (double c = a; c <= b; c += stride)
    {
        // Bei gleichwertigen Treffern den weiteren Sprung nehmen: weniger Spleisse pro Sekunde
        double s = similarity (from, c, stride, mask);
        s += 0.04 * std::abs (s) * std::abs (c - from) / far;
        if (s > best) { best = s; pos = c; }
    }
    const double mid = pos; best = -1.0e30;
    for (double c = std::max (a, mid - stride); c <= std::min (b, mid + stride); c += 1.0) if (const double s = similarity (from, c, std::max (1, stride / 2), mask); s > best) { best = s; pos = c; }
    return pos;
}

void TimeDomainEngine::jump (Head& h, double target, int length)
{
    h.dOld = h.d; h.d = target; h.fade = h.fadeLen = std::max (8, length);
}

void TimeDomainEngine::advance (Head& h, float ratio, bool resync, int mask)
{
    const double delta = 1.0 - (double) ratio;
    h.d += delta;
    if (h.fade > 0) { h.dOld += delta; --h.fade; }
    h.neutral = ratio == 1.0f ? h.neutral + 1 : 0;
    if (h.fade > 0) return;

    // Beim schnellen Hochpitchen darf der ausblendende Kopf den Schreibkopf nicht ueberholen
    const int len = delta < 0 ? std::min (fadeLen, (int) (0.35 * hiSearch / -delta)) : fadeLen;
    const double floorDelay = lo + std::max (0.0, -delta) * len;

    if (((cfg.tape && resync) || h.neutral >= neutralWait) && h.d != (double) nominal && floorDelay < nominal)
        jump (h, nominal, fadeLen);
    else if (h.d < floorDelay)
    {
        // Suchbereich auf 45 ms begrenzen (reicht fuer eine Periode ab 22 Hz), haelt die Lastspitze klein
        const double a = std::min (std::max ({ floorDelay, h.d + minJump, hiSearch - 0.045 * fs }) + minJump, hiSearch - 1);
        jump (h, search (h.d, a, hiSearch, mask) + (h.d - std::floor (h.d)), len);
    }
    else if (h.d > hi)
        jump (h, cfg.tape ? (double) nominal : search (h.d, lo, h.d - minJump, mask) + (h.d - std::floor (h.d)), len);
}

float TimeDomainEngine::read (const Head& h, int ch, float ratio) const
{
    const auto& sinc = SincReader::get();
    // Harte Untergrenze: nie jenseits des Schreibkopfs lesen
    auto at = [&] (double d) { return sinc.read (ring[ch], (double) w - std::max (d, (double) SincReader::ahead), ratio); };
    float y = at (h.d);
    if (h.fade > 0)
    {
        const float t = (float) h.fade / (float) h.fadeLen, g = 0.5f - 0.5f * std::cos (3.14159265f * t); // Anteil alter Kopf
        y += g * (at (h.dOld) - y);
    }
    return y;
}

void TimeDomainEngine::process (const EngineBlock& b)
{
    for (int i = 0; i < b.n; ++i)
    {
        ++w; // w = Index des neuesten Samples
        ring[0][w] = b.in[0][i];
        ring[1][w] = b.in[1][i];
        const float rl = b.ratioOut[0][i], rr = b.ratioOut[1][i];
        const bool sync = b.resyncOut[i] != 0;
        if (rl == rr && head[0] == head[1]) { advance (head[0], rl, sync, 3); head[1] = head[0]; } // Stereobild bleibt gekoppelt
        else
        {
            advance (head[0], rl, sync, 1);
            advance (head[1], rr, sync, 2);
            if (rl == rr && head[0].fade == 0 && head[1].fade == 0) { if (head[0].d != head[1].d) { jump (head[1], head[0].d, fadeLen); } else head[1] = head[0]; }
        }
        // Fast stehendes Band: ausblenden, sonst bliebe ein Gleichspannungswert stehen
        auto level = [this] (float r) { return cfg.tape && r < 0.05f ? r * 20.0f : 1.0f; };
        b.out[0][i] = level (rl) * read (head[0], 0, rl);
        b.out[1][i] = level (rr) * read (head[1], 1, rr);
    }
}
} // namespace pitchfork
