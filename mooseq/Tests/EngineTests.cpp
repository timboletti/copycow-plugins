#include "Engine/ArpEngine.h"
#include "Engine/Patterns.h"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <map>
#include <random>
#include <set>
#include <vector>

using namespace copycow;

static int failures = 0, checks = 0;
#define CHECK(c) do { ++checks; if (! (c)) { ++failures; std::printf ("  FAIL line %d: %s\n", __LINE__, #c); } } while (0)

struct Ev { long long t; bool on; int note; int vel; };
struct In { long long t; MidiIn e; };

static MidiIn on  (int n, int v = 100, int ch = 1) { return { MidiIn::Type::noteOn,  0, ch, n, v }; }
static MidiIn off (int n, int ch = 1)              { return { MidiIn::Type::noteOff, 0, ch, n, 0 }; }
static MidiIn pedal (int v)                        { return { MidiIn::Type::sustain, 0, 1, 0, v }; }

/** Every step plays; degrees run through the first k chord notes. */
static Steps up (int k) { Steps s; for (int i = 0; i < numSteps; ++i) s[(size_t) i] = { i % k, 100, 100, 100, false }; return s; }

/** Miniature host: song position, loop, arbitrary block sizes. */
struct Host
{
    ArpEngine e;
    ArpSettings s;
    double sr = 48000, bpm = 120, ppq = 0;
    bool playing = true, looping = false, splitsAtLoop = false, bypass = false;
    double loopStart = 0, loopEnd = 0;
    long long t = 0;
    std::vector<In> in;
    std::vector<Ev> out;
    std::array<int, 128> sounding {};

    void block (int n)
    {
        const double pps = bpm / 60 / sr;
        if (looping && splitsAtLoop && ppq < loopEnd)
        {
            const int toEnd = std::max (1, (int) std::ceil ((loopEnd - ppq) / pps - 1e-6));
            if (toEnd < n) { block (toEnd); block (n - toEnd); return; }
        }
        std::vector<MidiIn> ev;
        for (auto& i : in)
            if (i.t >= t && i.t < t + n) { auto x = i.e; x.sample = (int) (i.t - t); ev.push_back (x); }

        HostBlock b { n, sr, bpm, playing, ppq, looping, loopStart, loopEnd };
        if (bypass) e.processBypassed (b, ev.data(), (int) ev.size());
        else        e.process (b, s, ev.data(), (int) ev.size());

        int last = 0;
        for (int i = 0; i < e.output().size(); ++i)
        {
            auto& o = e.output()[i];
            CHECK (o.sample >= last && o.sample < std::max (1, n)); last = o.sample;
            // Lifecycle: strictly alternating on/off per pitch
            CHECK (sounding[(size_t) o.note] == (o.isOn ? 0 : 1));
            sounding[(size_t) o.note] = o.isOn ? 1 : 0;
            out.push_back ({ t + o.sample, o.isOn, o.note, o.velocity });
        }
        t += n;
        if (playing)
        {
            ppq += n * pps;
            if (looping && ppq >= loopEnd - 1e-9 && ppq - n * pps < loopEnd) ppq = loopStart + std::max (0.0, ppq - loopEnd);
        }
    }
    void run (long long samples, int size) { while (samples > 0) { int n = (int) std::min<long long> (size, samples); block (n); samples -= n; } }
    void runRandom (long long samples, std::mt19937& r) { while (samples > 0) { int n = (int) std::min<long long> (1 + r() % 1500, samples); block (n); samples -= n; } }
    Host() { s.steps = up (1); }
    int numSounding() const { int c = 0; for (int x : sounding) c += x; return c; }
    std::vector<Ev> ons() const { std::vector<Ev> r; for (auto& e2 : out) if (e2.on) r.push_back (e2); return r; }
};

