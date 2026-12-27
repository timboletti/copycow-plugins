#include "Engine/ArpEngine.h"
#include "Engine/Presets.h"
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
    int numSounding() const { int c = 0; for (int x : sounding) c += x; return c; }
    std::vector<Ev> ons() const { std::vector<Ev> r; for (auto& e2 : out) if (e2.on) r.push_back (e2); return r; }
};

static void gridAndOrder()
{
    std::puts ("grid, order, gate, velocity at many block sizes");
    std::vector<Ev> ref;
    for (int size : { 1, 16, 63, 64, 128, 441, 512, 1024, 4096 })
    {
        Host h;
        h.in = { { 0, on (67, 90) }, { 0, on (60, 70) }, { 0, on (64, 80) } };
        h.run (48000 * 2, size);
        auto o = h.ons();
        CHECK (o.size() == 16);                       // 2 s at 120 bpm = 16 sixteenths
        const int want[] = { 60, 64, 67 }, keys[] = { 70, 80, 90 };
        for (size_t i = 0; i < o.size(); ++i)
        {
            CHECK (o[i].t == (long long) i * 6000);   // sample accurate
            const double accent = i % 4 == 0 ? 0.74 : i % 2 == 0 ? 0.64 : 0.58;
            CHECK (o[i].note == want[i % 3] && std::abs (o[i].vel - accent * 1.27 * keys[i % 3]) <= 0.51);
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
      CHECK (h.ons().size() == 7); for (auto& e : h.ons()) CHECK (e.t < 13000 ? e.note == 60 : e.t >= 25000 ? e.note == 67 : (e.note == 60 || e.note == 67));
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

static Mods shaken (std::mt19937& r)
{
    Mods m;
    for (auto& x : m.range) x = 1 + (int) (r() % 4);
    for (auto& s : m.slot)
    {
        s.shape = (int) (r() % 10); s.sync = r() & 1; s.rate = (float) (r() % 101) / 100; s.target = (int) (r() % 9); s.depth = r() % 2 ? (float) ((int) (r() % 201) - 100) / 100 : 0;
        if (r() % 4 == 0) s.extra[r() % 9] = (float) ((int) (r() % 201) - 100) / 100;
    }
    return m;
}

static void use (ArpSettings& s, const presets::Preset& p)
{
    s.belt = p.belt; s.order = p.order; s.climb = p.climb; s.gate = p.gate * 0.01; s.swing = p.swing * 0.01; s.wild = p.wild * 0.01; s.marbles = p.marbles * 0.01; s.memory = p.memory * 0.01;
    s.drunk = p.drunk; s.stoned = p.stoned; s.spaced = p.spaced; s.skip = p.skip; s.restart = p.restart; s.seed = p.seed; s.stepLength = divisions[(size_t) p.rate].quarters;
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
                case 7: { const auto step = h.s.stepLength; use (h.s, presets::random (r())); h.s.stepLength = step; h.s.wild = (r() % 101) / 100.0; h.s.marbles = r() % 2 ? 0 : (r() % 101) / 100.0; h.s.memory = (r() % 101) / 100.0; h.s.swing = (r() % 101) / 100.0; h.s.hold = r() % 3 == 0; h.s.jam = r() % 5 == 0;
                          h.s.keep = r() % 4 == 0; h.s.keepFrom = (int) (r() % 200) - 50; h.s.restart = r() & 1; h.s.asleep = r() % 3 ? 0 : (uint8_t) (r() % 64); std::shuffle (h.s.line.begin(), h.s.line.end(), r);
                          if (r() % 2) h.s.mods = shaken (r); else h.s.mods = {}; if (r() % 3 == 0) h.e.treat ((int) (r() % 6), (Food) (r() % numFoods)); break; }
                case 8: if (r() % 4 == 0) h.e.panic(); break;
                case 9: h.in.push_back ({ h.t + (long long) (r() % 500), pedal (r() & 1 ? 127 : 0) }); break;
                default: { int n = 40 + r() % 40, c = 1 + r() % 3; h.in.push_back ({ h.t + (long long) (r() % 500), r() % 2 ? on (n, 1 + r() % 127, c) : off (n, c) }); }
            }
            std::stable_sort (h.in.begin(), h.in.end(), [] (auto& a, auto& b) { return a.t < b.t; });
            h.runRandom (1 + r() % 20000, r);
            h.in.clear();
        }
        // Let go of everything: silence must follow
        h.bypass = false; h.s.hold = h.s.jam = false; h.s.mods = {};
        h.in.push_back ({ h.t, pedal (0) });
        for (int c = 1; c <= 3; ++c) for (int n = 40; n < 80; ++n) h.in.push_back ({ h.t, off (n, c) });
        h.runRandom ((long long) (h.sr * 60 / h.bpm * 30), r);       // a turnip at 1/1 dotted is long
        CHECK (h.numSounding() == 0);
        if (h.numSounding()) std::printf ("  seed %u\n", seed);
    }
}

