#include "TestTools.h"
#include "TimeEditor.h"
#include "PumpScene.h"
#include <ctime>
#include <set>

using namespace timeduck;

/** Stand vom 26.12.2026 mittags, muss erhalten bleiben. */
static std::vector<ducks::PresetManager::Factory> formerPresets()
{
    const auto four = [] {
        std::vector<CurvePoint> p;      // drei Schläge ducken, der vierte bleibt offen
        for (int i = 0; i < 3; ++i) { const auto x = (float) i * 0.25f; p.push_back ({ x, 0, 0.3f }); p.push_back ({ x + 0.2f, 1, 0 }); p.push_back ({ x + 0.25f, 1, 0 }); }
        p.push_back ({ 1, 1, 0 });
        return Curve (p).toString(); }();
    return {
        { "Default",             {} },
        { "Low End Only",        { { ids::amount, 100 }, { ids::highCut, 160 }, { ids::skew, 25 } } },
        { "Gentle Pads",         { { ids::amount, 45 }, { ids::smooth, 20 } } },
        { "Long Hold",           { { ids::amount, 90 }, { ids::shape, 1 } } },
        { "Offbeat Swell",       { { ids::amount, 85 }, { ids::shape, 3 }, { ids::smooth, 10 } } },
        { "Gate 1/16",           { { ids::amount, 100 }, { ids::shape, 6 }, { ids::division, 13 }, { ids::smooth, 2 } } },
        { "Triplet Chop",        { { ids::amount, 90 }, { ids::shape, 5 }, { ids::division, 12 }, { ids::smooth, 3 } } },
        { "Three and Free",      { { ids::amount, 95 }, { ids::shape, 7 }, { ids::division, 2 } }, four },
        { "Slow Tide, Free",     { { ids::amount, 60 }, { ids::shape, 2 }, { ids::sync, 0 }, { ids::rate, 0.12f }, { ids::smooth, 40 } } },
    };
}

static void mouseTests();
static void newPartsTests();
/** Spielt Audio durch die Engine. start = Songposition in Vierteln, block <= 0 heisst zufaellige Blockgroessen. */
static Audio play (const Audio& in, const Settings& s, double fs, double bpm = 120, double start = 0, int block = 512,
                   const Curve& curve = Curve::forShape (Shape::sawUp), bool playing = true, CurveDucker* reuse = nullptr)
{
    CurveDucker local; auto& e = reuse != nullptr ? *reuse : local;
    if (reuse == nullptr) { e.setCurve (curve); e.setSettings (s); e.prepare (fs); }
    e.setSettings (s);
    Audio out (in); std::mt19937 rng (3);
    for (int p = 0; p < in.getNumSamples();)
    {
        const auto n = std::min (block > 0 ? block : 1 + (int) (rng() % 900), in.getNumSamples() - p);
        float* m[2] { out.getWritePointer (0, p), out.getWritePointer (out.getNumChannels() - 1, p) };
        e.process (m, out.getNumChannels(), n, { true, playing, start + p * bpm / (60 * fs), bpm });
        p += n;
    }
    return out;
}
static Audio constant (int n, float v = 0.5f) { Audio b (2, n); for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (b.getWritePointer (c), v, n); return b; }
static float maxDiff (const Audio& a, const Audio& b, int from = 0)
{
    float d = 0; for (int c = 0; c < a.getNumChannels(); ++c) for (int i = from; i < a.getNumSamples(); ++i) d = std::max (d, std::abs (a.getSample (c, i) - b.getSample (c, i)));
    return d;
}

struct FakeHost : juce::AudioPlayHead
{
    double beats = 0, bpm = 120; bool playing = true;
    juce::Optional<PositionInfo> getPosition() const override { PositionInfo p; p.setPpqPosition (beats); p.setBpm (bpm); p.setIsPlaying (playing); return p; }
};

