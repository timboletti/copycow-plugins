#include "TimeEditor.h"
#include <BinaryData.h>

using namespace timeduck;

TimeDuckEditor::TimeDuckEditor (TimeDuckProcessor& p)
    : DuckEditor (p, p.state, p.presets,
                  {
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::pump_metal_off_jpg, BinaryData::pump_metal_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::pump_metal_on_png, BinaryData::pump_metal_on_pngSize) },
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::pump_wood_off_jpg, BinaryData::pump_wood_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::pump_wood_on_png, BinaryData::pump_wood_on_pngSize) },
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::pump_fur_off_jpg, BinaryData::pump_fur_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::pump_fur_on_png, BinaryData::pump_fur_on_pngSize) } },
                  { 840, row2 }),
      time (p), tabs (*p.state.getParameter (ids::shape), look), display (p, look), range (p, look), view (range, look)
{
    tabs.setBounds (0, headerHeight + 1, 880, 23);
    display.setBounds (0, headerHeight + 24, 616, readoutTop - headerHeight - 24);
    range.setBounds (628, headerHeight + 24, 252, readoutTop - headerHeight - 24);
    getScreen().addAndMakeVisible (tabs);
    getScreen().addAndMakeVisible (display);
    getScreen().addAndMakeVisible (range);
    tabs.setTooltip ("Starting shape. Editing the curve turns it into Custom");
    display.setTooltip ("Drag points. Drag a line up or down to bend it. Double-click adds or removes a point. Hold Shift to move without snapping");

    view.setBounds (724, 228, 144, 21);
    view.setTooltip ("Shows the pump, or the frequency range with its yellow handles");
    getScreen().addAndMakeVisible (view);

    // Length und Speed teilen sich den Regler RATE: Notenwerte in Sync, Hertz in Free
    addKnob (ids::amount, "Amount", "How far the volume drops at the lowest point. 100 % is silence", { 120, row1 }, large, 0, 0);
    addKnob (ids::division, "Rate", "Length of one cycle. D is dotted, T is triplet", { 408, row1 }, large, 1, 0);
    addKnob (ids::rate, "Rate", "Cycles per second", { 408, row1 }, large, 1, 0);
    addToggle (ids::sync, "Timing", "Sync follows the song position and tempo. Free runs at its own speed", { 552, row1 }, 1);
    addKnob (ids::phase, "Phase", "Moves the curve within the beat. 50 % puts the dip on the offbeat", { 696, row1 }, medium, 2, 0);
    addKnob (ids::skew, "Skew", "Pushes the curve towards the start or the end of the cycle", { 264, row1 }, large, 3, 0);
    addKnob (ids::smooth, "Smooth", "Rounds off hard edges. Raise it if you hear clicks", { 840, row1 }, medium, 4, 0);
    addKnob (ids::lowCut, "Low Cut", "No ducking below this frequency", { 120, row2 }, medium, 0, 1);
    addKnob (ids::highCut, "High Cut", "No ducking above this frequency", { 264, row2 }, medium, 1, 1);
    addKnob (ids::output, "Output", "Output level", { 408, row2 }, small, 2, 1);
    addPushButton ("Random", "Rolls a new rhythm with a new name. Output and Sync stay as they are", { 696, row2 }, [this] { time.randomise (random); });
    update (0.0f);
}

void TimeDuckEditor::update (float seconds)
{
    tabs.update();
    display.update();
    range.update (seconds);
    if (const auto cuts = range.showsSpectrum(); cuts != shownCuts || ! viewReady)      // auch nach dem Laden eines Projekts
    {
        shownCuts = cuts; viewReady = true; view.repaint();
        range.setTooltip (cuts ? "Which frequencies duck. Drag the yellow handles, or use Low Cut and High Cut" : "The milk shows how much volume gets through");
    }
    auto& d = time.getDisplay();
    const auto gain = d.gain.load();
    const auto db = juce::Decibels::gainToDecibels (gain, -60.0f);
    setReduction (db > -0.05f ? juce::String ("0.0 dB") : db <= -59.9f ? juce::String ("SILENT") : juce::String (db, 1) + " dB");

    // Die Reihe zeigt, wie weit die Lautstärke gerade abgesenkt ist
    shownDrop = juce::jmax (1.0f - gain, shownDrop - 6.0f * seconds);
    for (int i = 0; i < numLeds; ++i) setLed (i, shownDrop * (float) numLeds - (float) i);

    const auto sync = state.getRawParameterValue (ids::sync)->load() > 0.5f;
    setKnobVisible (ids::division, sync);
    setKnobVisible (ids::rate, ! sync);
}
