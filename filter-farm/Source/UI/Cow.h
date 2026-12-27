#pragma once
#include "StepGrid.h"

/** The cow on the cutoff line. It shows what the sequencer is doing: it walks from step to step, leaps over
    muted ones, turns around when the pattern runs backwards, staggers in Drunk and grazes when it stops.
    Drive turns it red and makes it steam, resonance widens its eyes. It only watches: no mouse, no parameters. */
class Cow : public juce::Component
{
public:
    Cow (FilterFarmProcessor& p, StepGrid& g) : proc (p), grid (g) { setInterceptsMouseClicks (false, false); }

    /** 30 times per second. Lies exactly over the grid. */
    void tick()
    {
        const double clock = juce::Time::getMillisecondCounterHiRes();
        const float dt = juce::jlimit (0.0f, 0.12f, (float) (clock - lastClock) * 0.001f);          // real time, also when frames are dropped
        lastClock = clock;
        const auto& d = proc.engine.display;
        const auto value = [this] (const char* id) { return proc.apvts.getRawParameterValue (id)->load(); };
        const bool runs = d.running;
        const int step = runs ? d.step.load() : proc.selectedStep.load(), direction = juce::roundToInt (value ("direction"));
        drunk = runs && direction == 4;
        time += dt; since += dt;

        if (step != to || runs != running)
        {
            if (runs && running && step != to) beat = juce::jlimit (0.05f, 1.2f, beat + (since - beat) * 0.5f);
            from = x; fromStep = to; to = step; since = 0;
            const int length = juce::roundToInt (value ("length")), d2 = to - fromStep;
            // Over the edge and in again on the other side, instead of running all the way back
            wraps = runs && running && ((direction == 0 && d2 < 0) || (direction == 1 && d2 > 0) || (direction == 4 && std::abs (d2) > length / 2));
            leaps = runs && running && ! wraps && std::abs (d2) > 1;
            running = runs;
        }
        const float left = (float) theme::gutter, right = (float) getWidth(), goal = grid.stepX (to);
        const float need = ! running ? 0.35f : beat < 0.22f ? beat : 0.6f * beat;          // fast patterns: one steady gallop
        const float q = juce::jlimit (0.0f, 1.0f, since / need);
        const float was = x;
        if (wraps)
        {
            const bool forward = goal < from;
            const float out = forward ? right + 40 : left - 40, in = forward ? left - 40 : right + 40;
            x = q < 0.5f ? from + (out - from) * 2 * q : in + (goal - in) * (2 * q - 1);
            facesLeft = ! forward;
        }
        else
        {
            x = from + (goal - from) * q;
            if (std::abs (goal - from) > 4) facesLeft = goal < from;
        }
        moving = std::abs (x - was) > 0.3f;

        // In the air over a step that does not play, or while leaping across several
        const float wanted = running && ! d.stepPlays && std::abs (x - goal) < grid.stepWidth() * 0.8f ? 19.0f : 0.0f;
        lift += (wanted - lift) * 0.55f;
        const float hop = std::sin (juce::MathConstants<float>::pi * q) * (leaps ? 20.0f : 0.0f);
        const float ground = grid.lineY (x);
        y += (ground - y) * (first ? 1.0f : 0.6f);
        height = lift + hop;
        first = false;

        const auto s = grid.heardStep (to);
        drive += (juce::jlimit (0.0f, 1.0f, s.drive + value ("driveOffset") * 0.01f) - drive) * 0.2f;
        resonance += (juce::jlimit (0.0f, 1.0f, s.resonance + value ("resOffset") * 0.01f) - resonance) * 0.2f;

        const auto now = juce::Rectangle<float> (136, 100).withCentre ({ x, y - height - 28 }).getSmallestIntegerContainer();
        repaint (now.getUnion (last)); last = now;
    }

