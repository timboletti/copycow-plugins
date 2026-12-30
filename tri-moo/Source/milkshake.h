#pragma once
// MILK-SHAKE - COPYCOW modulation section: 8 modulators, one main target each, extra targets through a table.
// Header only, C++17, no JUCE and no other dependency. No allocation, no locks: safe on the audio thread.
//
//   milkshake::Engine mod;                       // one per plugin instance
//   mod.prepare(numOwnTargets, pitchMask);       // in prepareToPlay
//   mod.hit();                                   // on every event that should drive HIT and DICE
//   mod.process(seconds, settings, transport, followLevel);   // every 16 to 48 samples
//   value = mod.apply(target, base);             // base = the normalised 0..1 value of the parameter
#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>

namespace milkshake {

constexpr int kMods = 8, kMaxOwn = 44, kMaxTargets = kMaxOwn + 2 * kMods;   // own targets first, then RATE of 1 to 8, then DEPTH of 1 to 8 (version 1 only had NEXT RATE and NEXT DEPTH)

enum Shape { Sine, Triangle, SawUp, SawDown, Square, Random, Wander, Follow, Hit, Dice, HitBull, HitCow, HitCalf, kNumShapes };
inline const char* const kShapeNames[kNumShapes] = {"SINE","TRIANGLE","SAW UP","SAW DOWN","SQUARE","RANDOM","WANDER","FOLLOW","HIT","DICE","BULL HIT","COW HIT","CALF HIT"};   // TRI-MOO: Huellkurve je Kuh

// Note values, version 2 (28.12.2026): everything Ableton Live offers and a few odd ones. T = triplet.
constexpr int kNumNotes = 30;
inline const char* const kNoteNames[kNumNotes] = {"8 BARS","6 BARS","4 BARS","3 BARS","2 BARS","1.5 BARS","5/4","1/1","7/8","3/4","1/1T","5/8","1/2","7/16","3/8","1/2T","5/16","1/4","7/32","3/16","1/4T","1/8","3/32","1/8T","1/16","1/16T","1/32","1/32T","1/64","1/64T"};
inline const double kNoteBeats[kNumNotes] = {32,24,16,12,8,6,5,4,3.5,3,8./3,2.5,2,1.75,1.5,4./3,1.25,1,.875,.75,2./3,.5,.375,1./3,.25,1./6,.125,1./12,.0625,1./24};
// Version 1 had 16 values. The position of a RATE knob in SYNC means something else now, so convert when loading an old project or preset.
constexpr int kNumNotesV1 = 16;
inline const double kNoteBeatsV1[kNumNotesV1] = {32,16,8,4,3,2,1.5,4./3,1,.75,2./3,.5,1./3,.25,1./6,.125};
inline float rateForBeats(double beats) { int best = 0; for (int i = 1; i < kNumNotes; ++i) if (std::fabs(kNoteBeats[i] - beats) < std::fabs(kNoteBeats[best] - beats)) best = i; return (float) best / (kNumNotes - 1); }
inline float rateFromV1(float old) { return rateForBeats(kNoteBeatsV1[std::min(kNumNotesV1 - 1, std::max(0, (int) std::lround(old * (kNumNotesV1 - 1))))]); }   // only for slots in SYNC

inline int    noteIndex(float rate) { return std::min(kNumNotes - 1, std::max(0, (int) std::lround(rate * (kNumNotes - 1)))); }
inline double rateHz(float rate)    { return .02 * std::pow(2000., (double) rate); }              // 0.02 to 40 Hz
inline bool   isUnipolar(int s)     { return s == Follow || s == Hit || s >= HitBull; }                           // 0..1, all others -1..1
inline bool   isStepped(int s)      { return s == Random || s == Dice; }

// What the RATE readout shows.
inline void rateText(float rate, bool sync, int shape, char* out, int size) {
  if (shape == Dice) { std::snprintf(out, (size_t) size, "PER HIT"); return; }
  if (sync) { std::snprintf(out, (size_t) size, "%s", kNoteNames[noteIndex(rate)]); return; }
  const double f = rateHz(rate);
  if (isUnipolar(shape)) { const double ms = 1000. / f; if (ms < 1000) std::snprintf(out, (size_t) size, "%.0f ms", ms); else std::snprintf(out, (size_t) size, "%.1f s", ms / 1000); }
  else std::snprintf(out, (size_t) size, f < 1 ? "%.2f Hz" : "%.1f Hz", f);
}

// Plain copy of the parameters. depth and extra are -1..1, rate is 0..1.
struct Slot { int shape = Sine; bool sync = true; float rate = 17.f / 29; float depth = 0; int target = 0; float extra[kMaxTargets] = {}; int range = 1; };   // range: slider 100 to 400 %, 1 to 4
struct Settings { Slot slot[kMods]; };
struct Transport { bool playing = false; double ppq = 0, bpm = 120; };

// Total amount of one modulator on one target, -1..1, without the range slider. The display shows it times range.
inline float amount(const Slot& s, int target) { return std::min(1.f, std::max(-1.f, (s.target == target ? s.depth : 0.f) + s.extra[target])); }

class Engine {
 public:
  // numOwn: number of the plugin's own targets. pitchTarget: index of a target that moves in semitones, or -1.
  // TRI-MOO: mehrere Tonhoehen-Ziele, als Bitmaske. Deren offset ist in Reglerwegen zu 48 Halbtoenen
  void prepare(int numOwn, uint32_t pitchTargets = 0) { own_ = std::min(kMaxOwn, std::max(0, numOwn)); pitch_ = pitchTargets; reset(); }
  void reset() { for (auto& m : m_) m = Mod(); for (auto& o : offset_) o = 0; for (auto& v : out) v.store(0); for (auto& v : wave) v.store(0); hit_ = hits_[0] = hits_[1] = hits_[2] = false; seed_ = 12345; }   // Zufall nach jedem Start gleich
  int rateOf(int mod) const { return own_ + mod; }
  int depthOf(int mod) const { return own_ + kMods + mod; }

