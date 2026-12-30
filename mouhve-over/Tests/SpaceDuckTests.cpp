#include "TestTools.h"
#include "plugin/PluginProcessor.h"
#include "gui/PluginEditor.h"
#include <ctime>
#include <set>

using namespace spaceduck;

static Audio render (const Audio& in, const Audio* sc, const Settings& s, double fs, int block = 512, SpectralDucker* reuse = nullptr)
{
    SpectralDucker local;
    auto& e = reuse != nullptr ? *reuse : local;
    if (reuse == nullptr) { e.setSettings (s); e.prepare (fs); }
    e.setSettings (s);
    Audio out (in);
    for (int p = 0; p < in.getNumSamples(); p += block)
    {
        const auto n = std::min (block, in.getNumSamples() - p);
        float* m[2] { out.getWritePointer (0, p), out.getWritePointer (out.getNumChannels() - 1, p) };
        const float* x[2] { nullptr, nullptr };
        if (sc != nullptr) { x[0] = sc->getReadPointer (0, p); x[1] = sc->getReadPointer (sc->getNumChannels() - 1, p); }
        e.process (m, out.getNumChannels(), sc != nullptr ? x : nullptr, sc != nullptr ? sc->getNumChannels() : 0, n);
    }
    return out;
}

/** Stand vom 26.12.2026 mittags, muss erhalten bleiben. */
static std::vector<ducks::PresetManager::Factory> formerPresets()
{
    return {
        { "Default",              {} },
        { "Kick > Bass",          { { ids::amount, 60 }, { ids::attack, 2 },  { ids::release, 90 },  { ids::highCut, 400 } } },
        { "Kick > Bass Tight",    { { ids::amount, 85 }, { ids::attack, 1 },  { ids::release, 45 },  { ids::highCut, 250 } } },
        { "Vocal > Music",        { { ids::amount, 35 }, { ids::attack, 12 }, { ids::release, 220 }, { ids::lowCut, 180 }, { ids::highCut, 9000 } } },
        { "Snare > Synth",        { { ids::amount, 55 }, { ids::attack, 1 },  { ids::release, 110 }, { ids::lowCut, 150 }, { ids::highCut, 8000 } } },
        { "Lead > Pads",          { { ids::amount, 40 }, { ids::attack, 25 }, { ids::release, 350 }, { ids::lowCut, 250 } } },
        { "Drums > Everything",   { { ids::amount, 30 }, { ids::attack, 3 },  { ids::release, 100 } } },
        { "Deep Pump",            { { ids::amount, 100 }, { ids::attack, 4 }, { ids::release, 320 } } },
    };
}

