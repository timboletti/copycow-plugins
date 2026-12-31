// TRI-MOO: drei Kuehe an den Tasten und die gemeinsame Kette aus Filter, Drive, Wide und Master. Ohne JUCE.
#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include "PlaitsVoice.h"
#include "hoodsound.h"

namespace trimoo {

constexpr int kCows = 3;
inline const char* const kCowNames[kCows] = { "BULL", "COW", "CALF" };
inline const char* const kModeNames[3] = { "STACK", "SPLIT", "PASS" };
enum Mode { Stack, Split, Pass };

// Reihenfolge am SOUND-Rad, dahinter die Nummer im Plaits-Kern
constexpr int kSounds = 24;
inline const int kEngineOf[kSounds] = { 0, 8, 1, 9, 13, 7,  10, 2, 3, 4, 12, 5,  6, 14, 16, 11, 15, 19,  20, 21, 22, 23, 18, 17 };
inline const char* const kSoundNames[kSounds] = { "VCF SAW", "TWO SAWS", "PHASE", "FOLD", "WAVETABLE", "CHIP", "FM", "FM6 BASS", "FM6 KEYS", "FM6 BELL", "HARMONIC", "TERRAIN",
    "STRINGS", "CHORD", "SWARM", "FORMANT", "MOO", "FENCE", "COWBELL", "HOOF KICK", "SNARE", "HAY HAT", "HAIL", "WIND" };
inline const char* const kGroupNames[4] = { "SAWS", "FM", "CHOIR", "BARN" };

// MASTER: 0,75 = 0 dB, ganz rechts +6 dB, ganz links still
inline float masterGain (float v) { return v <= 0.0001f ? 0.0f : std::pow (v / 0.75f, 2.4094f); }

// Ziele von MILK-SHAKE: acht je Kuh, dann FILTER, DRIVE, PAN je Kuh, WIDE, ATTACK je Kuh, CHASE, MASTER, die drei Stimmungen und SOUND je Kuh
enum Target { Tune, Harmo, Timbre, Morph, Decay, Aux, Tint, Level, kPerCow };
constexpr int kFilterTarget = kCows * kPerCow, kDriveTarget = kFilterTarget + 1, kPanTarget = kDriveTarget + 1, kWideTarget = kPanTarget + kCows, kAttackTarget = kWideTarget + 1, kChaseTarget = kAttackTarget + kCows, kMasterTarget = kChaseTarget + 2, kMoodTarget = kMasterTarget + 1, kSoundTarget = kMoodTarget + 3, kTargets = kSoundTarget + kCows;   // kChaseTarget: COW, dann CALF
inline const float kPanHome[kCows] = { 0.5f, 0.38f, 0.62f };

enum { Drunk, Stoned, Spaced };
inline const char* const kMoodNames[3] = { "DRUNK", "STONED", "SPACED OUT" }; inline const char* const kMoodIds[3] = { "drunk", "stoned", "spaced" };

// Sanfter Tiefschnitt hinter der Platine, 12 dB je Oktave, nach HAY-HAT. 22 Hz, denn BULL spielt Kick und Bass. Laeuft nur mit, wenn die Platine etwas tut
struct LowCut
{
    double s[2][2] = {}, g = 0; float mix = 0, fade = 0; void prepare (double sr) { *this = {}; g = std::tan (3.141592653589793 * 22 / sr); fade = (float) (1 / (0.03 * sr)); }
    void run (float* l, float* r, int n, bool on)
    {
        if (! on && mix <= 0) { for (auto& c : s) for (auto& v : c) v = 0; return; }   // CLEAN ohne NOISE bleibt Bit fuer Bit gleich
        constexpr double damp = 1.4142136; float* x[2] = { l, r };
        for (int j = 0; j < n; ++j)
        {
            mix = on ? std::min (1.0f, mix + fade) : std::max (0.0f, mix - fade);
            for (int c = 0; c < 2; ++c) { double* z = s[c]; const double hp = (x[c][j] - (damp + g) * z[0] - z[1]) / (1 + damp * g + g * g), b = g * hp + z[0], lo = g * b + z[1]; z[0] = g * hp + b; z[1] = g * b + lo; x[c][j] += ((float) hp - x[c][j]) * mix; }
        }
    }
};

//==============================================================================
struct CowSettings
{
    int sound = 1;
    bool on = true, lock = false;
    std::array<float, kPerCow> v { 0.5f, 0.5f, 0.5f, 0.5f, 0.4f, 0, 0.5f, 0.7f }; float pan = 0.5f, attack = 0, chase = 0;   // chase: wie weit BULL sie wegdrueckt
};
struct Settings { CowSettings cow[kCows]; float filter = 1, drive = 0, wide = 0, master = 0.75f, mood[3] = {}; double bpm = 120; int mode = Split; bool on = true; };

inline float semis (float tune) { return (tune - 0.5f) * 48; }
inline float cutoffHz (float v) { return 60.0f * std::pow (300.0f, v); }
inline float clamp01 (float x) { return std::min (1.0f, std::max (0.0f, x)); }

//==============================================================================
class Engine
{
public:
    static constexpr int chunk = 16;      // so fein sitzen Anschlaege
    std::atomic<const uint8_t*> bank[3] {};
    // fuer die Anzeige
    std::array<std::atomic<int>, kCows> hits {}, playing { -1, -1, -1 }; std::array<std::atomic<float>, kCows> strength {}, sounding {}, echoing {};   // echoing: Echo von SPACED OUT. playing: Taste, die diese Kuh gerade haelt
    std::array<std::atomic<int>, kCows> preview {};       // Oberflaeche zaehlt hoch: Klang einmal anspielen
    std::array<std::atomic<int>, kCows> heard { -1, -1, -1 };   // Klang des letzten Anschlags, MILK-SHAKE kann ihn verschieben
    LowCut lowCut; copycow::HoodSound hood;                        // Platine unter der Plakette. begin und finish ruft der Prozessor
    bool fresh[kCows] = {};                               // Anschlag im letzten Stueck, fuer MILK-SHAKE

