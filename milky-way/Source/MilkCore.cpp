#include "MilkCore.h"
#include "Clean2x.h"
#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <new>
#ifdef _WIN32
 #include <malloc.h>
#endif
#include "elements/dsp/fx/reverb.h"
#include "elements/dsp/ominous_voice.h"
#include "elements/dsp/voice.h"
#include "stmlib/utils/random.h"

namespace elements { extern const float chords[11][5]; }

namespace milky {
namespace {
constexpr float dt = (float) (kBlock / kCoreRate), pi2 = 6.2831853f;
float lerp (float a, float b, float k) { return a + (b - a) * k; }
float clamp (float v, float a = 0, float b = 1) { return std::min (b, std::max (a, v)); }
float toward (float seconds) { return 1 - std::exp (-dt / std::max (1.0e-4f, seconds)); }   // Anteil je Block

// Gefensterter Sinc, 256 Zwischenstellungen, dazwischen linear. Zwei Kanaele
struct Resampler
{
    static constexpr int taps = 32, phases = 256;
    std::array<float, taps * (phases + 1)> table {}; std::array<std::array<float, 64>, 2> ring {}; unsigned at = 0; int zeros = taps; double pos = 0, step = 1;
    void prepare (double host)
    {
        step = kCoreRate / host; for (auto& r : ring) r.fill (0); at = 0; zeros = taps; pos = 0; const double cut = 0.46 * std::min (1.0, host / kCoreRate) * 2, pi = 3.14159265358979;
        for (int p = 0; p <= phases; ++p)
        {
            double sum = 0; float* row = &table[(size_t) (p * taps)];
            for (int k = 0; k < taps; ++k) { const double x = k - (taps / 2 - 1) - (double) p / phases, w = x / (taps / 2), win = std::abs (w) >= 1 ? 0 : 0.42 + 0.5 * std::cos (pi * w) + 0.08 * std::cos (2 * pi * w), s = std::abs (x) < 1.0e-9 ? cut : std::sin (pi * cut * x) / (pi * x); row[k] = (float) (s * win); sum += row[k]; }
            for (int k = 0; k < taps; ++k) row[k] = (float) (row[k] / sum);
        }
    }
    template <typename Source> void next (Source&& source, float& l, float& r)
    {
        while (pos >= 1) { float &a = ring[0][at & 63], &b = ring[1][at & 63]; source (a, b); zeros = a == 0 && b == 0 ? std::min (taps, zeros + 1) : 0; ++at; pos -= 1; }
        if (zeros >= taps) { l = r = 0; pos += step; return; }
        const double q = pos * phases; const int i = (int) q; const float f = (float) (q - i), *a = &table[(size_t) (i * taps)], *b = a + taps; l = r = 0;
        for (int k = 0; k < taps; ++k) { const float c = a[k] + (b[k] - a[k]) * f; const auto j = (at - (unsigned) taps + (unsigned) k) & 63; l += ring[0][j] * c; r += ring[1][j] * c; }
        pos += step;
    }
};
struct Band   // Bandpass mit Spitze 1
{
    float a = 0, b = 0, g = 0, k = 1, h = 1; void set (float hz, float q) { g = std::tan (3.14159265f * hz / (float) kCoreRate); k = 1 / q; h = 1 / (1 + g * (g + k)); }
    float operator() (float x) { const float v3 = x - b, v1 = h * (a + g * v3), v2 = b + g * v1; a = 2 * v1 - a; b = 2 * v2 - b; return v1 * k; }
};
struct Stimme
{
    elements::Voice body[2]; elements::OminousVoice omen[2]; float lastGain = 0, lastBull = 0;
    int note = -1, index = 0, wantNote = -1, mode = Body, quiet = 0; float velocity = 0.8f, wantVelocity = 0, env = 0, amp = 0, fade = 1, age = 0, power = 0, makeup = 1; double sub = 0; std::array<float, 8> phase {}; float from = 0, way = 1;   // GLIDE: Abstand zum alten Ton und wie weit schon gerutscht
   
    bool twin = false, twinStruck = false; bool gate = false, down = false, latched = false, active = false, restart = false; int stamp = 0;
};
}

struct MilkCore::Impl
{
    // Nullen von Anfang an, denn der Originalcode setzt nicht jedes Feld. So klingt jeder Start gleich
   #ifdef _WIN32
    static void* operator new (size_t n) { void* p = _aligned_malloc (n, 64); if (p == nullptr) throw std::bad_alloc(); std::memset (p, 0, n); return p; }
    static void operator delete (void* p) { _aligned_free (p); }
   #else
    static void* operator new (size_t n) { void* p = nullptr; if (posix_memalign (&p, 64, n) != 0) throw std::bad_alloc(); std::memset (p, 0, n); return p; }
    static void operator delete (void* p) { std::free (p); }
   #endif

