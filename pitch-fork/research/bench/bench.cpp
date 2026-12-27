// Phase-0-Benchmark: vergleicht Pitch-Verfahren offline unter Echtzeitbedingungen (Block = 64 Samples).
// Ausgabe: <out>/<engine>__<signal>__<curve>.f32 (mono, L) + timing.csv. Auswertung: analyse.py
// ACHTUNG: linkt Rubber Band (GPL) nur zu Vergleichszwecken. Nicht Teil des Plugins.
#include "signalsmith-stretch.h"
#include <rubberband/RubberBandLiveShifter.h>
#include <algorithm>
#include <chrono>
#include <functional>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>
using V = std::vector<float>;
constexpr double kPi = 3.14159265358979323846;
constexpr int B = 64;

struct Engine {
    virtual ~Engine() = default;
    virtual void prepare (double fs) = 0;
    // ratio[i] = gewuenschtes Pitchverhaeltnis pro Ausgabesample
    virtual void process (const float* const* in, float* const* out, const float* ratio, int n) = 0;
};

struct Ring {
    std::vector<float> d; size_t mask = 0; 
    void init (size_t n) { size_t p = 1; while (p < n) p <<= 1; d.assign (p, 0.f); mask = p - 1; }
    float at (long i) const { return d[(size_t) i & mask]; }
    void set (long i, float v) { d[(size_t) i & mask] = v; }
    float hermite (double pos) const {
        long i = (long) std::floor (pos); float t = (float) (pos - (double) i);
        float a = at (i-1), b = at (i), c = at (i+1), e = at (i+2);
        float c1 = .5f*(c-a), c2 = a - 2.5f*b + 2.f*c - .5f*e, c3 = .5f*(e-a) + 1.5f*(b-c);
        return ((c3*t + c2)*t + c1)*t + b;
    }
};

// Kaiser-Sinc mit Polyphasentabelle; Cutoff-Baenke gegen Aliasing bei Aufwaerts-Pitch
struct Sinc {
    static constexpr int T = 32, P = 256, K = 9; // Baenke: Cutoff 2^(-k/4)
    std::vector<float> tab;
    static double bessel (double x) { double s = 1, t = 1; for (int k = 1; k < 30; ++k) { t *= (x/2/k)*(x/2/k); s += t; } return s; }
    Sinc() : tab ((size_t) K*(P+1)*T) {
        for (int k = 0; k < K; ++k) { double fc = 0.94*std::pow (2.0, -k/4.0);
            for (int p = 0; p <= P; ++p) { double sum = 0; float* h = &tab[(size_t) ((k*(P+1)+p)*T)];
                for (int j = 0; j < T; ++j) { double x = j - (T/2-1) - p/(double) P, w = x/(T/2.0);
                    double win = std::abs (w) < 1 ? bessel (8*std::sqrt (1-w*w))/bessel (8) : 0;
                    double s = std::abs (x) < 1e-9 ? fc : std::sin (kPi*fc*x)/(kPi*x); h[j] = (float) (s*win); sum += h[j]; }
                for (int j = 0; j < T; ++j) h[j] /= (float) sum; } } }
    float read (const Ring& r, double pos, double ratio) const {
        int k = ratio <= 1.0 ? 0 : std::min (K-1, (int) std::ceil (4*std::log2 (ratio)));
        long i = (long) std::floor (pos); double f = (pos - (double) i)*P; int p = (int) f; float t = (float) (f - p);
        const float* a = &tab[(size_t) ((k*(P+1)+p)*T)]; const float* b = a + T; float s = 0;
        for (int j = 0; j < T; ++j) s += r.at (i - (T/2-1) + j)*(a[j] + t*(b[j]-a[j]));
        return s; }
};
static const Sinc kSinc;

