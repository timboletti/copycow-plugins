// MILK-SHAKE: the drawer below the instrument. All measures and pictures of the drawer are in namespace milk,
// so a new design only has to touch these numbers and the pictures (Resources/milk_*.jpg).
#pragma once
#include "Controls.h"

namespace milk
{
constexpr int W = panel::W, H = 376, Gap = 8;                       // the drawer and its distance to the instrument
constexpr int ScreenX = 40, ScreenY = 76, ScreenW = 1360, ScreenH = 164;
constexpr float HeadW = 64, ColW = (ScreenW - HeadW) / 8.0f;        // heading column, one column per modulator
constexpr float FirstX = ScreenX + HeadW + ColW / 2;                // centre of the first plate
constexpr float RateX = -30, RateY = 311, RateR = 15.5f, DepthX = 32, DepthY = 304, DepthR = 22.5f;
constexpr float LedX = -60, LedY = 280, LedR = 6, NumberX = -44, NumberY = 280, LabelY = 342, LabelSize = 15;
constexpr float RandomX = 1266, ClearX = 1376, ButtonY = 34, ButtonR = 17;
constexpr float TitleX = 40, TitleY = 14, TitleH = 22, SubY = 45, SubSize = 17;
constexpr float Row[6] = { 0, 34, 66, 98, 130, 164 };               // MOD, SHAPE, TIMING, TARGET, GRID
constexpr float GridHead = 24, GridRow = 17.5f, GridNames = 78, GridCol = (ScreenW - GridNames) / (float) zap::kTargets;
constexpr float OnX = 6, OnW = 36, MapX = 46, MapW = 40, MoreX = 94, KeyH = 24; // the keys below each target
inline float column (int m) { return FirstX + ColW * (float) m; }
}

class Milkshake : public juce::Component
{
public:
    explicit Milkshake (UiContext&);
    ~Milkshake() override;
    void paint (juce::Graphics&) override;
    void tick (const zap::State&); // 30 times a second while open
    void showGrid (bool);
    void setCasing (const theme::Fade&);
private:
    struct Knob; struct Button; struct Lamp; struct Display;
    theme::Fade fade; UiContext& ctx; std::unique_ptr<Display> display; std::unique_ptr<Knob> rate[zap::kMods], depth[zap::kMods]; std::unique_ptr<Button> random, clear; std::unique_ptr<Lamp> lamp[zap::kMods];
};

// Glowing arcs on the instrument's knobs, from the setting to where MILK-SHAKE has moved it.
class ModArcs : public juce::Component
{
public:
    explicit ModArcs (UiContext&);
    void paint (juce::Graphics&) override;
    void tick (const zap::State&, int shownChannel);
private:
    juce::Rectangle<int> area (int t) const;
    UiContext& ctx; const panel::Item* item[zap::kOwnTargets] {}; float from[zap::kOwnTargets] {}, to[zap::kOwnTargets] {}; bool on[zap::kOwnTargets] {};
};

// MAP: while a modulator picks its targets, this lies over everything and takes the clicks. Possible targets keep their light and get a ring.
class MapLayer : public juce::Component
{
public:
    MapLayer (UiContext&, std::function<void (int)> showChannel);
    void start (int mod, int shownChannel);
    void setShown (int channel) { if (shown != channel) { shown = channel; repaint(); } }
    void tick (const zap::State& s) { if (isVisible()) { state = s; repaint(); } }
    juce::Point<float> centre (int target) const; float radius (int target) const; bool reachable (int target) const;
    void paint (juce::Graphics&) override;
    bool hitTest (int x, int y) override;
    void mouseMove (const juce::MouseEvent&) override;
    void mouseExit (const juce::MouseEvent&) override { over = -1; repaint(); }
    void mouseDown (const juce::MouseEvent&) override;
    bool keyPressed (const juce::KeyPress&) override;
private:
    int targetAt (juce::Point<float>) const; int channelAt (juce::Point<float>) const;
    UiContext& ctx; std::function<void (int)> showChannel; const panel::Item* item[zap::kOwnTargets] {}; zap::State state; int shown = 0, over = -1;
};
