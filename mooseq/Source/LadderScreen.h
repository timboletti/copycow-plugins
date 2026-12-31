#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** The display. The held chord is a ladder with one rung per note and octave, and the figure climbs on it as a line.

    Figures  click: for the chosen part. Hold: only as long as the button is down
    Parts    one to four bars, each whole, in halves or in quarters. Click one, then choose its figure
    Cows     one per note. Click: she sleeps, her turn becomes a rest. Drag up or down: other order
    Ladder   drag: draw the melody. Press and hold: the last steps again and again
    Steps    click or drag to choose some, then feed them from the row below. Food can be dragged, too */
class LadderScreen final : public juce::Component, public juce::TooltipClient
{
public:
    static constexpr int width = 880, height = 384;
    static constexpr float left = 184, step = 43, top = 130, bottom = 280;       // the ladder
    static constexpr float stepsTop = 292, stepsHeight = 46, foodTop = 346, tileWidth = 72;

    explicit LadderScreen (MooseqProcessor&);
    /** Called by the editor's timer. */
    void tick (float seconds);
    /** A knob or switch tells what it does now. */
    void message (const juce::String& what, const juce::String& value);
    void closeList()                            { listOpen = false; popover = false; repaint(); }

    void paint (juce::Graphics&) override;
    juce::String getTooltip() override;
    juce::String tipAt (juce::Point<float>) const;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { turn = -1; }

    /** The part that ARP and the figures belong to. */
    int part() const                            { return juce::jmin (chosenPart, processor.numParts() - 1); }
    void choosePart (int);
    void chooseFigure (int figure);
    bool showsCows() const                      { return cowsOn; }
    void showCows (bool on)                     { cowsOn = on; repaint(); }
    /** Called after a click on COWS. */
    std::function<void (bool)> onCows;
    uint32_t picked() const                     { return pick; }

    // Where things are
    enum Chip { holdChip, jamChip, soundChip, clipChip, restartChip, numChips };
    static juce::Rectangle<int> chip (int);
    static juce::Rectangle<float> turnKey (int forward);
    static juce::Rectangle<float> tile (int index)    { return { 8 + tileWidth * (float) index, 39, tileWidth - 4, 38 }; }
    static juce::Rectangle<float> barKey (int bars)   { return { 44 + 27 * (float) (bars - 1), 86, 24, 26 }; }
    static juce::Rectangle<float> splitKey (int i)    { return { 774 + 33 * (float) i, 86, 30, 26 }; }
    juce::Rectangle<float> partKey (int) const;
    static juce::Rectangle<float> stepKey (int i)     { return { left + step * (float) i + 2, stepsTop, step - 4, stepsHeight }; }
    static juce::Rectangle<float> foodKey (int food);
    static juce::Rectangle<float> cowsKey()           { return { 8, 300, 84, 34 }; }
    static juce::Rectangle<float> wayKey (bool high, int way);
    float cowY (int place) const;
    float rungY (float rung) const;

    static void drawFood (juce::Graphics&, copycow::Food, juce::Point<float> centre, float size, float alpha = 1.0f);

    /** A note of the round as it is drawn. x and length in steps. */
    struct Note { float x, length; int rung, cow, pitch; bool loud, echo, marble; };
    struct Event { int place = 0; float x = 0, middle = 0, length = 0; int64_t pass = 0; bool drawn = false, anchor = false; std::vector<Note> notes; };
    const std::vector<Event>& events() const    { return shown; }

private:
    struct Layer { juce::Image image; juce::String key { "none" }; float scale = 0; };
    void cached (juce::Graphics&, Layer&, const juce::String& key, juce::Rectangle<int>, const std::function<void (juce::Graphics&)>&) const;
    mutable Layer barLayer, tileLayer, foodLayer;
    juce::String barState() const, tileState() const, foodState() const;
    void repaintWhatMoves();
    juce::String seenBar, seenTiles, seenFood;
    int nap = 0;

    void paintBar (juce::Graphics&) const;
    void paintTiles (juce::Graphics&) const;
    void paintParts (juce::Graphics&) const;
    void paintLadder (juce::Graphics&) const;
    void paintHerd (juce::Graphics&) const;
    void paintSteps (juce::Graphics&) const;
    void paintFood (juce::Graphics&) const;
    void paintWays (juce::Graphics&) const;
    void paintList (juce::Graphics&) const;
    void drawFigure (juce::Graphics&, int figure, float x, float y, juce::Colour, float squeeze = 1.0f) const;
    void drawIcon (juce::Graphics&, copycow::Food, juce::Point<float>, float size) const;
    void drawIcons (juce::Graphics&, copycow::Foods, juce::Point<float>, float size) const;
    void drawCow (juce::Graphics&, juce::Point<float>, float size, juce::Colour, bool sings, bool asleep, bool horns) const;
    juce::Point<float> lineAt (float x) const;
    float stepX (float s) const                 { return left + step * s; }

    copycow::Herd readHerd() const;
    void update (float seconds);
    void play (const LiveView::Step&);
    void clickBar (juce::Point<float>);
    void clickList (juce::Point<float>);
    int turnAt (juce::Point<float>) const;
    void drawTurn (juce::Graphics&, int forward, bool hover, bool can) const;
    int stepAt (juce::Point<float>, float from, float to) const;
    int cowAt (juce::Point<float>) const;
    void feed (copycow::Food, bool onlyAdd);
    void beginDrawing();
    void drawTo (juce::Point<float>);
    void makeDrawn (int part);
    int currentBar() const;
    juce::String partName (int) const;

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    std::vector<Event> shown;
    std::vector<int> line;                      // who stands where
    std::array<float, copycow::maxCows> sings {};
    std::array<copycow::Shake, copycow::numSteps> shaken {};
    int64_t number = 0;                         // of the step that plays
    int current = -1;                           // its place, or -1
    float position = 0, lastStep = 0.125f, low = 0, high = 5, lowTo = 0, highTo = 5;
    int herdSize = 0;

    int chosenPart = 0;
    uint32_t pick = 1;                          // steps to feed, one bit each
    bool cowsOn = true, popover = false, listOpen = false;
    int bank = 0;
    int turn = -1;                              // UNDO or REDO under the mouse

    enum class Drag { none, figure, ladder, drawing, stutter, steps, food, cow, clip };
    Drag drag = Drag::none;
    juce::Point<float> hand, down, drawnAt;
    juce::uint32 downTime = 0;
    int grabbed = -1, dropAt = -1;
    bool moved = false;
    int lastTap = -1;
    juce::uint32 lastTapTime = 0;
    float held = 0;                             // seconds the ladder has been pressed

    juce::String messageWhat, messageValue;
    float messageLife = 0;
};