static void engineTests()
{
    const double fs = 48000;
    const int n = (int) fs * 3, from = (int) fs;
    Settings s; s.amount = 0.5f;           // Zieltiefe 15 dB

    std::cout << "\nTransparenz\n";
    for (double rate : { 44100.0, 48000.0, 88200.0, 96000.0, 176400.0, 192000.0 })
    {
        const auto in = noise (2, (int) rate, 0.2f, 1);
        SpectralDucker e; e.setSettings (s); e.prepare (rate);
        const auto out = render (in, nullptr, s, rate, 512, &e);
        const auto d = nullDepth (in, out, e.getLatencySamples(), 0);
        check (d < -110, "Ohne Sidechain bitnah identisch bei " + juce::String (rate) + " Hz, Latenz " + juce::String (e.getLatencySamples()), dB (d));
    }
    const auto in = noise (2, n, 0.1f, 2);
    const auto sc1k = sine (2, n, fs, 1000, 0.5f);
    {
        auto t = s; t.mix = 0; const auto d = nullDepth (in, render (in, &sc1k, t, fs), 2048, 0);
        check (d < -110, "Mix 0 % loescht sich gegen das Original aus", dB (d));
        t = s; t.bypass = true; const auto e = nullDepth (in, render (in, &sc1k, t, fs), 2048, 0);
        check (e < -200, "Bypass ist bitgenau", dB (e));
        t = s; t.amount = 0; const auto a = nullDepth (in, render (in, &sc1k, t, fs), 2048, 0);
        check (a < -110, "Amount 0 % veraendert nichts", dB (a));
    }

    std::cout << "\nFrequenzgenauigkeit (Sidechain: Sinus 1 kHz, Main: Rauschen)\n";
    auto change = [&] (const Audio& o, double lo, double hi, int ch = 0)
    { return bandPower (o, ch, fs, lo, hi, from + 2048) - bandPower (in, ch, fs, lo, hi, from); };
    {
        const auto out = render (in, &sc1k, s, fs);
        const auto c = change (out, 970, 1030), l = change (out, 50, 400), h = change (out, 2500, 16000);
        check (c < -11 && c > -16, "Absenkung bei 1 kHz", dB (c));
        check (std::abs (l) < 0.3, "50-400 Hz unberuehrt", dB (l));
        check (std::abs (h) < 0.3, "2,5-16 kHz unberuehrt", dB (h));
    }

    std::cout << "\nKick erkennen\n";
    {
        // Kick mit Tonhoehenabfall, dazu laute Hi-Hats. Gemessen wird 10 bis 130 ms nach jedem Schlag.
        const int len = (int) fs * 6; const auto bed = noise (2, len, 0.1f, 40), hiss = noise (2, len, 0.5f, 41);
        auto make = [&] (double f0, float hats)
        {
            Audio b (2, len); double previous[2] {};
            for (int i = 0; i < len; ++i) { const auto t = (i % 24000) / fs, h = ((i + 12000) % 24000) / fs;
                const auto k = 0.6 * std::sin (juce::MathConstants<double>::twoPi * (f0 * t + 180 * 0.015 * (1 - std::exp (-t / 0.015)))) * std::exp (-t / 0.18);
                for (int c = 0; c < 2; ++c) { const double x = hiss.getSample (c, i); b.setSample (c, i, (float) (k + hats * (x - previous[c]) * std::exp (-h / 0.05))); previous[c] = x; } }
            return b;
        };
        auto drop = [&] (const Audio& o, double lo, double hi)
        {
            auto power = [&] (const Audio& b, int shift) { double p = 0; for (int hit = 2; hit < 11; ++hit) { Audio cut (1, 8192); cut.clear(); cut.copyFrom (0, 0, b, 0, hit * 24000 + 480 + shift, 5760); p += std::pow (10.0, bandPower (cut, 0, fs, lo, hi, 0) / 10); } return 10 * std::log10 (p); };
            return power (o, 2048) - power (bed, 0);
        };
        for (double f0 : { 45.0, 50.0, 55.0, 62.0 })
        {
            const auto k = make (f0, 0.0f), loop = make (f0, 1.0f);
            const auto a = render (bed, &k, s, fs), b = render (bed, &loop, s, fs);
            const auto ground = drop (a, f0 * 0.85, f0 * 1.2), upper = drop (a, 110, 180), withHats = drop (b, f0 * 0.85, f0 * 1.2);
            check (ground < -13 && ground < upper - 1, "Kick " + juce::String (f0) + " Hz: am Grundton am staerksten", dB (ground) + ", bei 110-180 Hz " + dB (upper));
            check (std::abs (withHats - ground) < 0.7, "   auch mit lauten Hi-Hats", dB (withHats));
        }
    }

    std::cout << "\nPegelunabhaengigkeit\n";
    {
        double lo = 99, hi = -99;
        for (float level : { -6.0f, -18.0f, -30.0f, -42.0f })
        {
            const auto sc = sine (2, n, fs, 1000, juce::Decibels::decibelsToGain (level));
            const auto c = change (render (in, &sc, s, fs), 970, 1030);
            lo = std::min (lo, c); hi = std::max (hi, c);
        }
        check (hi - lo < 1.0, "Sidechain von -6 bis -42 dBFS duckt gleich stark", "Spanne " + dB (hi - lo));
        const auto hiss = noise (2, n, 0.00005f, 3);
        const auto d = nullDepth (in, render (in, &hiss, s, fs), 2048, 0);
        check (d < -100, "Grundrauschen bei -86 dBFS loest nichts aus", dB (d));
    }

    std::cout << "\nFrequenzgrenzen und Protect\n";
    {
        const auto scn = noise (2, n, 0.2f, 4);
        auto t = s; t.lowCutHz = 300; t.highCutHz = 3000;
        const auto o = render (in, &scn, t, fs);
        check (std::abs (change (o, 40, 240)) < 0.3, "Unter Low Cut unberuehrt", dB (change (o, 40, 240)));
        check (std::abs (change (o, 3800, 18000)) < 0.3, "Ueber High Cut unberuehrt", dB (change (o, 3800, 18000)));
        check (change (o, 600, 2000) < -5, "Dazwischen aktiv", dB (change (o, 600, 2000)));
        t = s; t.protect = true; t.protectLowHz = 800; t.protectHighHz = 2000;
        const auto p = render (in, &scn, t, fs);
        check (std::abs (change (p, 830, 1950)) < 0.2, "Geschuetzter Bereich unberuehrt", dB (change (p, 830, 1950)));
        check (change (p, 4000, 8000) < -5, "Daneben aktiv", dB (change (p, 4000, 8000)));
    }

    std::cout << "\nArtefakte\n";
    {
        // Konstanter Sidechain-Ton nahe am Hauptton: Pegel sinkt, der Ton muss ein reiner Sinus bleiben.
        // Kritischster Fall ist tief, weil dort nur zwei Perioden ins Fenster passen.
        for (double hz : { 45.0, 60.0, 110.0, 1000.0 })
        {
            const auto x = sine (2, n, fs, hz, 0.4f), c = sine (2, n, fs, hz * 1.02, 0.4f);
            auto t = s; t.amount = 1.0f; t.releaseMs = 40;
            const auto o = render (x, &c, t, fs);
            // bester Sinus per kleinsten Quadraten, Rest = Artefakte
            double a = 0, b = 0, e = 0, tot = 0; const int z0 = from, z1 = n; const auto w = juce::MathConstants<double>::twoPi * hz / fs;
            for (int i = z0; i < z1; ++i) { a += o.getSample (0, i) * std::sin (w * i); b += o.getSample (0, i) * std::cos (w * i); }
            a *= 2.0 / (z1 - z0); b *= 2.0 / (z1 - z0);
            for (int i = z0; i < z1; ++i) { const auto f = a * std::sin (w * i) + b * std::cos (w * i); e += juce::square (o.getSample (0, i) - f); tot += f * f; }
            const auto rest = 10 * std::log10 (e / tot);
            const auto level = toDb (std::hypot (a, b) / 0.4);
            check (rest + level < -65, "Amount 100 %: Ton bei " + juce::String (hz) + " Hz bleibt rein", "Ton " + dB (level) + ", Artefakte " + dB (rest + level) + " unter dem Original");
            const auto phase = juce::radiansToDegrees (std::remainder (std::atan2 (b, a) + w * 2048, juce::MathConstants<double>::twoPi));
            check (std::abs (phase) < 0.5, "   keine Phasendrehung", juce::String (phase, 3) + " Grad");
        }
        // Harter Gate-Wechsel im Sidechain: Hauptton darf keine breitbandigen Klicks bekommen
        auto gate = noise (2, n, 0.3f, 5);
        for (int i = 0; i < n; ++i) if ((i / 6000) % 2) for (int c = 0; c < 2; ++c) gate.setSample (c, i, 0);
        const auto x = sine (2, n, fs, 200, 0.4f);
        auto t = s; t.amount = 1.0f; t.attackMs = 1; t.releaseMs = 10;
        const auto o = render (x, &gate, t, fs);
        const auto click = bandPower (o, 0, fs, 2000, 20000, from) - bandPower (x, 0, fs, 150, 250, from);
        check (click < -80, "Schnellstes Attack/Release bei 100 %: keine Klicks ueber 2 kHz", dB (click));
    }

    std::cout << "\nZeitverhalten\n";
    {
        auto burst = sine (2, n, fs, 1000, 0.5f);
        const int on = 48000, off = 72000;
        for (int i = 0; i < n; ++i) if (i < on || i >= off) for (int c = 0; c < 2; ++c) burst.setSample (c, i, 0);
        const auto x = sine (2, n, fs, 1000, 0.3f);
        double last = 0;
        for (float rel : { 50.0f, 150.0f, 500.0f })
        {
            auto t = s; t.attackMs = 1; t.releaseMs = rel;
            const auto o = render (x, &burst, t, fs);
            auto level = [&] (int i) { return toDb (rms (o, 0, i, i + 480) / rms (x, 0, i, i + 480)); };
            const auto full = level (off - 4800);
            int down = on - 2048; while (down < off && level (down + 2048) > full + 3) down += 48;
            int up = off; while (up < n - 4800 && level (up + 2048) < full * 0.37) up += 48;
            const auto a = (down - on) / 48.0, r = (up - off) / 48.0;
            check (a < 20, "Release " + juce::String (rel) + " ms: volle Tiefe relativ zum Einsatz", juce::String (a, 1) + " ms");
            check (r > last && std::abs (r - rel) < rel * 0.25 + 35, "   Rueckkehr auf 37 % der Tiefe", juce::String (r, 1) + " ms");
            last = r;
        }
    }

    {
        // Wiederholte Schlaege: wann ist relativ zum Einsatz die halbe Tiefe erreicht?
        auto hits = noise (2, n, 0.3f, 21);
        for (int i = 0; i < n; ++i) { const auto g = std::exp (-(float) (i % 24000) / 2400.0f); for (int c = 0; c < 2; ++c) hits.setSample (c, i, hits.getSample (c, i) * g); }
        const auto x = sine (2, n, fs, 1000, 0.3f);
        for (float att : { 1.0f, 10.0f, 40.0f })
        {
            auto t = s; t.attackMs = att; t.releaseMs = 60;
            const auto o = render (x, &hits, t, fs);
            const int hit = 96000;
            auto level = [&] (int i) { return toDb (rms (o, 0, i + 2048 - 48, i + 2048 + 48) / rms (x, 0, i - 48, i + 48)); };
            double deepest = 0; for (int i = hit - 2048; i < hit + 9600; i += 24) deepest = std::min (deepest, level (i));
            int i = hit - 2048; while (level (i) > deepest / 2) i += 24;
            const auto ms = (i - hit) / 48.0;
            check (ms > -8 && ms < 45, "Attack " + juce::String (att) + " ms: halbe Tiefe relativ zum Schlag", juce::String (ms, 1) + " ms, tiefster Punkt " + dB (deepest));
        }
    }

    std::cout << "\nStereo\n";
    {
        Audio st = noise (2, n, 0.1f, 6); st.applyGain (1, 0, n, 0.5f);
        Audio scL = sine (2, n, fs, 1000, 0.5f); scL.clear (1, 0, n);
        auto diff = [&] (const Audio& o, int c) { return bandPower (o, c, fs, 970, 1030, from + 2048) - bandPower (st, c, fs, 970, 1030, from); };
        const auto linked = render (st, &scL, s, fs);
        check (std::abs (diff (linked, 0) - diff (linked, 1)) < 0.05, "Balance bleibt trotz einseitigem Sidechain", dB (diff (linked, 0) - diff (linked, 1)));
        // Ein Mono-Sidechain muss Mitte und Seiten gleich stark absenken
        auto ms = [&] (const Audio& b) { Audio o (2, n); for (int i = 0; i < n; ++i) { const auto l = b.getSample (0, i), r = b.getSample (1, i); o.setSample (0, i, (l + r) / 2); o.setSample (1, i, (l - r) / 2); } return o; };
        const auto before = ms (st), after = ms (render (st, &sc1k, s, fs));
        auto drop = [&] (int c) { return bandPower (after, c, fs, 970, 1030, from + 2048) - bandPower (before, c, fs, 970, 1030, from); };
        check (drop (0) < -12 && std::abs (drop (0) - drop (1)) < 0.3, "Duckt auf ganzer Breite, Mitte und Seiten gleich", dB (drop (0)) + " / " + dB (drop (1)));
    }

    std::cout << "\nFolgt dem Spektrum des Sidechains\n";
    {
        // Drei Toene mit abfallendem Pegel: je lauter die Stelle im Sidechain, desto tiefer die Absenkung
        Audio tones = sine (2, n, fs, 200, 0.4f);
        const auto b2 = sine (2, n, fs, 1500, 0.4f * 0.2f), b3 = sine (2, n, fs, 8000, 0.4f * 0.03f);
        for (int c = 0; c < 2; ++c) { tones.addFrom (c, 0, b2, c, 0, n); tones.addFrom (c, 0, b3, c, 0, n); }
        const auto o = render (in, &tones, s, fs);
        const auto a = change (o, 190, 210), b = change (o, 1450, 1550), c = change (o, 7800, 8200), gap = change (o, 3200, 4200);
        check (a < b - 1 && b < c - 1 && c < -0.5 && std::abs (gap) < 0.4, "200 Hz laut, 1,5 kHz mittel, 8 kHz leise, dazwischen nichts", dB (a) + " / " + dB (b) + " / " + dB (c) + ", Luecke " + dB (gap));
    }

    std::cout << "\nAuto Gain\n";
    {
        const int m = (int) fs * 14;
        const auto x = noise (1, m, 0.1f, 7), c = noise (1, m, 0.1f, 8);
        auto t = s; t.amount = 0.2f;
        const auto off = render (x, &c, t, fs); t.autoGain = true; const auto on = render (x, &c, t, fs);
        auto loss = [&] (const Audio& o) { return bandPower (o, 0, fs, 200, 20000, m - 96000) - bandPower (x, 0, fs, 200, 20000, m - 96000); };
        check (std::abs (loss (on)) < 0.6 && loss (off) < -2, "Holt verlorenen Pegel zurueck", dB (loss (off)) + " ohne, " + dB (loss (on)) + " mit");
    }

    std::cout << "\nRobustheit\n";
    {
        const auto ref = render (in, &sc1k, s, fs, 512);
        for (int block : { 1, 17, 64, 333, 1024, 4096 })
        {
            const auto o = render (in, &sc1k, s, fs, block);
            float d = 0; for (int i = 0; i < n; ++i) d = std::max (d, std::abs (o.getSample (0, i) - ref.getSample (0, i)));
            check (juce::exactlyEqual (d, 0.0f), "Blockgroesse " + juce::String (block) + " liefert identisches Ergebnis");
        }
        for (int mc : { 1, 2 }) for (int cc : { 1, 2 })
        {
            const auto x = noise (mc, n, 0.1f, 9), c = sine (cc, n, fs, 1000, 0.5f);
            const auto o = render (x, &c, s, fs);
            const auto d = bandPower (o, 0, fs, 970, 1030, from + 2048) - bandPower (x, 0, fs, 970, 1030, from);
            check (d < -11, juce::String (mc == 1 ? "Mono" : "Stereo") + "-Spur mit " + (cc == 1 ? "Mono" : "Stereo") + "-Sidechain", dB (d));
        }
        auto bad = noise (2, n, 0.1f, 10), badSc = noise (2, n, 0.1f, 11);
        for (int i = 20000; i < 20100; ++i) { bad.setSample (0, i, std::numeric_limits<float>::quiet_NaN()); badSc.setSample (1, i, std::numeric_limits<float>::infinity()); }
        const auto o = render (bad, &badSc, s, fs);
        bool finite = true; for (int i = 0; i < n; ++i) finite &= std::isfinite (o.getSample (0, i)) && std::isfinite (o.getSample (1, i));
        check (finite, "NaN und Unendlich im Eingang bleiben folgenlos");

        // Alle Regler wild bewegen
        SpectralDucker e; auto t = s; e.setSettings (t); e.prepare (fs);
        std::mt19937 rng (12); std::uniform_real_distribution<float> u (0, 1);
        auto x = noise (2, n, 0.1f, 13); const auto c = noise (2, n, 0.1f, 14); float peak = 0;
        allocations = 0; countAllocations = true;
        for (int p = 0; p + 256 <= n; p += 256)
        {
            t.amount = u (rng); t.mix = u (rng); t.lowCutHz = 20 * std::pow (1000.0f, u (rng)); t.highCutHz = 20 * std::pow (1000.0f, u (rng));
             t.protect = rng() % 2; t.autoGain = rng() % 2; t.bypass = rng() % 8 == 0; t.outputDb = u (rng) * 6;
            e.setSettings (t);
            float* m[2] { x.getWritePointer (0, p), x.getWritePointer (1, p) };
            const float* q[2] { c.getReadPointer (0, p), c.getReadPointer (1, p) };
            e.process (m, 2, q, 2, 256);
        }
        countAllocations = false;
        for (int i = 0; i < n; ++i) peak = std::max (peak, std::abs (x.getSample (0, i)));
        check (std::isfinite (peak) && peak < 4, "Wilde Automation bleibt stabil", "Spitze " + juce::String (peak, 2));
        check (allocations == 0, "Keine Speicheranforderung im Audio-Thread", juce::String (allocations));
    }

    std::cout << "\nCPU\n";
    for (double rate : { 48000.0, 96000.0, 192000.0 })
    {
        const auto x = noise (2, (int) rate * 5, 0.1f, 15), c = noise (2, (int) rate * 5, 0.1f, 16);
        SpectralDucker e; auto t = s; e.setSettings (t); e.prepare (rate);
        double load = 1e9;                     // bester von drei Laeufen, andere Programme auf dem Rechner stoeren sonst
        for (int k = 0; k < 3 && load >= 25; ++k)
        {
            const auto a = std::chrono::steady_clock::now();
            render (x, &c, t, rate, 128, &e);
            load = std::min (load, std::chrono::duration<double> (std::chrono::steady_clock::now() - a).count() / 5 * 100);
        }
        check (load < 25, juce::String (rate) + " Hz, stereo", juce::String (load, 2) + " % eines Kerns");
    }
}

