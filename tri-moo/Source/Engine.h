// TRI-MOO: drei Kuehe, ihr Sequencer und die gemeinsame Kette aus Filter und Drive. Ohne JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include "PlaitsVoice.h"

namespace trimoo {

constexpr int kCows = 3, kSteps = 16, kSlots = 4, kNotes = 12;
inline const char* const kCowNames[kCows] = { "BULL", "COW", "CALF" };
inline const char* const kModeNames[3] = { "STACK", "SPLIT", "PASS" };
enum Mode { Stack, Split, Pass };
inline const char* const kDirNames[4] = { "FORWARD", "BACKWARD", "BACK AND FORTH", "DRUNK" };
inline const char* const kSpeedNames[4] = { "HALF", "NORMAL", "DOUBLE", "TRIPLETS" };
inline const double kSpeedBeats[4] = { 0.5, 0.25, 0.125, 1.0 / 6 };
inline const char* const kEarNames[3] = { "FREE", "FILL GAPS", "ANSWER" };

// Reihenfolge am SOUND-Rad, dahinter die Nummer im Plaits-Kern
constexpr int kSounds = 24;
inline const int kEngineOf[kSounds] = { 0, 8, 1, 9, 13, 7,  10, 2, 3, 4, 12, 5,  6, 14, 16, 11, 15, 19,  20, 21, 22, 23, 18, 17 };
inline const char* const kSoundNames[kSounds] = { "VCF SAW", "TWO SAWS", "PHASE", "FOLD", "WAVETABLE", "CHIP", "FM", "FM6 BASS", "FM6 KEYS", "FM6 BELL", "HARMONIC", "TERRAIN",
    "STRINGS", "CHORD", "SWARM", "FORMANT", "MOO", "FENCE", "COWBELL", "HOOF KICK", "SNARE", "HAY HAT", "HAIL", "WIND" };
inline const char* const kGroupNames[4] = { "SAWS", "FM", "CHOIR", "BARN" };

struct Scale { const char* name; int size, step[12]; };
constexpr int kScales = 10;
inline const Scale kScale[kScales] = { { "MINOR PENTA", 5, { 0, 3, 5, 7, 10 } }, { "MAJOR PENTA", 5, { 0, 2, 4, 7, 9 } }, { "MINOR", 7, { 0, 2, 3, 5, 7, 8, 10 } }, { "MAJOR", 7, { 0, 2, 4, 5, 7, 9, 11 } }, { "DORIAN", 7, { 0, 2, 3, 5, 7, 9, 10 } },
    { "PHRYGIAN", 7, { 0, 1, 3, 5, 7, 8, 10 } }, { "HARM MINOR", 7, { 0, 2, 3, 5, 7, 8, 11 } }, { "BLUES", 6, { 0, 3, 5, 6, 7, 10 } }, { "WHOLE TONE", 6, { 0, 2, 4, 6, 8, 10 } }, { "CHROMATIC", 12, { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11 } } };
inline const char* const kRootNames[12] = { "C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B" };
inline int degree (int scale, int n) { const auto& s = kScale[scale]; return n / s.size * 12 + s.step[n % s.size]; }

// Ziele von MILK-SHAKE: acht je Kuh, dann FILTER, DRIVE, PAN je Kuh und WIDE
enum Target { Tune, Harmo, Timbre, Morph, Decay, Aux, Tint, Level, kPerCow };
constexpr int kFilterTarget = kCows * kPerCow, kDriveTarget = kFilterTarget + 1, kPanTarget = kDriveTarget + 1, kWideTarget = kPanTarget + kCows, kTargets = kWideTarget + 1;
inline const float kPanHome[kCows] = { 0.5f, 0.38f, 0.62f };

//==============================================================================
// Ein Schritt. lock: Bit 0 bis 2 = HARMO, TIMBRE, MORPH gelten nur hier
struct Cell { bool on = false, accent = false, hop = false; int note = 0, lock = 0; std::array<float, 3> value {}; };

// Muster, von Oberflaeche und Audio zugleich benutzbar
class Pattern
{
public:
    Cell get (int c, int s) const
    {
        const auto i = (size_t) (c * kSteps + s); const uint32_t x = a[i].load (std::memory_order_relaxed), y = b[i].load (std::memory_order_relaxed); Cell r; r.on = x & 1; r.accent = x & 2; r.hop = x & 4; r.note = std::min (kNotes - 1, (int) (x >> 3 & 15)); r.lock = (int) (y & 7);
        for (int k = 0; k < 3; ++k) r.value[(size_t) k] = (float) (y >> (3 + 9 * k) & 511) / 511.0f; return r;
    }
    void set (int c, int s, const Cell& r)
    {
        const auto i = (size_t) (c * kSteps + s); uint32_t y = (uint32_t) r.lock & 7; for (int k = 0; k < 3; ++k) y |= (uint32_t) std::lround (std::min (1.0f, std::max (0.0f, r.value[(size_t) k])) * 511) << (3 + 9 * k);
        b[i].store (y, std::memory_order_relaxed); a[i].store ((r.on ? 1u : 0) | (r.accent ? 2u : 0) | (r.hop ? 4u : 0) | (uint32_t) std::min (kNotes - 1, std::max (0, r.note)) << 3, std::memory_order_relaxed);
    }
    uint32_t raw (int i, bool locks) const { return (locks ? b : a)[(size_t) i].load(); } void setRaw (int i, uint32_t x, uint32_t y) { a[(size_t) i] = x; b[(size_t) i] = y; }
    static constexpr int size = kCows * kSteps;
private:
    std::array<std::atomic<uint32_t>, size> a {}, b {};
};

struct CowSettings
{
    int sound[kSlots] = { 1, 1, 1, 1 }; bool active[kSlots] = { true, false, false, false }; int slot = 0;   // slot: der in der Oberflaeche gewaehlte
    bool on = true, seq = true, cud = false, lock = false; int dir = 0, speed = 1, ear = 0, length = 16;
    std::array<float, kPerCow> v { 0.5f, 0.5f, 0.5f, 0.5f, 0.4f, 0, 0.5f, 0.7f }; float pan = 0.5f;
    int nextSlot (int s) const { for (int k = 1; k <= kSlots; ++k) if (active[(s + k) % kSlots]) return (s + k) % kSlots; return s; }
    int firstSlot() const { for (int k = 0; k < kSlots; ++k) if (active[k]) return k; return 0; }
};
struct Settings { CowSettings cow[kCows]; float filter = 1, drive = 0, chase = 0, swing = 0, wide = 0; int mode = Split, scale = 0, root = 0; bool run = true, on = true; };
struct Transport { bool playing = false; double ppq = 0, bpm = 120; };

inline float semis (float tune) { return (tune - 0.5f) * 48; }
inline float cutoffHz (float v) { return 60.0f * std::pow (300.0f, v); }
inline float clamp01 (float x) { return std::min (1.0f, std::max (0.0f, x)); }

//==============================================================================
class Engine
{
public:
    static constexpr int chunk = 16;      // so fein sitzen Anschlaege
    Pattern pattern;
    std::atomic<const uint8_t*> bank[3] {};
    // fuer die Anzeige
    std::array<std::atomic<int>, kCows> position {}, shownSlot {}, hits {}, lockShown {}; std::array<std::atomic<float>, kCows> strength {}, sounding {}; std::array<std::array<std::atomic<float>, 3>, kCows> lockValue {}; std::atomic<int> transposed { 0 }; std::atomic<bool> running { false }, changed { false };
    std::array<std::atomic<int>, kCows> preview {};       // Oberflaeche zaehlt hoch: Klang einmal anspielen
    bool fresh[kCows] = {};                               // Anschlag in diesem Stueck, fuer MILK-SHAKE

