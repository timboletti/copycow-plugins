#include "PlaitsVoice.h"
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#ifdef _WIN32
 #include <malloc.h>
#endif
#include "plaits/dsp/voice.h"
#include "plaits/resources.h"
#include "stmlib/utils/random.h"

namespace trimoo {

namespace {
constexpr double coreRate = 48000; constexpr int block = 12;
// Gefensterter Sinc, 256 Zwischenstellungen, dazwischen linear
struct Resampler
{
    static constexpr int taps = 32, phases = 256;
    std::array<float, taps * (phases + 1)> table {}; std::array<float, 64> ring {}; unsigned at = 0; double pos = 0, step = 1; bool direct = true;
    void prepare (double host)
    {
        step = coreRate / host; direct = std::abs (step - 1) < 1.0e-9; ring.fill (0); at = 0; pos = 0; const double cut = 0.46 * std::min (1.0, host / coreRate) * 2, pi = 3.14159265358979;
        for (int p = 0; p <= phases; ++p)
        {
            double sum = 0; float* row = &table[(size_t) (p * taps)];
            for (int k = 0; k < taps; ++k) { const double x = k - (taps / 2 - 1) - (double) p / phases, w = x / (taps / 2), win = std::abs (w) >= 1 ? 0 : 0.42 + 0.5 * std::cos (pi * w) + 0.08 * std::cos (2 * pi * w), s = std::abs (x) < 1.0e-9 ? cut : std::sin (pi * cut * x) / (pi * x); row[k] = (float) (s * win); sum += row[k]; }
            for (int k = 0; k < taps; ++k) row[k] = (float) (row[k] / sum);
        }
    }
    template <typename Source> float next (Source&& source)
    {
        if (direct) return source();
        while (pos >= 1) { ring[at++ & 63] = source(); pos -= 1; }
        const double q = pos * phases; const int i = (int) q; const float f = (float) (q - i), *a = &table[(size_t) (i * taps)], *b = a + taps; float s = 0;
        for (int k = 0; k < taps; ++k) s += ring[(at - (unsigned) taps + (unsigned) k) & 63] * (a[k] + (b[k] - a[k]) * f);
        pos += step; return s;
    }
};
// Lautheit je Engine angeglichen, gemessen
const float trim[24] = { 0.71f, 0.84f, 0.60f, 0.67f, 0.63f, 0.89f, 2.51f, 0.45f, 1.00f, 0.89f, 0.89f, 1.26f, 1.00f, 1.58f, 1.26f, 1.58f, 1.78f, 1.00f, 1.41f, 2.82f, 1.12f, 0.79f, 1.26f, 1.12f };
}

struct PlaitsVoice::Core
{
    // Nullen von Anfang an, denn der Originalcode setzt nicht jedes Feld. So klingt jeder Start gleich
   #ifdef _WIN32
    static void* operator new (size_t n) { void* p = _aligned_malloc (n, 64); if (p == nullptr) throw std::bad_alloc(); std::memset (p, 0, n); return p; }
    static void operator delete (void* p) { _aligned_free (p); }
   #else
    static void* operator new (size_t n) { void* p = nullptr; if (posix_memalign (&p, 64, n) != 0) throw std::bad_alloc(); std::memset (p, 0, n); return p; }
    static void operator delete (void* p) { std::free (p); }
   #endif
    alignas (16) char memory[32768]; plaits::Voice voice; plaits::Patch patch; plaits::Modulations mods; plaits::Voice::Frame frames[block];
    Resampler resampler; float ready[block] {}; int readyAt = block; double rate = 48000;
    int trigger = 0; float accent = 0.8f, gain = 0, gate = 0, env = 0, dcIn = 0, dcOut = 0, follow = 0; double sub = 0; bool held = false, high = false, down = false, rising = false; float rise = 1, amp = 1; int engine = -1, quiet = 0;   // quiet: so viele Bloecke ist schon nichts mehr zu hoeren

