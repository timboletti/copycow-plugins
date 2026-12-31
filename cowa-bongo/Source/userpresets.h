/*  COPYCOW Eigene Presets speichern und teilen, Fassung 7 (31.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    SAVE legt eine .moo-Datei in den Preset-Ordner, FOLDER oeffnet ihn und zeigt das gewaehlte Preset, zum Verschicken oder Hineinlegen. Eine .moo aufs Plugin gezogen
    spielt sofort und liegt unter USER. Der Ordner ist Mac: ~/Library/Application Support/COPYCOW/Presets/<PLUGIN>, Windows: %APPDATA%\COPYCOW\Presets\<PLUGIN>.
    Die Datei heisst NAME - PLUGIN.moo, damit man ihr von aussen ansieht, wohin sie gehoert. Was zaehlt, steht aber in der Datei: plugin und name.
    Nicht ~/Library/Audio/Presets: Den legen manche Installer mit Admin-Rechten an, dann darf dort kein Plugin schreiben (Tims Mac, Fassung 1).
    Geht auch der eigene Ordner nicht, wird in spare gespeichert. Gelesen wird immer aus allen.
    MADE BY merkt sich der Baustein fuer alle COPYCOW-Plugins gemeinsam. Dateien von Fremden werden streng geprueft.

    Einbau im Prozessor, als Member nach den Parametern:  copycow::UserPresets user;
      1. Konstruktor:  user.attach (*this, "TRI-MOO", { "master", "on" }, [this] (const juce::String& name) { presetName = name; dirty = false; }, schreiben, lesen);
             Liste:    Parameter, die ein Preset nicht anfasst (LEVEL oder MASTER am Ausgang, ON, HQ ...). Sie stehen nicht in der Datei und bleiben beim Laden stehen
             schreiben (XmlElement& x)        was ein Preset ausser Parametern braucht, z. B. Sequenz oder Kurve. Ohne: {}
             lesen     (const XmlElement& x)  dasselbe zurueck. Fehlt etwas, auf Standard stellen. Kommt von Fremden, also alles pruefen
      2. loadPreset und RANDOM:            user.leave();
      3. getStateInformation:              user.save (tree);      setStateInformation:  user.load (tree);
      4. UNDO (history.h):                 user.take() in die Liste von take, user.give (wert) in give. Damit kommt auch ein geloeschtes Preset zurueck
      5. Pfeile < und >:                   user.step (-1 oder 1, presetIndex, numPresets(), [this] (int i) { loadPreset (i); });
    Einbau in der Oberflaeche:
      6. Editor erbt zusaetzlich von copycow::PresetDrop, Member copycow::UserPresetsUi userUi; nach dem Display anlegen, dropTo = &userUi;
      7. userUi ueber das Display legen (gleiche Groesse) und einstellen: list, barRight, isDirty, openUser, onSaved. Siehe dort
      8. Preset-Liste: Gruppe USER ganz oben. Beim Zeichnen userUi.show (Liste offen, Gruppe USER gewaehlt). Ist USER gewaehlt, zeichnet der
         Baustein die Namen selbst, sonst nur SAVE, FOLDER und DELETE. CLOSE bleibt beim Plugin, rechts von barRight
    Alles nur vom Nachrichten-Thread aus.                                                                                                */
#pragma once
#include <algorithm>
#include <cmath>
#include <functional>
#include <map>
#include <vector>
#include <juce_audio_processors/juce_audio_processors.h>
#include <juce_data_structures/juce_data_structures.h>
#include <juce_gui_basics/juce_gui_basics.h>

namespace copycow
{
//==============================================================================
class UserPresets
{
public:
    static constexpr int maxName = 22, maxBy = 16; static constexpr juce::int64 maxBytes = 2 * 1024 * 1024;
    enum class Check { fine, broken, tooBig, tooNew, otherPlugin, noAccess };
    struct Entry { juce::String name, by; juce::File file; juce::Time changed; };
    struct Opened { Check check = Check::broken; juce::String name, by, plugin; std::unique_ptr<juce::XmlElement> xml; };
    using Named = std::function<void (const juce::String&)>; using Write = std::function<void (juce::XmlElement&)>; using Read = std::function<void (const juce::XmlElement&)>;

    void attach (juce::AudioProcessor& p, const juce::String& pluginName, const juce::StringArray& untouchedIds, Named n, Write w = {}, Read r = {})
    {
        processor = &p; plugin = pluginName; untouched = untouchedIds; named = std::move (n); write = std::move (w); read = std::move (r);
        const auto base = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
        spare = { juce::File::getSpecialLocation (juce::File::userMusicDirectory).getChildFile ("COPYCOW Presets").getChildFile ("My Presets").getChildFile (plugin) };
       #if JUCE_MAC
        folder = base.getChildFile ("Application Support/COPYCOW/Presets").getChildFile (plugin); spare.add (base.getChildFile ("Audio/Presets/COPYCOW").getChildFile (plugin));
       #else
        folder = base.getChildFile ("COPYCOW/Presets").getChildFile (plugin); spare.add (base.getChildFile ("COPYCOW").getChildFile (plugin));
       #endif
    }
    juce::File folder, nameFile = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
       #if JUCE_MAC
        .getChildFile ("Application Support")
       #endif
        .getChildFile ("COPYCOW").getChildFile ("made-by.txt");             // die Tests biegen alle um, auch spare
    juce::Array<juce::File> spare;                                            // Ausweichplaetze, der erste, in den man schreiben darf
    const juce::String& pluginName() const { return plugin; }

