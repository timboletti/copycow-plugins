// The two screens, one per channel, as one component with a gap: waveforms, bells, values, setup fields and the preset browser.
#pragma once
#include "Controls.h"

struct BellPose;
class Screen : public juce::Component, private juce::Timer
{
public:
    static constexpr int X = panel::ScreenX[0], Y = panel::ScreenY, Half = panel::ScreenW, Second = panel::ScreenX[1] - X, Width = Second + Half, Height = panel::ScreenH;
    Screen (UiContext&, std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText);
    ~Screen() override;
    void paint (juce::Graphics&) override;
    void paintOverChildren (juce::Graphics&) override;
    bool hitTest (int x, int) override { return x < Half || x >= Second; }
    void sync();                       // preset name and browser
    void tick (const zap::State&);
    void touch (int index);            // the control under the hand: its value stands above the bell of its channel
    void level (int channel, float left, float right) { bars[channel].push (left, right); }
    void hit (int channel);            // starts the dot that rides along the waveform
    void typeValue (int index);
    void showBrowser (bool); bool browsing() const; void browse (int dx, int dy, bool wholeGroup); std::function<void (bool open)> onKeys; // the preset list and the arrow keys
    std::vector<std::unique_ptr<ParamCell>> fields;
private:
    struct Browser; struct Button : juce::TextButton { Button() { setWantsKeyboardFocus (false); } };
    void add (juce::TextButton&, const juce::String&, juce::Rectangle<int>, const juce::String& tip, std::function<void()>);
    void stepPreset (int);
    void updateWaves (const zap::State&);
    void timerCallback() override;
    juce::Rectangle<int> valueArea (int channel) const { return { channel * Second + 360, 6, Half - 362, 26 }; }
    struct BellPose bellPose (int channel) const; float bellTime (int channel) const { return 0.7f + (float) length[channel] * 1.1f; } double rungAt[2] { -1, -1 }; float bellFrom[2] {};
    float playPosition (int channel) const; // 0..1 along the picture, < 0: not playing
    UiContext& ctx; ZapProcessor& proc;
    Button bPrev, bPreset, bNext; struct Bells; std::unique_ptr<Bells> bells; LevelBars bars[2] { LevelBars (0), LevelBars (1) }; struct Turns; std::unique_ptr<Turns> turns; std::unique_ptr<juce::TextEditor> typing;
    std::unique_ptr<Browser> browser;
    zap::State shown; bool first = true; int touched[2] { zap::chParam (0, zap::pTune), zap::chParam (1, zap::pTune) }; juce::uint32 lastWave = 0; bool waveDirty = true;
    static constexpr int WaveX = 12, WaveW = 420, WaveY = 36, WaveH = 104, BellX = 444, BellW = 152, BellH = 138;
    std::vector<std::pair<float, float>> wave[2]; double hitAt[2] { -1, -1 }; float length[2] { 1, 1 }; // seconds shown
};