// 1) Varispeed: Lesekopf laeuft mit ratio; Anfangsvorrat, damit er bei Aufwaerts-Pitch nicht ueberholt
struct Varispeed : Engine {
    bool sinc; Ring r[2]; long w = 0; double pos = 0;
    explicit Varispeed (bool s) : sinc (s) {}
    void prepare (double fs) override { for (auto& x : r) x.init ((size_t) (fs*12)); w = 0; pos = -fs*2; }
    void process (const float* const* in, float* const* out, const float* q, int n) override {
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) r[c].set (w, in[c][i]); ++w; pos += q[i];
            double p = std::min (pos, (double) w - 20);
            for (int c = 0; c < 2; ++c) out[c][i] = p < 0 && -p > (double) r[0].mask ? 0.f : sinc ? kSinc.read (r[c], p, q[i]) : r[c].hermite (p); } }
};

// 2) Klassischer Zwei-Kopf-Granular-Shifter (ohne Korrelation)
struct Dual : Engine {
    double winMs, W = 0, ph = 0; Ring r[2]; long w = 0;
    explicit Dual (double ms) : winMs (ms) {}
    void prepare (double fs) override { W = fs*winMs/1000; for (auto& x : r) x.init ((size_t) (W*2+64)); }
    void process (const float* const* in, float* const* out, const float* q, int n) override {
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) r[c].set (w, in[c][i]); ++w;
            ph += (1 - q[i])/W; ph -= std::floor (ph); double p2 = ph + .5; p2 -= std::floor (p2);
            float g = (float) std::pow (std::sin (kPi*ph), 2);
            for (int c = 0; c < 2; ++c) out[c][i] = g*r[c].hermite ((double) w - 4 - ph*W) + (1-g)*r[c].hermite ((double) w - 4 - p2*W); } }
};

// 3) Zeitbereich mit korrelationsgesuchtem Spleiss (WSOLA-Prinzip), sample-genauer Pitch
struct Splice : Engine {
    double loMs, hiMs, xfMs, lo = 0, hi = 0; int xf = 0, corr = 0, jmin = 0; double d = 0, dOld = 0; int fade = 0, fadeN = 1; Ring r[2]; long w = 0;
    double coMs; Splice (double l, double h, double x, double co = 8) : loMs (l), hiMs (h), xfMs (x), coMs (co) {}
    void prepare (double fs) override { lo = fs*loMs/1000; hi = fs*hiMs/1000; xf = (int) (fs*xfMs/1000); corr = (int) (fs*coMs/1000); jmin = (int) (fs*.002);
        for (auto& x : r) x.init ((size_t) (hi*3 + corr + 4096)); d = (lo+hi)/2; }
    double score (double base, double cand, int step) const { double xy = 0, yy = 1e-9;
        long a = w - 1 - (long) base, b = w - 1 - (long) cand;
        for (int k = 0; k < corr; k += step) { float x = r[0].at (a-k) + r[1].at (a-k), y = r[0].at (b-k) + r[1].at (b-k); xy += x*y; yy += y*y; }
        return xy/std::sqrt (yy); }
    void process (const float* const* in, float* const* out, const float* q, int n) override {
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) r[c].set (w, in[c][i]); ++w;
            double dd = 1 - q[i]; d += dd; if (fade > 0) dOld += dd;
            double room = std::max (0.0, -dd)*xf + 4;
            if (fade == 0 && (d < std::max (lo, room) || d > hi)) {
                bool up = d < std::max (lo, room); double a = up ? d + jmin : std::max (lo, room) , b = up ? hi : d - jmin, best = -1e30, bd = up ? b : a;
                for (double c = a; c <= b; c += 4) { double s = score (d, c, 4); if (s > best) { best = s; bd = c; } }
                double mid = bd; for (double c = mid-3; c <= mid+3; c += 1) { double s = score (d, c, 1); if (s > best || c == mid-3) { best = s; bd = c; } }
                dOld = d; d = bd + (d - std::floor (d)); fade = fadeN = xf; }
            double pn = (double) w - 1 - std::max (3.0, d); float g = 1;
            if (fade > 0) { g = .5f - .5f*(float) std::cos (kPi*(1 - fade/(double) fadeN)); --fade; }
            for (int c = 0; c < 2; ++c) { float y = r[c].hermite (pn); if (g < 1) y = g*y + (1-g)*r[c].hermite ((double) w - 1 - std::max (3.0, dOld)); out[c][i] = y; } } }
};

