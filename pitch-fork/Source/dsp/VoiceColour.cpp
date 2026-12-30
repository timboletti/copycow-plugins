#include "VoiceColour.h"
#include <algorithm>
#include <cmath>

namespace pitchfork
{
static constexpr double kPi = 3.14159265358979323846;

void RealFft::prepare (int size)
{
    half = size / 2; const auto n = (size_t) half;
    order.resize (n); zr.assign (n, 0); zi.assign (n, 0); cosine.clear(); sine.clear(); turnR.resize (n + 1); turnI.resize (n + 1);
    int bits = 0; while ((1 << bits) < half) ++bits;
    for (int i = 0; i < half; ++i) { int r = 0; for (int k = 0; k < bits; ++k) if (i & (1 << k)) r |= 1 << (bits - 1 - k); order[(size_t) i] = r; }
    for (int h = 4; h < half; h *= 2) for (int k = 0; k < h; ++k) { cosine.push_back ((float) std::cos (kPi * k / h)); sine.push_back ((float) -std::sin (kPi * k / h)); }
    for (int k = 0; k <= half; ++k) { turnR[(size_t) k] = (float) std::cos (kPi * k / half); turnI[(size_t) k] = (float) -std::sin (kPi * k / half); }
}

void RealFft::run()
{
    float* __restrict r = zr.data(); float* __restrict m = zi.data();
    for (int s = 0; s < half; s += 4)          // die ersten beiden Stufen brauchen keine Multiplikation
    {
        const float ar = r[s] + r[s + 1], ai = m[s] + m[s + 1], br = r[s] - r[s + 1], bi = m[s] - m[s + 1];
        const float cr = r[s + 2] + r[s + 3], ci = m[s + 2] + m[s + 3], dr = r[s + 2] - r[s + 3], di = m[s + 2] - m[s + 3];
        r[s] = ar + cr; m[s] = ai + ci; r[s + 2] = ar - cr; m[s + 2] = ai - ci; r[s + 1] = br + di; m[s + 1] = bi - dr; r[s + 3] = br - di; m[s + 3] = bi + dr;
    }
    const float* c = cosine.data(); const float* q = sine.data();
    for (int h = 4; h < half; c += h, q += h, h *= 2)
        for (int s = 0; s < half; s += 2 * h)
        {
            float* __restrict ur = r + s; float* __restrict ui = m + s; float* __restrict vr = ur + h; float* __restrict vi = ui + h;
            for (int k = 0; k < h; ++k)
            {
                const float tr = vr[k] * c[k] - vi[k] * q[k], ti = vr[k] * q[k] + vi[k] * c[k];
                vr[k] = ur[k] - tr; vi[k] = ui[k] - ti; ur[k] += tr; ui[k] += ti;
            }
        }
}

void RealFft::forward (const float* x, float* re, float* im)
{
    for (int i = 0; i < half; ++i) { const int j = order[(size_t) i]; zr[(size_t) i] = x[2 * j]; zi[(size_t) i] = x[2 * j + 1]; }
    run();
    re[0] = zr[0] + zi[0]; im[0] = 0; re[half] = zr[0] - zi[0]; im[half] = 0;
    for (int k = 1; k < half; ++k)
    {
        const auto a = (size_t) k, b = (size_t) (half - k);
        const float er = 0.5f * (zr[a] + zr[b]), ei = 0.5f * (zi[a] - zi[b]), dr = 0.5f * (zi[a] + zi[b]), di = 0.5f * (zr[b] - zr[a]);
        re[k] = er + dr * turnR[a] - di * turnI[a]; im[k] = ei + dr * turnI[a] + di * turnR[a];
    }
}

void RealFft::inverse (const float* re, const float* im, float* x)
{
    const float scale = 0.5f / (float) half;
    for (int i = 0; i < half; ++i)             // konjugiert hinein und heraus: dieselbe Vorwaertsrechnung
    {
        const int k = order[(size_t) i], b = half - k; const auto a = (size_t) k;
        const float er = re[k] + re[b], ei = im[k] - im[b], dr = re[k] - re[b], di = im[k] + im[b];
        const float hr = dr * turnR[a] + di * turnI[a], hi = di * turnR[a] - dr * turnI[a];
        zr[(size_t) i] = (er - hi) * scale; zi[(size_t) i] = -(ei + hr) * scale;
    }
    run();
    for (int i = 0; i < half; ++i) { x[2 * i] = zr[(size_t) i]; x[2 * i + 1] = -zi[(size_t) i]; }
}

//==============================================================================
void FormantShifter::prepare (double fs)
{
    size = 1024; while (size < fs * 0.018) size *= 2;
    hop = size / 4; taps = size / 4; lifter = (int) (fs * 0.0016);
    fft.prepare (size); window.resize ((size_t) size);
    for (int i = 0; i < size; ++i) window[(size_t) i] = (float) (0.5 - 0.5 * std::cos (2 * kPi * (i + 0.5) / size));
    frame.assign ((size_t) size, 0); for (auto* v : { &env, &logGain, &re, &im, &smoothed }) v->assign ((size_t) size / 2 + 1, 0);
    for (auto& h : hist) h.assign ((size_t) size * 2, 0);
    now.assign ((size_t) taps, 0); next.assign ((size_t) taps, 0); mixed.assign ((size_t) taps, 0);
    fadeInc = (float) (1.0 / (0.01 * fs));
    reset();
}

void FormantShifter::reset()
{
    for (auto& h : hist) std::fill (h.begin(), h.end(), 0.0f);
    std::fill (now.begin(), now.end(), 0.0f); std::fill (next.begin(), next.end(), 0.0f);
    order = 1.8f * (float) lifter; now.back() = next.back() = 1; pos = count = quiet = 0; active = 0; lastWarp = 1;
}

void FormantShifter::design (float warp)
{
    const int half = size / 2;
    auto silent = [this] { std::swap (now, next); std::fill (next.begin(), next.end(), 0.0f); next.back() = 1; };
    if (quiet >= size) { silent(); return; }   // nichts zu hoeren, also auch nichts zu rechnen

    float peak = 0; std::fill (env.begin(), env.end(), 0.0f);
    for (auto& h : hist)
    {
        for (int i = 0; i < size; ++i) frame[(size_t) i] = h[(size_t) (pos + i)] * window[(size_t) i];
        fft.forward (frame.data(), re.data(), im.data());
        for (int k = 0; k <= half; ++k) env[(size_t) k] += re[(size_t) k] * re[(size_t) k] + im[(size_t) k] * im[(size_t) k];
    }
    for (float e : env) peak = std::max (peak, e);
    if (peak < 1.0e-9f) { silent(); return; }
    std::swap (now, next);

    // Huellkurve: logarithmiertes Leistungsspektrum, geglaettet durch Liftern im Cepstrum
    const float floor = peak * 3.0e-5f; // -45 dB: Rauschboden und Luecken nicht hochziehen
    for (int k = 0; k <= half; ++k) re[(size_t) k] = std::log (env[(size_t) k] + floor);
    std::fill (im.begin(), im.end(), 0.0f); fft.inverse (re.data(), im.data(), frame.data());
    // Grenze an die Tonhoehe anpassen: hohe Stimmen brauchen staerkere Glaettung, tiefe erlauben feinere Formanten.
    // Der erste deutliche Gipfel im Cepstrum ist die Grundperiode.
    int period = 0; float best = 0.06f;
    for (int q = lifter; q < lifter * 8 && q < half; ++q) if (frame[(size_t) q] > best) { best = frame[(size_t) q]; period = q; }
    const float cut = period > 0 ? std::clamp (0.62f * (float) period, 0.8f * (float) lifter, 3.2f * (float) lifter) : 1.8f * (float) lifter;
    order += (cut - order) * 0.4f;
    for (int q = 1; q <= half; ++q) { const float r = (float) q / order, w = r < 0.6f ? 1.0f : r < 1.0f ? 0.5f + 0.5f * std::cos ((float) kPi * (r - 0.6f) / 0.4f) : 0.0f; frame[(size_t) q] *= w; if (q < half) frame[(size_t) (size - q)] *= w; }
    fft.forward (frame.data(), smoothed.data(), im.data());

    float before = 0, after = 0;
    for (int k = 0; k <= half; ++k)
    {
        const float src = std::min ((float) k / warp, (float) half - 0.001f); const int i = (int) src; const float t = src - (float) i;
        const float e = smoothed[(size_t) i] * (1 - t) + smoothed[(size_t) i + 1] * t;
        const float g = std::clamp (0.5f * (e - smoothed[(size_t) k]), -1.8f, 1.8f); // +-16 dB
        logGain[(size_t) k] = g; before += env[(size_t) k]; after += env[(size_t) k] * std::exp (2 * g);
    }
    const float level = std::clamp (0.5f * std::log ((before + 1.0e-12f) / (after + 1.0e-12f)), -2.8f, 2.8f); // gleiche Lautheit

    // Minimalphase ueber das gefaltete Cepstrum
    for (auto& g : logGain) g += level;
    std::fill (im.begin(), im.end(), 0.0f); fft.inverse (logGain.data(), im.data(), frame.data());
    for (int q = 1; q < half; ++q) { frame[(size_t) q] *= 2.0f; frame[(size_t) (size - q)] = 0; }
    fft.forward (frame.data(), re.data(), im.data());
    for (size_t k = 0; k < re.size(); ++k) { const float m = std::exp (re[k]), p = im[k]; re[k] = m * std::cos (p); im[k] = m * std::sin (p); }
    fft.inverse (re.data(), im.data(), frame.data());
    for (int i = 0; i < taps; ++i)
    {
        const float fade = i < taps / 2 ? 1.0f : 0.5f + 0.5f * (float) std::cos (kPi * (i - taps / 2) / (taps / 2));
        next[(size_t) (taps - 1 - i)] = frame[(size_t) i] * fade;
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
        quiet = std::max (std::abs (io[0][i]), std::abs (io[1][i])) < 1.0e-8f ? std::min (quiet + 1, 4 * size) : 0;
        pos = (pos + 1) % size; // pos zeigt jetzt auf das aelteste Sample
        if (! want && active <= 0) { count = 0; continue; }
        if (count == 0) { design (want ? lastWarp : 1.0f); if (active <= 0) now = next; }
        const float t = (float) count / (float) hop;
        if (++count >= hop) count = 0;
        active = std::clamp (active + (want ? fadeInc : -fadeInc), 0.0f, 1.0f);
        if (quiet >= 2 * size) continue;       // beide Filter reichen nur noch durch
        // Mischung der beiden Filter einmal rechnen, dann beide Kanaele hindurch
        const float* __restrict p = now.data(); const float* __restrict q = next.data(); float* __restrict h = mixed.data();
        for (int k = 0; k < taps; ++k) h[k] = p[k] + t * (q[k] - p[k]);
        for (int c = 0; c < 2; ++c) io[c][i] += active * (dot (&hist[c][(size_t) (pos + size - taps)], h, taps) - io[c][i]);
    }
}

//==============================================================================
static constexpr double kBias = 0.22;
static const double kTanhBias = std::tanh (kBias), kSlope = 1.0 - kTanhBias * kTanhBias;
/** Kennlinie mit Steigung 1 im Nullpunkt, davon abgezogen der lineare Teil; F ist die Stammfunktion. */
static double curve (double x) { return (std::tanh (x + kBias) - kTanhBias) / kSlope - x; }
static double integral (double x) { const double u = std::abs (x + kBias); return (u + std::log1p (std::exp (-2 * u)) - 0.6931471805599453 - kTanhBias * x) / kSlope - 0.5 * x * x; }

void DriveGain::update (double value)
{
    if (value == at) return;                                                       // Regler steht: nichts neu zu rechnen
    at = value; gain = std::pow (10.0, 1.8 * value);                               // bis +36 dB
    level = (0.5 * (curve (0.3 * gain) - curve (-0.3 * gain)) + 0.3 * gain) / 0.3 * (1 + 0.4 * value); // Lautheit bei -10 dBFS halten
}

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
        gain.update (value); const double level = gain.level;
        const double wet = std::min (1.0, value * 20);
        for (int k = 0; k < 2; ++k)
        {
            auto& c = ch[k];
            const double x = io[k][i] * gain.gain, F = integral (x), d = x - c.x;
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
        gain.update (value); const double levelIn = gain.level;
        const double levelOut = level[p], wetOut = wet[p]; level[p] = levelIn; wet[p] = std::min (1.0, value * 20);
        for (int k = 0; k < 2; ++k)
        {
            auto& c = ch[k];
            const float in = io[k][i], dryOut = c.dry[p]; const double x = in * gain.gain, drivenOut = c.driven[p]; c.dry[p] = in; c.driven[p] = x;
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
