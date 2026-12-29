#include "Parameters.h"

namespace pitchfork
{
using namespace juce;
static const StringArray rates { "64 Bars", "32 Bars", "16 Bars", "8 Bars", "4 Bars", "2 Bars", "1 Bar", "1/2", "1/4", "1/8", "1/16", "1/32", "1/64" };

static double noteBeats (int index, double beatsPerBar)
{
    static constexpr double v[] = { 64, 32, 16, 8, 4, 2, 1, 2, 1, .5, .25, .125, .0625 };
    index = jlimit (0, 12, index);
    return index < 7 ? v[index] * beatsPerBar : v[index];
}

String id::mod (int m, const char* what) { return "mod" + String (m) + what; }
String id::modTo (int m, int t)
{
    static const char* names[kAllTargets] = { "Pitch", "Depth", "Smooth", "Mutate", "Drift", "Phase", "Spread", "Formant", "Drive", "Mix", "Level", "Rate",
        "Fine", "Motion", "Humanize", "Steps", "Attack", "Release", "Length", "Thresh", "Offset", "LfoDepth", "LfoRate", "Drunk", "Stoned", "Spaced" };
    if (t >= kOwnTargets) return "mod" + String (m) + "ToMOD" + String ((t - kOwnTargets) % milkshake::kMods + 1) + (t < tModDepth ? "RATE" : "DEPTH");
    return "mod" + String (m) + "To" + names[t];
}

static void addShake (AudioProcessorValueTreeState::ParameterLayout& l)
{
    using namespace milkshake;
    static constexpr int shapes[kMods] = { Sine, Wander, Hit, milkshake::Random, Wander, Sine, Hit, Dice };
    static constexpr int targets[kMods] = { tDepth, tFormant, tDrive, tMutate, tDrift, tPhase, tMix, tPitch };
    static constexpr double beats[kMods] = { 8, 16, 1, 2, 8, 4, 1, 1 };
    StringArray shapeNames, targetNames;
    for (auto* n : kShapeNames) shapeNames.add (n);
    for (auto* n : kTargetNames) targetNames.add (n);
    auto amount = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { const int p = roundToInt (v * 100); return (p > 0 ? "+" : "") + String (p) + " %"; })
        .withValueFromStringFunction ([] (const String& s) { return s.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue() * .01f; });
    // Ohne Kenntnis von SYNC zeigt der Host beide Lesarten
    auto rate = AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { const double f = rateHz (v); return String (kNoteNames[noteIndex (v)]) + " | " + String (f, f < 1 ? 2 : 1) + " Hz"; });
    auto to = [&amount] (int m, int t, int since) { return std::make_unique<AudioParameterFloat> (ParameterID { id::modTo (m, t), since }, "Mod " + String (m) + " to " + String (kTargetNames[t]).toLowerCase(), NormalisableRange<float> (-1, 1), 0.0f, amount); };
    auto group = std::make_unique<AudioProcessorParameterGroup> ("milkshake", "Milk-Shake", "|");
    for (int m = 1; m <= kMods; ++m)
    {
        const auto n = "Mod " + String (m) + " "; const int i = m - 1;
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id::mod (m, "Shape"), 1 }, n + "Shape", shapeNames, shapes[i]));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { id::mod (m, "Rate"), 1 }, n + "Rate", NormalisableRange<float> (0, 1), rateForBeats (beats[i]), rate));
        group->addChild (std::make_unique<AudioParameterFloat> (ParameterID { id::mod (m, "Depth"), 1 }, n + "Depth", NormalisableRange<float> (-1, 1), 0.0f, amount));
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id::mod (m, "Target"), 1 }, n + "Target", targetNames, targets[i]));
        group->addChild (std::make_unique<AudioParameterBool> (ParameterID { id::mod (m, "Sync"), 1 }, n + "Sync", true));
        for (int t = 0; t <= tRate; ++t) group->addChild (to (m, t, 1));
    }
    // Seit 1.6.0, deshalb am Ende und mit Versionshinweis 2
    for (int m = 1; m <= kMods; ++m) group->addChild (std::make_unique<AudioParameterBool> (ParameterID { id::mod (m, "On"), 2 }, "Mod " + String (m) + " On", true));
    // Seit 1.13.0
    for (int m = 1; m <= kMods; ++m)
    {
        group->addChild (std::make_unique<AudioParameterChoice> (ParameterID { id::mod (m, "Range"), 3 }, "Mod " + String (m) + " Range", StringArray { "100 %", "200 %", "300 %", "400 %" }, 0));
        for (int t = tRate + 1; t < kAllTargets; ++t) if (t < tDrunk || t > tSpaced) group->addChild (to (m, t, 3));
    }
    // Seit 1.14.0
    for (int m = 1; m <= kMods; ++m) for (int t = tDrunk; t <= tSpaced; ++t) group->addChild (to (m, t, 4));
    l.add (std::move (group));
}

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto num = [&l] (const char* pid, const String& name, float lo, float hi, float def, float centre, std::function<String (float)> text)
    {
        NormalisableRange<float> r (lo, hi);
        if (centre != 0) r.setSkewForCentre (centre);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid, 1 }, name, r, def,
            AudioParameterFloatAttributes().withStringFromValueFunction ([text] (float v, int) { return text (v); })
                .withValueFromStringFunction ([] (const String& s) { return s.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue(); })));
    };
    auto pct = [&num] (const char* pid, const String& name, float lo, float def)
    {
        num (pid, name, lo, 100, def, 0, [] (float v) { return String (roundToInt (v)) + " %"; });
    };
    auto choice = [&l] (const char* pid, const String& name, const StringArray& c, int def) { l.add (std::make_unique<AudioParameterChoice> (ParameterID { pid, 1 }, name, c, def)); };
    auto toggle = [&l] (const char* pid, const String& name, bool def) { l.add (std::make_unique<AudioParameterBool> (ParameterID { pid, 1 }, name, def)); };
    auto ms = [] (float v) { return v < 10 ? String (v, 1) + " ms" : String (roundToInt (v)) + " ms"; };
    auto hz = [] (float v) { return String (v, v < 10 ? 2 : 1) + " Hz"; };

    choice (id::quality, "Quality", { "Low Latency", "Balanced", "High Quality" }, 1);
    choice (id::character, "Character", { "Clean", "Tape" }, 0);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id::range, 1 }, "Pitch Range", -48, 48, 12, AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return (v > 0 ? "+" : "") + String (v) + " st"; })
        .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("0123456789-").getIntValue(); })));
    num (id::fine, "Fine", -100, 100, 0, 0, [] (float v) { const int c = roundToInt (v); return (c > 0 ? "+" : "") + String (c) + " ct"; });
    pct (id::depth, "Pitch Depth", -100, 100);
    pct (id::motion, "Motion Amount", 0, 100);
    choice (id::scale, "Scale Snap", { "Off", "Semitones", "Major", "Minor", "Pentatonic", "Fifths" }, 0);

    toggle (id::sync, "Sync", true);
    choice (id::rate, "Rate", rates, 6);
    choice (id::feel, "Feel", { "Straight", "Dotted", "Triplet" }, 0);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id::length, 1 }, "Curve Length", 1, 8, 1, AudioParameterIntAttributes().withStringFromValueFunction ([] (int v, int) { return "x" + String (v); })
        .withValueFromStringFunction ([] (const String& s) { return s.retainCharacters ("0123456789").getIntValue(); })));
    num (id::freeRate, "Free Rate", 0.02f, 20, 1, 1, hz);
    num (id::phase, "Phase", 0, 360, 0, 0, [] (float v) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); });
    choice (id::trigger, "Retrigger", { "Host", "Audio" }, 0);
    num (id::threshold, "Trigger Threshold", -60, 0, -24, 0, [] (float v) { return String (v, 1) + " dB"; });
    toggle (id::loop, "Loop", true);
    choice (id::every, "Every", { "1", "2", "4", "8" }, 0);

    num (id::attack, "Attack", 0, 1000, 0, 100, ms);
    num (id::release, "Release", 0, 2000, 0, 200, ms);
    num (id::smoothing, "Smoothing", 0, 500, 0, 50, ms);
    toggle (id::freeze, "Freeze", false);

    pct (id::mutate, "Mutate", 0, 0);
    pct (id::randomAmount, "Random Amount", 0, 100);
    pct (id::humanize, "Humanize", 0, 0);
    pct (id::drift, "Drift", 0, 0);
    pct (id::stepChance, "Random Steps", 0, 0);
    l.add (std::make_unique<AudioParameterInt> (ParameterID { id::seed, 1 }, "Seed", 1, 9999, 1));
    toggle (id::seedLock, "Seed Lock", false);

    num (id::stereoOffset, "Stereo Offset", 0, 180, 0, 0, [] (float v) { return String (roundToInt (v)) + String::fromUTF8 ("\xc2\xb0"); });
    num (id::stereoSpread, "Stereo Spread", 0, 100, 0, 0, [] (float v) { return String (roundToInt (v)) + " ct"; });

    pct (id::lfoDepth, "LFO Depth", 0, 0);
    choice (id::lfoShape, "LFO Shape", { "Sine", "Triangle", "Saw", "Square", "S&H" }, 0);
    toggle (id::lfoSync, "LFO Sync", false);
    num (id::lfoRate, "LFO Rate", 0.02f, 30, 2, 2, hz);
    choice (id::lfoNote, "LFO Note", rates, 9);

    num (id::formant, "Formant", -12, 12, 0, 0, [] (float v) { const float r = std::round (v * 10) / 10; return (r > 0 ? "+" : "") + String (r == 0 ? 0.0f : r, 1) + " st"; });
    toggle (id::formantLink, "Formant Link", true);
    pct (id::drive, "Drive", 0, 0);
    pct (id::mix, "Dry/Wet", 0, 100);
    num (id::gain, "Output Gain", -24, 12, 0, 0, [] (float v) { return String (v, 1) + " dB"; });
    l.add (std::make_unique<AudioParameterBool> (ParameterID { id::bypass, 1 }, "Bypass", false));
    addShake (l);
    // Seit 1.14.0
    for (auto [pid, name] : { std::pair (id::drunk, "Drunk"), std::pair (id::stoned, "Stoned"), std::pair (id::spaced, "Spaced Out") })
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { pid, 4 }, name, NormalisableRange<float> (0, 100), 0.0f,
            AudioParameterFloatAttributes().withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " %"; }).withValueFromStringFunction ([] (const String& s) { return s.replaceCharacter (',', '.').retainCharacters ("0123456789.-").getFloatValue(); })));
    return l;
}