    //==============================================================================
    // Was gerade spielt: active heisst eigenes Preset, by ist sein Urheber
    bool active = false; juce::String name, by;
    void leave() { active = false; name = by = {}; }
    void save (juce::ValueTree& t) const { t.setProperty ("userPreset", active ? name : juce::String(), nullptr); t.setProperty ("userPresetBy", active ? by : juce::String(), nullptr); }
    void load (const juce::ValueTree& t) { name = cleanName (t.getProperty ("userPreset").toString()); by = cleanBy (t.getProperty ("userPresetBy").toString()); active = name.isNotEmpty(); if (! active) leave(); }
    juce::var take() const { return juce::Array<juce::var> { active, name, by, cut }; }
    void give (const juce::var& v)
    {
        auto* a = v.getArray(); if (a == nullptr || a->size() != 4) return; active = (*a)[0]; name = (*a)[1].toString(); by = (*a)[2].toString(); const int want = juce::jlimit (0, (int) thrown.size(), (int) (*a)[3]);
        while (cut > want) { const auto& t = thrown[(size_t) --cut]; if (! t.file.existsAsFile()) { t.file.getParentDirectory().createDirectory(); t.file.replaceWithText (t.text, false, false, "\n"); } }
        while (cut < want) thrown[(size_t) cut++].file.deleteFile();
        refresh();
    }

    //==============================================================================
    const std::vector<Entry>& entries() const { return list; }
    int find (const juce::String& n) const { for (int i = 0; i < (int) list.size(); ++i) if (list[(size_t) i].name == n) return i; return -1; }
    int current() const { return active ? find (name) : -1; }
    /** Ordner neu lesen. Dateien, die sich nicht geaendert haben, werden nicht noch einmal geoeffnet. */
    void refresh()
    {
        auto files = folder.findChildFiles (juce::File::findFiles, false, "*.moo"); for (auto& s : spare) files.addArray (s.findChildFiles (juce::File::findFiles, false, "*.moo"));
        std::vector<Entry> now; for (const auto& f : files)
        {
            const auto when = f.getLastModificationTime(); bool known = false; for (auto& e : list) if (e.file == f && e.changed == when) { now.push_back (e); known = true; break; }
            if (known) continue; const auto o = open (f); if (o.check == Check::fine) now.push_back ({ o.name, o.by, f, when }); if (now.size() >= 5000) break;
        }
        std::sort (now.begin(), now.end(), [] (const Entry& a, const Entry& b) { const int c = a.name.compareNatural (b.name); return c != 0 ? c < 0 : a.file.getFullPathName() < b.file.getFullPathName(); }); list = std::move (now);
    }

    /** Grossbuchstaben, hoechstens 22 Zeichen, nur was sich lesen und schreiben laesst. */
    static juce::String clean (const juce::String& t, int most)
    {
        juce::String s; for (auto p = t.getCharPointer(); ! p.isEmpty() && s.length() < 4 * most;) { const auto c = p.getAndAdvance(); if (allowed (c)) s << juce::String::charToString (c); else if (juce::CharacterFunctions::isWhitespace (c)) s << ' '; }
        s = s.toUpperCase(); while (s.contains ("  ")) s = s.replace ("  ", " "); return s.trim().substring (0, most).trim();
    }
    static bool allowed (juce::juce_wchar c) { return c == ' ' || (c < 128 ? juce::CharacterFunctions::isLetterOrDigit (c) || juce::String ("-_'!&+().,#").containsChar (c) : (c >= 0xc0 && c <= 0x17f && c != 0xd7 && c != 0xf7)); }
    static juce::String cleanName (const juce::String& t) { return clean (t, maxName); }
    static juce::String cleanBy (const juce::String& t)   { return clean (t, maxBy); }

    juce::String madeBy() const { return nameFile.getSize() < 1000 ? cleanBy (nameFile.loadFileAsString()) : juce::String(); }

