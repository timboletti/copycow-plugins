#include "VoiceColour.h"
#include <algorithm>
#include <cmath>

namespace pitchfork
{
static constexpr double kPi = 3.14159265358979323846;

void FormantShifter::prepare (double fs)
{
    size = 1024; while (size < fs * 0.018) size *= 2;
    hop = size / 4; taps = size / 4; lifter = (int) (fs * 0.0016);
    twiddle.resize ((size_t) size / 2); reversed.resize ((size_t) size); window.resize ((size_t) size);
    for (int i = 0; i < size / 2; ++i) twiddle[(size_t) i] = std::polar (1.0f, (float) (-2 * kPi * i / size));
    int bits = 0; while ((1 << bits) < size) ++bits;
    for (int i = 0; i < size; ++i) { int r = 0; for (int k = 0; k < bits; ++k) if (i & (1 << k)) r |= 1 << (bits - 1 - k); reversed[(size_t) i] = r; window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * (i + 0.5) / size)); }
    a.assign ((size_t) size, {}); b.assign ((size_t) size, {});
    env.assign ((size_t) size / 2 + 1, 0); logGain.assign ((size_t) size / 2 + 1, 0);
    for (auto& h : hist) h.assign ((size_t) size * 2, 0);
    now.assign ((size_t) taps, 0); next.assign ((size_t) taps, 0);
    fadeInc = (float) (1.0 / (0.01 * fs));
    reset();
}

void FormantShifter::reset()
{
    for (auto& h : hist) std::fill (h.begin(), h.end(), 0.0f);
    std::fill (now.begin(), now.end(), 0.0f); std::fill (next.begin(), next.end(), 0.0f);
    order = 1.8f * (float) lifter; now.back() = next.back() = 1; pos = count = 0; active = 0; lastWarp = 1;
}

void FormantShifter::fft (std::vector<Cpx>& d, bool inverse) const
{
    for (int i = 0; i < size; ++i) if (const int j = reversed[(size_t) i]; j > i) std::swap (d[(size_t) i], d[(size_t) j]);
    for (int len = 2; len <= size; len *= 2)
        for (int s = 0, half = len / 2, step = size / len; s < size; s += len)
            for (int k = 0; k < half; ++k)
            {
                const Cpx w = twiddle[(size_t) (k * step)], &q = d[(size_t) (s + k + half)], p = d[(size_t) (s + k)];
                const float wi = inverse ? -w.imag() : w.imag();
                const Cpx t (q.real() * w.real() - q.imag() * wi, q.real() * wi + q.imag() * w.real());
                d[(size_t) (s + k + half)] = p - t; d[(size_t) (s + k)] = p + t;
            }
    if (inverse) for (auto& v : d) v /= (float) size;
}