static std::vector<int> notesOf (Host& h, long long samples, int size = 256)
{ const auto n = h.ons().size(); h.run (samples, size); auto o = h.ons(); std::vector<int> v; for (auto i = n; i < o.size(); ++i) v.push_back (o[i].note); return v; }

static Belt all (Food f) { Belt b; b.fill (bit (f)); return b; }
static const std::vector<In> triad { { 0, on (60) }, { 0, on (64) }, { 0, on (67) } };

static void foods()
{
    std::puts ("foods: empty, hay, apple, pumpkin, turnip, chili, salt, marble, treats");
    const auto eat = [] (Food f) { Host h; h.s.belt = all (empty); h.s.belt[0] = bit (f); h.in = triad; h.run (24000, 333); return h.out; };
    CHECK (eat (empty).empty());
    auto o = eat (hay);     CHECK (o.size() == 2 && o[0].note == 60 && o[0].vel == 94 && o[1].t == 3000);
    o = eat (apple);        CHECK (o.size() == 2 && o[0].note == 72);
    o = eat (pumpkin);      CHECK (o.size() == 2 && o[0].note == 48);
    o = eat (turnip);       CHECK (o.size() == 2 && o[0].note == 60 && o[1].t == 11400);
    o = eat (salt);         CHECK (o.size() == 2 && o[0].vel == 127);
    o = eat (chili);        CHECK (o.size() == 6 && o[2].t == 2000 && o[4].t == 4000 && o[2].on && o[4].on && o[4].note == 60 && o[4].vel < o[0].vel);
    { Host h; h.s.belt = all (marble); h.in = triad; h.run (960000, 512); std::set<int> seen; for (auto& e : h.ons()) seen.insert (e.note); CHECK ((seen == std::set<int> { 60, 64, 67, 72, 76, 79 })); }

    // Several at once
    const auto both = [] (std::initializer_list<Food> foods, int order = onward) { Host h; h.s.order = order; h.s.belt = all (empty); for (auto f : foods) h.s.belt[0] = with (h.s.belt[0], f); h.in = triad; h.run (24000, 333); return h.out; };
    o = both ({ apple, salt });          CHECK (o.size() == 2 && o[0].note == 72 && o[0].vel == 127);
    o = both ({ chili, apple, salt });   CHECK (o.size() == 6 && o[0].note == 72 && o[2].t == 2000);
    o = both ({ chili, turnip });        CHECK (o.size() == 6 && o[4].t == 4000 && o[5].t > 11000);
    o = both ({ trough });               CHECK (o.size() == 6 && o[0].t == 0 && o[1].t == 0 && o[2].t == 0 && o[0].on && o[2].on && o[2].note == 67);
    o = both ({ trough, apple, turnip }); CHECK (o.size() == 6 && o[0].note == 72 && o[3].t == 11400);
    CHECK (with (with (0, apple), pumpkin) == bit (pumpkin) && with (with (0, hay), chili) == bit (chili) && with (bit (chili), hay) == bit (hay) && with (255, empty) == 0);

    // Rests don't use up a turn, so the melody goes on
    { Host h; h.s.belt = presets::beltOf ("h.hh..h........."); h.in = triad; h.run (96000, 100); auto n = h.ons(); CHECK (n.size() == 4 && n[0].note == 60 && n[1].note == 64 && n[2].note == 67 && n[3].note == 60); }
    // Two treats add up
    { Host h; h.in = { { 0, on (60) } }; h.block (10); h.e.treat (0, chili); h.e.treat (0, apple); h.run (24000, 512); int high = 0; for (auto& e : h.ons()) if (e.t > 0) { high += e.note == 72; CHECK (e.note == 72); } CHECK (high == 10); }
    // A treat: two bars of chili for the middle cow
    { Host h; h.s.restart = false; h.in = triad; h.block (10); h.e.treat (1, chili); h.run (96000 * 3, 512); std::map<int, int> n; for (auto& e : h.ons()) if (e.t >= 6000) ++n[e.note]; CHECK (n[60] == 15 || n[60] == 16); CHECK (n[64] > 16 && n[64] < 48); }
}

