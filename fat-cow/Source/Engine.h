// FAT-COW: Klang. Weg des Signals: Sub abzweigen, Baender teilen, je Band TILT, Verzerrer, TILT zurueck, mischen.
// Alles laeuft in der Ueberabtastung, dadurch bleiben Sub, Dry und Wet phasengleich.
// HQ: doppelt so hohe Ueberabtastung (8-fach), DIODE und TAPE rechnen als Schaltung und als Magnetband (Analog.h).
#pragma once
#include "CowDsp.h"
#include "Analog.h"

namespace fat {

enum Type { Fold, Diode, Tape, Octave, Glue, kTypes };
inline const char* const kTypeNames[kTypes] = { "FOLD", "DIODE", "TAPE", "OCTAVE", "GLUE" };
inline const char* const kCowNames[3] = { "CALF", "COW", "BULL" };
inline const char* const kBandNames[3] = { "LOW", "MID", "HIGH" };

struct Band { float fat = 0; int type = 0, cow = 0; };
struct Settings
{
    Band band[3];                       // bei einem Band gilt band[1]
    float tilt = 0.5f, bias = 0.5f, tone = 0.5f, sub = 0.35f, mix = 1, out = 0.5f, splitLow = 160, splitHigh = 1800;
    bool automatic = true, multi = false, on = true, hq = false;
};
inline double driveDb (float fat, int type, int cow) { static const double top[] = { 22, 32, 42 }, octave[] = { 15, 20, 26 }; return fat * (type == Octave ? octave : top)[cow]; }
inline double subHz (float v) { return 40 + v * 160; }

// Die 15 Kennlinien als Tabelle: Wert und Stammfunktion. Die Stammfunktion braucht das Anti-Aliasing (ADAA).
class Curves
{
public:
    static const Curves& get() { static const Curves c; return c; }
    static double raw (int type, int cow, double z)
    {
        auto tri = [] (double v) { const double p = v - 4 * std::floor ((v + 1) / 4); return p < 1 ? p : 2 - p; };
        switch (type)
        {
            case Fold:   return cow == 0 ? std::sin (z) : cow == 1 ? tri (z) : std::sin (2.4 * std::sin (1.1 * z));
            case Diode:  return cow == 0 ? std::tanh (z) : cow == 1 ? z / std::pow (1 + std::pow (std::abs (z), 6.0), 1.0 / 6) : z > 0 ? std::tanh (1.6 * z) : 0.5 * std::tanh (3.2 * z);
            case Tape:   return cow == 0 ? z / std::sqrt (1 + z * z) : cow == 1 ? std::tanh (z + 0.22 * std::tanh (z) * std::tanh (z)) : 2 / cow::pi * std::atan (cow::pi / 2 * (1.5 * z + 0.35 * std::tanh (z) * std::tanh (z)));
            case Octave: return cow == 0 ? std::tanh (1.5 * (z + std::sqrt (z * z + 0.0025)) * 0.5) : cow == 1 ? std::tanh (1.4 * std::sqrt (z * z + 0.0009)) : tri (1.6 * std::abs (z));
            default:     { const double c = cow::clamp (z, -1, 1); return cow == 2 ? c : cow == 1 ? 1.5 * c - 0.5 * c * c * c : Preamp::still (z); }
        }
    }
    double value (int id, double z) const { double u; const Node* n = find (id, z, u); return n[0].f + (n[1].f - n[0].f) * u; }
    double area (int id, double z) const
    {
        double u; const Node* n = find (id, z, u); const double u2 = u * u, u3 = u2 * u;   // Hermite, Steigung = Kennlinie
        return n[0].F * (2 * u3 - 3 * u2 + 1) + n[1].F * (3 * u2 - 2 * u3) + h * (n[0].f * (u3 - 2 * u2 + u) + n[1].f * (u3 - u2));
    }
    static constexpr double range = 80;
private:
    struct Node { double F, f; };
    static constexpr int per = 64, count = (int) (2 * range) * per + 2; static constexpr double h = 1.0 / per;
    std::vector<Node> node;
    Curves() : node ((size_t) (count * kTypes * 3))
    {
        for (int id = 0; id < kTypes * 3; ++id)
        {
            double F = 0; Node* n = node.data() + id * count;
            for (int i = 0; i < count; ++i)
            {
                const double z = i * h - range; n[i] = { F, raw (id / 3, id % 3, z) };
                double s = 0; for (int k = 0; k < 4; ++k) s += (raw (id / 3, id % 3, z + h * k / 4) + 4 * raw (id / 3, id % 3, z + h * (k + 0.5) / 4) + raw (id / 3, id % 3, z + h * (k + 1) / 4)) / 24; F += s * h;
            }
        }
    }
    const Node* find (int id, double z, double& u) const { const double p = (cow::clamp (z, -range, range) + range) * per; const int i = std::min ((int) p, count - 2); u = p - i; return node.data() + id * count + i; }
};

struct Shaper
{
    double last = 0, area = 0; int id = -1;
    void set (int newId) { if (newId != id) { id = newId; area = Curves::get().area (id, last); } }
    double tick (double z)
    {
        const auto& c = Curves::get(); z = cow::clamp (z, -Curves::range, Curves::range); const double d = z - last, a = c.area (id, z);
        const double y = std::abs (d) > 1.0e-3 ? (a - area) / d : c.value (id, 0.5 * (z + last)); last = z; area = a; return y;
    }
};

// Ruhekennlinien von Schaltung und Band, nur fuer Ruhelage und erwartete Lautheit
class StillCurves
{
public:
    static const StillCurves& get() { static const StillCurves c; return c; }
    double value (int type, int cow, double z) const { const auto& t = v[(size_t) (type == Tape ? 3 + cow : cow)]; const double p = (cow::clamp (z, -range, range) + range) * per; const int i = std::min ((int) p, count - 2); return t[(size_t) i] + (t[(size_t) i + 1] - t[(size_t) i]) * (p - i); }
private:
    static constexpr double range = 80; static constexpr int per = 32, count = (int) (2 * range) * per + 1; std::array<std::vector<double>, 6> v;
    StillCurves()
    {
        for (int id = 0; id < 6; ++id) { v[(size_t) id].resize ((size_t) count); for (int i = 0; i < count; ++i) { const double z = (double) i / per - range; v[(size_t) id][(size_t) i] = id < 3 ? diode (diodeSpec (id), z) : tape (tapeSpec (id - 3), z); } }
    }
    static double diode (const DiodeSpec& s, double z)
    {
        const int k = z < 0; const double in = std::abs (z) * s.volt; double lo = 0, hi = in; for (int i = 0; i < 60; ++i) { const double m = 0.5 * (lo + hi); (m + s.ohm * 2 * s.is[k] * std::sinh (std::min (300.0, m / s.vt[k])) > in ? hi : lo) = m; } return (k ? -lo : lo) / s.volt;
    }
    static double tape (const TapeSpec& s, double z)
    {
        double sum = 0; for (int i = 0; i < 16; ++i) sum += Langevin::exact ((z + s.skew + s.bias * std::sin ((i + 0.5) / 8 * cow::pi)) / s.a); return (1 - s.deep) * sum / 16 + s.deep * Langevin::exact ((z + s.skew) / s.a);
    }
};

// Ein Verzerrer mit allem, was er sich merkt. Je Kanal zwei davon, damit ein Wechsel ueberblenden kann
struct Cell
{
    enum Kind { Curve, Circuit, Magnet, Iron }; Preamp iron; Shaper shaper; DiodeCircuit diode; TapeCore tape; cow::Lag lag; int kind = Curve, delay = 0; double last = 0;
    void prepare (double fs) { diode.prepare (fs); tape.prepare (fs); iron.prepare (fs); shaper = {}; lag = {}; kind = Curve; delay = 0; last = 0; }
    // total = Verzoegerung, die alle Wege haben. Der Kondensator bringt einen Teil davon selbst mit
    void start (int id, bool hq, int total, double fs, double from, double offset)
    {
        const int type = id / 3, cow = id % 3; kind = type == Glue && cow == 0 ? Iron : hq && type == Diode ? Circuit : hq && type == Tape ? Magnet : Curve; last = from; lag = {}; delay = total;
        if (kind == Circuit) { diode.set (cow); delay = total - std::min (total, (int) std::lround (0.5 * fs / (2 * cow::pi * diodeSpec (cow).corner()))); }
        else if (kind == Magnet) { tape.set (cow); delay = total - std::min (total, (int) std::lround (0.000013 * fs)); } else if (kind == Iron) iron.reset (offset); else { shaper.id = -1; shaper.last = from; shaper.set (id); }
    }
    double tick (double z) { last = z; const double y = kind == Curve ? shaper.tick (z) : kind == Circuit ? diode.tick (z) : kind == Iron ? iron.tick (z) : tape.tick (z); return delay ? lag.tick (y, delay) : y; }
};

// Werte eines Bandes, einmal je 32 Samples berechnet, dazwischen linear
struct BandPlan { int id = 0, type = 0, cow = 0; double gain = 1, offset = 0, rest = 0, blend = 0, norm = 1, low = 1, damp = 1, punch = 0, wear = 0; };

struct Channel
{
    cow::Shelf pre, post, lowPre, lowPost; Cell cell[2]; int cur = 0; cow::Lag through; cow::Lowpass1 dc, damp; double fast = 0, slow = 0;
    void prepare (double fs) { pre = post = lowPre = lowPost = {}; for (auto& c : cell) c.prepare (fs); cur = 0; through = {}; dc = damp = {}; fast = slow = 0; }
};

class Engine
{
public:
    cow::Resampler quality[2]; cow::Tap dry[4], wet[4]; std::atomic<int> tapPos { 0 }; std::atomic<float> level { 0 }; std::atomic<float> loudness { 1 };