static void pluginTests()
{
    std::cout << "\nPlugin-Huelle\n";
    SpaceDuckProcessor a;
    using Set = juce::AudioChannelSet;
    auto layout = [] (Set in, Set sc, Set out) { juce::AudioProcessor::BusesLayout l; l.inputBuses.add (in); l.inputBuses.add (sc); l.outputBuses.add (out); return l; };
    check (a.checkBusesLayoutSupported (layout (Set::stereo(), Set::stereo(), Set::stereo())), "Stereo mit Stereo-Sidechain");
    check (a.checkBusesLayoutSupported (layout (Set::stereo(), Set::mono(), Set::stereo())), "Stereo mit Mono-Sidechain");
    check (a.checkBusesLayoutSupported (layout (Set::mono(), Set::mono(), Set::mono())), "Mono mit Mono-Sidechain");
    check (a.checkBusesLayoutSupported (layout (Set::stereo(), Set::disabled(), Set::stereo())), "Sidechain abschaltbar");
    check (! a.checkBusesLayoutSupported (layout (Set::mono(), Set::stereo(), Set::stereo())), "Mono auf Stereo wird abgelehnt");

    a.setBusesLayout (layout (Set::stereo(), Set::stereo(), Set::stereo()));
    a.setRateAndBufferSizeDetails (48000, 512);
    a.prepareToPlay (48000, 512);
    check (a.getLatencySamples() == 2048, "Latenz wird dem Host gemeldet", juce::String (a.getLatencySamples()));
    const auto n = 96000;
    const auto main = noise (2, n, 0.1f, 20), sc = sine (2, n, 48000, 1000, 0.5f);
    Audio out (2, n); juce::MidiBuffer midi;
    for (int p = 0; p < n; p += 500)
    {
        Audio b (4, 500);
        for (int c = 0; c < 2; ++c) { b.copyFrom (c, 0, main, c, p, 500); b.copyFrom (c + 2, 0, sc, c, p, 500); }
        a.processBlock (b, midi);
        for (int c = 0; c < 2; ++c) out.copyFrom (c, p, b, c, 0, 500);
    }
    const auto d = bandPower (out, 0, 48000, 970, 1030, 48000) - bandPower (main, 0, 48000, 970, 1030, 48000 - 2048);
    check (d < -9, "Sidechain-Bus steuert die Absenkung", dB (d));

    std::cout << "\nParameter, Presets, Projekt-Speicherung\n";
    for (auto* base : a.getParameters())
    {
        auto* p = dynamic_cast<juce::RangedAudioParameter*> (base);
        bool ok = p->isAutomatable();
        for (float v : { 0.0f, 0.23f, 0.5f, 0.81f, 1.0f })
        {
            p->setValueNotifyingHost (v);
            if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr && v > 0.0f && v < 1.0f) continue;
            const auto real = p->getValue();
            ok &= std::abs (p->getValueForText (p->getText (real, 64)) - real) < 0.012f;
        }
        p->setValueNotifyingHost (p->getDefaultValue());
        check (ok, "Automation und Texteingabe: " + p->getName (30));
    }
    auto folder = juce::File::createTempFile ("presets"); folder.createDirectory();
    ducks::PresetManager::setFolderForTests (folder);
    a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (4)].name)); a.state.getParameter (ids::protect)->setValueNotifyingHost (1.0f);
    a.state.getParameter (ids::attack)->setValueNotifyingHost (0.37f);
    check (a.presets.saveUser (juce::CharPointer_UTF8 ("Mein Test \xc3\xa4/1")), "Eigenes Preset speichern", a.presets.currentName());
    const auto name = a.presets.currentName(); const auto attack = a.state.getRawParameterValue (ids::attack)->load();
    juce::MemoryBlock project; a.getStateInformation (project);
    a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (0)].name));
    check (juce::roundToInt (a.state.getRawParameterValue (ids::protect)->load()) == 0, "Default setzt alles zurueck");
    check (a.presets.loadUser (name) && std::abs (a.state.getRawParameterValue (ids::attack)->load() - attack) < 0.01f
           && juce::roundToInt (a.state.getRawParameterValue (ids::protect)->load()) == 1, "Eigenes Preset laden");
    for (int i = 0; i < 25; ++i) a.presets.step (i % 5 ? 1 : -1);
    SpaceDuckProcessor b; b.setStateInformation (project.getData(), (int) project.getSize());
    check (std::abs (b.state.getRawParameterValue (ids::attack)->load() - attack) < 0.01f && b.presets.currentName() == name, "Projekt speichern und oeffnen");
    const char junk[] = "kaputt"; b.setStateInformation (junk, 6);
    check (std::abs (b.state.getRawParameterValue (ids::attack)->load() - attack) < 0.01f, "Kaputte Projektdaten werden ignoriert");
    // Presets von SPACE DUCK
    {
        const auto old = juce::File::createTempFile ("alt"); old.createDirectory();
        folder.getChildFile (name + ".mooveover").copyFileTo (old.getChildFile ("Alter Bass.spaceduck"));
        folder.getChildFile (name + ".mooveover").copyFileTo (old.getChildFile (name + ".spaceduck"));
        check (a.presets.adoptFormerPresets (old) == 1 && a.presets.adoptFormerPresets (old) == 0 && a.presets.loadUser ("Alter Bass"), "Presets von SPACE DUCK werden einmal uebernommen");
        old.deleteRecursively();
    }
    // Projekte mit den frueheren Reglern Link, Side Amount und Kanalmodus oeffnen sich weiter
    {
        juce::XmlElement xml ("SpaceDuckState");
        auto add = [&] (const char* id, double v) { auto* e = xml.createNewChildElement ("PARAM"); e->setAttribute ("id", id); e->setAttribute ("value", v); };
        add ("amount", 60); add ("mode", 1); add ("sideAmount", 12); add ("link", 30); add ("bands", 2); add ("attack", 33);
        juce::MemoryBlock m; juce::AudioProcessor::copyXmlToBinary (xml, m);
        SpaceDuckProcessor c; c.setStateInformation (m.getData(), (int) m.getSize());
        check (std::abs (c.state.getRawParameterValue (ids::amount)->load() - 60) < 0.1f && std::abs (c.state.getRawParameterValue (ids::attack)->load() - 33) < 0.1f, "Projekt mit alten Reglern oeffnen");
    }
    folder.deleteRecursively();
}