static void herdTest()
{
    // RESTART: every round the same, first cow on the one. Off: the way goes on
    { Host h; h.in = triad; h.run (96000 * 3, 512); const auto o = h.ons(); CHECK (o.size() == 48); for (size_t i = 0; i < o.size(); ++i) CHECK (o[i].note == (std::array<int, 3> { 60, 64, 67 })[i % 16 % 3]); }
    { Host h; h.s.restart = false; h.in = triad; h.run (96000 * 3, 512); const auto o = h.ons(); for (size_t i = 0; i < o.size(); ++i) CHECK (o[i].note == (std::array<int, 3> { 60, 64, 67 })[i % 3]); }
    std::puts ("herd: ways, climbing, standing elsewhere, sleeping, SKIP MUTED, JAM");
    const auto play = [] (int order, int climb, auto change) { Host h; h.s.restart = false; h.s.order = order; h.s.climb = climb; change (h.s); h.in = { { 0, on (67) }, { 1, on (60) }, { 2, on (64) } }; h.playing = true; h.ppq = 0;
        std::vector<int> v; h.run (96000, 300); h.out.clear(); h.run (96000 * 2, 300); for (auto& e : h.ons()) v.push_back (e.note); return v; };
    const auto same = [] (ArpSettings&) {};
    // From step 16 on: 16 % 6 = 4 and so on
    const std::map<int, std::vector<int>> want {
        { onward, { 76, 79, 60, 64, 67, 72, 76 } }, { backward, { 64, 60, 79, 76, 72, 67, 64 } }, { thereAndBack, { 76, 72, 67, 64, 60, 64 } }, { outIn, { 67, 72, 60, 79, 64, 76, 67 } },
        { inOut, { 79, 60, 72, 67, 76, 64, 79 } }, { leader, { 60, 76, 60, 79, 60, 64, 60, 67 } }, { asPlayed, { 72, 76, 67, 60, 64, 79, 72 } } };
    for (auto& [order, notes] : want) { const auto got = play (order, 2, same); CHECK (got.size() == 32 && std::equal (notes.begin(), notes.end(), got.begin())); }
    CHECK (play (choir, 1, same).size() == 96);
    { const auto d = play (diceOrder, 2, same); std::set<int> seen (d.begin(), d.end()); CHECK (seen.size() == 6); }
    { const auto v = play (onward, 1, [] (ArpSettings& s) { s.line = { 2, 0, 1, 3, 4, 5 }; }); CHECK (v[0] == 60 && v[1] == 64 && v[2] == 67 && v[3] == 60); }   // 67 60 64, second of them first
    { const auto v = play (onward, 1, [] (ArpSettings& s) { s.asleep = 1 << 1; }); CHECK (v.size() == 21 || v.size() == 22); CHECK (std::count (v.begin(), v.end(), 64) == 0); }

    for (int size : { 64, 1000 })
    {
        Host h; h.s.belt = presets::beltOf ("hah.hhh.hhh.hhhh"); h.s.skip = true; h.s.restart = false; h.in = triad; h.run (96000 * 13, size);
        const auto o = h.ons(); CHECK (o.size() == 16 * 13);
        for (size_t i = 0; i < o.size(); ++i) CHECK (o[i].t == (long long) i * 6000 && o[i].note == (std::array<int, 3> { 60, 64, 67 })[i % 3] + (i % 13 == 1 ? 12 : 0));
        h.s.belt = all (empty); const auto n = h.ons().size(); h.run (48000, size); CHECK (h.ons().size() == n);
    }
    { Host h; h.s.jam = true; h.run (48000, 256); CHECK (h.ons().size() == 8 && h.ons()[0].note == 57); h.in = { { 48000, on (60) } }; h.run (24000, 256); CHECK (h.ons().back().note == 60);
      h.playing = false; h.in.clear(); h.in = { { h.t, off (60) } }; h.run (48000, 256); CHECK (h.numSounding() == 0); const auto n = h.out.size(); h.run (48000, 256); CHECK (h.out.size() == n); }
    { Host h; for (int i = 0; i < 9; ++i) h.in.push_back ({ 0, on (60 + i) }); h.run (96000, 256); for (auto& e : h.ons()) CHECK (e.note < 66); }          // the six lowest
    { Host h; h.s.climb = 4; h.s.belt = all (apple); h.in = { { 0, on (120) }, { 0, on (127) } }; h.run (96000, 256); CHECK (h.ons().size() == 16); }        // stays in range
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
    Host h; h.s.hold = true; h.s.climb = 2;
    h.in = { { 0, on (60) }, { 0, on (64) }, { 5000, off (60) }, { 5500, off (64) }, { 47000, on (50) }, { 47100, on (53) }, { 49000, off (50) }, { 49000, off (53) } };
    h.run (96000, 256);
    std::set<int> before, after; for (auto& e : h.ons()) (e.t < 47000 ? before : after).insert (e.note);
    CHECK ((before == std::set<int> { 60, 64, 72, 76 }) && (after == std::set<int> { 50, 53, 62, 65 }));
    h.playing = false; h.run (48000, 256); CHECK (h.numSounding() == 0);
    h.playing = true; h.ppq = 0; CHECK (notesOf (h, 24000).size() == 4);      // still there after a stop
    h.s.hold = false; CHECK (notesOf (h, 24000).empty());
}