static void gridAndOrder()
{
    std::puts ("grid, order, gate, velocity at many block sizes");
    std::vector<Ev> ref;
    for (int size : { 1, 16, 63, 64, 128, 441, 512, 1024, 4096 })
    {
        Host h; h.s.steps = up (3);
        h.in = { { 0, on (67, 90) }, { 0, on (60, 70) }, { 0, on (64, 80) } };
        h.run (48000 * 2, size);
        auto o = h.ons();
        CHECK (o.size() == 16);                       // 2 s at 120 bpm = 16 sixteenths
        const int want[] = { 60, 64, 67 }, vel[] = { 70, 80, 90 };
        for (size_t i = 0; i < o.size(); ++i)
        {
            CHECK (o[i].t == (long long) i * 6000);   // sample accurate
            CHECK (o[i].note == want[i % 3] && o[i].vel == vel[i % 3]);
        }
        for (auto& e : h.out) if (! e.on) CHECK (e.t % 6000 == 3000);  // gate 50 %
        if (ref.empty()) ref = h.out;
        CHECK (ref.size() == h.out.size());
        for (size_t i = 0; i < std::min (ref.size(), h.out.size()); ++i) CHECK (ref[i].t == h.out[i].t && ref[i].note == h.out[i].note);
    }
}

static void allDivisions()
{
    std::puts ("all 21 divisions stay on the grid for 5 minutes");
    for (auto& d : divisions)
        for (double bpm : { 73.37, 128.0, 174.0 })
        {
            Host h; h.sr = 44100; h.bpm = bpm; h.s.stepLength = d.quarters; h.s.gate = 1.0;
            h.in = { { 0, on (60) } };
            const long long len = 44100LL * 300;
            h.run (len, 512);
            const double step = d.quarters * 60 / bpm * 44100;
            auto o = h.ons();
            CHECK ((long long) o.size() == (long long) std::ceil (len / step - 1e-6));
            double worst = 0;
            for (size_t i = 0; i < o.size(); ++i) worst = std::max (worst, std::abs (o[i].t - i * step));
            CHECK (worst <= 1.01);
        }
}

static void transport()
{
    std::puts ("stop / start / jump");
    Host h; h.s.gate = 1.0;
    h.in = { { 0, on (60) } };
    h.run (10000, 256);
    h.playing = false; h.run (48000, 256);
    CHECK (h.numSounding() == 0);
    auto afterStop = h.ons().size();
    CHECK (afterStop == 2);                            // still-held clip note gives no stray note
    h.playing = true; h.ppq = 4.0; h.run (6000, 256);
    CHECK (h.ons().size() == afterStop + 1);
    CHECK (h.ons().back().t == 58000 + 0);              // restarts on the very first sample
    h.ppq = 16.1; h.run (4000, 256);                    // jump between steps: next step at 16.25
    CHECK (std::llabs (h.ons().back().t - (64000 + 3600)) <= 1);
}

static void loops()
{
    std::puts ("loop boundaries, hosts that split blocks and hosts that don't");
    for (bool split : { true, false })
        for (int size : { 64, 333, 512, 2048 })
            for (double len : { 1.0, 4.0, 0.75 })
            {
                Host h; h.looping = true; h.splitsAtLoop = split; h.loopStart = 4; h.loopEnd = 4 + len; h.ppq = 4;
                h.s.gate = 0.9;
                h.in = { { 0, on (60) }, { 0, on (64) } };
                h.run (48000 * 20, size);
                auto o = h.ons();
                CHECK (o.size() == 160);               // no double and no missing downbeat
                for (size_t i = 1; i < o.size(); ++i) CHECK (std::llabs (o[i].t - o[i - 1].t - 6000) <= 1);
            }
    // Reports loop points but only jumps at the next block
    Host h; h.looping = true; h.loopStart = 0; h.loopEnd = 1; h.in = { { 0, on (60) } };
    for (int pass = 0; pass < 20; ++pass) { h.ppq = 0; for (int i = 0; i < 24000 / 500; ++i) h.block (500); }
    CHECK (h.ons().size() == 80);
}

static void liveInput()
{
    std::puts ("adding / removing notes, pedal, channels, late keys, stopped host");
    { Host h; h.in = { { 0, on (60) }, { 13000, on (67) }, { 25000, off (60) }, { 37000, off (67) } };
      h.run (96000, 128);
      CHECK (h.ons().size() == 7); for (auto& e : h.ons()) CHECK (e.note == (e.t < 25000 ? 60 : 67));
      CHECK (h.numSounding() == 0); }
    { Host h; h.in = { { 0, pedal (127) }, { 0, on (60) }, { 100, off (60) }, { 30000, pedal (0) } };
      h.run (96000, 128); CHECK (h.ons().size() == 5 || h.ons().size() == 6); CHECK (h.numSounding() == 0); }
    { Host h; h.in = { { 0, on (60, 100, 1) }, { 0, on (60, 100, 2) }, { 100, off (60, 1) }, { 20000, off (60, 2) } };
      h.run (96000, 128); CHECK (h.ons().size() == 4); }
    { Host h; h.in = { { 480, on (60) }, { 7500, off (60) } };       // 10 ms late: plays now, once
      h.run (24000, 128); auto o = h.ons(); CHECK (o.size() == 2 && o[0].t == 480 && o[1].t == 6000); }
    { Host h; h.in = { { 2400, on (60) } };                          // 50 ms late: waits for the grid
      h.run (12000, 128); auto o = h.ons(); CHECK (o.size() == 1 && o[0].t == 6000); }
    { Host h; h.playing = false; h.in = { { 1234, on (60) }, { 20000, off (60) } };
      h.run (48000, 256); auto o = h.ons(); CHECK (o.size() == 4 && o[0].t == 1234 && o[1].t == 7234); CHECK (h.numSounding() == 0); }
}