/** Bearbeitet zwei WAV-Dateien und schreibt das Ergebnis latenzbereinigt. */
static int renderFiles (const juce::StringArray& args)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    auto load = [&] (const juce::String& path, double& fs) { std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (path))); Audio b (2, (int) r->lengthInSamples); r->read (&b, 0, b.getNumSamples(), 0, true, true); fs = r->sampleRate; return b; };
    double fs = 0; auto main = load (args[1], fs), sc = load (args[2], fs);
    SpaceDuckProcessor p;
    p.presets.loadFactory (p.presets.factoryNames().indexOf (formerPresets()[(size_t) (args[4].getIntValue())].name));
    SpectralDucker e; ParameterReader reader (p.state);
    e.setSettings (reader.read()); e.prepare (fs);
    const auto n = main.getNumSamples(), lat = e.getLatencySamples();
    main.setSize (2, n + lat, true, true); sc.setSize (2, n + lat, true, true);
    const auto o = render (main, &sc, reader.read(), fs, 512, &e);
    juce::File f (args[3]); f.deleteFile();
    std::unique_ptr<juce::OutputStream> stream = f.createOutputStream();
    juce::WavAudioFormat wav;
    auto w = wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (fs).withNumChannels (2).withBitsPerSample (24));
    w->writeFromAudioSampleBuffer (o, lat, n);
    return 0;
}

