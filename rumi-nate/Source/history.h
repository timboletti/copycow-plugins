/*  COPYCOW Rueckgaengig und Wiederholen, Fassung 1 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    Merkt sich, was man am Plugin selbst aendert: Regler, Schalter, Presets, RANDOM, MILK-SHAKE. Ein Preset oder ein Wurf ist ein Schritt.
    Automation und MIDI-Learn der DAW zaehlen nicht, die laufen ohne Geste. Voraussetzung: Die Oberflaeche rahmt jede Aenderung
    mit beginChangeGesture und endChangeGesture ein. 100 Schritte, je Instanz, nicht im Projekt gespeichert.

    Einbau im Prozessor, als Member nach den Parametern:
        copycow::History history;
        Ende des Konstruktors:  history.attach (*this, { "tapeStop" }, [this] { return ...; }, [this] (const juce::var& v) { ... });
            Liste: Parameter, die sich selbst zurueckstellen und nicht zaehlen sollen. Danach, was ausser Parametern dazugehoert, z. B. Preset-Name
        setStateInformation:    history.reset();       Aendert sich nur etwas ausserhalb der Parameter (Platine):  history.poke();
    Oberflaeche: history.undo() und redo() geben zurueck, was sich geaendert hat, leer heisst nichts da. canUndo(), canRedo() fuers Dimmen.
    Cmd+Z bleibt bei der DAW. Alles nur vom Nachrichten-Thread aus.                                                          */
#pragma once
#include <deque>
#include <map>
#include <juce_audio_processors/juce_audio_processors.h>

namespace copycow
{
class History : private juce::AudioProcessorParameter::Listener, private juce::Timer
{
public:
    using Take = std::function<juce::var()>; using Give = std::function<void (const juce::var&)>;
    ~History() override { stopTimer(); if (processor != nullptr) for (auto* p : processor->getParameters()) p->removeListener (this); }

    void attach (juce::AudioProcessor& p, const juce::StringArray& ignoredIds = {}, Take t = {}, Give g = {})
    {
        processor = &p; take = std::move (t); give = std::move (g); const auto& all = p.getParameters(); ignored.assign ((size_t) all.size(), false);
        for (int i = 0; i < all.size(); ++i) { if (auto* w = dynamic_cast<juce::AudioProcessorParameterWithID*> (all[i])) ignored[(size_t) i] = ignoredIds.contains (w->paramID); all[i]->addListener (this); }
        reset();
    }
    void reset()          { stopTimer(); past.clear(); future.clear(); pending.clear(); held = 0; rest = read(); }
    void poke()           { if (! busy) startTimer (pause); }
    bool canUndo() const  { return ! past.empty() || ! pending.empty(); }
    bool canRedo() const  { return ! future.empty() && pending.empty(); }
    juce::String undo()   { held = 0; commit(); return move (past, future, false); }
    juce::String redo()   { held = 0; commit(); return move (future, past, true); }

private:
    static constexpr int pause = 350, depth = 100; struct Change { float before = 0, after = 0; }; struct Step { std::map<int, Change> values; juce::var before, after; };
    juce::var read() const { return take ? take() : juce::var(); }

    void parameterValueChanged (int, float) override {}
    void parameterGestureChanged (int i, bool starting) override
    {
        if (busy || processor == nullptr || i < 0 || i >= (int) ignored.size() || ignored[(size_t) i] || ! juce::MessageManager::existsAndIsCurrentThread()) return;
        const auto v = processor->getParameters()[i]->getValue(); if (starting) { ++held; pending.try_emplace (i, Change { v, v }); } else { held = juce::jmax (0, held - 1); if (auto f = pending.find (i); f != pending.end()) f->second.after = v; }
        startTimer (pause);
    }
    void timerCallback() override { if (held == 0) commit(); }
    void commit()
    {
        stopTimer(); if (processor == nullptr) return; Step s; s.before = rest; s.after = rest = read();
        for (auto& [i, c] : pending) { c.after = processor->getParameters()[i]->getValue(); if (std::abs (c.after - c.before) > 1.0e-6f) s.values[i] = c; } pending.clear();
        if (s.values.empty() && s.before == s.after) return; future.clear(); past.push_back (std::move (s)); if (past.size() > depth) past.pop_front();
    }
    juce::String move (std::deque<Step>& from, std::deque<Step>& to, bool forward)
    {
        if (from.empty() || processor == nullptr) return {}; auto s = std::move (from.back()); from.pop_back(); busy = true;
        for (auto& [i, c] : s.values) { auto* p = processor->getParameters()[i]; p->beginChangeGesture(); p->setValueNotifyingHost (forward ? c.after : c.before); p->endChangeGesture(); }
        if (give) give (forward ? s.after : s.before); rest = read(); busy = false;
        const auto what = s.values.size() == 1 ? processor->getParameters()[s.values.begin()->first]->getName (24).toUpperCase() : juce::String (s.values.empty() ? "SETTING" : "WHOLE SOUND"); to.push_back (std::move (s)); return what;
    }
    juce::AudioProcessor* processor = nullptr; Take take; Give give; std::vector<bool> ignored; std::map<int, Change> pending; std::deque<Step> past, future; juce::var rest; int held = 0; bool busy = false;
};
}