static void bypassAndPanic()
{
    std::puts ("bypass and panic");
    Host h; h.s.gate = 1.0; h.in = { { 0, on (60) }, { 20000, on (72) }, { 30000, off (72) }, { 35000, on (74) }, { 50000, off (74) }, { 60000, off (60) } };
    h.run (15000, 256);
    h.bypass = true;  h.run (25000, 256);
    CHECK (h.sounding[74] == 1 && h.sounding[72] == 0 && h.sounding[60] == 0);
    h.bypass = false; h.block (1);
    CHECK (h.sounding[74] == 0 || h.ons().back().note == 74);
    h.run (60000, 256); CHECK (h.numSounding() == 0);

    Host p; p.s.gate = 1.0; p.in = { { 0, on (60) } }; p.run (1000, 256); CHECK (p.numSounding() == 1);
    p.e.panic(); p.run (48000, 256); CHECK (p.numSounding() == 0 && p.ons().size() == 1);
}

static milkshake::Settings shaken (std::mt19937& r)
{
    milkshake::Settings m;
    for (auto& s : m.slot)
    {
        s.shape = (int) (r() % 10); s.sync = r() & 1; s.rate = (float) (r() % 101) / 100; s.target = (int) (r() % 9); s.depth = r() % 2 ? (float) ((int) (r() % 201) - 100) / 100 : 0;
        if (r() % 4 == 0) s.extra[r() % 9] = (float) ((int) (r() % 201) - 100) / 100;
    }
    return m;
}

static void fuzz()
{
    std::puts ("fuzz: 400 random sessions, no hanging or doubled notes");
    for (unsigned seed = 1; seed <= 400; ++seed)
    {
        std::mt19937 r (seed);
        Host h; h.sr = std::vector<double> { 44100, 48000, 96000, 192000 }[r() % 4];
        for (int step = 0; step < 150; ++step)
        {
            switch (r() % 14)
            {
                case 0: h.playing = ! h.playing; break;
                case 1: h.bpm = 20 + r() % 480; break;
                case 2: h.s.stepLength = divisions[r() % divisions.size()].quarters; break;
                case 3: h.s.gate = 0.01 + (r() % 100) / 100.0; break;
                case 4: h.ppq = (int) (r() % 6400) / 100.0 - 4; break;
                case 5: h.looping = r() & 1; h.loopStart = r() % 16; h.loopEnd = h.loopStart + (1 + r() % 64) / 16.0; h.splitsAtLoop = r() & 1; break;
                case 6: h.bypass = r() % 3 == 0; break;
                case 7: h.s.marble = r() & 1; h.s.wild = (r() % 101) / 100.0; h.s.memory = (r() % 101) / 100.0; h.s.hold = r() % 3 == 0;
                        h.s.swing = (r() % 101) / 100.0; h.s.seed = r(); h.s.steps = patterns::random (r(), h.s.steps);
                        h.s.style = r() % 3 ? 0 : (int) (r() % 11); h.s.skip = r() % 3 == 0; if (r() % 2) h.s.mods = shaken (r); else h.s.mods = {}; break;
                case 8: if (r() % 4 == 0) h.e.panic(); break;
                case 9: h.in.push_back ({ h.t + (long long) (r() % 500), pedal (r() & 1 ? 127 : 0) }); break;
                default: { int n = 40 + r() % 40, c = 1 + r() % 3; h.in.push_back ({ h.t + (long long) (r() % 500), r() % 2 ? on (n, 1 + r() % 127, c) : off (n, c) }); }
            }
            std::stable_sort (h.in.begin(), h.in.end(), [] (auto& a, auto& b) { return a.t < b.t; });
            h.runRandom (1 + r() % 20000, r);
            h.in.clear();
        }
        // Let go of everything: silence must follow
        h.bypass = false; h.s.hold = false; h.s.mods = {}; for (auto& st : h.s.steps) st.length = 100;
        h.in.push_back ({ h.t, pedal (0) });
        for (int c = 1; c <= 3; ++c) for (int n = 40; n < 80; ++n) h.in.push_back ({ h.t, off (n, c) });
        h.runRandom ((long long) (h.sr * 60 / h.bpm * 7), r);
        CHECK (h.numSounding() == 0);
        if (h.numSounding()) std::printf ("  seed %u\n", seed);
    }
}