    //==============================================================================
    /** Speichert, was gerade klingt. Gibt es den Namen schon, wird er ersetzt. */
    bool saveAs (const juce::String& wanted, const juce::String& maker)
    {
        const auto n = cleanName (wanted), m = cleanBy (maker); if (n.isEmpty() || processor == nullptr) return false; refresh(); const int at = find (n); const auto x = capture (n, m);
        if (! (at >= 0 && put (list[(size_t) at].file, *x)) && ! putNew (n, *x)) return false;
        if (at >= 0) if (const auto old = list[(size_t) at].file; ! old.getFileNameWithoutExtension().contains (tail())) old.moveFileTo (freeFile (old.getParentDirectory(), n));   // von Fassung 4 und aelter, noch ohne Plugin im Namen
        if (m.isNotEmpty() && m != madeBy()) { nameFile.getParentDirectory().createDirectory(); nameFile.replaceWithText (m); }
        active = true; name = n; by = m; if (named) named (n); refresh(); return true;
    }
    /** Laedt Nummer i der Liste. */
    bool loadEntry (int i) { if (i < 0 || i >= (int) list.size()) return false; const auto o = open (list[(size_t) i].file); if (o.check != Check::fine) { refresh(); return false; } apply (o); return true; }
    /** Weiter mit < und >: erst die eigenen, dann die mitgelieferten. */
    void step (int direction, int factoryIndex, int factoryCount, const std::function<void (int)>& loadFactory)
    {
        refresh(); const int mine = (int) list.size(), all = mine + factoryCount; if (all < 1) return; const int me = current(), at = me >= 0 ? me : mine + factoryIndex;
        const int to = ((at + direction) % all + all) % all; if (to < mine) loadEntry (to); else loadFactory (to - mine);
    }
    /** Wirft das eigene Preset weg, das gerade gewaehlt ist. Der Klang bleibt. UNDO bringt es zurueck. */
    bool remove()
    {
        const int i = current(); if (i < 0) return false; const auto f = list[(size_t) i].file; const auto text = f.loadFileAsString(); if (! f.deleteFile()) return false;
        thrown.resize ((size_t) cut); thrown.push_back ({ f, text }); ++cut; leave(); refresh(); return true;
    }
    /** Fuer FOLDER: das gewaehlte eigene Preset, sonst der Ordner, in dem gespeichert wird. */
    juce::File place() const { if (const int i = current(); i >= 0) return list[(size_t) i].file; if (folder.createDirectory()) return folder; for (auto& s : spare) if (s.createDirectory()) return s; return {}; }
    /** Datei von jemand anderem: pruefen, ablegen, laden. Gleicher Name mit anderem Inhalt bekommt eine Zahl. */
    Opened receive (const juce::File& f, bool play)
    {
        auto o = open (f); if (o.check != Check::fine) return o; refresh(); const auto wanted = o.name;
        for (int k = 1; k < 1000; ++k)
        {
            if (k > 1) { const auto tail = " " + juce::String (k); o.name = wanted.substring (0, maxName - tail.length()).trim() + tail; } const int at = find (o.name);
            if (at >= 0) { const auto there = open (list[(size_t) at].file); if (there.check != Check::fine || ! same (*there.xml, *o.xml)) continue; }
            else { o.xml->setAttribute ("name", o.name); if (! putNew (o.name, *o.xml)) { o.check = Check::noAccess; return o; } refresh(); }
            if (play) apply (o); return o;
        }
        o.check = Check::broken; return o;
    }

    //==============================================================================
    /** Oeffnet und prueft eine Datei, aendert nichts. */
    Opened open (const juce::File& f) const
    {
        Opened o; if (! f.existsAsFile()) return o; if (f.getSize() > maxBytes) { o.check = Check::tooBig; return o; } juce::MemoryBlock b; if (! f.loadFileAsData (b) || b.getSize() > (size_t) maxBytes) return o;
        const auto* d = static_cast<const char*> (b.getData()); const auto size = (int) b.getSize(); if (size < 20 || ! harmless (d, size) || ! juce::CharPointer_UTF8::isValidString (d, size)) return o;
        auto x = juce::parseXML (juce::String::fromUTF8 (d, size)); if (x == nullptr || ! x->hasTagName ("COPYCOWPRESET")) return o;
        o.plugin = clean (x->getStringAttribute ("plugin"), 24); o.name = cleanName (x->getStringAttribute ("name")); o.by = cleanBy (x->getStringAttribute ("by")); if (o.name.isEmpty()) o.name = cleanName (f.getFileNameWithoutExtension().upToFirstOccurrenceOf (tail(), false, true)); if (o.name.isEmpty()) o.name = "NO NAME";
        if (o.plugin != plugin.toUpperCase()) { o.check = o.plugin.isEmpty() ? Check::broken : Check::otherPlugin; return o; } if (x->getIntAttribute ("format", 1) > 1) { o.check = Check::tooNew; return o; }
        o.check = Check::fine; o.xml = std::move (x); return o;
    }
    /** Der Klang von jetzt als Datei-Inhalt. */
    std::unique_ptr<juce::XmlElement> capture (const juce::String& n, const juce::String& m) const
    {
        auto x = std::make_unique<juce::XmlElement> ("COPYCOWPRESET"); x->setAttribute ("format", 1); x->setAttribute ("plugin", plugin); x->setAttribute ("version", version()); x->setAttribute ("name", n); x->setAttribute ("by", m);
        for (auto* q : processor->getParameters()) if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (q); p != nullptr && ! untouched.contains (p->paramID)) { auto* e = x->createNewChildElement ("P"); e->setAttribute ("id", p->paramID); e->setAttribute ("v", juce::String (p->convertFrom0to1 (p->getValue()), 7)); }
        auto* extra = x->createNewChildElement ("X"); if (write) write (*extra); return x;
    }

private:
    struct Thrown { juce::File file; juce::String text; };
    juce::AudioProcessor* processor = nullptr; juce::String plugin; juce::StringArray untouched; Named named; Write write; Read read; std::vector<Entry> list; std::vector<Thrown> thrown; int cut = 0;
    static juce::String version()
    {
       #ifdef JucePlugin_VersionString
        return JucePlugin_VersionString;
       #else
        return "1";
       #endif
    }

