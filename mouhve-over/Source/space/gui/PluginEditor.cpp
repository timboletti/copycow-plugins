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
                  { 832, row2 }),
      space (p), display (p, look), meter (p, look)
{
    display.setBounds (0, headerHeight + 1, 846, readoutTop - headerHeight - 1);
    meter.setBounds (852, headerHeight + 4, 20, readoutTop - headerHeight - 5);
    getScreen().addAndMakeVisible (display);
    getScreen().addAndMakeVisible (meter);

    addKnob (ids::amount, "Amount", "How deep the main signal ducks, up to 30 dB", { 128, row1 }, large, 0, 0);
    addKnob (ids::attack, "Attack", "How fast the ducking starts", { 304, row1 }, large, 1, 0);
    addKnob (ids::release, "Release", "How fast the signal comes back", { 480, row1 }, large, 2, 0);
    addKnob (ids::lowCut, "Low Cut", "No ducking below this frequency", { 656, row1 }, medium, 3, 0);
    addKnob (ids::highCut, "High Cut", "No ducking above this frequency", { 832, row1 }, medium, 4, 0);
    addKnob (ids::mix, "Mix", "Blend between ducked and untouched signal", { 128, row2 }, small, 0, 1);
    addKnob (ids::output, "Output", "Output level", { 304, row2 }, small, 1, 1);
    addToggle (ids::protect, "Protect", "Excludes a frequency range from ducking. Drag the range in the display", { 480, row2 }, 1);
    addToggle (ids::autoGain, "Auto Gain", "Slowly makes up for the average level lost, up to 6 dB", { 656, row2 }, 1);
    update (0.0f);
}

void SpaceDuckEditor::update (float seconds)
{
    display.update (seconds);
    meter.update (seconds);
    auto& d = space.getDisplay();
    const auto now = isOn() ? d.maxReductionDb.load (std::memory_order_relaxed) : 0.0f;
    shownReduction = juce::jmax (now, shownReduction - 30.0f * seconds);
    setReduction (shownReduction > 0.05f ? "-" + juce::String (shownReduction, 1) + " dB" : juce::String ("0.0 dB"));

    // Jede LED steht für ein Zwölftel des Frequenzbereichs, 10 dB leuchten voll
    for (int i = 0; i < numLeds; ++i)
    {
        float deepest = 0.0f;
        for (int k = i * DisplayData::numPoints / numLeds; k < (i + 1) * DisplayData::numPoints / numLeds; ++k)
            deepest = juce::jmax (deepest, d.reductionDb[(size_t) k].load (std::memory_order_relaxed));
        auto& l = ledLevel[(size_t) i];
        l = juce::jmax (deepest / 10.0f, l - 5.0f * seconds);
        setLed (i, l);
    }
}
