// Tests des DSP-Kerns. Kein Framework noetig: Rueckgabewert 0 = alles bestanden.
#include "PitchForkCore.h"
#include <set>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <functional>
#include <new>
#include <string>
#include <vector>
using namespace pitchfork;

static std::atomic<long> gAllocs { 0 };
static std::atomic<bool> gCount { false };
void* operator new (size_t n) { if (gCount) ++gAllocs; if (void* p = std::malloc (n ? n : 1)) return p; throw std::bad_alloc(); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete (void* p, size_t) noexcept { std::free (p); }

static int fails = 0, checks = 0;
static void expect (bool ok, const std::string& name, double v = 0) { ++checks; if (! ok) ++fails; std::printf ("%s  %s  [%.4g]\n", ok ? "ok  " : "FAIL", name.c_str(), v); }

using V = std::vector<float>;
constexpr double pi = 3.14159265358979323846;
struct Out { V l, r; int latency; long allocs; double cpu, worst; };
using ParamFn = std::function<void (CoreParams&, double)>;

static Out run (const V& x, CoreParams p, const Curve& c, double fs, int block, ParamFn fn = {}, bool playing = true, std::function<void (Transport&, double)> tf = {})
{
    auto core = std::make_unique<PitchForkCore>();
    if (fn) fn (p, 0);
    core->prepare (fs, p); core->curveQueue.write (c);
    Out o { x, x, 0, 0, 0, 0 }; double sum = 0; gAllocs = 0;
    for (size_t i = 0; i < x.size(); i += (size_t) block)
    {
        const int n = (int) std::min ((size_t) block, x.size() - i); const double t = (double) i / fs;
        if (fn) fn (p, t);
        Transport tr { playing, t * 2, 120 }; if (tf) tf (tr, t);
        float* io[2] = { &o.l[i], &o.r[i] };
        gCount = true; auto t0 = std::chrono::steady_clock::now();
        core->process (io, 2, n, p, tr);
        const double dt = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count(); gCount = false;
        sum += dt; o.worst = std::max (o.worst, dt / (n / fs));
    }
    o.latency = core->currentLatency(); o.allocs = gAllocs; o.cpu = 100 * sum / ((double) x.size() / fs);
    return o;
}
static V sine (double f, double fs, double sec, float a = .5f) { V v ((size_t) (fs * sec)); for (size_t i = 0; i < v.size(); ++i) v[i] = a * (float) std::sin (2 * pi * f * (double) i / fs); return v; }
static V hits (double fs, double sec, double every) { V v ((size_t) (fs * sec)); uint32_t s = 7; for (size_t i = 0; i < v.size(); ++i) { double u = std::fmod ((double) i / fs, every); v[i] = (float) (.8 * randBi (s, (uint32_t) i) * std::exp (-u / .004)); } return v; }
/** Frequenz ueber Nulldurchgaenge im Fenster */
static double freq (const V& x, double fs, double a, double b)
{
    double first = -1, last = -1; int n = 0;
    for (auto i = (size_t) (a * fs); i < (size_t) (b * fs); ++i) if (x[i] < 0 && x[i+1] >= 0) { const double t = (double) i + x[i] / (x[i] - x[i+1]); if (first < 0) first = t; else ++n; last = t; }
    return n > 0 ? n * fs / (last - first) : 0;
}
static double cents (double f, double ref) { return 1200 * std::log2 (f / ref); }
static bool finite (const Out& o, float lim = 4) { for (auto* v : { &o.l, &o.r }) for (float f : *v) if (! std::isfinite (f) || std::abs (f) > lim) return false; return true; }
static double maxStep (const V& x, size_t from) { double m = 0; for (size_t i = from + 1; i < x.size(); ++i) m = std::max (m, (double) std::abs (x[i] - x[i-1])); return m; }

static Curve flat (float y) { Curve c; c.add ({ 0, y }); c.add ({ 1, y }); return c; }
static const char* qn[] = { "low", "balanced", "high" };
static const char* cn[] = { "clean", "tape" };

static V vowelish (double fs, double sec) { V v ((size_t) (fs * sec)); double ph = 0; for (size_t i = 0; i < v.size(); ++i) { ph += 140 / fs; double y = 0; for (int h = 1; h < 12; ++h) y += std::sin (2 * pi * h * ph) / h; v[i] = (float) (.15 * y * (.6 + .4 * std::sin ((double) i * 6 / fs))); } return v; }

int main (int argc, char** argv)
{
    const bool bench = argc > 1 && std::string (argv[1]) == "--bench";
    CoreParams base; base.mod.cycleBeats = 1;
    auto with = [&] (int ch, int q) { auto p = base; p.character = (Character) ch; p.quality = (Quality) q; return p; };

    if (bench)
    {
        std::printf ("fs,block,character,quality,latency_ms,cpu_pct,worst_block_pct\n");
        for (double fs : { 44100., 48000., 96000. }) for (int block : { 64, 512 }) for (int ch = 0; ch < 2; ++ch) for (int q = 0; q < 3; ++q)
        { auto o = run (sine (220, fs, 8), with (ch, q), makeShape (Shape::sine, 1), fs, block); std::printf ("%.0f,%d,%s,%s,%.1f,%.2f,%.0f\n", fs, block, cn[ch], qn[q], 1000 * o.latency / fs, o.cpu, 100 * o.worst); }
        return 0;
    }

    for (int ch = 0; ch < 2; ++ch) for (int q = 0; q < 3; ++q)
    {
        const std::string id = std::string (cn[ch]) + "/" + qn[q] + ": ";
        auto p = with (ch, q);
        for (double fs : { 44100., 48000., 88200., 96000., 192000. })
        {   // Neutralstellung ist bitgenau das verzoegerte Original
            auto x = hits (fs, 2, .25); auto o = run (x, p, flat (0), fs, 256); double e = 0;
            for (size_t i = (size_t) o.latency; i < x.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] - x[i - (size_t) o.latency]));
            expect (e == 0, id + "Nulltest bei " + std::to_string ((int) fs), e);
            expect (o.allocs == 0, id + "keine Allokation bei " + std::to_string ((int) fs), (double) o.allocs);
        }
        const double fs = 48000;
        // Konstante Tonhoehe (Tape springt hier am Zyklusanfang zurueck, deshalb langer Zyklus)
        for (float st : { -24.f, -12.f, -5.f, -.1f, .1f, 7.f, 12.f, 24.f, 36.f })
        {
            auto pp = p; pp.mod.offset = st; pp.mod.sync = false; pp.mod.cycleHz = .05;
            auto o = run (sine (440, fs, 5), pp, flat (0), fs, 128); const double e = cents (freq (o.l, fs, 1, 4.5), 440 * std::pow (2, st / 12));
            // Ueber +12 HT streut der Vocoder die Phasen absichtlich, der Ton schwebt dann leicht
            expect (std::abs (e) < (st > 12 && q == 2 && ch == 0 ? 10 : std::abs (st) > 12 ? 5 : 3), id + "Tonhoehe " + std::to_string (st), e);
            expect (finite (o, 1.2f), id + "Pegel begrenzt " + std::to_string (st));
        }
        {   // Kurvenlage: Rechteck +12/0 im Halbsekundentakt; Sprung muss genau latency() spaeter hoerbar sein
            Curve sq; sq.add ({ 0, 1, 0, true }); sq.add ({ .5f, 0, 0, true }); sq.add ({ 1, 0 });
            auto pp = p; pp.mod.cycleBeats = 2; auto o = run (sine (440, fs, 6), pp, sq, fs, 512); const double L = o.latency / fs;
            const double hiE = cents (freq (o.l, fs, 4 + L + .03, 4 + L + .47), 880), loE = cents (freq (o.l, fs, 4 + L + .53, 4 + L + .97), 440);
            expect (std::abs (hiE) < 12, id + "Kurve synchron, obere Haelfte", hiE); expect (std::abs (loE) < 12, id + "Kurve synchron, untere Haelfte", loE);
        }
        if (ch == 0)
        {   // Zeitlage der Anschlaege bei Dauerverschiebung
            for (float st : { -12.f, -5.f, 5.f, 12.f })
            {
                auto pp = p; pp.mod.offset = st; auto o = run (hits (fs, 6, .5), pp, flat (0), fs, 128); double worst = 0;
                for (int k = 4; k < 10; ++k) { double m = 0, s = 0; const double t0 = k * .5 + o.latency / fs; for (auto i = (size_t) ((t0 - .2) * fs); i < (size_t) ((t0 + .2) * fs); ++i) { const double e = o.l[i] * o.l[i]; m += e * ((double) i / fs - t0); s += e; } worst = std::max (worst, std::abs (m / s) * 1000); }
                // Grenze = halbe Spanne des Lesekopfs + Schwerpunktverschiebung durch den gedehnten Ausklang
                const double lim = q == 0 ? 16 : q == 1 ? 27 : 8;
                expect (worst < lim, id + "Timingabweichung ms bei " + std::to_string (st), worst);
            }
        }
        {   // Blockgroessen-Unabhaengigkeit (Zeitbereich; bei HQ haengt das Vocoder-Raster minimal ab)
            auto pp = p; pp.mod.range = 7; auto x = hits (fs, 2, .3); auto a = run (x, pp, makeShape (Shape::sine, 1), fs, 64), b = run (x, pp, makeShape (Shape::sine, 1), fs, 1024); double d = 0, s = 0;
            for (size_t i = 0; i < x.size(); ++i) { d += std::pow (a.l[i] - b.l[i], 2); s += a.l[i] * a.l[i]; }
            expect (d / s < 1e-3, id + "unabhaengig von Blockgroesse", d / s);
        }
        {   // Extrem: 36 HT, schnelle Kurven, wechselnde krumme Blockgroessen, Transport springt, Stereo getrennt
            auto pp = p; pp.mod.range = 48; pp.mod.cycleBeats = .0625; pp.mod.lfoDepth = 1; pp.mod.lfoHz = 15; pp.mod.stereoPhase = .3f; pp.mod.stereoSpread = 1;
            auto o = run (hits (fs, 6, .1), pp, makeShape (Shape::square, 1), fs, 37, {}, true, [] (Transport& t, double s) { t.ppq = std::fmod (s * 7.3, 5.0); t.playing = std::fmod (s, .7) < .5; });
            expect (finite (o), id + "Extremwerte stabil"); expect (o.allocs == 0, id + "Extremwerte ohne Allokation", (double) o.allocs);
        }
    }

    {   // Tape-Stop: Tonhoehe faellt bis Stillstand, danach Stille
        auto p = with (1, 1); p.mod.range = 36; p.mod.sync = false; p.mod.cycleHz = .5; Curve c; c.add ({ 0, 0 }); c.add ({ .5f, -1 }); c.add ({ 1, -1 });
        auto o = run (sine (440, 48000, 4), p, c, 48000, 128); double m = 0; for (size_t i = (size_t) (3.2 * 48000); i < (size_t) (3.9 * 48000); ++i) m = std::max (m, (double) std::abs (o.l[i]));
        expect (m < 1e-3, "tape: Stillstand ist still", m);
    }
    {   // Moduswechsel und Parameterfahrten waehrend der Wiedergabe: keine Spruenge, keine Allokation
        const double fs = 48000; int k = 0;
        auto o = run (sine (220, fs, 12), base, makeShape (Shape::triangle, 1), fs, 256, [&] (CoreParams& p, double t) { k = (int) (t / 1.0); p.character = (Character) (k % 2); p.quality = (Quality) ((k / 2) % 3); p.mod.range = 5; p.mod.stereoSpread = k % 3 == 2 ? .2f : 0; });
        const double natural = .5 * 2 * pi * 220 * std::pow (2, 5.2 / 12) / fs;
        expect (maxStep (o.l, 4800) < natural * 1.7, "Umschalten klickfrei (max. Sprung / natuerlich)", maxStep (o.l, 4800) / natural);
        expect (o.allocs == 0, "Umschalten ohne Allokation", (double) o.allocs); expect (finite (o, 1.2f), "Umschalten begrenzt");
        auto q = run (sine (220, fs, 6), base, flat (0), fs, 256, [] (CoreParams& p, double t) { p.mix = std::fmod (t, .4) < .2 ? 0.f : 1.f; p.gain = std::fmod (t, .6) < .3 ? .25f : 1.f; });
        expect (maxStep (q.l, 4800) < .5 * 2 * pi * 220 / fs * 1.6, "Mix/Gain ohne Knackser", maxStep (q.l, 4800));
    }
    {   // Formant und Drive
        const double fs = 48000; auto vowel = [&] (double f0) { V v ((size_t) (fs * 4)); double ph = 0; for (auto& s : v) { ph += f0 / fs; double y = 0; for (int h = 1; h * f0 < 6000; ++h) { const double f = h * f0; double e = 0; for (auto [c, w, g] : { std::array<double, 3> { 700, 110, 1 }, { 1800, 150, .6 }, { 3000, 200, .35 } }) e += g / (1 + std::pow ((f - c) / w, 2)); y += e * std::sin (2 * pi * h * ph + h * h * .7); } s = (float) (.12 * y); } return v; };
        auto mag = [&] (const V& v, double f) { double c = 0, s = 0; for (size_t i = 96000; i < 96000 + 48000; ++i) { const double w = .5 - .5 * std::cos (2 * pi * (double) (i - 96000) / 48000); c += w * v[i] * std::cos (2 * pi * f * (double) i / fs); s += w * v[i] * std::sin (2 * pi * f * (double) i / fs); } return std::sqrt (c * c + s * s) / 12000; };
        auto peak = [&] (const V& v, double f0, double lo, double hi) { double m = 0, sum = 0; for (int h = 1; h * f0 < hi; ++h) if (h * f0 > lo) { const double a = std::pow (mag (v, h * f0), 2); m += a * h * f0; sum += a; } return m / sum; }; // Schwerpunkt des ersten Formanten
        auto rms = [] (const V& v) { double s = 0; for (size_t i = 96000; i < v.size(); ++i) s += v[i] * v[i]; return std::sqrt (s / (double) (v.size() - 96000)); };
        const auto x = vowel (100); const double p0 = peak (x, 100, 300, 1200);
        for (int q = 0; q < 3; ++q) for (float st : { -7.f, 5.f })
        {
            auto p = with (0, q); p.formant = st; auto o = run (x, p, flat (0), fs, 128); const double r = std::pow (2, st / 12), got = peak (o.l, 100, 300 * r, 1200 * r) / p0;
            expect (std::abs (12 * std::log2 (got) - st) < 1.6, std::string ("Formant verschiebt um ") + std::to_string (st) + " " + qn[q], 12 * std::log2 (got));
            expect (mag (o.l, 100 * std::round (700 * r / 100)) > 20 * mag (o.l, 100 * std::round (700 * r / 100) + 50), "Formant laesst Tonhoehe stehen"); expect (std::abs (20 * std::log10 (rms (o.l) / rms (x))) < 3, "Formant haelt Lautheit", 20 * std::log10 (rms (o.l) / rms (x)));
            expect (o.allocs == 0 && finite (o, 2), "Formant ohne Allokation");
        }
        for (float st : { -5.f, 7.f })
        {
            auto p = with (0, 2); p.mod.offset = st; const double r = std::pow (2, st / 12); p.formantLink = false; auto o = run (x, p, flat (0), fs, 128); p.formantLink = true; auto l = run (x, p, flat (0), fs, 128);
            const double free = 12 * std::log2 (peak (o.l, 100 * r, 300, 1200) / p0), linked = 12 * std::log2 (peak (l.l, 100 * r, 300 * r, 1200 * r) / p0);
            expect (std::abs (free) < 1.8, "Link aus: Formant bleibt bei Pitch " + std::to_string (st), free); expect (std::abs (linked - st) < 1.8, "Link an: Formant wandert mit", linked);
        }
        {   auto p = base; p.formantLink = false; auto h = hits (fs, 2, .25); auto o = run (h, p, flat (0), fs, 256); double e = 0; for (size_t i = (size_t) o.latency; i < h.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] - h[i - (size_t) o.latency])); expect (e == 0, "Link aus und Pitch 0 bleibt bitgenau", e); }
        for (float d : { .1f, .5f, 1.f })
        {
            auto p = base; p.drive = d; const auto s = sine (1000, fs, 4, .3f); auto o = run (s, p, flat (0), fs, 128); const double lvl = 20 * std::log10 (rms (o.l) / rms (s)), h2 = mag (o.l, 2000) / mag (o.l, 1000), h3 = mag (o.l, 3000) / mag (o.l, 1000);
            expect (std::abs (lvl) < 4, "Drive haelt Lautheit " + std::to_string (d), lvl); expect (h2 > .002 && h3 > .0005, "Drive erzeugt Obertoene", h3); double dc = 0; for (size_t i = 96000; i < 144000; ++i) dc += o.l[i] / 48000.; expect (std::abs (dc) < .002, "Drive ohne Gleichanteil", dc);
            auto hi = run (sine (7000, fs, 4, .3f), p, flat (0), fs, 128); expect (20 * std::log10 (mag (hi.l, 1000) / mag (hi.l, 7000)) < -38, "Drive Aliasing dB", 20 * std::log10 (mag (hi.l, 1000) / mag (hi.l, 7000)));
        }
        // High Quality: Drive mit 4-fachem Oversampling
        for (int ch = 0; ch < 2; ++ch) for (float d : { .1f, .5f, 1.f })
        {
            auto p = with (ch, 2); p.drive = d; const auto s = sine (1000, fs, 4, .3f); auto o = run (s, p, flat (0), fs, 128); const double lvl = 20 * std::log10 (rms (o.l) / rms (s)), h2 = mag (o.l, 2000) / mag (o.l, 1000), h3 = mag (o.l, 3000) / mag (o.l, 1000);
            expect (std::abs (lvl) < 4, "HQ-Drive haelt Lautheit " + std::to_string (d), lvl); expect (h2 > .002 && h3 > .0005, "HQ-Drive erzeugt Obertoene", h3); double dc = 0; for (size_t i = 96000; i < 144000; ++i) dc += o.l[i] / 48000.; expect (std::abs (dc) < .002, "HQ-Drive ohne Gleichanteil", dc); expect (o.allocs == 0, "HQ-Drive ohne Allokation");
            p.drive = std::min (d, .7f); auto q = p; q.quality = Quality::balanced; const auto t = sine (7000, fs, 4, .3f); auto a = run (t, p, flat (0), fs, 128), b = run (t, q, flat (0), fs, 128); auto alias = [&] (const Out& r) { return 20 * std::log10 (std::max (mag (r.l, 1000), mag (r.l, 6000)) / mag (r.l, 7000) + 1e-9); };
            expect (alias (a) < -80 && alias (a) < alias (b) - 15, "HQ-Drive: Aliasing deutlich unter Balanced", alias (a));
        }
        for (double r : { 44100., 48000., 96000., 192000. })
        {
            auto p = with (0, 2); PitchForkCore c0; c0.prepare (r, p); const int with4x = c0.latencyFor (Quality::high); expect (c0.currentLatency() == with4x, "Latenz High Quality gemeldet"); auto h = hits (r, 2, .25); auto o = run (h, p, flat (0), r, 100); double e = 0; for (size_t i = (size_t) o.latency; i < h.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] - h[i - (size_t) o.latency])); expect (o.latency == with4x && e == 0, "High Quality ohne Drive und Pitch bitgenau", e);
            p.drive = .5f; p.mix = .5f; auto k = run (h, p, flat (0), r, 100); int best = 0; double top = -1; for (int d = -12; d <= 12; ++d) { double q = 0; for (size_t i = 200; i < h.size() / 2; ++i) q += h[i] * k.l[(size_t) ((int) i + k.latency + d)]; if (q > top) { top = q; best = d; } } expect (best == 0, "HQ-Drive liegt genau auf dem Original", best); expect (finite (k, 4) && k.allocs == 0, "HQ-Drive stabil bei " + std::to_string ((int) r), k.cpu);
        }
        {   auto p = with (0, 2); p.drive = .6f; p.formant = 3; p.mod.offset = 5; const auto s = vowel (150); auto a = run (s, p, flat (0), fs, 64), b = run (s, p, flat (0), fs, 37); double e = 0; for (size_t i = 0; i < std::min (a.l.size(), b.l.size()); ++i) e = std::max (e, (double) std::abs (a.l[i] - b.l[i])); expect (e < 2e-3, "HQ-Drive unabhaengig vom Puffer", e); }
        for (float d : { 0.f, .5f })
        {   auto p = base; p.drive = d; auto w = run (sine (220, fs, 12), p, flat (0), fs, 256, [] (CoreParams& c, double t) { c.quality = (Quality) (((int) (t / 1.5)) % 3); c.character = t > 9 ? Character::tape : Character::clean; });
            expect (finite (w, 1.5f) && maxStep (w.l, 4800) < .12, "Qualitaet wechseln mit Drive ohne Knacken", maxStep (w.l, 4800)); }
        {   auto p = with (0, 2); auto w = run (sine (220, fs, 6), p, flat (0), fs, 256, [] (CoreParams& c, double t) { c.drive = std::fmod (t, 1.0) < .5 ? 0.f : .4f; }); expect (finite (w, 1.5f) && maxStep (w.l, 24000) < .1, "HQ-Drive schaltet klickfrei", maxStep (w.l, 24000)); }
        auto o = run (sine (220, fs, 8), base, makeShape (Shape::triangle, 1), fs, 256, [] (CoreParams& p, double t) { p.mod.range = 5; p.formant = std::fmod (t, 1.0) < .5 ? 0.f : 6.f; p.drive = std::fmod (t, 1.4) < .7 ? 0.f : .3f; p.formantLink = std::fmod (t, 2.0) < 1; });
        expect (finite (o, 1.5f) && maxStep (o.l, 4800) < .1, "Formant/Drive schalten klickfrei", maxStep (o.l, 4800));
        for (double r : { 44100., 96000., 192000. }) { auto p = base; p.formant = 4; p.drive = .5f; p.formantLink = false; p.mod.range = 48; auto k = run (hits (r, 2, .2), p, makeShape (Shape::saw, 1), r, 100); expect (finite (k, 6) && k.allocs == 0, "Formant/Drive stabil bei " + std::to_string ((int) r), k.cpu); }
    }
    {   // MILKSHAKE
        const double fs = 48000; const auto x = vowelish (fs, 6);
        auto slot = [] (CoreParams& p, int i, int shape, int target, float depth, float rate = 17.f / 29) { auto& s = p.shake.slot[i]; s.shape = shape; s.target = target; s.depth = depth; s.rate = rate; };
        auto rich = [&] { auto p = base; p.mod.range = 7; p.mod.depth = .6f; p.mod.stereoSpread = .1f; p.mod.smoothMs = 5; p.formant = 1; p.drive = .2f; p.mix = .8f; return p; };
        {   auto p = rich(), q = p; for (int i = 0; i < 8; ++i) slot (q, i, i, (i * 3) % kAllTargets, 0, .1f * (float) i); const auto a = run (x, p, makeShape (Shape::sine, 1), fs, 128), b = run (x, q, makeShape (Shape::sine, 1), fs, 128); expect (a.l == b.l && a.r == b.r, "Milkshake: Staerke 0 ist bitgenau neutral"); }
        const auto ref = run (x, rich(), makeShape (Shape::sine, 1), fs, 128);
        for (int t = 0; t < kOwnTargets; ++t) for (int shape : { (int) milkshake::Sine, (int) milkshake::Square, (int) milkshake::Hit })
        {
            // THRESH, LFO RATE und MOTION brauchen etwas, das sie bewegen koennen
            auto p = rich(); const bool own = t == tThresh || t == tLfoRate || t == tMotion; if (t == tMotion) p.mod.motion = .5f; if (t == tThresh) { p.mod.trigger = Trigger::audio; p.mod.sync = false; p.mod.cycleHz = 3; p.mod.triggerThreshold = .3f; } if (t == tLfoRate) p.mod.lfoDepth = .4f;
            const auto still = own ? run (x, p, makeShape (Shape::sine, 1), fs, 128) : ref; slot (p, 0, t == tThresh && shape == milkshake::Hit ? (int) milkshake::Follow : shape, t, t == tThresh ? -.7f : .7f); /* HIT folgt selbst aus dem Ausloesen */ auto o = run (x, p, makeShape (Shape::sine, 1), fs, 128); double d = 0, e = 0; for (size_t i = 0; i < x.size(); ++i) { d += std::pow (o.l[i] - still.l[i], 2); e += still.l[i] * still.l[i]; }
            expect (d / e > 1e-4 && finite (o, 6) && o.allocs == 0, std::string ("Milkshake: Ziel ") + kTargetNames[t] + " mit " + milkshake::kShapeNames[shape], d / e);
        }
        for (int s = 0; s < milkshake::kNumShapes; ++s) { auto p = rich(); slot (p, 0, s, tDepth, -.8f); auto o = run (x, p, makeShape (Shape::sine, 1), fs, 128); double d = 0; for (size_t i = 0; i < x.size(); ++i) d += std::pow (o.l[i] - ref.l[i], 2); expect (d > 1, std::string ("Milkshake: Form ") + milkshake::kShapeNames[s], d); }
        for (int q = 0; q < 3; ++q)
        {   // Pitch: Rechteck 1/2 Note, +-12 HT, muss samplegenau im Takt und latenzrichtig liegen; Level ebenso
            auto p = with (0, q); slot (p, 0, milkshake::Square, tPitch, 1, 12.f / 29); auto o = run (sine (440, fs, 6), p, flat (0), fs, 512); const double L = o.latency / fs;
            const double up = cents (freq (o.l, fs, 4 + L + .04, 4 + L + .46), 880), dn = cents (freq (o.l, fs, 4 + L + .54, 4 + L + .96), 220); expect (std::abs (up) < 12 && std::abs (dn) < 12, std::string ("Milkshake: Pitch im Takt ") + qn[q], up);
            p = with (0, q); slot (p, 0, milkshake::Square, tLevel, 1, 12.f / 29); p.gain = std::pow (10.f, -.3f); auto g = run (sine (440, fs, 6), p, flat (0), fs, 512); auto level = [&] (double a) { float m = 0; for (auto i = (size_t) ((a) * fs); i < (size_t) ((a + .4) * fs); ++i) m = std::max (m, std::abs (g.l[i])); return 20 * std::log10 (m / .5); };
            const double hi = level (4 + L + .03), lo = level (4 + L + .53); expect (std::abs (hi - 12) < .3 && std::abs (lo + 24) < .3, std::string ("Milkshake: Level im Takt ") + qn[q], lo);
        }
        {   // Schieber: Tonhoehe geht bei 400 % vier Oktaven weit, Regler bleiben zwischen ihren Anschlaegen
            PitchForkCore core; auto p = base; slot (p, 0, milkshake::Sine, tPitch, 1); p.shake.slot[0].range = 4; slot (p, 1, milkshake::Sine, tDrive, 1); p.shake.slot[1].range = 4; core.prepare (fs, p); core.curveQueue.write (flat (0)); std::vector<float> a (32), b (32); float hi = 0, lo = 0, dMin = 1, dMax = 0;
            for (int k = 0; k < 6000; ++k) { float* io[2] { a.data(), b.data() }; core.process (io, 2, 32, p, { true, k * 64 / fs, 120 }); hi = std::max (hi, core.uiSemiL.load()); lo = std::min (lo, core.uiSemiL.load()); dMin = std::min (dMin, core.uiTarget[tDrive].load()); dMax = std::max (dMax, core.uiTarget[tDrive].load()); }
            expect (std::abs (hi - 48) < .5 && std::abs (lo + 48) < .5, "Milkshake: Schieber 400 %, Pitch vier Oktaven", hi); expect (dMin == 0 && dMax == 1, "Milkshake: Schieber 400 %, Regler stoesst an", dMax);
        }
        {   // Jeder bewegt jeden: 5 dreht am Tempo von 1, 1 an der Staerke von 8
            auto p = rich(); slot (p, 0, milkshake::Sine, tDepth, .8f); const auto alone = run (x, p, makeShape (Shape::sine, 1), fs, 128); slot (p, 4, milkshake::Triangle, tModRate, .8f, .3f); const auto pushed = run (x, p, makeShape (Shape::sine, 1), fs, 128); double d = 0; for (size_t i = 0; i < x.size(); ++i) d += std::pow (alone.l[i] - pushed.l[i], 2); expect (d > 1, "Milkshake: Modulator 5 auf Tempo von 1", d);
        }
        {   // Blockgroesse
            auto p = rich(); slot (p, 0, milkshake::Sine, tDrive, .8f); slot (p, 1, milkshake::Random, tPitch, .5f, 21.f / 29); slot (p, 2, milkshake::Hit, tMix, -.6f); const auto a = run (x, p, makeShape (Shape::sine, 1), fs, 64), b = run (x, p, makeShape (Shape::sine, 1), fs, 1024); double d = 0, e = 0; for (size_t i = 0; i < x.size(); ++i) { d += std::pow (a.l[i] - b.l[i], 2); e += a.l[i] * a.l[i]; } expect (d / e < 1e-3, "Milkshake: unabhaengig von Blockgroesse", d / e);
        }
        {   // Kein Knacken: schnelles Rechteck auf Mix, Level, Drive, Formant
            for (int t : { (int) tMix, (int) tLevel, (int) tDrive, (int) tFormant }) { auto p = base; p.mod.offset = .5f; p.mix = .5f; slot (p, 0, milkshake::Square, t, .5f, 21.f / 29); auto o = run (sine (110, fs, 4, .3f), p, flat (0), fs, 128); expect (maxStep (o.l, 9600) < .05, std::string ("Milkshake: klickfrei auf ") + kTargetNames[t], maxStep (o.l, 9600)); }
        }
        {   // Rate: im Takt nur Notenwerte, Kurve bleibt an der Songposition, kein Dauerfeuer durch Hits
            for (int shape : { (int) milkshake::Square, (int) milkshake::Random, (int) milkshake::Dice })
            {
                PitchForkCore core; auto p = base; p.mod.rateIndex = 8; p.mod.cycleBeats = 1; p.mod.rateNorm = 8 / 12.f; slot (p, 0, shape, tRate, .4f, 12.f / 29); core.prepare (fs, p); std::vector<float> a (32), b (32); double ppq = 0, worst = 0; float last = -1; int changes = 0; std::set<int> used;
                for (int k = 0; k < 12000; ++k) { float* io[2] { a.data(), b.data() }; core.process (io, 2, 32, p, { true, ppq, 120 }); ppq += 32 * 2 / fs; const float u = core.uiTarget[tRate]; const int i = (int) std::lround (u * 12); used.insert (i); if (u != last) ++changes; last = u; const double cyc = ModParams().rateBeats[i], q = (ppq - 8 * 2 / fs) / cyc, e = std::abs ((q - std::floor (q)) - core.uiPhase); worst = std::max (worst, std::min (e, 1 - e) * cyc); }
                expect (worst < .001, std::string ("Milkshake: Rate bleibt am Takt, ") + milkshake::kShapeNames[shape], worst); expect (used.size() >= 2 && changes < 100, std::string ("Milkshake: Rate springt ruhig, ") + milkshake::kShapeNames[shape], changes);
            }
            auto p = base; p.mod.sync = false; p.mod.cycleHz = 1; p.mod.rateNorm = .5f; slot (p, 0, milkshake::Sine, tRate, .5f); PitchForkCore core; core.prepare (fs, p); std::vector<float> a (32), b (32); float was = 0, jump = 0; double turns = 0; for (int k = 0; k < 6000; ++k) { float* io[2] { a.data(), b.data() }; core.process (io, 2, 32, p, { true, k * 64 / fs, 120 }); float d = core.uiPhase - was; if (d < -.5f) d += 1; if (k > 2) { jump = std::max (jump, std::abs (d)); turns += d; } was = core.uiPhase; }
            expect (jump < .01 && turns > 4.5, "Milkshake: freie Rate gleitet ohne Sprung", jump);
        }
        {   // Alles an, Bypass, krumme Bloecke, Transportspruenge
            auto p = rich(); p.mod.range = 48; for (int i = 0; i < 8; ++i) { slot (p, i, i + 2, i, i % 2 ? 1.f : -1.f, .8f); for (int t = 0; t < kAllTargets; ++t) p.shake.slot[i].extra[t] = randBi (5, (uint32_t) i, (uint32_t) t); p.shake.slot[i].sync = i % 3 != 0; }
            for (int q = 0; q < 3; ++q) for (int c = 0; c < 2; ++c) { p.quality = (Quality) q; p.character = (Character) c; auto o = run (x, p, makeShape (Shape::square, 1), fs, 37, {}, true, [] (Transport& t, double s) { t.ppq = std::fmod (s * 7.3, 5.0); t.playing = std::fmod (s, .7) < .5; }); expect (finite (o, 20) && o.allocs == 0, std::string ("Milkshake: Volllast stabil ") + cn[c] + "/" + qn[q], o.cpu); }
            p.bypass = true; p.mix = 0; p.gain = 1; p.quality = Quality::balanced; p.character = Character::clean; auto o = run (x, p, flat (0), fs, 128); double e = 0; for (size_t i = (size_t) o.latency; i < x.size(); ++i) e = std::max (e, (double) std::abs (o.l[i] - x[i - (size_t) o.latency])); expect (e == 0, "Milkshake: Bypass bleibt bitgenau", e);
        }
    }
    {   // NaN/Inf im Eingang vergiftet nichts
        auto x = sine (300, 48000, 3); x[20000] = NAN; x[20001] = INFINITY; for (int q = 0; q < 3; ++q) { auto p = with (0, q); expect (finite (run (x, p, makeShape (Shape::saw, 1), 48000, 128), 1.5f), std::string ("NaN-fest ") + qn[q]); }
    }
    {   // Modulation einzeln
        const double fs = 48000; ModulationEngine m; const int N = 48000; V l ((size_t) N), r ((size_t) N), in ((size_t) N, 0.f); std::vector<uint8_t> z ((size_t) N);
        Curve ramp; ramp.add ({ 0, 0 }); ramp.add ({ 1, 1 });
        auto go = [&] (ModParams p, double ppq = 0) { m.prepare (fs); m.setCurve (ramp); m.process (p, { true, ppq, 120 }, in.data(), l.data(), r.data(), z.data(), N); };
        ModParams p; p.cycleBeats = 1; p.range = 12;
        go (p); expect (std::abs (l[12000] - 6) < .02, "Sync: Viertel, Mitte des Zyklus", l[12000]);
        p.cycleBeats = 1.5; go (p); expect (std::abs (l[18000] - 6) < .02, "Sync: punktiertes Viertel", l[18000]);
        p.cycleBeats = 2 / 3.; go (p); expect (std::abs (l[8000] - 6) < .02, "Sync: Viertel-Triole (2/3 Beat)", l[8000]);
        p.cycleBeats = 4; go (p, 34); expect (std::abs (l[10] - 6) < .02, "Sync: Einstieg mitten im Takt", l[10]);
        p.cycleBeats = 1; p.phase = .25f; go (p); expect (std::abs (l[4] - 3) < .02, "Phase", l[4]); p.phase = 0;
        p.stereoPhase = .5f; go (p); expect (std::abs (r[4] - 6) < .02 && std::abs (l[4]) < .02, "Stereo Offset", r[4]); p.stereoPhase = 0;
        p.stereoSpread = 1; go (p); expect (std::abs (r[4] - l[4] - 1) < 1e-4, "Stereo Spread", r[4] - l[4]); p.stereoSpread = 0;
        p.loop = false; go (p); expect (std::abs (l[40000] - 12) < .02, "One-Shot haelt Endwert", l[40000]); p.loop = true;
        p.every = 2; go (p); expect (std::abs (l[12000]) == 0 && std::abs (l[36000] - 6) < .02, "Every 2", l[36000]); p.every = 1;
        p.sync = false; p.cycleHz = 4; go (p); expect (std::abs (l[6000] - 6) < .02, "Freie Rate", l[6000]); p.sync = true;
        p.motion = .5f; go (p); expect (std::abs (l[12000] - 3) < .02, "Motion", l[12000]); p.motion = 1;
        p.depth = -1; go (p); expect (std::abs (l[12000] + 6) < .02, "Depth negativ", l[12000]); p.depth = 1;
        p.scale = Scale::fifths; go (p); expect (l[4000] == 0 && l[16000] == 7, "Scale Snap Quinten", l[16000]); p.scale = Scale::off;
        p.releaseMs = 200; go (p); expect (l[24100] > 10, "Release haelt nach", l[24100]); p.releaseMs = 0;
        p.attackMs = 200; go (p); expect (l[12000] < 4, "Attack bremst", l[12000]); p.attackMs = 0;
        p.smoothMs = 50; go (p); expect (maxStep (l, 0) < .05, "Smoothing", maxStep (l, 0)); p.smoothMs = 0;
        for (int i = 0; i < N; ++i) in[(size_t) i] = i > 20000 && i < 24000 ? .8f : 0.f;
        p.trigger = Trigger::audio; p.loop = false; go (p); int start = 0; for (int i = 0; i < N && ! start; ++i) if (z[(size_t) i]) start = i;
        expect (start > 20000 && start < 20200, "Audio-Trigger", start); expect (std::abs (l[(size_t) start + 12000] - 6) < .05, "Audio-Trigger startet Kurve", l[(size_t) start + 12000]);
        p.trigger = Trigger::host; p.loop = true; p.humanize = p.drift = p.stepChance = 1; p.mutate = .5f; go (p); V a = l; go (p); expect (a == l, "Zufall reproduzierbar mit Seed"); p.seed = 9; go (p); expect (a != l, "anderer Seed, andere Bewegung");
    }
    {   // Kurvenlogik
        double jump = 0, at0 = 0; Curve c = makeShape (Shape::random, 5); for (int i = 0; i < 1000; ++i) { const float x = (float) i / 1000; at0 = std::max (at0, (double) std::abs (evaluateMutated (c, x, 0, 3) - c.evaluate (x))); }
        for (int i = 0; i < 200; ++i) { double s = 0; for (int k = 0; k < 500; ++k) s += std::abs (evaluateMutated (c, (float) k / 500, (float) i / 200, 3) - evaluateMutated (c, (float) k / 500, (float) (i + 1) / 200, 3)) / 500.0; jump = std::max (jump, s); }
        expect (at0 == 0, "Mutate 0 = Original", at0); expect (jump < .03, "Mutate stetig", jump);
        bool ok = true; for (uint32_t s = 0; s < 3000; ++s) { Curve r = randomise (c, s, 1, .5f + (float) (s % 48)); ok = ok && r.num >= 2 && r.pts[0].x == 0 && r.pts[(size_t) r.num - 1].x == 1; for (int i = 0; i < r.num; ++i) ok = ok && std::abs (r.pts[(size_t) i].y) <= 1 && (i == 0 || r.pts[(size_t) i].x >= r.pts[(size_t) i - 1].x); } expect (ok, "Randomize gueltig fuer 3000 Seeds");
        Curve bad; bad.add ({ NAN, INFINITY, NAN }); bad.sanitise(); expect (bad.num == 2 && std::isfinite (bad.evaluate (.5f)), "defekte Kurvendaten werden repariert");
    }
    {   // Dauerlauf 3 min, alle Clean-Qualitaeten: Tonhoehe stimmt am Ende noch
        for (int q = 0; q < 3; ++q) { auto p = with (0, q); p.mod.range = 7; Curve c; c.add ({ 0, 1 }); c.add ({ .5f, 1, 0, true }); c.add ({ .5f, -1 }); c.add ({ 1, -1 }); p.mod.cycleBeats = 4; auto o = run (sine (440, 48000, 180), p, c, 48000, 512);
            const double L = o.latency / 48000., e = cents (freq (o.l, 48000, 176 + L + .05, 176.9 + L), 440 * std::pow (2, 7 / 12.)); expect (std::abs (e) < 8, std::string ("Dauerlauf ") + qn[q], e); }
    }
    {   // MOOD: DRUNK, STONED, SPACED OUT
        const double fs = 48000; const V x = vowelish (fs, 6); Curve c; for (int i = 0; i < 4; ++i) c.add ({ (float) i / 4, i % 2 ? 1.0f : 0.0f, 0, true }); c.add ({ 1, 0 });
        auto diff = [] (const V& a, const V& b) { double d = 0, e = 0; for (size_t i = a.size() / 8; i < a.size(); ++i) { d += (a[i] - b[i]) * (a[i] - b[i]); e += a[i] * a[i]; } return d / e; };
        CoreParams dry; dry.mod.range = 5; const Out sober = run (x, dry, c, fs, 256); float ModParams::* const which[] = { &ModParams::drunk, &ModParams::stoned, &ModParams::spaced }; const char* const names[] = { "DRUNK", "STONED", "SPACED OUT" };
        for (int m = 0; m < 3; ++m)
        {
            CoreParams p = dry; p.mod.*which[m] = 1; const Out full = run (x, p, c, fs, 256); expect (finite (full, 2) && diff (sober.l, full.l) > .05, std::string (names[m]) + " hoerbar", diff (sober.l, full.l));
            const Out again = run (x, p, c, fs, 64); expect (diff (full.l, again.l) < .02, std::string (names[m]) + " unabhaengig von der Blockgroesse", diff (full.l, again.l));
auto bend = [&] (float amount) { ModParams q = dry.mod; q.seed = 5; q.*which[m] = amount; ModulationEngine e; e.prepare (fs); e.setCurve (c); const int n = 48000 * 8; V l ((size_t) n), r ((size_t) n); std::vector<uint8_t> z ((size_t) n); e.process (q, { false, 0, 120 }, l.data(), l.data(), r.data(), z.data(), n); return l; };
            const V none = bend (0), some = bend (.01f), lots = bend (1); double a = 0, b = 0; for (size_t i = 0; i < none.size(); ++i) { a += std::abs (some[i] - none[i]); b += std::abs (lots[i] - none[i]); } a /= (double) none.size(); b /= (double) none.size(); expect (a > 0 && a < .15 && b > 4 * a, std::string (names[m]) + " setzt sanft ein", a);
        }
        for (int q = 0; q < 3; ++q) for (int ch = 0; ch < 2; ++ch) for (int mode = 0; mode < 3; ++mode)
        {
            CoreParams p = dry; p.quality = (Quality) q; p.character = (Character) ch; p.mod.range = 24; p.mod.drunk = p.mod.stoned = p.mod.spaced = 1; if (mode == 1) p.mod.loop = false; if (mode == 2) { p.mod.trigger = Trigger::audio; p.mod.scale = Scale::minor; }
            const Out o = run (x, p, c, fs, 256); double e = 0; for (float v : o.l) e += v * v; expect (finite (o, 3) && std::sqrt (e / (double) o.l.size()) > .003, std::string ("Alle drei voll: ") + qn[q] + " " + cn[ch] + " " + std::to_string (mode), std::sqrt (e / (double) o.l.size()));
        }
        {   // Regler im Lauf auf und zu: kein Knacken
            const V s = sine (220, fs, 4); CoreParams p = dry; p.mod.range = 0; auto sweep = [] (CoreParams& q, double t) { q.mod.drunk = q.mod.stoned = q.mod.spaced = t < 1 ? 0.0f : t < 2 ? .8f : t < 3 ? .3f : 0.0f; };
            const Out o = run (s, p, c, fs, 256, sweep); expect (maxStep (o.l, 24000) < .06, "Umschalten im Lauf knackt nicht", maxStep (o.l, 24000));
        }
        {   CoreParams p = dry; p.mod.range = 0; const V h = sine (6000, fs, 2); p.mod.stoned = 1; auto rms = [] (const V& v) { double e = 0; for (size_t i = v.size() / 2; i < v.size(); ++i) e += v[i] * v[i]; return std::sqrt (e); }; const double db = 20 * std::log10 (rms (run (h, p, c, fs, 256).l) / rms (h)); expect (db < -12 && db > -45, "STONED macht dumpfer", db); }
    }
    std::printf ("\n%d Pruefungen, %d Fehler\n", checks, fails);
    return fails ? 1 : 0;
}
