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
                  { 840, row2 }, p.hood, p.history),
      time (p), tabs (*p.state.getParameter (ids::shape), look), display (p, look), range (p, look), view (range, look)
{
    tabs.setBounds (0, headerHeight + 1, 880, 23);
    display.setBounds (0, headerHeight + 24, 588, readoutTop - headerHeight - 24);
    range.setBounds (596, headerHeight + 24, 222, readoutTop - headerHeight - 24);
    meter.setBounds (830, headerHeight + 7, 38, readoutTop - headerHeight - 9);
    meter.setTooltip ("Level of the left and right output. Pink is what gets ducked away right now. Yellow is close to the limit");
    getScreen().addAndMakeVisible (meter);
    getScreen().addAndMakeVisible (tabs);
    getScreen().addAndMakeVisible (display);
    getScreen().addAndMakeVisible (range);
    display.setTooltip ("Drag points. Drag a line up or down to bend it. Double-click adds or removes a point. Hold Shift to move without snapping");

    view.setBounds (724, 228, 144, 21);
    view.setTooltip ("Shows the pump, or the frequency range with its yellow handles");
    getScreen().addAndMakeVisible (view);
    motion.setBounds (746, 32, 72, 21);
    motion.setTooltip ("Stops the pump handle and the splashing. The milk level and the curve keep going. The sound stays the same");
    getScreen().addAndMakeVisible (motion);

    // Length und Speed teilen sich den Regler RATE: Notenwerte in Sync, Hertz in Free
    addKnob (ids::amount, "Amount", "How far the volume drops. 50 % is clearly quieter, 80 % nearly gone, 100 % is silence. 0 is off", { 120, row1 }, large, 0, 0);
    addKnob (ids::division, "Rate", "How long one pump lasts, in time with the song. Right is faster. D is dotted, T is triplet", { 408, row1 }, large, 1, 0);
    addKnob (ids::rate, "Rate", "How fast it pumps, in cycles per second. Right is faster. The song tempo does not matter here", { 408, row1 }, large, 1, 0);
    addToggle (ids::sync, "Timing", "SYNC: locked to the song. FREE: runs at its own speed, set with RATE", { 552, row1 }, 1);
    addKnob (ids::phase, "Phase", "Slides the pump within the cycle. At 50 % the dip lands on the offbeat. 0 is on the beat", { 696, row1 }, medium, 2, 0);
    addKnob (ids::skew, "Skew", "Right squeezes the curve to the start, so the volume comes back sooner. Left keeps it down longer", { 264, row1 }, large, 3, 0);
    addKnob (ids::smooth, "Smooth", "Rounds off hard edges. Turn it up if you hear clicks, down for a hard chop", { 840, row1 }, medium, 4, 0);
    addKnob (ids::lowCut, "Low Cut", "Everything below this stays untouched. All the way left is off", { 120, row2 }, medium, 0, 1);
    addKnob (ids::highCut, "High Cut", "Everything above this stays untouched. At 160 Hz only the bass pumps. All the way right is off", { 264, row2 }, medium, 1, 1);
    addKnob (ids::output, "Output", "Loudness at the very end. Double-click sets it back to 0", { 696, row2 }, small, 2, 1);
    addPushButton ("Random", "Rolls a new rhythm with a new name. OUTPUT, SYNC and ON stay as they are", { 480, row2 }, [this] { time.randomise (random); });

    addSign ("MOTION", { 24, 408 });
    addSign ("RANGE", { 24, 620 });
    addSign ("LUCK", { 368, 620 });
    addSign ("MASTER", { 600, 620 });
    update (0.0f);
}

void TimeDuckEditor::update (float seconds)
{
    tabs.update();
    display.update();
    range.update (seconds);
    if (const auto cuts = range.showsSpectrum(); cuts != shownCuts || ! viewReady)      // auch nach dem Laden eines Projekts
    {
        shownCuts = cuts; viewReady = true; view.repaint(); motion.setVisible (! cuts);
        range.setTooltip (cuts ? "Which frequencies duck. Drag the yellow handles, or use Low Cut and High Cut" : "The milk shows how much volume gets through");
    }
    auto& d = time.getDisplay();
    const auto gain = d.gain.load();
    const auto db = juce::Decibels::gainToDecibels (gain, -60.0f);
    setReduction (db > -0.05f ? juce::String ("0.0 dB") : db <= -59.9f ? juce::String ("SILENT") : juce::String (db, 1) + " dB");

    for (int c = 0; c < 2; ++c) meter.push (c, time.levels.before[(size_t) c].exchange (0.0f), time.levels.after[(size_t) c].exchange (0.0f), seconds);

    const auto sync = state.getRawParameterValue (ids::sync)->load() > 0.5f;
    setKnobVisible (ids::division, sync);
    setKnobVisible (ids::rate, ! sync);
}
