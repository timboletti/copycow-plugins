#include "TestTools.h"
#include "shared/DuckEditor.h"
#include <cstdlib>
#include <new>

int failures = 0, checks = 0;
// Zaehlt Allokationen des Audio-Threads. Alles laeuft hier in einem Thread.
bool countAllocations = false;
int allocations = 0;
std::function<void()> beforePicture;
void* operator new (std::size_t n)
{
    if (countAllocations) ++allocations;
    if (auto* p = std::malloc (n != 0 ? n : 1)) return p;
    throw std::bad_alloc();
}
void* operator new[] (std::size_t n) { return operator new (n); }
void operator delete (void* p) noexcept { std::free (p); }
void operator delete[] (void* p) noexcept { std::free (p); }
void operator delete (void* p, std::size_t) noexcept { std::free (p); }
void operator delete[] (void* p, std::size_t) noexcept { std::free (p); }

template <typename T> static void collect (juce::Component& c, std::vector<T*>& out)
{
    for (auto* child : c.getChildren()) { if (auto* t = dynamic_cast<T*> (child)) out.push_back (t); collect (*child, out); }
}

void editorTests (juce::AudioProcessorEditor& editor, juce::AudioProcessorValueTreeState& state, std::map<juce::String, const char*> switches)
{
    auto& device = dynamic_cast<ducks::DuckEditor&> (editor);
    auto snapshot = [&] { std::map<juce::String, float> m; for (auto* b : state.processor.getParameters()) { auto* p = dynamic_cast<juce::RangedAudioParameter*> (b); m[p->paramID] = p->getValue(); } return m; };
    auto changed = [&] (const std::map<juce::String, float>& before) { juce::StringArray c; for (auto& [id, v] : snapshot()) if (std::abs (v - before.at (id)) > 1.0e-4f) c.add (id); return c; };

    std::vector<juce::Button*> buttons; collect (editor, buttons);
    switches["On"] = "bypass";
    for (auto& [name, id] : switches)
    {
        bool ok = false;
        for (auto* b : buttons) if (b->getName() == name)
        {
            const auto before = snapshot(); b->onClick(); const auto hit = changed (before); b->onClick();
            ok = hit.size() == 1 && hit[0] == id && changed (before).isEmpty();
        }
        check (ok, "Schalter " + name + " schaltet nur seinen Parameter");
    }
    std::vector<juce::Slider*> sliders; collect (editor, sliders);
    std::vector<juce::Label*> labels; collect (editor, labels);
    juce::StringArray reached; bool own = true;
    for (auto* s : sliders)
    {
        const auto before = snapshot(); s->setValue (s->proportionOfLengthToValue (0.37), juce::sendNotificationSync);
        const auto hit = changed (before); own &= hit.size() == 1; reached.addArray (hit);
        for (auto* l : labels) if (l->getTitle() == s->getTitle() && l->isVisible() && s->isVisible())
        {
            // Der angezeigte Wert gehoert zum Regler, Eintippen setzt genau ihn
            device.refresh (0.01f); auto* p = state.getParameter (hit[0]); own &= l->getText() == p->getCurrentValueAsText();
            const auto middle = snapshot(); const auto text = p->getText (0.8f, 64); l->setText (text, juce::sendNotificationSync);
            own &= changed (middle) == hit && std::abs (p->getValue() - 0.8f) < 0.05f;
            const auto fixed = p->getValue(); l->setText ("quatsch", juce::sendNotificationSync); own &= juce::exactlyEqual (fixed, p->getValue());
        }
        state.getParameter (hit[0])->setValueNotifyingHost (before.at (hit[0]));
    }
    check (own, "Jeder Regler und jedes Wertefeld gehoert zu genau einem Parameter", reached.joinIntoString (", "));
    device.refresh (0.01f);
    {
        // Look und Groesse: stehen im Projekt, nicht in Parametern oder Presets
        namespace ap = ducks::appearance; auto& proc = state.processor; auto& tree = state.state;
        auto press = [&] (const juce::String& n) { for (auto* b : buttons) if (b->getName() == n) { b->onClick(); return true; } return false; };
        auto tall = [] (int size) { return juce::roundToInt ((float) (ducks::DuckEditor::designHeight * size) * 0.01f); };
        const auto before = snapshot(); bool ok = ap::getLook (tree) == 1 && ap::getSize (tree) == 90 && editor.getWidth() == 864 && editor.getHeight() == tall (90);
        for (int n : { 2, 3, 1, 3 }) { ok &= press ("Look " + juce::String (n)) && ap::getLook (tree) == n; device.refresh (0.1f); device.refresh (1.0f); }
        check (ok && changed (before).isEmpty(), "Oeffnet mit 90 %. LOOKS 1 2 3 schaltet das Aussehen und keinen Parameter");
        ok = false; for (auto* c : editor.getChildComponent (0)->getChildren()) if (auto* t = dynamic_cast<juce::TooltipClient*> (c); t != nullptr && c->getName() == "Badge") ok = t->getTooltip().startsWith (proc.getName() + " ") && c->isVisible();
        check (ok, "Plakette zeigt Name und Version");
        ok = press ("Smaller") && ap::getSize (tree) == 80 && editor.getWidth() == 768 && editor.getHeight() == tall (80);
        for (int k = 0; k < 9; ++k) press ("Smaller");
        ok &= ap::getSize (tree) == 50 && editor.getWidth() == 480; press ("Size"); ok &= ap::getSize (tree) == 90 && editor.getHeight() == tall (90); press ("Larger"); ok &= ap::getSize (tree) == 100 && editor.getHeight() == tall (100);
        for (int k = 0; k < 9; ++k) press ("Larger");
        const auto largest = ap::getSize (tree); press ("Size"); press ("Smaller");
        check (ok && changed (before).isEmpty(), "SIZE geht in Stufen, Klick auf SIZE stellt 90 % ein", "groesste Stufe auf diesem Bildschirm " + juce::String (largest) + " %");
        juce::MemoryBlock saved; proc.getStateInformation (saved); press ("Look 2"); press ("Size"); device.refresh (1.0f);
        proc.setStateInformation (saved.getData(), (int) saved.getSize()); device.refresh (0.01f); device.refresh (1.0f);
        check (ap::getLook (tree) == 3 && ap::getSize (tree) == 80 && editor.getWidth() == 768, "Look und Fenstergroesse nach Speichern und Laden, offenes Fenster folgt");
        std::unique_ptr<juce::AudioProcessorEditor> again (proc.createEditorIfNeeded()); ok = again->getWidth() == 768; again.reset();
        check (ok, "Neu geoeffnetes Fenster hat die gespeicherte Groesse");
        auto old = state.copyState(); old.removeProperty (ap::look, nullptr); old.removeProperty (ap::size, nullptr); state.replaceState (old); device.refresh (1.0f);
        ok = ap::getLook (tree) == 1 && editor.getWidth() == 864 && changed (before).isEmpty();
        old = state.copyState(); old.removeProperty (ap::look, nullptr); old.setProperty ("housing", "wood", nullptr); state.replaceState (old); ok &= ap::getLook (tree) == 2;
        old = state.copyState(); old.setProperty (ap::look, 77, nullptr); state.replaceState (old); ok &= ap::getLook (tree) == 1 && changed (before).isEmpty();
        check (ok, "Altes Projekt ohne Look: Metall und 90 %, Holz aus 0.5 bleibt Holz, Unbekanntes wird Metall");
        press ("Look 2"); auto fresh = juce::ValueTree ("x"); ap::startWithLastLook (fresh, {});
        check (ap::getLook (fresh) == 2, "Neue Instanz startet mit dem letzten Look");
        press ("Look 1"); press ("Size"); device.refresh (1.0f); device.refresh (1.0f); ap::fileOverride().deleteFile();
    }
    const auto start = std::chrono::steady_clock::now();
    juce::Image canvas (juce::Image::ARGB, editor.getWidth() * 2, editor.getHeight() * 2, true);
    juce::Graphics g (canvas); g.addTransform (juce::AffineTransform::scale (2.0f));
    editor.paintEntireComponent (g, true); const auto first = std::chrono::steady_clock::now();
    g.reduceClipRegion (40, 130, 880, 250);
    for (int i = 0; i < 20; ++i) { device.refresh (0.025f); editor.paintEntireComponent (g, true); }
    const auto ms = std::chrono::duration<double, std::milli> (std::chrono::steady_clock::now() - first).count() / 20;
    check (ms < 25, "Display zeichnet schnell genug fuer 40 Bilder pro Sekunde (Retina, ohne Grafikkarte)", juce::String (ms, 1) + " ms, erstes Bild " + juce::String (std::chrono::duration<double, std::milli> (first - start).count(), 0) + " ms");
}