  void hit(int who) { hit_ = true; hits_[who] = true; }

  // seconds: length of the coming chunk. follow: signal level 0..1 (peak envelope), used by FOLLOW.
  void process(double seconds, const Settings& set, const Transport& t, float follow) {
    for (int k = 0; k < own_; ++k) offset_[k] = 0;
    const double bpm = t.bpm > 1 ? t.bpm : 120;
    for (int i = 0; i < kMods; ++i) {
      const Slot& s = set.slot[i]; Mod& m = m_[i];
      // every modulator can push the rate and depth of every other one, and its own. Later ones act one chunk late
      float faster = 0, push = 0; for (int j = 0; j < kMods; ++j) { const float v = m_[j].out * (float) reach(set.slot[j]); faster += amount(set.slot[j], rateOf(i)) * v; push += amount(set.slot[j], depthOf(i)) * v; }
      const float rate = clamp01(s.rate + faster * .5f); rateMod[i].store(rate - s.rate, std::memory_order_relaxed); depthMod[i].store(push, std::memory_order_relaxed);
      const double beats = kNoteBeats[noteIndex(rate)], period = s.sync ? beats * 60 / bpm : 1 / rateHz(rate);

      bool wrapped = !m.started; m.started = true;
      if (s.sync && t.playing) {                                   // locked to the song position
        const double c = t.ppq / beats, cycle = std::floor(c); if ((int64_t) cycle != m.cycle) wrapped = true;
        m.cycle = (int64_t) cycle; m.phase = c - cycle;
      } else { m.phase += seconds / period; if (m.phase >= 1) { m.phase -= std::floor(m.phase); wrapped = true; } }
      if (wrapped) { m.from = m.to; m.to = rnd(); }

      const float x = (float) m.phase; float v = 0;
      const float fall = (float) std::exp(-seconds * 3 / period);  // 95 % gone after one period
      switch (s.shape) {
        case Sine:     v = std::sin(6.2831853f * x); break;
        case Triangle: v = x < .25f ? 4 * x : x < .75f ? 2 - 4 * x : 4 * x - 4; break;
        case SawUp:    v = 2 * x - 1; break;
        case SawDown:  v = 1 - 2 * x; break;
        case Square:   v = x < .5f ? 1.f : -1.f; break;
        case Random:   v = m.to; break;
        case Wander:   v = m.from + (m.to - m.from) * (.5f - .5f * std::cos(3.1415927f * x)); break;
        case Follow: { const float e = clamp01(follow); m.env = e > m.env ? e + (m.env - e) * (float) std::exp(-seconds / .005) : e + (m.env - e) * fall; v = m.env; break; }
        case Hit:      m.env = hit_ ? 1.f : m.env * fall; v = m.env; break;
        case HitBull: case HitCow: case HitCalf: m.env = hits_[s.shape - HitBull] ? 1.f : m.env * fall; v = m.env; break;
        case Dice:     if (hit_) m.dice = rnd(); v = m.dice; break;
        default: break;
      }
      const bool edges = isStepped(s.shape) || s.shape == Square || s.shape == SawUp || s.shape == SawDown;
      m.out += (v - m.out) * (float) (1 - std::exp(-seconds / (edges ? .0012 : .0003)));   // takes the click out of jumps
      if (!std::isfinite(m.out)) m.out = 0;

      float top = 0;
      for (int k = 0; k < own_ + 2 * kMods; ++k) {
        float a = amount(s, k); a = k == s.target ? a + push : a * std::max(0.f, 1 + push); a = std::min(1.f, std::max(-1.f, a));
        top = std::max(top, std::fabs(a)); if (k >= own_ || std::fabs(a) < .004f) continue;
        a *= (float) reach(s);                                       // the plugin's own value still stops at its ends, see apply()
        if (k < 32 && (pitch_ >> k & 1)) offset_[k] += (isStepped(s.shape) ? pentatonic(v * a) : m.out * a * 12) / 48;
        else offset_[k] += m.out * a * (isUnipolar(s.shape) ? 1.f : .5f);
      }
      out[i].store(m.out * top, std::memory_order_relaxed); wave[i].store(m.out, std::memory_order_relaxed);
    }
    hit_ = hits_[0] = hits_[1] = hits_[2] = false;
  }