    void init()
    {
        std::memset (memory, 0, sizeof (memory)); stmlib::BufferAllocator a (memory, sizeof (memory)); voice.Init (&a); std::memset (&patch, 0, sizeof (patch)); std::memset (&mods, 0, sizeof (mods));
        readyAt = block; trigger = 0; gain = gate = env = dcIn = dcOut = follow = 0; sub = 0; held = high = down = rising = false; rise = amp = 1; engine = -1; quiet = 0;
    }
    void fill (const VoiceControls& c)
    {
        if (trigger || high || held || rising) quiet = 0; else if (quiet >= 2000) { std::fill (ready, ready + block, 0.0f); readyAt = 0; return; }   // seit einer halben Sekunde still: schlafen bis zum naechsten Anschlag, das spart den Kern
        const bool holding = c.decay >= hold; patch.engine = c.engine; patch.harmonics = c.harmonics; patch.timbre = c.timbre; patch.morph = c.morph; patch.lpg_colour = c.colour; patch.decay = holding ? 0.5f : c.decay; patch.note = c.note; mods.note = 0;
        // ATTACK: Note blendet ein, solange wartet das Ausklingen. Klingt noch etwas, geht es vorher in 3 ms weg
        const float swell = attackSeconds (c.attack), step = block / (float) coreRate, amp0 = amp; const bool wait = trigger && swell > 0 && amp > 0;
        if (wait) { rising = false; amp = std::max (0.0f, amp - 0.09f); }
        else if (trigger)   // eine neue Flanke braucht vorher einen Block Pause
        {
            if (high) high = false; else { trigger = 0; high = true; gate = 0.02f + 1.6f * c.decay * c.decay; env = 1; voice.set_accent (accent); rising = swell > 0; rise = rising ? 0.0f : 1.0f; }
        }
        else if (high && ! held && ! rising && (gate -= block / (float) coreRate) <= 0) high = false;
        if (! high && ! held && ! trigger) down = false;
        const bool ring = holding && ! down && ! trigger && ! rising; if (ring) patch.decay = 0.97f;   // bei vollem DECAY klingt jeder Klang nach dem Loslassen so lange aus wie kurz vor Anschlag
        mods.trigger = high ? 1.0f : 0.0f; mods.trigger_patched = true; mods.level_patched = (holding && ! ring) || rising; mods.level = rising && ! holding ? (voice.enveloped() ? accent : 1.0f) : down || trigger ? accent : 0.0f;
        if (rising && (rise += step / std::max (swell, step)) >= 1) { rise = 1; rising = false; } if (! wait) amp = rise * (0.4f + 0.6f * rise);
        voice.Render (patch, mods, frames, block); engine = c.engine;
        // Zupf- und Trommelmodelle klingen von selbst aus. DECAY verkuerzt sie zusaetzlich
        const float fall = (holding && held) || rising ? 1.0f : voice.enveloped() ? std::exp (-block / (float) coreRate / (0.05f * std::pow (2.0f, 8.0f * c.decay))) : 1.0f; const float next = env * fall, t = trim[c.engine];
        const double inc = 440.0 * std::pow (2.0, (c.note - 81.0) / 12.0) / coreRate; const bool fm6 = c.engine >= 2 && c.engine <= 4;
        for (int i = 0; i < block; ++i)
        {
            const float o = frames[i].out * (1.0f / 32768); float a = frames[i].aux * (1.0f / 32768);
            if (fm6) { follow += (std::abs (o) - follow) * (std::abs (o) > follow ? 0.02f : 0.0006f); sub += inc; sub -= std::floor (sub); a = std::sin (6.2831853f * (float) sub) * follow * 1.5f; }   // FM6 hat im Original kein eigenes AUX: hier ein Sub
            const float e = env + (next - env) * (float) (i + 1) / block, x = (o + (a - o) * c.aux) * t * (voice.enveloped() ? e : 1.0f);
            dcOut = x - dcIn + 0.9985f * dcOut; dcIn = x; ready[i] = dcOut * (amp0 + (amp - amp0) * (float) (i + 1) / block);
        }
        env = next; readyAt = 0; float top = 0; for (float x : ready) top = std::max (top, std::abs (x)); quiet = top < 1.0e-5f ? quiet + 1 : 0;
    }
};

PlaitsVoice::PlaitsVoice() : core (new Core) { core->init(); }
PlaitsVoice::~PlaitsVoice() = default;
void PlaitsVoice::prepare (double r) { core.reset (new Core); stmlib::Random::Seed (0x21); core->rate = r; core->init(); core->resampler.prepare (r); }
int PlaitsVoice::latency (double r) { return std::abs (r - coreRate) < 1.0e-6 ? 0 : (int) std::lround ((Resampler::taps / 2) * r / coreRate); }
void PlaitsVoice::trigger (float a, bool h) { core->trigger = 1; core->accent = a; core->held = h; core->down = true; }
void PlaitsVoice::release() { core->held = core->rising = false; core->gate = 0; }
void PlaitsVoice::render (const VoiceControls& c, float* out, int n) { auto& k = *core; auto source = [&] { if (k.readyAt >= block) k.fill (c); return k.ready[k.readyAt++]; }; for (int i = 0; i < n; ++i) out[i] = k.resampler.next (source); }
void PlaitsVoice::setBank (int b, const uint8_t* d) { core->voice.SetUserData (2 + b, d); }
const uint8_t* PlaitsVoice::builtInBank (int b) { return plaits::fm_patches_table[b]; }
void PlaitsVoice::picture (const VoiceControls& c, float* out, int n)
{
    auto& k = *core; auto p = k.patch; plaits::Modulations m; std::memset (&m, 0, sizeof (m)); p.engine = c.engine; p.note = c.note; p.harmonics = c.harmonics; p.timbre = c.timbre; p.morph = c.morph; p.decay = 0.5f; p.lpg_colour = 0.5f;
    for (int i = 0; i < 6; ++i) k.voice.Render (p, m, k.frames, block);
    for (int i = 0; i < n;) { k.voice.Render (p, m, k.frames, block); for (int j = 0; j < block && i < n; ++j, ++i) { const float o = k.frames[j].out * (1.0f / 32768), a = k.frames[j].aux * (1.0f / 32768); out[i] = o + (a - o) * c.aux; } }
}

} // namespace trimoo
