#pragma once
#include "LookAndFeel.h"
#include <array>
#include <atomic>

namespace ducks
{
/** Spitzenpegel vor und nach dem Plugin, je Kanal. Der Audio-Teil hebt an, die Oberfläche liest und setzt auf 0. */
struct LevelTap
{
    std::array<std::atomic<float>, 2> before { 0.0f, 0.0f }, after { 0.0f, 0.0f };
    static void raise (std::atomic<float>& v, float x) noexcept { if (x > v.load (std::memory_order_relaxed)) v.store (x, std::memory_order_relaxed); }
    template <typename Buffer> void measure (std::array<std::atomic<float>, 2>& to, const Buffer& b, int channels, int samples) noexcept
    {
        for (int c = 0; c < 2 && channels > 0; ++c) raise (to[(size_t) c], b.getMagnitude (juce::jmin (c, channels - 1), 0, samples));
    }
};

/** Digitale Pegelanzeige im Display: schmale Säulen aus Segmenten. Türkis bis gelb = was herauskommt,
    pink darüber = was gerade weggeduckt wird. */
class Meter : public juce::Component, public juce::SettableTooltipClient
{
public:
    Meter (DuckLookAndFeel& l, juce::StringArray names) : look (l), labels (std::move (names)), bars ((size_t) labels.size()) { setTitle ("Level"); }

    /** Spitzenwerte seit dem letzten Bild. before kleiner als after heißt: nichts Pinkes. */
    void push (int bar, float before, float after, float seconds)
    {
        auto& b = bars[(size_t) bar];
        const auto in = juce::Decibels::gainToDecibels (before, -90.0f), out = juce::Decibels::gainToDecibels (after, -90.0f);
        b.in = juce::jmax (in, b.in - 60.0f * seconds);             // beide fallen gleich schnell, sonst wäre auch ohne Ducken etwas pink
        b.out = juce::jmax (out, b.out - 60.0f * seconds);
        b.age += seconds;
        if (out >= b.hold) { b.hold = out; b.age = 0.0f; }
        else if (b.age > 1.2f) b.hold = juce::jmax (b.out, b.hold - 30.0f * seconds);
        repaint();
    }
    bool showsDucking (int bar) const noexcept { return lit (bars[(size_t) bar].in) > lit (bars[(size_t) bar].out); }
    static constexpr int segments = 30;
    static constexpr float lowest = -48.0f, step = 1.7f;             // Segment i leuchtet ab lowest + i * step, oben gut +1 dB
    static int lit (float db) noexcept { return db < lowest ? 0 : juce::jmin (segments, 1 + (int) ((db - lowest) / step)); }

    void paint (juce::Graphics& g) override
    {
        const auto n = (float) bars.size(), gap = 4.0f, w = ((float) getWidth() - gap * (n - 1.0f)) / n;
        const auto height = (float) getHeight() - 17.0f, pitch = height / (float) segments;
        for (size_t i = 0; i < bars.size(); ++i)
        {
            const auto x = (w + gap) * (float) i;
            const auto out = lit (bars[i].out), in = lit (bars[i].in), hold = lit (bars[i].hold);
            for (int s = 0; s < segments; ++s)
            {
                const auto db = lowest + step * (float) s;
                const auto on = db >= -0.5f ? colours::hot : db >= -9.0f ? colours::point : colours::value;
                g.setColour (s < out || s == hold - 1 ? on : s < in ? colours::hot.withAlpha (0.55f) : colours::barDark.withAlpha (0.75f));
                g.fillRect (juce::Rectangle<float> (x, height - pitch * (float) (s + 1) + 1.0f, w, pitch - 1.6f));
            }
            g.setColour (colours::label);
            g.setFont (look.font (16.0f));
            g.drawText (labels[(int) i], juce::Rectangle<float> (x - 3.0f, height + 1.0f, w + 6.0f, 16.0f), juce::Justification::centred, false);
        }
    }
private:
    struct Bar { float in = -90.0f, out = -90.0f, hold = -90.0f, age = 0.0f; };
    DuckLookAndFeel& look;
    juce::StringArray labels;
    std::vector<Bar> bars;
};
}