    void prepare (double r)
    {
        rate = r; hood.prepare (r); lowCut.prepare (r); for (float& x : roam) x = 0; for (auto& c : cows) { for (auto& v : c.voice) v.prepare (r); c.reset(); }
        low[0] = low[1] = band[0] = band[1] = 0; lastIn[0] = lastIn[1] = 0; first = true; peak = 0; line.fill (0); lineAt = 0; swirl = 0; sideLow[0] = sideLow[1] = 0; sWide = 0; for (int i = 0; i < kCows; ++i) seen[i] = preview[(size_t) i];
        for (auto& e : echo) { e.voice.prepare (r); e.life = e.gain = 0; } for (auto& e : queue) e.left = -1; queueAt = 0; for (int k = 0; k < 3; ++k) nudge[k] = sMood[k] = 0; for (int i = 0; i < kCows; ++i) { sway[i][0] = 0.31 * i; sway[i][1] = 0.17 + 0.23 * i; struck[i] = false; } seed = 0x5eed; pedalDown = false; bendTo = wheelTo = bendNow = wheelNow = 0; wave = 0;
    }
    int latency() const { return PlaitsVoice::latency (rate); }
    float level() const { return peak; }
    std::atomic<bool> tooLoud { false }; std::array<std::atomic<float>, 2> meter {}; std::atomic<float> out { 1 };   // Pegel: die Anzeige holt ihn ab und stellt auf 0