    void paint (juce::Graphics& g) override
    {
        g.reduceClipRegion (juce::Rectangle<int> (theme::gutter, 0, getWidth() - theme::gutter, getHeight()));
        const auto colour = theme::yellow.interpolatedWith (juce::Colour (0xffff5a4a), juce::jlimit (0.0f, 1.0f, (drive - 0.25f) * 2.0f));
        const auto line = [&g] (std::initializer_list<juce::Point<float>> points, juce::Colour c, float w = 2.2f)
        {
            juce::Path p; bool start = true;
            for (const auto& q : points) { if (start) p.startNewSubPath (q); else p.lineTo (q); start = false; }
            g.setColour (c); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded));
        };
        const auto dot = [&g] (float cx, float cy, float a, float b, juce::Colour c) { g.setColour (c); g.fillEllipse (cx - a, cy - b, 2 * a, 2 * b); };
        const auto box = [&g, colour] (float bx, float by, float w, float h, float r) { g.setColour (theme::screen); g.fillRoundedRectangle (bx, by, w, h, r); g.setColour (colour); g.drawRoundedRectangle (bx, by, w, h, r, 2.2f); };

        auto place = juce::AffineTransform::scale (facesLeft ? -size : size, size);
        if (drunk) place = place.rotated (std::sin (time * 5.0f) * 0.2f);
        g.addTransform (place.translated (x, y - height));

        const bool air = height > 5.0f;
        const float walk = time * (beat < 0.22f ? 26.0f : 15.0f);
        int i = 0;
        for (float k : { -12.0f, -7.0f, 7.0f, 12.0f })
        {
            line ({ { k, -10 }, { k + (air ? (i < 2 ? -6.0f : 6.0f) : moving ? std::sin (walk + (float) i * 1.6f) * 4.5f : 0.0f), air ? -3.0f : 0.0f } }, colour);
            ++i;
        }
        line ({ { -17, -22 }, { -23, -17 }, { -22 + std::sin (time * (running ? 8.0f : 2.5f)) * 3, -11 } }, colour);
        box (-17, -27, 34, 18, 8); dot (-6, -22, 5, 4, colour); dot (6, -14.0f, 5, 3.4f, colour);

        {
            juce::Graphics::ScopedSaveState save (g);
            if (! running) g.addTransform (juce::AffineTransform::translation (-20, 31).rotated (0.75f + std::sin (time * 3.0f) * 0.05f).translated (22, -25));   // grazing
            line ({ { 17, -36 }, { 15, -42 } }, colour); line ({ { 27, -36 }, { 30, -42 } }, colour);
            box (14, -37, 17, 16, 5);
            const float eye = 2.1f + resonance * 3.0f;
            const bool blink = std::fmod (time, 4.3f) < 0.12f;
            for (float ex : { 19.0f, 27.0f }) { dot (ex, -31, eye, blink ? 0.7f : eye, juce::Colours::white); if (! blink) dot (ex + 0.8f, -31, 1.4f, 1.4f, theme::screen); }
            if (drunk) line ({ { 28, -23 }, { 31, -17 + std::sin (time * 11.0f) * 2 } }, theme::pinkText, 3);
        }
        if (running && drive > 0.3f)
            for (int k = 0; k < 3; ++k)
            {
                const float age = std::fmod (time * 1.4f + (float) k / 3.0f, 1.0f), r = 2 + age * 5 * drive;
                dot (34 + age * 14, -26 - age * 12, r, r, juce::Colours::white.withAlpha ((1 - age) * 0.6f * drive));
            }
    }

    // for the tests
    float x = 0, y = 0, height = 0;
    bool facesLeft = false, drunk = false, running = false;

private:
    static constexpr float size = 1.05f;
    FilterFarmProcessor& proc;
    StepGrid& grid;
    int to = 0, fromStep = 0;
    double lastClock = juce::Time::getMillisecondCounterHiRes();
    float from = 0, time = 0, since = 0, beat = 0.25f, lift = 0, drive = 0, resonance = 0;
    bool wraps = false, leaps = false, moving = false, first = true;
    juce::Rectangle<int> last;
};