void FormantShifter::design (float warp)
{
    const int half = size / 2;
    // L und R als Real- und Imaginaerteil: eine FFT liefert beide Spektren
    for (int i = 0; i < size; ++i) a[(size_t) i] = Cpx (hist[0][(size_t) (pos + i)], hist[1][(size_t) (pos + i)]) * window[(size_t) i];
    fft (a, false);
    float peak = 0;
    for (int k = 0; k <= half; ++k) { env[(size_t) k] = 0.5f * (std::norm (a[(size_t) k]) + std::norm (a[(size_t) ((size - k) % size)])); peak = std::max (peak, env[(size_t) k]); }
    std::swap (now, next);
    if (peak < 1.0e-9f) { std::fill (next.begin(), next.end(), 0.0f); next.back() = 1; return; }

    // Huellkurve: logarithmiertes Leistungsspektrum, geglaettet durch Liftern im Cepstrum
    const float floor = peak * 3.0e-5f; // -45 dB: Rauschboden und Luecken nicht hochziehen
    for (int k = 0; k <= half; ++k) b[(size_t) k] = std::log (env[(size_t) k] + floor);
    for (int k = half + 1; k < size; ++k) b[(size_t) k] = b[(size_t) (size - k)];
    fft (b, true);
    // Grenze an die Tonhoehe anpassen: hohe Stimmen brauchen staerkere Glaettung, tiefe erlauben feinere Formanten.
    // Der erste deutliche Gipfel im Cepstrum ist die Grundperiode.
    int period = 0; float best = 0.06f;
    for (int q = lifter; q < lifter * 8 && q < half; ++q) if (b[(size_t) q].real() > best) { best = b[(size_t) q].real(); period = q; }
    const float cut = period > 0 ? std::clamp (0.62f * (float) period, 0.8f * (float) lifter, 3.2f * (float) lifter) : 1.8f * (float) lifter;
    order += (cut - order) * 0.4f;
    for (int q = 1; q <= half; ++q) { const float r = (float) q / order, w = r < 0.6f ? 1.0f : r < 1.0f ? 0.5f + 0.5f * std::cos ((float) kPi * (r - 0.6f) / 0.4f) : 0.0f; b[(size_t) q] *= w; if (q < half) b[(size_t) (size - q)] *= w; }
    fft (b, false);

    float before = 0, after = 0;
    for (int k = 0; k <= half; ++k)
    {
        const float src = std::min ((float) k / warp, (float) half - 0.001f); const int i = (int) src; const float t = src - (float) i;
        const float e = b[(size_t) i].real() * (1 - t) + b[(size_t) i + 1].real() * t;
        const float g = std::clamp (0.5f * (e - b[(size_t) k].real()), -1.8f, 1.8f); // +-16 dB
        logGain[(size_t) k] = g; before += env[(size_t) k]; after += env[(size_t) k] * std::exp (2 * g);
    }
    const float level = std::clamp (0.5f * std::log ((before + 1.0e-12f) / (after + 1.0e-12f)), -2.8f, 2.8f); // gleiche Lautheit

    // Minimalphase ueber das gefaltete Cepstrum
    for (int k = 0; k <= half; ++k) b[(size_t) k] = logGain[(size_t) k] + level;
    for (int k = half + 1; k < size; ++k) b[(size_t) k] = b[(size_t) (size - k)];
    fft (b, true);
    for (int q = 1; q < half; ++q) { b[(size_t) q] *= 2.0f; b[(size_t) (size - q)] = 0; }
    fft (b, false);
    for (auto& v : b) v = std::polar (std::exp (v.real()), v.imag());
    fft (b, true);
    for (int i = 0; i < taps; ++i)
    {
        const float fade = i < taps / 2 ? 1.0f : 0.5f + 0.5f * (float) std::cos (kPi * (i - taps / 2) / (taps / 2));
        next[(size_t) (taps - 1 - i)] = b[(size_t) i].real() * fade;
    }
}

static inline float dot (const float* x, const float* h, int n)
{
    float s[8] {};
    for (int i = 0; i < n; i += 8) for (int k = 0; k < 8; ++k) s[k] += x[i + k] * h[i + k];
    return (s[0] + s[1]) + (s[2] + s[3]) + (s[4] + s[5]) + (s[6] + s[7]);
}

void FormantShifter::process (float* const* io, int n, float warp)
{
    const bool want = std::abs (warp - 1.0f) > 1.0e-4f;
    if (want) lastWarp = std::clamp (warp, 0.25f, 4.0f);
    for (int i = 0; i < n; ++i)
    {
        // Verlauf immer mitschreiben, damit das Zuschalten sofort stimmt
        for (int c = 0; c < 2; ++c) hist[c][(size_t) pos] = hist[c][(size_t) (pos + size)] = io[c][i];
        pos = (pos + 1) % size; // pos zeigt jetzt auf das aelteste Sample
        if (! want && active <= 0) { count = 0; continue; }
        if (count == 0) { design (want ? lastWarp : 1.0f); if (active <= 0) now = next; }
        const float t = (float) count / (float) hop;
        if (++count >= hop) count = 0;
        active = std::clamp (active + (want ? fadeInc : -fadeInc), 0.0f, 1.0f);
        for (int c = 0; c < 2; ++c)
        {
            const float* x = &hist[c][(size_t) (pos + size - taps)];
            const float y = (1 - t) * dot (x, now.data(), taps) + t * dot (x, next.data(), taps);
            io[c][i] += active * (y - io[c][i]);
        }
    }
}