    Stimme v[kVoices]; elements::Reverb reverb; uint16_t memory[32768]; Resampler resampler; Controls c; std::array<float, kParams> now {};
    float l[kBlock], r[kBlock]; int readyAt = kBlock, counter = 0; double clock = 0; float bendTo = 0, bendNow = 0, wheelTo = 0, wheelNow = 0, mooPhase = 0, sayT = -1, say = 0; bool pedal = false, wasHold = false, wasSay = false, first = true; int solo = -1;
    // Saettigung mit doppelter Abtastrate. Der Klangkern selbst bleibt bei 32 kHz
    using Half = clean2x::HalfBand<31>; struct Clean { Half mooHalf, endHalf; clean2x::Tanh mooSat; clean2x::Excess end; clean2x::Delay<Half::latency> mooDry, endDry; } clean[2]; static constexpr int cleanDelay = 2 * Half::latency;
    const float* lean = nullptr; Band form[2][3]; float dcIn[2] {}, dcOut[2] {}, hp[2] {}, dry = 1, wet = 0; Shown* shown = nullptr;

    void init()
    {
        stmlib::Random::Seed (0x21); reverb.Init (memory); std::memset (memory, 0, sizeof (memory));
        for (int i = 0; i < kVoices; ++i) { auto& s = v[i]; s.index = i; s.note = -1; s.active = s.gate = s.down = s.latched = s.restart = false; for (size_t k = 0; k < 8; ++k) s.phase[k] = std::fmod ((float) (i * 8 + (int) k) * 2.399963f, pi2); }
        readyAt = kBlock; hush = 0; clock = 0; mooPhase = 0; sayT = -1; say = 0; first = true; pedal = wasHold = wasSay = false; bendTo = bendNow = wheelTo = wheelNow = 0; solo = -1; numBefore = numGroup = 0; groupAt = -1; for (auto& s : v) { s.from = 0; s.way = 1; } std::fill (&ear[0][0], &ear[0][0] + 4, 0.0f); listened = window = want = got = 0; gainTo = gainNow = 1; window0 = 1.0e9f; heardMode = -1; for (int k = 0; k < 2; ++k) { clean[k] = Clean(); clean[k].mooSat (0.25f); clean[k].end.soft = 0.26; dcIn[k] = dcOut[k] = hp[k] = 0; for (auto& b : form[k]) b.a = b.b = 0; }
    }

    //==============================================================================
    void begin (Stimme& s, int note, float velocity)
    {
        const bool ringing = s.active && s.note == note && ! s.restart && s.mode == c.mode;
        if (! ringing) { for (auto& b : s.body) b.Init(); for (auto& o : s.omen) o.Init(); s.env = 0; s.sub = 0; s.power = 0; s.makeup = 1; }
        s.twin = s.twinStruck = now[Herd] > 0.004f || c.v[Herd] > 0.004f; s.note = note; s.velocity = velocity; s.mode = c.mode; s.active = true; s.restart = false; s.gate = true; s.fade = 1; s.amp = 1; s.age = 0; s.quiet = 0; s.stamp = ++counter; s.wantNote = -1;
    }
    // GLIDE: Was kurz hintereinander kommt, ist ein Akkord. Jeder seiner Toene rutscht vom naechsten Ton des Akkords davor
    float slideNow (const Stimme& s) const { const float w = 1 - s.way; return s.from * w * w; }   // sofort los, am Ende sanft ankommen
    float before[kVoices * 2] {}, group[kVoices] {}; int numBefore = 0, numGroup = 0; double groupAt = -1;
    float slideFrom (int note)
    {
        if (groupAt < 0 || clock - groupAt > 0.07)
        {
            numBefore = 0; for (int i = 0; i < numGroup; ++i) before[numBefore++] = group[i]; for (auto& s : v) if (s.active && s.gate && ! s.restart && numBefore < kVoices * 2) before[numBefore++] = (float) s.note + slideNow (s);
            groupAt = clock; numGroup = 0;
        }
        if (numGroup < kVoices) group[numGroup++] = (float) note;
        float best = 0; for (int i = 0; i < numBefore; ++i) if (const float d = before[i] - (float) note; i == 0 || std::abs (d) < std::abs (best)) best = d; return best;
    }
    bool anyGate() const { for (auto& s : v) if (s.active && s.gate) return true; return false; }
    void noteOn (int note, float velocity)
    {
        for (auto& s : v) if (s.active && s.gate && s.note == note && ! s.restart) { if (s.latched && ! s.down) { s.latched = false; s.gate = false; return; } s.gate = false; }   // HOLD: nochmal antippen laesst los
        if (! anyGate() && sayT < 0) mooPhase = 0;                    // neue Phrase beginnt mit geschlossenem Maul
        const float away = slideFrom (note); Stimme* best = nullptr; for (auto& s : v) if (s.active && s.note == note && ! s.restart) best = &s;
        if (best) { best->gate = false; retrigger = retrigger | 1u << best->index; best->wantVelocity = velocity; best->down = true; best->latched = false; ++best->stamp; return; }
        for (auto& s : v) if (! s.active) { best = &s; break; }
        if (! best) for (auto& s : v) if (! s.gate && (! best || s.amp < best->amp)) best = &s;
        if (! best) { best = &v[0]; for (auto& s : v) if (s.stamp < best->stamp) best = &s; }
        if (best->active) { best->restart = true; best->wantNote = note; best->wantVelocity = velocity; best->note = note; best->gate = true; best->stamp = ++counter; } else begin (*best, note, velocity);
        best->down = true; best->latched = false; best->from = away; best->way = now[Glide] > 0.004f || c.v[Glide] > 0.004f ? 0.0f : 1.0f;
    }
    void noteOff (int note)
    {
        for (auto& s : v) if (s.active && s.note == note && s.down) { s.down = false; if (c.hold || pedal) s.latched = true; else if (retrigger >> s.index & 1) lateOff |= 1u << s.index; else s.gate = false; }
    }
    void letGo() { for (auto& s : v) if (s.latched && ! s.down) { s.latched = false; s.gate = false; } }
    unsigned retrigger = 0, lateOff = 0;