void timeDuckTests()
{
    std::cout << "\n===== PUMP-HOUSE =====\n\nTransparenz\n";
    const double fs = 48000; const int n = 96000;
    const auto in = noise (2, n, 0.1f, 30);
    Settings s;
    { auto t = s; t.amount = 0; check (maxDiff (play (in, t, fs), in) < 1e-7f, "Amount 0 % veraendert nichts"); }
    { auto t = s; t.bypass = true; check (maxDiff (play (in, t, fs), in) < 1e-7f, "Bypass ist transparent"); }

    {
        // Auf Dauerton: wie lange und wie tief faellt die Lautstaerke im Takt?
        auto measure = [&] (float amount)
        {
            auto t = s; t.amount = amount; const auto o = play (constant (n, 1.0f), t, fs, 120, 0, 512, Curve::forShape (Shape::pump)); float lowest = 1; int below = 0;
            for (int i = 24000; i < 72000; ++i) { const auto g = o.getSample (0, i); lowest = std::min (lowest, g); below += g < 0.501f; }
            return std::pair<float, float> (juce::Decibels::gainToDecibels (lowest, -100.0f), 100.0f * (float) below / 48000.0f);
        };
        const auto half = measure (0.5f), most = measure (0.8f), full = measure (1.0f);
        check (std::abs (half.first + 12) < 1 && std::abs (most.first + 36) < 3 && full.first < -60, "Amount 50 / 80 / 100 % ist 12 / 36 dB / Stille tief",
               juce::String (half.first, 1) + " / " + juce::String (most.first, 1) + " / " + juce::String (full.first, 1) + " dB");
        check (most.second > 33, "Amount 80 %: ueber ein Drittel des Takts mehr als 6 dB leiser", juce::String (most.second, 0) + " %");
    }

    std::cout << "\nTiming\n";
    {
        // Rechteck: Flanke bei halbem Zyklus, dort muss die Lautstaerke genau die Haelfte sein
        const auto x = constant (n, 1.0f);
        const auto sq = Curve::forShape (Shape::square);
        auto edge = [&] (const Audio& o, int from) { int i = from; while (i < n && o.getSample (0, i) < 0.5f) ++i; return i; };
        for (double bpm : { 87.3, 120.0, 174.0 })
        {
            const auto beat = 60 * fs / bpm;
            const auto o = play (x, s, fs, bpm, 0, 512, sq);
            const auto e = edge (o, (int) (beat * 1.1)) - beat * 1.5;
            check (std::abs (e) / fs * 1000 < 0.3, "Flanke sitzt bei " + juce::String (bpm) + " BPM auf dem Raster", juce::String (e / fs * 1000, 2) + " ms daneben");
        }
        double worst = 0;
        for (auto& d : divisions())
        {
            auto t = s; t.cycleBeats = d.beats; t.smoothMs = 0.5f; t.amount = 1;
            const auto len = d.beats * 24000.0;
            if (len * 1.6 > n) continue;
            const auto e = edge (play (x, t, fs, 120, 0, 512, sq), (int) (len * 1.1)) - len * 1.5;
            worst = std::max (worst, std::abs (e));
        }
        check (worst < 24, "Alle Notenwerte bis 1/1 stimmen", juce::String (worst / 48, 2) + " ms groesste Abweichung");
        // Nach 1000 Takten darf nichts wegdriften
        const auto late = play (x, s, fs, 120, 4000, 512, sq), early = play (x, s, fs, 120, 0, 512, sq);
        check (maxDiff (late, early) < 1e-3f, "Kein Drift nach 1000 Takten");
        // Einstieg mitten im Song klingt wie durchgespielt
        const auto whole = play (x, s, fs, 120, 0, 512, sq), half = play (x, s, fs, 120, 1.25, 512, sq);
        float d = 0; for (int i = 4800; i < n - 30000; ++i) d = std::max (d, std::abs (whole.getSample (0, i + 30000) - half.getSample (0, i)));
        check (d < 1e-3f, "Start mitten im Song liefert dasselbe Ergebnis");
        auto t = s; t.sync = false; t.rateHz = 3;
        const auto free = play (x, t, fs, 120, 0, 512, sq);
        const auto a = edge (free, 2000), b = edge (free, a + 9000);
        check (std::abs (b - a - 16000) < 3, "Frei mit 3 Hz", juce::String (fs / (b - a), 3) + " Hz");
        // Host gestoppt, Position haengt fest oder fehlt: Sync laeuft im Host-Tempo weiter
        for (int mode = 0; mode < 3; ++mode)
        {
            CurveDucker e; e.setCurve (sq); e.setSettings (s); e.prepare (fs); Audio o (x);
            for (int p = 0; p < n; p += 500) { float* m[2] { o.getWritePointer (0, p), o.getWritePointer (1, p) }; e.process (m, 2, 500, { mode != 2, mode == 1, 7.25, 150.0 }); }
            int low = 24000; while (o.getSample (0, low) >= 0.5f) ++low;      // erst in eine leise Stelle laufen
            const auto e1 = edge (o, low), e2 = edge (o, e1 + 12000);
            check (std::abs (e2 - e1 - 19200) < 3, juce::String (mode == 0 ? "Host gestoppt" : mode == 1 ? "Songposition haengt fest" : "Keine Songposition") + ": Sync laeuft mit 150 BPM weiter", juce::String (60 * fs / (e2 - e1), 2) + " BPM");
        }
        // Stopp und Neustart: beim Start sitzt der Takt sofort wieder auf der Songposition
        {
            CurveDucker e; e.setCurve (sq); e.setSettings (s); e.prepare (fs); Audio o (x);
            for (int p = 0; p < n; p += 500) { float* m[2] { o.getWritePointer (0, p), o.getWritePointer (1, p) }; const bool on = p >= 40000; e.process (m, 2, 500, { true, on, on ? (p - 40000) / 24000.0 : 0.0, 120.0 }); }
            check (std::abs (edge (o, 42000) - 52000) < 15, "Neustart: Takt sitzt sofort auf der Songposition", juce::String ((edge (o, 42000) - 52000) / 48.0, 2) + " ms");
        }
        // Ohne Host-Takt laeuft der interne Zaehler
        CurveDucker e; e.setCurve (sq); e.setSettings (s); e.prepare (fs); Audio o (x);
        for (int p = 0; p < n; p += 500) { float* m[2] { o.getWritePointer (0, p), o.getWritePointer (1, p) }; e.process (m, 2, 500, {}); }
        check (maxDiff (o, play (x, s, fs, 120, 0, 512, sq)) < 1e-3f, "Ohne Host-Takt laeuft es mit 120 BPM weiter");
    }

    std::cout << "\nKurven\n";
    for (int k = 0; k < 7; ++k)
    {
        const auto c = Curve::forShape ((Shape) k);
        float lo = 1, hi = 0; for (int i = 0; i <= 1000; ++i) { lo = std::min (lo, c.valueAt (i / 1000.0f)); hi = std::max (hi, c.valueAt (i / 1000.0f)); }
        const auto back = Curve::fromString (c.toString());
        float d = 0; for (int i = 0; i <= 1000; ++i) d = std::max (d, std::abs (c.valueAt (i / 1000.0f) - back.valueAt (i / 1000.0f)));
        check (lo < 0.001f && hi > 0.999f && d < 0.002f, shapeNames[k] + ": voller Bereich, Speichern und Laden");
    }
    {
        float d = 0; const auto c = Curve::forShape (Shape::sine);
        for (int i = 0; i <= 1000; ++i) d = std::max (d, std::abs (c.valueAt (i / 1000.0f) - (0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / 1000.0f))));
        check (d < 0.03f, "Sinus aus Punkten weicht kaum vom echten Sinus ab", juce::String (d * 100, 1) + " %");
        Curve e = Curve::forShape (Shape::sawUp);
        const auto i = e.addPoint (0.5f, 0.2f); e.movePoint (i, 2.0f, -3.0f);
        check (e.getPoints()[(size_t) i].x <= 1 && e.valueAt (0.99f) < 0.05f, "Punkte bleiben im Rahmen");
        e.removePoint (0); e.removePoint (i); check (e.getPoints().size() == 2, "Endpunkte lassen sich nicht loeschen");
        while (e.addPoint (0.4f, 0.4f) >= 0) {}
        check ((int) e.getPoints().size() == Curve::maxPoints, "Hoechstens 32 Punkte");
        bool ok = true;
        for (auto* junk : { "", "x", "nan nan nan;1 1 1", "1 2", ";;;;", "5 5 5;-3 -3 -3" }) { const auto j = Curve::fromString (junk); for (int q = 0; q <= 100; ++q) { const auto v = j.valueAt (q / 100.0f); ok &= v >= 0 && v <= 1; } }
        check (ok, "Kaputte Kurvendaten werden abgefangen");
    }

    std::cout << "\nFrequenzbereich\n";
    {
        auto t = s; t.highCutHz = 160; const auto flat0 = Curve ({ { 0, 0, 0 }, { 1, 0, 0 } }), flat1 = Curve ({ { 0, 1, 0 }, { 1, 1, 0 } });
        auto diff = [&] (const Audio& o, double lo, double hi) { return bandPower (o, 0, fs, lo, hi, 24000) - bandPower (in, 0, fs, lo, hi, 24000); };
        const auto o = play (in, t, fs, 120, 0, 512, flat0);
        check (diff (o, 25, 70) < -25, "High Cut 160 Hz: Bass wird stumm", dB (diff (o, 25, 70)));
        check (std::abs (diff (o, 500, 18000)) < 0.1, "   Mitten und Hoehen bleiben", dB (diff (o, 500, 18000)));
        t.lowCutHz = 300; t.highCutHz = 3000;
        const auto m = play (in, t, fs, 120, 0, 512, flat0);
        check (diff (m, 700, 1300) < -20 && std::abs (diff (m, 30, 90)) < 0.1 && std::abs (diff (m, 10000, 18000)) < 0.1, "Nur Mitten",
               dB (diff (m, 30, 90)) + " / " + dB (diff (m, 700, 1300)) + " / " + dB (diff (m, 10000, 18000)));
        const auto u = play (in, t, fs, 120, 0, 512, flat1);
        double worst = 0; for (double f = 30; f < 16000; f *= 1.5) worst = std::max (worst, std::abs (diff (u, f, f * 1.5)));
        check (worst < 0.1, "Offene Kurve: Frequenzgang bleibt gerade", dB (worst));
    }

    std::cout << "\nRobustheit\n";
    {
        for (int c = 0; c < 2; ++c)
        {
            auto t = s; if (c) { t.highCutHz = 200; t.sync = false; }
            const auto ref = play (in, t, fs, 128, 0.7, 512, Curve::forShape (Shape::pump));
            check (std::max (maxDiff (ref, play (in, t, fs, 128, 0.7, 1, Curve::forShape (Shape::pump))), maxDiff (ref, play (in, t, fs, 128, 0.7, 0, Curve::forShape (Shape::pump)))) < 2e-4f,
                   juce::String ("Blockgroesse ist egal") + (c ? ", frei mit Filter" : ", im Takt"));
        }
        // Rechteck auf Bass-Sinus: Klickenergie ueber 2 kHz bei Standard-Smooth
        const auto bass = sine (2, n, fs, 50, 0.5f); auto t = s; t.cycleBeats = 0.5f;
        const auto o = play (bass, t, fs, 120, 0, 512, Curve::forShape (Shape::square));
        const auto click = bandPower (o, 0, fs, 2000, 20000, 4800) - bandPower (bass, 0, fs, 30, 80, 4800);
        check (click < -60, "Harte Kanten klicken nicht (Smooth 4 ms)", dB (click));

        CurveDucker e; e.setCurve (Curve::forShape (Shape::pump)); e.prepare (fs); std::mt19937 rng (5); std::uniform_real_distribution<float> u (0, 1);
        Audio x (in); allocations = 0; countAllocations = true; double beats = 0; float peak = 0;
        for (int p = 0; p + 240 <= n; p += 240)
        {
            if (p % 4800 == 0) { t.amount = u (rng); t.sync = rng() % 2; t.skew = u (rng) * 2 - 1; t.phase = u (rng); t.smoothMs = 0.5f + u (rng) * 100;
                t.lowCutHz = 20 * std::pow (1000.0f, u (rng)); t.highCutHz = 20 * std::pow (1000.0f, u (rng)); t.cycleBeats = divisions()[rng() % divisions().size()].beats; t.rateHz = u (rng) * 30; t.bypass = rng() % 5 == 0; beats = u (rng) * 100 - 20; }
            e.setSettings (t); float* m[2] { x.getWritePointer (0, p), x.getWritePointer (1, p) };
            e.process (m, 2, 240, { true, rng() % 9 != 0, beats, 40 + u (rng) * 200 }); beats += 0.01;
        }
        countAllocations = false;
        for (int i = 0; i < n; ++i) peak = std::max (peak, std::abs (x.getSample (0, i)));
        check (std::isfinite (peak) && peak < 2, "Wilde Automation und Songspruenge bleiben stabil", "Spitze " + juce::String (peak, 2));
        check (allocations == 0, "Keine Speicheranforderung im Audio-Thread", juce::String (allocations));
        auto bad = noise (2, 9600, 0.1f, 31); bad.setSample (0, 100, std::numeric_limits<float>::quiet_NaN());
        const auto b = play (bad, s, fs); bool finite = true; for (int i = 0; i < 9600; ++i) finite &= std::isfinite (b.getSample (0, i));
        check (finite, "NaN im Eingang bleibt folgenlos");
        for (double r : { 48000.0, 192000.0 })
        {
            const auto y = noise (2, (int) r * 5, 0.1f, 32); auto q = s; q.highCutHz = 200;
            double load = 1e9;                 // bester von drei Laeufen, andere Programme auf dem Rechner stoeren sonst
            for (int k = 0; k < 3 && load >= 10; ++k)
            {
                const auto start = std::chrono::steady_clock::now(); play (y, q, r, 120, 0, 128);
                load = std::min (load, std::chrono::duration<double> (std::chrono::steady_clock::now() - start).count() / 5 * 100);
            }
            check (load < 10, "CPU bei " + juce::String (r) + " Hz", juce::String (load, 2) + " % eines Kerns");
        }
    }

    std::cout << "\nPlugin, Presets, Projekt\n";
    {
        TimeDuckProcessor a; FakeHost host; a.setPlayHead (&host); a.setRateAndBufferSizeDetails (fs, 480); a.prepareToPlay (fs, 480);
        check (a.getLatencySamples() == 0, "Keine Latenz");
        for (auto* base : a.getParameters())
        {
            auto* p = dynamic_cast<juce::RangedAudioParameter*> (base); bool ok = p->isAutomatable();
            for (float v : { 0.0f, 0.27f, 0.5f, 0.8f, 1.0f })
            {
                if (dynamic_cast<juce::AudioParameterBool*> (p) != nullptr && v > 0 && v < 1) continue;
                p->setValueNotifyingHost (v); const auto real = p->getValue();
                ok &= std::abs (p->getValueForText (p->getText (real, 64)) - real) < 0.012f;
            }
            p->setValueNotifyingHost (p->getDefaultValue());
            check (ok, "Automation und Texteingabe: " + p->getName (30));
        }
        // Der Host-Takt kommt an
        a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (5)].name)); juce::MidiBuffer midi; float lo = 1, hi = 0;
        for (int i = 0; i < 200; ++i) { Audio b (2, 480); for (int c = 0; c < 2; ++c) juce::FloatVectorOperations::fill (b.getWritePointer (c), 1.0f, 480); a.processBlock (b, midi); host.beats += 0.02; if (i > 20) { lo = std::min (lo, b.getSample (0, 479)); hi = std::max (hi, b.getSample (0, 479)); } }
        check (lo < 0.01f && hi > 0.99f, "Gate-Preset oeffnet und schliesst im Host-Takt", juce::String (lo, 3) + " bis " + juce::String (hi, 3));

        auto folder = juce::File::createTempFile ("presets"); folder.createDirectory(); ducks::PresetManager::setFolderForTests (folder);
        a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (1)].name));
        const Curve drawn ({ { 0, 0.3f, 0 }, { 0.4f, 0.9f, 0.5f }, { 1, 0.1f, 0 } });
        a.setCustomCurve (drawn);
        check (juce::roundToInt (a.state.getRawParameterValue (ids::shape)->load()) == 7, "Zeichnen schaltet auf Custom");
        check (a.presets.saveUser ("Gezeichnet"), "Preset mit Kurve speichern");
        juce::MemoryBlock project; a.getStateInformation (project);
        a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (7)].name)); check (std::abs (a.getCurve().valueAt (0.9f) - 1) < 0.01f, "Werkspreset mit eigener Kurve");
        a.presets.loadFactory (a.presets.factoryNames().indexOf (formerPresets()[(size_t) (0)].name));
        a.presets.loadUser ("Gezeichnet"); check (std::abs (a.getCurve().valueAt (0.4f) - 0.9f) < 0.001f, "Preset mit Kurve laden");
        TimeDuckProcessor b; b.setStateInformation (project.getData(), (int) project.getSize());
        check (std::abs (b.getCurve().valueAt (0.2f) - drawn.valueAt (0.2f)) < 0.001f && b.presets.currentName() == "Gezeichnet", "Projekt speichern und oeffnen");
        const char junk[] = "kaputt"; b.setStateInformation (junk, 6);
        check (std::abs (b.getCurve().valueAt (0.4f) - 0.9f) < 0.001f, "Kaputte Projektdaten werden ignoriert");
        folder.deleteRecursively();
    }
    mouseTests();
    newPartsTests();
    std::cout << "\nRandom\n";
    {
        TimeDuckProcessor r; juce::Random dice (7); juce::StringArray names; std::map<juce::String, std::pair<float, float>> span; bool ok = true, audible = true, kept = true;
        auto raw = [&] (const char* id) { return r.state.getRawParameterValue (id)->load(); };
        r.state.getParameter (ids::output)->setValueNotifyingHost (0.4f); r.state.getParameter (ids::sync)->setValueNotifyingHost (0.0f);
        const auto out = raw (ids::output);
        for (int i = 0; i < 500; ++i)
        {
            r.randomise (dice); names.addIfNotAlreadyThere (r.presets.currentName());
            const auto c = r.getCurve(); float lo = 1, hi = 0; for (int k = 0; k <= 200; ++k) { lo = std::min (lo, c.valueAt (k / 200.0f)); hi = std::max (hi, c.valueAt (k / 200.0f)); }
            ok &= lo < 0.05f && hi > 0.95f; audible &= raw (ids::amount) >= 59.9f && raw (ids::highCut) > raw (ids::lowCut) * 1.5f;
            kept &= juce::exactlyEqual (out, raw (ids::output)) && raw (ids::sync) < 0.5f && raw (ids::bypass) < 0.5f;
            if (i < 8) std::cout << "          " << r.presets.currentName() << std::endl;
        }
        check (ok, "500 Wuerfe: jede Kurve duckt und oeffnet ganz"); check (audible, "Immer deutlich hoerbar"); check (kept, "Output, Sync und Bypass bleiben unangetastet");
        check (names.size() > 300, "Viele verschiedene Namen", juce::String (names.size()) + " von 500");
        juce::MemoryBlock m; r.getStateInformation (m); TimeDuckProcessor q; q.setStateInformation (m.getData(), (int) m.getSize());
        check (q.presets.currentName() == r.presets.currentName() && std::abs (q.getCurve().valueAt (0.3f) - r.getCurve().valueAt (0.3f)) < 0.001f, "Wurf samt Namen wird im Projekt gespeichert");
    }
    std::cout << "\nFrequenzanzeige\n";
    {
        // Gezeichnete Linie gegen die gemessene Wirkung der Engine
        const auto flat = Curve ({ { 0, 0, 0 }, { 1, 0, 0 } }); auto t = s; t.lowCutHz = 200; t.highCutHz = 2000; double worst = 0;
        for (double hz : { 60.0, 200.0, 600.0, 2000.0, 7000.0 })
        {
            const auto x = sine (2, n, fs, hz, 0.5f), y = play (x, t, fs, 120, 0, 512, flat);
            worst = std::max (worst, std::abs (rms (y, 0, 24000, n) / rms (x, 0, 24000, n) - (1.0 - RangeDisplay::weightAt ((float) hz, 200, 2000))));
        }
        check (worst < 0.12, "Anzeige zeigt, was das Plugin wirklich tut", juce::String (worst * 100, 1) + " % groesste Abweichung");
        TimeDuckProcessor q; ducks::DuckLookAndFeel look; RangeDisplay d (q, look); d.setBounds (0, 0, 1014, 150);
        auto ev = [&] (float x, float from) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), { x, 60 }, juce::ModifierKeys::leftButtonModifier, juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &d, &d, now, { from, 60 }, now, 1, true); };
        const auto whole = q.state.getRawParameterValue (ids::highCut)->load(); d.mouseDown (ev (996, 996)); d.mouseDrag (ev (333.3f, 996)); d.mouseUp (ev (333.3f, 996));
        const bool pumpFirst = d.showsSpectrum() || std::abs (whole - q.state.getRawParameterValue (ids::highCut)->load()) > 0.1f; d.toggleView();
        d.mouseDown (ev (996, 996)); d.mouseDrag (ev (333.3f, 996)); d.mouseUp (ev (333.3f, 996));
        d.toggleView(); juce::MemoryBlock kept; q.getStateInformation (kept); TimeDuckProcessor other; other.setStateInformation (kept.getData(), (int) kept.getSize()); RangeDisplay again (other, look);
        check (! pumpFirst && again.showsSpectrum() == d.showsSpectrum() && ! d.showsSpectrum(), "Schalter PUMP / CUTS schaltet um, die Pumpe reagiert nicht auf die Maus");
        d.toggleView(); q.getStateInformation (kept); other.setStateInformation (kept.getData(), (int) kept.getSize());
        check (again.showsSpectrum(), "   und steht im Projekt");
        auto milk = [] (float volume) { juce::Image im (juce::Image::ARGB, 252, 151, true); { juce::Graphics g (im); paintPump (g, { 0, 0, 252, 151 }, volume, false, 0, volume); } int c = 0; for (int y = 84; y < 132; ++y) c += im.getPixelAt (172, y).getBrightness() > 0.8f; return c; };
        check (milk (0) == 0 && std::abs (milk (0.5f) - 24) < 5 && milk (1) == 48, "Fuellstand der Kanne = Lautstaerke", juce::String (milk (0)) + " / " + juce::String (milk (0.5f)) + " / " + juce::String (milk (1)) + " von 48");
        check (std::abs (q.state.getRawParameterValue (ids::highCut)->load() - 200) < 2, "High Cut im Display ziehen", juce::String (q.state.getRawParameterValue (ids::highCut)->load(), 0) + " Hz");
    }
    std::cout << "\nBedienung\n";
    TimeDuckProcessor p; std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor());
    factoryTests (p, p.state, p.presets, [&p] { return p.presets.getExtra(); }, formerPresets());
    editorTests (*e, p.state, { { "Timing", ids::sync } });
}