static void moods()
{
    std::puts ("moods and WILD: clean at 0, notes of the chord only, same at every block size, no early or lost downbeat, KEEP");
    const auto print = [] (Host& h) { std::vector<std::array<long long, 3>> v; for (auto& e : h.out) v.push_back ({ e.t, e.on ? 1 : 0, e.note * 1000 + e.vel }); return v; };
    // Two echoes at the same moment may swap places when one of them is rounded to the next sample
    const auto near = [] (auto x, auto y) {
        const auto notes = [] (auto& v) { v.erase (std::remove_if (v.begin(), v.end(), [] (auto& e) { return e[1] == 0; }), v.end()); std::sort (v.begin(), v.end(), [] (auto& a, auto& b) { return std::make_pair (a[2], a[0]) < std::make_pair (b[2], b[0]); }); };
        notes (x); notes (y);
        return x.size() == y.size() && std::equal (x.begin(), x.end(), y.begin(), [] (auto& a, auto& b) { return std::llabs (a[0] - b[0]) <= 1 && a[2] == b[2]; }); };
    Host plain; plain.in = triad; plain.run (96000 * 4, 512); const auto clean = print (plain);

    for (int m = 0; m < 8; ++m)
        for (double wild : { 0.0, 0.5, 1.0 })
        {
            const auto make = [&] { Host h; h.in = triad; h.s.climb = 1; h.s.drunk = m & 1; h.s.stoned = m & 2; h.s.spaced = m & 4; h.s.wild = wild; h.s.seed = 5; return h; };
            std::vector<std::array<long long, 3>> first;
            for (int size : { 512, 64, 77, 3000 })
            {
                auto h = make(); h.run (96000 * 4, size); const auto now = print (h);
                if (first.empty()) first = now;
                CHECK (near (now, first));
                for (auto& e : h.ons()) { const int k = e.note % 12; CHECK (k == 0 || k == 4 || k == 7); }
            }
            CHECK ((first == clean) == (m == 0 && wild == 0.0));

            // Song loop over one bar: every pass alike, and the first beat never early
            for (bool split : { true, false })
            {
                auto h = make(); h.looping = true; h.splitsAtLoop = split; h.loopStart = 4; h.loopEnd = 8; h.ppq = 4; h.s.spaced = false;
                h.run (96000, 441); h.out.clear(); const auto from = h.t; h.run (96000 * 3, 441);
                std::array<int, 3> n {}; for (auto& e : h.ons()) ++n[(size_t) std::min (2LL, (e.t - from) / 96000)];
                CHECK (n[0] == n[1] && n[1] == n[2]);
            }
        }

    // DRUNK comes early as well as late, STONED only late
    for (bool drunk : { true, false })
    {
        Host h; h.in = { { 0, on (60) } }; h.s.drunk = drunk; h.s.stoned = ! drunk; h.s.gate = 0.3; h.run (96000 * 8, 512);
        int early = 0, late = 0; for (auto& e : h.ons()) { const auto x = (e.t + 3000) % 6000 - 3000; early += x < -30; late += x > 30; if ((e.t + 3000) / 6000 % 4 == 0) CHECK (x >= 0); }
        CHECK (late > 20 && (early > 20) == drunk);
    }

    // KEEP repeats exactly what was heard, whatever the moods do
    for (int m = 0; m < 8; ++m)
        for (bool skip : { false, true })
        {
            Host h; h.in = triad; h.s.belt = presets::beltOf ("hchm.as.htmhp.ac"); h.s.skip = skip; h.s.climb = 2; h.s.drunk = m & 1; h.s.stoned = m & 2; h.s.spaced = m & 4; h.s.wild = 0.7; h.s.seed = 77;
            const long long round = (skip ? 13 : 16) * 6000; h.run (round * 5, 480);
            // what the third round really was, from a second host
            h.s.keepFrom = h.e.roundToKeep (h.s); CHECK (h.s.keepFrom == 4 * round / 6000);
            h.s.keep = true; h.run (round * 2, 480);
            std::vector<std::array<long long, 3>> a, b; for (auto& e : h.out) if (e.on) { if (e.t >= round * 5 + 24000 && e.t < round * 6) a.push_back ({ e.t, e.note, e.vel }); if (e.t >= round * 6 + 24000 && e.t < round * 7) b.push_back ({ e.t - round, e.note, e.vel }); }
            if (! (h.s.drunk && skip)) CHECK (a == b);            // with an odd loop the beats move, and with them who may be early
            if (m == 0) { std::vector<int> x, y; for (auto& e : h.ons()) { if (e.t >= round * 4 && e.t < round * 5) x.push_back (e.note); if (e.t >= round * 5 && e.t < round * 6) y.push_back (e.note); } CHECK (x == y && ! x.empty()); }
        }
}

