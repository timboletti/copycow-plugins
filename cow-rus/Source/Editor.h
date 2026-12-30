#pragma once
#include "CowUi.h"
#include "Processor.h"
#include "updatelamp.h"

class RusEditor : public cowui::CowEditor
{
public:
    explicit RusEditor (RusProcessor&);
    ~RusEditor() override;
private:
    struct Stage; struct Meter;
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    void mode (const char* id, const char* name, const char* what);
    RusProcessor& rusProc; std::unique_ptr<Meter> meter;
public:
    copycow::Hood hood;
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