void migrateFromV1 (std::map<String, float>& v)
{
    if (auto r = v.find (id::range); r != v.end())
    {
        // Ausschlag erhalten: Range aufrunden, Depth und LFO entsprechend kleiner
        const float old = r->second, now = jlimit (1.0f, 48.0f, std::ceil (old - 1.0e-3f)), k = old / now;
        r->second = now;
        for (auto* pid : { id::depth, id::lfoDepth }) if (auto d = v.find (pid); d != v.end()) d->second *= k;
    }
    if (auto o = v.find ("offset"); o != v.end()) { v[id::fine] = jlimit (-100.0f, 100.0f, o->second * 100); v.erase (o); }
    for (auto* pid : { id::rate, id::lfoNote }) if (auto n = v.find (pid); n != v.end()) n->second += 3;
}

int oldTargetIndex (const String& n)
{
    static const char* const old[] = { "PITCH", "DEPTH", "SMOOTH", "MUTATE", "DRIFT", "PHASE", "SPREAD", "FORMANT", "DRIVE", "DRY WET", "GAIN", "RATE", "NEXT RATE", "NEXT DEPTH" };
    const String name = n == "MIX" ? "DRY WET" : n == "LEVEL" ? "GAIN" : n; // so hiessen sie bis 1.5.2
    for (int i = 0; i < (int) std::size (old); ++i) if (name == old[i]) return i;
    return -1;
}

