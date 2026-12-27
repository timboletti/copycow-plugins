// Sound engine tests without JUCE. With a folder argument it also writes WAV examples.
#include "../Source/dsp/Engine.h"
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>
using namespace moo;
static int fails = 0;
static void check (bool ok, const std::string& w, const std::string& i = {}) { if (! ok) ++fails; std::printf ("%s %s   %s\n", ok ? "ok   " : "FAIL ", w.c_str(), i.c_str()); }
struct Buf { std::vector<float> l, r; explicit Buf (size_t n) : l (n), r (n) {} };
static float rms (const std::vector<float>& v, size_t a = 0, size_t b = 0) { if (! b) b = v.size(); double s = 0; for (size_t i = a; i < b; ++i) s += v[i] * v[i]; return (float) std::sqrt (s / (double) (b - a)); }
static float peak (const std::vector<float>& v) { float p = 0; for (float x : v) p = std::max (p, std::isfinite (x) ? std::abs (x) : 1e9f); return p; }
static Buf music (double fs, double sec)
{
    Buf b ((size_t) (fs * sec)); std::mt19937 g (3); std::uniform_real_distribution<float> u (-1, 1); const double notes[8] = { 220, 261.63, 329.63, 392, 440, 392, 329.63, 293.66 };
    for (size_t i = 0; i < b.l.size(); ++i) { const double t = i / fs, bt = std::fmod (t, 0.25), f = notes[(int) (t * 4) % 8]; double s = 0; for (int h = 1; h < 6; ++h) s += std::sin (6.28318530718 * f * h * t) / h; s *= std::exp (-bt * 9) * 0.35; s += u (g) * std::exp (-std::fmod (t, 0.5) * 70) * 0.3; b.l[i] = (float) s; b.r[i] = (float) (s * 0.9); }
    return b;
}
static Buf run (Engine& e, const Buf& in, const Params& p, const bool* ticks = nullptr, int block = 256)
{
    Buf o (in.l.size()); for (size_t i = 0; i < in.l.size(); i += block) { const int n = (int) std::min ((size_t) block, in.l.size() - i); e.process (&in.l[i], &in.r[i], ticks ? ticks + i : nullptr, &o.l[i], &o.r[i], n, p); } return o;
}
static void wav (const std::string& f, const Buf& b, int fs)
{
    FILE* o = std::fopen (f.c_str(), "wb"); const uint32_t n = (uint32_t) b.l.size() * 4, x = 36 + n, r = (uint32_t) fs, br = r * 4, s = 16; const uint16_t a = 1, c = 2, ba = 4, bp = 16;
    std::fwrite ("RIFF", 1, 4, o); std::fwrite (&x, 4, 1, o); std::fwrite ("WAVEfmt ", 1, 8, o); std::fwrite (&s, 4, 1, o); std::fwrite (&a, 2, 1, o); std::fwrite (&c, 2, 1, o); std::fwrite (&r, 4, 1, o); std::fwrite (&br, 4, 1, o); std::fwrite (&ba, 2, 1, o); std::fwrite (&bp, 2, 1, o); std::fwrite ("data", 1, 4, o); std::fwrite (&n, 4, 1, o);
    for (size_t i = 0; i < b.l.size(); ++i) { int16_t v[2] = { (int16_t) (std::max (-1.f, std::min (1.f, b.l[i])) * 32767), (int16_t) (std::max (-1.f, std::min (1.f, b.r[i])) * 32767) }; std::fwrite (v, 2, 2, o); } std::fclose (o);
}
int main (int argc, char** argv)
{
    auto E = std::make_unique<Engine>(); Engine& e = *E; const char* qn[4] = { "bright", "cold", "tape", "crushed" };
    for (double fs : { 44100.0, 48000.0, 96000.0, 192000.0 })
    {
        const Buf in = music (fs, 4);
        for (int q = 0; q < 4; ++q)
        {
            Params p; p.quality = q; e.prepare (fs, 5); const auto t0 = std::chrono::steady_clock::now(); const Buf o = run (e, in, p); const double sec = std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count();
            check (rms (o.l) > 0.01f && peak (o.l) <= 1.3f, std::string ("sound ") + qn[q] + " " + std::to_string ((int) fs), "rms " + std::to_string (rms (o.l)) + " in " + std::to_string (rms (in.l)) + " peak " + std::to_string (peak (o.l)) + " cpu " + std::to_string (sec / 4 * 100) + "% latency " + std::to_string (e.latency()));
        }
    }
    // Latency: in delay mode with a synced tick, an impulse must come back exactly one tick later.
    for (double fs : { 44100.0, 48000.0, 96000.0 }) for (int q = 0; q < 4; ++q)
    {
        const int beat = (int) (fs / 4); Buf in ((size_t) (fs * 8)); std::vector<char> t (in.l.size()); for (size_t i = 0; i < t.size(); i += beat) t[i] = 1;
        const size_t at = (size_t) beat * 24; for (int k = 0; k < 64; ++k) in.l[at + k] = in.r[at + k] = 0.5f * std::sin (3.14159f * k / 64);
        Params p; p.quality = q; p.delay = true; p.density = 0.5f; p.time = 0; p.shape = 0; p.size = 0.5f; e.prepare (fs, 5);
        const Buf o = run (e, in, p, (const bool*) t.data()); size_t best = 0; for (size_t i = at; i < at + beat * 3 && i < o.l.size(); ++i) if (std::abs (o.l[i]) > std::abs (o.l[best])) best = i;
        const double err = (double) best - (double) (at + 32 + beat + e.latency()); check (std::abs (err) < fs * 0.004, std::string ("synced echo in time ") + qn[q] + " " + std::to_string ((int) fs), std::to_string (err / fs * 1000) + " ms");
    }
    { // block size must not matter
        const Buf in = music (48000, 2); Params p; p.quality = 1; p.hiccup = p.flip = p.wander = 0.5f; e.prepare (48000, 9); const Buf a = run (e, in, p, nullptr, 512); e.prepare (48000, 9); const Buf b = run (e, in, p, nullptr, 37); float d = 0; for (size_t i = 0; i < a.l.size(); ++i) d = std::max (d, std::abs (a.l[i] - b.l[i])); check (d < 1e-6f, "independent of the block size", std::to_string (d));
    }
    { // random settings, garbage input, everything moving
        std::mt19937 g (1); std::uniform_real_distribution<float> u (0, 1); float worst = 0; bool fin = true; e.prepare (44100, 3);
        for (int k = 0; k < 400; ++k)
        {
            Params p; p.freeze = u (g) < 0.2f; p.delay = u (g) < 0.3f; p.quality = (int) (u (g) * 3.99f); p.scale = (int) (u (g) * 6.99f); p.density = u (g); p.size = u (g); p.shape = u (g); p.time = u (g); p.pitch = u (g) * 48 - 24;
            p.rTime = u (g) * 2 - 1; p.rSize = u (g) * 2 - 1; p.rShape = u (g) * 2 - 1; p.rPitch = u (g) * 2 - 1; p.feedback = u (g) < 0.3f ? 1 : u (g); p.reverb = u (g); p.flip = u (g); p.hop = u (g); p.hiccup = u (g); p.glide = u (g); p.wander = u (g); p.moo = u (g);
            Buf in = music (44100, 0.3); if (k % 7 == 0) for (auto& x : in.l) x *= 20; if (k % 11 == 0) in.l[100] = NAN; if (k % 13 == 0) in.r[50] = INFINITY;
            std::vector<char> t (in.l.size()); for (size_t i = 0; i < t.size(); i += 1 + (size_t) (u (g) * 9000)) t[i] = 1;
            const Buf o = run (e, in, p, k & 1 ? (const bool*) t.data() : nullptr, 64); const float pk = std::max (peak (o.l), peak (o.r)); worst = std::max (worst, pk); for (float x : o.l) fin = fin && std::isfinite (x);
        }
        check (fin && worst < 2.0f, "400 random settings with bad input stay stable", "peak " + std::to_string (worst));
    }
    { // each freak control changes the sound; zero is neutral
        const Buf in = music (48000, 6); Params z; z.density = 0.85f; e.prepare (48000, 4); const Buf base = run (e, in, z);
        struct T { const char* n; float Params::* m; }; for (auto t : { T { "flip", &Params::flip }, { "hop", &Params::hop }, { "hiccup", &Params::hiccup }, { "glide", &Params::glide }, { "wander", &Params::wander }, { "moo", &Params::moo } })
        { Params p = z; p.*(t.m) = 0.8f; e.prepare (48000, 4); const Buf o = run (e, in, p); double d = 0; for (size_t i = 0; i < o.l.size(); ++i) d += std::pow (o.l[i] - base.l[i], 2); d = std::sqrt (d / o.l.size()); check (d > 0.01 && peak (o.l) < 1.3f, std::string (t.n) + " does something", "diff " + std::to_string (d) + " rms " + std::to_string (rms (o.l)) + " vs " + std::to_string (rms (base.l))); }
    }
    { // freeze holds the sound after the input stops
        Params p; e.prepare (48000, 4); Buf in = music (48000, 5); run (e, in, p); p.freeze = true; Buf sil (48000 * 8); const Buf o = run (e, sil, p); check (rms (o.l, 48000 * 6) > 0.01f, "freeze keeps sounding", std::to_string (rms (o.l, 48000 * 6))); p.freeze = false; Buf s2 (48000 * 20); const Buf q = run (e, s2, p); check (rms (q.l, 48000 * 16) < 1e-4f, "silence after unfreezing", std::to_string (rms (q.l, 48000 * 16)));
    }
    if (argc > 1) { const Buf in = music (48000, 8); wav (std::string (argv[1]) + "/in.wav", in, 48000); Params p; p.moo = 1; p.density = 0.75f; e.prepare (48000, 4); wav (std::string (argv[1]) + "/moo.wav", run (e, in, p), 48000); }
    std::printf ("%d failed\n", fails); return fails != 0;
}