/** Rendert die Oberflaeche mit laufendem Signal in eine PNG-Datei. */
static int screenshot (const juce::StringArray& args)
{
    SpaceDuckProcessor p;
    p.enableAllBuses();
    p.setRateAndBufferSizeDetails (48000, 512);
    p.prepareToPlay (48000, 512);
    std::unique_ptr<juce::AudioProcessorEditor> base (p.createEditor());
    auto* editor = dynamic_cast<SpaceDuckEditor*> (base.get());
    if (args.contains ("--signal"))
    {
        p.presets.loadFactory (p.presets.factoryNames().indexOf (formerPresets()[(size_t) (args[2].getIntValue())].name));
                if (args.contains ("--protect")) p.state.getParameter (ids::protect)->setValueNotifyingHost (1);
        juce::AudioFormatManager fm; fm.registerBasicFormats();
        std::unique_ptr<juce::AudioFormatReader> m (fm.createReaderFor (juce::File (args[3]))), s (fm.createReaderFor (juce::File (args[4])));
        juce::MidiBuffer midi; const auto stop = (int) (args[5].getDoubleValue() * 48000);
        for (int pos = 0; pos < stop; pos += 512)
        {
            Audio x (2, 512), y (2, 512), b (4, 512);
            m->read (&x, 0, 512, pos, true, true); s->read (&y, 0, 512, pos, true, true);
            for (int c = 0; c < 2; ++c) { b.copyFrom (c, 0, x, c, 0, 512); b.copyFrom (c + 2, 0, y, c, 0, 512); }
            p.processBlock (b, midi);
            editor->refresh (512.0f / 48000.0f);
        }
    }
    if (args.contains ("--signal")) beforePicture = [&]
    {
        juce::AudioFormatManager fm; fm.registerBasicFormats(); std::unique_ptr<juce::AudioFormatReader> m (fm.createReaderFor (juce::File (args[3]))), s (fm.createReaderFor (juce::File (args[4])));
        juce::MidiBuffer midi; const auto stop = (int) (args[5].getDoubleValue() * 48000) / 512 * 512;
        for (int pos = std::max (0, stop - 512 * 60); pos < stop; pos += 512) { Audio x (2, 512), y (2, 512), b (4, 512); m->read (&x, 0, 512, pos, true, true); s->read (&y, 0, 512, pos, true, true); for (int c = 0; c < 2; ++c) { b.copyFrom (c, 0, x, c, 0, 512); b.copyFrom (c + 2, 0, y, c, 0, 512); } p.processBlock (b, midi); editor->refresh (512.0f / 48000.0f); }
    };
    if (args.contains ("--off")) p.state.getParameter (ids::bypass)->setValueNotifyingHost (1);
    writeSnapshot (*editor, args, juce::File (args[1]));
    return 0;
}