    void noteOn (int note, float velocity, const Settings& s)
    {
        for (int i = 0; i < kCows; ++i) if (cows[i].keyNote == note) letGo (i, s); const float accent = 0.35f + 0.6f * velocity; int free[kCows], n = 0; for (int i = 0; i < kCows; ++i) if (s.cow[i].on) free[n++] = i;
        if (n == 0) return;
        if (s.mode == Stack) { for (int k = 0; k < n; ++k) key (free[k], note + 12 * (free[k] - 1), note, accent, s); return; }
        int pick = free[0]; if (s.mode == Pass) { for (int k = 0; k < n; ++k) if (free[k] > passKey || k == n - 1) { pick = free[k] > passKey ? free[k] : free[0]; break; } passKey = pick; }
        else { const int home = note < 48 ? 0 : note < 72 ? 1 : 2; int best = 99; for (int k = 0; k < n; ++k) if (const int d = std::abs (free[k] - home) * 2 + (free[k] < home); cows[free[k]].keyNote < 0 && d < best) { best = d; pick = free[k]; }   // tief = BULL, Mitte = COW, hoch = CALF, bei Akkorden die naechste freie Kuh
            if (best == 99) for (int k = 1; k < n; ++k) if (const auto &a = cows[free[k]], &b = cows[pick]; a.kept != b.kept ? a.kept : a.age < b.age) pick = free[k]; }   // was nur noch das Pedal haelt, geht zuerst
        key (pick, note, note, accent, s);
    }
    void noteOff (int note, const Settings& s)
    {
        for (int i = 0; i < kCows; ++i) if (cows[i].keyNote == note) { if (pedalDown) cows[i].kept = true; else letGo (i, s); }
    }
    // Pitchbend in Halbtoenen, Modwheel 0 bis 1: Vibrato und mehr TIMBRE. Haltepedal: losgelassene Toene bleiben stehen, bis es hochgeht
    void bend (float semitones) { bendTo = semitones; } void wheel (float amount) { wheelTo = clamp01 (amount); }
    void pedal (bool down, const Settings& s) { pedalDown = down; if (! down) for (int i = 0; i < kCows; ++i) if (cows[i].kept) { cows[i].kept = false; letGo (i, s); } }
    void allNotesOff() { pedalDown = false; for (int i = 0; i < kCows; ++i) { cows[i].kept = false; cows[i].late.left = -1; cows[i].hang = 0; free (i); echo[(size_t) i].level = 0; } for (auto& e : queue) e.left = -1; }

    // hoechstens chunk Samples. offsets: MILK-SHAKE, je Ziel zur Reglerstellung
    void process (float* left, float* right, int n, const Settings& s, const float* offsets)
    {
        for (int k = 0; k < 3; ++k) nudge[k] = offsets[kMoodTarget + k]; for (int i = 0; i < kCows; ++i) roam[i] = offsets[kSoundTarget + i];
        for (int i = 0; i < kCows; ++i)   // DRUNK und STONED: was verspaetet kommt
        {
            auto& c = cows[i]; if (c.late.left >= 0) { c.late.held += c.late.off ? 0 : n; if ((c.late.left -= n) < 0) arrive (i, s); }
            else if (c.freeIn >= 0 && (c.freeIn -= n) < 0) free (i);
        }
        for (auto& e : queue) if (e.left >= 0 && (e.left -= n) < 0) { const Echo now = e; repeat (now, s); }
        for (int i = 0; i < kCows; ++i) if (const int p = preview[(size_t) i].load(); p != seen[i]) { seen[i] = p; cows[i].hang = cows[i].miss = 0; strike (i, (float) (36 + 12 * i), 0.8f, false, s); }
        mix (left, right, n, s, offsets);
        for (int i = 0; i < kCows; ++i) { fresh[i] = struck[i]; struck[i] = false; }
    }

private:
    struct Late { double left = -1, held = 0; int note = 0; float accent = 0; bool off = false; };   // Anschlag, der noch unterwegs ist
    struct CowState
    {
        Late late; double freeIn = -1; float miss = 0, ago = 0, hang = 0;   // ago: Sekunden seit dem Anschlag. miss: so weit daneben, in Halbtoenen. hang: so lange bleibt sie haengen, in Sekunden
        std::array<PlaitsVoice, 2> voice; int live = 0; float fade = 0; int engine[2] = { 8, 8 };
        float note = 48;
        int keyNote = -1; bool kept = false; unsigned age = 0; float gain = 0, duck = 1, duckHold = 0, bright = 0, pan = 0.5f;
        void reset() { live = 0; fade = 0; note = 48; keyNote = -1; kept = false; age = 0; gain = 0; duck = 1; duckHold = 0; bright = 0; engine[0] = engine[1] = 8; late = {}; freeIn = -1; miss = ago = hang = 0; }
    };
    std::array<CowState, kCows> cows; double rate = 48000; bool first = true; int passKey = -1, seen[kCows] {}; unsigned clock = 0; bool pedalDown = false; float bendTo = 0, wheelTo = 0, bendNow = 0, wheelNow = 0; double wave = 0;
    float low[2] {}, band[2] {}, lastIn[2] {}, peak = 0, sFilter = 0, sDrive = 0, sOn = 1, sWide = 0, sMaster = 1, sideLow[2] {}; double swirl = 0; std::array<float, 8192> line {}; unsigned lineAt = 0;   // line: Verzoegerung fuer WIDE

