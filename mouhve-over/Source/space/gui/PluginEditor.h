#pragma once
#include "SpectrumDisplay.h"
#include "shared/DuckEditor.h"

class SpaceDuckEditor : public ducks::DuckEditor
{
public:
    explicit SpaceDuckEditor (SpaceDuckProcessor&);

private:
    void update (float seconds) override;

    SpaceDuckProcessor& space;
    spaceduck::SpectrumDisplay display;
    ducks::Meter meter { look, { "SC", "L", "R" } };
    ducks::MotionSwitch motion { state, look };
    float shownReduction = 0.0f;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SpaceDuckEditor)
};