static std::vector<int> notesOf (Host& h, long long samples, int size = 256)
{ const auto n = h.ons().size(); h.run (samples, size); auto o = h.ons(); std::vector<int> v; for (auto i = n; i < o.size(); ++i) v.push_back (o[i].note); return v; }

static void stepsAndLanes()
{
    std::puts ("steps: rests, degrees, velocity, length, chance");
    Host h; h.s.gate = 0.5;
    for (auto& st : h.s.steps) st.degree = -1;
    h.s.steps[0] = { 0, 100, 100, 100, false }; h.s.steps[3] = { 4, 50, 200, 100, false }; h.s.steps[5] = { 2, 127, 50, 0, false };
    h.in = { { 0, on (60, 100) }, { 0, on (63, 100) }, { 0, on (67, 50) } };
    h.run (96000, 333);
    CHECK (h.out.size() == 4);
    CHECK (h.out[0].note == 60 && h.out[0].vel == 100 && h.out[1].t == 3000);
    CHECK (h.out[2].note == 75 && h.out[2].vel == 50 && h.out[2].t == 18000 && h.out[3].t == 24000);   // Eb an octave up, twice GATE

    Host c; for (auto& st : c.s.steps) st.chance = 50;
    c.in = { { 0, on (60) } }; c.run (96000LL * 200, 1024);
    CHECK (std::abs ((double) c.ons().size() / 3200.0 - 0.5) < 0.04);

    HeldNotes one; one.handle (on (60)); for (int d = 0; d < numDegrees; ++d) CHECK (ArpEngine::pitchOf (one, d) <= 84);
    HeldNotes high; high.handle (on (127)); CHECK (ArpEngine::pitchOf (high, 2) <= 127);
}

static void swingTest()
{
    std::puts ("swing at every block size, across loops, and while stopped");
    for (int size : { 1, 64, 500, 4096 })
        for (bool playing : { true, false })
        {
            Host h; h.s.swing = 0.5; h.playing = playing; h.in = { { 0, on (60) } };
            h.run (96000, size);
            auto o = h.ons(); CHECK (o.size() == 16);
            for (size_t i = 0; i < o.size(); ++i) CHECK (std::llabs (o[i].t - ((long long) i * 6000 + (i % 2 ? 1500 : 0))) <= 1);
        }
    for (bool split : { true, false })
    {
        Host h; h.s.swing = 0.8; h.looping = true; h.splitsAtLoop = split; h.loopStart = 4; h.loopEnd = 5; h.ppq = 4; h.in = { { 0, on (60) } };
        h.run (24000 * 20, 777); CHECK (h.ons().size() == 80);
    }
    Host l; l.s.swing = 0.5; l.in = { { 7300, on (60) } };     // key between the straight and the swung position
    l.run (12000, 64); CHECK (l.ons().size() == 1 && l.ons()[0].t == 7500);
}

static void holdTest()
{
    std::puts ("HOLD keeps the chord, the next chord replaces it");
    Host h; h.s.hold = true; h.s.steps = up (3);
    h.in = { { 0, on (60) }, { 0, on (64) }, { 5000, off (60) }, { 5500, off (64) }, { 47000, on (50) }, { 47100, on (53) }, { 49000, off (50) }, { 49000, off (53) } };
    h.run (96000, 256);
    std::set<int> before, after; for (auto& e : h.ons()) (e.t < 47000 ? before : after).insert (e.note);
    CHECK ((before == std::set<int> { 60, 64, 72 }) && (after == std::set<int> { 50, 53, 62 }));
    h.playing = false; h.run (48000, 256); CHECK (h.numSounding() == 0);
    h.playing = true; h.ppq = 0; CHECK (notesOf (h, 24000).size() == 4);      // still there after a stop
    h.s.hold = false; CHECK (notesOf (h, 24000).empty());
}