/** Platine, Rueckgaengig, Pfeile, Pegel und der Schalter ANIM. */
static double cpuNow() { return (double) std::clock() / CLOCKS_PER_SEC; }
static void newPartsTests()
{
    std::cout << "\nPlatine unter der Plakette\n";
    auto in = noise (4, 96000, 0.1f, 8); for (int c = 0; c < 4; ++c) { float low = 0; for (int i = 0; i < 96000; ++i) { low += 0.05f * (in.getSample (c, i) - low); in.setSample (c, i, low * 5); } }      // dunkel wie Musik
    auto run = [&in] (int mode, float hiss, bool off, bool silent)
    {
        SpaceDuckProcessor p; p.enableAllBuses(); p.hood.mode = mode; p.hood.noise = hiss; if (off) p.state.getParameter (ids::bypass)->setValueNotifyingHost (1);
        p.setRateAndBufferSizeDetails (48000, 500); p.prepareToPlay (48000, 500); Audio x (in); if (silent) x.clear(); juce::MidiBuffer midi;
        for (int q = 0; q < x.getNumSamples(); q += 500) { float* m[4]; for (int c = 0; c < 4; ++c) m[c] = x.getWritePointer (c, q); Audio b (m, 4, 500); p.processBlock (b, midi); }
        Audio out (2, 96000); for (int c = 0; c < 2; ++c) out.copyFrom (c, 0, x, c, 0, 96000); return out;
    };
    auto worst = [] (const Audio& a, const Audio& b) { float d = 0; for (int c = 0; c < 2; ++c) for (int i = 0; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (c, i) - b.getSample (c, i))); return d; };
    const auto clean = run (0, 0, false, false), silence = run (0, 0, false, true), passed = run (0, 0, true, false); const auto l0 = toDb (rms (clean, 0, 24000, 96000));
    for (int m : { 1, 2 }) { const auto o = run (m, 0, false, false); const auto d = toDb (rms (o, 0, 24000, 96000)) - l0; check (std::abs (d) < 2.5 && worst (o, clean) > 1e-3f, juce::String (copycow::Hood::modeName (m)) + " bleibt gleich laut", dB (d)); }
    check (worst (run (0, 1, false, false), clean) > 1e-4f && worst (run (0, 1, false, true), silence) < 1e-6f, "NOISE ist da und schweigt ohne Eingang");
    check (worst (run (2, 1, true, false), passed) == 0.0f, "ON aus schaltet auch die Platine ab");
    SpaceDuckProcessor p; p.enableAllBuses(); p.hood.mode = 2; p.hood.noise = 0.4f; juce::MemoryBlock b; p.getStateInformation (b); p.presets.loadFactory (3); check (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets lassen die Platine in Ruhe");
    { SpaceDuckProcessor q; q.setStateInformation (b.getData(), (int) b.getSize()); check (q.hood.mode == 2 && std::abs (q.hood.noise - 0.4f) < 1e-4f, "Die Stellung steht im Projekt");
      auto xml = juce::AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("hoodMode"); xml->removeAttribute ("hoodNoise"); juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old); q.setStateInformation (old.getData(), (int) old.getSize()); check (q.hood.mode == 0 && q.hood.noise == 0, "Alte Projekte bleiben CLEAN"); }

    std::cout << "\nRueckgaengig, Pfeile und Pegel\n";
    p.hood.mode = 0; p.hood.noise = 0; auto wait = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (450); };
    auto all = [&p] { juce::String v; for (auto* q : p.getParameters()) v << juce::String (q->getValue(), 5) << " "; return v + p.presets.currentName() + juce::String (p.hood.mode.load()); };
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); std::vector<juce::Component*> found; std::function<void (juce::Component&)> walk = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { found.push_back (k); walk (*k); } }; walk (*e);
    auto* device = dynamic_cast<ducks::DuckEditor*> (e.get()); auto button = [&] (const char* n) { for (auto* c : found) if (c->getName() == n) return c; return (juce::Component*) nullptr; };
    p.presets.loadFactory (0); wait(); p.history.reset(); const auto one = all(); bool ok = ! p.history.canUndo();
    p.presets.loadFactory (7); wait(); const auto two = all(); auto* q = p.state.getParameter (ids::attack); q->beginChangeGesture(); q->setValueNotifyingHost (0.7f); q->endChangeGesture(); wait(); const auto three = all();
    p.history.undo(); ok &= all() == two; p.history.undo(); ok &= all() == one && ! p.history.canUndo(); p.history.redo(); p.history.redo(); ok &= all() == three; check (ok, "Preset und Regler sind je ein Schritt, der Name kommt mit");
    for (auto* c : found) if (auto* h = dynamic_cast<copycow::Hood*> (c)) { h->open(); h->setMode (2); wait(); p.history.undo(); check (p.hood.mode == 0, "Auch die Platine laesst sich zuruecknehmen"); h->close(); }
    std::set<int> left, right; int longest = 0; for (int i = 0; i < (int) p.presets.getFactory().size(); ++i) { p.presets.loadFactory (i); device->refresh (0.01f); left.insert (button ("Previous preset")->getX()); right.insert (button ("Next preset")->getX()); longest = std::max (longest, button ("Presets")->getRight()); }
    check (left.size() == 1 && right.size() == 1 && longest + 60 < button ("Undo")->getX() && button ("Redo")->getRight() == 870, "Preset-Pfeile stehen fest links, Rueckgaengig fest ganz rechts");
    for (auto* c : found) if (auto* s = dynamic_cast<juce::Slider*> (c); s != nullptr && s->getTitle() == "Mix") { auto* m = p.state.getParameter (ids::mix); m->setValueNotifyingHost (0.5f); copycow::ArrowKeys keys; keys.attach (*e); keys.select (s); keys.keyPressed (juce::KeyPress (juce::KeyPress::upKey), nullptr); keys.keyPressed (juce::KeyPress (juce::KeyPress::downKey, juce::ModifierKeys::shiftModifier, 0), nullptr); check (std::abs (m->getValue() - 0.509f) < 0.0015f, "Pfeiltasten: 1 %, mit Shift 0,1 %", juce::String (m->getValue(), 3)); keys.select (nullptr); }
    { SpaceDuckProcessor l; l.enableAllBuses(); l.setRateAndBufferSizeDetails (48000, 512); l.prepareToPlay (48000, 512); juce::MidiBuffer midi; Audio x (4, 512); for (int c = 0; c < 4; ++c) juce::FloatVectorOperations::fill (x.getWritePointer (c), c == 0 ? 0.5f : c == 1 ? 0.25f : 0.8f, 512); l.processBlock (x, midi); check (std::abs (l.levels.before[0].load() - 0.5f) < 1e-6f && std::abs (l.levels.before[1].load() - 0.25f) < 1e-6f && std::abs (l.getDisplay().sidechainPeak.load() - 0.8f) < 1e-5f, "Pegel links, rechts und Sidechain getrennt"); }

    { ducks::DuckLookAndFeel look; ducks::Meter m (look, { "L" }); bool pink = false; for (int i = 0; i < 80; ++i) { const auto v = i % 20 < 3 ? 0.7f : 0.01f; m.push (0, v, v, 0.025f); pink |= m.showsDucking (0); } check (! pink, "Ohne Ducken wird nichts pink"); m.push (0, 0.7f, 0.1f, 0.0f); for (int i = 0; i < 20; ++i) m.push (0, 0.7f, 0.1f, 0.025f); check (m.showsDucking (0), "Mit Ducken schon"); }

    std::cout << "\nHinweise und ANIM\n";
    juce::StringArray wrong; for (auto* c : found) if (dynamic_cast<juce::Button*> (c) != nullptr || dynamic_cast<juce::Slider*> (c) != nullptr) { const auto tip = dynamic_cast<juce::SettableTooltipClient*> (c)->getTooltip(); if (tip.isEmpty() || tip.length() > 120) wrong.add (c->getName() + c->getTitle()); }
    check (wrong.isEmpty(), "Jedes Bedienelement hat einen kurzen Hinweis", wrong.joinIntoString (", "));
    { auto* k = dynamic_cast<juce::Button*> (button ("Anim")); const auto was = ducks::MotionSwitch::moves (p.state); k->onClick(); juce::MemoryBlock m; p.getStateInformation (m); SpaceDuckProcessor fresh; ok = was && ! ducks::MotionSwitch::moves (p.state) && ! ducks::MotionSwitch::moves (fresh.state); k->onClick(); fresh.setStateInformation (m.getData(), (int) m.getSize()); check (ok && ! ducks::MotionSwitch::moves (fresh.state) && ducks::MotionSwitch::moves (p.state), "ANIM steht im Projekt, neue Instanzen starten mit der letzten Wahl"); }
}