    void prepare (double r)
    {
        rate = r; for (auto& c : cows) { for (auto& v : c.voice) v.prepare (r); c.reset(); }
        expected = -1.0e9; was = false; numHeld = 0; pass = 0; low[0] = low[1] = band[0] = band[1] = 0; lastIn[0] = lastIn[1] = 0; first = true; peak = 0; line.fill (0); lineAt = 0; swirl = 0; sideLow[0] = sideLow[1] = 0; sWide = 0; for (int i = 0; i < kCows; ++i) seen[i] = preview[(size_t) i];
    }
    int latency() const { return PlaitsVoice::latency (rate); }
    float level() const { return peak; }

    void noteOn (int note, float velocity, const Settings& s)
    {
        noteOff (note); if (numHeld < 16) heldNotes[numHeld++] = note; const float accent = 0.35f + 0.6f * velocity; int free[kCows], n = 0; for (int i = 0; i < kCows; ++i) if (s.cow[i].on && ! s.cow[i].seq) free[n++] = i;
        if (n == 0) return;
        if (s.mode == Stack) { for (int k = 0; k < n; ++k) key (free[k], note + 12 * (free[k] - 1), note, accent, s); return; }
        int pick = free[0]; if (s.mode == Pass) { for (int k = 0; k < n; ++k) if (free[k] > passKey || k == n - 1) { pick = free[k] > passKey ? free[k] : free[0]; break; } passKey = pick; }
        else { const int home = note < 48 ? 0 : note < 72 ? 1 : 2; int best = 99; for (int k = 0; k < n; ++k) if (const int d = std::abs (free[k] - home) * 2 + (free[k] < home); cows[free[k]].keyNote < 0 && d < best) { best = d; pick = free[k]; }   // tief = BULL, Mitte = COW, hoch = CALF, bei Akkorden die naechste freie Kuh
            if (best == 99) for (int k = 1; k < n; ++k) if (cows[free[k]].age < cows[pick].age) pick = free[k]; }
        key (pick, note, note, accent, s);
    }
    void noteOff (int note)
    {
        int k = 0; for (int i = 0; i < numHeld; ++i) if (heldNotes[i] != note) heldNotes[k++] = heldNotes[i]; numHeld = k;
        for (auto& c : cows) if (c.keyNote == note) { c.keyNote = -1; for (auto& v : c.voice) v.release(); }
    }
    void allNotesOff() { numHeld = 0; for (auto& c : cows) { c.keyNote = -1; for (auto& v : c.voice) v.release(); } }