/** Bedient die Kurvenanzeige mit nachgestellten Mausereignissen. */
static void mouseTests()
{
    std::cout << "\nKurve mit der Maus\n";
    TimeDuckProcessor p; ducks::DuckLookAndFeel look; CurveDisplay d (p, look);
    d.setBounds (0, 0, 1028, 318);                     // Kurvenfeld: x 14..1014, y 9..309, event() rechnet von x 12, y 10 um
    auto event = [&] (juce::Point<float> at, juce::Point<float> from)
    {
        at += { 2.0f, -1.0f }; from += { 2.0f, -1.0f };
        const auto now = juce::Time::getCurrentTime();
        return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier,
                                 juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &d, &d, now, from, now, 1, at != from);
    };
    auto drag = [&] (juce::Point<float> a, juce::Point<float> b) { d.mouseDown (event (a, a)); d.mouseDrag (event (b, a)); d.mouseUp (event (b, a)); d.update(); };
    auto set = [&] (const char* id, float v) { auto* q = p.state.getParameter (id); q->setValueNotifyingHost (q->convertTo0to1 (v)); d.update(); };
    auto shape = [&] { return juce::roundToInt (p.state.getRawParameterValue (ids::shape)->load()); };

    set (ids::shape, 3);                                // Dreieck, Spitze bei 0.5 / 1
    drag ({ 512, 10 }, { 712, 160 });
    auto q = p.getCurve().getPoints()[1];
    check (shape() == 7 && std::abs (q.x - 0.7f) < 0.01f && std::abs (q.y - 0.5f) < 0.01f, "Punkt ziehen", juce::String (q.x, 2) + " / " + juce::String (q.y, 2));
    drag ({ 712, 160 }, { 514, 160 });
    check (std::abs (p.getCurve().getPoints()[1].x - 0.5f) < 1e-4f, "Punkt rastet auf dem Raster ein");
    const auto before = p.getCurve().valueAt (0.25f);
    drag ({ 262, 310 - before * 300 }, { 262, 310 - before * 300 - 40 });
    check (p.getCurve().valueAt (0.25f) > before + 0.05f, "Steigende Strecke nach oben biegen", juce::String (before, 2) + " zu " + juce::String (p.getCurve().valueAt (0.25f), 2));
    set (ids::shape, 5);                                // Saw Down
    drag ({ 512, 160 }, { 512, 120 });
    check (p.getCurve().valueAt (0.5f) > 0.55f, "Fallende Strecke nach oben biegen", juce::String (p.getCurve().valueAt (0.5f), 2));
    d.mouseDoubleClick (event ({ 312, 250 }, { 312, 250 })); d.update();
    check (p.getCurve().getPoints().size() == 3 && std::abs (p.getCurve().valueAt (0.3f) - 0.2f) < 0.01f, "Doppelklick setzt einen Punkt");
    d.mouseDoubleClick (event ({ 312, 250 }, { 312, 250 })); d.update();
    check (p.getCurve().getPoints().size() == 2, "Doppelklick auf den Punkt loescht ihn");
    set (ids::skew, 40); set (ids::phase, 25);
    d.mouseDoubleClick (event ({ 412, 220 }, { 412, 220 })); d.update();
    const auto pt = p.getCurve().getPoints()[1];
    check (std::abs (pt.x - CurveDucker::warp (0.65f, 0.4f)) < 0.01f, "Punkt landet auch mit Skew und Phase unter der Maus");
    drag ({ 412, 220 }, { 452, 100 });
    check (std::abs (p.getCurve().getPoints()[1].x - CurveDucker::warp (0.69f, 0.4f)) < 0.01f, "   und laesst sich dort greifen");

    // Taktanfang mitten im Bild: Der Punkt folgt der Maus darueber hinweg, statt zu einem Nachbarn zu springen
    auto at = [&] (int i) { const auto u = std::pow (p.getCurve().getPoints()[(size_t) i].x, std::exp2 (2.0f * p.state.getRawParameterValue (ids::skew)->load() * 0.01f)); auto s = u - p.state.getRawParameterValue (ids::phase)->load() * 0.01f; return 12.0f + 1000.0f * (s - std::floor (s + 1e-5f)); };
    int runs = 0; juce::String wrong;
    for (float sk : { 0.0f, 40.0f, -30.0f }) for (float ph : { 10.0f, 25.0f, 37.0f, 50.0f, 75.0f, 93.0f }) for (int dir : { 1, -1 })
    {
        const auto seam = 12.0f + 1000.0f - 10.0f * ph;
        const juce::Point<float> from (seam - 30.0f * (float) dir, 130), to (seam + 25.0f * (float) dir, 200);
        set (ids::shape, 0); set (ids::shape, 3); set (ids::skew, sk); set (ids::phase, ph);
        d.mouseDoubleClick (event (from, from)); d.update();
        d.mouseDown (event (from, from));
        for (int k = 1; k <= 11; ++k) d.mouseDrag (event (from + (to - from) * ((float) k / 11.0f), from));
        d.mouseUp (event (to, from)); d.update();
        float best = 1e9f; const auto pts = p.getCurve().getPoints();
        for (int i = 1; i < (int) pts.size() - 1; ++i) best = std::min (best, std::hypot (at (i) - to.x, 310.0f - 300.0f * pts[(size_t) i].y - to.y));
        ++runs; if (best > 8 || pts.size() != 4) wrong << " " << sk << "/" << ph << "/" << dir << ":" << best;
    }
    check (wrong.isEmpty(), "Punkt ueber den Taktanfang ziehen, wenn die Phase verschoben ist", juce::String (runs) + " Faelle" + wrong);
    set (ids::skew, 0); set (ids::shape, 0); set (ids::shape, 0); set (ids::phase, 50);      // Pump: Punkte bei 0.06 und 0.8
    drag ({ 312, 10 }, { 700, 10 });
    check (std::abs (at (1) - 572) < 1.5f && std::abs (at (2) - 572) < 1.5f, "   ein Nachbarpunkt haelt ihn auf, kein Sprung", juce::String (at (1), 0) + " / " + juce::String (at (2), 0));
    set (ids::shape, 0); set (ids::shape, 3);
    drag ({ 12, 10 }, { 510, 310 });                    // Spitze genau auf den festen Punkt am Taktanfang
    drag ({ 512, 310 }, { 640, 210 });
    check (std::abs (at (1) - 640) < 8, "Freier Punkt laesst sich wieder vom Taktanfang wegziehen", juce::String (at (1), 0));
    set (ids::phase, 0); set (ids::shape, 0); set (ids::shape, 4);
    d.mouseDoubleClick (event ({ 312, 250 }, { 312, 250 }));
    d.mouseDoubleClick (event ({ 312, 250 }, { 312, 250 }).withNewPosition (juce::Point<float> (314, 249))); d.update();
    check (p.getCurve().getPoints().size() == 2, "Zweiter Doppelklick loescht weiterhin");
}

