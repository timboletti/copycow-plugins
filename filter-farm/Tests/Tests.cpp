/*  Automated tests: filter, sequencer, host sync, generators, state, presets, real-time safety, interface.
    Usage: FilterFarmTests [folder for interface screenshots]
           FilterFarmTests --demo example.wav */
#include "PluginProcessor.h"
#include "UI/PluginEditor.h"
#include <iostream>
#include <functional>
#include <map>
#include <set>
#include <ctime>
#include <thread>

static thread_local bool watchHeap = false;
static std::atomic<int> heapCalls { 0 };
#if JUCE_LINUX
extern "C" {
void* __real_malloc (size_t); void* __real_calloc (size_t, size_t); void* __real_realloc (void*, size_t);
void* __wrap_malloc (size_t n)            { if (watchHeap) ++heapCalls; return __real_malloc (n); }
void* __wrap_calloc (size_t a, size_t b)  { if (watchHeap) ++heapCalls; return __real_calloc (a, b); }
void* __wrap_realloc (void* p, size_t n)  { if (watchHeap) ++heapCalls; return __real_realloc (p, n); }
}
void* operator new (size_t n)    { if (watchHeap) ++heapCalls; return __real_malloc (n ? n : 1); }
void  operator delete (void* p) noexcept { std::free (p); }
void  operator delete (void* p, size_t) noexcept { std::free (p); }
#endif

using Buf = juce::AudioBuffer<float>;
static int failures = 0, checks = 0;
static void check (bool ok, const juce::String& what)
{
    ++checks; if (! ok) ++failures;
    std::cout << (ok ? "  ok    " : "  FAIL  ") << what << std::endl;
}
static void section (const char* s) { std::cout << "\n" << s << std::endl; }

struct Host : juce::AudioPlayHead
{
    bool playing = true, looping = false, tellLoop = false; double ppq = 0, bpm = 120, loopStart = 0, loopEnd = 4;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo i; i.setBpm (bpm); i.setPpqPosition (ppq); i.setIsPlaying (playing);
        if (tellLoop) { i.setIsLooping (looping); i.setLoopPoints (LoopPoints { loopStart, loopEnd }); }
        return i;
    }
};

struct Rig
{
    FilterFarmProcessor p; Host host; double sr; int block;
    explicit Rig (double rate = 48000, int blockSize = 256) : sr (rate), block (blockSize)
    {
        p.setPlayHead (&host); p.setRateAndBufferSizeDetails (sr, block); p.prepareToPlay (sr, block);
    }
    void set (const juce::String& id, float v) { auto* q = p.apvts.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); }
    void flat (fs::Step s) { fs::Pattern q; q.fill (s); p.patterns.set (0, q); p.patterns.set (1, q); }
    void restart() { p.prepareToPlay (sr, block); }
    /** Runs a whole buffer in host-sized pieces; onBlock may inspect the display after each. */
    void run (Buf& b, std::function<void (int)> onBlock = {})
    {
        juce::MidiBuffer m;
        for (int s = 0; s < b.getNumSamples(); s += block)
        {
            const int n = std::min (block, b.getNumSamples() - s);
            float* ch[2] = { b.getWritePointer (0, s), b.getNumChannels() > 1 ? b.getWritePointer (1, s) : nullptr };
            Buf part (ch, b.getNumChannels(), n);
            watchHeap = true; p.processBlock (part, m); watchHeap = false;
            if (host.playing) host.ppq += n * host.bpm / (60.0 * sr);
            if (onBlock) onBlock (s);
        }
    }
};

static Buf sine (double f, double sr, double secs, float amp = 0.25f)
{
    Buf b (2, (int) (sr * secs));
    for (int i = 0; i < b.getNumSamples(); ++i) for (int c = 0; c < 2; ++c)
        b.setSample (c, i, amp * (float) std::sin (juce::MathConstants<double>::twoPi * f * i / sr));
    return b;
}
static Buf noise (double sr, double secs, float amp = 0.25f, int seed = 3)
{
    Buf b (2, (int) (sr * secs)); juce::Random r (seed);
    for (int c = 0; c < 2; ++c) for (int i = 0; i < b.getNumSamples(); ++i) b.setSample (c, i, amp * (r.nextFloat() * 2 - 1));
    return b;
}
/** Synthetic drum loop at 120 bpm: kick, snare, hats. */
static Buf drums (double sr, double secs)
{
    Buf b (2, (int) (sr * secs)); juce::Random r (5);
    const int s16 = (int) (sr * 0.125);
    for (int i = 0; i < b.getNumSamples(); ++i)
    {
        const int st = i / s16; const double t = (i % s16) / sr;
        double v = 0.18 * (r.nextFloat() * 2 - 1) * std::exp (-t * 60);
        if (st % 4 == 0) v += 0.7 * std::sin (6.283 * (50 * t + 6 * (1 - std::exp (-t * 30)))) * std::exp (-t * 9);
        if (st % 8 == 4) v += 0.4 * (r.nextFloat() * 2 - 1) * std::exp (-t * 18);
        b.setSample (0, i, (float) v); b.setSample (1, i, (float) v);
    }
    return b;
}
static float db (float g) { return juce::Decibels::gainToDecibels (g, -200.0f); }
static float rmsTail (const Buf& b) { const int n = b.getNumSamples() / 2; return b.getRMSLevel (0, n, n); }
static bool finite (const Buf& b) { for (int c = 0; c < b.getNumChannels(); ++c) for (int i = 0; i < b.getNumSamples(); ++i) if (! std::isfinite (b.getSample (c, i))) return false; return true; }

static float gainAt (int type, double f, float res, int character = 0, double sr = 48000, float cutHz = 1000)
{
    Rig r (sr); fs::Step s; s.cutoff = fs::hzToNorm (cutHz); s.resonance = res; s.type = type; r.flat (s);
    r.set ("character", (float) character); r.restart();
    auto b = sine (f, sr, 0.5, 0.05f); const float in = rmsTail (b); r.run (b);
    return db (rmsTail (b) / in);
}

static void testFilter()
{
    section ("Filter");
    const char* names[] = { "Lowpass", "Highpass", "Bandpass", "Notch", "Ladder" };
    for (int t = 0; t < 5; ++t)
    {
        const float lo = gainAt (t, 60, 0.05f), mid = gainAt (t, 1000, 0.05f), hi = gainAt (t, 12000, 0.05f);
        const bool ok = t == 0 ? lo > -1 && hi < -38 : t == 1 ? lo < -42 && hi > -1 : t == 2 ? mid > lo + 15 && mid > hi + 15 && mid > -6
                      : t == 3 ? lo > -1 && hi > -1 && mid < -30 : lo > -2 && hi < -70;
        check (ok, juce::String (names[t]) + ": 60 Hz " + juce::String (lo, 1) + " dB, 1 kHz " + juce::String (mid, 1) + " dB, 12 kHz " + juce::String (hi, 1) + " dB");
    }
    for (int c = 0; c < 4; ++c)
    {
        const float a = gainAt (0, 1000, 0.95f, c), l = gainAt (4, 1000, 0.95f, c);
        check (a > 6 && a < 30 && l > 3 && l < 30, "Resonance peak, character " + juce::String (c) + ": lowpass " + juce::String (a, 1) + " dB, ladder " + juce::String (l, 1) + " dB");
    }
    for (double sr : { 44100.0, 96000.0, 192000.0 })
        check (std::abs (gainAt (0, 1000, 0.05f, 0, sr) - gainAt (0, 1000, 0.05f, 0, 48000)) < 0.3f, "Same response at " + juce::String (sr) + " Hz");

    // Random everything, very loud input.
    float worst = 0; bool ok = true;
    for (double sr : { 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 })
        for (int c = 0; c < 4; ++c)
        {
            Rig r (sr, 300); r.set ("character", (float) c); r.set ("stepLength", 27); r.set ("safety", 0); r.set ("transition", (float) (c % 3));
            r.p.patterns.set (0, fs::randomize (fs::RandomStyle::Chaotic, (uint64_t) c + 1));
            r.set ("resOffset", 100); { auto m = r.p.modulation(); m.slot[3].target = fs::mtCutoff; m.slot[3].depth = 1; m.slot[3].sync = false; m.slot[3].rate = 0.95f; m.slot[4].shape = milkshake::Follow; m.slot[4].target = fs::mtDrive; m.slot[4].depth = 1; r.p.setModulation (m); }
            auto b = noise (sr, 2.0, 4.0f); r.run (b); ok &= finite (b); worst = std::max (worst, b.getMagnitude (0, b.getNumSamples()));
        }
    check (ok && worst < 60, "Stable at full resonance, +12 dBFS noise, 22-192 kHz (peak " + juce::String (db (worst), 1) + " dBFS without Safety)");
    {
        Rig r; r.set ("resOffset", 100); r.set ("output", 24); auto b = noise (48000, 1, 1); r.run (b);
        check (b.getMagnitude (0, b.getNumSamples()) <= 1.4126f, "Safety keeps peaks below +3 dBFS");
    }
    {
        Rig r; auto b = noise (48000, 0.2); for (int i = 100; i < 200; ++i) b.setSample (0, i, std::numeric_limits<float>::quiet_NaN());
        r.run (b); check (finite (b) && rmsTail (b) > 0.001f, "Recovers from invalid input samples");
    }
}

static void testRouting()
{
    section ("Routing, bypass, latency");
    const auto src = noise (48000, 1);
    const auto residual = [&] (Rig& r, const Buf& out, int from)
    {
        const int lat = r.p.getLatencySamples(); float e = 0, n = 0;
        for (int i = std::max (from, lat); i < out.getNumSamples(); ++i) { const float d = out.getSample (0, i) - src.getSample (0, i - lat); e += d * d; n += src.getSample (0, i) * src.getSample (0, i); }
        return db (std::sqrt (e / n));
    };
    { Rig r; r.set ("bypass", 1); r.restart(); Buf b (src); r.run (b); const float x = residual (r, b, 0);
      check (x < -120, "Bypass is identical to the input, delayed by " + juce::String (r.p.getLatencySamples()) + " samples (" + juce::String (juce::roundToInt (x)) + " dB)"); }
    { Rig r; r.set ("mix", 0); r.restart(); Buf b (src); r.run (b); const float x = residual (r, b, 0); check (x < -100, "Mix 0 % is identical to the input (" + juce::String (juce::roundToInt (x)) + " dB)"); }
    { Rig r; fs::Step s; s.enabled = false; r.flat (s); Buf b (src); r.run (b); const float x = residual (r, b, 24000);
      auto lowSrc = sine (1000, 48000, 1); Rig q; q.flat (s); Buf lb (lowSrc); q.run (lb);
      check (std::abs (db (rmsTail (lb) / rmsTail (lowSrc))) < 0.05f && x < -20, "All steps off + Dry passes the signal through (noise residual " + juce::String (juce::roundToInt (x)) + " dB, top octave only)"); }
    { Rig r; r.set ("rest", 1); fs::Step s; s.enabled = false; r.flat (s); Buf b (src); r.run (b); check (rmsTail (b) < 1e-5f, "All steps off + Silence is silent"); }
    { Rig r; auto b = sine (200, 48000, 0.6); juce::MidiBuffer m; float maxJump = 0, last = 0; int k = 0;
      r.run (b, [&] (int) { if (++k == 40) r.set ("bypass", 1); if (k == 80) r.set ("bypass", 0); });
      for (int i = 2000; i < b.getNumSamples(); ++i) { const float j = std::abs (b.getSample (0, i) - last); if (i > 2000 && j > maxJump) maxJump = j; last = b.getSample (0, i); }
      check (maxJump < 0.03f, "Bypass toggles without a jump (largest sample step " + juce::String (maxJump, 4) + ")"); }
    for (auto [i, o] : { std::pair { 1, 1 }, { 1, 2 }, { 2, 2 } })
    {
        FilterFarmProcessor p; juce::AudioProcessor::BusesLayout l;
        l.inputBuses.add (juce::AudioChannelSet::canonicalChannelSet (i)); l.outputBuses.add (juce::AudioChannelSet::canonicalChannelSet (o));
        const bool set = p.setBusesLayout (l); p.prepareToPlay (48000, 256);
        Buf b (std::max (i, o), 256); juce::MidiBuffer m; float e = 0; bool equal = true;
        for (int k = 0; k < 100; ++k) { const auto x = noise (48000, 256.1 / 48000, 0.3f, k); for (int c = 0; c < b.getNumChannels(); ++c) b.copyFrom (c, 0, x, 0, 0, 256); p.processBlock (b, m); e += b.getRMSLevel (0, 0, 256);
            if (o == 2) equal &= std::abs (b.getSample (0, 50) - b.getSample (1, 50)) < 1e-6f; }
        check (set && e > 0.1f && equal, juce::String (i) + " in, " + juce::String (o) + " out");
    }
    { Rig r (48000, 64); Buf b (src); juce::MidiBuffer m; r.p.processBlock (b, m); check (finite (b) && rmsTail (b) > 0.001f, "Handles buffers larger than announced"); }
}

/** Step shown by the engine right after each block of 16 samples. */
static std::vector<int> stepsHeard (Rig& r, double secs)
{
    std::vector<int> v; auto b = noise (r.sr, secs);
    r.run (b, [&] (int) { const int s = r.p.engine.display.step; if (v.empty() || v.back() != s) v.push_back (s); });
    return v;
}
static juce::String join (const std::vector<int>& v) { juce::String s; for (size_t i = 0; i < std::min<size_t> (v.size(), 18); ++i) s << (v[i] + 1) << " "; return s; }

