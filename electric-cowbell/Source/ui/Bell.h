// The cowbell of a channel. She hangs in the quiet end of the picture and swings when the channel is hit.
#pragma once
#include "Theme.h"
struct BellPose
{
    float x = 0, top = 0, size = 1;    // where the strap is fixed; size: low TUNE is a big bell, high TUNE a small one
    float angle = 0, clapper = 0;      // the clapper swings later than the bell
    float ring = 0, age = 0;           // ring: 0..1, how loud she sounds; age: seconds since the hit
    float rough = 0, alpha = 1;        // rough: NOISE makes the sound lines jagged
    int number = 1;
};
void paintBell (juce::Graphics&, const BellPose&);
