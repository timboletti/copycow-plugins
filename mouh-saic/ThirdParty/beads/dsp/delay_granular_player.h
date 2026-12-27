// Copyright 2017 Emilie Gillet.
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
// Granular player.

#ifndef BEADS_DSP_DELAY_GRANULAR_PLAYER_H_
#define BEADS_DSP_DELAY_GRANULAR_PLAYER_H_

#include "stmlib/stmlib.h"

#include "beads/dsp/delay_grain.h"
#include "beads/dsp/granular_player.h"

namespace beads {

class DelayGranularPlayer : public GranularPlayer<DelayGrain, 32> {
 public:
  DelayGranularPlayer() { }
  ~DelayGranularPlayer() { }
  
  template<typename DelayLineType>
  inline void Render(
      const DelayLineType* delay_line,
      const TriggerGenerator::Output& trigger,
      const Parameters& p,
      FloatFrame* out) {
    // MOOSAIC: the original grain start, extended by the freak controls. With
    // all of them at zero it behaves exactly like the original.
    Freak* const fk = p.freak;
    bool hiccup = false;
    if (fk) {
      ++fk->since_trigger;
      if (fk->left > 0 && (fk->countdown -= 1.0f) <= 0.0f) {
        hiccup = true;
        --fk->left;
        fk->interval = std::max(fk->interval * fk->accel, 64.0f);
        fk->countdown = fk->interval;
      }
    }
    if (trigger.trigger || hiccup) {
      const bool repeat = hiccup && !trigger.trigger;
      const int safety = DelayGrain::head_crossing_safety_zone + 1;
      const int max_delay = std::max(delay_line->duration() - 2 * safety, 0);

      const float size = p.size.value();
      bool reverse = size < 0.3333333f;
      float amplitude, pan;
      ComputeGrainAmplitudeAndPan(trigger, p, &amplitude, &pan);

      float delay = p.time.value() * float(max_delay) + float(safety);
      float semitones = p.pitch.value(NULL, 0, 24.0f, false);
      float duration = ComputeGrainDuration(size);
      float shape = p.shape.value();
      float glide = 0.0f;

      if (fk) {
        if (repeat) {
          // Same slice of the past: it has moved on while we were waiting.
          delay = fk->delay + (delay_line->frozen() ? 0.0f : float(fk->since_trigger));
          delay = std::min(delay, float(std::max(max_delay, 0) + safety));
          semitones = fk->semitones;
          duration = std::min(fk->duration, std::max(fk->interval * 1.5f, 256.0f));
          shape = fk->shape;
          reverse = fk->reverse;
        } else {
          if (Freak::Chance(fk->flip)) reverse = !reverse;
          if (Freak::Chance(fk->hop)) semitones += fk->Hop();
          semitones = std::min(std::max(fk->Quantize(semitones), -48.0f), 48.0f);
          fk->last_gap = std::min(fk->since_trigger, int(sample_rate_));
          fk->since_trigger = 0;
          fk->left = 0;
          fk->delay = delay; fk->semitones = semitones; fk->duration = duration;
          fk->shape = shape; fk->reverse = reverse;
          if (Freak::Chance(fk->hiccup)) {
            static const int kCounts[8] = { 2, 3, 3, 4, 4, 6, 8, 8 };
            const int n = kCounts[(stmlib::Random::GetWord() >> 16) & 7];
            fk->left = n - 1;
            fk->interval = float(fk->last_gap) / float(n);
            CONSTRAIN(fk->interval, 0.012f * sample_rate_, 0.16f * sample_rate_);
            fk->countdown = fk->interval;
            const float u = stmlib::Random::GetFloat();
            fk->accel = u < 0.5f ? 1.0f : (u < 0.75f ? 0.8f : 1.2f);
          }
        }
        if (fk->glide > 0.0f) {
          const float u = stmlib::Random::GetFloat();
          glide = fk->glide * (u < 0.65f ? -2.5f * (u / 0.65f) : (u - 0.65f) / 0.35f);
        }
        fk->moo_filter.Hit();
        ++fk->starts;
        if (fk->events) {
          GrainEvent e;
          e.position = delay / float(DelayLineType::MAX_DELAY);
          e.seconds = duration * one_hertz_;
          e.semitones = semitones; e.pan = pan; e.reverse = reverse; e.hiccup = repeat;
          fk->events->Push(e);
        }
      }

      new_grain()->Start(
          delay_line,
          delay,
          (reverse ? -1.0f : 1.0f) * stmlib::SemitonesToRatio(semitones),
          duration,
          shape,
          amplitude, pan,
          repeat ? 0.0f : trigger.fractional_sample,
          glide);
      SortGrainList(p.monophonic_mode);
    }

    for (int i = 0; i < NUM_GRAINS; ++i) {
      grain_[i].Render<HEAD_CROSSING_POLICY_STOP, true>(delay_line, out);
    }

    Tick();  // Required to estimate the timing between grains.
  }

 private:
  DISALLOW_COPY_AND_ASSIGN(DelayGranularPlayer);
};

}  // namespace beads

#endif  // BEADS_DSP_DELAY_GRANULAR_PLAYER_H_