static void testSequencer()
{
    section ("Sequencer and host sync");
    const auto rig = [] { return std::make_unique<Rig> (48000.0, 16); };
    { auto r = rig(); auto v = stepsHeard (*r, 2.05); bool ok = v.size() >= 17; for (size_t i = 0; i < v.size() && ok; ++i) ok = v[i] == (int) i % 16; check (ok, "Forward, 1/16 at 120 bpm: " + join (v)); }
    { auto r = rig(); r->set ("direction", 1); auto v = stepsHeard (*r, 0.9); check (v[0] == 15 && v[1] == 14 && v[2] == 13, "Reverse: " + join (v)); }
    { auto r = rig(); r->set ("direction", 2); r->set ("length", 4); auto v = stepsHeard (*r, 1.2); check (v == std::vector<int> ({ 0, 1, 2, 3, 2, 1, 0, 1, 2, 3 }), "Ping Pong, length 4: " + join (v)); }
    { auto r = rig(); r->set ("direction", 3); auto v = stepsHeard (*r, 8); std::map<int, int> h; for (int s : v) ++h[s];
      check (h.size() >= 14 && v.size() == 64, "Random visits most steps and never repeats one directly: " + join (v)); }
    { auto r = rig(); r->set ("direction", 4); auto v = stepsHeard (*r, 6); bool near = true; for (size_t i = 1; i < v.size(); ++i) { const int d = fs::wrap (v[i] - v[i - 1], 16); near &= d <= 2 || d == 15; } check (near, "Drunk moves in small steps: " + join (v)); }

    // Step boundaries in samples
    fs::SequencerSettings s; s.stepBeats = 0.25; s.swing = 0.66f;
    const auto a = fs::Sequencer::locate (0.0, s), b = fs::Sequencer::locate (0.4, s);
    check (std::abs (a.end - 0.33) < 1e-6 && b.index == 1 && std::abs (b.end - 0.5) < 1e-6, "Swing 66 %: off-steps start at 66 % of the pair, pairs stay on the grid");
    check (fs::Sequencer::locate (-0.1, s).index == -1, "Count-in with negative position works");

    { auto r = rig(); r->host.ppq = 2.5; auto v = stepsHeard (*r, 0.05); check (v[0] == 10, "Playback started at beat 3.5 begins on step 11"); }
    { auto r = rig(); r->host.ppq = 2.5; r->set ("restart", 1); auto v = stepsHeard (*r, 0.3); check (v[0] == 0 && v[1] == 1, "Step 1 On Play begins on step 1 from the same place"); }
    { auto r = rig(); stepsHeard (*r, 0.7); r->host.playing = false; stepsHeard (*r, 0.1); r->host.playing = true; r->host.ppq = 0; auto v = stepsHeard (*r, 0.3); check (v[0] == 0 && v[1] == 1, "Stop and restart from bar 1 is back on step 1"); }
    { auto r = rig(); auto v1 = stepsHeard (*r, 0.5); r->host.bpm = 60; auto v2 = stepsHeard (*r, 0.5); const int before = (int) v1.size(), after = (int) v2.size(); check (before >= 4 && before <= 5 && after >= 2 && after <= 3 && r->p.engine.display.step == (int) std::floor ((r->host.ppq - 1e-3) * 4), "Tempo change 120 to 60 bpm keeps position (" + juce::String (before) + " / " + juce::String (after) + " steps per half second)"); }
    {   // One-beat loop, host does not split buffers and announces its loop points
        Rig r (48000, 512); r.host.tellLoop = r.host.looping = true; r.host.loopEnd = 1.0; bool ok = true; auto b2 = noise (48000, 4);
        juce::MidiBuffer m;
        for (int i = 0; i + 512 <= b2.getNumSamples(); i += 512) { float* c[] = { b2.getWritePointer (0, i), b2.getWritePointer (1, i) }; Buf q (c, 2, 512); r.p.processBlock (q, m);
            const double lastPos = std::fmod (r.host.ppq + 511 * 120 / (60.0 * 48000), 1.0); ok &= r.p.engine.display.step == (int) std::floor (lastPos * 4 + 1e-9);
            r.host.ppq = std::fmod (r.host.ppq + 512 * 120 / (60.0 * 48000), 1.0); }
        check (ok, "Loop boundary inside a buffer lands on the right step");
    }
    { auto r = rig(); r->host.playing = false; auto v = stepsHeard (*r, 0.5); check (v.size() == 1 && ! r->p.engine.display.running, "Host stopped: sequencer waits"); }
    { auto r = rig(); r->host.playing = false; r->set ("sync", 1); r->set ("freeRate", 10); auto v = stepsHeard (*r, 1.02); check (v.size() >= 10 && v.size() <= 11, "Free mode runs without transport (10 Hz: " + juce::String ((int) v.size()) + " steps per second)"); }
    { auto r = rig(); r->set ("run", 0); auto v = stepsHeard (*r, 0.5); check (v.size() == 1, "Run off stops the sequencer"); }
    { auto r = rig(); stepsHeard (*r, 0.7); r->p.engine.requestReset(); auto v = stepsHeard (*r, 0.01); check (v[0] == 0, "Reset makes the current position step 1"); }
    for (int note = 0; note < fs::kNumStepNotes; ++note)
    {
        const double expect = fs::kStepBeats[note]; auto r = rig(); r->host.bpm = expect > 1 ? 1900 : 480; r->set ("stepLength", (float) note); const auto v = stepsHeard (*r, 8 * expect * 60 / r->host.bpm + 0.002);
        if (v.size() != 9 || note % 6 == 0) check (v.size() == 9, juce::String ("Step length ") + fs::kStepNames[note] + ": " + juce::String (expect, 3) + " beats");
    }
    {   // automation of DIVISION and FEEL in a project from before 1.14
        bool all = true, rate = true; for (int d = 0; d < 6; ++d) for (int f = 0; f < 3; ++f)
        {
            const double expect = fs::oldStepBeats (d, f); all &= std::abs (fs::kStepBeats[fs::stepNoteFor (expect)] - expect) < 1e-12;
            for (int o = -100; o <= 100; ++o) { const float off = (float) o * 0.01f; const int v = (int) std::lround (juce::jlimit (0.0f, 1.0f, (float) d / 5.0f + off) * 5.0f); rate &= fs::shakenStep (expect, off) == fs::oldStepBeats (v, f); }
        }
        check (all, "Every step length of 1.13 is in the new list, bit for bit"); check (rate, "MILK-SHAKE on RATE lands on the same steps as in 1.13");
        auto r = rig(); r->host.bpm = 480; r->set ("stepLength", 24); stepsHeard (*r, 0.01); r->set ("division", 3); r->set ("feel", 1); const auto v = stepsHeard (*r, 8.0 / 3 * 60 / 480 + 0.002); r->set ("stepLength", 17); const auto w = stepsHeard (*r, 8 * 60.0 / 480 + 0.002);
        check (v.size() == 9 && w.size() == 9, "Old automation of DIVISION and FEEL still works, STEP takes over when it is touched");
        Rig a; auto xml = a.p.toXml (false); xml->setAttribute ("version", 3); auto* q = xml->getChildByName ("PARAMS"); q->removeAttribute ("stepLength"); q->setAttribute ("division", 2); q->setAttribute ("feel", 2); Rig b; b.p.fromXml (*xml, false); Rig c; c.p.fromXml (*xml, true);
        const auto note = [] (Rig& x) { return juce::String (fs::kStepNames[(int) x.p.apvts.getRawParameterValue ("stepLength")->load()]); }; check (note (b) == "1/4D" && note (c) == "1/4D", "Projects and presets from 1.13 open with the right step length");
    }

    // Skip muted steps
    const auto mute = [] (Rig& r, std::initializer_list<int> off) { for (int pat = 0; pat < 2; ++pat) for (int i : off) { auto st = r.p.patterns.get (pat, i - 1); st.enabled = false; r.p.patterns.set (pat, i - 1, st); } };
    { auto r = rig(); r->flat ({}); mute (*r, { 3, 7, 8 }); r->set ("skipMuted", 1); r->set ("length", 8); auto v = stepsHeard (*r, 1.3);
      check (v == std::vector<int> ({ 0, 1, 3, 4, 5, 0, 1, 3, 4, 5, 0 }) && r->p.engine.display.cycle == 5, "Skip Muted: 8 steps with 3 muted run as a cycle of 5: " + join (v)); }
    { auto r = rig(); r->flat ({}); mute (*r, { 2 }); r->set ("skipMuted", 1); r->set ("length", 4); r->set ("direction", 2); auto v = stepsHeard (*r, 1.1); check (v == std::vector<int> ({ 0, 2, 3, 2, 0, 2, 3, 2, 0 }), "Skip Muted with Ping Pong: " + join (v)); }
    { auto r = rig(); r->flat ({}); for (int i = 1; i <= 16; ++i) mute (*r, { i }); r->set ("skipMuted", 1); auto v = stepsHeard (*r, 0.6); check (v.size() == 5 && ! r->p.engine.display.stepPlays, "All steps muted: no crash, keeps counting"); }
    for (int mode : { 0, 1 })
    {   // one-bar loop, cycle of 13
        Rig r (48000, 48); r.flat ({}); mute (r, { 5, 9, 14 }); r.set ("skipMuted", 1); r.set ("restart", (float) mode); juce::MidiBuffer m; Buf q (2, 48); q.clear(); std::vector<int> v; int last = -1;
        for (int round = 0; round < 3; ++round) for (int k = 0; k < 2000; ++k) { r.host.ppq = k * 48 * 120 / (60.0 * 48000); r.p.processBlock (q, m); const int slot = (int) std::floor (r.host.ppq * 4 + 1e-6); if (slot != last) { last = slot; v.push_back (r.p.engine.display.step); } }
        const std::vector<int> order { 0, 1, 2, 3, 5, 6, 7, 9, 10, 11, 12, 14, 15 }; bool on = v.size() == 48, again = on; for (size_t i = 0; i < v.size(); ++i) { on &= v[i] == order[i % 13]; again &= v[i] == order[(i % 16) % 13]; }
        check (mode == 1 ? on : again, mode == 1 ? "13-step cycle in a one-bar loop: Step 1 On Play runs on through the loop" : "13-step cycle in a one-bar loop: Song Position starts over with the loop");
    }

    // Probability
    { auto r = std::make_unique<Rig> (48000.0, 64); fs::Step st; st.probability = 0.5f; r->flat (st); r->host.bpm = 960; int plays = 0, all = 0, last = -1; auto b3 = noise (48000, 20);
      r->run (b3, [&] (int) { const int q = (int) std::floor ((r->host.ppq - 1e-3) * 4); if (q != last) { last = q; ++all; plays += r->p.engine.display.stepPlays ? 1 : 0; } });
      const float ratio = (float) plays / (float) all; check (std::abs (ratio - 0.5f) < 0.06f, "50 % probability plays " + juce::String (100 * ratio, 1) + " % of " + juce::String (all) + " steps"); }
    { // loop of one bar: each round differs, but the same session is reproducible
      const auto rounds = [] { std::vector<int> v; Rig r (48000, 64); fs::Step st; st.probability = 0.5f; r.flat (st); juce::MidiBuffer m; Buf q (2, 64); q.clear();
          for (int round = 0; round < 6; ++round) { int bits = 0; for (r.host.ppq = 0; r.host.ppq < 4; r.host.ppq += 64 * 120 / (60.0 * 48000)) { r.p.processBlock (q, m); if (r.p.engine.display.stepPlays) bits |= 1 << r.p.engine.display.step; } v.push_back (bits); } return v; };
      const auto x = rounds(), y = rounds(); check (std::set<int> (x.begin(), x.end()).size() >= 5 && x == y, "Probability varies between loop rounds and repeats exactly after a restart"); }

    // Identical sound at any buffer size
    const auto render = [] (int block) { Rig r (48000, block); r.set ("direction", 4); { auto m = r.p.modulation(); m.slot[0].depth = 0.3f; r.p.setModulation (m); } r.set ("swing", 60); auto b4 = drums (48000, 4); r.run (b4); return b4; };
    const auto ref = render (64); float worst = -200;
    for (int bs : { 1, 37, 512, 2048 }) { auto o = render (bs); o.addFrom (0, 0, ref, 0, 0, ref.getNumSamples(), -1.0f); worst = std::max (worst, db (o.getRMSLevel (0, 0, o.getNumSamples()) / ref.getRMSLevel (0, 0, ref.getNumSamples()))); }
    check (worst < -60, "Sound does not depend on buffer size 1-2048 (difference " + juce::String (juce::roundToInt (worst)) + " dB)");
}

static void testClicks()
{
    section ("Click-free changes");
    // A click is broadband. A 100 Hz sine must stay free of energy above 6 kHz while steps jump.
    const auto highEnergy = [] (int transition, bool typesOnly)
    {
        Rig r; r.set ("transition", (float) transition); r.set ("character", 0); r.set ("rest", 2);
        fs::Pattern p; for (int i = 0; i < 16; ++i) { auto& s = p[(size_t) i]; s.resonance = 0.2f; s.type = typesOnly ? i % 5 : 0; s.cutoff = fs::hzToNorm (typesOnly ? 1000.0f : i % 2 ? 300.0f : 6000.0f); }
        r.p.patterns.set (0, p); auto b = sine (100, 48000, 2, 0.5f); r.run (b);
        const auto c = juce::dsp::IIR::Coefficients<float>::makeHighPass (48000, 6000);
        juce::dsp::IIR::Filter<float> f1 (c), f2 (c); float peak = 0;
        for (int i = 0; i < b.getNumSamples(); ++i) { const float y = f2.processSample (f1.processSample (b.getSample (0, i))); if (i > 4800) peak = std::max (peak, std::abs (y)); }
        return db (peak);
    };
    const char* names[] = { "Instant", "Smooth", "Glide" };
    for (int t = 0; t < 3; ++t) { const float c = highEnergy (t, false), y = highEnergy (t, true); check (c < -45 && y < -45, juce::String (names[t]) + ": cutoff jumps " + juce::String (juce::roundToInt (c)) + " dBFS, type changes " + juce::String (juce::roundToInt (y)) + " dBFS above 6 kHz"); }
    { Rig r; auto b = sine (100, 48000, 1, 0.5f); int k = 0; r.run (b, [&] (int) { ++k; r.set ("character", (float) (k / 10 % 4)); r.set ("morph", k / 7 % 2 ? 100.0f : 0.0f); r.set ("mix", k / 5 % 2 ? 100.0f : 30.0f); });
      check (finite (b) && b.getMagnitude (0, b.getNumSamples()) < 1.42f, "Rapid character, morph and mix changes stay clean"); }
}

static float distance (const fs::Pattern& a, const fs::Pattern& b)
{
    float d = 0; for (size_t i = 0; i < 16; ++i) d += std::abs (a[i].cutoff - b[i].cutoff) + 0.3f * std::abs (a[i].resonance - b[i].resonance) + (a[i].type != b[i].type ? 0.15f : 0) + (a[i].enabled != b[i].enabled ? 0.2f : 0); return d / 16;
}
static void testGenerators()
{
    section ("Generators, morph, modulation");
    bool same = true, valid = true, differ = true; 
    const auto good = [] (const fs::Pattern& p) { int on = 0; for (auto s : p) { auto t = s; t.sanitise(); if (! (t == s)) return false; on += s.enabled; } return on >= 8; };
    for (int st = 0; st < 5; ++st) for (uint64_t s = 1; s <= 200; ++s) { const auto a = fs::randomize ((fs::RandomStyle) st, s); same &= a == fs::randomize ((fs::RandomStyle) st, s); valid &= good (a); differ &= ! (a == fs::randomize ((fs::RandomStyle) st, s + 1)); }
    for (int st = 0; st < 8; ++st) for (uint64_t s = 1; s <= 200; ++s) { const auto a = fs::generateCharacter ((fs::CharacterStyle) st, s); same &= a == fs::generateCharacter ((fs::CharacterStyle) st, s); valid &= good (a); differ &= ! (a == fs::generateCharacter ((fs::CharacterStyle) st, s + 1)); }
    check (same, "Same seed gives the same pattern (13 styles, 200 seeds each)"); check (differ, "Different seeds give different patterns"); check (valid, "All generated patterns are valid and at least half full");

    float dist[4] = {}, unrelated = 0; const float amt[] = { 0, 0.2f, 0.5f, 1.0f }; bool inside = true;
    for (uint64_t s = 1; s <= 200; ++s) { const auto src = fs::generateCharacter ((fs::CharacterStyle) (s % 8), s); for (int k = 0; k < 4; ++k) dist[k] += distance (src, fs::stitch (src, amt[k], 0, 15, s)) / 200;
        unrelated += distance (src, fs::generateCharacter ((fs::CharacterStyle) ((s + 3) % 8), s + 7)) / 200; const auto part = fs::stitch (src, 1, 4, 7, s); for (size_t i = 0; i < 16; ++i) if (i < 4 || i > 7) inside &= part[i] == src[i]; }
    check (dist[0] <= 0 && dist[1] > 0 && dist[1] < dist[2] && dist[2] < dist[3] && dist[3] < unrelated, "Stitch grows with Variation and stays closer than a foreign pattern: " + juce::String (dist[1], 3) + " / " + juce::String (dist[2], 3) + " / " + juce::String (dist[3], 3) + " vs " + juce::String (unrelated, 3));
    check (inside, "Stitch changes only the chosen section");
    { bool same2 = true, ok2 = true, full = true; float dd[5] = {}; std::set<std::string> names; std::set<int> hits; size_t longest = 0;
      for (uint64_t s = 1; s <= 300; ++s) for (int st = 0; st < fs::kNumStyles; ++st) { const auto src = fs::generateCharacter ((fs::CharacterStyle) (s % 8), s); const float am[] = { 0, 0.25f, 0.5f, 0.75f, 1 };
          for (int k = 0; k < 5; ++k) { const auto g = fs::grow (src, st, am[k], s + 1); same2 &= g == fs::grow (src, st, am[k], s + 1); dd[k] += distance (src, g) / (300.0f * fs::kNumStyles); int onCount = 0; for (auto x : g) onCount += x.enabled; ok2 &= onCount >= 5; if (k == 4) full &= g == fs::grow ({}, st, 1, s + 1); }
          const auto n = fs::funkyName (st, s); names.insert (n); longest = std::max (longest, n.size()); same2 &= n == fs::funkyName (st, s); }
      check (same2 && ok2 && full, "Randomize: 12 styles, reproducible, full amount ignores the old pattern"); check (dd[0] <= 0 && dd[1] < dd[2] && dd[2] < dd[3] && dd[3] < dd[4] && dd[1] > 0, "Amount 0 / 25 / 50 / 75 / 100 % changes " + juce::String (dd[0], 2) + " / " + juce::String (dd[1], 2) + " / " + juce::String (dd[2], 2) + " / " + juce::String (dd[3], 2) + " / " + juce::String (dd[4], 2));
      check (names.size() > 2500 && longest <= 30, juce::String ((int) names.size()) + " different names in 3600, longest " + juce::String ((int) longest) + " characters: " + fs::funkyName (0, 1) + ", " + fs::funkyName (0, 2) + ", " + fs::funkyName (0, 3) + ", " + fs::funkyName (0, 4) + ", " + fs::funkyName (0, 5)); }

    const auto level = [] (float morph, std::function<void (Rig&)> extra = {}, float amp = 0.1f) { Rig r; r.set ("character", 0); fs::Step a, b; a.cutoff = fs::hzToNorm (200); b.cutoff = fs::hzToNorm (12800); a.resonance = b.resonance = 0;
        fs::Pattern pa, pb; pa.fill (a); pb.fill (b); r.p.patterns.set (0, pa); r.p.patterns.set (1, pb); r.set ("morph", morph); if (extra) extra (r); auto x = sine (1600, 48000, 1, amp); const float in = rmsTail (x); r.run (x); return db (rmsTail (x) / in); };
    const float m0 = level (0), m50 = level (50), m100 = level (100); check (m0 < -30 && m50 < -1.5f && m50 > -5 && m100 > -0.5f, "Morph 0 / 50 / 100 %: " + juce::String (m0, 1) + " / " + juce::String (m50, 1) + " / " + juce::String (m100, 1) + " dB (50 % sits at the octave midpoint)");
    const auto follow = [] (int target) { return [target] (Rig& r) { auto m = r.p.modulation(); m.slot[0].shape = milkshake::Follow; m.slot[0].sync = false; m.slot[0].rate = 0.6f; m.slot[0].target = target; m.slot[0].depth = target == fs::mtMorph ? 1.0f : 0.5f; r.p.setModulation (m); r.set ("envSens", 20); }; };
    const float e = level (0, follow (fs::mtCutoff)), em = level (0, follow (fs::mtMorph)), quiet = level (0, follow (fs::mtCutoff), 0.001f);
    check (e > m0 + 15 && em > m0 + 25 && quiet < m0 + 3, "FOLLOW opens cutoff (" + juce::String (e, 1) + " dB) and morph (" + juce::String (em, 1) + " dB), quiet input does not (" + juce::String (quiet, 1) + " dB)");
}

