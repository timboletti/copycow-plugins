#pragma once
#include "../Source/dsp/Engine.h"
#include <memory>
#include <cstdio>
struct Buf { std::vector<float> L, R; double fs; };
inline Buf renderHit (const zap::State& s, double fs, double sec, float vel = 1, int which = 3, int block = 64)
{
    auto e = std::make_unique<zap::Engine>(); e->prepare (fs); e->setState (s);
    Buf b; b.fs = fs; const int n = (int) (sec * fs); b.L.resize ((size_t) n); b.R.resize ((size_t) n);
    if (which & 1) e->hit (0, vel);
    if (which & 2) e->hit (1, vel);
    for (int i = 0; i < n; i += block) e->render (b.L.data() + i, b.R.data() + i, std::min (block, n - i));
    return b;
}
inline void wav (const char* path, const Buf& b)
{
    FILE* f = fopen (path, "wb"); const int n = (int) b.L.size(); int v; short s;
    auto w4 = [&] (int x) { v = x; fwrite (&v, 4, 1, f); }; auto w2 = [&] (int x) { s = (short) x; fwrite (&s, 2, 1, f); };
    fwrite ("RIFF", 4, 1, f); w4 (36 + n * 4); fwrite ("WAVEfmt ", 8, 1, f); w4 (16); w2 (1); w2 (2); w4 ((int) b.fs); w4 ((int) b.fs * 4); w2 (4); w2 (16); fwrite ("data", 4, 1, f); w4 (n * 4);
    for (int i = 0; i < n; ++i) { w2 ((int) (std::clamp (b.L[i], -1.0f, 1.0f) * 32767)); w2 ((int) (std::clamp (b.R[i], -1.0f, 1.0f) * 32767)); } fclose (f);
}