    void prepare (double sampleRate)
    {
        sr = sampleRate; const int stages = sr <= 50000 ? 2 : sr <= 100000 ? 1 : 0; for (int q = 0; q < 2; ++q) quality[q].prepare (stages + q);
        total = std::max ((int) std::ceil (quality[0].own() - 1.0e-6), (int) std::ceil (quality[1].own() + (double) spare / quality[1].factor - 1.0e-6)); quality[0].align (total, 0); quality[1].align (total, spare);
        started = false; nap.reset(); Curves::get(); StillCurves::get(); Langevin::get(); for (auto& d : bypass) d.fill (0); bypassPos = 0; gate = {}; match.reset(); build();
    }
    // Alles, was von der Rechenrate abhaengt. Fordert keinen Speicher an, darf also im Betrieb laufen
    void build()
    {
        auto& rs = quality[gate.hq]; rs.reset(); fs = sr * rs.factor; hold = gate.hq ? spare : 0; ironFor = 0; peak = 0;
        subSplit = {}; lowSplit = {}; highSplit = {}; lowAlign = subLow = subHigh = {}; for (auto& t : tone) t = {}; for (auto& v : view) v = {}; for (auto& e : ear) e = {}; for (auto& f : flat) f = {}; match.in = match.out = 0;
        for (int b = 0; b < 4; ++b) { fading[b] = 0; for (auto& c : ch[(size_t) b]) { c.prepare (fs); c.cell[0].start (to[b].id, gate.hq, hold, fs, 0, to[b].offset); } }
        inPeak = 0; guard = 1; inFall = std::exp (-1 / fs); guardUp = 1 - std::exp (-1 / (0.03 * fs));
        cTilt = cow::Shelf::coef (900, fs); cTone = cow::Shelf::coef (900, fs); cIron = cow::Shelf::coef (170, fs); cDc = cow::Shelf::coef (12, fs); cEarL = cow::Shelf::coef (80, fs); cEarH = cow::Shelf::coef (1500, fs);
        up = 1 - std::exp (-1 / (0.0004 * fs)); down = 1 - std::exp (-1 / (0.02 * fs)); slowC = 1 - std::exp (-1 / (0.045 * fs));
    }
    int latency() const { return total; }