static void testMilkshake()
{
    section ("MILKSHAKE");
    using namespace milkshake;
    const auto src = drums (48000, 4);
    const auto render = [&] (std::function<void (Settings&)> change, int block = 256, std::function<void (Rig&)> extra = {})
    {
        Rig r (48000, block); fs::Pattern p = fs::generateCharacter (fs::CharacterStyle::Groove, 3); for (auto& s : p) { s.gate = 0.5f; s.resonance = 0.5f; } r.p.patterns.set (0, p);
        r.p.patterns.set (1, fs::generateCharacter (fs::CharacterStyle::Industrial, 3)); r.set ("transition", 2); if (extra) extra (r);
        auto s = r.p.modulation(); change (s); r.p.setModulation (s); r.restart(); Buf x (src); r.run (x); return x;
    };
    const auto diff = [] (const Buf& a, const Buf& b) { Buf d (a); float n = a.getRMSLevel (0, 0, a.getNumSamples()); d.addFrom (0, 0, b, 0, 0, b.getNumSamples(), -1.0f); return db (d.getRMSLevel (0, 0, d.getNumSamples()) / n); };
    const auto plain = render ([] (Settings&) {});
    check (diff (plain, render ([] (Settings& s) { for (auto& m : s.slot) { m.shape = Random; m.rate = 0.9f; } })) <= -199, "All depths at 0: shapes and rates change nothing, bit for bit");
    juce::StringArray quiet;
    for (int t = 0; t < fs::kNumOwnTargets; ++t) { const auto o = render ([t] (Settings& s) { s.slot[0].target = t; s.slot[0].shape = t == fs::mtLength ? SawUp : Wander; s.slot[0].rate = rateForBeats (t == fs::mtLength ? 4 : 1); s.slot[0].depth = t == fs::mtMix || t == fs::mtLength ? -1.0f : 0.8f; }); const float d = diff (plain, o); if (d < -30 || ! finite (o)) quiet.add (juce::String (fs::kTargetNames[t]) + " " + juce::String (d, 1)); }
    check (quiet.isEmpty(), "Every target changes the sound " + quiet.joinIntoString (", "));
    quiet.clear(); for (int sh = 0; sh < kNumShapes; ++sh) if (diff (plain, render ([sh] (Settings& s) { s.slot[2].target = fs::mtCutoff; s.slot[2].shape = sh; s.slot[2].depth = 0.6f; })) < -25) quiet.add (kShapeNames[sh]);
    check (quiet.isEmpty(), "Every shape changes the sound " + quiet.joinIntoString (", "));
    { const auto direct = render ([] (Settings& s) { s.slot[0].target = fs::mtDrive; s.slot[0].depth = 0.5f; }), cell = render ([] (Settings& s) { s.slot[0].target = fs::mtCutoff; s.slot[0].extra[fs::mtDrive] = 0.5f; }); check (diff (direct, cell) <= -199, "A table field works exactly like the main target"); }
    { const auto one = [] (Settings& s) { s.slot[0].target = fs::mtCutoff; s.slot[0].depth = 0.6f; s.slot[0].shape = Sine; }; const auto a = render (one); check (diff (a, render ([&] (Settings& s) { one (s); s.slot[7].target = fs::depthOf (0); s.slot[7].depth = 1; s.slot[7].shape = Square; s.slot[7].rate = 0.6f; })) > -30, "MOD1 DEPTH: modulator 8 moves modulator 1");
      juce::StringArray dead; for (int from = 0; from < kMods; ++from) for (int to : { 0, 3, 7 }) for (bool depth : { false, true }) { const auto base = [&] (Settings& s) { s.slot[to].target = fs::mtCutoff; s.slot[to].depth = 0.5f; s.slot[to].shape = Triangle; }; const auto more = render ([&] (Settings& s) { base (s); s.slot[from].extra[depth ? fs::depthOf (to) : fs::rateOf (to)] = 0.6f; if (from != to) s.slot[from].shape = SawUp; }); if (diff (render (base), more) < -40 || ! finite (more)) dead.add (juce::String (from + 1) + (depth ? "D" : "R") + juce::String (to + 1)); }
      check (dead.isEmpty(), "Every modulator reaches RATE and DEPTH of every other one, and its own " + dead.joinIntoString (" ")); }
    { const auto busy = [] (Settings& s) { s = fs::randomModulation (11); s.slot[5].shape = Hit; s.slot[5].target = fs::mtRelease; s.slot[5].depth = 0.7f; s.slot[6].shape = Dice; s.slot[6].target = fs::mtOutput; s.slot[6].depth = 0.5f; s.slot[1].sync = false; }; const auto ref = render (busy, 64); float w = -200; for (int bs : { 1, 37, 512, 2048 }) w = std::max (w, diff (ref, render (busy, bs))); check (w < -45, "Modulated sound does not depend on buffer size beyond single-sample rounding (difference " + juce::String (juce::roundToInt (w)) + " dB)"); }
    { // SYNC phase follows the song position
      Rig r (48000, 32); auto s = r.p.modulation(); s.slot[0].shape = SawUp; s.slot[0].rate = rateForBeats (4); s.slot[0].depth = 1; r.p.setModulation (s); r.restart(); bool ok = true; juce::MidiBuffer m; Buf q (2, 32); q.clear();
      for (double at : { 0.0, 9.0, 2.5, 101.25 }) for (double bpm : { 120.0, 174.0 }) { r.host.bpm = bpm; r.host.ppq = at; for (int k = 0; k < 40; ++k) { r.p.processBlock (q, m); r.host.ppq += 32 * bpm / (60 * 48000.0); } const double ph = std::fmod (r.host.ppq, 4.0) / 4; ok &= std::abs (r.p.engine.display.modOut[0].load() - (float) (2 * ph - 1)) < 0.03f; }
      check (ok, "SYNC stays on the song position after jumps and tempo changes"); }
    { Rig r (48000, 16); auto s = r.p.modulation(); s.slot[2].shape = Hit; s.slot[2].rate = rateForBeats (0.25); s.slot[2].depth = 1; r.p.setModulation (s); fs::Step st; r.flat (st); auto odd = r.p.patterns.get (0); for (size_t i = 1; i < 16; i += 2) odd[i].enabled = false; r.p.patterns.set (0, odd); r.restart(); int hits = 0; float last = 0; auto b = noise (48000, 2); r.run (b, [&] (int) { const float v = r.p.engine.display.modOut[2]; if (v > last + 0.3f) ++hits; last = v; }); check (hits == 8, "HIT fires once per played step, not on muted ones (" + juce::String (hits) + " of 8)"); }
    { Rig a; a.p.setModulation (fs::randomModulation (5)); auto s = a.p.modulation(); s.slot[3].extra[fs::mtMix] = -0.35f; s.slot[3].extra[8] = 0.2f; s.slot[3].extra[fs::rateOf (6)] = -0.45f; s.slot[4].target = fs::depthOf (4); s.slot[4].depth = 0.15f; a.p.setModulation (s); a.p.modOpen = true; a.p.uiScale = 0.8f; juce::MemoryBlock mb; a.p.getStateInformation (mb); Rig b; b.p.setStateInformation (mb.getData(), (int) mb.getSize()); const auto q = b.p.modulation(); bool ok = b.p.modOpen && std::abs (b.p.uiScale - 0.8f) < 0.001f;
      for (int m = 0; m < kMods; ++m) { const auto &x = s.slot[m], &y = q.slot[m]; ok &= x.shape == y.shape && x.target == y.target && x.sync == y.sync && std::abs (x.rate - y.rate) < 1e-4f && std::abs (x.depth - y.depth) < 1e-4f; for (int t = 0; t < fs::kNumTargets; ++t) ok &= std::abs (x.extra[t] - y.extra[t]) < 1e-4f; } check (ok, "Modulators, table, drawer and window size survive saving");
      const bool before = fs::isActive (b.p.modulation().slot[3]); for (size_t i = 0; i < b.p.presets.entries().size(); ++i) if (b.p.presets.entries()[i].name == "Metal Shop") b.p.presets.load ((int) i); bool any = false; for (const auto& m : b.p.modulation().slot) any |= fs::isActive (m); check (before && ! any, "Older presets without MILKSHAKE switch the modulation off"); }
    {   // ON: off sounds as if the modulator were not there, also when the left one pushes its depth
        const auto two = [] (Settings& s) { s.slot[0].target = fs::mtCutoff; s.slot[0].depth = 0.7f; s.slot[0].extra[fs::mtDrive] = 0.4f; s.slot[7].shape = Square; s.slot[7].target = fs::depthOf (0); s.slot[7].depth = 1; };
        const auto off = render (two, 256, [] (Rig& r) { r.p.setModOn (0, false); }), on = render (two);
        check (diff (plain, off) <= -199 && diff (plain, on) > -30, "ON off: no effect at all, bit for bit");
        Rig a; auto s = a.p.modulation(); two (s); a.p.setModulation (s); a.p.setModOn (0, false); a.p.setModOn (4, false); juce::MemoryBlock mb; a.p.getStateInformation (mb); Rig b; b.p.setStateInformation (mb.getData(), (int) mb.getSize()); const auto q = b.p.modulation().slot[0];
        const bool kept = ! b.p.modsOn()[0] && b.p.modsOn()[1] && ! b.p.modsOn()[4] && std::abs (q.depth - 0.7f) < 1e-4f && std::abs (q.extra[fs::mtDrive] - 0.4f) < 1e-4f;
        auto old = b.p.toXml (false); for (auto* e : old->getChildByName ("MILKSHAKE")->getChildIterator()) e->removeAttribute ("on"); b.p.fromXml (*old, false); bool all = true; for (bool o : b.p.modsOn()) all &= o;
        a.p.presets.load (0); bool preset = true; for (bool o : a.p.modsOn()) preset &= o;
        check (kept && all && preset, "ON survives saving and keeps the settings; missing in older projects and presets means on");
    }
    { bool ok = true, moves = true; for (uint64_t k = 1; k < 400; ++k) { const auto s = fs::randomModulation (k); int n = 0; std::set<int> used; for (const auto& m : s.slot) if (fs::isActive (m)) { ++n; used.insert (m.target); ok &= m.target != fs::mtOutput; } ok &= n >= 2 && n <= 5 && (int) used.size() == n; moves &= n > 0; } check (ok && moves, "RANDOM: 2 to 5 modulators on different targets, output level left alone"); }
    { heapCalls = 0; Rig r; r.p.setModulation (fs::randomModulation (3)); r.restart(); heapCalls = 0; auto b = noise (48000, 10); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run (b); const double ms = juce::Time::getMillisecondCounterHiRes() - t0; check (heapCalls == 0, "No heap use with modulation, CPU " + juce::String (ms / 100, 2) + " %"); }
    { float worst = -200; for (int t : { (int) fs::mtOutput, (int) fs::mtMix, (int) fs::mtCutoff }) { Rig r; r.flat ({}); r.set ("character", 0); auto s = r.p.modulation(); s.slot[0].target = t; s.slot[0].shape = Square; s.slot[0].rate = rateForBeats (1); s.slot[0].depth = t == fs::mtOutput ? 0.25f : 0.5f; r.p.setModulation (s); r.restart(); auto b = sine (100, 48000, 2, 0.4f); r.run (b); const auto c = juce::dsp::IIR::Coefficients<float>::makeHighPass (48000, 6000); juce::dsp::IIR::Filter<float> f1 (c), f2 (c); float pk = 0; for (int i = 0; i < b.getNumSamples(); ++i) { const float y = f2.processSample (f1.processSample (b.getSample (0, i))); if (i > 4800) pk = std::max (pk, std::abs (y)); } worst = std::max (worst, db (pk)); }
      check (worst < -45, "Square modulation does not click (" + juce::String (juce::roundToInt (worst)) + " dBFS above 6 kHz)"); }
}

/** RATE, SWING and LENGTH as targets, and projects from before 1.12. */
static void testNewTargets()
{
    section ("MILK-SHAKE on step rate, swing and length");
    using namespace milkshake;
    struct Heard { double at; int step; };
    const auto listen = [] (int target, int shape, float beats, float depth, int block, bool free = false, bool extraDice = false)
    {
        Rig r (48000, block); fs::Step st; r.flat (st); r.set ("stepLength", 24); r.set ("length", target == fs::mtLength ? 9 : 16); r.set ("sync", free ? 1.0f : 0.0f); r.set ("freeRate", 8);
        auto s = r.p.modulation(); s.slot[0].target = target; s.slot[0].shape = shape; s.slot[0].rate = rateForBeats (beats); s.slot[0].depth = depth; if (extraDice) s.slot[0].shape = Dice;
        r.p.setModulation (s); r.restart(); r.host.ppq = 0; std::vector<Heard> v; int last = -1; Buf q (2, block); juce::MidiBuffer m;
        for (int k = 0; k * block < 48000 * 16; ++k) { q.clear(); r.p.processBlock (q, m); const int now = r.p.engine.display.step; if (now != last) v.push_back ({ r.host.ppq, last = now }); r.host.ppq += block * 120 / (60 * 48000.0); }
        return v;
    };
    {   // LENGTH: starts over with every bar, steps stay on the grid
        const auto v = listen (fs::mtLength, SawDown, 16, 1.0f, 16); bool grid = true, bars = true; std::set<int> seen; std::set<int> firsts;
        for (const auto& h : v) { const double off = h.at * 4 - std::round (h.at * 4); grid &= std::abs (off) < 0.02; seen.insert (h.step); }
        for (int bar = 1; bar < 8; ++bar) { int at = -1; for (const auto& h : v) if (h.at <= bar * 4 + 0.02) at = h.step; bars &= at == 0; }
        check (grid && bars && seen.size() >= 10, "LENGTH moves (" + juce::String ((int) seen.size()) + " different steps heard), every bar starts with step 1, steps stay on the grid");
    }
    {   // SWING: even steps stay on the beat, odd ones move
        const auto v = listen (fs::mtSwing, Sine, 8, 1.0f, 16); bool even = true; double lo = 9, hi = 0; for (const auto& h : v) { const double p = h.at * 2, f = p - std::floor (p + 0.02); if (h.step % 2 == 0) even &= std::abs (f) < 0.02; else { lo = std::min (lo, f); hi = std::max (hi, f); } }
        check (even && lo < 0.52 && hi > 0.6, "SWING moves only every second step (" + juce::String (lo * 100, 0) + " to " + juce::String (hi * 100, 0) + " %)");
    }
    {   // RATE: at most one start for each step slot, never faster than the fastest note value
        for (bool dice : { false, true })
        {
            const auto v = listen (fs::mtRate, Triangle, 6, 1.0f, 16, false, dice); double closest = 9; std::set<int> lengths;
            for (size_t i = 1; i < v.size(); ++i) { const double d = v[i].at - v[i - 1].at; closest = std::min (closest, d); lengths.insert (juce::roundToInt (d * 8)); }
            check (closest > 0.115 && lengths.size() >= 3 && v.size() < 256 && v.size() > 10, juce::String (dice ? "RATE moved by DICE" : "RATE moved by TRIANGLE") + ": " + juce::String ((int) v.size()) + " steps in 8 bars, the closest " + juce::String (closest, 2) + " beats apart");
        }
        const auto v = listen (fs::mtRate, Sine, 8, 0.8f, 16, true); double lo = 9, hi = 0; for (size_t i = 2; i < v.size(); ++i) { const double d = v[i].at - v[i - 1].at; lo = std::min (lo, d); hi = std::max (hi, d); } check (hi > lo * 3, "RATE without HOST SYNC glides (" + juce::String (lo, 2) + " to " + juce::String (hi, 2) + " beats)");
    }
    {   // the same at every buffer size
        bool same2 = true; for (int target : { (int) fs::mtLength, (int) fs::mtSwing, (int) fs::mtRate }) { const auto a = listen (target, Wander, 3, 0.9f, 16), b = listen (target, Wander, 3, 0.9f, 512); std::vector<int> x, y; for (auto& h : b) y.push_back (h.step); size_t k = 0; for (auto& h : a) if (k < y.size() && h.step == y[k]) ++k; same2 &= k + 2 >= y.size(); }
        check (same2, "RATE, SWING and LENGTH move the same at 16 and 512 samples");
    }
    {   // project from 1.11
        Rig a; auto xml = a.p.toXml (false); xml->setAttribute ("version", 2); auto* list = xml->getChildByName ("MILKSHAKE"); int i = 0;
        for (auto* e : list->getChildIterator()) { e->setAttribute ("sync", i == 2 ? 0 : 1); e->setAttribute ("rate", (i + 4) / 15.0); if (i == 1) e->setAttribute ("target", "NEXT RATE"); if (i == 7) { e->setAttribute ("target", "NEXT DEPTH"); e->setAttribute ("toNextRate", -0.3); } if (i == 4) e->setAttribute ("toNextDepth", 0.6); ++i; }
        Rig b; const bool loaded = b.p.fromXml (*xml, false); const auto s = b.p.modulation(); bool rates = true; for (int m = 0; m < kMods; ++m) rates &= m == 2 ? std::abs (s.slot[m].rate - 6.0f / 15) < 1e-4f : std::abs (kNoteBeats[noteIndex (s.slot[m].rate)] - kNoteBeatsV1[m + 4]) < 1e-9;
        check (loaded && rates && s.slot[1].target == fs::rateOf (2) && s.slot[7].target == fs::depthOf (0) && std::abs (s.slot[7].extra[fs::rateOf (0)] + 0.3f) < 1e-4f && std::abs (s.slot[4].extra[fs::depthOf (5)] - 0.6f) < 1e-4f, "Projects from 1.11: note values and NEXT RATE, NEXT DEPTH arrive in the right place");
        const auto again = b.p.toXml (false); Rig c; c.p.fromXml (*again, false); bool stays = true; for (int m = 0; m < kMods; ++m) stays &= std::abs (c.p.modulation().slot[m].rate - s.slot[m].rate) < 1e-5f; check (stays, "Saved again, they are not converted twice");
    }
}

