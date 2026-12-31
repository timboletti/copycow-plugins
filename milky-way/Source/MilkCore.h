// Der Klang: acht Stimmen aus dem Original-Code von Mutable Instruments Elements (Emilie Gillet, MIT),
// dazu MOO, STRAY, HERD und BULL. Laeuft wie das Modul mit 32 kHz in Bloecken zu 16, danach Umrechnung auf den Host.
#pragma once
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <memory>

namespace milky {

// MASTER: 0,75 = 0 dB, ganz rechts +6 dB, ganz links still. Wie in TRI-MOO
inline float masterGain (float v) { return v <= 0.0001f ? 0.0f : std::pow (v / 0.75f, 2.4094f); }

enum Param { Bow, Blow, Strike, Texture, Attack, Release, Shape, Light, Damp, Spot, Moo, Stray, Herd, Bull, Space, Level, Tune, Drunk, Stoned, Spaced, Glide, kParams };
enum Mode { Body, Wire, Chord, Omen, kModes };
constexpr int kVoices = 8, kBlock = 16; constexpr double kCoreRate = 32000;

struct Controls { std::array<float, kParams> v {}; int mode = Body; bool hold = false, say = false, on = true, autoGain = false; float master = 1; std::array<float, kParams> set {}; };   // set: Regler ohne Modulation   // Tune: 0..1 = -24..+24 Halbtoene

// Was das Display zeigt
struct Shown { std::array<std::atomic<int>, kVoices> note {}, start {}; std::array<std::atomic<bool>, kVoices> gate {}; std::array<std::atomic<float>, kVoices> env {}, slide {}; std::atomic<float> open { 0 }, saying { 0 }, moo { 0 }, autoDb { 0 }; std::atomic<bool> tooLoud { false };
    // Was zuletzt herauskam, fuer Pegel und Display
    static constexpr int tapSize = 16384; std::array<std::array<std::atomic<float>, tapSize>, 2> tap {}; std::atomic<int> tapPos { 0 }; float heard (int side, int at) const { return tap[(size_t) side][(size_t) (at & (tapSize - 1))].load (std::memory_order_relaxed); } };

class MilkCore
{
public:
    // Vor jedem Block gefragt: die Regler samt Modulation
    struct Source { virtual ~Source() = default; virtual Controls next() = 0; };
    MilkCore(); ~MilkCore();
    void prepare (double hostRate);
    static int latency (double hostRate);
    void noteOn (int note, float velocity); void noteOff (int note); void allNotesOff (bool quick);
    void pedal (bool down); void bend (float semitones); void wheel (float amount);
    void render (float* left, float* right, int n, Source&);
    int started() const;                        // zaehlt die gespielten Noten, fuer HIT und DICE
    static float chordNote (float shape, int i); // Halbtoene der fuenf Saiten im Modus CHORD
    static float glideTime (float v) { return 0.02f + 10 * v * v * std::sqrt (v); }   // Sekunden, links fein, ganz rechts zehn
    static int chordIndex (float shape);
    static void mouth (float open, float* hz, float* gain);   // die drei Vokalberge von MOO: M, OO, AH
    float quiet = 1;              // was der Prozessor ganz am Ausgang leiser macht, damit Pegel und Kurve dasselbe zeigen
    Shown shown; float lean[kVoices] {};   // Platine: Verstimmung je Stimme in Halbtoenen, bei CLEAN 0
private:
    struct Impl; std::unique_ptr<Impl> impl;
};

} // namespace milky