    // Stimmungen. Steht alles auf 0, wird hier nichts gewuerfelt und nichts verschoben
    struct Echo { double left = -1; int cow = 0, n = 0; float note = 0, accent = 0, much = 0; }; std::array<Echo, 128> queue {}; unsigned queueAt = 0;
    struct EchoVoice { PlaitsVoice voice; int engine = 8, side = 0; float note = 60, level = 0, gain = 0, pan = 0.5f, life = 0; }; std::array<EchoVoice, kCows> echo;
    float nudge[3] {}, sMood[3] {}; double sway[kCows][2] {}; bool struck[kCows] {}; uint32_t seed = 0x5eed;
    float roam[kCows] {}; int soundOf (int i, const Settings& s) const { return std::min (kSounds - 1, std::max (0, s.cow[i].sound + (int) std::lround (roam[i] * (kSounds - 1)))); }   // MILK-SHAKE auf SOUND: gilt ab dem naechsten Anschlag, klingende Noten behalten ihren Klang
    float mood (int k, const Settings& s) const { return clamp01 (s.mood[k] + nudge[k]); }
    float dice() { seed ^= seed << 13; seed ^= seed >> 17; seed ^= seed << 5; return (float) (seed & 0xffffff) / 16777216.0f; }
    static int nextAwake (int i, const Settings& s) { for (int k = 1; k <= kCows; ++k) if (s.cow[(i + k) % kCows].on) return (i + k) % kCows; return i; }