static void testOldModulation()
{
    section ("LFO and envelope settings from older versions");
    const auto convert = [] (const juce::String& attributes) { auto m = fs::defaultModulation(); fs::importOldModulation (*juce::parseXML ("<PARAMS " + attributes + "/>"), m); return m; };
    { const auto m = convert ("lfoShape='2' lfoDiv='5' lfoCutoff='40' lfoRes='-25'"); const auto& s = m.slot[0]; check (s.shape == milkshake::SawDown && s.sync && milkshake::kNoteBeats[milkshake::noteIndex (s.rate)] == 1.0 && s.target == fs::mtCutoff && std::abs (s.depth - 0.4f) < 1e-5f && std::abs (s.extra[fs::mtResonance] + 0.25f) < 1e-5f && ! fs::isActive (m.slot[1]), "Synced LFO on two targets becomes one modulator"); }
    { const auto m = convert ("lfoSync='0' lfoRate='3' lfoMorph='80'"); check (! m.slot[0].sync && std::abs (milkshake::rateHz (m.slot[0].rate) - 3) < 0.01 && std::abs (m.slot[0].depth - 1) < 1e-5f && std::abs (m.slot[1].depth - 0.6f) < 1e-5f && m.slot[1].target == fs::mtMorph, "Free LFO, strong morph is shared by two modulators"); }
    { const auto m = convert ("envCutoff='60' envRelease='200'"); check (m.slot[0].shape == milkshake::Follow && std::abs (m.slot[0].depth - 0.3f) < 1e-5f && std::abs (1.0 / milkshake::rateHz (m.slot[0].rate) - 0.6) < 0.01, "Envelope follower becomes FOLLOW"); }
    { const auto m = convert ("lfoShape='3' envAttack='50' lfoRate='9'"); bool any = false; for (const auto& s : m.slot) any |= fs::isActive (s); check (! any, "Unused LFO and envelope leave nothing behind"); }
}

static void testState()
{
    section ("Project state and presets");
    Rig a; juce::Random r (9); for (auto* p : a.p.getParameters()) p->setValueNotifyingHost (r.nextFloat());
    a.p.patterns.set (0, fs::randomize (fs::RandomStyle::Chaotic, 5)); a.p.patterns.set (1, fs::generateCharacter (fs::CharacterStyle::Broken, 6)); a.p.selectedStep = 7; a.p.editPattern = 1; a.p.seed = 4242; a.p.seedLocked = true;
    juce::MemoryBlock mb; a.p.getStateInformation (mb); Rig b; b.p.setStateInformation (mb.getData(), (int) mb.getSize());
    bool eq = true; for (int i = 0; i < a.p.getParameters().size(); ++i) { auto* q = a.p.getParameters()[i]; if (q->getName (20) == "Reset") continue; const bool sw = q->getNumSteps() == 2; const float va = q->getValue(), vb = b.p.getParameters()[i]->getValue(); if (sw ? (va > 0.5f) != (vb > 0.5f) : std::abs (va - vb) > 2e-3f) { eq = false; std::cout << "     " << q->getName (30) << std::endl; } }
    check (eq, "All " + juce::String (a.p.getParameters().size() - 1) + " parameters survive save and reload");
    const auto near = [] (const fs::Pattern& x, const fs::Pattern& y) { return distance (x, y) < 1e-5f; };
    check (near (a.p.patterns.get (0), b.p.patterns.get (0)) && near (a.p.patterns.get (1), b.p.patterns.get (1)) && b.p.selectedStep == 7 && b.p.editPattern == 1 && b.p.seed == 4242 && b.p.seedLocked, "Both patterns, seed and editor state survive");
    { bool alive = true; for (int k = 0; k < 200; ++k) { auto broken = mb; for (int j = 0; j < 6; ++j) broken[r.nextInt ((int) broken.getSize())] = (char) r.nextInt (256); if (k % 3 == 0) broken.setSize ((size_t) r.nextInt ((int) broken.getSize())); b.p.setStateInformation (broken.getData(), (int) broken.getSize()); auto n = noise (48000, 0.02); b.run (n); alive &= finite (n); } check (alive, "200 damaged project states cause neither crash nor bad audio"); }

    Rig p; const auto n = p.p.presets.entries().size(); int factory = 0; for (const auto& e : p.p.presets.entries()) factory += e.factory; { juce::StringArray names; std::map<juce::String, int> perCategory; for (const auto& e : p.p.presets.entries()) if (e.factory) { names.add (e.name); ++perCategory[e.category]; } const int all = names.size(); names.removeDuplicates (true); int fewest = 999; for (const auto& c : perCategory) fewest = std::min (fewest, c.second); check (factory > 0 && names.size() == all && fewest >= 5, juce::String (factory) + " factory presets, no name twice, " + juce::String ((int) perCategory.size()) + " categories with at least " + juce::String (fewest)); }
    const auto src = drums (48000, 8); const float srcRms = src.getRMSLevel (0, 0, src.getNumSamples()); juce::StringArray bad; float lo = 99, hi = -99;
    for (size_t i = 0; i < n; ++i)
    {
        Rig q; q.p.presets.load ((int) i); float l[2];
        for (int m = 0; m < 2; ++m) { if (m) q.set ("morph", 100); Buf x (src); q.restart(); q.host.ppq = 0; q.run (x); l[m] = db (x.getRMSLevel (0, 0, x.getNumSamples()) / srcRms);
            float diff = 0; const int lat = q.p.getLatencySamples(); for (int k = lat; k < x.getNumSamples(); ++k) { const float d = x.getSample (0, k) - src.getSample (0, k - lat); diff += d * d; }
            const float change = db (std::sqrt (diff / (float) x.getNumSamples()) / srcRms);
            if (! finite (x) || l[m] < -26 || l[m] > 7 || change < -36) bad.add (p.p.presets.entries()[i].name + (m ? " B " : " A ") + juce::String (l[m], 1) + "/" + juce::String (change, 1)); }
        lo = std::min (lo, l[0]); hi = std::max (hi, l[0]);
    }
    check (bad.isEmpty(), "Every preset sounds, on A and on B; level on drums " + juce::String (lo, 1) + " to " + juce::String (hi, 1) + " dB. " + bad.joinIntoString (", "));
    { const auto f = juce::File::getSpecialLocation (juce::File::tempDirectory).getChildFile ("fs test.filterfarm"); Rig s; s.p.presets.load (3); s.set ("glide", 33); check (s.p.presets.save (f), "User preset saved"); Rig t; check (t.p.presets.loadFile (f) && near (s.p.patterns.get (0), t.p.patterns.get (0)) && std::abs (t.p.apvts.getRawParameterValue ("glide")->load() - 33) < 0.01f, "User preset loads back identically"); f.deleteFile(); }
    {   // UNDO and REDO
        const auto wait = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (450); };
        Rig u; const auto all = [&u] { juce::String t; for (auto* q : u.p.getParameters()) t << q->getValue() << " "; for (int k = 0; k < 32; ++k) { const auto x = u.p.patterns.get (k / 16, k % 16); t << x.cutoff << x.type << (int) x.enabled << " "; } return t + u.p.presets.currentName() + juce::String (u.p.hood.mode.load()); };
        const auto turn = [&u] (const char* id, float v) { auto* q = u.p.apvts.getParameter (id); q->beginChangeGesture(); q->setValueNotifyingHost (q->convertTo0to1 (v)); q->endChangeGesture(); };
        wait(); u.p.history.reset(); const bool empty = ! u.p.history.canUndo() && ! u.p.history.canRedo(); std::vector<juce::String> was { all() };
        u.p.presets.load (12); wait(); was.push_back (all()); u.p.randomizePattern(); wait(); was.push_back (all()); turn ("mix", 40); wait(); was.push_back (all()); u.p.setModulation (fs::randomModulation (8)); wait(); was.push_back (all()); u.p.hood.mode = 2; u.p.patternChanged(); wait(); was.push_back (all());
        bool back = empty, forth = true; juce::StringArray names; for (int k = 4; k >= 0; --k) { names.add (u.p.undo()); back &= all() == was[(size_t) k]; } back &= ! u.p.history.canUndo() && u.p.undo().isEmpty(); for (int k = 1; k < 6; ++k) { u.p.redo(); forth &= all() == was[(size_t) k]; }
        check (back && forth, "UNDO and REDO: preset, RANDOMIZE, knob, MILK-SHAKE and board, one step each (" + names.joinIntoString (", ") + ")");
        u.set ("mix", 10); wait(); const bool quiet = u.p.redo().isEmpty(); u.p.history.reset(); u.set ("mix", 20); wait(); const bool automation = ! u.p.history.canUndo(); turn ("mix", 60); wait(); juce::MemoryBlock m; u.p.getStateInformation (m); u.p.setStateInformation (m.getData(), (int) m.getSize());
        check (quiet && automation && ! u.p.history.canUndo(), "Automation is no step, a loaded project starts with an empty list");
    }
}

static void testBoard()
{
    section ("Board under the plaque");
    const double sr = 48000; Rig r (sr, 300); r.p.presets.load (3); auto src = drums (sr, 8); { const auto n = sine (110, sr, 8, 0.12f); for (int c = 0; c < 2; ++c) src.addFrom (c, 0, n, c, 0, n.getNumSamples()); }
    const auto go = [&] (int mode, float hiss, const Buf& in) { r.p.hood.mode = mode; r.p.hood.noise = hiss; r.host.ppq = 0; r.restart(); Buf b (in); r.run (b); return b; }; const auto level = [] (const Buf& b) { return db (rmsTail (b)); };
    const auto clean = go (0, 0, src); const int c0 = heapCalls;
    for (int m : { 1, 2 }) { const auto y = go (m, 0, src); const float d = level (y) - level (clean); check (std::abs (d) < 2.5f && finite (y) && y.getMagnitude (0, y.getNumSamples()) < 1.6f, juce::String (copycow::Hood::modeName (m)) + " stays about as loud (" + juce::String (d, 1) + " dB)"); }
    Buf still (src); still.clear(); { const auto y = go (2, 1, still); check (y.getMagnitude (0, y.getNumSamples()) < 1e-5f, "NOISE is silent without music"); }
    { r.set ("bypass", 1); const auto a = go (0, 0, src), b = go (2, 1, src); float d = 0; for (int i = (int) sr; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (0, i) - b.getSample (0, i))); check (d == 0, "ON off: the board is off too"); r.set ("bypass", 0); }
    {   // no rumble below 25 Hz, and the bass stays
        const auto part = [&] (const Buf& b, double f) { double re = 0, im = 0; const int n0 = (int) (2 * sr), n1 = (int) (7 * sr); for (int i = n0; i < n1; ++i) { const double w = 0.5 - 0.5 * std::cos (6.283185307 * (i - n0) / (n1 - n0)); re += w * b.getSample (0, i) * std::cos (6.283185307 * f * i / sr); im += w * b.getSample (0, i) * std::sin (6.283185307 * f * i / sr); } return 4 * std::sqrt (re * re + im * im) / (n1 - n0); };
        FilterFarmProcessor::LowCut cut; cut.prepare (sr); const auto thru = [&] (double f) { Buf b = sine (f, sr, 8); cut.prepare (sr); cut.run (b.getWritePointer (0), b.getWritePointer (1), b.getNumSamples(), true); return db ((float) (part (b, f) / 0.25)); };
        const float low = thru (8), bass = thru (50), kick = thru (80); check (low < -18 && bass > -0.5f && kick > -0.2f, "Low cut behind the board: 8 Hz " + juce::String (low, 1) + " dB, 50 Hz " + juce::String (bass, 2) + " dB, 80 Hz " + juce::String (kick, 2) + " dB");
    }
    {   // switching does not click, whatever the block size
        Rig q (sr, 128); q.flat ([] { fs::Step s; s.cutoff = 1; s.resonance = 0; return s; }()); auto b = sine (220, sr, 3, 0.4f); q.run (b, [&] (int at) { const int k = at / 9600; q.p.hood.mode = k % 3; q.p.hood.noise = 0; }); float jump = 0; for (int i = 4800; i < b.getNumSamples() - 1; ++i) jump = std::max (jump, std::abs (b.getSample (0, i + 1) - 2 * b.getSample (0, i) + b.getSample (0, i - 1))); check (jump < 0.02f, "Switching the board does not click (" + juce::String (jump, 4) + ")");
    }
    check (heapCalls == c0, "The board needs no memory in the audio thread");
    {   // saved with the project, not with presets
        Rig a; a.p.hood.mode = 2; a.p.hood.noise = 0.4f; juce::MemoryBlock m; a.p.getStateInformation (m); a.p.presets.load (5); a.p.randomizePattern(); const bool stays = a.p.hood.mode == 2 && a.p.hood.noise > 0.39f; Rig b; b.p.setStateInformation (m.getData(), (int) m.getSize()); const bool back = b.p.hood.mode == 2 && std::abs (b.p.hood.noise - 0.4f) < 1e-4f;
        auto old = a.p.toXml (false); old->getChildByName ("EDITOR")->removeAttribute ("hoodMode"); old->getChildByName ("EDITOR")->removeAttribute ("hoodNoise"); b.p.fromXml (*old, false); check (stays && back && b.p.hood.mode == 0 && b.p.hood.noise == 0 && ! a.p.toXml (true)->toString().contains ("hood"), "Board: saved in the project, left alone by presets and RANDOMIZE, CLEAN in older projects");
    }
}