/** Platine, Rueckgaengig und der Schalter ANIM. */
static void newPartsTests()
{
    std::cout << "\nPlatine unter der Plakette\n";
    auto in = noise (2, 96000, 0.1f, 8); for (int c = 0; c < 2; ++c) { float low = 0; for (int i = 0; i < 96000; ++i) { low += 0.05f * (in.getSample (c, i) - low); in.setSample (c, i, low * 5); } }      // dunkel wie Musik
    auto run = [&in] (int mode, float hiss, bool off, bool silent) 
    {
        TimeDuckProcessor p; FakeHost host; p.setPlayHead (&host); p.hood.mode = mode; p.hood.noise = hiss; if (off) p.state.getParameter (ids::bypass)->setValueNotifyingHost (1);
        p.setRateAndBufferSizeDetails (48000, 500); p.prepareToPlay (48000, 500); Audio x (in); if (silent) x.clear(); juce::MidiBuffer midi;
        for (int q = 0; q < x.getNumSamples(); q += 500) { float* m[2] { x.getWritePointer (0, q), x.getWritePointer (1, q) }; Audio b (m, 2, 500); host.beats = q / 24000.0; p.processBlock (b, midi); }
        return x;
    };
    Settings s; s.amount = 0.8f; s.smoothMs = 4; const auto clean = run (0, 0, false, false); const auto l0 = toDb (rms (clean, 0, 24000, 96000));
    check (maxDiff (clean, play (in, s, 48000, 120, 0, 500, Curve::forShape (Shape::pump))) < 1e-4f, "CLEAN mit NOISE 0 laesst alles, wie es ist");
    for (int m : { 1, 2 }) { const auto o = run (m, 0, false, false); const auto d = toDb (rms (o, 0, 24000, 96000)) - l0; check (std::abs (d) < 2.5 && maxDiff (o, clean) > 1e-3f, juce::String (copycow::Hood::modeName (m)) + " bleibt gleich laut", dB (d)); }
    check (maxDiff (run (0, 1, false, false), clean) > 1e-4f && maxDiff (run (0, 1, false, true), Audio (run (0, 0, false, true))) < 1e-6f, "NOISE ist da und schweigt ohne Eingang");
    check (maxDiff (run (2, 1, true, false), in) < 1e-7f, "ON aus schaltet auch die Platine ab");
    {
        // Ohne Bass am Eingang darf die Platine auch keinen dazumachen
        for (int c = 0; c < 2; ++c) for (int k = 0; k < 2; ++k) { float low = 0; for (int i = 0; i < 96000; ++i) { low += 0.03f * (in.getSample (c, i) - low); in.setSample (c, i, in.getSample (c, i) - low); } }
        const auto before = bandPower (run (0, 0, false, false), 0, 48000, 3, 12, 24000); double worst = -200; for (int m : { 1, 2 }) worst = std::max (worst, bandPower (run (m, 1, false, false), 0, 48000, 3, 12, 24000) - bandPower (run (m, 1, false, false), 0, 48000, 200, 5000, 24000));
        check (worst < -40, "Kein Rumpeln unter 12 Hz durch die Platine", dB (worst)); juce::ignoreUnused (before);
    }
    {
        // Umschalten im Betrieb darf nicht knacken
        TimeDuckProcessor p; FakeHost host; p.setPlayHead (&host); p.state.getParameter (ids::amount)->setValueNotifyingHost (0); p.setRateAndBufferSizeDetails (48000, 256); p.prepareToPlay (48000, 256);
        auto x = sine (2, 96000, 48000, 100, 0.4f); juce::MidiBuffer midi; int k = 0; p.hood.mode = 0;
        for (int q = 0; q + 256 <= 96000; q += 256, ++k) { if (k % 60 == 30) p.hood.mode = (k / 60) % 3; float* m[2] { x.getWritePointer (0, q), x.getWritePointer (1, q) }; Audio b (m, 2, 256); countAllocations = true; allocations = 0; p.processBlock (b, midi); countAllocations = false; if (allocations) k = 1 << 20; }
        float step = 0; for (int i = 1; i < 95000; ++i) step = std::max (step, std::abs (x.getSample (0, i) - x.getSample (0, i - 1)));
        check (k < 1 << 20 && step < 0.02f, "Umschalten knackt nicht und fordert keinen Speicher an", juce::String (step, 4));
    }
    TimeDuckProcessor p; p.hood.mode = 2; p.hood.noise = 0.4f; juce::MemoryBlock b; p.getStateInformation (b); p.presets.loadFactory (3); juce::Random dice (4); p.randomise (dice);
    check (p.hood.mode == 2 && p.hood.noise > 0.39f, "Presets und RANDOM lassen die Platine in Ruhe");
    { TimeDuckProcessor q; q.setStateInformation (b.getData(), (int) b.getSize()); check (q.hood.mode == 2 && std::abs (q.hood.noise - 0.4f) < 1e-4f, "Die Stellung steht im Projekt");
      auto xml = juce::AudioProcessor::getXmlFromBinary (b.getData(), (int) b.getSize()); xml->removeAttribute ("hoodMode"); xml->removeAttribute ("hoodNoise"); juce::MemoryBlock old; juce::AudioProcessor::copyXmlToBinary (*xml, old); q.setStateInformation (old.getData(), (int) old.getSize()); check (q.hood.mode == 0 && q.hood.noise == 0, "Alte Projekte bleiben CLEAN"); }

    std::cout << "\nRueckgaengig und Wiederholen\n";
    p.hood.mode = 0; p.hood.noise = 0;
    auto wait = [] { juce::MessageManager::getInstance()->runDispatchLoopUntil (450); };
    auto all = [&p] { juce::String v; for (auto* q : p.getParameters()) v << juce::String (q->getValue(), 5) << " "; return v + p.getCurve().toString() + p.presets.currentName() + juce::String (p.hood.mode.load()); };
    p.presets.loadFactory (0); wait(); p.history.reset(); check (! p.history.canUndo() && ! p.history.canRedo(), "Am Anfang gibt es nichts zurueckzunehmen");
    ducks::DuckLookAndFeel look; CurveDisplay d (p, look); d.setBounds (0, 0, 1028, 318);
    auto event = [&] (juce::Point<float> at, juce::Point<float> from) { const auto now = juce::Time::getCurrentTime(); return juce::MouseEvent (juce::Desktop::getInstance().getMainMouseSource(), at, juce::ModifierKeys::leftButtonModifier, juce::MouseInputSource::defaultPressure, 0, 0, 0, 0, &d, &d, now, from, now, 1, at != from); };
    const auto one = all(); const juce::Point<float> a (814, 9);
    d.mouseDown (event (a, a)); d.mouseDrag (event ({ 700, 60 }, a)); wait(); wait(); d.mouseDrag (event ({ 600, 120 }, a)); d.mouseUp (event ({ 600, 120 }, a)); d.update(); wait(); const auto two = all();
    d.mouseDoubleClick (event ({ 300, 60 }, { 300, 60 })); d.update(); wait(); const auto three = all();
    p.presets.loadFactory (7); wait(); const auto four = all(); p.randomise (dice); wait(); const auto five = all();
    bool ok = true; for (auto& want : { four, three, two, one }) { p.history.undo(); ok &= all() == want; } check (ok && ! p.history.canUndo(), "Zug mit der Maus, neuer Punkt, Preset und RANDOM sind je ein Schritt, Kurve und Name kommen mit");
    ok = true; for (auto& want : { two, three, four, five }) { p.history.redo(); ok &= all() == want; } check (ok && ! p.history.canRedo(), "Alles wieder vor");
    p.history.reset(); p.state.getParameter (ids::amount)->setValueNotifyingHost (0.123f); wait(); check (! p.history.canUndo(), "Automation der DAW zaehlt nicht");
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); std::vector<juce::Component*> found; std::function<void (juce::Component&)> walk = [&] (juce::Component& c) { for (auto* k : c.getChildren()) { found.push_back (k); walk (*k); } }; walk (*e);
    for (auto* c : found) if (auto* h = dynamic_cast<copycow::Hood*> (c)) { ok = ! h->isVisible(); h->open(); ok &= h->isVisible(); h->setMode (2); wait(); p.history.undo(); check (ok && p.hood.mode == 0, "Platine geht auf, ihr Schalter laesst sich zuruecknehmen"); h->close(); }

    std::cout << "\nPegelanzeige\n";
    {
        TimeDuckProcessor q; FakeHost host; q.setPlayHead (&host); q.setRateAndBufferSizeDetails (48000, 480); q.prepareToPlay (48000, 480); juce::MidiBuffer midi; q.state.getParameter (ids::amount)->setValueNotifyingHost (1);
        Audio x (2, 480); for (int i = 0; i < 480; ++i) { x.setSample (0, i, 0.5f); x.setSample (1, i, 0.25f); } host.beats = 0.03; q.processBlock (x, midi);
        const float l = q.levels.before[0].exchange (0), r = q.levels.before[1].exchange (0), after = q.levels.after[0].exchange (0);
        check (std::abs (l - 0.5f) < 1e-6f && std::abs (r - 0.25f) < 1e-6f && after < 0.1f && ducks::Meter::lit (-90) == 0 && ducks::Meter::lit (0) == 29 && ducks::Meter::lit (6) == 30, "Links und rechts getrennt, vor und nach dem Ducken", juce::String (l, 2) + " / " + juce::String (r, 2) + " / " + juce::String (after, 3));
    }

    { ducks::DuckLookAndFeel look; ducks::Meter m (look, { "L" }); bool pink = false; for (int i = 0; i < 80; ++i) { const auto v = i % 20 < 3 ? 0.7f : 0.01f; m.push (0, v, v, 0.025f); pink |= m.showsDucking (0); } check (! pink, "Ohne Ducken wird nichts pink"); m.push (0, 0.7f, 0.1f, 0.0f); for (int i = 0; i < 20; ++i) m.push (0, 0.7f, 0.1f, 0.025f); check (m.showsDucking (0), "Mit Ducken schon"); }

    std::cout << "\nPfeile\n";
    {
        auto* device = dynamic_cast<ducks::DuckEditor*> (e.get()); auto button = [&] (const char* n) { for (auto* c : found) if (c->getName() == n) return c; return (juce::Component*) nullptr; };
        std::set<int> left, right; int widest = 0; for (int i = 0; i < (int) p.presets.getFactory().size(); ++i) { p.presets.loadFactory (i); device->refresh (0.01f); left.insert (button ("Previous preset")->getX()); right.insert (button ("Next preset")->getX()); widest = std::max (widest, button ("Redo")->getRight()); ok &= button ("Undo")->getX() >= button ("Presets")->getRight() + 60; }
        check (ok && left.size() == 1 && right.size() == 1 && widest == 870, "Preset-Pfeile stehen bei jedem Namen an derselben Stelle, Rueckgaengig fest ganz rechts", juce::String (widest));
        p.presets.loadFactory (0); device->refresh (0.01f);
        for (auto* c : found) if (auto* s = dynamic_cast<juce::Slider*> (c); s != nullptr && (s->getTitle() == "Amount" || s->getTitle() == "Rate") && s->isVisible())
        {
            const bool stepped = s->getTitle() == "Rate"; auto* q = p.state.getParameter (stepped ? ids::division : ids::amount); wait(); p.history.reset(); const auto v = q->getValue();
            copycow::ArrowKeys keys; keys.attach (*e); keys.select (s); ok = dynamic_cast<copycow::ArrowTarget*> (s)->arrowOn;
            for (int i = 0; i < 3; ++i) keys.keyPressed (juce::KeyPress (juce::KeyPress::upKey), nullptr); if (! stepped) keys.keyPressed (juce::KeyPress (juce::KeyPress::downKey, juce::ModifierKeys::shiftModifier, 0), nullptr);
            ok &= ! keys.keyPressed (juce::KeyPress (juce::KeyPress::spaceKey), nullptr); const auto now = q->getValue(); ok &= std::abs (now - v - (stepped ? 3.0f / 15.0f : 0.029f)) < 0.0015f; wait(); wait(); p.history.undo(); ok &= std::abs (q->getValue() - v) < 1e-4f; keys.select (nullptr);
            check (ok, juce::String (stepped ? "Pfeiltasten: RATE geht in Notenwerten" : "Pfeiltasten: AMOUNT 1 %, mit Shift 0,1 %, ein Schritt zurueck, Leertaste bleibt frei"), juce::String (v, 3) + " auf " + juce::String (now, 3));
        }
    }

    std::cout << "\nHinweise und ANIM\n";
    juce::StringArray silent; juce::StringArray tooLong;
    for (auto* c : found) if (dynamic_cast<juce::Button*> (c) != nullptr || dynamic_cast<juce::Slider*> (c) != nullptr) { const auto tip = dynamic_cast<juce::SettableTooltipClient*> (c)->getTooltip(); if (tip.isEmpty()) silent.add (c->getName() + c->getTitle()); if (tip.length() > 120) tooLong.add (tip); }
    check (silent.isEmpty() && tooLong.isEmpty(), "Jedes Bedienelement hat einen kurzen Hinweis", (silent.joinIntoString (", ") + tooLong.joinIntoString (" | ")));
    for (auto* c : found) if (c->getName() == "Anim") { auto* k = dynamic_cast<juce::Button*> (c); auto moving = [&p] { return (bool) p.state.state.getProperty ("motion", true); }; ok = moving(); k->onClick(); ok &= ! moving(); juce::MemoryBlock m; p.getStateInformation (m); TimeDuckProcessor q; ok &= ! (bool) q.state.state.getProperty ("motion", true); k->onClick(); q.setStateInformation (m.getData(), (int) m.getSize()); ok &= ! (bool) q.state.state.getProperty ("motion", true) && moving(); check (ok, "ANIM steht im Projekt, neue Instanzen starten mit der letzten Wahl"); }
}