    // hoechstens chunk Samples. offsets: MILK-SHAKE, je Ziel zur Reglerstellung
    void process (float* left, float* right, int n, const Settings& s, const Transport& t, const float* offsets)
    {
        const double perSample = t.bpm / 60 / rate, end = t.ppq + n * perSample; for (auto& f : fresh) f = false; const bool runs = t.playing && s.run;
        transposed.store (numHeld ? heldNotes[numHeld - 1] - 60 : 0, std::memory_order_relaxed);
        for (int i = 0; i < kCows; ++i) if (const int p = preview[(size_t) i].load(); p != seen[i]) { seen[i] = p; if (! runs || ! s.cow[i].seq || ! s.cow[i].on) { cows[i].slot = s.cow[i].slot; strike (i, (float) (36 + 12 * i + s.root), 0.8f, false, {}, s); } }
        if (runs)
        {
            if (! was || std::abs (t.ppq - expected) > 0.01) start (s, t.ppq);
            sequence (s, end); expected = end;
        }
        else if (was) for (int i = 0; i < kCows; ++i) { cows[i].slot = s.cow[i].slot; cows[i].lock = 0; }
        was = runs; running.store (runs, std::memory_order_relaxed);
        mix (left, right, n, s, offsets);
        for (int i = 0; i < kCows; ++i)
        {
            const auto k = (size_t) i; auto& c = cows[i]; if (! runs || ! s.cow[i].seq) c.slot = s.cow[i].slot;
            position[k].store (runs && s.cow[i].seq ? c.at : -1, std::memory_order_relaxed); shownSlot[k].store (c.slot, std::memory_order_relaxed); lockShown[k].store (c.lock, std::memory_order_relaxed); for (size_t q = 0; q < 3; ++q) lockValue[k][q].store (c.value[q], std::memory_order_relaxed);
        }
    }

private:
    struct CowState
    {
        std::array<PlaitsVoice, 2> voice; int live = 0; float fade = 0; int engine[2] = { 8, 8 };
        long long next = 0; int at = -1, slot = 0, walk = -1, lock = 0; std::array<float, 3> value {}; float note = 48; double lastHit = -1.0e9;
        int keyNote = -1; unsigned age = 0; float gain = 0, duck = 1, duckHold = 0, bright = 0, pan = 0.5f; int speed = 1; void speed0 (int v) { speed = v; }
        void reset() { live = 0; fade = 0; next = 0; at = -1; slot = 0; walk = -1; lock = 0; note = 48; lastHit = -1.0e9; keyNote = -1; age = 0; gain = 0; duck = 1; duckHold = 0; bright = 0; engine[0] = engine[1] = 8; }
    };
    std::array<CowState, kCows> cows; double rate = 48000, expected = 0, passed = -1.0e9; bool was = false, first = true; int heldNotes[16] {}, numHeld = 0, pass = 0, passKey = -1, seen[kCows] {}; unsigned clock = 0; uint32_t seed = 77;
    float low[2] {}, band[2] {}, lastIn[2] {}, peak = 0, sFilter = 0, sDrive = 0, sOn = 1, sWide = 0, sideLow[2] {}; double swirl = 0; std::array<float, 8192> line {}; unsigned lineAt = 0;   // line: Verzoegerung fuer WIDE

