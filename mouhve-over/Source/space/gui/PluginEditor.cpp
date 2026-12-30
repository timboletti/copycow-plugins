#include "PluginEditor.h"
#include <BinaryData.h>

using namespace spaceduck;

SpaceDuckEditor::SpaceDuckEditor (SpaceDuckProcessor& p)
    : DuckEditor (p, p.state, p.presets,
                  {
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::moove_metal_off_jpg, BinaryData::moove_metal_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::moove_metal_on_png, BinaryData::moove_metal_on_pngSize) },
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::moove_wood_off_jpg, BinaryData::moove_wood_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::moove_wood_on_png, BinaryData::moove_wood_on_pngSize) },
                    DuckEditor::HousingImages { juce::ImageCache::getFromMemory (BinaryData::moove_fur_off_jpg, BinaryData::moove_fur_off_jpgSize),
                                                juce::ImageCache::getFromMemory (BinaryData::moove_fur_on_png, BinaryData::moove_fur_on_pngSize) } },
                  { 824, row2 }, p.hood, p.history),
      space (p), display (p, look)
{
    display.setBounds (0, headerHeight + 1, 800, readoutTop - headerHeight - 1);
    meter.setBounds (810, headerHeight + 7, 60, readoutTop - headerHeight - 9);
    meter.setTooltip ("SC is the sidechain, L and R your track. Pink is what gets ducked away right now. Yellow is close to the limit");
    motion.setBounds (800, 228, 72, 21);
    motion.setTooltip ("Lets the fence stand still. The turquoise line keeps showing the ducking. The sound stays the same");
    getScreen().addAndMakeVisible (display);
    getScreen().addAndMakeVisible (meter);
    getScreen().addAndMakeVisible (motion);

    addKnob (ids::amount, "Amount", "How far your track steps back where it clashes with the sidechain. 100 % is up to 30 dB, 0 is off", { 120, row1 }, large, 0, 0);
    addKnob (ids::attack, "Attack", "How fast your track makes room. Short for drums, longer if it sounds choppy", { 296, row1 }, large, 1, 0);
    addKnob (ids::release, "Release", "How fast your track comes back. Short pumps, long stays smooth", { 472, row1 }, large, 2, 0);
    addKnob (ids::lowCut, "Low Cut", "Everything below this stays untouched. All the way left is off", { 672, row1 }, medium, 3, 0);
    addKnob (ids::highCut, "High Cut", "Everything above this stays untouched. All the way right is off", { 840, row1 }, medium, 4, 0);
    addKnob (ids::mix, "Mix", "Left is your track untouched, right is fully ducked", { 368, row2 }, small, 0, 1);
    addKnob (ids::output, "Output", "Loudness at the very end. Double-click sets it back to 0", { 520, row2 }, small, 1, 1);
    addToggle (ids::protect, "Protect", "Up: a range you pick never ducks, like a voice. Drag the pink range in the display", { 136, row2 }, 1);
    addToggle (ids::autoGain, "Auto Gain", "Up: slowly makes up for the loudness you lose, up to 6 dB", { 672, row2 }, 1);

    addSign ("DUCKING", { 24, 408 });
    addSign ("RANGE", { 576, 408 });
    addSign ("SAFE", { 24, 620 });
    addSign ("MASTER", { 256, 620 });
    update (0.0f);
}

void SpaceDuckEditor::update (float seconds)
{
    display.update (seconds);
    auto& d = space.getDisplay();
    const auto now = isOn() ? d.maxReductionDb.load (std::memory_order_relaxed) : 0.0f;
    shownReduction = juce::jmax (now, shownReduction - 30.0f * seconds);
    setReduction (shownReduction > 0.05f ? "-" + juce::String (shownReduction, 1) + " dB" : juce::String ("0.0 dB"));

    const auto sidechain = d.sidechainPeak.exchange (0.0f, std::memory_order_relaxed);
    meter.push (0, sidechain, sidechain, seconds);
    for (int c = 0; c < 2; ++c) meter.push (c + 1, space.levels.before[(size_t) c].exchange (0.0f), space.levels.after[(size_t) c].exchange (0.0f), seconds);
}