    void process (float* l, float* r, int n, const Settings& s)
    {
        if (nap.off && s.on) { nap.off = false; build(); gate.open = 0; gate.wait = (int) (0.03 * sr); }   // aus dem Schlaf: leer anfangen, kurz einschwingen, dann einblenden
        const bool quiet = Nap::silent (l, r, n), asleep = nap.rest (quiet, n, sr) && gate.open >= 1; double offsets[4]; for (int b = 0; b < 4; ++b) offsets[b] = to[b].offset;
        const double openBefore = started ? gate.open : 1, openAfter = gate.plan (s.hq, started, n, sr, [this] { build(); }); auto& rs = quality[gate.hq]; plan (s, n); float* io[] = { l, r }; float raw[2][32];
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { bypass[(size_t) c][(size_t) bypassPos] = io[c][i]; raw[c][i] = bypass[(size_t) c][(size_t) ((bypassPos - total) & 511)]; } bypassPos = (bypassPos + 1) & 511; }
        nap.off = nap.off || (! s.on && P.on <= 0 && Q.on <= 0);
        if (nap.off || (asleep && openAfter >= 1))
        {
            for (int c = 0; c < 2; ++c) for (int i = 0; i < n; ++i) io[c][i] = nap.off ? raw[c][i] : 0.0f;
            const double hush = std::exp (-n / (1.8 * sr)); match.in *= hush; match.out *= hush; inPeak *= std::exp (-n / sr);
            for (int b = 0; b < 4; ++b) { if (std::abs (offsets[b] - to[b].offset) > 1.0e-12) for (auto& c : ch[(size_t) b]) c.cell[c.cur].start (to[b].id, gate.hq, hold, fs, to[b].offset, to[b].offset); from[b] = to[b]; fading[b] = std::max (0, fading[b] - n * rs.factor); }
            P = Q; peak = 0; level.store (0, std::memory_order_relaxed); return;
        }

