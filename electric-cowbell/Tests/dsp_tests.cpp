// Engine tests: no JUCE needed. Exit code = number of failures.
#include "Render.h"
#include "../Source/dsp/Modulation.h"
#include "../Source/Randomizer.h"
#include "../Source/FactoryPresets.h"
#include <chrono>
#include <random>
#include <set>
#include <cstdlib>
#include <new>
using namespace zap;
static int fails = 0, checks = 0; static bool countAlloc = false; static long allocs = 0;
void* operator new (std::size_t n) { if (countAlloc) ++allocs; if (void* p = std::malloc (n)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
static void check (bool ok, const char* what, double a = 0, double b = 0) { ++checks; if (! ok) ++fails; std::printf ("%s  %-64s %10.4g %10.4g\n", ok ? "ok  " : "FAIL", what, a, b); }

static float peak (const Buf& b, double t0 = 0, double t1 = 1e9) { float p = 0; for (size_t i = (size_t) (t0 * b.fs); i < std::min (b.L.size(), (size_t) (t1 * b.fs)); ++i) p = std::max ({ p, std::fabs (b.L[i]), std::fabs (b.R[i]) }); return p; }
static double freq (const Buf& b, double t0, double t1) // from interpolated rising zero crossings
{
    double first = -1, last = -1; int n = 0;
    for (size_t i = (size_t) (t0 * b.fs); i + 1 < (size_t) (t1 * b.fs); ++i) if (b.L[i] <= 0 && b.L[i + 1] > 0) { const double x = (double) i + b.L[i] / (b.L[i] - b.L[i + 1]); if (first < 0) first = x; else ++n; last = x; }
    return n > 0 ? n * b.fs / (last - first) : 0;
}
static double t40 (const Buf& b) { const float p = peak (b); double t = 0; for (size_t i = 0; i < b.L.size(); ++i) if (std::fabs (b.L[i]) > p * 0.01f) t = (double) i / b.fs; return t; }
static double band (const Buf& b, double f, double t0, double t1) { double re = 0, im = 0; size_t a = (size_t) (t0 * b.fs), e = (size_t) (t1 * b.fs); for (size_t i = a; i < e; ++i) { const double w = 0.5 - 0.5 * std::cos (2 * M_PI * (double) (i - a) / (double) (e - a)); re += w * b.L[i] * std::cos (2 * M_PI * f * (double) i / b.fs); im += w * b.L[i] * std::sin (2 * M_PI * f * (double) i / b.fs); } return std::sqrt (re * re + im * im) / (double) (e - a) * 4; }
static double centroid (const Buf& b, double t0, double t1) { double s = 0, e = 0; for (double f = 60; f < 18000; f *= 1.06) { const double m = band (b, f, t0, t1); s += m * m * f * std::log (f); e += m * m * f; } return std::exp (s / e); }
static bool finite (const Buf& b) { for (float x : b.L) if (! std::isfinite (x)) return false; for (float x : b.R) if (! std::isfinite (x)) return false; return true; }
static State one (int mode) { State s; s.ch (0, pMode) = (float) mode; s.ch (0, pDecay) = 8.5f; s.ch (1, pMode) = (float) mode; s.ch (1, pDecay) = 8.5f; return s; }

int main()
{
    std::puts ("-- original: tuning, sweep, decay");
    for (float t : { 0.0f, 3.0f, 6.0f, 9.0f }) { State s = one (0); s.ch (0, pTune) = t; const double f = freq (renderHit (s, 48000, 0.6, 1, 1), 0.05, 0.25); check (std::fabs (f / tuneHz (t / 10) - 1) < 0.01, "mode A plays the TUNE frequency", f, tuneHz (t / 10)); }
    for (int dir : { 0, 2 })
    {
        State s = one (0); s.ch (0, pTune) = 5; s.ch (0, pSwDir) = (float) dir; s.ch (0, pSwRange) = 4; s.ch (0, pSwSpeed) = 5.5f; const auto b = renderHit (s, 48000, 1, 1, 1);
        const double end = tuneHz (0.5) * std::exp2 (dir == 0 ? 2.0 : -2.0), f0 = freq (b, 0.0005, 0.012), f1 = freq (b, 0.4, 0.6);
        check (std::fabs (f1 / end - 1) < 0.02, dir == 0 ? "sweep up arrives at TUNE + RANGE" : "sweep down arrives at TUNE - RANGE", f1, end);
        check (dir == 0 ? f0 < tuneHz (0.5) * 1.5 : f0 > tuneHz (0.5) * 0.6, "sweep starts near TUNE", f0, tuneHz (0.5));
    }
    { State s = one (0); s.ch (0, pSwDir) = 1; s.ch (0, pSwRange) = 10; check (std::fabs (freq (renderHit (s, 48000, 0.5, 1, 1), 0.05, 0.3) / tuneHz (0.3) - 1) < 0.01, "sweep off ignores RANGE"); }
    for (float d : { 2.0f, 5.0f, 8.0f }) { State s = one (0); s.ch (0, pDecay) = d; s.ch (0, pTune) = 6; s.ch (0, pWidth) = 0; const double t = t40 (renderHit (s, 48000, 4, 1, 1)), want = decaySec (d / 10, 0.6); check (t > want * 0.8 && t < want * 1.15 + 0.004, "decay time to -40 dB", t, want); }
    { State a = one (0), b = a; a.ch (0, pTune) = 1; b.ch (0, pTune) = 9; const double ta = t40 (renderHit (a, 48000, 4, 1, 1)), tb = t40 (renderHit (b, 48000, 4, 1, 1)); check (tb < ta * 0.75, "higher tuning decays faster", ta, tb); }

    std::puts ("-- original: modes A-F");
    { std::set<int> prints; double c[6]; for (int m = 0; m < 6; ++m) { State s = one (m); s.ch (0, pTune) = 5; c[m] = centroid (renderHit (s, 48000, 0.6, 1, 1), 0.02, 0.2); prints.insert ((int) c[m]); std::printf ("      mode %c spectral centre %.0f Hz\n", 'A' + m, c[m]); } check (prints.size() == 6, "six modes, six different spectra"); }
    { State s = one (2); s.ch (0, pTune) = 5; const auto b = renderHit (s, 48000, 0.8, 1, 1); const double f = tuneHz (0.5), r = std::exp2 (1.465); check (band (b, f, 0.05, 0.4) > 0.02 && band (b, f * r, 0.05, 0.4) > 0.02, "mode C: both oscillators audible", band (b, f, 0.05, 0.4), band (b, f * r, 0.05, 0.4)); }
    { State s = one (3), q = s; q.ch (0, pSwDir) = 2; q.ch (0, pSwRange) = 9; q.ch (0, pSwSpeed) = 2; const auto a = renderHit (s, 48000, 0.5, 1, 1), b = renderHit (q, 48000, 0.5, 1, 1); check (a.L == b.L, "mode D: SWEEP section has no connection"); }
    { State s = one (3); s.ch (0, pTune) = 3; const double soft = freq (renderHit (s, 48000, 0.5, 0.25f, 1), 0.004, 0.03), hard = freq (renderHit (s, 48000, 0.5, 1, 1), 0.004, 0.03); check (hard > soft * 1.5, "mode D: a harder hit starts higher", soft, hard); }
    { State s = one (0); const double soft = freq (renderHit (s, 48000, 0.5, 0.25f, 1), 0.05, 0.3), hard = freq (renderHit (s, 48000, 0.5, 1, 1), 0.05, 0.3); check (std::fabs (soft / hard - 1) < 0.01, "mode A: pitch does not depend on the hit", soft, hard); }
    { State s = one (4), q = s; q.gl (gESrc) = 1; const auto a = renderHit (s, 48000, 0.4, 1, 1), b = renderHit (q, 48000, 0.4, 1, 1); check (a.L != b.L, "mode E: Manual / Circuit switch changes the noise"); q.ch (0, pMode) = s.ch (0, pMode) = 0; check (renderHit (s, 48000, 0.2, 1, 1).L == renderHit (q, 48000, 0.2, 1, 1).L, "mode E switch leaves the other modes alone"); }

    std::puts ("-- original: width, LFO, S/H, trigger");
    { State a = one (5), b = a; a.ch (0, pWidth) = 1; b.ch (0, pWidth) = 8; const double ca = centroid (renderHit (a, 48000, 0.6, 1, 1), 0.005, 0.1), cb = centroid (renderHit (b, 48000, 0.6, 1, 1), 0.005, 0.1); check (cb > ca * 2, "WIDTH opens the filter", ca, cb); const auto r = renderHit (b, 48000, 1.5, 1, 1); check (centroid (r, 0.6, 0.9) < centroid (r, 0.005, 0.1) * 0.6, "the filter closes as the hit fades", centroid (r, 0.005, 0.1), centroid (r, 0.6, 0.9)); }
    { State s = one (0); s.ch (0, pTune) = 6; s.ch (0, pLfoWave) = 0; s.ch (0, pLfoSpeed) = 3; s.ch (0, pLfoDepth) = 5; const auto b = renderHit (s, 48000, 1.5, 1, 1); std::vector<double> f; for (double t = 0.02; t < 0.9; t += 0.02) f.push_back (freq (b, t, t + 0.02)); const double lo = *std::min_element (f.begin(), f.end()), hi = *std::max_element (f.begin(), f.end()); check (std::fabs (std::log2 (hi / lo) - 1.0) < 0.15, "square LFO jumps +- DEPTH (octaves, top to bottom)", std::log2 (hi / lo), 1.0); }
    {
        auto pitches = [] (int lfoWave) { State s = one (0); s.ch (0, pTune) = 6; s.ch (0, pDecay) = 4; s.ch (0, pSH) = 1; s.ch (0, pLfoWave) = (float) lfoWave; s.ch (0, pLfoSpeed) = 4.3f; auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s); std::vector<double> f; for (int h = 0; h < 8; ++h) { Buf b; b.fs = 48000; b.L.resize (14000); b.R.resize (14000); e->hit (0, 1); e->render (b.L.data(), b.R.data(), 14000); f.push_back (freq (b, 0.01, 0.08)); } return f; };
        const auto f = pitches (1); const double lo = *std::min_element (f.begin(), f.end()), hi = *std::max_element (f.begin(), f.end()); check (hi > lo * 1.3, "S/H: a new pitch with each hit, LFO switch off", lo, hi); check (hi < tuneHz (0.6) * 2.05 && lo > tuneHz (0.6) * 0.48, "S/H stays within one octave", lo / tuneHz (0.6), hi / tuneHz (0.6));
    }
    { State s = one (0); const float a = peak (renderHit (s, 48000, 0.3, 0.3f, 1)), b = peak (renderHit (s, 48000, 0.3, 1, 1)); check (a < b * 0.65f, "velocity sets the level", a, b); s.ch (0, pSense) = 1; check (peak (renderHit (s, 48000, 0.3, 0.1f, 1)) == 0, "low SENSE rejects soft hits"); s.ch (0, pSense) = 10; check (peak (renderHit (s, 48000, 0.3, 0.2f, 1)) > b * 0.95f, "high SENSE turns soft hits into full ones"); }
    { State s = one (0); s.ch (0, pMute) = 1; check (peak (renderHit (s, 48000, 0.3, 1, 1)) == 0, "MUTE silences the channel"); }
    { State s = one (0); s.ch (0, pPedal) = 12; const double f = freq (renderHit (s, 48000, 0.5, 1, 1), 0.05, 0.3); check (std::fabs (f / tuneHz (0.3) - 2) < 0.02, "tune pedal +12 st doubles the pitch", f); }

    std::puts ("-- two independent channels");
    { State s; s.ch (0, pPan) = -1; s.ch (1, pPan) = 1; s.ch (1, pMode) = 5; auto b = renderHit (s, 48000, 0.3, 1, 1); check (peak (b) > 0.1f && *std::max_element (b.R.begin(), b.R.end()) < 1e-6f, "hit 1 sounds on channel 1 only"); State q = s; for (int p = 0; p < NumP; ++p) if (p != pPan) q.ch (1, p) = channelDefs()[(size_t) p].hi; auto c = renderHit (q, 48000, 0.3, 1, 1); check (b.L == c.L, "every channel 2 control leaves channel 1 untouched"); }
    { // every key in tune out of the box, no drum note in between
        State s; auto e = std::make_unique<Engine>(); e->prepare (48000); s.gl (gPlay) = 0; e->setState (s); bool ok = true; double last = 0;
        for (int n = 36; n < 84; ++n) { e->panic(); e->noteOn (n, 1); std::vector<float> L (9600), R (9600); e->render (L.data(), R.data(), 9600); int z = 0; for (int i = 2401; i < 9600; ++i) z += L[(size_t) i - 1] < 0 && L[(size_t) i] >= 0; ok = ok && z >= last - 1; last = z; } check (ok, "playing up the keyboard never jumps in pitch"); }
    { State s; s.gl (gKeys) = 0; Engine* e = new Engine(); e->prepare (48000); e->setState (s); float L[512], R[512]; auto lev = [&] { e->render (L, R, 512); float p = 0; for (float x : L) p = std::max (p, std::fabs (x)); return p; }; e->noteOn (60, 1); check (lev() > 0 && e->takeHit (0) > 0 && e->takeHit (1) > 0, "any other key plays both channels"); { State off = s; off.ch (1, pMute) = 1; e->setState (off); e->noteOn (60, 1); check (e->takeHit (0) > 0 && e->takeHit (1) == 0, "a channel that is off stays silent"); e->setState (s); } { State q = s; auto hits = [&] (int note) { e->panic(); e->takeHit (0); e->takeHit (1); e->noteOn (note, 1); const int r = (e->takeHit (0) > 0 ? 1 : 0) + (e->takeHit (1) > 0 ? 2 : 0); return r; }; q.gl (gPlay) = 0; e->setState (q); const int a = hits (60), a2 = hits (38); q.gl (gPlay) = 1; e->setState (q); const int b = hits (60); q.gl (gPlay) = 2; e->setState (q); const int c = hits (60), c2 = hits (36); check (a == 1 && b == 3 && c == 2, "CHANNEL switch 1 / 1+2 / 2 decides what the keys play"); check (a2 == 2 && c2 == 1, "the drum notes keep their channels"); q.gl (gKeys) = 1; e->setState (q); check (hits (36) == 2, "keys only: note 36 follows the switch, too"); e->setState (s); } e->panic(); lev(); e->noteOn (36, 1); lev(); check (e->takeHit (0) > 0 && e->takeHit (1) == 0, "note 36 hits channel 1"); e->noteOn (38, 1); check (e->takeHit (0) == 0 && e->takeHit (1) > 0, "note 38 hits channel 2"); e->noteOn (37, 1); check (e->takeHit (0) > 0 && e->takeHit (1) > 0, "note 37 hits both");  delete e; }

    std::puts ("-- the extras are neutral at their defaults");
    for (int m = 0; m < 6; ++m) { State s = one (m); s.ch (0, pSwDir) = 2; s.ch (1, pLfoWave) = 0; s.ch (1, pSH) = 1; auto run = [&s] (bool extras) { auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s, extras); Buf b; b.fs = 48000; b.L.resize (24000); b.R.resize (24000); e->hit (0, 1); e->hit (1, 1); e->render (b.L.data(), b.R.data(), 24000); return b; }; const auto a = run (false), c = run (true); float d = 0; for (size_t i = 0; i < a.L.size(); ++i) d = std::max ({ d, std::fabs (a.L[i] - c.L[i]), std::fabs (a.R[i] - c.R[i]) }); check (d < 1e-6f, "same output as the bare original circuit, mode", m, d); }
    std::puts ("-- every sound control changes the sound");
    for (int i = 0; i < kModFirst; ++i)
    {
        const auto& d = defOf (i); const int p = i < 2 * NumP ? i % NumP : -1; if (i >= NumP && p >= 0) continue; // channel 2 is the same code
        if (p < 0 && ! (i == glParam (gMaster) || i == glParam (gESrc))) continue;
        State s; // a patch in which every section is in use
        s.ch (0, pMode) = i == glParam (gESrc) ? 4 : 1; s.ch (0, pTune) = 5; s.ch (0, pDecay) = 7; s.ch (0, pSwDir) = 2; s.ch (0, pLfoWave) = 2; s.ch (0, pSH) = 1; s.ch (0, xFType) = 1; s.ch (0, xPAmt) = 12; s.ch (0, xL2Depth) = 0.5f; s.ch (0, xSpread) = 0.4f; s.ch (0, xFRes) = 0.5f; s.ch (0, xGate) = 1; s.ch (0, xDrift) = 0.3f; s.ch (0, xWave1) = 1; s.ch (0, xWave2) = 1; if (p == pSense) s.ch (0, pSense) = 4;
        auto run = [] (const State& st) { auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (st); Buf b; b.fs = 48000; b.L.resize (48000); b.R.resize (48000); int pos = 0; for (int h = 0; h < 3; ++h) { e->hit (0, 0.5f, 36); e->render (b.L.data() + pos, b.R.data() + pos, 6000); e->noteOff (36); e->render (b.L.data() + pos + 6000, b.R.data() + pos + 6000, 6000); pos += 12000; } return b; };
        const auto base = run (s); float least = 1e9f, most = 0;
        for (float n : { 0.0f, 1.0f }) { State q = s; q.v[i] = fromNorm (d, n); if (std::fabs (q.v[i] - s.v[i]) < 1e-6f) continue; const auto b = run (q); double diff = 0, ref = 0; for (size_t k = 0; k < base.L.size(); ++k) { diff += std::pow (b.L[k] - base.L[k], 2) + std::pow (b.R[k] - base.R[k], 2); ref += std::pow (base.L[k], 2) + std::pow (base.R[k], 2); } least = std::min (least, (float) std::sqrt (diff / ref)); most = std::max (most, (float) std::sqrt (diff / ref)); }
        if (p == xMix) least = most; // in mode B only osc 2 sounds at the centre, so turning towards osc 2 cannot change anything
        char t[96]; std::snprintf (t, sizeof t, "control %s", fullName (i).c_str()); check (least > 0.02f, t, least);
    }
    { auto play = [] (int note) { State s = one (0); s.gl (gKeys) = note == 36 ? 0.0f : 1.0f; auto e = std::make_unique<Engine>(); e->prepare (48000); s.ch (1, pMute) = 1; e->setState (s); Buf b; b.fs = 48000; b.L.resize (24000); b.R.resize (24000); e->noteOn (note, 1); e->render (b.L.data(), b.R.data(), 24000); return freq (b, 0.05, 0.3); }; check (std::fabs (play (60) / tuneHz (0.3) - 1) < 0.01 && std::fabs (play (72) / tuneHz (0.3) - 2) < 0.02, "C3 plays the TUNE pitch, C4 an octave higher", play (60), play (72)); check (std::fabs (play (36) / tuneHz (0.3) - 1) < 0.01, "the drum note plays the TUNE pitch"); }
    { // master WIDTH
        auto run = [] (float w, int lfo, int play, int c) { State s; s.gl (gWidth) = w; s.gl (gPlay) = (float) play; for (int k = 0; k < 2; ++k) { s.ch (k, pLfoWave) = (float) lfo; s.ch (k, pLfoSpeed) = 5; s.ch (k, pLfoDepth) = 0; s.ch (k, pDecay) = 10; } auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s); e->hit (c, 1); Buf b { std::vector<float> (24000), std::vector<float> (24000), 48000 }; e->render (b.L.data(), b.R.data(), 24000); return b; };
        auto bal = [] (const Buf& b, int from, int to) { double l = 0, r = 0; for (int i = from; i < to; ++i) { l += b.L[(size_t) i] * b.L[(size_t) i]; r += b.R[(size_t) i] * b.R[(size_t) i]; } return 10 * std::log10 ((l + 1e-12) / (r + 1e-12)); };
        const auto m = run (1, 0, 1, 0); check (m.L == m.R, "WIDTH 100 %: unchanged, mono stays mono");
        const double l = bal (run (2, 1, 1, 0), 0, 24000), r = bal (run (2, 1, 1, 1), 0, 24000), mid = bal (run (2, 1, 0, 0), 0, 24000); check (l > 3 && r < -3, "WIDTH 200 %: channel 1 left, channel 2 right (dB)", l, r); check (std::fabs (mid) < 1.5, "a single channel stays centred", mid);
        const auto sw = run (2, 2, 0, 0); double lo = 99, hi = -99; for (int i = 0; i + 1200 <= 24000; i += 1200) { const double b = bal (sw, i, i + 1200); lo = std::min (lo, b); hi = std::max (hi, b); } check (hi - lo > 4, "and the LFO swings it (dB range)", lo, hi);
    }
    { State s = one (0); s.gl (gVoices) = 1; s.gl (gPlay) = 0; auto two = [] (State q) { auto e = std::make_unique<Engine>(); e->prepare (48000); q.gl (gKeys) = 1; e->setState (q); std::vector<float> L (24000), R (24000); e->noteOn (60, 1); e->render (L.data(), R.data(), 2400); e->noteOn (72, 1); e->render (L.data(), R.data(), 24000); Buf b { L, R, 48000 }; return std::make_pair (band (b, tuneHz (0.3), 0.05, 0.4), band (b, 2 * tuneHz (0.3), 0.05, 0.4)); }; auto a = two (s); s.gl (gVoices) = 4; auto b = two (s); check (a.second > a.first * 5, "keyboard mode, one voice: the new note takes over", a.first, a.second); check (b.first > b.second * 0.4, "keyboard mode, four voices: both notes ring", b.first, b.second); }

    std::puts ("-- clicks: automation while ringing");
    {
        auto jump = [] (int idx, float from, float to) { State s = one (0); s.ch (0, pTune) = 1; s.ch (0, pWidth) = 0; s.ch (0, pDecay) = 10; s.v[idx] = from; auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s); std::vector<float> L (24000), R (24000); e->hit (0, 1); e->render (L.data(), R.data(), 12000); s.v[idx] = to; e->setState (s); e->render (L.data() + 12000, R.data() + 12000, 12000); auto d2 = [&] (int a, int b) { float m = 0; for (int i = a; i < b; ++i) m = std::max (m, std::fabs (L[(size_t) i + 1] - 2 * L[(size_t) i] + L[(size_t) i - 1])); return m; }; return std::make_pair (d2 (6000, 11900), d2 (11900, 14000)); };
        struct J { int i; float a, b; }; for (auto j : { J { pOutput, 9, 2 }, J { pTune, 1, 2 }, J { pWidth, 0, 2 }, J { pPan, 0, 1 }, J { glParam (gMaster), 0, -20 }, J { pMode, 0, 2 }, J { pMute, 0, 1 } }) { const auto r = jump (j.i, j.a, j.b); char t[96]; std::snprintf (t, sizeof t, "no click on a jump of %s (curvature before / during)", fullName (j.i).c_str()); check (r.second < 0.012f, t, r.first, r.second); }
    }

    std::puts ("-- sample rates, block sizes, extremes");
    for (double fs : { 44100., 48000., 88200., 96000., 176400., 192000. }) { State s = one (0); s.ch (0, pTune) = 5; const auto b = renderHit (s, fs, 1, 1, 1); const double f = freq (b, 0.05, 0.3); check (std::fabs (f / tuneHz (0.5) - 1) < 0.01 && std::fabs (peak (b) - 0.528) < 0.01, "same pitch and level at every rate", fs, peak (b)); }
    { State s = one (1); s.ch (0, pLfoWave) = 2; auto a = renderHit (s, 48000, 0.5, 1, 3, 1), b = renderHit (s, 48000, 0.5, 1, 3, 512); check (a.L == b.L, "block size does not change the sound"); }
    {
        std::mt19937 rng (7); bool ok = true; float worst = 0; Randomizer rz (99); const double rates[] = { 44100, 48000, 96000, 192000 };
        for (int n = 0; n < 400; ++n) { State s; for (int i = 0; i < kNumParams; ++i) if (i != glParam (gMaster)) s.v[i] = fromNorm (defOf (i), n % 3 == 0 ? (float) (rng() & 1) : std::uniform_real_distribution<float> (0, 1) (rng)); s.ch (0, pMute) = s.ch (1, pMute) = 0; const auto b = renderHit (s, rates[n % 4], 0.25); ok = ok && finite (b); worst = std::max (worst, peak (b)); }
        check (ok, "400 random corner settings stay finite", worst); check (worst < 12, "and bounded", worst);
    }
    { State s; s.gl (gVoices) = 8; for (int c = 0; c < 2; ++c) { s.ch (c, pMode) = 4; s.ch (c, pDecay) = 10; s.ch (c, pTune) = 0; s.ch (c, xFType) = 1; s.ch (c, xDrift) = 1; s.ch (c, xSpread) = 1; s.ch (c, xSat) = 1; } auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s); std::vector<float> L (512), R (512); countAlloc = true; allocs = 0; for (int i = 0; i < 16; ++i) e->hit (i & 1, 1); const auto t0 = std::chrono::steady_clock::now(); for (int i = 0; i < 375; ++i) { e->setState (s); if (i % 23 == 0) e->noteOn (37, 1); e->render (L.data(), R.data(), 512); } const double el = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); countAlloc = false; check (allocs == 0, "no memory allocation in the audio path", (double) allocs); check (el / 4 < 0.75, "CPU, 16 voices with everything on (share of one core)", el / 4); }
    { State s; auto e = std::make_unique<Engine>(); e->prepare (48000); e->setState (s); std::vector<float> L (512), R (512); double el = 0; for (int i = 0; i < 1000; ++i) { if (i % 23 == 0) e->noteOn (37, 1); const auto t0 = std::chrono::steady_clock::now(); e->setState (s); e->render (L.data(), R.data(), 512); el += std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); } check (el / 10.67 < 0.05, "CPU, Original, both channels busy (share of one core)", el / 10.67); }
    for (double fs : { 44100.0, 48000.0, 96000.0 }) // SAT and CLIP at full, before the decimation: strongest line between the harmonics
    { State s = one (0); s.ch (0, pTune) = 8.5f; s.ch (0, pWidth) = 10; s.ch (0, pDecay) = 10; s.ch (0, xWave1) = 1; s.ch (0, xSat) = s.ch (0, xClip) = 1; const auto b = renderHit (s, fs, 0.5, 1, 1); const double f = freq (b, 0.05, 0.45); double worst = 0; for (double q = 150; q < 12000; q += 5) { const double k = q / f; if (std::fabs (k - std::round (k)) * f < 60) continue; worst = std::max (worst, band (b, q, 0.05, 0.45)); } const double db = 20 * std::log10 (worst / band (b, f, 0.05, 0.45)); check (db < -50, "aliasing below 12 kHz with SAT and CLIP at full (fs, dB)", fs, db); }
    for (int wave : { 0, 2, 3 }) // pitches that do not divide the sample rate; energy between the harmonics is aliasing
    { State s = one (0); s.ch (0, pTune) = 9.71f; s.ch (0, pWidth) = 10; s.ch (0, pDecay) = 10; s.ch (0, xWave1) = (float) wave; s.ch (0, xHold) = 500; const auto b = renderHit (s, 48000, 0.5, 1, 1); const double f = freq (b, 0.05, 0.45); double worst = 0; for (double q = 150; q < 12000; q += 5) { const double k = q / f; if (std::fabs (k - std::round (k)) * f < 60) continue; worst = std::max (worst, band (b, q, 0.05, 0.45)); } const double db = 20 * std::log10 (worst / band (b, f, 0.05, 0.45)); check (db < -60, "aliasing below 12 kHz at 1.7 kHz (wave, dB)", wave, db); }

    std::puts ("-- factory presets");
    { std::set<std::string> names; int bad = 0, classicExt = 0; std::set<std::string> cats; for (auto& f : factoryPresets()) { names.insert (f.name); cats.insert (f.category); if (std::string (f.category) == "Classic Syncussion" && f.usesExtras) ++classicExt; const State s = makeState (f, State()); for (int c = 0; c < 2; ++c) { const auto b = renderHit (s, 48000, 1.5, 1, 1 << c); const float p = peak (b); if (! finite (b) || p < 0.12f || p > 0.95f) { ++bad; std::printf ("      %s ch%d peak %.2f\n", f.name, c + 1, p); } } const auto b = renderHit (s, 48000, 1.5); if (peak (b) > 1.6f) { ++bad; std::printf ("      %s both peak %.2f\n", f.name, peak (b)); } } check (factoryPresets().size() >= 50 && names.size() == factoryPresets().size(), "at least 50, all with different names", (double) factoryPresets().size()); check (cats.size() == 15, "15 categories", (double) cats.size()); check (bad == 0, "all audible, none overloads", bad); check (classicExt == 0, "Classic Syncussion presets leave the extras neutral"); }

    std::puts ("-- randomizer");
    {
        Randomizer rz (4242); int silent = 0, leaked = 0, lockBroken = 0, otherCh = 0, n = 0;
        for (int style = 0; style < 4; ++style) for (int k = 0; k < 90; ++k)
        {
            State b; RandomRequest q; q.style = (RandomStyle) style; q.character = (Character) (k % 9); q.channel[1] = k % 3 != 0; Locks l; l.param[(size_t) chParam (0, pTune)] = true; l.group[0][(size_t) Group::Sweep] = true; b.ch (0, pSwDir) = 2; b.ch (0, pSwRange) = 3.3f; b.ch (0, pTune) = 4.4f;
            const State r = rz.generate (b, q, l); ++n;
            for (int i = 0; i < kNumParams; ++i) { const auto& d = defOf (i); if (r.v[i] < d.lo - 1e-4f || r.v[i] > d.hi + 1e-4f || ! std::isfinite (r.v[i])) ++leaked; if (! d.rnd && r.v[i] != b.v[i]) ++leaked; if (l.isLocked (i) && r.v[i] != b.v[i]) ++lockBroken; if (channelOf (i) == 1 && ! q.channel[1] && r.v[i] != b.v[i]) ++otherCh;  }
            if (Randomizer::loudness (r, 0) < 0.02f) ++silent;
        }
        check (leaked == 0, "values in range, setup controls untouched", leaked); check (lockBroken == 0, "single and group locks hold", lockBroken); check (otherCh == 0, "the other channel stays untouched", otherCh); check (silent <= 2, "results are audible (silent out of n)", silent, n);
        State b; RandomRequest q; q.amount = 0; const State z = rz.generate (b, q, {}); check (std::equal (z.v, z.v + kNumParams, b.v), "amount 0 % changes nothing");
        auto dist = [&] (RandomStyle st, float am) { double d = 0; for (int k = 0; k < 40; ++k) { RandomRequest r; r.style = st; r.amount = am; const State x = rz.generate (b, r, {}); for (int p : { pTune, pDecay, pWidth, pSwRange }) d += std::fabs (x.ch (0, p) - b.ch (0, p)); } return d / 160; };
        const double full = dist (RandomStyle::Full, 1), half = dist (RandomStyle::Full, 0.5f), sub = dist (RandomStyle::Subtle, 1); check (half < full * 0.75 && sub < full * 0.6, "AMOUNT scales, SUBTLE stays close (avg. fader travel)", half, sub);
        auto stats = [&] (Character ch, auto f) { double s = 0; for (int k = 0; k < 40; ++k) { State e; RandomRequest r; r.style = RandomStyle::Character; r.character = ch; s += f (rz.generate (e, r, {})); } return s / 40; };
        const double kick = stats (Character::Kick, [] (const State& s) { return std::log2 (std::max (20.0, freq (renderHit (s, 48000, 0.5, 1, 1), 0.12, 0.35))); }); check (std::exp2 (kick) < 90, "kicks settle low (mean Hz)", std::exp2 (kick));
        const double laser = stats (Character::Laser, [] (const State& s) { return s.ch (0, pSwRange) * 0.5; }), metal = stats (Character::Metallic, [] (const State& s) { return s.ch (0, pMode) == 1 || s.ch (0, pMode) == 2 || s.ch (0, pMode) == 4 ? 1.0 : 0.0; }); check (laser > 3, "lasers sweep far (mean octaves)", laser); check (metal > 0.85, "metal uses both oscillators (share)", metal);
    }
    std::puts ("-- MILKSHAKE");
    {
        struct Out { std::vector<float> L, R; };
        auto run = [] (const State& s, int n, int block, std::vector<int> hits, bool plain = false, double fs = 48000, bool playing = false, double ppq = 0)
        {
            auto e = std::make_unique<Engine>(); auto m = std::make_unique<Modulation>(); e->prepare (fs); m->prepare (fs); Out o { std::vector<float> ((size_t) n), std::vector<float> ((size_t) n) }; size_t h = 0;
            for (int pos = 0; pos < n;)
            {
                const int end = std::min (n, pos + block); if (plain) e->setState (s); else m->begin (*e, s, { playing, ppq + pos * 120.0 / 60.0 / fs, 120 });
                while (pos < end)
                {
                    int to = end; if (h < hits.size() && hits[h] < end) to = std::max (pos, hits[h]);
                    if (to > pos) { if (plain) e->render (&o.L[(size_t) pos], &o.R[(size_t) pos], to - pos); else m->render (*e, &o.L[(size_t) pos], &o.R[(size_t) pos], to - pos); pos = to; }
                    if (h < hits.size() && hits[h] == pos) { if (! plain) m->hit (*e); e->hit (0, 1); e->hit (1, 1); ++h; if (pos == end) break; }
                }
            }
            return o;
        };
        auto diff = [] (const Out& a, const Out& b) { float d = 0; for (size_t i = 0; i < a.L.size(); ++i) d = std::max ({ d, std::fabs (a.L[i] - b.L[i]), std::fabs (a.R[i] - b.R[i]) }); return d; };
        auto patch = [] { State s; for (int c = 0; c < 2; ++c) { s.ch (c, pMode) = 0; s.ch (c, pDecay) = 7; s.ch (c, pTune) = 4; s.ch (c, pSwDir) = 2; s.ch (c, xFType) = 1; s.ch (c, xPTime) = 150; } return s; };
        const std::vector<int> hits { 0, 7001, 15000, 24011 };
        { bool same = true; int n = 0; for (auto& f : factoryPresets()) { if (n++ % 4 || *f.mods) continue; const State s = makeState (f, State()); same = same && diff (run (s, 30000, 512, hits), run (s, 30000, 512, hits, true)) == 0; } check (same, "all amounts 0: bit-identical to the engine without MILKSHAKE"); }
        { // ON off: exactly as if the modulator were not there, also next to one that runs
            State s = patch(); const auto dry = run (s, 30000, 512, hits, true); s.mod (0, mDepth) = 0.9f; s.mod (0, mTarget) = 0; s.mod (0, mCell + 6) = 0.7f; const auto wet = run (s, 30000, 512, hits); s.v[modOnParam (0)] = 0; const auto off = run (s, 30000, 512, hits);
            State a = patch(); a.mod (3, mShape) = milkshake::Square; a.mod (3, mTarget) = 2; a.mod (3, mDepth) = 0.6f; State b = a; b.mod (1, mDepth) = 0.8f; b.mod (1, mTarget) = 6; b.v[modOnParam (1)] = 0;
            check (diff (dry, wet) > 0.01f && diff (dry, off) == 0 && diff (run (a, 30000, 512, hits), run (b, 30000, 512, hits)) == 0, "ON off: the modulator has no effect"); }
        for (int t = 0; t < kOwnTargets; ++t) { State s = patch(); const auto dry = run (s, 30000, 256, hits); s.mod (0, mShape) = milkshake::Square; s.mod (0, mTarget) = (float) t; s.mod (0, mDepth) = 0.8f; s.mod (0, mRate) = 11.0f / 15; char n[64]; std::snprintf (n, sizeof n, "target %s is heard", targetName (t)); const float d = diff (dry, run (s, 30000, 256, hits)); check (d > 0.02f, n, d); }
        for (int k = 0; k < milkshake::kNumShapes; ++k) { State s = patch(); const auto dry = run (s, 48000, 256, hits); s.mod (3, mShape) = (float) k; s.mod (3, mTarget) = 7; s.mod (3, mDepth) = -0.7f; s.mod (3, mRate) = 0.6f; char n[64]; std::snprintf (n, sizeof n, "shape %s moves PAN", milkshake::kShapeNames[k]); const float d = diff (dry, run (s, 48000, 256, hits)); check (d > 0.01f, n, d); }
        State busy = patch(); for (int m = 0; m < kMods; ++m) { busy.mod (m, mShape) = (float) m; busy.mod (m, mTarget) = (float) (m * 2); busy.mod (m, mDepth) = 0.5f; } busy.mod (0, mShape) = milkshake::Dice; busy.mod (1, mShape) = milkshake::Hit; busy.mod (2, mCell + kOwnTargets) = 0.5f; busy.mod (3, mCell + kOwnTargets + 1) = -0.5f; busy.mod (4, mCell + 9) = 0.3f;
        { float worst = 0; const auto a = run (busy, 40000, 512, hits, false, 48000, true, 3.0); for (int b : { 32, 47, 64, 333, 2048 }) worst = std::max (worst, diff (a, run (busy, 40000, b, hits, false, 48000, true, 3.0))); check (worst < 2e-3f, "same sound at every block size", worst); }
        { // the phase hangs on the song position, wherever playback starts
            auto at = [] (double ppq, double before) { State s; s.mod (0, mShape) = milkshake::SawUp; s.mod (0, mTarget) = 2; s.mod (0, mDepth) = 1; s.mod (0, mRate) = 3.0f / 15; auto e = std::make_unique<Engine>(); auto m = std::make_unique<Modulation>(); e->prepare (48000); m->prepare (48000); std::vector<float> L (4800), R (4800); m->begin (*e, s, { true, before, 93 }); m->render (*e, L.data(), R.data(), 4800); m->begin (*e, s, { true, ppq, 140 }); m->render (*e, L.data(), R.data(), 480); return m->mod.out[0].load(); };
            const float a = at (9.0, 0.3), b = at (9.0, 77.7), c = at (11.0, 0.3); check (std::fabs (a - b) < 0.01f && std::fabs (a + 0.49f) < 0.03f && std::fabs (c - 0.51f) < 0.03f, "SYNC follows jumps and tempo changes", a, c); }
        { // semitones
            auto e = std::make_unique<Engine>(); auto m = std::make_unique<Modulation>(); e->prepare (48000); m->prepare (48000); State s; s.mod (0, mShape) = milkshake::Dice; s.mod (0, mTarget) = 8; s.mod (0, mDepth) = 1; std::vector<float> L (480), R (480); bool scale = true; std::vector<int> seen; for (int i = 0; i < 200; ++i) { m->begin (*e, s, {}); m->hit (*e); e->hit (1, 1); m->render (*e, L.data(), R.data(), 480); const int st = (int) std::lround (m->mod.semitones (8)); const int pc = ((st % 12) + 12) % 12; scale = scale && std::fabs (m->mod.semitones (8) - (float) st) < 1e-4f && std::abs (st) <= 12 && (pc == 0 || pc == 3 || pc == 5 || pc == 7 || pc == 10) && m->mod.semitones (0) == 0; if (std::find (seen.begin(), seen.end(), st) == seen.end()) seen.push_back (st); } check (scale && seen.size() >= 9, "DICE on TUNE 2: pentatonic notes, TUNE 1 stays", (double) seen.size()); }
        { // no zipper noise: a soft tone, moved smoothly
            State s; s.ch (0, pDecay) = 10; s.ch (0, pTune) = 2; s.ch (0, xWave1) = 1; s.ch (1, pMute) = 1; auto hiss = [] (const Out& o) { double hp = 0, all = 0; for (size_t i = 4802; i + 2 < o.L.size(); ++i) { const double d = o.L[i - 2] - 4.0 * o.L[i - 1] + 6.0 * o.L[i] - 4.0 * o.L[i + 1] + o.L[i + 2]; hp += d * d; all += o.L[i] * o.L[i]; } return 10 * std::log10 (hp / all + 1e-20); };
            const double dry = hiss (run (s, 48000, 512, { 0 })); double worst = -200; for (int t : { 0, 1, 2, 7 }) { State q = s; q.mod (0, mTarget) = (float) t; q.mod (0, mDepth) = 0.6f; q.mod (0, mSync) = 0; q.mod (0, mRate) = 0.75f; worst = std::max (worst, hiss (run (q, 48000, 512, { 0 }))); } check (worst < -50, "smooth shapes move without crackle (dB)", dry, worst); }
        { bool finite = true; std::mt19937 rng (4); auto u = [&] { return std::uniform_real_distribution<float> (0, 1) (rng); }; for (int n = 0; n < 60; ++n) { State s; for (int i = 0; i < kNumParams; ++i) if (i != glParam (gMaster)) s.v[i] = fromNorm (defOf (i), n % 3 == 0 ? std::round (u()) : u()); for (double fs : { 44100.0, 96000.0 }) { const auto o = run (s, 12000, 200, { 0, 3000, 3001, 9000 }, false, fs, n % 2 == 0, n * 1.7); for (float v : o.L) finite = finite && std::isfinite (v) && std::fabs (v) < 40; } } check (finite, "60 random patches with everything modulated stay finite"); }
        { auto e = std::make_unique<Engine>(); auto m = std::make_unique<Modulation>(); e->prepare (48000); m->prepare (48000); std::vector<float> L (512), R (512); m->begin (*e, busy, {}); const long before = allocs; countAlloc = true; for (int i = 0; i < 50; ++i) { m->begin (*e, busy, { true, i * 0.1, 120 }); m->hit (*e); e->hit (0, 1); m->render (*e, L.data(), R.data(), 512); } countAlloc = false; check (allocs == before, "no memory allocation on the audio thread", (double) (allocs - before)); }
        { State q = busy; const auto t0 = std::chrono::steady_clock::now(); run (q, 480000, 256, hits); const double a = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); const auto t1 = std::chrono::steady_clock::now(); run (q, 480000, 256, hits, true); const double b = std::chrono::duration<double> (std::chrono::steady_clock::now() - t1).count(); check (a / 10 < 0.4, "cost: share of real time with and without", a / 10, b / 10); }
    }
    std::puts ("-- parameter table");
    { int bad = 0; for (int i = 0; i < kNumParams; ++i) { const auto& d = defOf (i); for (float n = 0; n <= 1.0f; n += 0.05f) { const float v = fromNorm (d, n), n2 = toNorm (d, v); if (std::fabs (fromNorm (d, n2) - v) > 1e-3f * (d.hi - d.lo)) ++bad; const float back = parseValue (d, formatValue (d, v)); if (std::fabs (toNorm (d, back) - toNorm (d, v)) > 0.03f && std::fabs (back - v) > 0.04f * std::fabs (v)) { ++bad; std::printf ("      %s %g -> %s -> %g\n", d.id, v, formatValue (d, v).c_str(), back); } } if (indexOfId (fullId (i)) != i) ++bad; } check (bad == 0, "values survive text and back", bad); }
    std::printf ("\n%d checks, %d failed\n", checks, fails); return fails;
}