// 4) Signalsmith Stretch, native Transposition im Spektrum
struct SigNative : Engine {
    double bl, iv; signalsmith::stretch::SignalsmithStretch<float> s { 1 };
    SigNative (double b, double i) : bl (b), iv (i) {}
    void prepare (double fs) override { s.configure (2, (int) (fs*bl), (int) (fs*iv), true); }
    void process (const float* const* in, float* const* out, const float* q, int n) override { s.setTransposeFactor (q[n/2]); s.process (in, n, out, n); }
};

// 5) Hybrid: Signalsmith nur als Zeitdehner, Tonhoehe sample-genau per Sinc-Lesekopf dahinter
struct Hybrid : Engine {
    double bl, iv; signalsmith::stretch::SignalsmithStretch<float> s { 1 }; Ring r[2]; long w = 0; double pos = 0; V t[2];
    Hybrid (double b, double i) : bl (b), iv (i) {}
    void prepare (double fs) override { s.configure (2, (int) (fs*bl), (int) (fs*iv), true); for (auto& x : r) x.init (8192); for (auto& x : t) x.assign (4096, 0.f); w = 24; }
    void process (const float* const* in, float* const* out, const float* q, int n) override {
        double end = pos; for (int i = 0; i < n; ++i) end += q[i];
        int need = std::max (0, (int) ((long) std::floor (end) + 18 - w)); float* o[2] = { t[0].data(), t[1].data() };
        s.process (in, n, o, need);
        for (int k = 0; k < need; ++k, ++w) for (int c = 0; c < 2; ++c) r[c].set (w, t[c][(size_t) k]);
        for (int i = 0; i < n; ++i) { pos += q[i]; for (int c = 0; c < 2; ++c) out[c][i] = kSinc.read (r[c], pos, q[i]); } }
};

// 6) Referenz: Rubber Band Live Shifter
struct RbLive : Engine {
    int opt; std::unique_ptr<RubberBand::RubberBandLiveShifter> s; V fi[2], fo[2]; size_t bs = 0, fill = 0;
    explicit RbLive (int o) : opt (o) {}
    void prepare (double fs) override { s = std::make_unique<RubberBand::RubberBandLiveShifter> ((size_t) fs, 2, opt | RubberBand::RubberBandLiveShifter::OptionChannelsTogether); bs = s->getBlockSize(); for (int c = 0; c < 2; ++c) { fi[c].assign (bs, 0); fo[c].assign (bs, 0); } }
    void process (const float* const* in, float* const* out, const float* q, int n) override {
        for (int i = 0; i < n; ++i) { for (int c = 0; c < 2; ++c) { out[c][i] = fo[c][fill]; fi[c][fill] = in[c][i]; }
            if (++fill == bs) { fill = 0; s->setPitchScale (q[i]); const float* a[2] = { fi[0].data(), fi[1].data() }; float* b[2] = { fo[0].data(), fo[1].data() }; s->shift (a, b); } } }
};