  float offset(int target) const { return offset_[target]; }                              // to add to the normalised value
  float apply(int target, float base) const { return clamp01(base + offset_[target]); }


  std::atomic<float> out[kMods] = {};   // for the display: live value times its largest amount
  std::atomic<float> rateMod[kMods] = {}, depthMod[kMods] = {};   // for the display: how far RATE (0..1) and DEPTH (-1..1) are being pushed
  std::atomic<float> wave[kMods] = {};  // for the display: the bare shape, also at DEPTH 0

  // +-1 becomes +-1 octave on a minor pentatonic scale, so random pitch always fits
  static float pentatonic(float v) { static const int scale[] = {0, 3, 5, 7, 10}; const int d = (int) std::lround(v * 5), oct = d >= 0 ? d / 5 : -((4 - d) / 5); return (float) (oct * 12 + scale[d - oct * 5]); }

 private:
  struct Mod { double phase = 0; int64_t cycle = 0; bool started = false; float from = 0, to = 0, env = 0, dice = 0, out = 0; };
  static int reach(const Slot& s) { return std::min(4, std::max(1, s.range)); }
  static float clamp01(float x) { return std::min(1.f, std::max(0.f, x)); }
  float rnd() { seed_ = seed_ * 1664525u + 1013904223u; return (float) (seed_ >> 8) * (2.f / 16777216.f) - 1.f; }
  Mod m_[kMods]; float offset_[kMaxTargets] = {}; int own_ = 0; uint32_t pitch_ = 0; bool hit_ = false, hits_[3] = {}; uint32_t seed_ = 12345;
};

}  // namespace milkshake