        juce::dsp::AudioBlock<float> block (io, 2, (size_t) n); auto upBlock = rs.os->processSamplesUp (block); float* x[] = { upBlock.getChannelPointer (0), upBlock.getChannelPointer (1) };
        const int m = n * rs.factor; const double step = 1.0 / m, matchC = 1 - std::exp (-1 / (1.8 * fs)); int tap = tapPos.load (std::memory_order_relaxed);
        const bool doMulti = P.multi > 0 || Q.multi > 0, doSingle = P.multi < 1 || Q.multi < 1; double top = 0;
        for (int i = 0; i < m; ++i)
        {
            const double u = (i + 1) * step; auto mixOf = [u] (double a, double b) { return a + (b - a) * u; };
            const double mm = mixOf (P.multi, Q.multi), mix = mixOf (P.mix, Q.mix), sub = mixOf (P.sub, Q.sub), toneHi = mixOf (P.toneHi, Q.toneHi), toneLo = mixOf (P.toneLo, Q.toneLo), out = mixOf (P.out, Q.out), ag = mixOf (P.match, Q.match); double fade[4]; for (int b = 0; b < 4; ++b) fade[b] = fading[b] > 0 ? 1.0 - (double) (fading[b] - i) / fadeLength : 1.0;
            const bool show = i % rs.factor == rs.factor - 1; double earIn = 0, earOut = 0;
            for (int c = 0; c < 2; ++c)
            {
                const auto C = (size_t) c; const double in = x[c][i]; double low, high; subSplit[C].tick (in, subCoef, low, high); low *= sub; high = in + (high - in) * sub;
                double D = 0, W = 0;
                if (doSingle)
                {
                    const double w = band (3, c, high, u, fade[3], top); D += high * (1 - mm); W += w * (1 - mm);
                    if (c == 0) { const double seen = view[3].tick (w, cTone, toneHi / toneLo) * toneLo; if (show) { dry[3].put (tap, high + low); wet[3].put (tap, (low + high * (1 - mix) + seen * mix * ag) * out); } }   // Bild mit TONE und OUT
                }
                if (doMulti)
                {
                    double b0, rest, b1, b2; lowSplit[C].tick (high, lowCoef, b0, rest); b0 = lowAlign[C].allpass (b0, highCoef); highSplit[C].tick (rest, highCoef, b1, b2); const double b[] = { b0, b1, b2 };
                    low += (subHigh[C].allpass (subLow[C].allpass (low, lowCoef), highCoef) - low) * mm;   // Sub bekommt dieselbe Phasendrehung
                    for (int k = 0; k < 3; ++k) { const double w = band (k, c, b[k], u, fade[k], top); D += b[k] * mm; W += w * mm; if (c == 0) { const double seen = view[k].tick (w, cTone, toneHi / toneLo) * toneLo; if (show) { dry[k].put (tap, b[k]); wet[k].put (tap, (b[k] * (1 - mix) + seen * mix * ag) * out); } } }
                }
                W = tone[C].tick (W, cTone, toneHi / toneLo) * toneLo;
                if (automatic)   // AUTO GAIN darf nicht ueber Vollpegel hinausschiessen, solange er sich noch einmisst. Laute Eingaenge duerfen laut bleiben
                {
                    inPeak = std::max (std::abs (in), inPeak * inFall); const double loud = std::abs (W * ag), limit = std::max (1.3, 1.5 * inPeak); guard += (1 - guard) * guardUp; if (loud * guard > limit) guard = limit / loud; W *= guard;
                }
                if (automatic) earIn += ear[C].tick (D, cEarL, cEarH); if (automatic) earOut += ear[C + 2].tick (W, cEarL, cEarH);
                double through = low + D * (1 - mix); if (hold) through = flat[C].tick (through, hold); const double y = (through + W * mix * ag) * out; x[c][i] = rs.delay (c, (float) y);
            }
            rs.step(); match.add (earIn, earOut, matchC); if (show) ++tap;
        }
        for (auto& f : fading) f = std::max (0, f - m);
        rs.os->processSamplesDown (block); tapPos.store (tap, std::memory_order_relaxed);
        for (int i = 0; i < n; ++i) { const double o = (P.on + (Q.on - P.on) * (i + 1) / n) * (openBefore + (openAfter - openBefore) * (i + 1) / n); for (int c = 0; c < 2; ++c) { double y = io[c][i] * o + raw[c][i] * (1 - o); if (! std::isfinite (y)) { y = 0; broken = true; } io[c][i] = (float) cow::clamp (y, -8, 8); } }
        if (broken) { broken = false; const double keep = sr; prepare (keep); }
        peak = std::max (top, peak * std::exp (-n / (0.12 * sr))); level.store ((float) peak, std::memory_order_relaxed); loudness.store ((float) Q.match, std::memory_order_relaxed);
        P = Q; for (int b = 0; b < 4; ++b) from[b] = to[b];
    }

private:
    struct Global { double multi = 0, mix = 1, sub = 1, toneHi = 1, toneLo = 1, out = 1, on = 1, match = 1; } P, Q;
    static constexpr int spare = 16; using Nap = cow::Nap; Nap nap; cow::QualityGate gate; int total = 0, hold = 0;
    static constexpr double glideTime = 0.005; double fadeLength = 1;

