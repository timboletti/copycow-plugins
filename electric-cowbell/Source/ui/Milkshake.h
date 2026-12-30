// MILK-SHAKE: the drawer to the right of the instrument, one row per modulator. Measures from the design kit and design/layout.py.
#pragma once
#include "Controls.h"

namespace milk
{
constexpr int W = panel::DrawerW, H = panel::H, Gap = 6;
constexpr float Top = panel::DrawerTop, Pitch = panel::DrawerPitch;       // rows
constexpr int ScreenX = 24, ScreenY = 74, ScreenW = 230, ScreenH = (int) (Pitch * 8) + 32;
constexpr float RateX = 295, RateY = 40, RateR = 14.5f, DepthX = 349, DepthY = 31, DepthR = 20.5f, LedX = 290, LedY = 15, LedR = 5.5f, LabelY = 61, NumberX = 306, RangeX = 376;
constexpr float RandomX = 158, ClearX = 356, ButtonY = panel::DrawerButtonY, ButtonR = 17;
inline float row (int m) { return Top + Pitch * (float) m; }
}

class Milkshake : public juce::Component
{
public:
    explicit Milkshake (UiContext&);
    ~Milkshake() override;
    void paint (juce::Graphics&) override;
    void tick (const zap::State&); // 30 times a second while open
    void showGrid (bool); void showPick (int modulator, int kind); // for the pictures: 0 shapes, 1 targets, 2 times
    void setCasing (const theme::Fade&);
private:
    struct Knob; struct Range; struct Button; struct Lamp; struct Display;
    theme::Fade fade; UiContext& ctx; std::unique_ptr<Display> display; std::unique_ptr<Knob> rate[zap::kMods], depth[zap::kMods]; std::unique_ptr<Button> random, clear; std::unique_ptr<Lamp> lamp[zap::kMods]; std::unique_ptr<Range> range[zap::kMods];
};

// Glowing arcs on the instrument's knobs, from the setting to where MILK-SHAKE has moved it.
class ModArcs : public juce::Component
{
public:
    explicit ModArcs (UiContext&);
    void paint (juce::Graphics&) override;
    void tick (const zap::State&);
private:
    juce::Rectangle<int> area (int t) const;
    UiContext& ctx; const panel::Item* item[zap::kOwnTargets] {}; float from[zap::kOwnTargets] {}, to[zap::kOwnTargets] {}; bool on[zap::kOwnTargets] {};
};

// MAP: while a modulator picks its targets, this lies over everything and takes the clicks. Possible targets keep their light and get a ring.
class MapLayer : public juce::Component
{
public:
    explicit MapLayer (UiContext&);
    void start();
    void tick (const zap::State& s) { if (isVisible()) { state = s; repaint(); } }
    juce::Point<float> centre (int target) const; float radius (int target) const; juce::Rectangle<float> clearArea() const;
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    int targetAt (juce::Point<float>) const; bool onClear (juce::Point<float>) const; bool overClear = false;
    UiContext& ctx; const panel::Item* item[zap::kOwnTargets] {}; zap::State state; int over = -1;
};