void factoryTests (juce::AudioProcessor& p, juce::AudioProcessorValueTreeState& state, ducks::PresetManager& presets, std::function<juce::String()> extra,
                   const std::vector<ducks::PresetManager::Factory>& former)
{
    const auto& list = presets.getFactory();
    std::map<juce::String, int> categories; juce::StringArray names, sounds, wrong;
    for (size_t i = 0; i < list.size(); ++i)
    {
        const auto& f = list[i]; ++categories[f.category]; names.addIfNotAlreadyThere (f.name, true);
        presets.loadFactory ((int) i); juce::String all;
        if (presets.currentName() != f.name) wrong.add (f.name);
        for (auto* b : p.getParameters())
        {
            auto* q = dynamic_cast<juce::RangedAudioParameter*> (b); all << q->paramID << "=" << juce::String (q->getValue(), 5) << " ";
            const auto it = f.values.find (q->paramID); const auto& r = q->getNormalisableRange();
            if (it != f.values.end() && (it->second < r.start || it->second > r.end || std::abs (q->convertFrom0to1 (q->getValue()) - it->second) > 0.01f * juce::jmax (1.0f, std::abs (it->second)))) wrong.add (f.name + " " + q->paramID);
        }
        for (auto& [id, v] : f.values) if (state.getParameter (id) == nullptr) wrong.add (f.name + " ?" + id);
        if (f.extra.isNotEmpty() && extra() != f.extra) wrong.add (f.name + " Kurve");
        sounds.addIfNotAlreadyThere (all + f.extra);
    }
    bool filled = true; for (auto& [n, count] : categories) filled &= n.isNotEmpty() && count >= 4;
    check (filled, "Jede Preset-Kategorie ist sinnvoll gefuellt", juce::String (list.size()) + " Presets in " + juce::String ((int) categories.size()) + " Kategorien");
    check (names.size() == (int) list.size() && sounds.size() == (int) list.size(), "Kein Name und keine Einstellung doppelt", juce::String (names.size()) + " / " + juce::String (sounds.size()));
    check (wrong.isEmpty(), "Alle Presets laden mit genau ihren Werten, alle im Reglerbereich", wrong.joinIntoString (", ").substring (0, 300));
    wrong.clear();
    for (auto& o : former) { bool same = false; for (auto& f : list) same |= f.name == o.name && f.values == o.values && f.extra == o.extra; if (! same) wrong.add (o.name); }
    check (wrong.isEmpty(), "Die bisherigen Werkspresets sind unveraendert dabei", juce::String (former.size()) + " " + wrong.joinIntoString (", "));
    // Projekt mit einem Preset, das es nicht mehr gibt
    {
        juce::Random dice (3); std::vector<float> values; juce::MemoryBlock project;
        for (auto* b : p.getParameters()) { const auto v = dice.nextFloat(); b->setValueNotifyingHost (dynamic_cast<juce::AudioParameterBool*> (b) != nullptr ? std::round (v) : v); values.push_back (b->getValue()); }
        state.state.setProperty ("presetName", "Aussortiert", nullptr); p.getStateInformation (project); presets.loadFactory (3); p.setStateInformation (project.getData(), (int) project.getSize());
        bool same = presets.currentName() == "Aussortiert"; juce::String off; for (int i = 0; i < p.getParameters().size(); ++i) if (std::abs (p.getParameters()[i]->getValue() - values[(size_t) i]) > 1e-3f) { same = false; off << p.getParameters()[i]->getName (20) << " " << values[(size_t) i] << " -> " << p.getParameters()[i]->getValue() << "  "; }
        presets.step (1); check (same && presets.currentName() == list.front().name, "Altes Projekt mit aussortiertem Preset: Werte und Name bleiben, Weiterblaettern beginnt vorn", off);
        for (auto* b : p.getParameters()) b->setValueNotifyingHost (b->getDefaultValue());
    }
    presets.loadFactory (presets.factoryNames().indexOf ("Default"));
}