/** time-render in.wav out.wav preset bpm   |   time-shot out.png preset in.wav bpm */
static double cpuNow() { return (double) std::clock() / CLOCKS_PER_SEC; }
/** time-bench: Last in Prozent eines Kerns, Klang und Bild getrennt. Die Zahlen stehen in der README. */
static int bench()
{
    const double fs = 48000; const int n = 48000 * 20; auto in = noise (2, n, 0.1f, 5);
    struct Case { const char* name; Settings s; Curve c; bool silent; }; Settings d, cuts, skew, both; cuts.lowCutHz = 100; cuts.highCutHz = 5000; skew.skew = 0.4f; both = cuts; both.skew = 0.4f; const auto pump = Curve::forShape (Shape::pump);
    for (auto& k : { Case { "Default", d, pump, false }, Case { "Skew", skew, pump, false }, Case { "Low Cut und High Cut", cuts, pump, false }, Case { "beides", both, pump, false }, Case { "ohne Eingang", d, pump, true } })
    {
        const auto x = k.silent ? Audio (2, n) : in; if (k.silent) const_cast<Audio&> (x).clear(); const juce::ScopedNoDenormals no; double best = 1e9;
        for (int r = 0; r < 5; ++r) { const auto t0 = cpuNow(); play (x, k.s, fs, 120, 0, 256, k.c); best = std::min (best, cpuNow() - t0); }
        std::cout << "Klang  " << k.name << ": " << juce::String (best * 100 / 20, 3) << " %" << std::endl;
    }
    TimeDuckProcessor p; p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480); FakeHost host; p.setPlayHead (&host);
    std::unique_ptr<juce::AudioProcessorEditor> e (p.createEditor()); juce::Image im (juce::Image::ARGB, e->getWidth() * 2, e->getHeight() * 2, true); juce::MidiBuffer midi;
    for (bool cutsShown : { false, true })
    {
        if (cutsShown) p.state.state.setProperty ("view", "cuts", nullptr);
        double best = 1e9; for (int r = 0; r < 4; ++r) { double sum = 0; for (int i = 0; i < 60; ++i) { for (int q = 0; q < 2; ++q) { Audio b (2, 480); for (int c = 0; c < 2; ++c) b.copyFrom (c, 0, in, c, i * 1200, 480); host.beats = (i * 1200 + q * 480) / 24000.0; p.processBlock (b, midi); }
            const auto t0 = cpuNow(); dynamic_cast<ducks::DuckEditor&> (*e).refresh (0.025f); juce::Graphics g (im); g.addTransform (juce::AffineTransform::scale (2.0f)); g.reduceClipRegion (36, 117, 792, 225); e->paintEntireComponent (g, true); sum += cpuNow() - t0; } best = std::min (best, sum / 60); }
        std::cout << "Bild   " << (cutsShown ? "CUTS" : "PUMP") << ": " << juce::String (best * 1000, 2) << " ms je Bild, " << juce::String (best * 4000, 1) << " % bei 40 Bildern" << std::endl;
    }
    return 0;
}

