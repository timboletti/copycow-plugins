// MOOSAIC addition (not part of the original Beads code), COPYCOW 2026.
// Per-grain mischief: reversed grains, interval jumps, hiccups, tape glide,
// scales, plus the cow formant filter.
#ifndef MOOSAIC_FREAK_H_
#define MOOSAIC_FREAK_H_

#include <algorithm>
#include <atomic>
#include <cmath>

#include "stmlib/utils/random.h"
#include "beads/dsp/frame.h"

namespace beads {

struct GrainEvent { float position, seconds, semitones, pan; bool reverse, hiccup; };

class GrainFifo {
 public:
  void Push(const GrainEvent& e) {
    const unsigned w = write_.load(std::memory_order_relaxed);
    if (w - read_.load(std::memory_order_acquire) >= kSize) return;
    data_[w % kSize] = e;
    write_.store(w + 1, std::memory_order_release);
  }
  bool Pop(GrainEvent* e) {
    const unsigned r = read_.load(std::memory_order_relaxed);
    if (r == write_.load(std::memory_order_acquire)) return false;
    *e = data_[r % kSize];
    read_.store(r + 1, std::memory_order_release);
    return true;
  }
 private:
  static const unsigned kSize = 256;
  GrainEvent data_[kSize];
  std::atomic<unsigned> write_{0}, read_{0};
};

class MooFilter {
 public:
  void Init(float sample_rate) {
    sr_ = sample_rate; t_ = 10.0f; since_ = 10.0f; voice_ = 1.0f; amount_ = 0.0f;
    for (int c = 0; c < 2; ++c) for (int f = 0; f < 3; ++f) s1_[c][f] = s2_[c][f] = 0.0f;
  }
  void Hit() {
    if (since_ < 0.22f) return;
    since_ = t_ = 0.0f;
    voice_ = 0.78f + 0.6f * stmlib::Random::GetFloat();
    length_ = 0.45f + 0.9f * stmlib::Random::GetFloat();
  }
  void Process(FloatFrame* io, size_t size, float amount) {
    const float target = amount;
    if (target < 1e-4f && amount_ < 1e-4f) { amount_ = 0.0f; Advance(size); return; }
    // "m" (closed) -> "oo" (open) -> closing again.
    const float x = t_ / length_;
    const float open = x < 0.25f ? Smooth(x * 4.0f) : 1.0f - Smooth((x - 0.25f) / 0.75f);
    const float sag = 1.0f - 0.12f * std::min(x, 1.0f);
    const float f[3] = { (215.0f + 330.0f * open) * voice_ * sag,
                         (640.0f + 520.0f * open) * voice_ * sag,
                         (2150.0f + 300.0f * open) * voice_ };
    const float gain[3] = { 1.7f, 0.35f + 1.35f * open, 0.08f + 0.55f * open };
    const float q[3] = { 5.0f, 7.0f, 9.0f };
    float g[3], k[3], a[3];
    for (int i = 0; i < 3; ++i) {
      g[i] = std::tan(3.14159265f * std::min(f[i] / sr_, 0.45f));
      k[i] = 1.0f / q[i];
      a[i] = 1.0f / (1.0f + g[i] * (g[i] + k[i]));
    }
    const float step = (target - amount_) / float(size);
    for (size_t n = 0; n < size; ++n) {
      amount_ += step;
      float* s = &io[n].l;
      for (int c = 0; c < 2; ++c, s = &io[n].r) {
        float sum = 0.0f;
        for (int i = 0; i < 3; ++i) {
          const float v3 = *s - s2_[c][i];
          const float v1 = a[i] * (s1_[c][i] + g[i] * v3);
          const float v2 = s2_[c][i] + g[i] * v1;
          s1_[c][i] = 2.0f * v1 - s1_[c][i];
          s2_[c][i] = 2.0f * v2 - s2_[c][i];
          sum += v1 * k[i] * gain[i];
        }
        *s += (2.2f * sum - *s) * amount_;
      }
    }
    amount_ = target;
    Advance(size);
  }
 private:
  static float Smooth(float x) { x = std::min(std::max(x, 0.0f), 1.0f); return x * x * (3.0f - 2.0f * x); }
  void Advance(size_t size) { const float d = float(size) / sr_; t_ = std::min(t_ + d, 100.0f); since_ = std::min(since_ + d, 100.0f); }
  float sr_, t_, since_, voice_, length_ = 0.6f, amount_;
  float s1_[2][3], s2_[2][3];
};

struct Freak {
  // Controls, 0 to 1.
  float flip = 0, hop = 0, hiccup = 0, glide = 0, moo = 0;
  int scale = 0;

  float sample_rate = 48000.0f;
  GrainFifo* events = nullptr;
  MooFilter moo_filter;

  // Hiccup state: a grain that repeats itself in a rhythmic burst.
  int left = 0; float interval = 0, countdown = 0, accel = 1;
  float delay = 0, semitones = 0, shape = 0, duration = 0, pan = 0.5f; bool reverse = false;
  int since_trigger = 0, last_gap = 0, starts = 0;

  void Init(float sr) {
    sample_rate = sr; left = 0; since_trigger = 0; last_gap = int(sr * 0.25f);
    moo_filter.Init(sr);
  }

  static bool Chance(float p) { return p > 0.0f && stmlib::Random::GetFloat() < p; }

  float Hop() const {
    static const float kHops[8] = { 12, -12, 12, -12, 24, -24, 7, -5 };
    return kHops[(stmlib::Random::GetWord() >> 16) & 7];
  }

  float Quantize(float st) const {
    // Bit n set: semitone n belongs to the scale.
    static const unsigned kScales[7] = { 0, 0xfff, 0x001, 0x081, 0x4a9, 0xab5, 0x5ad };
    const unsigned mask = scale > 0 && scale < 7 ? kScales[scale] : 0;
    if (!mask) return st;
    const int centre = int(std::floor(st + 0.5f));
    float best = float(centre), distance = 100.0f;
    for (int i = centre - 12; i <= centre + 12; ++i) {
      if (!((mask >> (((i % 12) + 12) % 12)) & 1)) continue;
      const float d = std::fabs(float(i) - st);
      if (d < distance) { distance = d; best = float(i); }
    }
    return best;
  }
};

}  // namespace beads

#endif  // MOOSAIC_FREAK_H_