void writeSnapshot (juce::AudioProcessorEditor& e, const juce::StringArray& args, const juce::File& f)
{
    auto press = [&] (const juce::String& n) { for (auto* c : e.getChildComponent (0)->getChildren()) if (c->getName() == n) dynamic_cast<juce::Button*> (c)->onClick(); };
    if (args.contains ("--cuts")) for (auto* c : e.getChildComponent (0)->getChildren()) for (auto* k : c->getChildren()) if (k->getName() == "View") dynamic_cast<juce::Button*> (k)->onClick();
    if (args.contains ("--still")) for (auto* c : e.getChildComponent (0)->getChildren()) for (auto* k : c->getChildren()) if (k->getName() == "Anim") dynamic_cast<juce::Button*> (k)->onClick();
    if (args.contains ("--key")) { std::vector<juce::Slider*> dials; collect (e, dials); dynamic_cast<copycow::ArrowTarget*> (dials[0])->arrowOn = true; }
    std::vector<copycow::Hood*> boards; collect (e, boards);
    if (args.contains ("--board")) { boards[0]->open(); boards[0]->setMode (1); boards[0]->setNoise (0.4f); }
    if (args.contains ("--full")) press ("Larger");       // 100 % statt 90 %
    if (args.contains ("--wood")) press ("Look 2");
    if (args.contains ("--fur")) press ("Look 3");
    for (int i = 0; i < 2; ++i) dynamic_cast<ducks::DuckEditor&> (e).refresh (args.contains ("--fade") ? 0.075f : 1.0f);
    if (args.contains ("--small")) e.setSize (e.getWidth() * 6 / 10, e.getHeight() * 6 / 10);
    for (int i = 0; i < 20; ++i) dynamic_cast<ducks::DuckEditor&> (e).refresh (args.contains ("--off") ? 0.025f : 0.0f);
    if (beforePicture) beforePicture();
    if (args.contains ("--menu"))
    {
        std::vector<juce::Button*> all; collect (e, all);
        for (auto* b : all) if (b->getName() == "Presets") b->onClick();
        for (int k : { juce::KeyPress::downKey, juce::KeyPress::downKey, juce::KeyPress::downKey, juce::KeyPress::rightKey })
            e.getChildComponent (e.getNumChildComponents() - 1)->keyPressed (juce::KeyPress (k));
    }
    f.deleteFile(); juce::FileOutputStream os (f);
    juce::PNGImageFormat().writeImageToStream (e.createComponentSnapshot (e.getLocalBounds(), true, args.contains ("--small") ? 1.0f : 2.0f), os);
}

int main (int argc, char** argv)
{
    const juce::ScopedJuceInitialiser_GUI init;
    ducks::appearance::fileOverride() = juce::File::createTempFile ("housing");
    juce::StringArray args;
    for (int i = 1; i < argc; ++i) args.add (juce::String::fromUTF8 (argv[i]));
    if (! args.isEmpty()) return spaceDuckTool (args);
    spaceDuckTests();
    std::cout << "\n" << checks - failures << " von " << checks << " Pruefungen bestanden" << std::endl;
    return failures == 0 ? 0 : 1;
}