void migrateToV4 (std::map<String, float>& v)
{
    for (int m = 1; m <= milkshake::kMods; ++m)
    {
        const int next = m % milkshake::kMods; const auto sync = v.find (id::mod (m, "Sync"));
        if (auto r = v.find (id::mod (m, "Rate")); r != v.end() && (sync == v.end() || sync->second > .5f)) r->second = milkshake::rateFromV1 (r->second);
        if (auto t = v.find (id::mod (m, "Target")); t != v.end()) if (const int old = roundToInt (t->second); old > tRate) t->second = (float) ((old == tRate + 1 ? tModRate : tModDepth) + next);
        for (int d = 0; d < 2; ++d) if (auto e = v.find ("mod" + String (m) + (d ? "ToNextDepth" : "ToNextRate")); e != v.end()) { v[id::modTo (m, (d ? tModDepth : tModRate) + next)] = e->second; v.erase (e); }
    }
}

ParameterReader::ParameterReader (AudioProcessorValueTreeState& s)
{
#define PR_GET(x) x = s.getRawParameterValue (id::x); jassert (x != nullptr);
    PR_GET(quality) PR_GET(character) PR_GET(range) PR_GET(fine) PR_GET(depth) PR_GET(motion) PR_GET(scale) PR_GET(sync) PR_GET(rate) PR_GET(feel)
    PR_GET(length) PR_GET(freeRate) PR_GET(phase) PR_GET(trigger) PR_GET(threshold) PR_GET(loop) PR_GET(every) PR_GET(attack) PR_GET(release)
    PR_GET(smoothing) PR_GET(freeze) PR_GET(mutate) PR_GET(humanize) PR_GET(drift) PR_GET(stepChance) PR_GET(seed) PR_GET(stereoOffset)
    PR_GET(stereoSpread) PR_GET(lfoDepth) PR_GET(lfoShape) PR_GET(lfoSync) PR_GET(lfoRate) PR_GET(lfoNote) PR_GET(formant) PR_GET(formantLink) PR_GET(drive) PR_GET(mix) PR_GET(gain) PR_GET(bypass) PR_GET(drunk) PR_GET(stoned) PR_GET(spaced)
#undef PR_GET
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        auto get = [&s, m] (const char* w) { return s.getRawParameterValue (id::mod (m + 1, w)); };
        auto& d = mods[m]; d.shape = get ("Shape"); d.rate = get ("Rate"); d.depth = get ("Depth"); d.target = get ("Target"); d.sync = get ("Sync"); d.on = get ("On"); d.range = get ("Range");
        for (int t = 0; t < kAllTargets; ++t) d.to[t] = s.getRawParameterValue (id::modTo (m + 1, t));
    }
}