    /** Vor dem Lesen: keine Sonderkonstrukte und keine tiefe Schachtelung, daran koennte sich der XML-Leser verschlucken. */
    static bool harmless (const char* d, int n)
    {
        int depth = 0; for (int i = 0; i < n; ++i)
        {
            if (d[i] == 0) return false; if (d[i] != '<') continue; if (++i >= n || d[i] == '!') return false; const bool closes = d[i] == '/', head = d[i] == '?'; char quote = 0;
            for (; i < n && (quote || d[i] != '>'); ++i) { if (d[i] == 0) return false; if (quote) { if (d[i] == quote) quote = 0; } else if (d[i] == '"' || d[i] == '\'') quote = d[i]; else if (d[i] == '<') return false; }
            if (i >= n) return false; if (head) continue; if (closes) { if (--depth < 0) return false; } else if (d[i - 1] != '/' && ++depth > 24) return false;
        }
        return depth == 0;
    }
    /** Gleicher Klang? Name und Version zaehlen nicht. */
    static bool same (const juce::XmlElement& a, const juce::XmlElement& b)
    {
        auto x = a, y = b; for (auto* e : { &x, &y }) { e->removeAttribute ("name"); e->removeAttribute ("version"); } return x.isEquivalentTo (&y, true);
    }
    static juce::String fileName (const juce::String& n)
    {
        juce::String s; for (auto p = n.getCharPointer(); ! p.isEmpty();) { const auto c = p.getAndAdvance(); if (c == ' ' || c == '-' || c == '_' || (c < 128 ? juce::CharacterFunctions::isLetterOrDigit (c) : allowed (c))) s << juce::String::charToString (c); } s = s.trim();
        static const juce::StringArray taken { "CON", "PRN", "AUX", "NUL" }; const bool port = s.length() == 4 && (s.startsWith ("COM") || s.startsWith ("LPT")); return s.isEmpty() ? juce::String ("PRESET") : taken.contains (s) || port ? s + "_" : s;   // die Namen sind bei Windows vergeben
    }
    juce::String tail() const { return " - " + plugin; }
    juce::File freeFile (const juce::File& in, const juce::String& n) const { const auto s = fileName (n) + tail(); auto f = in.getChildFile (s + ".moo"); for (int k = 2; f.exists(); ++k) f = in.getChildFile (s + "_" + juce::String (k) + ".moo"); return f; }
    bool putNew (const juce::String& n, const juce::XmlElement& x) const { if (put (freeFile (folder, n), x)) return true; for (auto& s : spare) if (put (freeFile (s, n), x)) return true; return false; }
    static bool put (const juce::File& f, const juce::XmlElement& x) { return f.getParentDirectory().createDirectory() && f.replaceWithText (x.toString(), false, false, "\n"); }

    void apply (const Opened& o)
    {
        std::map<juce::String, double> v; for (auto* e : o.xml->getChildWithTagNameIterator ("P")) { const auto x = e->getStringAttribute ("v").trim(); const double d = x.getDoubleValue(); if (x.containsAnyOf ("0123456789") && std::isfinite (d)) v[e->getStringAttribute ("id")] = d; }
        for (auto* q : processor->getParameters()) if (auto* p = dynamic_cast<juce::RangedAudioParameter*> (q); p != nullptr && ! untouched.contains (p->paramID))
        {
            const auto f = v.find (p->paramID); const auto& r = p->getNormalisableRange(); const float to = f == v.end() ? p->getDefaultValue() : juce::jlimit (0.0f, 1.0f, p->convertTo0to1 ((float) juce::jlimit ((double) r.start, (double) r.end, f->second)));
            if (std::abs (p->getValue() - to) > 1.0e-6f) { p->beginChangeGesture(); p->setValueNotifyingHost (to); p->endChangeGesture(); }
        }
        const juce::XmlElement none ("X"); auto* extra = o.xml->getChildByName ("X"); if (read) read (extra != nullptr ? *extra : none);
        active = true; name = o.name; by = o.by; if (named) named (o.name);
    }
};

//==============================================================================
// Liegt ueber dem Display: Knoepfe SAVE, FOLDER, DELETE, die Namen unter USER, das Formular, die Frage vor DELETE und DROP IT. Laesst alles andere durch
class UserPresetsUi : public juce::Component, public juce::TooltipClient, private juce::TextEditor::Listener, private juce::Timer
{
public:
    UserPresetsUi (UserPresets& s, juce::Typeface::Ptr pixelFace) : store (s), face (std::move (pixelFace))
    {
        for (auto* t : { &nameBox, &byBox })
        {
            addChildComponent (*t); t->addListener (this); t->setFont (font (28)); t->setIndents (10, 3); t->setSelectAllWhenFocused (true); t->setWantsKeyboardFocus (true); t->setPopupMenuEnabled (false);
        }
        coloured(); nameBox.setInputFilter (new Filter (UserPresets::maxName), true); byBox.setInputFilter (new Filter (UserPresets::maxBy), true); nameBox.setTitle ("Name"); byBox.setTitle ("Made by"); nameBox.setTooltip ("The name of your preset."); byBox.setTooltip ("Your name. Friends see it next to the preset."); setWantsKeyboardFocus (true); setMouseClickGrabsKeyboardFocus (false);
    }
    ~UserPresetsUi() override { stopTimer(); }

