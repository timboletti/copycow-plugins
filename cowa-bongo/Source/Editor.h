#pragma once
#include "CowUi.h"
#include "Processor.h"

class CowaEditor : public cowui::CowEditor
{
public:
    explicit CowaEditor (CowaProcessor&);
    ~CowaEditor() override;
    struct Stage;
    void say (const juce::String&, const juce::String&) override;
    CowaProcessor& cowa; Stage* stage = nullptr;
private:
    void paintPanel (juce::Graphics&) override;
    int lights() const override;
    juce::String knobText (int) const override;
    void tickPanel() override;
    int screenTarget (juce::Point<float>) const override; std::vector<juce::Rectangle<float>> screenAreas (int) const override;
    void knob (const char* label, int target, float x, float r, const char* tip);
    void canKnob (int can, int k, float x, float y, float r, float labelY, float font); void stepCan (int can, int k, int d, bool fine); void rollThe (int parts, int lamp, const char* what); void mute (int can);
    static constexpr int Fill = 100, Vibe = 101, Wild = 102; struct Role { int can = -1, k = 0; }; std::vector<Role> roles;   // je Regler: welche Kanne, welcher Klang
    int pressed[6] {};   // BREED, SEQ, SOUND, MELODY, ALL leuchten kurz
    struct Seen { juce::String name; bool muted = false, open = false; int hit = 0; bool operator== (const Seen& o) const { return name == o.name && muted == o.muted && open == o.open && hit == o.hit; } }; std::array<Seen, cowa::kCans> plates; int shownVibe = -1; float from = 0; int noteWas = 0; bool all = false;
public:
    copycow::Hood hood;            // Platine unter der Plakette, vor updates
    copycow::UpdateLamp updates;   // muss das letzte Member bleiben
};