    float random() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.0f; }
    static double stepTime (long long k, int speed, float swing) { return (double) k * kSpeedBeats[speed] + (speed == 1 && (k & 1) ? swing * 0.125 : 0); }

    void start (const Settings& s, double ppq)
    {
        pass = 0; passed = -1.0e9; seed = 77;
        for (int i = 0; i < kCows; ++i) { auto& c = cows[i]; const int sp = s.cow[i].speed; c.next = (long long) std::floor (ppq / kSpeedBeats[sp]) - 1; while (stepTime (c.next, sp, s.swing) < ppq - 1.0e-4) ++c.next; c.speed0 (sp); c.slot = s.cow[i].firstSlot(); c.walk = -1; c.lastHit = -1.0e9; c.lock = 0; }
    }
    int place (int i, const CowSettings& c, long long k)
    {
        const long long L = std::max (1, c.length); auto mod = [] (long long a, long long b) { return (int) (((a % b) + b) % b); };
        switch (c.dir)
        {
            case 1: return (int) L - 1 - mod (k, L);
            case 2: { if (L < 2) return 0; const int q = mod (k, 2 * L - 2); return q < L ? q : (int) (2 * L - 2) - q; }
            case 3: { const float r = random(); int& w = cows[i].walk; w = w < 0 ? 0 : mod (w + (r < 0.55f ? 1 : r < 0.75f ? -1 : r < 0.88f ? 2 : 0), L); return w; }
            default: return mod (k, L);
        }
    }
    void sequence (const Settings& s, double end)
    {
        // alle Schritte aller Kuehe in diesem Stueck, der Reihe nach. Gleichzeitig: erst wer frei spielt, dann ANSWER, dann FILL GAPS
        for (;;)
        {
            int who = -1; double when = 0; int rank = 0;
            for (int i = 0; i < kCows; ++i)
            {
                auto& c = cows[i]; const int sp = s.cow[i].speed; if (c.speed != sp) { const double now = stepTime (c.next, c.speed, s.swing); c.speed0 (sp); c.next = (long long) std::ceil (now / kSpeedBeats[sp] - 1.0e-6); }   // Tempo gewechselt
                const double q = stepTime (c.next, sp, s.swing); if (q >= end - 1.0e-7) continue; const int r = s.mode != Split ? 0 : s.cow[i].ear == 0 ? 0 : s.cow[i].ear == 2 ? 1 : 2;
                if (who < 0 || q < when - 1.0e-6 || (std::abs (q - when) <= 1.0e-6 && r < rank)) { who = i; when = q; rank = r; }
            }
            if (who < 0) return;
            auto& c = cows[who]; const auto& p = s.cow[who]; const long long k = c.next++; if (p.cud && ! p.lock && p.seq && k > 0 && k % std::max (1, p.length) == 0) chew (who, p.length);
            c.at = place (who, p, k); const Cell a = pattern.get (who, c.at); if (! p.on || ! p.seq) continue;
            if (a.hop) c.slot = p.nextSlot (c.slot); else if (! p.active[c.slot]) c.slot = p.nextSlot (c.slot);
            if (s.mode == Pass) { for (int g = 0; g < kCows && ! (s.cow[pass].on && s.cow[pass].seq); ++g) pass = (pass + 1) % kCows; if (who != pass || when < passed + 0.02) continue; }
            if (! a.on) continue; const int tone = s.root + degree (s.scale, a.note) + (numHeld ? heldNotes[numHeld - 1] - 60 : 0);
            if (s.mode == Stack)
            {
                int lead = -1; for (int i = kCows - 1; i >= 0; --i) if (s.cow[i].on && s.cow[i].seq) lead = i; if (who != lead) continue;
                for (int i = 0; i < kCows; ++i) if (s.cow[i].on && s.cow[i].seq) { hit (i, tone, i == who ? a : Cell { true, a.accent }, s, when); } continue;
            }
            if (s.mode == Split && p.ear)
            {
                bool now = false, before = false; for (int i = 0; i < kCows; ++i) if (i != who) { const double d = when - cows[i].lastHit; now = now || std::abs (d) < 0.03; before = before || (d > 0.03 && d < 0.32); }
                if (p.ear == 1 ? now : ! before) continue;
            }
            hit (who, tone, a, s, when); if (s.mode == Pass) { passed = when; do pass = (pass + 1) % kCows; while (! (s.cow[pass].on && s.cow[pass].seq)); }
        }
    }
    void hit (int i, int tone, const Cell& a, const Settings& s, double when) { cows[i].lastHit = when; strike (i, (float) (36 + 12 * i + tone), a.accent ? 0.95f : 0.6f, false, a, s); }
    void key (int i, int note, int held, float accent, const Settings& s) { cows[i].keyNote = held; cows[i].age = ++clock; cows[i].slot = s.cow[i].slot; strike (i, (float) note, accent, true, {}, s); }
    void strike (int i, float note, float accent, bool held, const Cell& a, const Settings& s)
    {
        auto& c = cows[i]; const int e = kEngineOf[s.cow[i].sound[c.slot]]; if (e != c.engine[c.live]) { c.live ^= 1; c.fade = 1; c.engine[c.live] = e; }   // anderer Klang: die alte Stimme klingt nebenher aus
        c.note = std::min (110.0f, std::max (0.0f, note)); c.lock = a.lock; c.value = a.value; c.bright = accent > 0.8f ? 0.08f : 0.0f; c.voice[(size_t) c.live].trigger (accent, held); fresh[i] = true;
        strength[(size_t) i].store (accent, std::memory_order_relaxed); hits[(size_t) i].fetch_add (1, std::memory_order_relaxed);
        if (i == 0) for (int j = 1; j < kCows; ++j) cows[j].duckHold = 0.08f;
    }
    // CUD: zwei kleine Veraenderungen je Durchlauf
    void chew (int i, int length)
    {
        for (int n = 0; n < 2; ++n)
        {
            const int p = std::min (length - 1, (int) (random() * (float) length)), q = std::min (length - 1, (int) (random() * (float) length)); Cell a = pattern.get (i, p), b = pattern.get (i, q); const float r = random();
            if (r < 0.45f) { a.note = std::min (kNotes - 1, std::max (0, a.note + (random() < 0.5f ? -1 : 1) * (random() < 0.5f ? 1 : 2))); pattern.set (i, p, a); }
            else if (r < 0.85f) { std::swap (a.on, b.on); std::swap (a.accent, b.accent); std::swap (a.note, b.note); std::swap (a.lock, b.lock); std::swap (a.value, b.value); if (p != q) { pattern.set (i, p, a); pattern.set (i, q, b); } }
            else if (p != q) { std::swap (a.hop, b.hop); pattern.set (i, p, a); pattern.set (i, q, b); }
        }
        changed.store (true, std::memory_order_relaxed);
    }