    // Einstellen, in Pixeln des Displays:
    juce::Rectangle<float> list { 122, 38, 1066, 250 };                       // hier stehen die Namen, rechts von den Gruppen
    float barRight = 1106, barY = 8, barH = 26;                               // rechte Kante von DELETE, daneben bleibt Platz fuer CLOSE. Die Knoepfe reichen 248 nach links, PAGE bis 398
    int columns = 4;
    // Farben, ab Fassung 6 je Plugin einstellbar. Danach coloured() aufrufen
    juce::Colour dark { 0xff08061a }, night { 0xff201648 }, plum { 0xff33205f }, purple { 0xff5b2f9c }, violet { 0xff7a5cff }, mint { 0xff7dffe6 }, pink { 0xffff3d8b }, rose { 0xffff6ba6 }, yellow { 0xffffe45c }, pale { 0xffb3a6ea };
    void coloured()
    {
        for (auto* t : { &nameBox, &byBox })
        {
            t->setColour (juce::TextEditor::backgroundColourId, night); t->setColour (juce::TextEditor::textColourId, yellow); t->setColour (juce::TextEditor::outlineColourId, violet); t->setColour (juce::TextEditor::focusedOutlineColourId, mint);
            t->setColour (juce::TextEditor::highlightColourId, purple); t->setColour (juce::TextEditor::highlightedTextColourId, juce::Colours::white); t->setColour (juce::CaretComponent::caretColourId, mint);
        }
    }
    // Ab Fassung 7: Ist list schmaler als 540, rueckt alles enger zusammen und PAGE steht unten in der Liste (RUMP-SHOT, drei Displays nebeneinander).
    // Liegt der Baustein ueber mehreren Displays, sagen diese beiden, in welchem DROP IT und die Meldungen stehen. Leer: ueberall
    juce::Rectangle<float> dropArea, noteArea;
    std::function<bool()> isDirty;                                            // hat das Preset einen Stern?
    std::function<void()> openUser;                                           // Preset-Liste mit der Gruppe USER oeffnen
    std::function<void()> changed;                                            // etwas ist passiert: neu zeichnen und history.poke()
    /** Beim Zeichnen des Displays aufrufen: ist die Preset-Liste offen, ist USER gewaehlt? */
    void show (bool browserOpen, bool userGroup)
    {
        const auto now = juce::Time::getMillisecondCounter(); if (browserOpen && (! open || (userGroup && now - readAt > 1500))) { const auto had = store.entries().size(); store.refresh(); readAt = now; if (had != store.entries().size()) { page = juce::jlimit (0, pages() - 1, page); repaint(); } }   // auch, was von Hand in den Ordner kam
        if (! browserOpen && open) closeForm(); if (ask.isNotEmpty() && (! browserOpen || group != userGroup || ! own() || store.name != ask)) { ask.clear(); repaint(); }   // anderes Preset oder Liste zu: Frage weg
        if (open != browserOpen || group != userGroup) { if (group != userGroup) { closeForm(); page = 0; if (const int i = store.current(); userGroup && i >= 0) page = i / perPage(); } open = browserOpen; group = userGroup; repaint(); }
    }
    bool formOpen() const { return form; }
    bool asking() const { return ask.isNotEmpty(); }
    void say (const juce::String& t) { note = t; noteUntil = juce::Time::getMillisecondCounter() + 3200; startTimer (100); repaint(); }

    //==============================================================================
    // Datei ueber dem Plugin, kommt von PresetDrop
    static bool wants (const juce::StringArray& f) { for (auto& x : f) if (x.endsWithIgnoreCase (".moo")) return true; return false; }
    void hover (const juce::StringArray& f)
    {
        juce::StringArray m; for (auto& x : f) if (x.endsWithIgnoreCase (".moo")) m.add (x); drop = {}; drop.on = true; toFront (false);
        if (m.size() > 1) drop.name = juce::String (m.size()) + " PRESETS"; else if (const juce::File one (m[0]); one.existsAsFile()) { const auto o = store.open (one); drop.bad = o.check != UserPresets::Check::fine; drop.name = drop.bad ? trouble (o) : o.name; drop.by = drop.bad ? juce::String() : o.by; } repaint();
    }
    void hoverEnd() { drop = {}; repaint(); }
    void dropped (const juce::StringArray& f)
    {
        hoverEnd(); closeForm(); ask.clear(); juce::Array<juce::File> m; for (auto& x : f) if (x.endsWithIgnoreCase (".moo") && m.size() < 500) m.add (juce::File (x)); int got = 0; juce::String bad, by;
        for (auto& x : m) { const auto o = store.receive (x, got == 0); if (o.check == UserPresets::Check::fine) { if (got++ == 0) by = o.by; } else bad = trouble (o); }
        if (got > 0) { if (openUser) openUser(); page = juce::jmax (0, store.current()) / perPage(); if (changed) changed(); }
        say (got == 0 ? bad : got > 1 ? "GOT " + juce::String (got) + " PRESETS" + (got < m.size() ? ", " + juce::String (m.size() - got) + " DID NOT FIT" : juce::String()) : bad.isNotEmpty() ? "GOT ONE. " + bad : "GOT IT. THANKS" + (by.isEmpty() ? juce::String() : " " + by));
    }

    //==============================================================================
    void openForm()
    {
        ask.clear(); form = true; nameBox.setText (store.active ? store.name : juce::String(), false); byBox.setText (store.madeBy(), false); layout(); nameBox.setVisible (true); byBox.setVisible (true); if (isShowing()) nameBox.grabKeyboardFocus(); repaint();
    }
    void closeForm()   // danach gehoeren die Tasten wieder der DAW
    {
        if (! form) return; form = false; const bool had = nameBox.hasKeyboardFocus (true) || byBox.hasKeyboardFocus (true); nameBox.setVisible (false); byBox.setVisible (false); if (had) { giveAwayKeyboardFocus(); juce::Component::unfocusAllComponents(); } repaint();
    }
    void confirm()
    {
        const auto n = UserPresets::cleanName (nameBox.getText()); if (n.isEmpty()) { say ("GIVE IT A NAME"); nameBox.grabKeyboardFocus(); return; }
        const bool was = store.find (n) >= 0; if (! store.saveAs (n, byBox.getText())) { say ("COULD NOT SAVE. NO FOLDER LETS ME WRITE"); return; } closeForm(); if (openUser) openUser(); page = juce::jmax (0, store.current()) / perPage(); if (changed) changed(); say (was ? "REPLACED" : "SAVED");
    }
    juce::TextEditor nameBox, byBox;