static void marbleTest()
{
    std::puts ("marbles: WILD, MEMORY, locks, chord notes only, back to FIX, KEEP");
    const auto chord = std::vector<In> { { 0, on (60) }, { 0, on (63) }, { 0, on (67) }, { 0, on (70) } };
    const long long round = 96000;
    const auto make = [&] (double wild, double memory, uint32_t seed = 7)
    { Host h; h.s.steps = patterns::factory()[0].steps; h.in = chord; h.s.marble = true; h.s.wild = wild; h.s.memory = memory; h.s.seed = seed; return h; };

    Host fix = make (0, 0); fix.s.marble = false; const auto original = notesOf (fix, round);
    CHECK (original.size() == 16);
    { auto h = make (0, 0); for (int i = 0; i < 5; ++i) CHECK (notesOf (h, round) == original); }

    { auto h = make (0.5, 1.0); const auto first = notesOf (h, round); CHECK (first != original);
      for (int i = 0; i < 10; ++i) CHECK (notesOf (h, round) == first); }               // full memory: frozen
    { auto h = make (0.5, 0.0); std::set<std::vector<int>> seen; for (int i = 0; i < 20; ++i) seen.insert (notesOf (h, round)); CHECK (seen.size() == 20); }
    { auto h = make (0.5, 0.8); auto last = notesOf (h, round); int same = 0, total = 0;
      Marbles m; m.restart (3); std::array<Step, 16> prev; const auto st = patterns::factory()[0].steps;
      for (int i = 0; i < 16; ++i) prev[(size_t) i] = m.get (st, i, 1.0);
      for (int r = 0; r < 200; ++r) { m.nextRound (3, 0.8); for (int i = 0; i < 16; ++i) { auto n = m.get (st, i, 1.0); same += n == prev[(size_t) i]; ++total; prev[(size_t) i] = n; } }
      CHECK (same > total * 0.78 && same < total * 0.93); (void) last; }

    { auto h = make (0.6, 0.3); notesOf (h, round * 3 + 12345); h.s.marble = false; notesOf (h, round - 12345); CHECK (notesOf (h, round) == original); }

    { auto h = make (1.0, 0.0); const std::set<int> allowed { 0, 3, 7, 10 };
      for (int i : { 0, 5, 9 }) h.s.steps[(size_t) i].locked = true;
      for (int r = 0; r < 100; ++r) { const auto base = h.out.size(); h.run (round, 512);
        for (auto i = base; i < h.out.size(); ++i) if (h.out[i].on) { CHECK (allowed.count (h.out[i].note % 12) == 1);
          const int idx = (int) (h.out[i].t / 6000 % 16); if (idx == 0 || idx == 5 || idx == 9) CHECK (h.out[i].note == original[(size_t) idx]); } } }

    // More WILD only adds marbles
    { Marbles m; m.restart (11); const auto& st = patterns::factory()[6].steps; int last = 0;
      for (int w = 0; w <= 100; ++w) { int n = 0; for (int i = 0; i < 16; ++i) n += m.get (st, i, w / 100.0) != st[(size_t) i]; CHECK (n >= last - 1); last = std::max (last, n); }
      CHECK (last >= 14); }

    // Same start, same music; and what KEEP stores is what was heard
    { auto a = make (0.7, 0.5), b = make (0.7, 0.5); CHECK (notesOf (a, round * 4, 100) == notesOf (b, round * 4, 999)); }
    { auto h = make (0.7, 1.0); const auto heard = notesOf (h, round); Steps kept;
      ArpEngine::Preview p; h.e.preview (h.s, p); kept = p.heard;
      h.s.steps = kept; h.s.marble = false; CHECK (notesOf (h, round) == heard); }
}

