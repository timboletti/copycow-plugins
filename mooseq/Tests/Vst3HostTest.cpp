// Loads the built .vst3 through the real VST3 interface and checks its MIDI output.
#include <juce_audio_processors/juce_audio_processors.h>
#include <cstdio>
#include <set>

static int failures = 0;
static void check (bool ok, const juce::String& what)
{
    std::printf ("%s  %s\n", ok ? "ok  " : "FAIL", what.toRawUTF8());
    failures += ok ? 0 : 1;
}

struct FakeTransport final : juce::AudioPlayHead
{
    bool playing = false; double ppq = 0, bpm = 120; juce::int64 samples = 0;
    juce::Optional<PositionInfo> getPosition() const override
    {
        PositionInfo p;
        p.setBpm (bpm); p.setPpqPosition (ppq); p.setIsPlaying (playing); p.setTimeInSamples (samples);
        p.setTimeSignature (TimeSignature { 4, 4 });
        return p;
    }
};

struct Session
{
    static constexpr int size = 512;
    juce::AudioPluginInstance& plugin;
    FakeTransport transport;
    juce::AudioBuffer<float> audio { 2, size };
    juce::int64 now = 0;
    float peak = 0;
    struct Event { juce::int64 time; juce::MidiMessage message; };
    std::vector<Event> events;
    int sounding[128] {};
    bool clean = true;

    explicit Session (juce::AudioPluginInstance& p) : plugin (p)
    {
        plugin.setPlayHead (&transport);
        plugin.setRateAndBufferSizeDetails (48000, size);
        plugin.prepareToPlay (48000, size);
    }
    ~Session() { plugin.releaseResources(); plugin.setPlayHead (nullptr); }

    void block (juce::MidiBuffer midi = {}, bool bypassed = false)
    {
        audio.clear();
        if (bypassed) plugin.processBlockBypassed (audio, midi); else plugin.processBlock (audio, midi);
        peak = juce::jmax (peak, audio.getMagnitude (0, size));
        for (auto m : midi)
        {
            auto msg = m.getMessage();
            if (! msg.isNoteOnOrOff()) continue;
            auto& s = sounding[msg.getNoteNumber()];
            clean = clean && s == (msg.isNoteOn() ? 0 : 1);
            s = msg.isNoteOn() ? 1 : 0;
            events.push_back ({ now + m.samplePosition, msg });
        }
        now += size;
        transport.samples += size;
        if (transport.playing) transport.ppq += size * transport.bpm / 60.0 / 48000.0;
    }
    int numSounding() const { int n = 0; for (int s : sounding) n += s; return n; }
    std::vector<Event> ons() const { std::vector<Event> r; for (auto& e : events) if (e.message.isNoteOn()) r.push_back (e); return r; }
};