    //==============================================================================
    enum { none, del, fol, sav, ok, no, yes, keep, back, next, item = 100 };
    int at (juce::Point<float> p) const
    {
        if (form) return okBox().contains (p) ? ok : noBox().contains (p) ? no : none; if (! open) return none;
        for (int k : { sav, fol, del }) if (button (k).expanded (3, 4).contains (p)) return k;
        if (asking()) return yesBox().contains (p) ? yes : keepBox().contains (p) ? keep : none; if (! group) return none;
        if (pages() > 1) { if (pager (0).contains (p)) return back; if (pager (1).contains (p)) return next; }
        if (list.contains (p)) { const int c = (int) ((p.x - list.getX()) / (list.getWidth() / (float) columns)), r = (int) ((p.y - list.getY()) / row), i = page * perPage() + r * columns + c; if (c < columns && r < rows() && i < (int) store.entries().size()) return item + i; } return none;
    }
    void press (int k)
    {
        if (k == del && ! own()) { say (store.current() >= 0 ? "SAVE YOUR CHANGES FIRST" : "PICK ONE OF YOUR OWN PRESETS FIRST"); return; }
        if (k == yes && (! asking() || ! own() || store.name != ask)) k = keep; if (k != none && k != del) ask.clear();
        if (k == sav) openForm(); else if (k == ok) confirm(); else if (k == no) closeForm(); else if (k == back) page = (page + pages() - 1) % pages(); else if (k == next) page = (page + 1) % pages();
        else if (k == del) ask = asking() ? juce::String() : store.name;   // erst fragen, DELETE noch einmal nimmt die Frage zurueck
        else if (k == yes) { const auto n = store.name; if (store.remove()) { if (changed) changed(); page = juce::jlimit (0, pages() - 1, page); say (n + " IS GONE. UNDO BRINGS IT BACK"); } else say ("COULD NOT DELETE"); }
        else if (k == fol) { const auto f = store.place(); if (f == juce::File()) say ("COULD NOT OPEN THE FOLDER"); else { say ("SEND .moo FILES TO FRIENDS, OR PUT THEIRS IN HERE"); if (reveal) { if (f.isDirectory()) f.startAsProcess(); else f.revealToUser(); } } }
        else if (k >= item) { if (store.loadEntry (k - item)) { if (changed) changed(); } else say ("THIS FILE IS BROKEN"); }
        repaint();
    }
    bool reveal = true;                                                       // die Tests schalten das Fenster ab

    //==============================================================================
    bool hitTest (int x, int y) override { const juce::Point<float> p ((float) x, (float) y); return drop.on || form || (open && (at (p) != none || ((group || asking()) && list.contains (p)))); }
    void mouseMove (const juce::MouseEvent& e) override { if (const int k = at (e.position); k != hot) { hot = k; setMouseCursor (k && (own() || k != del) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); repaint(); } }
    void mouseExit (const juce::MouseEvent&) override { hot = none; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override { press (at (e.position)); }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& d) override { const auto now = juce::Time::getMillisecondCounter(); if (open && group && ! form && ! asking() && pages() > 1 && std::abs (d.deltaY) > 0.02f && now - wheelAt > 250) { wheelAt = now; press (d.deltaY < 0 ? next : back); } }
    bool keyPressed (const juce::KeyPress& k) override { if (! form) return false; if (k == juce::KeyPress::escapeKey) closeForm(); else if (k == juce::KeyPress::returnKey) confirm(); return true; }   // beim Tippen geht nichts an die DAW
    juce::String getTooltip() override
    {
        const int k = at (getMouseXYRelative().toFloat()); return k == del ? (own() ? "Throws your preset away. It asks first." : "Only works on your own presets, right after SAVE or when you picked one under USER.") : k == yes ? "The sound stays, and UNDO brings the preset back." : k == fol ? "Opens the folder with your presets. Send them to friends, or put theirs in there." : k == sav ? "Keeps this sound under your own name." : k == back || k == next ? "More of your presets." : k >= item ? "Click a preset to load it." : juce::String();
    }
    void resized() override { layout(); }
    void paint (juce::Graphics& g) override
    {
        const auto all = getLocalBounds().toFloat().reduced (3);
        if (open)
        {
            for (int k : { sav, fol, del })
            {
                const bool off = k == del && ! own(); const auto r = button (k); if (off) g.beginTransparencyLayer (0.38f);   // geht nur mit eigenen Presets, der Platz bleibt aber
                key (g, r, k == del ? "DELETE" : k == fol ? "FOLDER" : "SAVE", hot == k && ! off, k == sav && (isDirty && isDirty()), k == del, 21, k == fol ? -10.0f : 0.0f);
                if (k == fol) { const float x = r.getRight() - 24, y = r.getCentreY() - 6; g.setColour (mint); juce::Path a; a.startNewSubPath (x, y + 12); a.lineTo (x + 12, y); a.startNewSubPath (x + 3, y); a.lineTo (x + 12, y); a.lineTo (x + 12, y + 9); g.strokePath (a, juce::PathStrokeType (2.4f, juce::PathStrokeType::mitered, juce::PathStrokeType::square)); }
                if (off) g.endTransparencyLayer();
            }
            if (form || asking()) { g.setColour (dark); g.fillRect (list); } if (form) paintForm (g); else if (asking()) paintAsk (g); else if (group) paintList (g);
        }
        if (drop.on)
        {
            const auto in = dropArea.isEmpty() ? all : dropArea; auto fit = [&] (const juce::String& t, float px) { return px * juce::jmin (1.0f, (in.getWidth() - 24) / juce::jmax (1.0f, widthOf (t, px))); };
            g.setColour (dark.withAlpha (0.94f)); g.fillRect (in); juce::Path b, d; b.addRectangle (in.reduced (3)); const float dash[] = { 14, 9 }; juce::PathStrokeType (3).createDashedStroke (d, b, dash, 2); g.setColour (drop.bad ? pink : mint); g.fillPath (d);
            const float y = in.getCentreY(); if (drop.bad) text (g, drop.name, in.getCentreX(), y + 12, rose, fit (drop.name, 40), 1); else { text (g, "DROP IT", in.getCentreX(), y - 32, mint, 40, 1); text (g, drop.name, in.getCentreX(), y + 14, yellow, fit (drop.name, 40), 1); if (drop.by.isNotEmpty()) text (g, "BY " + drop.by, in.getCentreX(), y + 50, pale, 26, 1); } lines (g, in);
        }
        else if (juce::Time::getMillisecondCounter() < noteUntil)
        {
            const auto in = noteArea.isEmpty() ? all : noteArea; const float px = 24 * juce::jmin (1.0f, (in.getWidth() - 34) / juce::jmax (1.0f, widthOf (note, 24))), w = widthOf (note, px) + 26; const juce::Rectangle<float> r (in.getRight() - w - 8, in.getBottom() - 38, w, 30); g.setColour (dark); g.fillRect (r); g.setColour (violet); g.drawRect (r, 1.5f); text (g, note, r.getX() + 13, r.getCentreY() + px * 0.3f, yellow, px);
        }
    }

private:
    struct Filter : juce::TextEditor::InputFilter
    {
        explicit Filter (int n) : most (n) {}
        juce::String filterNewText (juce::TextEditor& t, const juce::String& in) override { juce::String s; for (auto p = in.getCharPointer(); ! p.isEmpty();) { const auto c = p.getAndAdvance(); if (UserPresets::allowed (c)) s << juce::String::charToString (c); } return s.toUpperCase().substring (0, juce::jmax (0, most - t.getTotalNumChars() + t.getHighlightedRegion().getLength())); }
        int most;
    };
    juce::Font font (float px) const { return juce::Font (juce::FontOptions (face)).withPointHeight (px); }
    float widthOf (const juce::String& t, float px) const { return juce::GlyphArrangement::getStringWidth (font (px), t); }
    void text (juce::Graphics& g, const juce::String& t, float x, float baseline, juce::Colour c, float px, int align = 0) const { const float w = align ? widthOf (t, px) : 0; g.setFont (font (px)); g.setColour (c); g.drawSingleLineText (t, juce::roundToInt (align == 1 ? x - w * 0.5f : align == 2 ? x - w : x), juce::roundToInt (baseline)); }
    static void lines (juce::Graphics& g, juce::Rectangle<float> r) { g.setColour (juce::Colours::black.withAlpha (0.2f)); for (float y = r.getY(); y < r.getBottom(); y += 3) g.fillRect (r.getX(), y, r.getWidth(), 1.0f); }