int timeDuckTool (const juce::StringArray& args)
{
    if (args[0] == "time-bench") return bench();
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    const bool shot = args[0] == "time-shot";
    TimeDuckProcessor p; FakeHost host; p.setPlayHead (&host); host.bpm = args[4].getDoubleValue();
    p.setRateAndBufferSizeDetails (48000, 480); p.prepareToPlay (48000, 480);
    p.presets.loadFactory (p.presets.factoryNames().indexOf (formerPresets()[(size_t) (args[shot ? 2 : 3].getIntValue())].name));
    if (args.contains ("--undo")) { auto* q = p.state.getParameter (ids::amount); for (float v : { 0.9f, 0.8f }) { q->beginChangeGesture(); q->setValueNotifyingHost (v); q->endChangeGesture(); juce::MessageManager::getInstance()->runDispatchLoopUntil (450); } p.history.undo(); }
    if (args.contains ("--random")) { juce::Random dice (args[2].getIntValue()); p.randomise (dice); }
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (juce::File (args[shot ? 3 : 1])));
    Audio x (2, (int) r->lengthInSamples); r->read (&x, 0, x.getNumSamples(), 0, true, true);
    std::unique_ptr<juce::AudioProcessorEditor> base (shot ? p.createEditor() : nullptr);
    auto* editor = dynamic_cast<TimeDuckEditor*> (base.get());
    juce::MidiBuffer midi;
    for (int q = 0; q + 480 <= (shot ? 48000 * 3 : x.getNumSamples()); q += 480)
    {
        float* m[2] { x.getWritePointer (0, q), x.getWritePointer (1, q) }; Audio b (m, 2, 480);
        host.beats = q * host.bpm / (60 * 48000.0); p.processBlock (b, midi);
        if (editor != nullptr) editor->refresh (0.01f);
    }
    juce::File f (args[shot ? 1 : 2]); f.deleteFile();
    if (shot)
    {
        if (args.contains ("--off")) p.state.getParameter (ids::bypass)->setValueNotifyingHost (1);
        beforePicture = [&]
        {
            const auto end = 48000 * 3;
            for (int q = end - 48000 / 2; q < end; q += 480) { float* m[2] { x.getWritePointer (0, q), x.getWritePointer (1, q) }; r->read (&x, q, 480, q, true, true); Audio b (m, 2, 480); host.beats = q * host.bpm / (60 * 48000.0); p.processBlock (b, midi); editor->refresh (0.01f); }
        };
        writeSnapshot (*editor, args, f);
        return 0;
    }
    std::unique_ptr<juce::OutputStream> stream = f.createOutputStream(); juce::WavAudioFormat wav;
    wav.createWriterFor (stream, juce::AudioFormatWriterOptions{}.withSampleRate (48000).withNumChannels (2).withBitsPerSample (24))->writeFromAudioSampleBuffer (x, 0, x.getNumSamples());
    return 0;
}
