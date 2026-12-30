#pragma once
#include "CurveDisplay.h"
#include "shared/DuckEditor.h"

class TimeDuckEditor : public ducks::DuckEditor
{
public:
    explicit TimeDuckEditor (TimeDuckProcessor&);

private:
    void update (float seconds) override;

    TimeDuckProcessor& time;
    timeduck::ShapeTabs tabs;
    timeduck::CurveDisplay display;
    timeduck::RangeDisplay range;
    timeduck::ViewSwitch view;
    timeduck::MotionSwitch motion;
    bool shownCuts = false, viewReady = false;
    juce::Random random;
    float shownDrop = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimeDuckEditor)
};
