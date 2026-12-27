#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** The display. The held chord stands at the fence as a herd, below it the notes of this round,
    and the pattern lies on the belt, place under place.

    Cows     drag sideways: other order. Click: she sleeps, her turn becomes a rest
    Belt     click or drag: add the chosen food, click the same food again: take it away
    Buckets  click: choose. Drag onto a cow: a treat for two bars. Drag onto the belt: lay it */
class HerdScreen final : public juce::Component, public juce::SettableTooltipClient
{
public:
    static constexpr int width = 880, height = 384;
    static constexpr float beltLeft = 40, slotWidth = 50, rollTop = 202, rollBottom = 282, beltTop = 290, beltBottom = 336, bucketTop = 346, bucketLeft = 24, bucketWidth = 98;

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
    static juce::Point<float> slotCentre (int place)  { return { beltLeft + slotWidth * ((float) place + 0.5f), beltTop + 18 }; }
    static juce::Rectangle<float> bucket (int food);
    static juce::Point<float> bucketCentre (int food) { return bucket (food).getCentre(); }
    static juce::Rectangle<int> chip (int);
    enum Chip { undoChip, holdChip, jamChip, soundChip, clipChip, restartChip, numChips };

    static void drawFood (juce::Graphics&, copycow::Food, juce::Point<float> centre, float size, float alpha = 1.0f);
    /** Everything that lies on one place. */
    static void drawFoods (juce::Graphics&, copycow::Foods, juce::Point<float> centre, float size, float alpha = 1.0f);

    /** A note of the round as the roll shows it. x and length in places of the belt. */
    struct RollNote { float x, length; int pitch, cow; float velocity; bool echo, marble, ghost; };
    const std::vector<RollNote>& notes() const  { return roll; }

private:
    struct Cow
    {
        int note = -1;
        float x = 0, there = 0, mouth = 0, chew = 0, lift = 0, glow = 0, badge = 0, size = 1;
        int octave = 0;
    };
    struct Flight { copycow::Foods foods; juce::Point<float> from; int cow; float life, time; };
    struct Puff   { float x, y, vx, vy, life; juce::Colour colour; };
    struct Bubble { juce::String text; int cow = 0; float life = 0; };

    void play (const LiveView::Step&);
    struct Layer { juce::Image image; juce::String key { "none" }; float scale = 0; };
    void cached (juce::Graphics&, Layer&, const juce::String& key, juce::Rectangle<int>, const std::function<void (juce::Graphics&)>&) const;
    mutable Layer barLayer, bucketLayer;
    void paintBar (juce::Graphics&) const;
    void paintSky (juce::Graphics&) const;
    void updateRoll();
    void paintRoll (juce::Graphics&) const;
    void paintBelt (juce::Graphics&) const;
    void paintBuckets (juce::Graphics&) const;
    void paintCow (juce::Graphics&, int rank) const;
    void paintList (juce::Graphics&) const;
    juce::Point<float> mouthOf (int rank) const;
    float headY (int rank) const;
    int cowAt (juce::Point<float>) const;
    int slotAt (juce::Point<float>) const;
    int bucketAt (juce::Point<float>) const;
    void lay (int place);
    float random (float a, float b)             { return a + dice.nextFloat() * (b - a); }
    void clickList (juce::Point<float>);

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    juce::Random dice;

    std::array<Cow, copycow::maxCows> cows;
    std::vector<int> line;                      // ranks from left to right
    std::array<copycow::Foods, copycow::numSteps> shown {};
    std::array<float, copycow::numSteps> drop {}, eaten {}, flash {};   // seconds to wait or falling; 0..1 eaten; 0..1 lit
    std::array<int, copycow::numSteps> swapped {};              // what WILD put there, -1: nothing
    std::vector<RollNote> roll;
    std::array<copycow::Shake, copycow::numSteps> shaken {};    // what MILK-SHAKE did to the steps of this round
    int64_t number = 0;                                         // of the step that was played last
    float lowest = 55, highest = 79;                            // of the roll, glides
    std::vector<Flight> flights;
    std::vector<Puff> puffs;
    Bubble bubble;
    float time = 0, turning = 0, moodDrunk = 0, moodStoned = 0, moodSpaced = 0, lastStep = 0.125f;
    int current = -1;

    copycow::Food chosen = copycow::apple;
    enum class Drag { none, paint, bucket, cow, clip } drag = Drag::none;
    bool adding = true;
    int grabbed = -1, lastSlot = -1;
    bool moved = false;
    juce::Point<float> hand;

    bool listOpen = false;
    int bank = 0;
    juce::String messageWhat, messageValue;
    float messageLife = 0;
};