static void testRealtime()
{
    section ("Real-time behaviour");
   #if JUCE_LINUX
    { heapCalls = 0; watchHeap = true; { std::vector<int> v (100); juce::ignoreUnused (v); } watchHeap = false; const bool works = heapCalls > 0; heapCalls = 0;
      Rig r; r.set ("direction", 3); auto b = noise (48000, 4); r.run (b); check (works && heapCalls == 0, "No heap use in the audio callback (" + juce::String (heapCalls.load()) + " calls in 750 blocks)"); }
   #endif
    for (double sr : { 48000.0, 96000.0 })
    {
        Rig r (sr, 128); r.p.patterns.set (0, fs::randomize (fs::RandomStyle::Chaotic, 3)); auto b = noise (sr, 30);
        // Best of three: the machine may be busy with other things
        Buf z (2, (int) (sr * 30)); double ms = 1.0e9, mz = 1.0e9;
        const auto timed = [&r] (Buf& x) { const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run (x); return juce::Time::getMillisecondCounterHiRes() - t0; };
        for (int k = 0; k < 3; ++k) { auto copy = b; ms = std::min (ms, timed (copy)); z.clear(); mz = std::min (mz, timed (z)); }
        check (ms < 1500, "CPU at " + juce::String (sr / 1000) + " kHz: " + juce::String (ms / 300.0, 2) + " % of one core on this machine");
        check (mz < ms * 1.5, "Silence costs no extra CPU, so no denormals (" + juce::String (mz / 300.0, 2) + " %)");
    }
    {   // Interface thread edits everything while audio runs
        Rig r; std::atomic<bool> stop { false }; bool ok = true;
        std::thread audio ([&] { while (! stop) { auto b = noise (48000, 0.1); r.run (b); ok &= finite (b); } });
        for (int i = 0; i < 1500; ++i) { r.p.randomStyle = i % fs::kNumStyles; r.p.randomAmount = (float) (i % 5) * 0.25f; r.p.randomizePattern(); r.set ("skipMuted", (float) (i / 7 % 2)); if (i % 50 == 0) r.p.presets.load (i * 7 % 420); juce::MemoryBlock m; if (i % 20 == 0) r.p.getStateInformation (m); juce::Thread::sleep (1); }
        stop = true; audio.join(); check (ok, "Audio stays valid while 1500 generator and preset actions run in parallel");
    }
}