/** bench: Last in Prozent eines Kerns, Klang und Bild getrennt. Die Zahlen stehen in der README. */
static int bench()
{
    SpaceDuckProcessor p; p.enableAllBuses(); p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); const auto in = noise (4, 48000 * 4, 0.1f, 5); juce::MidiBuffer midi; const juce::ScopedNoDenormals no;
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); juce::Image im (juce::Image::ARGB, e->getWidth() * 2, e->getHeight() * 2, true); double sound = 1e9, picture = 1e9;
    for (int r = 0; r < 4; ++r)
    {
        double a = 0, d = 0; int n = 0;
        for (int i = 0; i + 960 <= in.getNumSamples(); i += 960, ++n)
        {
            for (int h = 0; h < 2; ++h) { Audio b (4, 480); for (int c = 0; c < 4; ++c) b.copyFrom (c, 0, in, c, i + h * 480, 480); const auto t = cpuNow(); p.processBlock (b, midi); a += cpuNow() - t; }
            const auto t = cpuNow(); dynamic_cast<ducks::DuckEditor&> (*e).refresh (0.02f); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.reduceClipRegion (36, 117, 792, 225); e->paintEntireComponent (g, true); d += cpuNow() - t;
        }
        sound = std::min (sound, a / 4 * 100); picture = std::min (picture, d / n);
    }
    std::cout << "Klang: " << juce::String (sound, 2) << " %   Bild: " << juce::String (picture * 1000, 2) << " ms, " << juce::String (picture * 4000, 1) << " % bei 40 Bildern" << std::endl; return 0;
}

