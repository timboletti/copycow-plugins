#include "Presets.h"

namespace pitchfork
{
using namespace juce;

String curveToString (const Curve& c)
{
    StringArray a;
    for (int i = 0; i < c.num; ++i)
    {
        const auto& p = c.pts[(size_t) i];
        a.add (String (p.x, 5) + " " + String (p.y, 5) + " " + String (p.tension, 4) + (p.step ? " 1" : " 0"));
    }
    return a.joinIntoString (";");
}

Curve curveFromString (const String& s)
{
    Curve c;
    for (auto& t : StringArray::fromTokens (s, ";", ""))
    {
        auto v = StringArray::fromTokens (t.trim(), " ", "");
        if (v.size() >= 2) c.add ({ v[0].getFloatValue(), v[1].getFloatValue(), v[2].getFloatValue(), v[3].getIntValue() != 0 });
    }
    c.sanitise();
    return c;
}

// Raten: 3 = 8 Bars, 4 = 4 Bars, 5 = 2 Bars, 6 = 1 Bar, 7 = 1/2, 8 = 1/4, 9 = 1/8, 10 = 1/16
static const char* const categories[] = { "BASICS", "SUBTLE", "VIBRATO", "WOBBLE & BASS", "MELODY", "ARP", "RHYTHM", "RISE & FALL", "TAPE", "DRUMS", "VOCALS", "GLITCH", "SPACE", "MOOD", "MILK-SHAKE" };

// Die ersten 17: unveraendert seit 1.0
static std::vector<FactoryPreset> classics()
{
    std::vector<FactoryPreset> p {
        { "Init", "0 0; 0.25 1; 0.75 -1; 1 0", {} },
        { "Gentle Ride", "0 0 -0.15; 0.25 1 0.15; 0.5 0 -0.15; 0.75 -1 0.15; 1 0", { { id::range, 1 }, { id::depth, 35 }, { id::rate, 5 }, { id::smoothing, 40 }, { id::humanize, 25 }, { id::drift, 20 }, { id::stereoOffset, 40 } } },
        { "Falling Down", "0 0; 0.5 0 0.35; 1 -1", { { id::range, 12 }, { id::rate, 6 } } },
        { "Elevator", "0 0 0 1; 0.125 0.25 0 1; 0.25 0.4167 0 1; 0.375 0.5833 0 1; 0.5 1 0 1; 0.625 0.5833 0 1; 0.75 0.4167 0 1; 0.875 0.25 0 1; 1 0", { { id::range, 12 }, { id::rate, 6 }, { id::smoothing, 12 } } },
        { "Bounce", "0 1 -0.3; 0.3 0 -0.2; 0.45 0.55 0.25; 0.6 0 -0.2; 0.7 0.28 0.25; 0.8 0 -0.2; 0.86 0.12 0.2; 0.92 0; 1 0", { { id::range, 12 }, { id::rate, 7 } } },
        { "Tape Melt", "0 0; 0.35 0 0.45; 0.92 -1; 1 -1", { { id::character, 1 }, { id::range, 36 }, { id::rate, 5 }, { id::drift, 35 } } },
        { "Nervous", "0 0.2; 0.09 -0.6; 0.18 0.7; 0.3 -0.3; 0.4 0.9; 0.52 -0.8; 0.61 0.3; 0.73 -0.5; 0.85 0.6; 1 0.2", { { id::range, 1 }, { id::depth, 90 }, { id::rate, 8 }, { id::humanize, 80 }, { id::lfoDepth, 22.5f }, { id::lfoRate, 7.3f }, { id::stereoOffset, 90 } } },
        { "Glitch Machine", "0 0 0 1; 0.1875 1 0 1; 0.25 0 0 1; 0.4375 -1 0 1; 0.5 0.5833 0 1; 0.5625 0 0 1; 0.75 1 0 1; 0.8125 -0.4167 0 1; 0.875 0 0 1; 1 0", { { id::range, 12 }, { id::rate, 6 }, { id::stepChance, 30 }, { id::scale, 4 }, { id::seed, 52 } } },
        { "Drunken Cow", "0 0 0.2; 0.18 -0.55 -0.2; 0.37 0.3 0.3; 0.55 -1 -0.25; 0.78 0.5 0.2; 1 0", { { id::character, 1 }, { id::range, 3 }, { id::depth, 83.333f }, { id::rate, 5 }, { id::feel, 1 }, { id::smoothing, 120 }, { id::humanize, 70 }, { id::drift, 100 }, { id::stereoSpread, 12 } } },
        { "Tape Stop Fill", "0 0; 0.5 0 0.1; 1 -1", { { id::character, 1 }, { id::range, 36 }, { id::rate, 6 }, { id::every, 2 } } },
        { "Spin Up", "0 -1 -0.45; 0.6 0; 1 0", { { id::character, 1 }, { id::range, 36 }, { id::rate, 6 } } },
        { "Kick Dive", "0 1 -0.55; 0.5 0; 1 0", { { id::range, 24 }, { id::sync, 0 }, { id::freeRate, 5 }, { id::trigger, 1 }, { id::loop, 0 } } },
        { "Sidechain Pitch", "0 -1 -0.35; 0.8 0; 1 0", { { id::range, 5 }, { id::rate, 8 } } },
        { "Fifth Gate", "0 0 0 1; 0.5 1 0 1; 0.75 0 0 1; 0.875 1 0 1; 1 0", { { id::range, 7 }, { id::rate, 7 } } },
        { "Wide Wobble", "0 0; 0.25 1; 0.75 -1; 1 0", { { id::range, 1 }, { id::depth, 50 }, { id::rate, 8 }, { id::feel, 2 }, { id::smoothing, 30 }, { id::stereoOffset, 180 }, { id::mix, 70 } } },
        { "Riser", "0 0 0.4; 1 1", { { id::range, 24 }, { id::rate, 4 } } },
        { "Lost Calf", "0 0 0 1; 0.25 0.25 0 1; 0.375 0.5833 0 1; 0.625 -0.4167 0 1; 0.75 0.8333 0 1; 1 0", { { id::range, 12 }, { id::rate, 5 }, { id::scale, 4 }, { id::attack, 60 }, { id::release, 90 }, { id::mutate, 25 } } }
    };
    static const char* const in[] = { "BASICS", "SUBTLE", "RISE & FALL", "BASICS", "BASICS", "TAPE", "VIBRATO", "GLITCH", "WOBBLE & BASS", "TAPE", "TAPE", "DRUMS", "RHYTHM", "RHYTHM", "SUBTLE", "RISE & FALL", "MELODY" };
    for (size_t i = 0; i < p.size(); ++i) p[i].category = in[i];
    return p;
}

// Aus design/presets/presets.txt erzeugt: Name|Kategorie|Kurve|id=Wert;...
static const char* const more[] = {
#include "PresetData.inc"
};

const std::vector<FactoryPreset>& factoryPresets()
{
    static const auto all = []
    {
        auto p = classics();
        for (auto* line : more)
        {
            const auto f = StringArray::fromTokens (String (line), "|", ""); FactoryPreset n { f[0], f[2], {}, f[1] };
            for (auto& v : StringArray::fromTokens (f[3], ";", "")) if (v.isNotEmpty()) n.values.emplace_back (v.upToFirstOccurrenceOf ("=", false, false), v.fromFirstOccurrenceOf ("=", false, false).getFloatValue());
            p.push_back (std::move (n));
        }
        return p;
    }();
    return all;
}

const std::vector<int>& factoryPresetOrder()
{
    static const auto order = []
    {
        std::vector<int> o; const auto& f = factoryPresets();
        for (auto* c : categories) for (size_t i = 0; i < f.size(); ++i) if (f[i].category == c) o.push_back ((int) i);
        return o;
    }();
    return order;
}

bool isPresetParameter (const String& pid)
{
    return pid != id::quality && pid != id::gain && pid != id::bypass && pid != id::seedLock;
}

File writableFolder (const File& preferred, const File& fallback)
{
    // Der erste vorhandene Ordner auf dem Weg entscheidet, ob dort angelegt werden darf
    auto f = preferred; while (! f.exists() && f != f.getParentDirectory()) f = f.getParentDirectory();
    return ! fallback.isDirectory() && f.isDirectory() && f.hasWriteAccess() ? preferred : fallback;
}

File userPresetFolder()
{
#if JUCE_MAC
    // ~/Library/Audio/Presets gehoert auf manchen Macs dem System (von fremden Installern angelegt). Dann ausweichen.
    const auto lib = File::getSpecialLocation (File::userHomeDirectory).getChildFile ("Library");
    return writableFolder (lib.getChildFile ("Audio/Presets/Copycow/COPYCOW PITCHFORK"), lib.getChildFile ("Application Support/Copycow/COPYCOW PITCHFORK"));
#else
    return File::getSpecialLocation (File::userApplicationDataDirectory).getChildFile ("Copycow/COPYCOW PITCHFORK");
#endif
}
} // namespace pitchfork
