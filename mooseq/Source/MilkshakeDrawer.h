#pragma once
#include "DeviceParts.h"
#include "PluginProcessor.h"

/** The drawer's display: eight modulators side by side, or all of them as a table. */
class ShakeScreen final : public juce::Component
{
public:
    enum class Page { modulators, table, shapes, targets };
    static constexpr int left = 64, columnWidth = 102, tableLeft = 78;
    static constexpr float headHeight = 24.0f, rowHeight = 17.5f;
    /** Row edges: presets, curve, shape, timing, target, keys */
    static constexpr int rows[] = { 0, 26, 56, 82, 108, 134, 164 };
    static constexpr float fieldWidth = (880.0f - tableLeft) / (float) (copycow::numTargets + 2);

    explicit ShakeScreen (MooseqProcessor&);
    void refresh();
    void paint (juce::Graphics&) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    void mouseDoubleClick (const juce::MouseEvent&) override;
    Page getPage() const { return page; }
    /** Called with the modulator whose MAP key was clicked. */
    std::function<void (int)> onMap;
    /** -1: not mapping. */
    void showMapping (int modulator)   { mapping = modulator; repaint(); }

private:
    void paintModulators (juce::Graphics&) const;
    void paintTable (juce::Graphics&) const;
    void paintChoice (juce::Graphics&) const;
    void show (Page);
    int numChoices() const { return page == Page::shapes ? (int) milkshake::kNumShapes : copycow::numTargets + 2; }
    juce::Rectangle<int> choiceArea (int) const;
    juce::Rectangle<int> nameArea() const;
    void openPresetMenu();
    juce::RangedAudioParameter* field (int modulator, int target, bool create);
    void endDrag();

    ScreenText::Keep typeface;
    MooseqProcessor& processor;
    ModSet mods;
    juce::String name;
    Page page = Page::modulators;
    int mapping = -1, blink = 0;
    int chosen = 0;                         // modulator a choice page belongs to
    std::array<std::array<float, 48>, milkshake::kMods> trace {};
    int tracePosition = 0;
    uint32_t lastBlocks = 0;

    juce::RangedAudioParameter* dragged = nullptr;
    float dragStart = 0;
    bool newField = false;
};

/** 100, 200, 300 or 400 % for one modulator. Drawn here, not part of the picture. */
class RangeSwitch final : public juce::Component, public juce::SettableTooltipClient
{
public:
    explicit RangeSwitch (juce::RangedAudioParameter&);
    void paint (juce::Graphics&) override;
    void mouseDown (const juce::MouseEvent&) override;
    void mouseDrag (const juce::MouseEvent&) override;
    void mouseUp (const juce::MouseEvent&) override;
    static constexpr float first = 9, pitch = 11;

private:
    void slide (float x);
    juce::RangedAudioParameter& parameter;
    juce::Image numbers;
    int position = 0;
    juce::ParameterAttachment attachment;
};

/** MILK-SHAKE: folds out below the device. Coordinates as in design/layout_shake.json */
class MilkshakeDrawer final : public juce::Component
{
public:
    static constexpr int width = 960, height = 376;

    explicit MilkshakeDrawer (MooseqProcessor&);
    void paint (juce::Graphics& g) override;
    void resized() override;
    void refresh (bool jump);
    void showLook (int);

    ShakeScreen screen;
    static juce::Point<int> rateCentre (int m)  { return { 130 + 102 * m, 311 }; }
    static juce::Point<int> depthCentre (int m) { return { 173 + 102 * m, 304 }; }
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