    static constexpr float row = 24; bool narrow() const { return list.getWidth() < 540; } int rows() const { const int n = juce::jmax (1, (int) (list.getHeight() / row)); return narrow() && n > 2 && (int) store.entries().size() > n * columns ? n - 1 : n; } int perPage() const { return rows() * columns; } int pages() const { return juce::jmax (1, ((int) store.entries().size() + perPage() - 1) / perPage()); }
    bool own() const { return store.current() >= 0 && ! (isDirty && isDirty()); }
    juce::Rectangle<float> button (int k) const { const float w = k == sav ? 62.0f : k == fol ? 100.0f : 78.0f, x = k == del ? barRight : k == fol ? barRight - 86 : barRight - 194; return { x - w, barY, w, barH }; }   // feste Plaetze
    juce::Rectangle<float> pager (int k) const { if (narrow()) return { list.getCentreX() + (k ? 48.0f : -74.0f), list.getBottom() - row, 26, row }; return { barRight - (k ? 294.0f : 398.0f), barY, 26, barH }; }
    juce::Rectangle<float> yesBox() const { const float a = widthOf ("DELETE", 26) + 34, b = widthOf ("KEEP IT", 26) + 34; return { list.getCentreX() - (a + b + 14) * 0.5f, list.getCentreY() + 14, a, 40 }; } juce::Rectangle<float> keepBox() const { return yesBox().withX (yesBox().getRight() + 14).withWidth (widthOf ("KEEP IT", 26) + 34); }
    juce::Rectangle<float> nameArea() const { if (narrow()) return { list.getX() + 82, list.getCentreY() - 86, list.getWidth() - 88, 40 }; return { list.getCentreX() - 180, list.getCentreY() - 86, 430, 40 }; }
    juce::Rectangle<float> okBox() const { return nameArea().translated (0, 104).withWidth (widthOf ("REPLACE", 26) + 34); } juce::Rectangle<float> noBox() const { return okBox().withX (okBox().getRight() + 14).withWidth (widthOf ("CANCEL", 26) + 34); }
    void layout() { for (auto* t : { &nameBox, &byBox }) t->applyFontToAllText (font (narrow() ? 24.0f : 28.0f)); nameBox.setBounds (nameArea().toNearestInt()); byBox.setBounds (nameArea().translated (0, 52).toNearestInt()); }
    static juce::String trouble (const UserPresets::Opened& o) { return o.check == UserPresets::Check::otherPlugin ? "THIS ONE IS FOR " + o.plugin : o.check == UserPresets::Check::tooBig ? "THIS FILE IS TOO BIG" : o.check == UserPresets::Check::tooNew ? "THIS ONE NEEDS A NEWER VERSION" : o.check == UserPresets::Check::noAccess ? "COULD NOT KEEP IT. NO FOLDER LETS ME WRITE" : "THIS FILE IS BROKEN"; }

