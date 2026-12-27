#pragma once
namespace zap
{
// What the six-way OSC MODE switch presets inside the instrument.
// Routing: owner's manual, dsl-man wiki (SY-1M) and maffez.com circuit notes.
// Amounts (levels, intervals, FM depth) are NOT documented anywhere we could read: they are our calibration.
struct ModeSetup
{
    float osc1, osc2, noise;  // levels into the filter
    float fm;                 // osc 1 -> osc 2 pitch, octaves
    float interval;           // osc 2 above TUNE, octaves
    float envPitch;           // EG2 -> pitch of both oscillators, octaves at a full hit
    float cutoff;             // filter offset, octaves
    float sweep;              // 1: SWEEP section connected, 0: not connected
    float saw;                // 1: osc 2's rise is sped up out of the audio range (pseudo saw)
};
inline const ModeSetup& modeSetup (int m)
{
    static const ModeSetup t[6] = {
        //  osc1   osc2   noise  fm     interval envP  cut    sweep saw
        {   1.00f, 0.00f, 0.00f, 0.00f, 0.000f,  0.0f, 0.0f,  1.0f, 0.0f },  // A  osc 1 only
        {   0.00f, 1.00f, 0.00f, 1.30f, 0.560f,  0.0f, 0.4f,  1.0f, 0.0f },  // B  osc 1 bends osc 2, only osc 2 heard
        {   0.42f, 0.78f, 0.00f, 0.10f, 1.465f,  0.0f, 0.6f,  1.0f, 0.0f },  // C  mix, osc 1 lower in level, osc 2 raised (2.76:1, the first overtone of a bar)
        {   0.42f, 0.78f, 0.00f, 0.10f, 1.465f,  2.2f, 0.6f,  0.0f, 0.0f },  // D  as C, pitch from the hit, sweep section disconnected
        {   0.00f, 0.85f, 0.30f, 1.90f, 2.050f,  0.0f, 2.6f,  1.0f, 1.0f },  // E  osc 1 bends a sawtooth osc 2, filter opened, noise per manual
        {   0.00f, 0.00f, 1.00f, 0.00f, 0.000f,  0.0f, 1.6f,  1.0f, 0.0f },  // F  noise only
    };
    return t[m < 0 ? 0 : m > 5 ? 5 : m];
}
}