static void patternTest()
{
    std::puts ("ready-made patterns, 5000 random ones, names, saving");
    CHECK (patterns::factory().size() == 24);
    std::set<std::string> names, texts;
    for (auto& p : patterns::factory())
    {
        names.insert (p.name); texts.insert (patterns::toText (p.steps));
        int notes = 0; for (auto& st : p.steps) { notes += st.degree >= 0; CHECK (st.degree < numDegrees && st.velocity >= 1 && st.velocity <= 127 && (st.degree < 0 || st.length >= 20) && st.length <= 200 && st.chance > 0 && st.chance <= 100);
                                  CHECK (Step::unpack (st.pack()) == st); }
        CHECK (notes >= 3 && p.steps[0].degree >= 0);
    }
    CHECK (names.size() == 24 && texts.size() == 24);
    texts.clear(); names.clear();
    for (uint32_t i = 0; i < 5000; ++i)
    {
        Steps prev; prev[3] = { 5, 33, 44, 55, true };
        const auto st = patterns::random (i, prev); int notes = 0; std::set<int> degrees;
        CHECK (st == patterns::random (i, prev) && st[3] == prev[3] && st[0].degree >= 0);
        for (auto& x : st) { notes += x.degree >= 0; if (x.degree >= 0) degrees.insert (x.degree); CHECK (x.degree < numDegrees && x.velocity > 0 && x.velocity < 128 && x.length <= 200 && x.chance <= 100); }
        CHECK (notes >= 7 && degrees.size() >= 2);
        Steps back; CHECK (patterns::fromText (patterns::toText (st), back) && back == st);
        texts.insert (patterns::toText (st)); names.insert (patterns::randomName (i));
    }
    CHECK (texts.size() > 4500 && names.size() > 800);
    std::printf ("  %zu different patterns, %zu names\n", texts.size(), names.size());
    Steps untouched = up (2); CHECK (! patterns::fromText ("1,2,3", untouched) && untouched == up (2));
    CHECK (patterns::nextName ("MUDDY HOOF") == "MUDDY HOOF 2" && patterns::nextName ("MUDDY HOOF 9") == "MUDDY HOOF 10");
}

static void styles()
{
    std::puts ("ARP styles, SKIP MUTED");
    const auto play = [] (Style style, bool skip = false) { Host h; h.s.steps = patterns::factory()[0].steps; h.s.style = (int) style; h.s.skip = skip; h.in = { { 0, on (67) }, { 1, on (60) }, { 2, on (64) } }; h.run (96000, 300); h.out.clear(); return notesOf (h, 96000); };
    const std::map<Style, std::vector<int>> want {
        { Style::drawn, { 60, 64, 67, 72, 60 } }, { Style::up, { 60, 64, 67, 72, 76, 79, 60 } }, { Style::down, { 79, 76, 72, 67, 64, 60, 79 } },
        { Style::upDown, { 60, 64, 67, 72, 76, 79, 76 } }, { Style::downUp, { 79, 76, 72, 67, 64, 60, 64 } }, { Style::outIn, { 60, 79, 64, 76, 67, 72, 60 } },
        { Style::inOut, { 72, 67, 76, 64, 79, 60, 72 } }, { Style::thumb, { 60, 64, 60, 67, 60, 72 } }, { Style::pinky, { 60, 79, 64, 79, 67, 79 } }, { Style::played, { 67, 60, 64, 79, 72, 76, 67 } } };
    for (auto& [style, notes] : want) { const auto got = play (style); CHECK (got.size() == 16 && std::equal (notes.begin(), notes.end(), got.begin())); }
    CHECK (play (Style::dice) != play (Style::up));

    for (int size : { 64, 1000 })
    {
        Host h; h.s.steps = patterns::factory()[0].steps; for (size_t i : { 3u, 7u, 11u }) h.s.steps[i].degree = -1;
        h.s.skip = true; h.in = { { 0, on (60) }, { 0, on (64) }, { 0, on (67) } };
        const auto a = notesOf (h, 13 * 6000, size), b = notesOf (h, 13 * 6000, size);
        CHECK (a.size() == 13 && a == b);
        for (auto& st : h.s.steps) st.degree = -1;
        CHECK (notesOf (h, 48000, size).empty());
        for (int i = 0; i < 3; ++i) h.s.steps[(size_t) i] = { i, 100, 200, 100, false };
        h.s.gate = 1; h.s.swing = 1; notesOf (h, 480000, size);      // the host checks that nothing doubles
    }
}

