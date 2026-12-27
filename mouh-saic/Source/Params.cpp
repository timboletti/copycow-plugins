#include "Mods.h"
const Def& defOf (int i)
{
    static const Def d[kNumParams] = {
        { "density", "Density", "DENSITY", Kind::Percent, 0, 1, 0.82f, gGrain, "How many grains. Left: an even stream, faster towards the end. Right: a random cloud, thicker towards the end. In the middle: silence.", {} },
        { "size", "Size", "SIZE", Kind::Percent, 0, 1, 0.72f, gGrain, "Length of the grains, up to 4 seconds. The left third plays them backwards. In Delay mode this is a filter: left low-pass, right high-pass.", {} },
        { "shape", "Shape", "SHAPE", Kind::Percent, 0, 1, 0.6f, gGrain, "Envelope of the grains: hard and clicky, plucked, soft, then swelling in reverse.", {} },
        { "time", "Time", "TIME", Kind::Percent, 0, 1, 0.12f, gPlace, "Which part of the recorded buffer the grains pick from. Left: just now. Right: long ago.", {} },
        { "pitch", "Pitch", "PITCH", Kind::Semitones, -24, 24, 0, gPitch, "Transposes the grains by up to two octaves.", {} },
        { "rsize", "Size Random", "RANDOM", Kind::Bipolar, -1, 1, 0, gRandom, "Size changes from grain to grain. Right: evenly spread. Left: mostly small, sometimes big.", {} },
        { "rshape", "Shape Random", "RANDOM", Kind::Bipolar, -1, 1, 0, gRandom, "Shape changes from grain to grain. Right: evenly spread. Left: mostly small, sometimes big.", {} },
        { "rtime", "Time Random", "RANDOM", Kind::Bipolar, -1, 1, 0.15f, gRandom, "Position changes from grain to grain. Right: evenly spread. Left: mostly small, sometimes big.", {} },
        { "rpitch", "Pitch Random", "RANDOM", Kind::Bipolar, -1, 1, 0, gRandom, "Pitch changes from grain to grain. Combine with SCALE to stay in key.", {} },
        { "mode", "Mode", "MODE", Kind::Choice, 0, 1, 0, gNone, "Grains, or the engine's delay and beat slicer.", { "Grains", "Delay" } },
        { "seed", "Trigger", "TRIGGER", Kind::Choice, 0, 2, 0, gNone, "What starts the grains. Free: DENSITY alone. Sync: the song tempo. Hits: every attack in the incoming sound. In Sync and Hits, DENSITY to the right sets the chance, to the left it divides.", { "Free", "Sync", "Hits" } },
        { "rate", "Sync Rate", "RATE", Kind::Choice, 0, 9, 7, gNone, "Note value for Sync.", { "1/1", "1/2", "1/4", "1/4 T", "1/8 dot", "1/8", "1/8 T", "1/16", "1/16 T", "1/32" } },
        { "sense", "Hit Sense", "SENSE", Kind::Percent, 0, 1, 0.6f, gNone, "How easily an attack counts as a hit.", {} },
        { "scale", "Scale", "SCALE", Kind::Choice, 0, 6, 0, gPitch, "Snaps the pitch of every grain to a scale, counted from the original pitch.", { "Off", "Chromatic", "Octaves", "Fifths", "Minor penta", "Major", "Minor" } },
        { "freeze", "Freeze", "FREEZE", Kind::Bool, 0, 1, 0, gNone, "Stops recording and keeps chewing on what is in the buffer.", {} },
        { "freak", "Freak", "FREAK", Kind::Percent, 0, 1, 1, gNone, "Master for the whole freak section. At zero you hear the pure engine.", {} },
        { "flip", "Flip", "FLIP", Kind::Percent, 0, 1, 0, gFreak, "Chance that a grain plays the wrong way round.", {} },
        { "hop", "Hop", "HOP", Kind::Percent, 0, 1, 0, gFreak, "Chance that a grain jumps by an octave, two octaves, a fifth or a fourth.", {} },
        { "hiccup", "Hiccup", "HICCUP", Kind::Percent, 0, 1, 0, gFreak, "Chance that a grain gets stuck and repeats itself two to eight times.", {} },
        { "glide", "Drool", "DROOL", Kind::Percent, 0, 1, 0, gFreak, "Every grain slides in pitch like a tape being stopped or started.", {} },
        { "wander", "Wander", "WANDER", Kind::Percent, 0, 1, 0, gFreak, "A chaotic wanderer slowly pushes time, size, shape, density and pitch around.", {} },
        { "moo", "Moo", "MOO", Kind::Percent, 0, 1, 0, gFreak, "The grains learn to speak. A vowel filter that opens and closes like a cow.", {} },
        { "feedback", "Feedback", "FEEDBACK", Kind::Percent, 0, 1, 0.2f, gSpace, "Feeds the result back into the buffer. Limited, so it cannot explode.", {} },
        { "reverb", "Reverb", "REVERB", Kind::Percent, 0, 1, 0.25f, gSpace, "The engine's own reverb.", {} },
        { "quality", "Quality", "MILK", Kind::Choice, 0, 3, 0, gQuality, "Recording quality and buffer length. Fresh: clean, 4 s. Condensed: 12 bit, 32 kHz, 8 s. Tape: soft, 10 s. Sour: 8 bit, 24 kHz, wobbly, 16 s. Switching empties the buffer.", { "Fresh", "Condensed", "Tape", "Sour" } },
        { "mix", "Mix", "MIX", Kind::Percent, 0, 1, 0.5f, gNone, "Balance between the original and the effect.", {} },
        { "output", "Output", "OUTPUT", Kind::Decibel, -24, 12, 0, gNone, "Output level.", {} } };
    return d[i];
}
juce::String formatValue (int i, float v)
{
    const auto& d = defOf (i);
    switch (d.kind)
    {
        case Kind::Percent: return juce::String (juce::roundToInt (v * 100)) + " %";
        case Kind::Bipolar: return (v > 0.004f ? "+" : "") + juce::String (juce::roundToInt (v * 100)) + " %";
        case Kind::Semitones: return (v > 0.004f ? "+" : "") + juce::String (v, 1) + " st";
        case Kind::Decibel: return (v > 0.04f ? "+" : "") + juce::String (v, 1) + " dB";
        case Kind::Choice: return d.choices[(int) v];
        case Kind::Bool: return v > 0.5f ? "On" : "Off";
    }
    return {};
}
float parseValue (int i, const juce::String& t)
{
    const auto k = defOf (i).kind; const float v = t.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue();
    return juce::jlimit (defOf (i).lo, defOf (i).hi, k == Kind::Percent || k == Kind::Bipolar ? v / 100 : v);
}
juce::AudioProcessorValueTreeState::ParameterLayout makeLayout()
{
    juce::AudioProcessorValueTreeState::ParameterLayout l;
    for (int i = 0; i < kNumParams; ++i)
    {
        const auto& d = defOf (i); const juce::ParameterID id (d.id, 1);
        if (d.kind == Kind::Choice) l.add (std::make_unique<juce::AudioParameterChoice> (id, d.name, d.choices, (int) d.def));
        else if (d.kind == Kind::Bool) l.add (std::make_unique<juce::AudioParameterBool> (id, d.name, d.def > 0.5f));
        else l.add (std::make_unique<juce::AudioParameterFloat> (id, d.name, juce::NormalisableRange<float> (d.lo, d.hi), d.def,
                 juce::AudioParameterFloatAttributes().withStringFromValueFunction ([i] (float v, int) { return formatValue (i, v); }).withValueFromStringFunction ([i] (const juce::String& s) { return parseValue (i, s); })));
    }
    addModParameters (l);
    return l;
}
const std::vector<FactoryPreset>& factoryPresets()
{
    static const std::vector<FactoryPreset> p = {
        #include "Presets.inc"
    };
    return p;
}