//==============================================================================
static constexpr double kBias = 0.22;
static const double kTanhBias = std::tanh (kBias), kSlope = 1.0 - kTanhBias * kTanhBias;
/** Kennlinie mit Steigung 1 im Nullpunkt, davon abgezogen der lineare Teil; F ist die Stammfunktion. */
static double curve (double x) { return (std::tanh (x + kBias) - kTanhBias) / kSlope - x; }
static double integral (double x) { const double u = std::abs (x + kBias); return (u + std::log1p (std::exp (-2 * u)) - 0.6931471805599453 - kTanhBias * x) / kSlope - 0.5 * x * x; }

void TubeDrive::prepare (double fs) { smooth = 1 - std::exp (-1 / (0.015 * fs)); smoothFast = 1 - std::exp (-1 / (0.004 * fs)); dcCoef = std::exp (-2 * kPi * 8 / fs); reset(); }
void TubeDrive::reset() { value = 0; for (auto& c : ch) { c = {}; c.F = integral (0); } }

void TubeDrive::process (float* const* io, int n, float drive, bool fast)
{
    if (drive <= 0 && value == 0) return;
    const double coef = fast ? smoothFast : smooth;
    for (int i = 0; i < n; ++i)
    {
        value += (drive - value) * coef;
        if (drive <= 0 && value < 1.0e-4) { reset(); return; }
        const double gain = std::pow (10.0, 1.8 * value);                          // bis +36 dB
        const double level = (0.5 * (curve (0.3 * gain) - curve (-0.3 * gain)) + 0.3 * gain) / 0.3 * (1 + 0.4 * value); // Lautheit bei -10 dBFS halten
        const double wet = std::min (1.0, value * 20);
        for (int k = 0; k < 2; ++k)
        {
            auto& c = ch[k];
            const double x = io[k][i] * gain, F = integral (x), d = x - c.x;
            const double shaped = x + (std::abs (d) > 1.0e-4 ? (F - c.F) / d : curve (0.5 * (x + c.x)));
            c.x = x; c.F = F;
            c.dcOut = shaped - c.dcIn + dcCoef * c.dcOut; c.dcIn = shaped;         // Gleichanteil der Asymmetrie entfernen
            io[k][i] += (float) (wet * (c.dcOut / level - io[k][i]));
        }
    }
}

//==============================================================================
static double bessel0 (double x) { double s = 1, t = 1; for (int k = 1; k < 40; ++k) { t *= (x / (2 * k)) * (x / (2 * k)); s += t; } return s; }

template <int A> void Halfband<A>::prepare()
{
    // Gefenstertes sinc, Kaiser mit rund 90 dB Sperrdaempfung. Die Teilsumme wird auf genau 0,5 gebracht: Gleichanteil exakt 1
    constexpr int centre = 2 * A + 1; double sum = 0;
    for (int k = 0; k < taps; ++k)
    {
        const double d = 2 * k - centre, w = d / (centre + 1);
        h[(size_t) k] = std::sin (kPi * d / 2) / (kPi * d) * bessel0 (9.0 * std::sqrt (1 - w * w)) / bessel0 (9.0); sum += h[(size_t) k];
    }
    for (auto& v : h) v *= 0.5 / sum;
    reset();
}
template <int A> void Halfband<A>::reset() { upHist.fill (0); evenHist.fill (0); oddHist.fill (0); pu = pd = 0; }

template <int N> static inline double dotN (const double* x, const double* h)
{
    double s[4] {}; int i = 0;
    for (; i + 4 <= N; i += 4) for (int k = 0; k < 4; ++k) s[k] += x[i + k] * h[i + k];
    double r = (s[0] + s[1]) + (s[2] + s[3]);
    for (; i < N; ++i) r += x[i] * h[i];
    return r;
}

template <int A> void Halfband<A>::up (double x, double* two)
{
    upHist[(size_t) pu] = upHist[(size_t) (pu + taps)] = x; pu = (pu + 1) % taps;
    const double* w = &upHist[(size_t) pu];          // aeltestes zuerst, h ist symmetrisch
    two[0] = 2 * dotN<taps> (w, h.data()); two[1] = w[taps - 1 - A];
}