static void marbleTest()
{
    std::puts ("MARBLES: only chord notes, more knob more marbles, MEMORY from new every round to frozen, same at every block size");
    const long long bar = 96000;
    const auto bars = [&] (double amount, double memory, int n, int size = 512, uint32_t seed = 9) { Host h; h.in = triad; h.s.marbles = amount; h.s.memory = memory; h.s.seed = seed; h.run (bar * n, size);
        std::vector<std::vector<int>> v ((size_t) n); for (auto& e : h.ons()) { const int k = e.note % 12; CHECK (k == 0 || k == 4 || k == 7); CHECK (e.t % 6000 == 0); v[(size_t) (e.t / bar)].push_back (e.note * 100 + (int) (e.t % bar / 6000)); } return v; };
    const auto plain = bars (0, 0.5, 6);
    for (auto& b : plain) CHECK (b == plain[0]);
    { auto v = bars (0.6, 1.0, 12); CHECK (v[0] != plain[0]); for (auto& b : v) CHECK (b == v[0]); }
    { auto v = bars (0.6, 0.0, 20); std::set<std::vector<int>> seen (v.begin(), v.end()); CHECK (seen.size() == 20); }
    { auto v = bars (0.6, 0.8, 60); int same = 0, total = 0; for (size_t i = 1; i < v.size(); ++i) for (int x : v[i]) { ++total; same += std::count (v[i - 1].begin(), v[i - 1].end(), x) > 0; } CHECK (same > total * 0.75 && same < total * 0.97); }
    int last = 0;
    for (double amount : { 0.1, 0.3, 0.6, 1.0 }) { auto v = bars (amount, 0.0, 30); int moved = 0; for (auto& b : v) for (int x : b) moved += std::count (plain[0].begin(), plain[0].end(), x) == 0; CHECK (moved > last); last = moved; }
    CHECK (last > 30 * 12);
    CHECK (bars (0.7, 0.5, 8, 64) == bars (0.7, 0.5, 8, 3000));
}

static void presetTest()
{
    std::puts ("420 presets, 5000 times RANDOM");
    std::set<std::string> names; std::set<std::vector<int>> tunes;
    for (int i = 0; i < presets::total; ++i)
    {
        const auto p = presets::make (i); names.insert (p.name);
        Host h; use (h.s, p); h.in = { { 0, on (57) }, { 0, on (60) }, { 0, on (64) }, { 0, on (67) } }; h.run (96000 * 2, 512);
        std::vector<int> tune; for (auto& e : h.ons()) { tune.push_back (e.note * 1000 + e.vel); tune.push_back ((int) (e.t / 500)); }
        CHECK (h.ons().size() >= 4); tunes.insert (tune);
        if (h.ons().size() < 4) std::printf ("  %d %s: %zu notes\n", i, p.name.c_str(), h.ons().size());
        if (p.skip) { int n = 0; for (auto f : p.belt) n += f != 0; CHECK (n != 8 && n != 16 && n != 4); }
    }
    CHECK (names.size() == presets::total); CHECK (tunes.size() == presets::total);
    std::set<Belt> belts;
    for (uint32_t i = 0; i < 5000; ++i)
    {
        const auto p = presets::random (i); int n = 0; for (auto f : p.belt) { n += f != 0; CHECK (! (has (f, apple) && has (f, pumpkin)) && ! (has (f, hay) && f != bit (hay))); }
        CHECK (n >= 3 && p.climb >= 1 && p.climb <= 4 && p.gate > 0 && p.gate <= 100 && p.order < numOrders); belts.insert (p.belt);
    }
    CHECK (belts.size() > 4400);
}

