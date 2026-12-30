// Copyright 2014 Emilie Gillet.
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
// Resonator.

#include "elements/dsp/resonator.h"

#include <cstring>

#include "stmlib/dsp/dsp.h"
#include "stmlib/dsp/cosine_oscillator.h"

#include "elements/dsp/dsp.h"
#include "elements/resources.h"

namespace elements {

using namespace std;
using namespace stmlib;

void Resonator::Init() {
  for (size_t i = 0; i < kMaxModes; ++i) {
    g_[i] = OnePole::tan<FREQUENCY_DIRTY>(0.01f);
    r_[i] = 1.0f / 100.0f;
    h_[i] = 1.0f / (1.0f + r_[i] * g_[i] + g_[i] * g_[i]);
    s1_[i] = s2_[i] = 0.0f;
  }

  for (size_t i = 0; i < kMaxBowedModes; ++i) {
    gb_[i] = OnePole::tan<FREQUENCY_DIRTY>(0.01f);
    rb_[i] = 1.0f / 100.0f;
    hb_[i] = 1.0f / (1.0f + rb_[i] * gb_[i] + gb_[i] * gb_[i]);
    b1_[i] = b2_[i] = 0.0f;
    d_bow_[i].Init();
  }
  
  set_frequency(220.0f / kSampleRate);
  set_geometry(0.25f);
  set_brightness(0.5f);
  set_damping(0.3f);
  set_position(0.999f);
  previous_position_ = 0.0f;
  set_resolution(kMaxModes);
  
  bow_signal_ = 0.0f;
}

size_t Resonator::ComputeFilters() {
  ++clock_divider_;
  float stiffness = Interpolate(lut_stiffness, geometry_, 256.0f);
  float harmonic = frequency_;
  float stretch_factor = 1.0f; 
  float q = 500.0f * Interpolate(
      lut_4_decades,
      damping_ * 0.8f,
      256.0f);
  float brightness_attenuation = 1.0f - geometry_;
  // Reduces the range of brightness when geometry is very low, to prevent
  // clipping.
  brightness_attenuation *= brightness_attenuation;
  brightness_attenuation *= brightness_attenuation;
  brightness_attenuation *= brightness_attenuation;
  float brightness = brightness_ * (1.0f - 0.2f * brightness_attenuation);
  float q_loss = brightness * (2.0f - brightness) * 0.85f + 0.15f;
  float q_loss_damping_rate = geometry_ * (2.0f - geometry_) * 0.1f;
  size_t num_modes = 0;
  for (size_t i = 0; i < min(kMaxModes, resolution_); ++i) {
    // Update the first 24 modes every time (2kHz). The higher modes are
    // refreshed as a slowest rate.
    bool update = i <= 24 || ((i & 1) == (clock_divider_ & 1));
    float partial_frequency = harmonic * stretch_factor;
    if (partial_frequency >= 0.49f) {
      partial_frequency = 0.49f;
    } else {
      num_modes = i + 1;
    }
    if (update) {
      g_[i] = OnePole::tan<FREQUENCY_FAST>(partial_frequency);
      r_[i] = 1.0f / (1.0f + partial_frequency * q);
      h_[i] = 1.0f / (1.0f + r_[i] * g_[i] + g_[i] * g_[i]);
      if (i < kMaxBowedModes) {
        size_t period = 1.0f / partial_frequency;
        while (period >= kMaxDelayLineSize) period >>= 1;
        d_bow_[i].set_delay(period);
        gb_[i] = g_[i];
        rb_[i] = 1.0f / (1.0f + partial_frequency * 1500.0f);
        hb_[i] = 1.0f / (1.0f + rb_[i] * gb_[i] + gb_[i] * gb_[i]);
      }
    }
    stretch_factor += stiffness;
    if (stiffness < 0.0f) {
      // Make sure that the partials do not fold back into negative frequencies.
      stiffness *= 0.93f;
    } else {
      // This helps adding a few extra partials in the highest frequencies.
      stiffness *= 0.98f;
    }
    // This prevents the highest partials from decaying too fast.
    q_loss += q_loss_damping_rate * (1.0f - q_loss);
    harmonic += frequency_;
    q *= q_loss;
  }
  
  return num_modes;
}

// COPYCOW: the original renders sample by sample and mode by mode. Here a block
// is rendered four modes at a time, and the comb amplitudes for four samples at
// a time. Every operation and the order of the sums stay the same.
typedef float V4 __attribute__((vector_size(16)));

static inline V4 Splat(float x) { V4 v = { x, x, x, x }; return v; }
static inline V4 Load(const float* p) { V4 v; memcpy(&v, p, 16); return v; }
static inline void Save(float* p, V4 v) { memcpy(p, &v, 16); }
static inline void Transpose(V4* m) {
  V4 a = __builtin_shufflevector(m[0], m[1], 0, 4, 1, 5);
  V4 b = __builtin_shufflevector(m[0], m[1], 2, 6, 3, 7);
  V4 c = __builtin_shufflevector(m[2], m[3], 0, 4, 1, 5);
  V4 d = __builtin_shufflevector(m[2], m[3], 2, 6, 3, 7);
  m[0] = __builtin_shufflevector(a, c, 0, 1, 4, 5);
  m[1] = __builtin_shufflevector(a, c, 2, 3, 6, 7);
  m[2] = __builtin_shufflevector(b, d, 0, 1, 4, 5);
  m[3] = __builtin_shufflevector(b, d, 2, 3, 6, 7);
}

// Same as CosineOscillator::InitApproximate, for one sample
static inline float Coefficient(float frequency) {
  float sign = 16.0f;
  frequency -= 0.25f;
  if (frequency < 0.0f) {
    frequency = -frequency;
  } else if (frequency > 0.5f) {
    frequency -= 0.5f;
  } else {
    sign = -16.0f;
  }
  return sign * frequency * (1.0f - 2.0f * frequency);
}

void Resonator::Process(
    const float* bow_strength,
    const float* in,
    float* center,
    float* sides,
    size_t size) {
  size_t num_modes = ComputeFilters();
  size_t num_banded_wg = min(kMaxBowedModes, num_modes);
  // Linearly interpolate position. This parameter is extremely sensitive to
  // zipper noise.
  float position_increment = (position_ - previous_position_) / size;
  const size_t kQuads = kMaxBlockSize / 4;
  const size_t quads = (size + 3) / 4;
  alignas(16) float input[kMaxBlockSize] = { 0.0f };
  alignas(16) float comb[kMaxBlockSize] = { 0.0f };
  alignas(16) float aux[kMaxBlockSize] = { 0.0f };
  for (size_t n = 0; n < size; ++n) {
    // 0.5 Hz LFO used to modulate the position of the stereo side channel.
    lfo_phase_ += modulation_frequency_;
    if (lfo_phase_ >= 1.0f) {
      lfo_phase_ -= 1.0f;
    }
    previous_position_ += position_increment;
    float lfo = lfo_phase_ > 0.5f ? 1.0f - lfo_phase_ : lfo_phase_;
    comb[n] = Coefficient(previous_position_);
    aux[n] = Coefficient(modulation_offset_ + lfo);
    input[n] = in[n] * 0.125f;
  }

  // Render normal modes.
  // Note: For a steady sound, the correct way of simulating the effect of
  // a pickup is to use a comb filter. But it sounds very flange-y when
  // modulated, even mildly, and incur a slight delay/smearing of the
  // attacks.
  // Thus, we directly apply the comb filter in the frequency domain by
  // adjusting the amplitude of each mode in the sum. Because the
  // partials may not be in an integer ratios, what we are doing here is
  // approximative when the stretch factor is non null.
  // It sounds interesting nevertheless.
  const V4 half = Splat(0.5f);
  V4 sum_center[kQuads], sum_side[kQuads], ck[kQuads], ak[kQuads];
  V4 c0[kQuads], c1[kQuads], a0[kQuads], a1[kQuads];
  alignas(16) float bow_amplitude[kMaxBowedModes][kMaxBlockSize];
  for (size_t q = 0; q < quads; ++q) {
    sum_center[q] = sum_side[q] = Splat(0.0f);
    ck[q] = Load(comb + 4 * q);
    ak[q] = Load(aux + 4 * q);
    c0[q] = a0[q] = half;
    c1[q] = ck[q] * 0.25f;
    a1[q] = ak[q] * 0.25f;
  }
  const size_t kGroups = 4;
  V4 out[kGroups][kMaxBlockSize];
  for (size_t first = 0; first < num_modes; first += 4 * kGroups) {
    const size_t count = min(num_modes - first, 4 * kGroups);
    const size_t groups = count / 4;
    if (groups == kGroups) {
      // Four groups side by side keep the processor busy while each waits
      // for its own previous sample.
      V4 g[kGroups], r[kGroups], h[kGroups], s1[kGroups], s2[kGroups];
      for (size_t k = 0; k < kGroups; ++k) {
        const size_t i = first + 4 * k;
        g[k] = Load(g_ + i); r[k] = Load(r_ + i); h[k] = Load(h_ + i);
        s1[k] = Load(s1_ + i); s2[k] = Load(s2_ + i);
      }
      for (size_t n = 0; n < size; ++n) {
        const V4 x = Splat(input[n]);
        for (size_t k = 0; k < kGroups; ++k) {
          const V4 hp = (x - r[k] * s1[k] - g[k] * s1[k] - s2[k]) * h[k];
          const V4 bp = g[k] * hp + s1[k];
          s1[k] = g[k] * hp + bp;
          const V4 lp = g[k] * bp + s2[k];
          s2[k] = g[k] * bp + lp;
          out[k][n] = bp;
        }
      }
      for (size_t k = 0; k < kGroups; ++k) {
        Save(s1_ + first + 4 * k, s1[k]);
        Save(s2_ + first + 4 * k, s2[k]);
      }
    } else {
      for (size_t k = 0; k < (count + 3) / 4; ++k) {
        const size_t i = first + 4 * k;
        const V4 g = Load(g_ + i), r = Load(r_ + i), h = Load(h_ + i);
        V4 s1 = Load(s1_ + i), s2 = Load(s2_ + i);
        for (size_t n = 0; n < size; ++n) {
          const V4 hp = (Splat(input[n]) - r * s1 - g * s1 - s2) * h;
          const V4 bp = g * hp + s1;
          s1 = g * hp + bp;
          const V4 lp = g * bp + s2;
          s2 = g * bp + lp;
          out[k][n] = bp;
        }
        // Modes above the limit stand still, as in the original.
        for (size_t j = 0; j < 4 && i + j < num_modes; ++j) {
          s1_[i + j] = s1[j];
          s2_[i + j] = s2[j];
        }
      }
    }
    for (size_t k = 0; k < (count + 3) / 4; ++k) {
      const size_t i = first + 4 * k;
      const size_t lanes = min(num_modes - i, size_t(4));
      for (size_t q = 0; q < quads; ++q) {
        V4 m[4] = { out[k][4 * q], out[k][4 * q + 1], out[k][4 * q + 2],
            out[k][4 * q + 3] };
        Transpose(m);
        for (size_t j = 0; j < lanes; ++j) {
          const V4 ca = c0[q] + half, aa = a0[q] + half;
          if (i + j < kMaxBowedModes) Save(&bow_amplitude[i + j][4 * q], ca);
          sum_center[q] += m[j] * ca;
          sum_side[q] += m[j] * aa;
          const V4 cn = ck[q] * c0[q] - c1[q], an = ak[q] * a0[q] - a1[q];
          c1[q] = c0[q]; c0[q] = cn;
          a1[q] = a0[q]; a0[q] = an;
        }
      }
    }
  }

  for (size_t n = 0; n < size; ++n) {
    float total = sum_center[n / 4][n % 4];
    sides[n] = sum_side[n / 4][n % 4] - total;
    // Render bowed modes.
    float bow_signal = 0.0f;
    const float x = input[n] + bow_signal_;
    alignas(16) float s[kMaxBowedModes] = { 0.0f };
    for (size_t i = 0; i < num_banded_wg; ++i) {
      s[i] = 0.99f * d_bow_[i].Read();
      bow_signal += s[i];
    }
    for (size_t i = 0; i < num_banded_wg; i += 4) {
      const V4 g = Load(gb_ + i), r = Load(rb_ + i), s1 = Load(b1_ + i);
      const V4 s2 = Load(b2_ + i);
      const V4 hp = (Splat(x) + Load(s + i) - r * s1 - g * s1 - s2)
          * Load(hb_ + i);
      const V4 bp = g * hp + s1, lp = g * bp + s2;
      const V4 n1 = g * hp + bp, n2 = g * bp + lp;
      Save(s + i, bp * r);
      if (i + 4 <= num_banded_wg) {
        Save(b1_ + i, n1);
        Save(b2_ + i, n2);
      } else {
        for (size_t k = 0; i + k < num_banded_wg; ++k) {
          b1_[i + k] = n1[k];
          b2_[i + k] = n2[k];
        }
      }
    }
    for (size_t i = 0; i < num_banded_wg; ++i) {
      d_bow_[i].Write(s[i]);
      total += s[i] * bow_amplitude[i][n] * 8.0f;
    }
    bow_signal_ = BowTable(bow_signal, bow_strength[n]);
    center[n] = total;
  }
}

}  // namespace elements