    //==============================================================================
    void fill (const Controls& next)
    {
        c = next; for (size_t k = 0; k < kParams; ++k) now[k] = first ? c.v[k] : now[k] + (c.v[k] - now[k]) * (k == Tune ? 1.0f : 0.06f); first = false;
        if (wasHold && ! c.hold && ! pedal) letGo(); wasHold = c.hold; bendNow += (bendTo - bendNow) * 0.1f; wheelNow += (wheelTo - wheelNow) * 0.05f; clock += dt;
        // SAY MOO: ein Muh auf Knopfdruck. Spielt gerade niemand, springt eine Kuh ein
        if (c.say && ! wasSay) { sayT = 0; if (! anyGate()) { solo = 45; noteOn (solo, 0.8f); for (auto& s : v) if (s.note == solo) s.down = false; } } wasSay = c.say;
        float sayBend = 0; if (sayT >= 0) { sayT += dt / 2.0f; if (sayT > 0.72f && solo >= 0) { for (auto& s : v) if (s.active && s.note == solo && ! s.down && ! s.latched) s.gate = false; solo = -1; } if (sayT >= 1) { sayT = -1; mooPhase = 0; } else sayBend = -2.5f * std::exp (-sayT * 9) - 3.0f * clamp ((sayT - 0.55f) / 0.45f); }
        say += ((sayT >= 0 && sayT < 0.9f ? 1.0f : 0.0f) - say) * toward (0.06f);
        const float drunk = now[Drunk], stoned = now[Stoned], spaced = now[Spaced]; mooPhase += dt * (1.0f + 0.9f * now[Moo]) * (1 - 0.5f * stoned); if (mooPhase > pi2) mooPhase -= pi2; const float open = sayT >= 0 ? std::pow (std::max (0.0f, std::sin (3.14159265f * clamp (sayT * 1.1f))), 0.7f) : 0.5f - 0.5f * std::cos (mooPhase);
        const float moo = std::max (clamp (now[Moo] + wheelNow), say), tune = (now[Tune] - 0.5f) * 48;

        std::fill (l, l + kBlock, 0.0f); std::fill (r, r + kBlock, 0.0f); int sounding = 0; expected = 0; youngest = 1.0e9f;
        for (auto& s : v)
        {
            if (! s.active) { publish (s, 0); continue; }
            if (s.mode != c.mode && ! s.restart) { s.restart = true; s.wantNote = s.gate ? s.note : -1; s.wantVelocity = s.velocity; }
            if (s.restart && s.fade <= 0) { if (s.wantNote < 0) { s.active = s.restart = false; publish (s, 0); continue; } const bool g = s.gate, d = s.down, la = s.latched; const int st = s.stamp; begin (s, s.wantNote, s.wantVelocity); s.gate = g; s.down = d; s.latched = la; s.stamp = st; }
            ++sounding; voice (s, moo, open, tune, sayBend);
        }
        if (retrigger) for (auto& s : v) if (retrigger >> s.index & 1) { s.gate = ! (lateOff >> s.index & 1); s.velocity = s.wantVelocity; s.amp = 1; s.fade = 1; s.age = 0; s.twinStruck = s.twin; ++counter; s.quiet = 0; if (lateOff >> s.index & 1) s.gate = false; }
        retrigger = lateOff = 0;

        // Kein Ton, kein Muh und auch der Hall seit einer Sekunde unter -120 dB: schlafen, bis wieder jemand spielt
        const bool asleep = sounding == 0 && sayT < 0 && hush >= 1.0f && glow <= 0 && spaced <= 0.001f;
        if (! asleep)
        {
        // Muhen: Formantfilter von M ueber OO nach AH. Ganz aufgedreht bleibt vom geraden Klang nichts uebrig
        float hz[3], a[3]; mouth (open, hz, a); const float q[3] = { lerp (4, 6, moo), lerp (5, 8, moo), lerp (5, 9, moo) }; for (auto& f : form) for (int k = 0; k < 3; ++k) f[k].set (hz[k], q[k]);
        const float dryTo = std::pow (1 - moo, 1.4f), wetTo = std::pow (moo, 0.75f) * lerp (0.52f, 0.68f, open), heat = 2.2f + 1.6f * moo; float* ch[2] = { l, r };
        for (int k = 0; k < 2; ++k) for (int i = 0; i < kBlock; ++i)
        {
            const float f = (float) (i + 1) / kBlock, warm = lerp (hot, heat, f), d = clean[k].mooHalf.process (ch[k][i], [&] (float y) { return clean[k].mooSat (y * warm + 0.25f) - 0.2449187f; }), x = clean[k].mooDry (ch[k][i]); hp[k] += (d - hp[k]) * 0.009f; const float e0 = d - hp[k]; air[k] += (e0 - air[k]) * 0.13f; const float e = e0 + 2.4f * moo * (e0 - air[k]);   // Hoehen dazu, daran erkennt man den Vokal
           
            ch[k][i] = x * lerp (dry, dryTo, f) + (form[k][0] (e) * a[0] + form[k][1] (e) * a[1] + form[k][2] (e) * a[2]) * lerp (wet, wetTo, f);
        }
        dry = dryTo; wet = wetTo; hot = heat;
        moods (drunk, stoned, spaced);

        const float sp = now[Space]; reverb.set_diffusion (0.65f); reverb.set_lp (0.72f + 0.2f * now[Light]); reverb.set_input_gain (0.22f); reverb.set_time (std::min (0.985f, 0.40f + 0.57f * std::sqrt (sp) + 0.25f * spaced)); reverb.set_amount (std::min (0.82f, sp * 0.72f + 0.35f * spaced)); reverb.Process (l, r, kBlock);
        float left = 0; for (int i = 0; i < kBlock; ++i) left = std::max (left, std::max (std::abs (l[i]), std::abs (r[i]))); hush = sounding == 0 && left < 1.0e-6f ? hush + dt : 0;
        } else { std::fill (l, l + kBlock, 0.0f); std::fill (r, r + kBlock, 0.0f); }
        float* ch[2] = { l, r };
        master += (c.master - master) * 0.06f; const float out = now[Level] * now[Level] * 1.5f * autoStage (c.set[Level] * c.set[Level] * 1.5f) * master * (c.on ? 1.0f : 0.0f); float top = 0;
        if (! asleep) for (int k = 0; k < 2; ++k) for (int i = 0; i < kBlock; ++i)
        {
            float x = ch[k][i]; dcOut[k] = x - dcIn[k] + 0.997f * dcOut[k]; dcIn[k] = x; x = dcOut[k] * (last + (out - last) * (float) (i + 1) / kBlock); top = std::max (top, std::abs (x)); const float cut = clean[k].endHalf.process (x, clean[k].end); x = std::min (0.97f, std::max (-0.97f, clean[k].endDry (x) - cut)); ch[k][i] = std::isfinite (x) ? x : 0.0f;
        }
        if (shown && top > 1.0f) shown->tooLoud.store (true, std::memory_order_relaxed);
        last = out; if (! std::isfinite (dcOut[0] + dcOut[1])) init();
        if (shown) { shown->open.store (open, std::memory_order_relaxed); shown->saying.store (say, std::memory_order_relaxed); shown->moo.store (moo, std::memory_order_relaxed); } readyAt = 0; ignore (sounding);
    }
    //==============================================================================
    // DRUNK schwankt (die Tonhoehe dazu in voice), STONED wird dunkel und nickt ein, SPACED OUT schickt eine Oktave hoeher immer weiter in den Hall
    float nod() const { const float x = std::sin ((float) clock * 0.85f), y = x > 0 ? x * x : 0; return y * y * y * y; }   // alle sieben Sekunden kurz weg
    void moods (float drunk, float stoned, float spaced)
    {
        const float t = (float) clock, swing = drunk * (0.75f * std::sin (t * 1.7f) + 0.25f * std::sin (t * 0.63f + 1)), panTo[2] = { 1 - 0.75f * std::max (0.0f, swing), 1 - 0.75f * std::max (0.0f, -swing) }, dip = 1 - 0.55f * stoned * nod(), dark = stoned < 0.004f ? 1.0f : 1 - std::exp (-pi2 * 11000 * std::pow (0.10f, stoned) * (1 - 0.45f * stoned * nod()) / (float) kCoreRate);
        const float shine = spaced * 0.85f, back = 0.5f * spaced; if (spaced > 0.001f || glow > 0) glow = spaced > 0.001f ? 6 : glow - dt; float* ch[2] = { l, r };
        for (int i = 0; i < kBlock; ++i)
        {
            const float f = (float) (i + 1) / kBlock; for (int k = 0; k < 2; ++k) { float x = ch[k][i] * lerp (pan[k], panTo[k] * dip, f); const float w = lerp (darkWas, dark, f); lp[k][0] += (x - lp[k][0]) * w; lp[k][1] += (lp[k][0] - lp[k][1]) * w; ch[k][i] = stoned > 0.004f || darkWas < 1 ? lerp (x, lp[k][1], lerp (hazeWas, std::min (1.0f, stoned * 6), f)) : x; }
            if (glow <= 0) continue;
            // Zwei Lesekoepfe laufen doppelt so schnell und blenden ineinander: eine Oktave hoeher
            float up[2] {}; for (int h = 0; h < 2; ++h) { const float p = std::fmod (grain + (float) h * 0.5f, 1.0f), w = std::sin (3.14159265f * p), at = (float) grainSize * (1 - p) + 2; const int whole = (int) at; const float part = at - (float) whole; for (int k = 0; k < 2; ++k) up[k] += w * w * lerp (tape[k][(size_t) (tapeAt - whole) & 8191], tape[k][(size_t) (tapeAt - whole - 1) & 8191], part); }
            grain += 1.0f / grainSize; if (grain >= 1) grain -= 1;
            for (int k = 0; k < 2; ++k) { const float in = ch[k][i] + up[1 - k] * lerp (backWas, back, f); smooth[k][0] += (in - smooth[k][0]) * 0.5f; smooth[k][1] += (smooth[k][0] - smooth[k][1]) * 0.5f; const float y = smooth[k][1]; tape[k][(size_t) tapeAt & 8191] = std::isfinite (y) ? std::min (2.0f, std::max (-2.0f, y)) : 0.0f; }
            ++tapeAt; for (int k = 0; k < 2; ++k) ch[k][i] = ch[k][i] * lerp (1 - 0.3f * shineWas, 1 - 0.3f * shine, f) + up[k] * lerp (shineWas, shine, f);
        }
        for (int k = 0; k < 2; ++k) pan[k] = panTo[k] * dip; darkWas = dark; hazeWas = std::min (1.0f, stoned * 6); shineWas = shine; backWas = back;
    }
    static constexpr int grainSize = 3600; float tape[2][8192] {}, smooth[2][2] {}, lp[2][2] {}, pan[2] { 1, 1 }, grain = 0, glow = 0, darkWas = 1, hazeWas = 0, shineWas = 0, backWas = 0, hot = 2.2f, air[2] {}; unsigned tapeAt = 0;