static void testEditor (const juce::String& folder)
{
    section ("Interface");
    Rig r; for (size_t i = 0; i < r.p.presets.entries().size(); ++i) if (r.p.presets.entries()[i].name == "Three Three Two") r.p.presets.load ((int) i);
    std::unique_ptr<juce::AudioProcessorEditor> ed (r.p.createEditorAndMakeActive());
    const auto pump = [&] (int ms) { juce::MessageManager::getInstance()->runDispatchLoopUntil (ms); };
    const auto shot = [&] (const juce::String& name, float scale = 1.5f) { if (folder.isEmpty()) return; const auto img = ed->createComponentSnapshot (ed->getLocalBounds(), true, scale); juce::File f (juce::File::getCurrentWorkingDirectory().getChildFile (folder).getChildFile (name + ".png")); f.getParentDirectory().createDirectory(); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (img, o); };
    auto b = noise (48000, 0.9); r.run (b); ed->setSize (theme::width, theme::height); pump (400); shot ("editor-A");
    ed->setSize (theme::width, theme::height); pump (50); check (ed->getWidth() == theme::width, "Opens at " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));

    juce::Component* content = ed->getChildComponent (0); StepGrid* grid = nullptr; std::map<juce::String, juce::Button*> buttons;
    for (auto* c : content->getChildren()) { if (auto* g = dynamic_cast<StepGrid*> (c)) grid = g; if (auto* t = dynamic_cast<juce::Button*> (c)) buttons[t->getButtonText()] = t; }
    const auto mouse = [&] (juce::Point<float> at, juce::Point<float> down) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, grid, grid, now, down, now, 1, false); };
    const float w = (float) (grid->getWidth() - theme::gutter) / 16.0f; const auto x = [&] (int step) { return (float) theme::gutter + w * ((float) step + 0.5f); };

    juce::Point<float> from { x (0), 118 }, to { x (9), 58 };
    grid->mouseDown (mouse (from, from)); for (int k = 1; k <= 3; ++k) grid->mouseDrag (mouse (from + (to - from) * ((float) k / 3), from)); grid->mouseUp (mouse (to, from));
    bool rising = true; const auto p = r.p.patterns.get (0); for (size_t i = 1; i < 10; ++i) rising &= p[i].cutoff > p[i - 1].cutoff; check (rising && r.p.selectedStep == 9, "One sweep draws a cutoff ramp across ten steps");
    const bool was = p[4].enabled; juce::Point<float> head { x (4), 10 }; grid->mouseDown (mouse (head, head)); grid->mouseUp (mouse (head, head)); check (r.p.patterns.get (0, 4).enabled != was && r.p.selectedStep == 4, "Clicking a number switches the step and selects it");
    { const auto z = r.p.patterns.get (0); pump (450); r.p.undo(); check (! (z == r.p.patterns.get (0)), "UNDO takes back what was drawn"); } const auto q = r.p.patterns.get (0); const auto oldName = r.p.presets.currentName(); for (int k = 0; k < 3; ++k) { buttons["Randomize"]->onClick(); pump (450); } const auto funky = r.p.presets.currentName(); check (! (q == r.p.patterns.get (0)) && funky != oldName, "Randomize button, new name: " + funky); r.p.undo(); r.p.undo(); r.p.undo(); check (q == r.p.patterns.get (0) && r.p.presets.currentName() == oldName, "Three Randomize actions undone, name included");
    const auto value = [&] (const char* id) { return r.p.apvts.getRawParameterValue (id)->load(); };
    const auto press = [&] (const char* n) { auto* t = buttons[n]; t->setToggleState (! t->getToggleState(), juce::dontSendNotification); t->onClick(); };
    press ("On"); const bool off = value ("bypass") > 0.5f; press ("On"); press ("Skip Muted"); const bool skip = value ("skipMuted") > 0.5f; press ("Skip Muted"); press ("Host Sync"); const bool freeRun = value ("sync") > 0.5f; press ("Host Sync");
    check (off && skip && value ("bypass") < 0.5f && freeRun && value ("sync") < 0.5f, "ON, SKIP MUTED and HOST SYNC control the right parameters");
    int clashes = 0, controls = 0; for (auto* a : content->getChildren()) { if (! a->isVisible() || (dynamic_cast<juce::ComboBox*> (a) == nullptr && dynamic_cast<juce::TextButton*> (a) == nullptr)) continue; ++controls; for (auto* c : content->getChildren()) if (c != a && c->isVisible() && (dynamic_cast<juce::ComboBox*> (c) != nullptr || dynamic_cast<juce::TextButton*> (c) != nullptr) && a->getBounds().intersects (c->getBounds())) ++clashes; }
    check (clashes == 0 && controls > 20, juce::String (controls) + " display fields do not overlap");
    { juce::Image img (juce::Image::ARGB, 1240, 812, true); const auto t0 = juce::Time::getMillisecondCounterHiRes(); for (int i = 0; i < 20; ++i) { juce::Graphics g (img); grid->paintEntireComponent (g, false); } check ((juce::Time::getMillisecondCounterHiRes() - t0) / 20 < 12.0, "Drawing the step grid takes " + juce::String ((juce::Time::getMillisecondCounterHiRes() - t0) / 20, 1) + " ms"); }
    buttons["Randomize"]->onClick(); { auto z = r.p.patterns.get (0); z[2].enabled = z[6].enabled = z[13].enabled = false; r.p.patterns.set (0, z); } r.p.selectedStep = 6; r.set ("skipMuted", 1); r.set ("morph", 0); b = noise (48000, 0.6); r.run (b); r.set ("bypass", 0); pump (400); shot ("editor-B"); r.set ("bypass", 1); pump (400); shot ("editor-off");
    r.set ("bypass", 0);
    {   // drawer
        buttons["Milkshake"]->onClick(); pump (60); Drawer* dr = nullptr; for (auto* c : content->getChildren()) if (auto* d = dynamic_cast<Drawer*> (c)) dr = d;
        check (dr != nullptr && dr->isVisible() && r.p.modOpen && std::abs ((float) ed->getWidth() / (float) ed->getHeight() - 1670.0f / 902.0f) < 0.01f, "MOD opens the drawer, window " + juce::String (ed->getWidth()) + " x " + juce::String (ed->getHeight()));
        juce::Component* scr = nullptr; std::map<juce::String, juce::Button*> db2; for (auto* c : dr->getChildren()) { if (c->getTitle() == "Milkshake display") scr = c; if (auto* b2 = dynamic_cast<juce::Button*> (c)) db2[b2->getButtonText()] = b2; }
        const auto ev = [&] (float px, float py, float dy = 0) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { px, py }, juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, scr, scr, now, { px, py + dy }, now, 1, dy != 0); };
        const auto click = [&] (float px, float py) { scr->mouseDown (ev (px, py)); scr->mouseUp (ev (px, py)); };
        const auto rowAt = [] (int m, float y) { return 28.0f + 90.0f * (float) m + y; };
        click (200, rowAt (1, 35)); const bool freeNow = ! r.p.modulation().slot[1].sync; click (90, rowAt (1, 30)); click (40, 36 + 2 * 36 + 12); const int shaped = r.p.modulation().slot[1].shape;
        click (200, rowAt (1, 55)); click (180, 36 + 3 * 36 + 12); const auto timed = r.p.modulation().slot[1];
        check (freeNow && shaped == milkshake::Square && timed.sync && milkshake::kNoteBeats[milkshake::noteIndex (timed.rate)] == 4.0, "Display: SYNC switches, the shape list picks SQUARE, the time list picks 1/1");
        click (200, 14); using Scr = Drawer::Screen; const auto fx = [] (int m) { return Scr::gridL + Scr::gridCol * ((float) m + 0.5f); }; const auto fy = [] (int tg) { return Scr::head + Scr::gridRow * ((float) tg + 0.5f); };
        click (fx (0), fy (2)); auto s0 = r.p.modulation().slot[0]; const bool main = s0.target == 2 && std::abs (s0.depth - 0.4f) < 0.01f; click (fx (0), fy (6)); scr->mouseDown (ev (fx (0), fy (6))); scr->mouseDrag (ev (fx (0), fy (6) + 88, -88)); scr->mouseUp (ev (fx (0), fy (6) + 88, -88)); s0 = r.p.modulation().slot[0];
        check (main && std::abs (s0.extra[6] + 0.4f) < 0.02f, "Table: first field becomes the main target, second is an extra, dragging changes it");
        scr->mouseDoubleClick (ev (fx (0), fy (6))); check (std::abs (r.p.modulation().slot[0].extra[6]) < 0.001f, "Table: double-click clears a field");
        r.p.setModulation (fs::randomModulation (8)); auto sm = r.p.modulation(); sm.slot[0].extra[1] = 0.3f; sm.slot[2].extra[6] = -0.4f; r.p.setModulation (sm); ed->setSize (1670, 902);
        r.set ("skipMuted", 0); for (int k = 0; k < 70; ++k) { auto bb = drums (48000, 0.033); r.run (bb); pump (34); } shot ("drawer-table", 1.5f); click (30, 14); for (int k = 0; k < 70; ++k) { auto bb = drums (48000, 0.033); r.run (bb); pump (34); } shot ("drawer", 1.5f); click (110, rowAt (0, 78)); pump (40); shot ("drawer-pick", 1.0f); click (210, 14); click (200, rowAt (0, 55)); pump (40); shot ("drawer-times", 1.0f); click (210, 14);
        {   // ON and MAP
            MapLayer* map = nullptr; for (auto* c : content->getChildren()) if (auto* m = dynamic_cast<MapLayer*> (c)) map = m;
            const auto keyOn = [&] (int m) { click (20, rowAt (m, 78)); }; const auto keyMap = [&] (int m) { click (50, rowAt (m, 78)); };
            const auto press2 = [&] (juce::Point<float> at, bool shift) { const auto now = juce::Time::getCurrentTime(); const juce::ModifierKeys k (juce::ModifierKeys::leftButtonModifier | (shift ? juce::ModifierKeys::shiftModifier : 0)); map->mouseDown (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, k, 1.0f, 0, 0, 0, 0, map, map, now, at, now, 1, false)); };
            const auto backup = r.p.modulation(); keyOn (2); const bool off1 = ! r.p.modsOn()[2]; pump (80); shot ("drawer-off", 1.0f); keyOn (2); check (off1 && r.p.modsOn()[2], "ON switches a modulator off and on, its settings stay");
            r.p.setModulation (fs::defaultModulation()); keyOn (5); const bool wakes = r.p.modsOn()[5] && std::abs (r.p.modulation().slot[5].depth - 0.4f) < 0.01f; keyOn (5); const bool thenOff = ! r.p.modsOn()[5] && std::abs (r.p.modulation().slot[5].depth - 0.4f) < 0.01f; r.p.setModulation (fs::defaultModulation()); keyOn (5); check (wakes && thenOff && r.p.modsOn()[5] && std::abs (r.p.modulation().slot[5].depth - 0.4f) < 0.01f, "ON without effect starts at +40 %, with effect it only switches");
            r.p.setModulation (fs::defaultModulation()); for (int k = 0; k < 60; ++k) { auto bb = drums (48000, 0.033); r.run (bb); pump (34); } shot ("drawer-idle", 1.0f);
            bool each = true, shifted = true, front = true, released = true; juce::StringArray missed;
            for (int m = 0; m < 8; ++m) for (int t = 0; t < fs::kNumTargets; ++t)
            {
                r.p.setModulation (fs::defaultModulation()); r.p.setModOn (m, false);
                keyMap (m); const auto at = map->spot (t).first; front &= content->getComponentAt (at) == map;
                press2 (at, false); const auto s1 = r.p.modulation().slot[m]; if (s1.target != t || std::abs (s1.depth - 0.4f) > 0.01f || ! r.p.modsOn()[(size_t) m] || map->mod >= 0 || map->isVisible()) { each = false; missed.add (juce::String (m + 1) + fs::kTargetNames[t]); }
                const int more = (t + 3) % fs::kNumTargets; keyMap (m); press2 (map->spot (more).first, true); const auto s2 = r.p.modulation().slot[m]; shifted &= s2.target == t && std::abs (s2.extra[more] - 0.4f) < 0.01f && map->mod == m;
                press2 (map->spot (more).first, false); auto s3 = r.p.modulation().slot[m]; released &= s3.target == t && std::abs (s3.extra[more]) < 0.001f && map->mod == m; press2 (at, false); released &= ! fs::isActive (r.p.modulation().slot[m]) && map->mod == m;
                press2 (map->spot (more).first, false); s3 = r.p.modulation().slot[m]; shifted &= s3.target == more && std::abs (s3.extra[more]) < 0.001f && map->mod < 0;
            }
            check (each && front, "MAP reaches all " + juce::String (fs::kNumTargets) + " targets from all 8 modulators " + missed.joinIntoString (" ")); check (shifted, "MAP with Shift adds, a new main target does not count twice"); check (released, "MAP on a white target lets go of it and stays on");
            { r.p.setModulation (fs::randomModulation (8)); auto z = r.p.modulation(); z.slot[0].extra[3] = 0.3f; z.slot[1].extra[2] = 0.5f; z.slot[1].depth = 0.5f; r.p.setModulation (z); click (75, rowAt (0, 78)); const auto a = r.p.modulation(); keyMap (1); press2 (MapLayer::clearArea().getCentre(), false); const auto b = r.p.modulation(); const bool stays = map->mod == 1; keyMap (1);
              check (! fs::isActive (a.slot[0]) && a.slot[0].target == z.slot[0].target && a.slot[0].shape == z.slot[0].shape && fs::isActive (a.slot[1]) && ! fs::isActive (b.slot[1]) && stays, "X and CLEAR empty one modulator, the others stay"); }
            r.p.setModulation (backup); const auto same = [&] { const auto z = r.p.modulation(); bool k = true; for (int m = 0; m < 8; ++m) k &= z.slot[m].target == backup.slot[m].target && std::abs (z.slot[m].depth - backup.slot[m].depth) < 0.001f; return k; };
            keyMap (2); const bool began = map->mod == 2; ed->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); const bool esc = map->mod < 0; keyMap (2); keyMap (2); const bool twice = map->mod < 0; keyMap (2); press2 ({ 600, 60 }, false); const bool beside = map->mod < 0;
            keyMap (2); const bool drawerFree = content->getComponentAt (1350, 400) != map && content->getComponentAt (700, 700) == map; check (began && esc && twice && beside && drawerFree && same(), "MAP ends with Esc, a second click or a click elsewhere, without changing anything");
            r.p.assignTarget (2, fs::mtCutoff, false); r.p.assignTarget (2, fs::mtMix, true); map->mouseMove (juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), map->spot (1).first, {}, 0.0f, 0, 0, 0, 0, map, map, juce::Time::getCurrentTime(), {}, juce::Time::getCurrentTime(), 0, false)); pump (100); shot ("map", 1.0f);
            ed->keyPressed (juce::KeyPress (juce::KeyPress::escapeKey)); r.p.setModulation (backup);
        }
        db2["Milkshake Clear"]->onClick(); bool any = false; for (const auto& m : r.p.modulation().slot) any |= fs::isActive (m); db2["Milkshake Random"]->onClick(); int now2 = 0; for (const auto& m : r.p.modulation().slot) now2 += fs::isActive (m); check (! any && now2 >= 2, "RANDOM and CLEAR buttons");
        buttons["Milkshake"]->onClick(); pump (40); check (! dr->isVisible() && std::abs ((float) ed->getWidth() / (float) ed->getHeight() - 1240.0f / 902.0f) < 0.01f, "MOD closes it again"); ed->setSize (1116, 812); buttons["Smaller"]->onClick(); const int w1 = ed->getWidth(); buttons["Smaller"]->onClick(); buttons["Smaller"]->onClick(); buttons["Normal size"]->onClick(); check (w1 == 992 && ed->getWidth() == 1116, "SIZE buttons: " + juce::String (w1) + " wide, a click on the word: " + juce::String (ed->getWidth()));
    }
    ed->setSize (868, 631); pump (50); shot ("editor-small", 1.0f); check (ed->getWidth() == 868, "Scales down to 70 %");
    {   // LOOKS
        const int chosenBefore = Rig().p.look;                                     // the test must not change the user's setting
        r.p.setLook (0); ed->setSize (1240, 902); pump (450);
        const auto pixel = [&] (int px, int py) { return ed->createComponentSnapshot (ed->getLocalBounds()).getPixelAt (px, py); };
        const auto metal = pixel (480, 20); buttons["Look 2"]->onClick(); const auto wood = pixel (480, 20); pump (100); const bool settled = pixel (480, 20) == wood; shot ("look-wood");
        buttons["Look 3"]->onClick(); pump (450); const auto leather = pixel (400, 60); shot ("look-fur");
        check (metal.getGreen() > metal.getRed() && wood.getRed() > wood.getGreen() && settled && leather.getRed() > leather.getBlue() + 40 && r.p.look == 2, "LOOKS 1, 2, 3 switch at once between paint, wood and cowhide");
        buttons["Milkshake"]->onClick(); r.p.setModulation (fs::randomModulation (8)); ed->setSize (1670, 902); for (int k = 0; k < 30; ++k) { auto bb = drums (48000, 0.033); r.run (bb); pump (34); } shot ("look-fur-drawer"); r.p.setLook (1); pump (450); shot ("look-wood-drawer"); r.p.setLook (2); buttons["Milkshake"]->onClick();
        ed->setSize (1116, 812); juce::MemoryBlock state; r.p.getStateInformation (state); r.p.setLook (0);
        Rig fresh; const bool newInMetal = fresh.p.look == 0; fresh.p.setStateInformation (state.getData(), (int) state.getSize()); const bool project = fresh.p.look == 2 && std::abs (fresh.p.uiScale - 0.9f) < 0.005f;
        Rig after; const bool untouched = after.p.look == 0; r.p.setLook (2); Rig next; const bool last = next.p.look == 2;
        check (newInMetal && project && untouched && last, "Look and window size come back with the project; new instances start with the last look");
        next.p.presets.load (2); const bool kept = next.p.look == 2; const auto from = [&] (const char* key, const char* v) { auto x = next.p.toXml (false); auto* e = x->getChildByName ("EDITOR"); e->removeAttribute ("look"); if (key != nullptr) e->setAttribute (key, v); next.p.fromXml (*x, false); return next.p.look.load(); };
        check (kept && from (nullptr, "") == 0 && from ("look", "9") == 0 && from ("housing", "wood") == 1 && ! next.p.toXml (true)->toString().contains ("look="), "Presets leave the look alone; missing or unknown means metal; wood from 1.4 stays wood");
        r.p.setLook (chosenBefore);
    }
    {   // MILK switch, level display, hints
        const bool before = Rig().p.milk; r.p.setMilk (true);
        const auto at = StepGrid::milkSwitch().getCentre().toFloat(); const auto step = r.p.patterns.get (0); const auto shake = [&] { auto bb = drums (48000, 1.0); r.run (bb); pump (400); float m = 0; for (int i = 0; i < 16; ++i) m = std::max (m, grid->shake (i)); return m; };
        grid->mouseDown (mouse (at, at)); grid->mouseUp (mouse (at, at)); const bool off1 = ! r.p.milk && step == r.p.patterns.get (0); juce::MemoryBlock saved; r.p.getStateInformation (saved); const float calm = shake(); const bool nextOff = ! Rig().p.milk;
        grid->mouseDown (mouse (at, at)); grid->mouseUp (mouse (at, at)); const bool on2 = r.p.milk && Rig().p.milk; Rig again; again.p.setStateInformation (saved.getData(), (int) saved.getSize());
        auto old = r.p.toXml (false); old->getChildByName ("EDITOR")->removeAttribute ("milk"); again.p.presets.load (4); const bool keeps = ! again.p.milk; Rig older; older.p.milk = false; older.p.fromXml (*old, false);
        check (off1 && on2 && nextOff && calm == 0.0f, "A click on MILK switches the bottles, new instances follow, nothing shakes when off");
        check (keeps && older.p.milk && ! r.p.toXml (true)->toString().contains ("milk="), "MILK is saved in the project, not in presets; older projects show the bottles");
        LevelScreen* lv = nullptr; for (auto* c : content->getChildren()) if (auto* l = dynamic_cast<LevelScreen*> (c)) lv = l;
        r.set ("bypass", 0); r.set ("output", 0); r.set ("input", 0); Buf tone1 (2, 4800); for (int i = 0; i < 4800; ++i) for (int c = 0; c < 2; ++c) tone1.setSample (c, i, 0.5f * std::sin ((float) i * 0.05f));
        LevelScreen own; own.update (1.0f, 0.5f); const bool scale = own.lit (0) == 28 && std::abs (own.lit (1) - 25) <= 1; Buf quiet (2, 48000); quiet.clear(); for (int k = 0; k < 15; ++k) { quiet.clear(); r.run (quiet); pump (100); } const int silent = lv->lit (0) + lv->lit (1); r.run (tone1); pump (60); const int loud = lv->lit (0);
        check (scale && silent == 0 && loud > 18, "Level display: " + juce::String (own.lit (0)) + " bars at 0 dB, " + juce::String (own.lit (1)) + " at -6 dB, " + juce::String (silent) + " in silence, " + juce::String (loud) + " with a tone");
        juce::StringArray bad; int hints = 0; FilterFarmLook lk; const auto test = [&] (const juce::String& name, const juce::String& tip) { ++hints; const auto box = lk.getTooltipBounds (tip, { 600, 60 }, { 0, 0, 620, 463 }); if (tip.isEmpty() || tip.length() > 120 || ! tip.endsWithChar ('.') || ! juce::Rectangle<int> (0, 0, 620, 463).contains (box)) bad.add (name + " (" + juce::String (tip.length()) + ")"); };
        std::function<void (juce::Component&)> visit = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { const auto cls = dynamic_cast<Knob*> (k) || dynamic_cast<juce::Button*> (k) || dynamic_cast<juce::ComboBox*> (k); if (cls) test (k->getTitle().isEmpty() ? k->getName() : k->getTitle(), dynamic_cast<juce::TooltipClient*> (k)->getTooltip()); else visit (*k); } }; visit (*content);
        for (int y = 2; y < grid->getHeight(); y += 4) test ("grid " + juce::String (y), grid->hintAt ({ 200, y })); test ("milk", grid->hintAt (at.toInt()));
        { Drawer::Screen ds (r.p); const auto each = [&] (const char* what) { for (int y = 2; y < 753; y += 9) for (int px = 4; px < 230; px += 12) if (const auto h = ds.hintAt ({ (float) px, (float) y }); h.isNotEmpty()) test (juce::String (what) + " " + juce::String (px) + "," + juce::String (y), h); }; each ("rows"); ds.show (true); each ("table"); for (int k = 0; k < 3; ++k) { ds.show (false, k); each ("list"); } }
        check (bad.isEmpty(), juce::String (hints) + " hints: all there, at most 120 characters, inside the window " + bad.joinIntoString (", "));
        r.p.setMilk (before); r.p.milk = true;
    }
    {   // the milk bottles
        r.set ("direction", 0); r.set ("stepLength", 21); r.set ("length", 16); r.set ("morph", 0); r.set ("skipMuted", 0); r.set ("bypass", 0); r.set ("cutoffOffset", 0); r.set ("driveOffset", 0); r.set ("resOffset", 0);
        auto pt = r.p.patterns.get (0); for (size_t i = 0; i < 16; ++i) { pt[i] = {}; pt[i].cutoff = 0.15f + 0.055f * (float) i; pt[i].resonance = (float) i / 15; pt[i].drive = i > 11 ? 0.8f : 0; pt[i].type = i == 3 ? 2 : i == 6 ? 1 : 0; } pt[5].enabled = pt[10].enabled = false; r.p.patterns.set (0, pt); r.p.patterns.set (1, pt); ed->setSize (1240, 902);
        const auto play = [&] (int ticks, std::function<void()> each) { for (int k = 0; k < ticks; ++k) { auto bb = drums (48000, 0.034); r.run (bb); pump (34); if (each) each(); } };
        play (60, {}); std::array<float, 16> top {}; int most = 0; play (140, [&] { int moving = 0; for (int i = 0; i < 16; ++i) { top[(size_t) i] = std::max (top[(size_t) i], grid->shake (i)); moving += grid->shake (i) > 0.2f; } most = std::max (most, moving); });
        int played = 0; for (int i = 0; i < 16; ++i) played += top[(size_t) i] > 0.7f; check (played == 14 && top[5] < 0.01f && top[10] < 0.01f, "Bottles shake when their step plays, muted ones stay still"); check (most <= 4, "Only the latest bottles move (" + juce::String (most) + " at most)"); shot ("milk");
        r.set ("stepLength", 27); play (40, {}); shot ("milk-fast"); r.set ("stepLength", 24); auto other = pt; for (auto& st : other) st.cutoff = 0.5f; r.p.patterns.set (1, other); r.set ("morph", 60); play (12, {}); shot ("milk-morph"); r.set ("morph", 0);
        r.host.playing = false; play (90, {}); float rest = 0; for (int i = 0; i < 16; ++i) rest = std::max (rest, grid->shake (i)); check (rest == 0.0f, "Stopped: all bottles stand still"); shot ("milk-still"); r.host.playing = true;
    }
    {   // the board under the plaque, arrow keys, UNDO, preset arrows
        auto& fe = dynamic_cast<FilterFarmEditor&> (*ed); auto& bd = fe.hood; r.p.modOpen = false; pump (100); ed->setSize (1240, 902); r.p.setLook (0); pump (450);
        const auto hit = [&] (juce::Component* c, juce::Point<float> at, juce::Point<float> to, int mods = juce::ModifierKeys::leftButtonModifier) { const auto now = juce::Time::getCurrentTime(); auto src = juce::Desktop::getInstance().getMainMouseSource(); c->mouseDown ({ src, at, mods, 1.0f, 0, 0, 0, 0, c, c, now, at, now, 1, false }); if (to != at) c->mouseDrag ({ src, to, mods, 1.0f, 0, 0, 0, 0, c, c, now, at, now, 1, true }); c->mouseUp ({ src, to, mods, 1.0f, 0, 0, 0, 0, c, c, now, at, now, 1, to != at }); };
        const bool closed = ! bd.isVisible(); bd.open(); const juce::Point<float> per ((float) bd.getWidth() / bd.width, (float) bd.getHeight() / bd.height); const auto on = [&] (float px, float py) { return juce::Point<float> (px * per.x, py * per.y); };
        hit (&bd, on (169, 95), on (169, 95)); const int m1 = r.p.hood.mode; hit (&bd, on (388, 50), on (388, 50).translated (0, -85)); const float n1 = r.p.hood.noise; shot ("board", 2.0f); bd.close();
        check (closed && bd.getWidth() == 230 && bd.getHeight() == 66 && m1 == 1 && std::abs (n1 - 0.5f) < 0.03f && ! bd.isVisible(), "Board under the plaque: switch and NOISE react"); r.p.hood.mode = 0; r.p.hood.noise = 0;
        check (r.p.getName() == "CC FILTER-FARM", "Name in the DAW: " + r.p.getName());

        const auto knob = [&] (const char* n) { Knob* k = nullptr; for (auto* c : content->getChildren()) if (auto* z = dynamic_cast<Knob*> (c)) if (z->name == n) k = z; return k; }; const auto key = [&] (int code, int mods = 0) { return fe.arrows.keyPressed (juce::KeyPress (code, juce::ModifierKeys (mods), 0), nullptr); }; const int up = juce::KeyPress::upKey, down = juce::KeyPress::downKey;
        fe.arrows.select (nullptr); const bool notMine = ! key (up); r.set ("mix", 50); r.set ("stepLength", 24); r.set ("sync", 0); r.p.selectedStep = 2; pump (100); fe.arrows.select (knob ("Mix")); key (up); const float a1 = value ("mix"); key (down, juce::ModifierKeys::shiftModifier); const float a2 = value ("mix"); shot ("arrow-keys"); fe.arrows.select (knob ("Step")); key (up); const int st = (int) value ("stepLength");
        const float c0 = r.p.patterns.get (0, 2).cutoff; fe.arrows.select (knob ("Step Cutoff")); key (up); const float c1 = r.p.patterns.get (0, 2).cutoff;
        check (notMine && std::abs (a1 - 51) < 0.01f && std::abs (a2 - 50.9f) < 0.01f && st == 25 && c1 > c0 && ! key (juce::KeyPress::spaceKey) && ! key (juce::KeyPress::leftKey) && ! key (up, juce::ModifierKeys::commandModifier), "Arrow keys: 1 %, with Shift 0.1 %, STEP moves on by one note, all other keys go to the DAW");
        fe.arrows.select (nullptr); pump (450); r.p.history.reset(); fe.arrows.select (knob ("Mix")); for (int k = 0; k < 5; ++k) key (up); pump (800); buttons["Undo"]->onClick(); check (std::abs (value ("mix") - 50.9f) < 0.02f && ! r.p.history.canUndo(), "Fast arrow keys are one step for UNDO"); fe.arrows.select (nullptr);
        PresetField* pf2 = nullptr; for (auto* c : content->getChildren()) if (auto* z = dynamic_cast<PresetField*> (c)) pf2 = z; const auto l = buttons["<"]->getBounds();
        juce::Rectangle<int> nx; for (auto* c : content->getChildren()) if (auto* z = dynamic_cast<juce::TextButton*> (c)) if (z->getButtonText() == ">" && z->getY() < 200) nx = z->getBounds();
        juce::ignoreUnused (l); juce::Rectangle<int> pv; for (auto* c : content->getChildren()) if (auto* z = dynamic_cast<juce::TextButton*> (c)) if (z->getButtonText() == "<" && z->getY() < 200) pv = z->getBounds();
        check (nx.getX() - pv.getRight() <= 2 && pf2->getX() >= nx.getRight() && buttons["Redo"]->getRight() == grid->getRight(), "Preset arrows side by side, the name behind them, UNDO and REDO at the far right");
        press ("Quality"); const bool cream = value ("hq") > 0.5f; press ("Quality"); check (cream && value ("hq") < 0.5f, "QUALITY switches between WHOLE and CREAM");
    }
    {   // preset list
        r.p.setLook (0); ed->setSize (1240, 902); pump (450); PresetBrowser* br = nullptr; Field* pf = nullptr; for (auto* c : content->getChildren()) { if (auto* x2 = dynamic_cast<PresetBrowser*> (c)) br = x2; if (auto* f2 = dynamic_cast<PresetField*> (c)) pf = f2; }
        const auto on = [&] (juce::Component* target, juce::Component* origin, juce::Point<int> at) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at.toFloat(), juce::ModifierKeys::leftButtonModifier, 1.0f, 0, 0, 0, 0, target, origin, now, at.toFloat(), now, 1, false); };
        const auto click = [&] (juce::Component* c, juce::Point<int> at) { const auto e = on (c, c, at); c->mouseDown (e); pump (300); const bool whileDown = br->isVisible(); c->mouseUp (e); pump (300); return whileDown; };
        const bool held = click (pf, { 120, 11 }), stays = br->isVisible(); check (held && stays, "PRESET opens the list on a click, and it stays open after letting go");
        click (br, br->groupArea (5).getCentre()); click (br, br->itemArea (3).getCentre()); const auto picked = r.p.presets.currentName(); check (br->isVisible() && r.p.presets.entries()[(size_t) r.p.presets.currentIndex()].category == "Dub", "A click in the list loads " + picked + ", the list stays open");
        click (pf, { 120, 11 }); check (! br->isVisible(), "A second click on PRESET closes it"); click (pf, { 120, 11 });
        if (const auto names = juce::SystemStats::getEnvironmentVariable ("FF_NAMES", {}); names.isNotEmpty())      // draft of the list, for the mockup
        {
            std::vector<PresetManager::Entry> e; juce::StringArray lines; juce::File (names).readLines (lines);
            for (const auto& l : lines) for (const auto& n : juce::StringArray::fromTokens (l.fromFirstOccurrenceOf (": ", false, false), ",", "")) if (n.trim().isNotEmpty()) e.push_back ({ n.trim(), l.upToFirstOccurrenceOf (":", false, false), true, {}, {} });
            br->show (e, 5); pump (60); shot ("presets");
        }
        else shot ("presets");
        pf->showPopup();
    }
    {   // a new instance without a preset
        Rig n; std::unique_ptr<juce::AudioProcessorEditor> e2 (n.p.createEditorAndMakeActive()); const auto* screen = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay(); const bool small = screen != nullptr && (screen->userBounds.getWidth() < 1190 || screen->userBounds.getHeight() < 800); check ((e2->getWidth() == 1116 && e2->getHeight() == 812) || (small && e2->getWidth() < 1116), "A new instance opens at " + juce::String (e2->getWidth()) + " x " + juce::String (e2->getHeight())); float most = std::abs (n.p.apvts.getRawParameterValue ("driveOffset")->load()); for (int k = 0; k < 32; ++k) most = std::max (most, n.p.patterns.get (k / 16, k % 16).drive); check (most == 0.0f, "A new instance starts without drive"); pump (200); std::swap (ed, e2); shot ("new-instance"); std::swap (ed, e2); n.p.editorBeingDeleted (e2.get());
    }
    r.p.editorBeingDeleted (ed.get()); ed.reset();
}

