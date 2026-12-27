// The complete instrument: two channels, trigger routing, master section. No allocations, no locks.
#pragma once
#include "Channel.h"
namespace zap
{
class Engine
{
public:
    Channel ch[2];
    void prepare (double sampleRate)
    {
        fs = sampleRate;
        for (int c = 0; c < 2; ++c) ch[c].prepare (fs, c);
        master.prepare (fs, 10); width.prepare (fs, 10); first = true; bendNorm = 0;
        for (auto& h : hits) h = 0;
    }
    int latency() const { return ch[0].latency(); }

    // extras = false leaves everything out that the original did not have; the tests compare it with neutral extras
    void setState (const State& s, bool extras = true)
    {
        ext = extras;
        const bool noiseE = s.gl (gESrc) < 0.5f;
        const float beyond = std::max (0.0f, s.gl (gWidth) - 1.0f); const bool pair = std::lround (s.gl (gPlay)) == 1;
        for (int c = 0; c < 2; ++c)
        {
            ch[c].setStage (beyond, pair ? (c == 0 ? -1.0f : 1.0f) : 0.0f); // WIDTH above 100 %
            ch[c].setParams (s.v + c * NumP, ext, noiseE);
            ch[c].setVoices ((int) std::lround (s.gl (gVoices)));
        }
        const float m = s.gl (gMaster);
        master.target = m <= -47.9f ? 0.0f : std::pow (10.0f, m / 20.0f);
        width.target = std::min (1.0f, s.gl (gWidth));
        if (first) { master.z = master.target; width.z = width.target; first = false; }
        n1 = (int) std::lround (s.gl (gNote1)); n2 = (int) std::lround (s.gl (gNote2)); nb = (int) std::lround (s.gl (gNoteBoth));
        midiCh = (int) std::lround (s.gl (gMidiCh)); vel = s.gl (gVel); bendRange = s.gl (gBend);
        keys = (int) std::lround (s.gl (gKeys)); play = (int) std::lround (s.gl (gPlay)); // note routing, not sound: works with either engine
        updateBend();
    }
    bool listensTo (int channel1to16) const { return midiCh == 0 || midiCh == channel1to16; }

    void noteOn (int note, float velocity)
    {
        const float v = 1.0f - vel * (1.0f - velocity);
        if (keys != 0 || (note != n1 && note != n2 && note != nb)) // melodic, C3 at the TUNE pitch; the CHANNEL switch decides who plays
        {
            const float oct = (float) (note - 60) / 12.0f; 
            if (play != 2) hit (0, v, note, oct);
            if (play != 0) hit (1, v, note, oct);
            return;
        }
        const bool both = note == nb;
        if (both || note == n1) hit (0, v, note, 0);
        if (both || note == n2) hit (1, v, note, 0);
    }
    void noteOff (int note) { ch[0].noteOff (note); ch[1].noteOff (note); }
    void hit (int c, float v, int note = -1, float oct = 0) { const float s = ch[c].trigger (v, note, oct); if (s > 0) hits[c] = std::max (hits[c], s); }
    void pitchWheel (float bipolar) { bendNorm = bipolar; updateBend(); }
    void panic() { ch[0].silence(); ch[1].silence(); }

    void render (float* L, float* R, int n)
    {
        std::fill (L, L + n, 0.0f); std::fill (R, R + n, 0.0f);
        ch[0].render (L, R, n); ch[1].render (L, R, n);
        for (int i = 0; i < n; ++i)
        {
            const float g = master.tick(), w = width.tick();
            if (std::fabs (w - 1.0f) < 1e-5f) { L[i] *= g; R[i] *= g; continue; } // keeps both sides exact
            const float m = 0.5f * (L[i] + R[i]) * g, sd = 0.5f * (L[i] - R[i]) * g * w;
            L[i] = m + sd; R[i] = m - sd;
        }
    }
    float takeHit (int c) { const float h = hits[c]; hits[c] = 0; return h; }
private:
    void updateBend() { for (auto& c : ch) c.setBend (bendNorm * bendRange / 12.0f); }
    double fs = 48000; Smooth master, width; bool first = true, ext = false;
    int n1 = 36, n2 = 38, nb = 37, midiCh = 0, keys = 0, play = 1; float vel = 1, bendRange = 12, bendNorm = 0, hits[2] {};
};
}
