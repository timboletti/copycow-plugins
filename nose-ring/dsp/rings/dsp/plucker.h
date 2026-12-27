// Copyright 2015 Emilie Gillet.
//
// Author: Emilie Gillet (emilie.o.gillet@gmail.com)
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
// 
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
// 
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
// THE SOFTWARE.
// 
// See http://creativecommons.org/licenses/MIT/ for more information.
//
// -----------------------------------------------------------------------------
//
// Noise burst generator for Karplus-Strong synthesis.

#ifndef RINGS_DSP_PLUCKER_H_
#define RINGS_DSP_PLUCKER_H_

#include "stmlib/stmlib.h"

#include <algorithm>

#include "stmlib/dsp/filter.h"
#include "stmlib/dsp/delay_line.h"
#include "stmlib/utils/random.h"

namespace rings {

// COPYCOW addition. A burst of noise holds a random share of the fundamental, so struck strings come out up to 15 dB apart.
// Returns the gain that brings the first harmonics of this very burst to what noise of that length has on average.
inline float EvenGain(const float* x, int n, float frequency, float comb_delay, float comb_gain, float variance) {
  float sum = 0.0f, weights = 0.0f;
  for (int h = 1; h <= 5 && h * frequency < 0.45f; ++h) {
    float w = 6.2831853f * h * frequency, c = cosf(w), s = sinf(w), a = 1.0f, b = 0.0f, re = 0.0f, im = 0.0f;
    for (int i = 0; i < n; ++i) { re += x[i] * a; im += x[i] * b; float t = a * c - b * s; b = a * s + b * c; a = t; }
    float d = 1.0f + comb_gain * comb_gain - 2.0f * comb_gain * cosf(w * comb_delay);
    float weight = 1.0f / (h * h * (d < 0.02f ? 0.02f : d));
    sum += weight * (re * re + im * im); weights += weight;
  }
  if (n < 1 || weights <= 0.0f) return 1.0f;
  float g = sqrtf(weights * n * variance / (sum + 1e-9f));
  return g < 0.4f ? 0.4f : g > 2.5f ? 2.5f : g;
}

class Plucker {
 public:
  Plucker() { }
  ~Plucker() { }
  
  void Init() {
    svf_.Init();
    comb_filter_.Init();
    remaining_samples_ = 0;
    comb_filter_period_ = 0.0f;
    even_ = false;
  }
  
  void Trigger(float frequency, float cutoff, float position, bool even = false, float gain = 1.0f) {
    float ratio = position * 0.9f + 0.05f;
    float comb_period = 1.0f / frequency * ratio;
    remaining_samples_ = static_cast<size_t>(comb_period);
    while (comb_period >= 255.0f) {
      comb_period *= 0.5f;
    }
    comb_filter_period_ = comb_period;
    comb_filter_gain_ = (1.0f - position) * 0.8f;
    svf_.set_f_q<FREQUENCY_DIRTY>(std::min(cutoff, 0.499f), 1.0f);
    even_ = even;
    if (even) {   // draw the whole burst now, so that it can be measured first
      if (remaining_samples_ < 1) remaining_samples_ = 1;
      if (remaining_samples_ > kMaxBurst) remaining_samples_ = kMaxBurst;
      size_ = remaining_samples_;
      for (size_t i = 0; i < size_; ++i) noise_[i] = 2.0f * Random::GetFloat() - 1.0f;
      gain *= EvenGain(noise_, size_, frequency, comb_filter_period_, comb_filter_gain_, 1.0f / 3.0f);
      for (size_t i = 0; i < size_; ++i) noise_[i] *= gain;
    }
  }
  
  void Process(float* out, size_t size) {
    const float comb_gain = comb_filter_gain_;
    const float comb_delay = comb_filter_period_;
    for (size_t i = 0; i < size; ++i) {
      float in = 0.0f;
      if (remaining_samples_) {
        in = even_ ? noise_[size_ - remaining_samples_] : 2.0f * Random::GetFloat() - 1.0f;
        --remaining_samples_;
      }
      out[i] = in + comb_gain * comb_filter_.Read(comb_delay);
      comb_filter_.Write(out[i]);
    }
    svf_.Process<FILTER_MODE_LOW_PASS>(out, out, size);
  }

 private:
  stmlib::Svf svf_;
  stmlib::DelayLine<float, 256> comb_filter_;
  static const size_t kMaxBurst = 4096;
  bool even_;
  size_t size_;
  float noise_[kMaxBurst];
  size_t remaining_samples_;
  float comb_filter_period_;
  float comb_filter_gain_;
  
  DISALLOW_COPY_AND_ASSIGN(Plucker);
};

}  // namespace rings

#endif  // RINGS_DSP_PLUCKER_H_