int main (int argc, char** argv) {
    std::string out = argv[1]; double fs = argc > 2 ? atof (argv[2]) : 48000; int N = (int) (fs*8)/B*B;
    using RL = RubberBand::RubberBandLiveShifter;
    std::vector<std::pair<std::string, std::function<Engine*()>>> E {
        { "tape_hermite", [] { return new Varispeed (false); } }, { "tape_sinc", [] { return new Varispeed (true); } },
        { "dual_40ms", [] { return new Dual (40); } }, { "splice_ll", [] { return new Splice (1, 21, 5); } }, { "splice_bal", [] { return new Splice (2, 50, 10); } },
        { "splice_70", [] { return new Splice (2, 70, 15, 16); } }, { "splice_50c", [] { return new Splice (2, 50, 12, 16); } }, { "splice_ll2", [] { return new Splice (1, 24, 6, 12); } },
        { "sig_50_12", [] { return new SigNative (.05, .0125); } }, { "sig_120_30", [] { return new SigNative (.12, .03); } }, { "sig_120_15", [] { return new SigNative (.12, .015); } },
        { "hyb_50_12", [] { return new Hybrid (.05, .0125); } }, { "hyb_80_20", [] { return new Hybrid (.08, .02); } }, { "hyb_100_25", [] { return new Hybrid (.10, .025); } }, { "hyb_160_40", [] { return new Hybrid (.16, .04); } }, { "hyb_120_30", [] { return new Hybrid (.12, .03); } }, { "hyb_120_15", [] { return new Hybrid (.12, .015); } },
        { "rb_live_short", [] { return new RbLive (RL::OptionWindowShort); } }, { "rb_live_medium", [] { return new RbLive (RL::OptionWindowMedium); } } };

    auto sig = [&] (const std::string& n) { V x ((size_t) N); unsigned s = 1; auto rnd = [&] { s = s*1664525u + 1013904223u; return (float) ((int) s/2147483648.0); };
        for (int i = 0; i < N; ++i) { double t = i/fs, y = 0;
            if (n == "sine") y = .5*std::sin (2*kPi*440*t);
            if (n == "bass") for (int h = 1; h < 12; ++h) y += .3/h*std::sin (2*kPi*55*h*t);
            if (n == "chord") for (double f : { 220.0, 277.18, 329.63, 415.3 }) for (int h = 1; h < 6; ++h) y += .09/h*std::sin (2*kPi*f*h*t + f*h);
            if (n == "hits") { double u = std::fmod (t, .5); y = t < .5 ? 0 : .8*rnd()*std::exp (-u/.005); }
            x[(size_t) i] = (float) y; } return x; };
    auto curve = [&] (const std::string& n) { V q ((size_t) N);
        for (int i = 0; i < N; ++i) { double t = i/fs, st = 0;
            if (n == "0") st = 0; else if (n == "step") st = std::fmod (t, 1.0) < .5 ? 0 : 12; else if (n.rfind ("st", 0) == 0) st = atof (n.c_str()+2);
            else if (n.rfind ("lfo", 0) == 0) st = 12*std::sin (2*kPi*atof (n.c_str()+3)*t);
            q[(size_t) i] = (float) std::pow (2, st/12); } return q; };
    const std::vector<std::pair<std::string, std::string>> cases { {"sine","st7"},{"chord","st7"},{"chord","st-5"},{"chord","st12"},{"chord","st-12"},{"bass","st7"},{"bass","st-5"},{"hits","0"},{"hits","st5"},{"hits","st-5"},{"sine","lfo1"},{"sine","lfo2"},{"sine","lfo4"},{"sine","step"} };
    std::ofstream csv (out + "/timing.csv"); csv << "engine,signal,curve,cpu_pct,worst_block_pct\n";
    for (auto& [name, make] : E) for (auto& [sn, cn] : cases) {
        std::unique_ptr<Engine> e (make()); e->prepare (fs); V x = sig (sn), q = curve (cn), y[2] = { V ((size_t) N), V ((size_t) N) }; std::vector<double> bt;
        for (int i = 0; i < N; i += B) { const float* in[2] = { &x[(size_t) i], &x[(size_t) i] }; float* o[2] = { &y[0][(size_t) i], &y[1][(size_t) i] };
            auto t0 = std::chrono::steady_clock::now(); e->process (in, o, &q[(size_t) i], B); bt.push_back (std::chrono::duration<double> (std::chrono::steady_clock::now() - t0).count()); }
        double sum = 0; for (double b : bt) sum += b; std::sort (bt.begin(), bt.end()); double blk = B/fs;
        csv << name << ',' << sn << ',' << cn << ',' << 100*sum/(N/fs) << ',' << 100*bt[(size_t) (bt.size()*.999)]/blk << '\n';
        std::ofstream f (out + "/" + name + "__" + sn + "__" + cn + ".f32", std::ios::binary); f.write ((char*) y[0].data(), N*4); }
}