    double band (int b, int c, double x, double u, double fade, double& top)
    {
        auto& q = ch[(size_t) b][(size_t) c]; const auto &A = from[b], &B = to[b]; auto mixOf = [u] (double a, double e) { return a + (e - a) * u; };
        const double tilt = pTilt + (qTilt - pTilt) * u, gain = mixOf (A.gain, B.gain), offset = mixOf (A.offset, B.offset), low = mixOf (A.low, B.low);
        double v = q.pre.tick (x, cTilt, tilt);
        if (low != 1) v = q.lowPre.tick (v, cIron, 1 / low) * low;
        { const double a = std::abs (v), punch = mixOf (A.punch, B.punch); q.fast += (a - q.fast) * (a > q.fast ? up : down); q.slow += (a - q.slow) * slowC; if (punch > 0) v *= 1 + punch * cow::clamp (q.fast / (q.slow + 1.0e-4) - 1.3, 0, 1.5); }
        const double z = v * gain + offset; top = std::max (top, std::abs (z)); double y = q.cell[q.cur].tick (z) - mixOf (A.rest, B.rest);
        if (fade < 1) y = y * fade + (q.cell[1 - q.cur].tick (z) - oldRest[b]) * (1 - fade);
        if (hold) v = q.through.tick (v, hold);
        y = (y - v) * mixOf (A.blend, B.blend); y = v + y - q.dc.tick (y, cDc);   // Gleichanteil nur aus der Verzerrung nehmen, sonst dreht er die Phase
        if (low != 1) y = q.lowPost.tick (y, ironBack (low), low) / low;
        y = q.post.tick (y, tiltBack, 1 / tilt);
        { const double wear = mixOf (A.wear, B.wear), lp = q.damp.tick (y, B.damp); y += (lp - y) * wear; }
        return y * mixOf (A.norm, B.norm);
    }
    double ironBack (double low) { if (low != ironFor) { ironFor = low; const double g = cIron / (1 - cIron) * low; ironC = g / (1 + g); } return ironC; }