    void free (int i) { cows[i].keyNote = -1; cows[i].freeIn = -1; playing[(size_t) i].store (-1, std::memory_order_relaxed); for (auto& v : cows[i].voice) v.release(); }
    void letGo (int i, const Settings&)
    {
        auto& c = cows[i]; if (c.late.left >= 0) { c.late.off = true; c.keyNote = -1; playing[(size_t) i].store (-1, std::memory_order_relaxed); return; }   // schon losgelassen, bevor sie dran war: klingt trotzdem so lang wie gespielt
        if (c.hang > c.ago) { c.keyNote = -1; playing[(size_t) i].store (-1, std::memory_order_relaxed); c.freeIn = (c.hang - c.ago) * rate; return; } free (i);
    }
    void arrive (int i, const Settings& s) { auto& c = cows[i]; const Late l = c.late; c.late.left = -1; land (i, (float) l.note, l.accent, s); if (l.off) c.freeIn = std::max (l.held, std::max (0.01, (double) c.hang) * rate); }
    void land (int i, float note, float accent, const Settings& s)
    {
        auto& c = cows[i]; const float d = mood (Drunk, s), h = mood (Stoned, s), x = mood (Spaced, s), firm = i == 0 ? 0.45f : 1.0f; c.freeIn = -1; c.miss = c.hang = 0;   // BULL steht am sichersten, er traegt den Takt
        if (d > 0.004f) { const float how = 0.5f + 1.9f * dice(); c.miss = (dice() < 0.6f ? -how : how) * d * firm; accent *= 1 - 0.4f * d * firm * dice(); }
        if (h > 0.004f && i > 0 && dice() < 0.3f * h) c.hang = 0.4f + 0.5f * dice();
        strike (i, note, accent, true, s); if (x > 0.01f) send (i, note + (float) std::lround (semis (s.cow[i].v[Tune])), accent, x, 1, s);
    }
    void send (int from, float note, float accent, float much, int n, const Settings& s)   // much: SPACED OUT beim Anschlag. Zudrehen laesst die Echos ausklingen
    {
        Echo e; e.left = 0.75 * 60 / std::max (20.0, s.bpm) * rate; e.cow = nextAwake (from, s); e.n = n; e.accent = accent; e.much = much; e.note = note + 12; while (e.note > 98) e.note -= 24; queue[queueAt++ % queue.size()] = e;
    }
    void repeat (const Echo& q, const Settings& s)   // SPACED OUT: die naechste Kuh wiederholt die Note, eine Oktave hoeher
    {
        const float level = 0.8f * std::pow (q.much, 0.6f * (float) q.n) * std::pow (0.72f, (float) (q.n - 1)); if (level < 0.03f || ! s.cow[q.cow].on) return;
        auto& e = echo[(size_t) q.cow]; e.engine = kEngineOf[soundOf (q.cow, s)]; e.note = q.note; e.level = level; e.side = q.n & 1; e.voice.trigger (q.accent, false); if (e.life <= 0) e.pan = e.side ? 0.14f : 0.86f; e.life = 0.2f + PlaitsVoice::attackSeconds (s.cow[q.cow].attack);
        if (q.n < 4) send (q.cow, q.note, q.accent, q.much, q.n + 1, s);
    }
    void key (int i, int note, int held, float accent, const Settings& s) { cows[i].keyNote = held; cows[i].kept = false; cows[i].age = ++clock; playing[(size_t) i].store (held, std::memory_order_relaxed); auto& c = cows[i];
        const float d = mood (Drunk, s), h = mood (Stoned, s); double wait = 0; if (d > 0.004f) wait += (i == 0 ? 0.012 : 0.06) * d * dice(); if (h > 0.004f) wait += (i == 0 ? 0.015 : i == 1 ? 0.045 : 0.065) * h; wait *= rate;
        if (wait < chunk) { c.late.left = -1; land (i, (float) note, accent, s); return; } if (c.late.left >= 0) arrive (i, s); c.late = { wait, 0, note, accent, false };
    }
    void strike (int i, float note, float accent, bool held, const Settings& s)
    {
        auto& c = cows[i]; const int which = soundOf (i, s), e = kEngineOf[which]; heard[(size_t) i].store (which, std::memory_order_relaxed); if (e != c.engine[c.live]) { c.live ^= 1; c.fade = 1; c.engine[c.live] = e; }   // anderer Klang: die alte Stimme klingt nebenher aus
        c.note = std::min (110.0f, std::max (0.0f, note)); c.bright = accent > 0.8f ? 0.08f : 0.0f; c.voice[(size_t) c.live].trigger (accent, held); struck[i] = true; c.ago = 0;
        strength[(size_t) i].store (accent, std::memory_order_relaxed); hits[(size_t) i].fetch_add (1, std::memory_order_relaxed);
        if (i == 0) for (int j = 1; j < kCows; ++j) cows[j].duckHold = 0.08f;
    }
    void mix (float* left, float* right, int n, const Settings& s, const float* o)
    {
        float x[chunk]; std::fill (left, left + n, 0.0f); std::fill (right, right + n, 0.0f); const float dt = (float) n / (float) rate; for (int k = 0; k < 3; ++k) { const float to = mood (k, s); sMood[k] += (to - sMood[k]) * (first ? 1.0f : 1 - std::exp (-dt / 0.01f)); if (to == 0 && sMood[k] < 1.0e-4f) sMood[k] = 0; } const float drunk = sMood[Drunk], stoned = sMood[Stoned];
        const float quick = 1 - std::exp (-dt / 0.006f); bendNow = std::abs (bendTo - bendNow) < 1.0e-4f ? bendTo : bendNow + (bendTo - bendNow) * quick; wheelNow = std::abs (wheelTo - wheelNow) < 1.0e-4f ? wheelTo : wheelNow + (wheelTo - wheelNow) * quick;
        wave += 5.6 * dt; wave -= std::floor (wave); const float hand = bendNow + (wheelNow > 0 ? 0.6f * wheelNow * wheelNow * std::sin (6.2831853f * (float) wave) : 0.0f);   // Hand am Rad
        for (int i = 0; i < kCows; ++i)
        {
            static const double pace[kCows][2] = { { 0.43, 0.97 }, { 0.61, 0.83 }, { 0.77, 1.13 } }; for (int k = 0; k < 2; ++k) { sway[i][k] += pace[i][k] * dt; sway[i][k] -= std::floor (sway[i][k]); }
            auto& c = cows[i]; const auto& p = s.cow[i]; const float* q = o + i * kPerCow; auto val = [&] (int t) { return clamp01 (p.v[(size_t) t] + q[t]); };
            // DRUNK: trifft daneben, findet den Ton, schwankt weiter. STONED: sackt ab, und wenn sie haengen bleibt, ganz tief
            const float firm = i == 0 ? 0.45f : 1.0f, s0 = std::sin (6.2831853f * (float) sway[i][0]), s1 = std::sin (6.2831853f * (float) sway[i][1]); c.miss *= std::exp (-dt / 0.09f); c.ago = std::min (60.0f, c.ago + dt); float bend = 0;
            if (drunk > 0) bend += c.miss + drunk * firm * (0.34f * s0 + 0.16f * s1); if (stoned > 0) { const float dive = c.hang > 0 ? std::min (1.0f, c.ago / c.hang) : 0.0f; bend -= stoned * (firm * (0.12f + 0.85f * (1 - std::exp (-c.ago / 0.8f))) + 3.2f * dive * dive); }
            const float lean = 0.01f * hood.cents (i), leanFar = 0.01f * hood.cents (i + kCows);   // ANALOG und BARN FIND verstimmen jede Stimme fuer sich. Bei CLEAN 0
            VoiceControls v; v.note = std::min (118.0f, std::max (0.0f, c.note + std::min (72.0f, std::max (-72.0f, semis (p.v[Tune]) + q[Tune] * 48)) + bend + lean + hand)); v.harmonics = val (Harmo); v.timbre = clamp01 (val (Timbre) + c.bright - 0.2f * stoned + 0.3f * wheelNow); v.morph = val (Morph); v.decay = clamp01 (p.v[Decay] + q[Decay]); if (v.decay < PlaitsVoice::hold) v.decay = std::min (v.decay + 0.14f * stoned, 0.98f); v.aux = clamp01 (p.v[Aux] + q[Aux]); v.attack = clamp01 (p.attack + o[kAttackTarget + i]); v.colour = clamp01 (p.v[Tint] + q[Tint]);
            const float lv = clamp01 (p.v[Level] + q[Level]), want = p.on ? lv * lv * 1.3f : 0.0f; if (c.duckHold > 0) c.duckHold -= dt; const float dTo = i && c.duckHold > 0 ? 1 - 0.92f * clamp01 (p.chase + o[kChaseTarget + i - 1]) : 1.0f; const float dNew = c.duck + (dTo - c.duck) * (1 - std::exp (-dt / (dTo < c.duck ? 0.003f : 0.07f))), gNew = first ? want : c.gain + (want - c.gain) * (1 - std::exp (-dt / 0.006f));
            const float g0 = c.gain * c.duck, g1 = gNew * dNew, panTo = clamp01 (p.pan + o[kPanTarget + i] + (i ? 0.22f * drunk * s1 : 0.0f)), pan0 = first ? panTo : c.pan, pan1 = pan0 + (panTo - pan0) * (1 - std::exp (-dt / 0.006f)), l0 = std::sqrt (2 - 2 * pan0), l1 = std::sqrt (2 - 2 * pan1), r0 = std::sqrt (2 * pan0), r1 = std::sqrt (2 * pan1); c.pan = pan1; float top = 0;
            for (int k = 0; k < kSlotsBanks; ++k) for (auto& w : c.voice) w.setBank (k, bank[k].load (std::memory_order_acquire));
            for (int k = 0; k < 2; ++k)
            {
                const bool old = k != c.live; if (old && c.fade <= 0) continue; v.engine = c.engine[k]; c.voice[(size_t) k].render (v, x, n); const float f0 = old ? c.fade : 1.0f, f1 = old ? std::max (0.0f, c.fade - dt / 0.12f) : 1.0f; if (old) c.fade = f1;
                for (int j = 0; j < n; ++j) { const float u = (float) (j + 1) / (float) n, y = x[j] * (g0 + (g1 - g0) * u) * (f0 + (f1 - f0) * u); left[j] += y * (l0 + (l1 - l0) * u); right[j] += y * (r0 + (r1 - r0) * u); top = std::max (top, std::abs (x[j])); }
            }
            c.gain = gNew; c.duck = dNew; auto& snd = sounding[(size_t) i]; const float was0 = snd.load (std::memory_order_relaxed); snd.store (std::max (p.on ? top : 0.0f, was0 * std::exp (-dt / 0.09f)), std::memory_order_relaxed);
            // Echo von SPACED OUT: eine zweite Stimme mit dem Klang dieser Kuh, rechnet nur, solange sie klingt
            auto& e = echo[(size_t) i]; float loud = 0;
            if (e.life > 0)
            {
                for (int k = 0; k < kSlotsBanks; ++k) e.voice.setBank (k, bank[k].load (std::memory_order_acquire)); v.engine = e.engine; v.note = std::min (118.0f, std::max (0.0f, e.note + bend * 0.5f + leanFar + hand)); v.decay = std::min (v.decay, 0.65f); e.voice.render (v, x, n);
                const float to = want * e.level, e0 = e.gain, e1 = e0 + (to - e0) * (1 - std::exp (-dt / 0.004f)), p0 = e.pan, p1 = p0 + ((e.side ? 0.14f : 0.86f) - p0) * (1 - std::exp (-dt / 0.02f)); e.gain = e1; e.pan = p1; const float a0 = std::sqrt (2 - 2 * p0), a1 = std::sqrt (2 - 2 * p1), b0 = std::sqrt (2 * p0), b1 = std::sqrt (2 * p1);
                for (int j = 0; j < n; ++j) { const float u = (float) (j + 1) / (float) n, y = x[j] * (e0 + (e1 - e0) * u); left[j] += y * (a0 + (a1 - a0) * u); right[j] += y * (b0 + (b1 - b0) * u); loud = std::max (loud, std::abs (y)); }
                e.life -= dt; if (loud > 1.0e-4f) e.life = std::max (e.life, 0.1f); if (e.life <= 0) e.gain = 0;
            }
            auto& far = echoing[(size_t) i]; far.store (std::max (loud, far.load (std::memory_order_relaxed) * std::exp (-dt / 0.12f)), std::memory_order_relaxed);
        }
        // Tiefpass 12 dB (Zustandsvariable, stabil bei Modulation), dann Drive mit Stammfunktion gegen Aliasing
        const float fTo = clamp01 (s.filter + o[kFilterTarget] - 0.17f * stoned), dTo = clamp01 (s.drive + o[kDriveTarget]), smooth = first ? 1.0f : 1 - std::exp (-dt / 0.005f); if (first) { sDrive = dTo; sOn = s.on ? 1.0f : 0.0f; } const float d0 = sDrive, on0 = sOn; sFilter += (fTo - sFilter) * smooth; sDrive += (dTo - sDrive) * smooth; sOn += ((s.on ? 1.0f : 0.0f) - sOn) * smooth;
        const float hz = std::min (cutoffHz (sFilter), (float) rate * 0.45f), g = std::tan (3.14159265f * hz / (float) rate), R = 0.62f, a1 = 1 / (1 + 2 * R * g + g * g), open = clamp01 ((sFilter - 0.96f) / 0.04f);
        const bool clean = d0 <= 0 && sDrive <= 0;   // DRIVE auf 0: die teure Kennlinie auslassen, das Ergebnis ist dasselbe
        for (int ch = 0; ch < 2; ++ch)
        {
            float* z = ch ? right : left;
            for (int j = 0; j < n; ++j)
            {
                const float u = (float) (j + 1) / (float) n, in = z[j] * 0.62f, hp = (in - (2 * R + g) * band[ch] - low[ch]) * a1, bp = g * hp + band[ch], lp = g * bp + low[ch]; band[ch] = g * hp + bp; low[ch] = g * bp + lp;
                float y = lp + (in - lp) * open; if (clean) { z[j] = lastIn[ch] = y; continue; } const float d = d0 + (sDrive - d0) * u, k = 1 + d * d * 22, w = y * k; auto area = [] (float v) { const float m = std::abs (v); return m > 12 ? m - 0.693147f : std::log (std::cosh (v)); };
                const float dw = w - lastIn[ch], shaped = std::abs (dw) > 0.002f ? (area (w) - area (lastIn[ch])) / dw : std::tanh (0.5f * (w + lastIn[ch])); lastIn[ch] = w; const float mixD = std::min (1.0f, d * 8);
                z[j] = y + (shaped / std::pow (k, 0.62f) - y) * mixD;
            }
        }
        widen (left, right, n, clamp01 (s.wide + o[kWideTarget]), smooth);
        const float mTo = masterGain (clamp01 (s.master + o[kMasterTarget])), m0 = first ? mTo : sMaster; sMaster = m0 + (mTo - m0) * smooth; float loudest = 0, side[2] {};
        for (int ch = 0; ch < 2; ++ch)
        {
            float* z = ch ? right : left;
            for (int j = 0; j < n; ++j)
            {
                const float u = (float) (j + 1) / (float) n; float y = z[j] * (m0 + (sMaster - m0) * u); side[ch] = std::max (side[ch], std::abs (y)); const float m = std::abs (y); if (m > 0.75f) y = std::copysign (0.75f + 0.25f * std::tanh ((m - 0.75f) * 4), y);   // Sicherung am Ausgang
                z[j] = y * (on0 + (sOn - on0) * u); if (! std::isfinite (z[j])) { z[j] = 0; low[ch] = band[ch] = lastIn[ch] = 0; } peak = std::max (std::abs (z[j]), peak * 0.9996f);
            }
        }
        loudest = std::max (side[0], side[1]); for (int ch = 0; ch < 2; ++ch) if (const float v = side[ch] * sOn * out.load (std::memory_order_relaxed); v > meter[(size_t) ch].load (std::memory_order_relaxed)) meter[(size_t) ch].store (v, std::memory_order_relaxed);
        if (loudest > 1.06f && s.on) tooLoud.store (true, std::memory_order_relaxed);   // hier drueckt die Sicherung hoerbar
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