    void mix (float* left, float* right, int n, const Settings& s, const float* o)
    {
        float x[chunk]; std::fill (left, left + n, 0.0f); std::fill (right, right + n, 0.0f); const float dt = (float) n / (float) rate;
        for (int i = 0; i < kCows; ++i)
        {
            auto& c = cows[i]; const auto& p = s.cow[i]; const float* q = o + i * kPerCow; auto val = [&] (int t) { return clamp01 (((c.lock >> (t - 1) & 1) && t >= Harmo && t <= Morph ? c.value[(size_t) (t - 1)] : p.v[(size_t) t]) + q[t]); };
            VoiceControls v; v.note = std::min (118.0f, std::max (0.0f, c.note + std::min (36.0f, std::max (-36.0f, semis (p.v[Tune]) + q[Tune] * 48)))); v.harmonics = val (Harmo); v.timbre = clamp01 (val (Timbre) + c.bright); v.morph = val (Morph); v.decay = clamp01 (p.v[Decay] + q[Decay]); v.aux = clamp01 (p.v[Aux] + q[Aux]); v.colour = clamp01 (p.v[Tint] + q[Tint]);
            const float lv = clamp01 (p.v[Level] + q[Level]), want = p.on ? lv * lv * 1.3f : 0.0f; if (c.duckHold > 0) c.duckHold -= dt; const float dTo = i && c.duckHold > 0 ? 1 - 0.92f * s.chase : 1.0f; const float dNew = c.duck + (dTo - c.duck) * (1 - std::exp (-dt / (dTo < c.duck ? 0.003f : 0.07f))), gNew = first ? want : c.gain + (want - c.gain) * (1 - std::exp (-dt / 0.006f));
            const float g0 = c.gain * c.duck, g1 = gNew * dNew, panTo = clamp01 (p.pan + o[kPanTarget + i]), pan0 = first ? panTo : c.pan, pan1 = pan0 + (panTo - pan0) * (1 - std::exp (-dt / 0.006f)), l0 = std::sqrt (2 - 2 * pan0), l1 = std::sqrt (2 - 2 * pan1), r0 = std::sqrt (2 * pan0), r1 = std::sqrt (2 * pan1); c.pan = pan1; float top = 0;
            for (int k = 0; k < kSlotsBanks; ++k) for (auto& w : c.voice) w.setBank (k, bank[k].load (std::memory_order_acquire));
            for (int k = 0; k < 2; ++k)
            {
                const bool old = k != c.live; if (old && c.fade <= 0) continue; v.engine = c.engine[k]; c.voice[(size_t) k].render (v, x, n); const float f0 = old ? c.fade : 1.0f, f1 = old ? std::max (0.0f, c.fade - dt / 0.12f) : 1.0f; if (old) c.fade = f1;
                for (int j = 0; j < n; ++j) { const float u = (float) (j + 1) / (float) n, y = x[j] * (g0 + (g1 - g0) * u) * (f0 + (f1 - f0) * u); left[j] += y * (l0 + (l1 - l0) * u); right[j] += y * (r0 + (r1 - r0) * u); top = std::max (top, std::abs (x[j])); }
            }
            c.gain = gNew; c.duck = dNew; auto& snd = sounding[(size_t) i]; const float was0 = snd.load (std::memory_order_relaxed); snd.store (std::max (p.on ? top : 0.0f, was0 * std::exp (-dt / 0.09f)), std::memory_order_relaxed);
        }
        // Tiefpass 12 dB (Zustandsvariable, stabil bei Modulation), dann Drive mit Stammfunktion gegen Aliasing
        const float fTo = clamp01 (s.filter + o[kFilterTarget]), dTo = clamp01 (s.drive + o[kDriveTarget]), smooth = first ? 1.0f : 1 - std::exp (-dt / 0.005f); if (first) { sDrive = dTo; sOn = s.on ? 1.0f : 0.0f; } const float d0 = sDrive, on0 = sOn; sFilter += (fTo - sFilter) * smooth; sDrive += (dTo - sDrive) * smooth; sOn += ((s.on ? 1.0f : 0.0f) - sOn) * smooth;
        const float hz = std::min (cutoffHz (sFilter), (float) rate * 0.45f), g = std::tan (3.14159265f * hz / (float) rate), R = 0.62f, a1 = 1 / (1 + 2 * R * g + g * g), open = clamp01 ((sFilter - 0.96f) / 0.04f);
        for (int ch = 0; ch < 2; ++ch)
        {
            float* z = ch ? right : left;
            for (int j = 0; j < n; ++j)
            {
                const float u = (float) (j + 1) / (float) n, in = z[j] * 0.62f, hp = (in - (2 * R + g) * band[ch] - low[ch]) * a1, bp = g * hp + band[ch], lp = g * bp + low[ch]; band[ch] = g * hp + bp; low[ch] = g * bp + lp;
                float y = lp + (in - lp) * open; const float d = d0 + (sDrive - d0) * u, k = 1 + d * d * 22, w = y * k; auto area = [] (float v) { const float m = std::abs (v); return m > 12 ? m - 0.693147f : std::log (std::cosh (v)); };
                const float dw = w - lastIn[ch], shaped = std::abs (dw) > 0.002f ? (area (w) - area (lastIn[ch])) / dw : std::tanh (0.5f * (w + lastIn[ch])); lastIn[ch] = w; const float mixD = std::min (1.0f, d * 8);
                z[j] = y + (shaped / std::pow (k, 0.62f) - y) * mixD;
            }
        }
        widen (left, right, n, clamp01 (s.wide + o[kWideTarget]), smooth);
        for (int ch = 0; ch < 2; ++ch)
        {
            float* z = ch ? right : left;
            for (int j = 0; j < n; ++j)
            {
                const float u = (float) (j + 1) / (float) n; float y = z[j]; const float m = std::abs (y); if (m > 0.75f) y = std::copysign (0.75f + 0.25f * std::tanh ((m - 0.75f) * 4), y);   // Sicherung am Ausgang
                z[j] = y * (on0 + (sOn - on0) * u); if (! std::isfinite (z[j])) { z[j] = 0; low[ch] = band[ch] = lastIn[ch] = 0; } peak = std::max (std::abs (z[j]), peak * 0.9996f);
            }
        }
        first = false;
    }
    // WIDE: verzoegertes Mittensignal ohne Tiefen, links dazu und rechts abgezogen. In Mono hebt es sich genau auf
    void widen (float* left, float* right, int n, float want, float smooth)
    {
        const float w0 = first ? want : sWide; sWide = w0 + (want - w0) * smooth; const float r = (float) rate, cut = 1 - std::exp (-6.2831853f * 200 / r); swirl += n / rate * 0.19; swirl -= std::floor (swirl);
        const float turn = 6.2831853f * (float) swirl, ms[2] = { 9.1f + 1.1f * std::sin (turn), 16.7f + 1.6f * std::sin (turn + 2.1f) }; float to[2], step[2]; for (int k = 0; k < 2; ++k) { to[k] = ms[k] * 0.001f * r; step[k] = (to[k] - (first ? to[k] : tap[k])) / (float) n; if (first) tap[k] = to[k]; }
        for (int j = 0; j < n; ++j)
        {
            float x = 0.5f * (left[j] + right[j]); if (! std::isfinite (x)) x = 0; for (float& z : sideLow) { z += (x - z) * cut; x -= z; } line[lineAt & 8191] = x; float side = 0;
            for (int k = 0; k < 2; ++k) { tap[k] += step[k]; const int d = (int) tap[k]; const float f = tap[k] - (float) d, a = line[(lineAt - (unsigned) d) & 8191], b = line[(lineAt - (unsigned) d - 1) & 8191]; side += (k ? -0.9f : 1.15f) * (a + (b - a) * f); }
            ++lineAt; side *= w0 + (sWide - w0) * (float) (j + 1) / (float) n; left[j] += side; right[j] -= side;
        }
    }
    float tap[2] {};
    static constexpr int kSlotsBanks = 3;
};

} // namespace trimoo
