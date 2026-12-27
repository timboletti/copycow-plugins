#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** The display. The held chord stands at the fence as a herd, the pattern lies on the belt.

    Cows     drag sideways: other order. Click: she sleeps, her turn becomes a rest
    Belt     click or drag: lay the chosen food, click the same food again: take it away
    Buckets  click: choose. Drag onto a cow: a treat for two bars. Drag onto the belt: lay it */
class HerdScreen final : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int width = 880, height = 300;
    static constexpr float beltLeft = 40, slotWidth = 50, beltTop = 204, beltBottom = 250, bucketTop = 262, bucketLeft = 24, bucketWidth = 104;

    explicit HerdScreen (MooseqProcessor&);
    /** Called by the editor's timer. */
    void tick (float seconds);
    /** A knob or switch tells what it does now. */
    void message (const juce::String& what, const juce::String& value);
    void closeList()                            { listOpen = false; repaint(); }

    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;

    copycow::Food brush() const                 { return chosen; }
    /** Where the cow at a place of the herd stands. */
    static float cowX (int place, int herdSize);
    static juce::Point<float> slotCentre (int place)  { return { beltLeft + slotWidth * ((float) place + 0.5f), 222 }; }
    static juce::Point<float> bucketCentre (int food) { return { bucketLeft + bucketWidth * ((float) ((food + 7) % 8) + 0.5f), 281 }; }
    static juce::Rectangle<int> chip (int);
    enum Chip { undoChip, holdChip, jamChip, soundChip, clipChip, numChips };

    static void drawFood (juce::Graphics&, copycow::Food, juce::Point<float> centre, float size, float alpha = 1.0f);

private:
    struct Cow
    {
        int note = -1;
        float x = 0, there = 0, mouth = 0, chew = 0, lift = 0, glow = 0, badge = 0, size = 1;
        int octave = 0;
    };
    struct Flight { copycow::Food food; juce::Point<float> from; int cow; float life, time; };
    struct Puff   { float x, y, vx, vy, life; juce::Colour colour; };
    struct Bubble { juce::String text; int cow = 0; float life = 0; };

    void play (const LiveView::Step&);
    struct Layer { juce::Image image; juce::String key { "none" }; float scale = 0; };
    void cached (juce::Graphics&, Layer&, const juce::String& key, juce::Rectangle<int>, const std::function<void (juce::Graphics&)>&) const;
    mutable Layer barLayer, bucketLayer;
    void paintBar (juce::Graphics&) const;
    void paintSky (juce::Graphics&) const;
    void paintBelt (juce::Graphics&) const;
    void paintBuckets (juce::Graphics&) const;
    void paintCow (juce::Graphics&, int rank) const;
    void paintList (juce::Graphics&) const;
    juce::Point<float> mouthOf (int rank) const;
    float headY (int rank) const;
    int cowAt (juce::Point<float>) const;
    int slotAt (juce::Point<float>) const;
    int bucketAt (juce::Point<float>) const;
    float random (float a, float b)             { return a + dice.nextFloat() * (b - a); }
    void clickList (juce::Point<float>);

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    juce::Random dice;

    std::array<Cow, copycow::maxCows> cows;
    std::vector<int> line;                      // ranks from left to right
    std::array<copycow::Food, copycow::numSteps> shown {};
    std::array<float, copycow::numSteps> drop {}, eaten {}, flash {};   // seconds to wait or falling; 0..1 eaten; 0..1 lit
    std::array<copycow::Food, copycow::numSteps> swapped {};
    std::vector<Flight> flights;
    std::vector<Puff> puffs;
    Bubble bubble;
    float time = 0, turning = 0, moodDrunk = 0, moodStoned = 0, moodSpaced = 0, lastStep = 0.125f;
    int current = -1;

    copycow::Food chosen = copycow::apple;
    enum class Drag { none, paint, bucket, cow, clip } drag = Drag::none;
    copycow::Food painting = copycow::hay;
    int grabbed = -1, lastSlot = -1;
    bool moved = false;
    juce::Point<float> hand;

    bool listOpen = false;
    int bank = 0;
    juce::String messageWhat, messageValue;
    float messageLife = 0;
};
