#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** The drawer's display: one row per modulator, next to its knobs, or all of them as a table. */
class ShakeScreen final : public juce::Component, public juce::TooltipClient
{
public:
    static constexpr int width = 230, height = 777;
    static constexpr float head = 28, pitch = 93, tableLeft = 74, column = (width - tableLeft - 3) / 8, choice = 38;
    static constexpr float curveLeft = 28, curveRight = 160, middle = 36, amp = 28, lower = 69;   // of a row

    explicit ShakeScreen (MooseqProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    juce::String getTooltip() override;
    juce::String tipAt (juce::Point<float>) const;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;

    enum class Page { modulators, table, shapes, targets, times };
    Page getPage() const                        { return page; }
    /** Called with the modulator whose MAP key was clicked. */
    std::function<void (int)> onMap;
    void showMapping (int modulator)            { mapping = modulator; repaint(); }
    static float rowY (int m)                   { return head + pitch * (float) m; }
    static juce::Rectangle<float> clearKey (int m) { return { 78, rowY (m) + 72, 17, 18 }; }
    static float targetHeight()                 { return (height - head - 5) / (float) copycow::allTargets; }

private:
    void paintModulators (juce::Graphics&, const ModSet&) const;
    void paintTable (juce::Graphics&, const ModSet&) const;
    void paintChoice (juce::Graphics&, const ModSet&) const;
    int numChoices() const                      { return page == Page::shapes ? (int) milkshake::kNumShapes : page == Page::targets ? (int) copycow::allTargets : milkshake::kNumNotes; }
    static int choiceAt (juce::Point<float>);
    void openPresetMenu();
    void open (Page p, int modulator)           { page = p; chosen = modulator; repaint(); }

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    Page page = Page::modulators, back = Page::modulators;
    int mapping = -1, chosen = 0;
    static constexpr int points = 96;
    std::array<std::array<float, points>, milkshake::kMods> trace {}, wave {};
    int tracePosition = 0, nap = 0;

    juce::RangedAudioParameter* dragged = nullptr;
    float dragStart = 0;
    bool moved = false;
};

/** 100, 200, 300 or 400 % for one modulator. Drawn here, not part of the picture. */
class RangeSwitch final : public juce::Component, public juce::SettableTooltipClient, public copycow::ArrowTarget
{
public:
    explicit RangeSwitch (juce::RangedAudioParameter&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    static constexpr float bottom = 46, notch = 11;
    void arrow (int direction, bool fine) override          { parameter.setValueNotifyingHost (copycow::ArrowKeys::next (parameter, direction, fine)); }
    juce::RangedAudioParameter* arrowParameter() override   { return &parameter; }

private:
    void slide (float y);
    juce::Image numbers;
    int position = 0;
    juce::RangedAudioParameter& parameter;
    juce::ParameterAttachment attachment;
};

/** MILK-SHAKE: folds out to the right. Coordinates as in design/layout_shake.json */
class MilkshakeDrawer final : public juce::Component
{
public:
    static constexpr int width = 424, height = 926;

    explicit MilkshakeDrawer (MooseqProcessor&);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void refresh (bool jump);
    void showLook (int);

    ShakeScreen screen;
    static int rowTop (int m)                   { return 102 + 93 * m; }
    static juce::Point<int> rateCentre (int m)  { return { 295, rowTop (m) + 50 }; }
    static juce::Point<int> depthCentre (int m) { return { 349, rowTop (m) + 40 }; }
    static constexpr float rateRadius = 15.5f, depthRadius = 22.5f;

private:
    MooseqProcessor& processor;
    juce::Image housing;
    std::array<std::unique_ptr<DeviceKnob>, milkshake::kMods> rates, depths;
    std::array<std::unique_ptr<DeviceLed>, milkshake::kMods> leds;
    std::array<std::unique_ptr<RangeSwitch>, milkshake::kMods> ranges;
    std::array<std::unique_ptr<juce::AudioProcessorValueTreeState::SliderAttachment>, 2 * milkshake::kMods> attachments;
    DeviceButton random, clear;
};