    //==============================================================================
    // AUTO GAIN: vergleicht, wie laut es ist, mit dem, was Anschlag, Huellkurve und Zahl der Toene erwarten lassen. Der Unterschied kommt
    // vom Klang und wird ausgeglichen. Gehoert wird nur rund um neue Toene und nach dem Drehen, damit Ausklingendes nicht hochgezogen wird.
    float autoStage (float trim)
    {
        float e = 0; float* ch[2] = { l, r }; for (int k = 0; k < 2; ++k) for (int i = 0; i < kBlock; ++i) { auto& f = ear[k]; const float a = ch[k][i] - (f[0] += (ch[k][i] - f[0]) * 0.01365f), b = a - (f[1] += (a - f[1]) * 0.2551f), y = a + 0.58f * b; e += y * y; }   // tiefe Toene zaehlen weniger, hohe etwas mehr
        e *= trim * trim / (2 * kBlock); float moved = 0; for (size_t k = 0; k < kParams; ++k) { if (k == Level || k == Tune || k == Glide) continue; moved += std::abs (c.set[k] - heardAt[k]); heardAt[k] = c.set[k]; } if (c.mode != heardMode) { heardMode = c.mode; moved = 1; }
        const bool steady = now[Bow] + now[Blow] > 0.15f || c.mode == Omen; if (moved > 0.004f) { listened = std::min (listened, 0.1f); }
        if (youngest < window0) window = 1.5f + 7 * now[Attack] * now[Attack]; window0 = youngest; window = steady ? std::max (window, 1.0f) : window - dt;
        if (window > 0 && expected > 1.0e-3f && std::isfinite (e)) { listened += dt; const float a = 1 - std::exp (-dt / std::min (4.0f, std::max (0.1f, listened))); want += (expected - want) * a; got += (e - got) * a; }
        if (! c.autoGain) { gainTo = 1; } else if (listened > 0.08f && want > 1.0e-5f) gainTo = std::min (2.8f, std::max (0.25f, std::sqrt (kLoud * want / std::max (1.0e-9f, got))));
        gainNow *= std::pow (gainTo / gainNow, toward (0.09f)); if (! std::isfinite (gainNow)) gainNow = 1; if (shown) shown->autoDb.store (20 * std::log10 (gainNow), std::memory_order_relaxed); return gainNow;
    }
    static constexpr float kLoud = 0.0054f;
    float ear[2][2] {}, heardAt[kParams] {}, listened = 0, window = 0, window0 = 1.0e9f, youngest = 1.0e9f, expected = 0, want = 0, got = 0, gainTo = 1, gainNow = 1; int heardMode = -1;
    float last = 0, master = 1, hush = 0; static void ignore (int) {}
    void publish (Stimme& s, float e) { if (! shown) return; const auto i = (size_t) s.index; shown->note[i].store (s.note, std::memory_order_relaxed); shown->start[i].store (s.stamp, std::memory_order_relaxed); shown->gate[i].store (s.gate && s.active, std::memory_order_relaxed); shown->env[i].store (e, std::memory_order_relaxed); shown->slide[i].store (slideNow (s), std::memory_order_relaxed); }