    void key (juce::Graphics& g, juce::Rectangle<float> r, const juce::String& t, bool over, bool bright, bool red, float px = 21, float dx = 0) const
    {
        g.setColour (bright ? (over ? juce::Colours::white : mint) : over ? purple : plum); g.fillRect (r); g.setColour (bright ? mint : violet); g.drawRect (r, 1.0f); text (g, t, r.getCentreX() + dx, r.getCentreY() + px * 0.29f, bright ? dark : red ? rose : mint, px, 1);
    }
    void paintList (juce::Graphics& g) const
    {
        const auto& e = store.entries(); const int me = store.current(); const float w = list.getWidth() / (float) columns; if (pages() > 1) { text (g, "<", pager (0).getCentreX(), pager (0).getBottom() - 6, mint, 24, 1); text (g, ">", pager (1).getCentreX(), pager (0).getBottom() - 6, mint, 24, 1); text (g, "PAGE " + juce::String (page + 1) + "/" + juce::String (pages()), (pager (0).getRight() + pager (1).getX()) * 0.5f, pager (0).getBottom() - 6, pale, 19, 1); }
        if (e.empty()) { text (g, "NOTHING HERE YET", list.getCentreX(), list.getCentreY() - 14, yellow, 30, 1); if (narrow()) { const char* const t[] = { "SAVE KEEPS YOUR SOUND.", "FRIENDS' PRESETS: DROP THE", ".MOO FILE ANYWHERE ON THE PLUGIN" }; for (int i = 0; i < 3; ++i) text (g, t[i], list.getCentreX(), list.getCentreY() + 14 + 22 * (float) i, pale, 21, 1); } else text (g, "SAVE KEEPS YOUR SOUND.  FRIENDS' PRESETS: DROP THE .MOO FILE ANYWHERE ON THE PLUGIN", list.getCentreX(), list.getCentreY() + 20, pale, 21, 1); }
        for (int k = 0; k < perPage(); ++k)
        {
            const int i = page * perPage() + k; if (i >= (int) e.size()) break; const juce::Rectangle<float> r (list.getX() + (float) (k % columns) * w, list.getY() + (float) (k / columns) * row, w - 5, row - 2); const bool on = i == me; if (on || hot == item + i) { g.setColour (on ? pink : night); g.fillRect (r); }
            const auto& q = e[(size_t) i]; text (g, q.name, r.getX() + 6, r.getBottom() - 6, on ? dark : mint, 20); if (widthOf (q.name, 20) + widthOf (q.by, 17) + 20 < r.getWidth()) text (g, q.by, r.getRight() - 6, r.getBottom() - 6, on ? dark : pale, 17, 2);
        }
        lines (g, list);
    }
    void paintForm (juce::Graphics& g) const
    {
        const auto a = nameArea(); const float px = narrow() ? 22.0f : 26.0f, x = a.getX() - (narrow() ? 10.0f : 16.0f); text (g, "NAME", x, a.getBottom() - 11, rose, px, 2); text (g, "MADE BY", x, a.getBottom() + 41, rose, px, 2);
        key (g, okBox(), store.find (UserPresets::cleanName (nameBox.getText())) >= 0 ? "REPLACE" : "SAVE", hot == ok, true, false, 26); key (g, noBox(), "CANCEL", hot == no, false, false, 26);
    }
    void paintAsk (juce::Graphics& g) const
    {
        text (g, "REALLY DELETE THIS ONE?", list.getCentreX(), list.getCentreY() - 58, rose, 30, 1); text (g, ask, list.getCentreX(), list.getCentreY() - 16, yellow, 36, 1);
        key (g, yesBox(), "DELETE", hot == yes, false, true, 26); key (g, keepBox(), "KEEP IT", hot == keep, true, false, 26); lines (g, list);
    }
    void textEditorTextChanged (juce::TextEditor&) override { repaint(); }
    void textEditorReturnKeyPressed (juce::TextEditor&) override { confirm(); }
    void textEditorEscapeKeyPressed (juce::TextEditor&) override { closeForm(); }
    void timerCallback() override { if (juce::Time::getMillisecondCounter() >= noteUntil) { stopTimer(); repaint(); } }

    UserPresets& store; juce::Typeface::Ptr face; bool open = false, group = false, form = false; int hot = none, page = 0; juce::uint32 noteUntil = 0, wheelAt = 0, readAt = 0; juce::String note, ask;
    struct { bool on = false, bad = false; juce::String name, by; } drop;
};

//==============================================================================
// Der Editor erbt davon, dann nimmt das ganze Fenster .moo-Dateien an
struct PresetDrop : juce::FileDragAndDropTarget
{
    UserPresetsUi* dropTo = nullptr;
    bool isInterestedInFileDrag (const juce::StringArray& f) override { return dropTo != nullptr && UserPresetsUi::wants (f); }
    void fileDragEnter (const juce::StringArray& f, int, int) override { if (dropTo) dropTo->hover (f); }
    void fileDragExit (const juce::StringArray&) override { if (dropTo) dropTo->hoverEnd(); }
    void filesDropped (const juce::StringArray& f, int, int) override { if (dropTo) dropTo->dropped (f); }
};
}