int main (int argc, char** argv)
{
    juce::ScopedJuceInitialiser_GUI gui;
    if (argc < 2) return 2;

    juce::AudioPluginFormatManager formats;
    formats.addFormat (std::make_unique<juce::VST3PluginFormat>());
    juce::OwnedArray<juce::PluginDescription> found;
    formats.getFormat (0)->findAllTypesForFile (found, argv[1]);
    check (found.size() == 1, "VST3 is found in the file");
    if (found.isEmpty()) return 1;

    check (found[0]->name == "CC MOOSEQ" && found[0]->manufacturerName == "COPYCOW", "is called CC MOOSEQ, by COPYCOW");
    check (found[0]->isInstrument, "registers as an instrument");
    juce::String error;
    auto plugin = formats.createPluginInstance (*found[0], 48000, 512, error);
    check (plugin != nullptr, "loads " + error);
    if (plugin == nullptr) return 1;

    check (plugin->acceptsMidi() && plugin->producesMidi(), "has a MIDI input and a MIDI output bus");
    check (plugin->getTotalNumInputChannels() == 0 && plugin->getTotalNumOutputChannels() == 2, "no audio input, stereo output");

    {
        Session s (*plugin);
        s.transport.playing = true;
        juce::MidiBuffer chord;
        for (int n : { 67, 60, 64 }) chord.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 99), 0);
        s.block (chord);
        while (s.now < 48000) s.block();
        auto o = s.ons();
        check (o.size() >= 8, "chord in, " + juce::String ((int) o.size()) + " arp notes out");
        bool grid = true, order = true, velocity = true;
        const int want[] = { 60, 64, 67, 72 };   // PLAIN GRAZING: four degrees up
        for (size_t i = 0; i < o.size(); ++i)
        {
            grid = grid && std::abs (o[i].time - (juce::int64) i * 6000) <= 1;
            order = order && o[i].message.getNoteNumber() == want[i % 4];
            const int drawn[] = { 112, 70, 84, 70, 98, 70, 84, 70 };
            velocity = velocity && std::abs (o[i].message.getVelocity() - drawn[i % 8] * 99 / 100) <= 1;
        }
        check (grid, "notes sit on the 1/16 grid (max. 1 sample off)");
        check (order, "order is upwards");
        check (velocity, "accents of the pattern, scaled by the keys");

        s.transport.playing = false;
        s.block();
        check (s.numSounding() == 0, "transport stop releases everything");
        const auto n = s.ons().size();
        for (int i = 0; i < 100; ++i) s.block();
        check (s.ons().size() == n, "stays silent after stop");
        check (s.clean, "every note-on has exactly one note-off");
        check (s.peak == 0.0f, "audio output is silent");
    }
    {
        Session s (*plugin);
        juce::MidiBuffer on; on.addEvent (juce::MidiMessage::noteOn (1, 48, (juce::uint8) 80), 100);
        s.block (on); for (int i = 0; i < 40; ++i) s.block();
        check (! s.ons().empty() && s.ons()[0].time == 100, "stopped transport: key starts the arp at once");
        s.block ({}, true);
        check (s.numSounding() == 0, "host bypass releases arp notes");
        juce::MidiBuffer thru; thru.addEvent (juce::MidiMessage::noteOn (1, 50, (juce::uint8) 80), 0);
        s.block (thru, true);
        check (s.sounding[50] == 1, "bypass passes notes through");
        s.block();
        check (s.sounding[50] == 0, "leaving bypass releases passed-through notes");
    }
    {
        auto find = [&] (const juce::String& name) -> juce::AudioProcessorParameter*
        { for (auto* p : plugin->getParameters()) if (p->getName (64) == name) return p; return nullptr; };
        bool all = true;
        for (auto* n : { "Rate", "Gate", "Swing", "Marble", "Wild", "Memory", "Hold", "Bypass", "Arp", "Skip Muted", "Mod 1 Depth", "Mod 8 to Next Depth", "Mod 8 On" }) all = all && find (n) != nullptr;
        check (all, "all parameters are visible to the host");
        if (all)
        {
            auto* wild = find ("Wild"); auto* hold = find ("Hold"); auto* marble = find ("Marble");
            wild->setValueNotifyingHost (0.8f); hold->setValueNotifyingHost (1.0f); marble->setValueNotifyingHost (1.0f);
            Session s (*plugin);
            s.transport.playing = true;
            juce::MidiBuffer chord, off;
            for (int n : { 60, 63, 67 }) { chord.addEvent (juce::MidiMessage::noteOn (1, n, (juce::uint8) 100), 0); off.addEvent (juce::MidiMessage::noteOff (1, n), 10); }
            s.block (chord); s.block (off);
            while (s.now < 48000 * 20) s.block();
            const auto o = s.ons();
            bool inChord = true; std::set<int> pitches;
            for (auto& e : o) { const int c = e.message.getNoteNumber() % 12; inChord = inChord && (c == 0 || c == 3 || c == 7); pitches.insert (e.message.getNoteNumber()); }
            check (o.size() > 80, "HOLD keeps playing after the keys are released");
            check (inChord && pitches.size() > 4, "marbles roll, but only on notes of the chord");
            check (s.clean, "still one note-off per note-on");

            juce::MemoryBlock saved; plugin->getStateInformation (saved);
            auto second = formats.createPluginInstance (*found[0], 48000, 512, error);
            second->setStateInformation (saved.getData(), (int) saved.getSize());
            check (std::abs (second->getParameters()[wild->getParameterIndex()]->getValue() - 0.8f) < 0.01f
                   && second->getParameters()[marble->getParameterIndex()]->getValue() > 0.9f, "state is saved and restored");
        }
    }
    std::printf ("%d failures\n", failures);
    return failures == 0 ? 0 : 1;
}
