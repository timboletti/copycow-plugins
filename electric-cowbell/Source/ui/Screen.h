// The screen: presets, waveforms, values, setup fields, randomizer and the preset browser.
#pragma once
#include "Controls.h"

struct BellPose;
class Screen : public juce::Component, private juce::Timer
{
public:
    static constexpr int X = 40, Y = 130, Width = 1130, Height = 232;
    Screen (UiContext&, std::function<void()> askSave, std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText, std::function<void (bool)> lockMode);
    ~Screen() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    void sync();                       // presets, locks, randomizer settings
    void tick (const zap::State&, int extChannel);
    void touch (int index) { touched = index; repaint (460, 6, 268, 28); }
    void hit (int channel);            // starts the dot that rides along the waveform
    void typeValue (int index);
    void showBrowser (bool);
    void setLockButton (bool);
    std::vector<std::unique_ptr<ParamCell>> fields;
private:
    struct Browser; struct Button : juce::TextButton { Button() { setWantsKeyboardFocus (false); } };
    void add (juce::TextButton&, const juce::String&, juce::Rectangle<int>, const juce::String& tip, std::function<void()>);
    void stepPreset (int);
    void updateWaves (const zap::State&);
    void timerCallback() override;
    struct BellPose bellPose (int channel) const; float bellTime (int channel) const { return 0.7f + (float) length[channel] * 1.1f; } double rungAt[2] { -1, -1 }; float bellFrom[2] {};
    float playPosition (int channel) const; // 0..1 along the picture, < 0: not playing
    UiContext& ctx; ZapProcessor& proc; std::function<void (bool)> onLockMode;
    Button bPrev, bPreset, bNext, bStyle[4], bGroup[8], bLock, bUndo, bSave;
    juce::ComboBox characterBox; juce::Slider amount; std::unique_ptr<juce::TextEditor> typing;
    std::unique_ptr<Browser> browser;
    zap::State shown; bool first = true; int ext = 0, touched = 0; bool lockOn = false; juce::uint32 lastWave = 0; bool waveDirty = true;
    static constexpr int Cols = 344; std::vector<std::pair<float, float>> wave[2]; double hitAt[2] { -1, -1 }; float length[2] { 1, 1 }; // seconds shown
};