/** Strength of one frequency, Hann window. */
static double tone (const Buf& b, int from, double f, double sr)
{
    double re = 0, im = 0; const int n = b.getNumSamples() - from;
    for (int i = 0; i < n; ++i) { const double h = 0.5 - 0.5 * std::cos (juce::MathConstants<double>::twoPi * i / n), w = juce::MathConstants<double>::twoPi * f * i / sr; re += h * b.getSample (0, from + i) * std::cos (w); im += h * b.getSample (0, from + i) * std::sin (w); }
    return 4.0 * std::sqrt (re * re + im * im) / n;
}

static void testHq()
{
    section ("HQ and SAFETY");
    const char* names[] = { "Clean", "Warm", "Acid", "Grit" };
    { Rig r; check (r.p.apvts.getRawParameterValue ("safety")->load() > 0.5f, "SAFETY is on in a new instance"); check (r.p.apvts.getRawParameterValue ("hq")->load() < 0.5f, "HQ is off in a new instance"); }
    {   // tuning: which steady tone comes out loudest?
        juce::String line; double worst = 0;
        for (double sr : { 44100.0, 48000.0, 96000.0, 192000.0 }) for (int c = 0; c < 4; ++c) for (float hz : { 60.0f, 150.0f, 440.0f, 1500.0f, 5000.0f, 10000.0f, 15000.0f })
        {
            double level[13]; int best = 0;
            for (int k = 0; k < 13; ++k)
            {
                const double f = hz * std::exp2 ((k - 6) * 10.0 / 1200.0), secs = std::max (0.03, 60.0 / hz);
                Rig r (sr); fs::Step s; s.cutoff = fs::hzToNorm (hz); s.resonance = 0.95f; s.type = 4; r.flat (s); r.set ("character", (float) c); r.set ("hq", 1); r.restart();
                auto b2 = sine (f, sr, secs * 2, 0.0005f); r.run (b2); level[k] = tone (b2, b2.getNumSamples() / 2, f, sr); if (level[k] > level[best]) best = k;
            }
            const double cents = (best - 6) * 10.0; if (std::abs (cents) > std::abs (worst)) { worst = cents; line = juce::String (names[c]) + " at " + juce::String (hz) + " Hz, " + juce::String (sr); }
        }
        check (std::abs (worst) <= 40, "HQ ladder: resonance sits on the cutoff from 60 Hz to 15 kHz, 44.1-192 kHz (largest error " + juce::String (worst, 0) + " cents, " + line + ")");
    }
    {   // aliasing: a 5 kHz tone may only produce multiples of itself. Everything else is folded back.
        juce::String line; bool ok = true;
        for (int type : { 0, 4 }) for (int c = 1; c < 4; ++c)
        {
            double junk[2];
            for (int h = 0; h < 2; ++h)
            {
                Rig r; fs::Step s; s.cutoff = 0.93f; s.resonance = 0.3f; s.drive = 0.8f; s.type = type; r.flat (s); r.set ("character", (float) c); r.set ("hq", (float) h); r.restart();
                auto b = sine (5000, 48000, 1.0, 0.5f); r.run (b); double sum = 0; const double main = tone (b, 24000, 5000, 48000);
                for (double f = 250; f < 20000; f += 250) if (std::abs (f - 5000 * std::round (f / 5000)) > 1) { const double m = tone (b, 24000, f, 48000); sum += m * m; }
                junk[h] = db ((float) (std::sqrt (sum) / main));
            }
            ok &= junk[1] < junk[0] - 15 || junk[1] < -90; line << names[c] << (type == 4 ? " ladder " : " lowpass ") << juce::String (junk[0], 0) << " > " << juce::String (junk[1], 0) << " dB  ";
        }
        check (ok, "HQ removes folded overtones: " + line);
    }
    {   // stability: full resonance, 1/32 steps, all eight modulators, hot input
        float worst = 0; bool ok = true;
        for (double sr : { 22050.0, 44100.0, 48000.0, 96000.0, 192000.0 }) for (int c = 0; c < 4; ++c) for (int k = 0; k < 3; ++k)
        {
            Rig r (sr, k == 1 ? 37 : 300); r.set ("hq", 1); r.set ("character", (float) c); r.set ("stepLength", 27); r.set ("safety", 0); r.set ("transition", (float) k); r.set ("resOffset", 100);
            auto pat = fs::randomize (fs::RandomStyle::Chaotic, (uint64_t) (c + 4 * k) + 1); if (k > 0) for (auto& s : pat) s.type = 4; r.p.patterns.set (0, pat);
            auto m = fs::randomModulation ((uint64_t) (c + 7 * k) + 3); m.slot[3].shape = milkshake::Random; m.slot[3].target = fs::mtCutoff; m.slot[3].depth = 1; m.slot[3].sync = false; m.slot[3].rate = 1.0f; r.p.setModulation (m);
            auto b = noise (sr, 1.5, 4.0f, c + k); r.run (b); ok &= finite (b); worst = std::max (worst, b.getMagnitude (0, b.getNumSamples()));
        }
        check (ok && worst < 60, "HQ stays stable at full resonance with 1/32 steps and random modulation, +12 dBFS noise, 22-192 kHz (peak " + juce::String (db (worst), 1) + " dBFS without Safety)");
        float hum = 0; for (int c = 0; c < 4; ++c) { Rig r; fs::Step s; s.cutoff = 0.5f; s.resonance = 1; s.type = 4; r.flat (s); r.set ("hq", 1); r.set ("character", (float) c); r.restart(); auto b = noise (48000, 3); for (int ch = 0; ch < 2; ++ch) b.clear (ch, 24000, b.getNumSamples() - 24000); r.run (b); hum = std::max (hum, b.getMagnitude (0, 120000, 24000)); }
        check (db (hum) < -80, "Full resonance dies away when the input stops (" + juce::String (db (hum), 0) + " dBFS after 2 s)");
    }
    {   // loudness over the factory presets
        Rig list; const int n = (int) list.p.presets.entries().size(); std::vector<float> d; juce::String far; const auto src = drums (48000, 4);
        for (int i = 0; i < n; i += 3) { float v[2]; for (int h = 0; h < 2; ++h) { Rig r; r.set ("hq", (float) h); r.p.presets.load (i); r.restart(); Buf b (src); r.run (b); v[h] = db (b.getRMSLevel (0, 0, b.getNumSamples())); } d.push_back (v[1] - v[0]); if (std::abs (d.back()) > 2) far << list.p.presets.entries()[(size_t) i].name << " " << juce::String (d.back(), 1) << ", "; }
        auto s = d; std::sort (s.begin(), s.end()); float mean = 0; for (float x : d) mean += x / (float) d.size();
        check (std::abs (mean) < 0.5f && s.front() > -3 && s.back() < 3, "HQ is as loud as normal: " + juce::String (d.size()) + " presets, mean " + juce::String (mean, 2) + " dB, from " + juce::String (s.front(), 1) + " to " + juce::String (s.back(), 1) + " dB. " + far);
    }
    {   // the four characters: what is left after matching the level of each pair
        for (int type : { 0, 4 })
        {
            juce::String line; float least[2] = { 99, 99 };
            for (int h = 0; h < 2; ++h)
            {
                std::vector<Buf> out; for (int c = 0; c < 4; ++c) { Rig r; fs::Step s; s.cutoff = 0.62f; s.resonance = 0.6f; s.type = type; r.flat (s); r.set ("hq", (float) h); r.set ("character", (float) c); r.restart(); Buf b (2, 48000); for (int i = 0; i < 48000; ++i) { float v = 0; for (int k = 1; k < 100; ++k) v += std::sin (6.2831853f * 110.0f * (float) (k * i % 48000) / 48000.0f) / (float) k; b.setSample (0, i, 0.2f * v); b.setSample (1, i, 0.2f * v); } r.run (b); out.push_back (b); }
                for (int a = 0; a < 4; ++a) for (int b = a + 1; b < 4; ++b)
                {
                    double xx = 0, xy = 0, yy = 0; for (int i = 24000; i < 48000; ++i) { const double x = out[(size_t) a].getSample (0, i), y = out[(size_t) b].getSample (0, i); xx += x * x; xy += x * y; yy += y * y; }
                    const float left = db ((float) std::sqrt (std::max (1e-20, 1 - xy * xy / (xx * yy)))); least[h] = std::min (least[h], left); if (h == 1) line << names[a] << "/" << names[b] << " " << juce::String (left, 0) << "  ";
                }
            }
            check (least[1] > -26 && least[1] > least[0] - 1, juce::String (type == 4 ? "Ladder" : "Lowpass") + ": characters differ in HQ without any drive, difference in dB: " + line + "(closest pair, normal: " + juce::String (least[0], 0) + ")");
        }
    }
    {   // switching while playing
        Rig r; fs::Step s; s.cutoff = 0.9f; s.resonance = 0; r.flat (s); r.restart(); const int l0 = r.p.getLatencySamples();
        auto b = sine (200, 48000, 1.5); int k = 0; float jump = 0; heapCalls = 0;
        r.run (b, [&] (int) { if (++k == 90) { watchHeap = false; r.set ("hq", 1); } if (k == 180) r.set ("hq", 0); if (k == 181) r.set ("hq", 1); });
        for (int i = 2001; i < b.getNumSamples(); ++i) jump = std::max (jump, std::abs (b.getSample (0, i) - b.getSample (0, i - 1)));
        juce::MessageManager::getInstance()->runDispatchLoopUntil (50); const int l1 = r.p.getLatencySamples();
        check (jump < 0.012f && heapCalls == 0, "HQ switches while playing without a click (largest sample step " + juce::String (jump, 4) + ")");
        Buf in = noise (48000, 1), out (in); Rig q; q.set ("hq", 1); q.set ("bypass", 1); q.restart(); q.run (out); float err = 0; const int l2 = q.p.getLatencySamples(); for (int i = 5000; i < 48000; ++i) err = std::max (err, std::abs (out.getSample (0, i) - in.getSample (0, i - l2)));
        check (l1 == l2 && l1 != l0 && err < 1e-5f, "Latency is reported: " + juce::String (l0) + " samples, " + juce::String (l1) + " in HQ");
    }
    {   // stored with the project, left alone by presets, off in old projects
        Rig a, b; a.set ("hq", 1); juce::MemoryBlock m; a.p.getStateInformation (m); b.p.setStateInformation (m.getData(), (int) m.getSize());
        const auto on = [] (Rig& r) { return r.p.apvts.getRawParameterValue ("hq")->load() > 0.5f; }; const bool kept = on (b); b.p.presets.load (5); const bool still = on (b);
        auto xml = b.p.toXml (false); xml->getChildByName ("PARAMS")->removeAttribute ("hq"); b.p.fromXml (*xml, false);
        check (kept && still && ! on (b) && ! b.p.apvts.getParameter ("hq")->isAutomatable(), "HQ is saved with the project, presets leave it alone, projects from before 1.9 load with HQ off");
    }
    {   // cost
        const auto cost = [] (int h, int type) { Rig r (48000, 256); fs::Step s; s.type = type; s.resonance = 0.6f; s.drive = 0.5f; r.flat (s); r.set ("hq", (float) h); r.restart(); auto b = noise (48000, 10); const auto t0 = juce::Time::getMillisecondCounterHiRes(); r.run (b); return (juce::Time::getMillisecondCounterHiRes() - t0) / 100.0; };
        const double a = cost (0, 4), l = cost (1, 0), h = cost (1, 4); check (h < 30, "CPU, one core: normal " + juce::String (a, 1) + " %, HQ lowpass " + juce::String (l, 1) + " %, HQ ladder " + juce::String (h, 1) + " %");
    }
    {   // the lamp
        Rig r; r.set ("output", 24); auto b = noise (48000, 0.3f, 1); r.run (b); const float hot = r.p.engine.display.safety.exchange (0); r.set ("output", -12); r.run (b); r.p.engine.display.safety.exchange (0); auto quiet = noise (48000, 0.2f, 0.1f); r.run (quiet); const float calm = r.p.engine.display.safety.exchange (0);
        r.set ("safety", 0); r.set ("output", 24); auto c = noise (48000, 0.3f, 1); r.run (c); r.p.engine.display.safety.exchange (0); r.run (c); const float off = r.p.engine.display.safety.exchange (0);
        SafetyLamp lamp; lamp.update (true, 0); const float steady = lamp.brightness(); lamp.update (true, 1); const float flash = lamp.brightness(); for (int i = 0; i < 60; ++i) lamp.update (true, 0); const float back = lamp.brightness(); lamp.update (false, 1); const float dark = lamp.brightness();
        check (hot > 0.9f && calm == 0 && off == 0 && steady == 0.5f && flash == 1 && back == 0.5f && dark == 0, "SAFETY lamp: glows when on, flashes when it catches a peak, dark when off");
    }
}

/** The pictures for docs/screenshots, twice the normal size. */
static void takePictures (const juce::File& folder)
{
    Rig r; for (size_t i = 0; i < r.p.presets.entries().size(); ++i) if (r.p.presets.entries()[i].name == "Shaky Hands") r.p.presets.load ((int) i);
    r.p.look = 0; r.p.modOpen = false; folder.createDirectory();
    std::unique_ptr<juce::AudioProcessorEditor> ed (r.p.createEditorAndMakeActive());
    const auto take = [&] (const char* name, bool open = false)
    {
        juce::MessageManager::getInstance()->runDispatchLoopUntil (200);      // opening the drawer may resize the window
        ed->setSize (theme::width + (open ? Drawer::gap + Drawer::panelWidth : 0), theme::height);
        for (int k = 0; k < (open ? 130 : 90); ++k) { auto b = drums (48000, 0.033); r.run (b); juce::MessageManager::getInstance()->runDispatchLoopUntil (34); }
        const auto f = folder.getChildFile (name); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 2.0f), o);
    };
    r.set ("stepLength", 21);
    take ("metall.png"); r.p.look = 1; take ("holz.png"); r.p.look = 2; take ("fell.png");
    r.p.look = 0; r.p.milk = false; take ("no_milk.png"); r.p.milk = true;
    r.p.modOpen = true; take ("milkshake.png", true);
    r.p.editorBeingDeleted (ed.get()); ed.reset();
}