void spaceDuckTests()
{
    std::cout << "\n===== MOUHVE-OVER =====\n";
    engineTests();
    pluginTests();
    std::cout << "\nBedienung\n";
    SpaceDuckProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    factoryTests (p, p.state, p.presets, [] { return juce::String(); }, formerPresets());
    { using D = SpectrumDisplay; const auto r = D::rangeFor (45); bool ok = std::abs (D::rangeFor (100) - 30) < 1e-4f && r > 13.5f && D::sinkFor (0, r) < 1e-6f; for (int i = 1; i <= 13; ++i) ok &= D::sinkFor ((float) i, r) > D::sinkFor ((float) i - 1, r);
      check (ok && D::sinkFor (12.6f, r) - D::sinkFor (8.6f, r) > 0.18f, "Zaun sinkt mit der Absenkung, auch 4 dB Bewegung sind deutlich zu sehen"); }
    {
        // Nur der Sidechain klingt, die eigene Spur ist stumm
        SpaceDuckProcessor q; q.enableAllBuses(); q.setRateAndBufferSizeDetails (48000, 512); q.prepareToPlay (48000, 512);
        auto n = sine (4, 48000, 48000, 1000, 0.3f); n.clear (0, 0, 48000); n.clear (1, 0, 48000); juce::MidiBuffer midi; float out = 0;
        for (int i = 0; i + 512 <= 48000; i += 512) { Audio b (4, 512); for (int c = 0; c < 4; ++c) b.copyFrom (c, 0, n, c, i, 512); q.processBlock (b, midi); out = std::max ({ out, b.getMagnitude (0, 0, 512), b.getMagnitude (1, 0, 512) }); }
        const auto at = [&] (float hz) { return q.getDisplay().reductionDb[(size_t) (std::log (hz / DisplayData::minHz) / std::log (DisplayData::maxHz / DisplayData::minHz) * (DisplayData::numPoints - 1))].load(); };
        check (at (1000) > 12 && at (100) < 1 && out < 1e-6f, "Zaun sinkt allein durch den Sidechain, auch wenn die eigene Spur stumm ist", dB (at (1000)) + " bei 1 kHz, " + dB (at (100)) + " bei 100 Hz");
    }
    newPartsTests();
    editorTests (*e, p.state, { { "Protect", ids::protect }, { "Auto Gain", ids::autoGain } });
}
int spaceDuckTool (const juce::StringArray& args) { return args[0] == "bench" ? bench() : args[0] == "render" ? renderFiles (args) : screenshot (args); }
