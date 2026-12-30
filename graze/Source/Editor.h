#pragma once
#include <map>
#include "Processor.h"
#include "arrowkeys.h"
#include "hood.h"
#include "updatelamp.h"

// Alle Masse bei 100 %: Geraet 1120 x 890
class GrazeEditor : public juce::AudioProcessorEditor, public juce::DragAndDropContainer, private juce::Timer
{
public:
    explicit GrazeEditor (GrazeProcessor&);
    ~GrazeEditor() override;
    void resized() override;
    void paint (juce::Graphics& g) override { g.fillAll (juce::Colour (0xff1d1e20)); }

private:
    friend struct GrazeTest;
    struct Knob;
    struct Fader;
    struct Press;
    struct Screen;
    struct Device;
    struct Meter;
    struct Drawer;
    struct MapLayer;

    void timerCallback() override;
    void setLook (int);
    void setCows (bool);                        // Kuh im Display an oder aus
    void stepSize (int direction);
    void applySize();
    void toggleDrawer();
    void setMapping (int slot);                 // MAP: Ziel per Klick zuweisen, -1 = aus
    void assign (int target, bool add);
    void clearSlot (int slot);                  // nur diesen Modulator leeren
    bool keyPressed (const juce::KeyPress&) override;
    int mapping = -1, closedSize = 0, autoSize = 0;
    void say (const juce::String&, const juce::String&);

    GrazeProcessor& proc;
    std::unique_ptr<Device> device;
    std::unique_ptr<Drawer> drawer;
    std::unique_ptr<MapLayer> mapLayer;
    juce::TooltipWindow tooltips { this, 700 };
    float glow[graze::kLanes] {}, pulse = 0.85f;
    copycow::ArrowKeys arrows;
    copycow::Hood hood;                         // Platine unter der Plakette
    copycow::UpdateLamp updates;                // muss das letzte Member bleiben

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (GrazeEditor)
};