    void plan (const Settings& s, int n)
    {
        const double k = started ? 1 - std::exp (-n / (glideTime * sr)) : 1; auto go = [k] (double& v, double w) { v += (w - v) * k; if (std::abs (v - w) < 1.0e-6) v = w; }; fadeLength = 0.012 * fs;
        go (S.tilt, s.tilt); go (S.bias, s.bias); go (S.tone, s.tone); go (S.sub, s.sub); go (S.lo, std::log (s.splitLow)); go (S.hi, std::log (s.splitHigh)); go (Q.mix, s.mix); go (Q.out, cow::db ((s.out - 0.5) * 24)); go (Q.on, s.on ? 1 : 0); go (Q.multi, s.multi ? 1 : 0); go (Q.sub, s.sub >= 0.03f ? 1 : 0);
        const double t = (S.tone - 0.5) * 18; Q.toneHi = cow::db (t * 0.5); Q.toneLo = cow::db (-t * 0.5); qTilt = cow::db ((S.tilt - 0.5) * 30);
        { const double g = cTilt / (1 - cTilt) / qTilt; tiltBack = g / (1 + g); }
        subCoef.set (subHz ((float) S.sub), fs, 0.70710678); lowCoef.set (std::exp (S.lo), fs, 0.70710678); highCoef.set (std::exp (S.hi), fs, 0.70710678);
        for (int b = 0; b < 4; ++b)
        {
            const Band& w = s.band[b == 3 ? 1 : b]; auto& B = to[b]; const int id = w.type * 3 + w.cow; const bool changed = id != B.id, still = gate.hq && (w.type == Diode || w.type == Tape); auto curve = [&] (double z) { return still ? StillCurves::get().value (w.type, w.cow, z) : Curves::get().value (id, z); };
            if (! started) { for (auto& c : ch[(size_t) b]) c.cell[c.cur].start (id, gate.hq, hold, fs, 0, 0); fatNow[b] = w.fat; }
            else if (changed) { for (auto& c : ch[(size_t) b]) { const double from = c.cell[c.cur].last; c.cur ^= 1; c.cell[c.cur].start (id, gate.hq, hold, fs, from, B.offset); } oldRest[b] = B.rest; fading[b] = (int) fadeLength; }
            B.id = id; B.type = w.type; B.cow = w.cow; go (fatNow[b], w.fat); const float f = (float) fatNow[b];
            go (driveNow[b], driveDb (f, w.type, w.cow)); B.gain = cow::db (driveNow[b]); B.offset = (S.bias - 0.5) * 1.5 * std::pow (B.gain, 0.75); B.rest = id == Glue * 3 ? 0 : curve (B.offset); if (! started) for (auto& c : ch[(size_t) b]) c.cell[c.cur].iron.reset (B.offset);
            const double fadeIn = cow::clamp (f / (w.type == Octave ? 0.7 : 0.08), 0, 1); B.blend = fadeIn * fadeIn * (3 - 2 * fadeIn);
            go (B.low, w.type == Tape && w.cow == 1 ? 1 + 1.2 * f : 1); B.damp = cow::Shelf::coef (19000 * std::pow (w.cow == 0 ? 0.42 : 0.6, f), fs); go (B.wear, w.type == Tape ? std::min (1.0, f / 0.1) : 0); go (B.punch, w.type == Glue && w.cow == 1 ? 1.6 * f : 0);
            // Erwartete Lautstaerke sofort ausgleichen, den Rest misst der Matcher
            double want = 1; if (s.automatic) { double e = 0; for (int i = 0; i < 24; ++i) { const double v = 0.4 * std::sin ((i + 0.5) / 24 * 2 * cow::pi); double y = curve (v * B.gain + B.offset) - B.rest; y = v + (y - v) * B.blend; sum[(size_t) i] = y; e += y; } e /= 24; double q = 0; for (double y : sum) q += (y - e) * (y - e); want = cow::clamp (0.2828 / std::sqrt (q / 24 + 1.0e-6), 0.1, 4); }
            go (B.norm, want);
        }
        automatic = s.automatic; if (s.automatic) match.update (6, k * 0.05); else match.reset(); go (Q.match, s.automatic ? match.gain : 1);
        if (! started) { started = true; P = Q; pTilt = qTilt; for (int b = 0; b < 4; ++b) from[b] = to[b]; } else pTilt = tiltLast;
        tiltLast = qTilt;
    }
    struct { double tilt = 0.5, bias = 0.5, tone = 0.5, sub = 0.35, lo = 5, hi = 7.5; } S;
    double sr = 44100, fs = 176400, cTilt = 0, cTone = 0, cIron = 0, cDc = 0, cEarL = 0, cEarH = 0, up = 0, down = 0, slowC = 0, pTilt = 1, qTilt = 1, tiltLast = 1, tiltBack = 0, ironFor = 0, ironC = 0, peak = 0, inPeak = 0, guard = 1, inFall = 0, guardUp = 0;
    bool started = false, broken = false, automatic = true; std::array<double, 24> sum {};
    double fatNow[4] {}, driveNow[4] {}, oldRest[4] {}; int fading[4] {};
    BandPlan from[4], to[4]; std::array<std::array<Channel, 2>, 4> ch; std::array<cow::Split, 2> subSplit, lowSplit, highSplit, lowAlign, subLow, subHigh; std::array<cow::Shelf, 2> tone; std::array<cow::Shelf, 4> view; std::array<cow::Lag, 2> flat; std::array<cow::Ear, 4> ear; cow::Matcher match;
    cow::Coef subCoef, lowCoef, highCoef; std::array<std::array<float, 512>, 2> bypass {}; int bypassPos = 0;
};
} // namespace fat