template <int A> double Halfband<A>::down (const double* two)
{
    evenHist[(size_t) pd] = evenHist[(size_t) (pd + taps)] = two[0]; oddHist[(size_t) pd] = oddHist[(size_t) (pd + taps)] = two[1]; pd = (pd + 1) % taps;
    return dotN<taps> (&evenHist[(size_t) pd], h.data()) + 0.5 * oddHist[(size_t) (pd + taps - 2 - A)];
}

void TubeDriveHQ::prepare (double fs)
{
    smooth = 1 - std::exp (-1 / (0.015 * fs)); smoothFast = 1 - std::exp (-1 / (0.004 * fs)); dcCoef = std::exp (-2 * kPi * 8 / fs);
    for (auto& c : ch) { c.outer.prepare(); c.inner.prepare(); }
    reset();
}

void TubeDriveHQ::reset()
{
    value = 0; pos = 0; idle = 4 * latency; level.fill (1); wet.fill (0);
    for (auto& c : ch) { c.outer.reset(); c.inner.reset(); c.dry.fill (0); c.driven.fill (0); c.x = c.hold = c.dcIn = c.dcOut = 0; c.F = integral (0); }
}

void TubeDriveHQ::process (float* const* io, int n, float drive, bool fast)
{
    const double coef = fast ? smoothFast : smooth;
    for (int i = 0; i < n; ++i, pos = (pos + 1) % latency)
    {
        const auto p = (size_t) pos;
        value += (drive - value) * coef;
        if (drive <= 0 && value < 1.0e-4) value = 0;
        idle = value > 0 ? 0 : std::min (idle + 1, 4 * latency);
        if (idle >= 4 * latency)
        {   // Drive steht auf 0 und die Filter sind leer: reine Verzoegerung
            if (wet[p] != 0 || ch[0].F != integral (0)) for (auto& c : ch) { c.outer.reset(); c.inner.reset(); c.x = c.hold = c.dcIn = c.dcOut = 0; c.F = integral (0); }
            level[p] = 1; wet[p] = 0;
            for (int k = 0; k < 2; ++k) { auto& c = ch[k]; const float in = io[k][i]; io[k][i] = c.dry[p]; c.dry[p] = in; c.driven[p] = in; }
            continue;
        }
        const double gain = std::pow (10.0, 1.8 * value);
        const double levelIn = (0.5 * (curve (0.3 * gain) - curve (-0.3 * gain)) + 0.3 * gain) / 0.3 * (1 + 0.4 * value);
        const double levelOut = level[p], wetOut = wet[p]; level[p] = levelIn; wet[p] = std::min (1.0, value * 20);
        for (int k = 0; k < 2; ++k)
        {
            auto& c = ch[k];
            const float in = io[k][i], dryOut = c.dry[p]; const double x = in * gain, drivenOut = c.driven[p]; c.dry[p] = in; c.driven[p] = x;
            double a[2], b[2], q[2]; c.outer.up (x, a);
            for (int s = 0; s < 2; ++s)
            {
                c.inner.up (a[s], b);
                for (double& v : b) { const double F = integral (v), d = v - c.x; const double bent = std::abs (d) > 1.0e-4 ? (F - c.F) / d : curve (0.5 * (v + c.x)); c.x = v; c.F = F; v = bent; }
                q[s] = c.hold; c.hold = c.inner.down (b);   // ein Sample bei doppelter Rate, damit die Latenz ganzzahlig wird
            }
            const double shaped = drivenOut + c.outer.down (q);
            c.dcOut = shaped - c.dcIn + dcCoef * c.dcOut; c.dcIn = shaped;
            io[k][i] = wetOut == 0 ? dryOut : dryOut + (float) (wetOut * (c.dcOut / levelOut - dryOut));
        }
    }
}
template class Halfband<TubeDriveHQ::stageA>;
template class Halfband<TubeDriveHQ::stageB>;
} // namespace pitchfork