static void shakes()
{
    std::puts ("MILK-SHAKE: every shape and target, all block sizes the same");
    using namespace milkshake;
    const auto make = [] (int shape, int target, float depth, bool sync = true) {
        Host h; h.s.steps = patterns::factory()[0].steps; h.in = { { 0, on (60) }, { 0, on (64) }, { 0, on (67) } };
        auto& s = h.s.mods.slot[2]; s.shape = shape; s.target = target; s.depth = depth; s.sync = sync; s.rate = sync ? 3.0f / 15 : 0.45f; return h; };
    const auto print = [] (Host& h) { std::vector<std::array<long long, 3>> v; for (auto& e : h.out) v.push_back ({ e.t, e.on ? 1 : 0, e.note * 1000 + e.vel }); return v; };

    auto plain = make (Sine, targetVelocity, 0); plain.run (192000, 512);
    for (int shape = 0; shape < kNumShapes; ++shape)
        for (int target = 0; target < numTargets; ++target)
        {
            std::vector<std::array<long long, 3>> first;
            const bool marble = target >= targetWild;
            for (int size : { 512, 1, 77, 3000 })
            {
                if (size == 1 && (shape + target) % 5) continue;
                auto h = make (shape, target, target == targetChance ? -1.0f : 0.8f); h.s.marble = marble; h.s.wild = 0.4; h.s.memory = 0.5; h.run (192000, size);
                if (first.empty()) first = print (h);
                const auto now = print (h);     // rounding may move an event by one sample
                CHECK (now.size() == first.size() && std::equal (now.begin(), now.end(), first.begin(), [] (auto& a, auto& b) { return std::llabs (a[0] - b[0]) <= 1 && a[1] == b[1] && a[2] == b[2]; }));
            }
            if (! marble) CHECK (first != print (plain));
        }
    auto saw = make (SawUp, targetVelocity, 1); saw.run (96000, 256); const auto o = saw.ons();
    CHECK (o.size() == 16 && o.front().vel < 60 && o.back().vel > 115);
    auto note = make (Dice, targetNote, 1); note.run (960000, 256); std::set<int> pitches; for (auto& e : note.ons()) { pitches.insert (e.note); CHECK (e.note % 12 == 0 || e.note % 12 == 4 || e.note % 12 == 7); } CHECK (pitches.size() == 6);

    // SWING moves, but no step gets lost or doubled - playing, looping, stopped
    for (int size : { 64, 500, 4096 })
        for (int mode = 0; mode < 3; ++mode)
        {
            auto h = make (Dice, targetSwing, 1); h.s.swing = 0.5; h.s.steps = up (1); h.playing = mode != 2; h.looping = mode == 1; h.loopStart = 0; h.loopEnd = 4;
            h.run (96000 * 10 - 100, size); CHECK (h.ons().size() == 160);
        }
    // One modulator on the next, and the table
    auto a = make (Triangle, targetVelocity, 1), b = make (Triangle, targetVelocity, 1); b.s.mods.slot[1].target = numTargets; b.s.mods.slot[1].depth = 1; b.s.mods.slot[1].shape = SawUp;
    a.run (384000, 512); b.run (384000, 512); CHECK (print (a) != print (b));
    auto c = make (Triangle, targetVelocity, 1); c.s.mods.slot[2].extra[targetGate] = -0.8f; c.run (384000, 512); CHECK (print (a) != print (c));
    // Preview is what sounds
    auto p = make (SawUp, targetNote, 0.6f); p.s.mods.slot[2].rate = 5.0f / 15; const auto heard = notesOf (p, 96000); ArpEngine::Preview view; p.e.preview (p.s, view); p.s.mods = {}; p.s.steps = view.heard; CHECK (notesOf (p, 96000) == heard);
}

static void longRun()
{
    std::puts ("8 hours of playback, sample accurate at the end");
    Host h; h.sr = 44100; h.bpm = 123.45; h.s.gate = 0.7;
    h.in = { { 0, on (60) }, { 0, on (63) }, { 0, on (67) } };
    const long long len = 44100LL * 3600 * 8;
    long long count = 0, lastOn = 0;
    while (h.t < len) { h.block (512); if (h.t > 512) h.in.clear(); for (auto& e : h.out) if (e.on) { ++count; lastOn = e.t; } h.out.clear(); }
    const double step = 0.25 * 60 / 123.45 * 44100;
    CHECK (std::abs (lastOn - (count - 1) * step) <= 2.0);
    // The run ends exactly on a step, so allow that step to fall on either side.
    CHECK (std::abs (count * step - h.t) <= step + 2.0);
}

int main()
{
    gridAndOrder(); allDivisions(); transport(); loops(); liveInput(); bypassAndPanic(); stepsAndLanes(); swingTest(); holdTest(); marbleTest(); patternTest(); styles(); shakes(); fuzz(); longRun();
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
