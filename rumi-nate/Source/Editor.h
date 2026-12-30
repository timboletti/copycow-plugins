#pragma once
#include "CowUi.h"
#include "Processor.h"

class RumiEditor : public cowui::CowEditor
{
public:
    explicit RumiEditor (RumiProcessor&);
    ~RumiEditor() override;
    struct Xray; struct Meter; struct Selector;
    void hold(); void turn (bool forward);                                    // UNDO und REDO
    static constexpr int kPlain = rumi::kKnobs + 3 + rumi::kRooms; float plain[kPlain] {}; bool want[kPlain] {}; juce::Point<float> probe { -1, -1 };   // probe: Mausort fuer die Tests
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override; bool tipping() const;
    juce::String knobText (int) const override;
    void tickPanel() override;
    RumiProcessor& rumiProc; Xray* xray = nullptr; float led[11] {}; std::unique_ptr<Meter> meter; std::unique_ptr<Selector> selector;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
