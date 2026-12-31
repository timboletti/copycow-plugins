#pragma once
#include <string>
#include <vector>
#include "params.h"
// v: normalised values for the parameters a preset owns (everything except Level, Pluck, Bypass, Pitch Bend, MIDI Note, Auto Gain).
struct Preset { std::string name; float v[kNumParams]; bool factory; int cat=0; float trim=0; };   // trim: dB, turns loud presets down in the synth only, see trim.inc
constexpr float kSynthOut=.501187f;   // -6 dB at the very end of the synth, room for chords. The effect stays as it is
constexpr float kStdScale=.9f;   // every plugin opens at SIZE 90 %
constexpr int kCats=12;
inline const char* const kCatNames[kCats]={"DRUMS","BELLS","PLUCKS","STRINGS","DRONES","CHORDS","BASS","FM","RHYTHM","SPACE","WOBBLE","FREAKY"};
inline bool inPreset(int id){ return id!=pLevel&&id!=pPluck&&id!=pBypass&&id!=pBend&&id!=pMidi&&id!=pAgc; }
const std::vector<Preset>& factoryPresets();                // sorted by category
int catStart(int c);                                        // index of the first preset in a category; catStart(kCats) is the number of presets
std::string presetDir();                                    // ~/Library/Audio/Presets/COPYCOW/NOSE RING
std::vector<Preset> userPresets();
std::string cleanName(const std::string& s);                // safe as a file name, at most 31 bytes
bool savePreset(const std::string& name,const float* v,float trim=0);
bool deletePreset(const std::string& name);
bool loadBull(); void saveBull(bool on);                  // last position of the BULL switch
int loadCase();                                           // last chosen housing: 0 metal, 1 wood, 2 cowhide
void saveCase(int c);