static void shakes()
{
    std::puts ("MILK-SHAKE: every shape and target, all block sizes the same");
    using namespace milkshake;
    const auto make = [] (int shape, int target, float depth, bool sync = true) {
        Host h; h.in = triad;
        auto& s = h.s.mods.slot[2]; s.shape = shape; s.target = target; s.depth = depth; s.sync = sync; s.rate = sync ? 3.0f / 15 : 0.45f; return h; };
    const auto print = [] (Host& h) { std::vector<std::array<long long, 3>> v; for (auto& e : h.out) v.push_back ({ e.t, e.on ? 1 : 0, e.note * 1000 + e.vel }); return v; };

    auto plain = make (Sine, targetVelocity, 0); plain.s.wild = 0.3; plain.s.marbles = 0.4; plain.run (192000, 512);
    for (int shape = 0; shape < kNumShapes; ++shape)
        for (int target = 0; target < numTargets; ++target)
        {
            std::vector<std::array<long long, 3>> first;
                        for (int size : { 512, 1, 77, 3000 })
            {
                if (size == 1 && (shape + target) % 5) continue;
                auto h = make (shape, target, target == targetChance ? -1.0f : 0.8f); h.s.wild = 0.3; h.s.marbles = 0.4; h.run (192000, size);
                if (first.empty()) first = print (h);
                const auto now = print (h);     // rounding may move an event by one sample
                CHECK (now.size() == first.size() && std::equal (now.begin(), now.end(), first.begin(), [] (auto& a, auto& b) { return std::llabs (a[0] - b[0]) <= 1 && a[1] == b[1] && a[2] == b[2]; }));
            }
            if (target != targetMemory) CHECK (first != print (plain));   // too few rounds to tell
        }
    auto saw = make (SawUp, targetVelocity, 1); saw.run (96000, 256); const auto o = saw.ons();
    CHECK (o.size() == 16 && o.front().vel < 60 && o.back().vel > 115);
    auto note = make (Dice, targetNote, 1); note.run (960000, 256); std::set<int> pitches; for (auto& e : note.ons()) { pitches.insert (e.note); CHECK (e.note % 12 == 0 || e.note % 12 == 4 || e.note % 12 == 7); } CHECK (pitches.size() == 3);
    auto high = make (Dice, targetOctave, 1); high.run (960000, 256); pitches.clear(); for (auto& e : high.ons()) pitches.insert (e.note); CHECK (pitches.size() >= 12);
    auto r1 = make (Sine, targetVelocity, 0.2f), r4 = r1; r4.s.mods.range[2] = 4; r1.run (192000, 512); r4.run (192000, 512); int low = 127, lowest = 127; for (auto& e : r1.ons()) low = std::min (low, e.vel); for (auto& e : r4.ons()) lowest = std::min (lowest, e.vel); CHECK (lowest < low - 20);

    // SWING moves, but no step gets lost or doubled - playing, looping, stopped
    for (int size : { 64, 500, 4096 })
        for (int mode = 0; mode < 3; ++mode)
        {
            auto h = make (Dice, targetSwing, 1); h.s.swing = 0.5; h.playing = mode != 2; h.looping = mode == 1; h.loopStart = 0; h.loopEnd = 4;
            h.run (96000 * 10 - 100, size); CHECK (h.ons().size() == 160);
        }
    // One modulator on the next, and the table
    auto a = make (Triangle, targetVelocity, 1), b = make (Triangle, targetVelocity, 1); b.s.mods.slot[1].target = numTargets; b.s.mods.slot[1].depth = 1; b.s.mods.slot[1].shape = SawUp;
    a.run (384000, 512); b.run (384000, 512); CHECK (print (a) != print (b));
    auto c = make (Triangle, targetVelocity, 1); c.s.mods.slot[2].extra[targetGate] = -0.8f; c.run (384000, 512); CHECK (print (a) != print (c));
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
    gridAndOrder(); allDivisions(); transport(); loops(); liveInput(); bypassAndPanic(); foods(); herdTest(); swingTest(); holdTest(); moods(); marbleTest(); presetTest(); shakes(); fuzz(); longRun();
    std::printf ("%d checks, %d failures\n", checks, failures);
    return failures ? 1 : 0;
}