/** Renders a short listening example: each source dry, then through a few presets. */
static void renderDemo (const juce::File& file)
{
    const double sr = 48000; const int bar2 = (int) (sr * 4);
    Buf bass (2, bar2), pad (2, bar2); const int notes[] = { 33, 33, 45, 33, 36, 33, 33, 48, 33, 33, 45, 40, 36, 33, 43, 45 }; const int chord[] = { 45, 52, 57, 60, 64, 67 };
    double ph = 0; for (int i = 0; i < bar2; ++i) { const int st = i / 6000; const double t = (i % 6000) / 6000.0, f = 440 * std::pow (2.0, (notes[st % 16] - 69) / 12.0); ph = std::fmod (ph + f / sr, 1.0);
        const float v = (float) (0.35 * (2 * ph - 1) * std::min (1.0, t * 60) * std::min (1.0, (1 - t) * 12)); bass.setSample (0, i, v); bass.setSample (1, i, v);
        for (int c = 0; c < 2; ++c) { double y = 0; for (int n = 0; n < 6; ++n) y += 2 * std::fmod (440 * std::pow (2.0, (chord[n] - 69 + (c ? 0.07 : -0.07) * (n % 3 - 1)) / 12.0) * i / sr + n * 0.17, 1.0) - 1; pad.setSample (c, i, (float) (0.07 * y)); } }
    const auto drum = drums (sr, 4);
    const std::vector<std::pair<const Buf*, std::vector<juce::String>>> plan = { { &drum, { "", "Offbeat Opener", "Three Three Two", "Metal Shop" } }, { &bass, { "", "Silver Box", "Triplet Growl" } }, { &pad, { "", "Trance Gate Soft", "Seven Against Eight", "Drunk Cow" } } };
    std::vector<Buf> parts; for (const auto& [src, names] : plan) for (const auto& n : names) { Buf x (*src); if (n.isNotEmpty()) { Rig r; for (size_t i = 0; i < r.p.presets.entries().size(); ++i) if (r.p.presets.entries()[i].name == n) r.p.presets.load ((int) i); r.restart(); r.run (x); } parts.push_back (x); }
    Buf all (2, bar2 * (int) parts.size()); for (size_t k = 0; k < parts.size(); ++k) for (int c = 0; c < 2; ++c) { all.copyFrom (c, (int) k * bar2, parts[k], c, 0, bar2); all.applyGainRamp (c, (int) k * bar2, 200, 0, 1); all.applyGainRamp (c, (int) (k + 1) * bar2 - 200, 200, 1, 0); }
    all.applyGain (std::min (1.0f, 0.95f / all.getMagnitude (0, all.getNumSamples())));
    file.deleteFile(); std::unique_ptr<juce::OutputStream> o = std::make_unique<juce::FileOutputStream> (file);
    if (auto w = juce::WavAudioFormat().createWriterFor (o, juce::AudioFormatWriterOptions().withSampleRate (sr).withNumChannels (2).withBitsPerSample (24))) w->writeFromAudioSampleBuffer (all, 0, all.getNumSamples());
}

static void dumpPresets (const juce::File& dir)
{
    dir.createDirectory(); const auto src = drums (48000, 8);
    Rig list; for (size_t i = 0; i < list.p.presets.entries().size(); ++i) for (int m = 0; m < 2; ++m)
    { Rig r; r.p.presets.load ((int) i); if (m) r.set ("morph", 100); r.restart(); Buf x (src); r.run (x); juce::File f (dir.getChildFile (list.p.presets.entries()[i].name + (m ? " B" : " A") + ".raw")); f.replaceWithData (x.getReadPointer (0), (size_t) x.getNumSamples() * sizeof (float)); }
}

/** Every preset on the same drums, bass, chord and noise, pattern A and B, 4 bars. Tools/compare_presets.py finds the ones that sound alike. */
static void dumpCompare (const juce::File& dir)
{
    dir.createDirectory(); auto src = drums (48000, 8); src.applyGain (0.5f); juce::Random r (5);
    for (int i = 0; i < src.getNumSamples(); ++i) { float v = 0.03f * (r.nextFloat() * 2 - 1); for (float f : { 55.0f, 220.0f, 277.18f, 329.63f, 440.0f }) { const float ph = std::fmod ((float) i / 48000.0f * f, 1.0f); v += (2 * ph - 1) * (f < 100 ? 0.10f : 0.05f); } for (int c = 0; c < src.getNumChannels(); ++c) src.addSample (c, i, v); }
    const auto write = [&dir] (const juce::String& name, const Buf& x) { dir.getChildFile (name + ".raw").replaceWithData (x.getReadPointer (0), (size_t) x.getNumSamples() * sizeof (float)); };
    write ("dry", src); Rig list;
    for (size_t i = 0; i < list.p.presets.entries().size(); ++i) for (int m = 0; m < 2; ++m)
    { Rig q; q.p.presets.load ((int) i); if (m) q.set ("morph", 100); q.restart(); q.host.ppq = 0; Buf x (src); q.run (x); write (list.p.presets.entries()[i].name + (m ? " B" : " A"), x); }
}

/** Loudness of every preset against the dry signal, on drums, chords and bass. For Tools/more_presets.py. */
static void dumpLevels (const juce::File& file)
{
    auto src = drums (48000, 8); src.applyGain (0.7f);
    for (int i = 0; i < src.getNumSamples(); ++i) { float v = 0; for (float f : { 55.0f, 220.0f, 277.18f, 329.63f, 440.0f }) { const float ph = std::fmod ((float) i / 48000.0f * f, 1.0f); v += (2 * ph - 1) * (f < 100 ? 0.10f : 0.035f); } for (int c = 0; c < src.getNumChannels(); ++c) src.addSample (c, i, v); }
    const float dry = src.getRMSLevel (0, 0, src.getNumSamples()); juce::StringArray out; Rig list; const auto n = list.p.presets.entries().size();
    for (size_t i = 0; i < n; ++i)
    {
        juce::String line = list.p.presets.entries()[i].name;
        for (int m = 0; m < 2; ++m) { Rig r; r.p.presets.load ((int) i); if (m) r.set ("morph", 100); r.restart(); r.host.ppq = 0; Buf x (src); r.run (x); line << "\t" << juce::String (db (x.getRMSLevel (0, 0, x.getNumSamples()) / dry), 2) << "\t" << juce::String (x.getMagnitude (0, x.getNumSamples()), 3); }
        out.add (line);
    }
    file.replaceWithText (out.joinIntoString ("\n") + "\n");
}

/** Which host parameter does every control move? One line per control, to compare versions. */
static void dumpMap (const juce::File& file)
{
    Rig r; std::unique_ptr<juce::AudioProcessorEditor> ed (r.p.createEditorAndMakeActive()); juce::StringArray out;
    r.set ("sync", 0); juce::MessageManager::getInstance()->runDispatchLoopUntil (100);
    const auto values = [&] { std::vector<float> v; for (auto* p : r.p.getParameters()) v.push_back (p->getValue()); return v; };
    const auto steps = [&] { juce::String s; for (int p = 0; p < 2; ++p) for (int i = 0; i < 16; ++i) { const auto t = r.p.patterns.get (p, i); s << (t.enabled ? 1 : 0) << t.cutoff << "," << t.resonance << "," << t.drive << "," << t.type << "," << t.probability << "," << t.gate << ";"; } return s; };
    const auto note = [&] (const juce::String& name, std::function<void()> act)
    {
        const auto a = values(); const auto pa = steps(); act(); const auto b = values(); juce::String line = name + " ->"; int i = 0;
        for (auto* p : r.p.getParameters()) { if (std::abs (a[(size_t) i] - b[(size_t) i]) > 1e-4f) line << " " << dynamic_cast<juce::AudioProcessorParameterWithID*> (p)->paramID << "=" << juce::String (b[(size_t) i], 3); ++i; }
        if (pa != steps()) line << " pattern:" << juce::String (steps().hashCode64()); out.add (line);
    };
    std::function<void (juce::Component&)> walk = [&] (juce::Component& c)
    {
        for (auto* k : c.getChildren())
        {
            if (auto* s = dynamic_cast<juce::Slider*> (k)) { note ("knob " + s->getTitle(), [s] { s->setValue (s->proportionOfLengthToValue (0.37), juce::sendNotificationSync); }); continue; }
            if (auto* b = dynamic_cast<juce::ComboBox*> (k)) { if (b->getTitle() != "Preset") note ("field " + b->getTitle(), [b] { b->setSelectedId (b->getSelectedId() == 2 ? 1 : 2, juce::sendNotificationSync); }); continue; }
            if (auto* b = dynamic_cast<juce::Button*> (k)) { if (b->getClickingTogglesState()) note ("button " + b->getTitle(), [b] { b->setToggleState (! b->getToggleState(), juce::dontSendNotification); if (b->onClick) b->onClick(); }); continue; }
            walk (*k);
        }
    };
    walk (*ed); out.sort (false); file.replaceWithText (out.joinIntoString ("\n") + "\n"); r.p.editorBeingDeleted (ed.get());
}

/** "save" writes a project state with every setting changed, "load" reads one; both list all values, to compare versions. */
static void projectFile (bool save, const juce::File& state, const juce::File& list)
{
    Rig r;
    if (save)
    {
        juce::Random rnd (77); for (auto* p : r.p.getParameters()) p->setValueNotifyingHost (rnd.nextFloat());
        r.p.patterns.set (0, fs::randomize (fs::RandomStyle::Chaotic, 5)); r.p.patterns.set (1, fs::generateCharacter (fs::CharacterStyle::Broken, 6));
        r.p.selectedStep = 7; r.p.editPattern = 1; r.p.seed = 4242; r.p.seedLocked = true; r.p.presets.setCurrentName ("Old Project"); r.p.modOpen = true; r.p.uiScale = 0.8f;
        juce::MemoryBlock m; r.p.getStateInformation (m); state.replaceWithData (m.getData(), m.getSize());
    }
    else { juce::MemoryBlock m; state.loadFileAsData (m); r.p.setStateInformation (m.getData(), (int) m.getSize()); }
    juce::StringArray out; for (auto* p : r.p.getParameters()) { const auto id = dynamic_cast<juce::AudioProcessorParameterWithID*> (p)->paramID; if (id != "reset") out.add (id + " " + p->getName (60) + " = " + p->getText (p->getValue(), 40)); }
    for (int k = 0; k < 2; ++k) for (int i = 0; i < 16; ++i) { const auto s = r.p.patterns.get (k, i); out.add ("step " + juce::String (s.enabled ? 1 : 0) + " " + juce::String (s.cutoff, 4) + " " + juce::String (s.resonance, 4) + " " + juce::String (s.drive, 4) + " " + juce::String (s.type) + " " + juce::String (s.probability, 4) + " " + juce::String (s.gate, 4)); }
    out.add ("editor " + juce::String (r.p.selectedStep.load()) + " " + juce::String (r.p.editPattern.load()) + " " + juce::String (r.p.seed.load()) + " " + juce::String (r.p.seedLocked ? 1 : 0) + " " + r.p.presets.currentName() + " " + juce::String (r.p.modOpen ? 1 : 0) + " " + juce::String (r.p.uiScale.load(), 2));
    const auto src = drums (48000, 4); r.restart(); r.set ("bypass", 0); r.set ("run", 1); Buf x (src); r.run (x); out.add ("audio " + juce::String::toHexString (juce::MemoryBlock (x.getReadPointer (0), (size_t) x.getNumSamples() * sizeof (float)).toBase64Encoding().hashCode64()));
    list.replaceWithText (out.joinIntoString ("\n") + "\n");
}

/** Fingerprints of rendered presets, to prove that a change left the sound alone. */
static int hashes()
{
    for (double sr : { 44100.0, 96000.0 })
    {
        Rig r (sr); const int n = (int) r.p.presets.entries().size();
        for (int i = 0; i < n; i += 7)
        {
            Rig q (sr); q.p.presets.load (i); q.restart(); auto b = drums (sr, 2); q.run (b);
            std::cout << sr << " " << i << " " << q.p.getLatencySamples() << " " << juce::String::toHexString (juce::MemoryBlock (b.getReadPointer (0), (size_t) b.getNumSamples() * sizeof (float)).toBase64Encoding().hashCode64()) << "\n";
        }
    }
    return 0;
}

/** save: loads a preset and stores it like a project. load: opens that project. Both print name and fingerprint of the sound. */
static int presetProject (bool save, const juce::File& state, const juce::String& preset)
{
    Rig r; juce::MemoryBlock m;
    if (save) { for (size_t i = 0; i < r.p.presets.entries().size(); ++i) if (r.p.presets.entries()[i].name == preset) r.p.presets.load ((int) i); r.p.getStateInformation (m); state.replaceWithData (m.getData(), m.getSize()); }
    else { state.loadFileAsData (m); r.p.setStateInformation (m.getData(), (int) m.getSize()); }
    r.restart(); r.host.ppq = 0; auto b = drums (48000, 8); r.run (b);
    std::cout << r.p.presets.currentName() << " | " << juce::String::toHexString (juce::MemoryBlock (b.getReadPointer (0), (size_t) b.getNumSamples() * sizeof (float)).toBase64Encoding().hashCode64()) << std::endl;
    std::cerr << "in the list: " << (r.p.presets.currentIndex() >= 0 ? "yes" : "no") << std::endl;
    return 0;
}

/** The update lamp and its list. Needs FS_TEST_UPDATE_LAMP and an updates-test.json. */
static void takeUpdatePictures (const juce::File& folder)
{
    Rig r; folder.createDirectory(); std::unique_ptr<juce::AudioProcessorEditor> ed (r.p.createEditorAndMakeActive()); ed->setSize (theme::width, theme::height);
    const auto take = [&] (const char* name) { juce::MessageManager::getInstance()->runDispatchLoopUntil (300); const auto f = folder.getChildFile (name); f.deleteFile(); juce::FileOutputStream o (f); juce::PNGImageFormat().writeImageToStream (ed->createComponentSnapshot (ed->getLocalBounds(), true, 1.5f), o); };
    take ("lamp.png"); dynamic_cast<FilterFarmEditor&> (*ed).updates.showPanel (true); take ("list.png");
    r.p.editorBeingDeleted (ed.get()); ed.reset();
}

/** CPU load at 48 kHz in percent of one core: start preset, silence and the most expensive preset. */
static void cpu()
{
    const auto cost = [] (Rig& r, const Buf& src) { double best = 1e9; for (int k = 0; k < 4; ++k) { Buf b (src); const auto t = juce::Time::getMillisecondCounterHiRes(); r.run (b); best = std::min (best, juce::Time::getMillisecondCounterHiRes() - t); } return best / (10.0 * src.getNumSamples() / 48000.0); };
    const auto src = drums (48000, 4); Buf still (src); still.clear();
    for (int hq : { 0, 1 })
    {
        double top = 0, sum = 0; juce::String name; int count = 0; { Rig r (48000, 256); r.set ("hq", (float) hq); r.restart(); std::cout << (hq ? "HQ  " : "    ") << "start " << juce::String (cost (r, src), 2) << " %, silence " << juce::String (cost (r, still), 2) << " %"; }
        Rig r (48000, 256); for (int i = 0; i < (int) r.p.presets.entries().size(); i += 3) { r.p.presets.load (i); r.set ("hq", (float) hq); r.restart(); const auto c = cost (r, src); sum += c; ++count; if (c > top) { top = c; name = r.p.presets.currentName(); } }
        std::cout << ", presets " << juce::String (sum / count, 2) << " % on average, most " << juce::String (top, 2) << " % (" << name << ")" << std::endl;
    }
}

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc > 4 && juce::String (argv[1]) == "--preset-project") return presetProject (juce::String (argv[2]) == "save", juce::File::getCurrentWorkingDirectory().getChildFile (argv[3]), argv[4]);
    if (argc > 2 && juce::String (argv[1]) == "--update-lamp") { takeUpdatePictures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 1 && juce::String (argv[1]) == "--hashes") return hashes();
    if (argc > 1 && juce::String (argv[1]) == "--cpu") { cpu(); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--compare") { dumpCompare (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--presets") { dumpPresets (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--levels") { dumpLevels (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--pictures") { takePictures (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--map") { dumpMap (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    if (argc > 4 && juce::String (argv[1]) == "--project") { const auto cwd = juce::File::getCurrentWorkingDirectory(); projectFile (juce::String (argv[2]) == "save", cwd.getChildFile (argv[3]), cwd.getChildFile (argv[4])); return 0; }
    if (argc > 2 && juce::String (argv[1]) == "--demo") { renderDemo (juce::File::getCurrentWorkingDirectory().getChildFile (argv[2])); return 0; }
    const auto finish = [] { std::cout << "\n" << checks - failures << " of " << checks << " checks passed" << std::endl; return failures == 0 ? 0 : 1; };
    if (argc > 1 && juce::String (argv[1]) == "--state") { testState(); testBoard(); return finish(); }
    if (argc > 1 && juce::String (argv[1]) == "--shake") { testMilkshake(); testNewTargets(); testOldModulation(); return finish(); }
    if (argc > 1 && juce::String (argv[1]) == "--hq") { testHq(); return finish(); }
    if (argc > 2 && juce::String (argv[1]) == "--look") { testEditor (argv[2]); return finish(); }      // interface only
    testFilter(); testHq(); testRouting(); testSequencer(); testClicks(); testGenerators(); testMilkshake(); testNewTargets(); testOldModulation(); testState(); testBoard(); testRealtime();
    if (argc > 1 && juce::String (argv[1]) == "--sound") return finish();                                // everything but the interface, for the build on the Mac
    testEditor (argc > 1 ? argv[1] : "");
    return finish();
}
