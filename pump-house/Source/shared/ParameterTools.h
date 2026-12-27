#pragma once
#include <juce_audio_processors/juce_audio_processors.h>

/** Bereiche und Textformate, die beide Plugins gleich verwenden. */
namespace ducks
{
inline juce::NormalisableRange<float> logRange (float lo, float hi)
{
    return { lo, hi,
             [] (float a, float b, float t) { return a * std::pow (b / a, t); },
             [] (float a, float b, float v) { return std::log (v / a) / std::log (b / a); },
             [] (float a, float b, float v) { return juce::jlimit (a, b, v); } };
}

/** Versteht "1.2k", "1,2 kHz", "250 Hz", "1.5 s", "80 ms". */
inline float parseNumber (const juce::String& text, bool isTime)
{
    const auto t = text.trim().toLowerCase().replaceCharacter (',', '.');
    auto v = t.retainCharacters ("-0123456789.").getFloatValue();
    if (isTime ? (t.endsWith ("s") && ! t.endsWith ("ms")) : t.containsChar ('k')) v *= 1000.0f;
    return v;
}

inline std::unique_ptr<juce::AudioParameterFloat> makeFloat (const char* id, const char* name, juce::NormalisableRange<float> range,
                                                float def, std::function<juce::String (float)> toText,
                                                std::function<float (const juce::String&)> fromText)
{
    return std::make_unique<juce::AudioParameterFloat> (juce::ParameterID { id, 1 }, name, range, def,
        juce::AudioParameterFloatAttributes()
            .withStringFromValueFunction ([toText] (float v, int) { return toText (v); })
            .withValueFromStringFunction (fromText));
}

inline juce::String hzText (float v)
{
    return v < 1000.0f ? juce::String (juce::roundToInt (v)) + " Hz" : juce::String (v / 1000.0f, v < 9995.0f ? 2 : 1) + " kHz";
}
inline juce::String msText (float v)
{
    return v < 10.0f ? juce::String (v, 1) + " ms" : v < 1000.0f ? juce::String (juce::roundToInt (v)) + " ms" : juce::String (v / 1000.0f, 2) + " s";
}
inline juce::String percentText (float v) { return juce::String (juce::roundToInt (v)) + " %"; }
inline juce::String dbText (float v)
{
    const auto r = std::abs (v) < 0.05f ? 0.0f : v;
    return (r > 0 ? "+" : "") + juce::String (r, 1) + " dB";
}
inline float number (const juce::String& s) { return parseNumber (s, false); }
inline float timeNumber (const juce::String& s) { return parseNumber (s, true); }
}
