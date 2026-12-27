#include "PitchEngines.h"
#include "signalsmith-stretch.h"

namespace pitchfork
{
/*  Zeitabbildung
    -------------
    phi[t] = Summe aller Pitchverhaeltnisse bis Eingangssample t. Der gedehnte Strom ist so definiert, dass
    sein Sample k den Inhalt der Eingangszeit T(k) = phi^-1(k) traegt. Der Lesekopf steht zur Ausgabezeit t bei
    phi[t - L]. Damit ist der Inhalt am Ausgang immer genau L Samples alt, egal wie sich der Pitch bewegt.
    Der Vocoder rechnet outLat Samples voraus und braucht inLat Samples nach der Blockmitte; mit
    L = inLat + 2 * outLat ist die Zukunft der Kurve bis zu einem Verhaeltnis von 0.5 (-12 HT) dauerhaft bekannt.
    Darunter wird T begrenzt: der Inhalt kommt dann etwas spaeter, faellt aber nicht aus. */
struct HybridEngine::Path
{
    int channels = 2, firstChannel = 0, inLat = 0, outLat = 0, L = 0;
    signalsmith::stretch::SignalsmithStretch<float> stretch { 0x50C0 };
    Ring<float> input[2], stretched[2];
    Ring<double> phi;
    int64_t now = 0, written = 0, fed = 0, inv = 0;
    std::vector<float> tmp[2];

    struct Source { const Ring<float>* ring; int64_t start;
        struct Ch { const Ring<float>& r; int64_t s; float operator[] (int i) const { return r[s + i]; } };
        Ch operator[] (int c) const { return { ring[c], start }; } };

    void prepare (double fs)
    {
        stretch.configure (channels, (int) (fs * 0.12), (int) (fs * 0.03), true);
        inLat = stretch.inputLatency(); outLat = stretch.outputLatency();
        L = inLat + 2 * outLat + 2 * SincReader::ahead + kChunk;
        for (int c = 0; c < 2; ++c)
        {
            input[c].prepare ((size_t) (2 * L + 8 * kChunk));
            stretched[c].prepare ((size_t) (64 * kChunk));
            tmp[c].assign ((size_t) (32 * kChunk), 0.0f);
        }
        phi.prepare ((size_t) (2 * L + 8 * kChunk));
        start();
    }

    void start()
    {
        stretch.reset();
        // Vorgeschichte: Pitch 0, also phi[t] = t
        now = 0;
        for (int64_t t = -L - kChunk; t <= 0; ++t) phi[t] = (double) t;
        written = -L - SincReader::ahead;
        inv = written + outLat;
        fed = inv + inLat;
        for (auto& r : stretched) r.clear();
    }

    int64_t inverse (int64_t k)
    {
        while (inv < now && phi[inv + 1] <= (double) k) ++inv;
        return inv;
    }

    void process (const EngineBlock& b)
    {
        for (int i = 0; i < b.n; ++i)
        {
            ++now;
            for (int c = 0; c < channels; ++c) input[c][now] = b.in[firstChannel + c][i];
            phi[now] = phi[now - 1] + (double) b.ratioNow[firstChannel][i];
        }
        const int64_t target = (int64_t) std::floor (phi[now - L]) + SincReader::ahead + 1;
        const int need = (int) std::clamp<int64_t> (target - written, 0, (int64_t) tmp[0].size());
        if (need > 0)
        {
            const int64_t feedTo = std::clamp (inverse (written + need + outLat) + inLat, fed, now);
            float* o[2] = { tmp[0].data(), tmp[1].data() };
            stretch.process (Source { input, fed + 1 }, (int) (feedTo - fed), o, need);
            fed = feedTo;
            for (int k = 0; k < need; ++k) { ++written; for (int c = 0; c < channels; ++c) stretched[c][written] = tmp[c][(size_t) k]; }
        }
        const auto& sinc = SincReader::get();
        for (int i = 0; i < b.n; ++i)
        {
            const double pos = phi[now - b.n + 1 + i - L];
            for (int c = 0; c < channels; ++c)
                b.out[firstChannel + c][i] = sinc.read (stretched[c], pos, b.ratioOut[firstChannel][i]);
        }
    }
};

HybridEngine::HybridEngine (bool l) : linked (l) {}
HybridEngine::~HybridEngine() = default;
void HybridEngine::prepare (double fs)
{
    SincReader::get();
    for (int c = 0; c < (linked ? 1 : 2); ++c)
    {
        paths[c] = std::make_unique<Path>();
        paths[c]->channels = linked ? 2 : 1;
        paths[c]->firstChannel = c;
        paths[c]->prepare (fs);
    }
}
void HybridEngine::start() { for (auto& p : paths) if (p) p->start(); }
int HybridEngine::latency() const { return paths[0]->L; }
void HybridEngine::process (const EngineBlock& b) { for (auto& p : paths) if (p) p->process (b); }
} // namespace pitchfork
