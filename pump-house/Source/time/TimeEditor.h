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
    ducks::MotionSwitch motion { state, look };
    bool shownCuts = false, viewReady = false;
    juce::Random random;
    ducks::Meter meter { look, { "L", "R" } };
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TimeDuckEditor)
};