void ParameterReader::readShake (milkshake::Settings& out) const
{
    auto v = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    for (int m = 0; m < milkshake::kMods; ++m)
    {
        const auto& d = mods[m]; auto& s = out.slot[m];
        s.shape = jlimit (0, milkshake::kNumShapes - 1, roundToInt (v (d.shape))); s.target = jlimit (0, kAllTargets - 1, roundToInt (v (d.target)));
        s.sync = v (d.sync) > .5f; s.rate = v (d.rate); s.depth = v (d.depth); s.range = 1 + jlimit (0, 3, roundToInt (v (d.range)));
        for (int t = 0; t < kAllTargets; ++t) s.extra[t] = v (d.to[t]);
    }
}

static const NormalisableRange<float> lfoRange = [] { NormalisableRange<float> r (0.02f, 30); r.setSkewForCentre (2); return r; }();
static const NormalisableRange<float> freeRange = [] { NormalisableRange<float> r (0.02f, 20); r.setSkewForCentre (1); return r; }();

CoreParams ParameterReader::read (double beatsPerBar) const
{
    auto v = [] (std::atomic<float>* a) { return a->load (std::memory_order_relaxed); };
    auto i = [&v] (std::atomic<float>* a) { return roundToInt (v (a)); };
    auto b = [&v] (std::atomic<float>* a) { return v (a) > 0.5f; };
    CoreParams c;
    c.quality = (Quality) i (quality); c.character = (Character) i (character);
    auto& m = c.mod;
    static constexpr double feels[] = { 1.0, 1.5, 2.0 / 3.0 };
    const int len = i (length);
    m.sync = b (sync);
    m.cycleBeats = noteBeats (i (rate), beatsPerBar) * feels[jlimit (0, 2, i (feel))] * len;
    for (int k = 0; k < ModParams::numRates; ++k) m.rateBeats[k] = noteBeats (k, beatsPerBar);
    m.rateIndex = jlimit (0, ModParams::numRates - 1, i (rate)); m.rateNorm = m.sync ? (float) m.rateIndex / (ModParams::numRates - 1) : (float) freeRange.convertTo0to1 (v (freeRate));
    m.cycleHz = (double) v (freeRate) / len; m.length = len;
    m.lfoIndex = jlimit (0, ModParams::numRates - 1, i (lfoNote)); m.lfoNorm = b (lfoSync) ? (float) m.lfoIndex / (ModParams::numRates - 1) : (float) lfoRange.convertTo0to1 (v (lfoRate));
    m.phase = v (phase) / 360.0f;
    m.trigger = (Trigger) i (trigger); m.triggerThreshold = Decibels::decibelsToGain (v (threshold));
    m.loop = b (loop); m.freeze = b (freeze); m.every = 1 << i (every);
    m.range = v (range); m.offset = v (fine) * .01f; m.depth = v (depth) * .01f; m.motion = v (motion) * .01f; m.scale = (Scale) i (scale);
    m.attackMs = v (attack); m.releaseMs = v (release); m.smoothMs = v (smoothing);
    m.stereoPhase = v (stereoOffset) / 360.0f; m.stereoSpread = v (stereoSpread) * .01f;
    m.mutate = v (mutate) * .01f; m.humanize = v (humanize) * .01f; m.drift = v (drift) * .01f; m.stepChance = v (stepChance) * .01f; m.seed = (uint32_t) i (seed);
    m.drunk = v (drunk) * .01f; m.stoned = v (stoned) * .01f; m.spaced = v (spaced) * .01f;
    m.lfoDepth = v (lfoDepth) * .01f; m.lfoShape = i (lfoShape); m.lfoSync = b (lfoSync); m.lfoHz = v (lfoRate); m.lfoBeats = noteBeats (i (lfoNote), beatsPerBar);
    c.formant = std::abs (v (formant)) < 0.05f ? 0.0f : v (formant); c.formantLink = b (formantLink); c.drive = v (drive) * .01f;
    readShake (c.shake);
    for (int m = 0; m < milkshake::kMods; ++m) if (! modOn (m)) { auto& s = c.shake.slot[m]; s.depth = 0; for (auto& e : s.extra) e = 0; }
    const bool by = b (bypass); c.bypass = by;
    c.mix = by ? 0.0f : v (mix) * .01f;
    c.gain = by ? 1.0f : Decibels::decibelsToGain (v (gain));
    return c;
}
} // namespace pitchfork