    void voice (Stimme& s, float moo, float open, float tune, float sayBend)
    {
        const float attack = 0.004f + 7 * now[Attack] * now[Attack] + 0.8f * now[Stoned] * now[Stoned], release = (0.06f + 12 * now[Release] * now[Release]) * (1 + now[Stoned]), drunk = now[Drunk], stoned = now[Stoned], stray = now[Stray], herd = now[Herd], light = now[Light], tx = now[Texture], t = (float) clock; s.age += dt;
        s.env = s.gate ? std::min (1.0f, s.env + (1.25f - s.env) * toward (attack / 1.6f)) : s.env * (1 - toward (release / 3)); if (! s.gate) s.amp *= 1 - toward (release / 2.6f + 0.08f);
        if (s.restart) s.fade = std::max (0.0f, s.fade - dt / 0.012f);
        auto wander = [&] (int k, float speed) { return 0.6f * std::sin (t * speed + s.phase[(size_t) k]) + 0.4f * std::sin (t * speed * 1.618f + s.phase[(size_t) (k + 1) & 7]); };
        const float mooBend = moo * (s.gate ? -2.3f * std::exp (-s.age / (0.22f + 0.25f * std::min (2.0f, attack))) + 0.2f * std::sin (t * 1.9f + s.phase[2]) : -2.0f * (1 - std::min (1.0f, s.amp * 1.3f)));
        // DRUNK trifft den Ton erst daneben, findet ihn und schwankt weiter. STONED leiert und sackt beim Einnicken ab
        const float miss = 1.6f * std::sin ((float) s.stamp * 2.4f + 0.9f) * std::exp (-s.age / 0.28f), reel = drunk * (miss + 0.30f * std::sin (t * 1.7f) + 0.30f * wander (7, 2.1f)), sag = stoned * (0.22f * std::sin (t * 0.55f) - 1.3f * nod());
        s.way = std::min (1.0f, s.way + dt / MilkCore::glideTime (std::max (0.0f, now[Glide])));
        const float pitch = clamp ((float) s.note + slideNow (s) + tune + bendNow + mooBend + sayBend + reel + sag + stray * 0.10f * wander (0, 0.9f) + lean[s.index], 0, 120);

        elements::Patch p {}; p.exciter_envelope_shape = 1; p.envelope = s.env;
        p.exciter_bow_level = now[Bow] * (1 + stray * 0.4f * wander (3, 0.5f)); p.exciter_blow_level = now[Blow] * (1 + stray * 0.4f * wander (4, 0.6f)); p.exciter_strike_level = now[Strike] * 0.8f;   // darueber mischt das Original den rohen Schlag dazu
        p.exciter_bow_timbre = 0.3f + 0.6f * light; p.exciter_blow_meta = tx; p.exciter_blow_timbre = 0.22f + 0.5f * light; p.exciter_strike_meta = tx; p.exciter_strike_timbre = 0.25f + 0.55f * light; p.exciter_signature = (float) s.index / kVoices;
        p.resonator_geometry = clamp (now[Shape] + (c.mode == Chord ? 0 : stray * 0.02f * wander (5, 0.4f)), 0, 0.999f); p.resonator_brightness = clamp (light + stray * 0.18f * wander (6, 0.7f), 0, 0.999f); p.resonator_damping = lerp (0.93f, 0.12f, now[Damp]);
        p.resonator_position = clamp (0.03f + 0.94f * now[Spot] + stray * 0.22f * wander (1, 0.45f), 0.01f, 0.99f); p.resonator_modulation_offset = 0.05f + 0.1f * (float) (s.index & 3) / 3;
        const float silence[kBlock] = {}; float raw[kBlock], center[kBlock], sides[kBlock], L[kBlock] = {}, R[kBlock] = {};
        // HERD: zwei leicht verstimmte Resonatoren, links und rechts
        const float near = 1 - 0.85f * herd, second = clamp (herd * 4), norm = 1 / std::sqrt (1 + second * second * 0.8f), cents = 0.02f * herd + 0.10f * herd * herd;
        if (herd > 0.004f && ! s.twin) { s.twin = true; s.twinStruck = false; for (int k = 1; k < 2; ++k) { s.body[k].Init(); s.omen[k].Init(); } }   // mitten im Ton dazugedreht: kein neuer Anschlag
        const float blowed = p.exciter_blow_level, bowed = p.exciter_bow_level, struck = p.exciter_strike_level;
        for (int k = 0; k < (s.twin ? 2 : 1); ++k)
        {
            p.exciter_blow_level = blowed; p.exciter_bow_level = bowed; p.exciter_strike_level = k && ! s.twinStruck ? 0.0f : struck; const float m = pitch + (k ? cents : -cents), hz = 440 * std::pow (2.0f, (m - 69) / 12); p.resonator_modulation_frequency = (0.35f + 0.09f * (float) ((s.index * 2 + k) % 7)) / (float) kCoreRate;
            if (s.mode == Omen) { p.exciter_blow_level = clamp (now[Bow] * 0.4f + now[Blow]); p.exciter_strike_level = now[Strike]; p.exciter_bow_level = 0.5f + (float) k * 0.004f; p.exciter_blow_meta = 0.15f + 0.5f * tx; p.exciter_strike_meta = 0.1f + 0.7f * tx; p.exciter_blow_timbre = 0.1f + 0.5f * now[Bow]; p.exciter_strike_timbre = 0.1f + 0.45f * tx; p.resonator_brightness = 0.05f + 0.55f * light; p.resonator_damping = 0.15f + 0.4f * light; s.omen[k].Process (p, m, 0.3f, s.gate, silence, silence, raw, center, sides, kBlock); }
            else { s.body[k].set_resonator_model (s.mode == Body ? elements::RESONATOR_MODEL_MODAL : s.mode == Wire ? elements::RESONATOR_MODEL_STRING : elements::RESONATOR_MODEL_STRINGS); s.body[k].Process (p, hz / (float) kCoreRate, 0.35f + 0.6f * s.velocity, s.gate, silence, silence, raw, center, sides, kBlock); }
            const float a = (k ? near * second : 1.0f) * norm, b = (k ? second : near) * norm, spread = 0.55f;
            for (int i = 0; i < kBlock; ++i) { const float x = center[i], y = sides[i] * spread; L[i] += (x + y) * a; R[i] += (x - y) * b; }
        }
        // Pegelausgleich: Resonatoren sind je nach Ton und Material sehr verschieden laut
        float e = 0; for (int i = 0; i < kBlock; ++i) e += L[i] * L[i] + R[i] * R[i]; e /= 2 * kBlock; if (! std::isfinite (e) || e > 1.0e6f) { for (auto& b : s.body) b.Init(); for (auto& o : s.omen) o.Init(); s.power = 0; publish (s, 0); return; }
        s.power += (e - s.power) * toward (e > s.power ? 0.05f : 0.5f); const float want = clamp (std::pow (0.11f / std::max (1.0e-5f, std::sqrt (s.power)), 0.8f), 0.05f, 10.0f), was = s.makeup;
        if (s.gate && s.power > 1.0e-7f) s.makeup *= std::pow (want / s.makeup, toward (want < s.makeup ? 0.03f : 0.6f)); if (! std::isfinite (s.makeup)) s.makeup = 1;
        float top = 1.0e-6f; for (int i = 0; i < kBlock; ++i) top = std::max (top, std::max (std::abs (L[i]), std::abs (R[i]))); s.makeup = std::min (s.makeup, 0.75f / top);   // Anschlag nicht lauter als der Ton
        const float g = (0.45f + 0.55f * s.velocity) * s.amp * s.fade * 0.75f, g0 = std::min (was, 0.75f / top) * gBefore (s, g), g1 = s.makeup * g; s.lastGain = g;
        const double inc = 440 * std::pow (2.0, (pitch - 69) / 12) / kCoreRate * (pitch + 0 > 47 ? 0.5 : 1.0); const float bull = now[Bull] * 0.30f * s.env * (0.45f + 0.55f * s.velocity) * s.fade * (s.gate ? 1.0f : s.amp);
        for (int i = 0; i < kBlock; ++i) { const float f = (float) (i + 1) / kBlock, a = lerp (g0, g1, f); s.sub += inc; if (s.sub >= 1) s.sub -= 1; if (bull <= 0 && s.lastBull <= 0) { l[i] += L[i] * a; r[i] += R[i] * a; continue; } const float w = std::sin (pi2 * (float) s.sub), b = (w + 0.18f * std::sin (2 * pi2 * (float) s.sub)) * lerp (s.lastBull, bull, f); l[i] += L[i] * a + b; r[i] += R[i] * a + b; }
        s.lastBull = bull; if (s.gate) { youngest = std::min (youngest, s.age); const float q = (0.45f + 0.55f * s.velocity) * std::max (s.env, now[Strike] > 0.1f && s.mode != Omen ? std::min (1.0f, s.age * 6) * now[Strike] : 0.0f) * s.fade; expected += q * q; }
        const float seen = std::max (s.env, now[Strike] > 0.1f && s.mode != Omen ? std::min (1.0f, s.age * 6) : 0.0f); publish (s, (s.gate ? seen : std::min (seen, s.amp)) * s.fade);
        if (! s.gate && ! s.restart && (s.amp < 0.0008f)) { s.active = false; s.lastBull = s.lastGain = 0; publish (s, 0); } ignore ((int) open);
    }
    static float gBefore (Stimme& s, float g) { return s.age <= dt * 1.5f ? g : s.lastGain; }
};

MilkCore::MilkCore() : impl (new Impl) { impl->init(); impl->shown = &shown; impl->lean = lean; }
MilkCore::~MilkCore() = default;
void MilkCore::prepare (double rate) { impl.reset (new Impl); impl->init(); impl->shown = &shown; impl->lean = lean; impl->resampler.prepare (rate); for (size_t i = 0; i < kVoices; ++i) { shown.env[i] = 0; shown.gate[i] = false; } }
int MilkCore::latency (double rate) { return (int) std::lround ((Resampler::taps / 2 + Impl::cleanDelay) * rate / kCoreRate); }
void MilkCore::noteOn (int n, float v) { impl->noteOn (n, v); }
void MilkCore::noteOff (int n) { impl->noteOff (n); }
void MilkCore::allNotesOff (bool quick) { for (auto& s : impl->v) { s.gate = s.down = s.latched = false; if (quick && s.active) { s.restart = true; s.wantNote = -1; } } impl->retrigger = 0; }
void MilkCore::pedal (bool d) { impl->pedal = d; if (! d && ! impl->c.hold) impl->letGo(); }
void MilkCore::bend (float s) { impl->bendTo = s; }
void MilkCore::wheel (float a) { impl->wheelTo = a; }
int MilkCore::started() const { return impl->counter; }
void MilkCore::mouth (float open, float* hz, float* gain)
{
    static const float shape[3][6] = { { 240, 520, 1900, 1.9f, 0.10f, 0.02f }, { 320, 760, 2200, 1.6f, 0.9f, 0.12f }, { 740, 1190, 2650, 1.2f, 1.35f, 0.75f } };
    const float u = std::min (1.0f, std::max (0.0f, open)) * 2; const int i = u < 1 ? 0 : 1; for (int k = 0; k < 6; ++k) (k < 3 ? hz[k] : gain[k - 3]) = lerp (shape[i][k], shape[i + 1][k], u - (float) i);
}
int MilkCore::chordIndex (float shape) { return std::min (10, std::max (0, (int) (std::min (0.999f, shape) * 10 + 0.5f))); }
float MilkCore::chordNote (float shape, int i) { return elements::chords[chordIndex (shape)][i]; }
void MilkCore::render (float* left, float* right, int n, Source& source)
{
    auto& k = *impl; auto one = [&] (float& a, float& b) { if (k.readyAt >= kBlock) k.fill (source.next()); a = k.l[k.readyAt]; b = k.r[k.readyAt]; ++k.readyAt; };
    int at = shown.tapPos.load (std::memory_order_relaxed); for (int i = 0; i < n; ++i, ++at) { k.resampler.next (one, left[i], right[i]); shown.tap[0][(size_t) (at & (Shown::tapSize - 1))].store (left[i] * quiet, std::memory_order_relaxed); shown.tap[1][(size_t) (at & (Shown::tapSize - 1))].store (right[i] * quiet, std::memory_order_relaxed); }
    shown.tapPos.store (at, std::memory_order_relaxed);
}

} // namespace milky
