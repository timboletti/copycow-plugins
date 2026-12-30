/*  COPYCOW Update-Lampe, Fassung 3 (30.12.2026). Fuer alle Plugins dieselbe Datei, bitte nicht je Plugin aendern.

    Schaut hoechstens einmal am Tag auf der Homepage nach, ob es eine neuere Version gibt.
    Die Lampe sitzt immer links neben der COPYCOW-Plakette: dunkel, wenn alles aktuell ist, sonst rot leuchtend.
    Leuchtet sie, zeigt ein Klick die Neuerungen im Display.
    Laedt und installiert nichts selbst. DOWNLOAD oeffnet nur die Seite des Plugins im Browser.
    Der Audio-Teil des Plugins kommt hier nicht vor. Braucht JUCE 8 oder neuer.

    Einbau im Editor, ganz am Ende des Konstruktors:
        updates.attach (content, badge, displayBounds, vt323Typeface, "pump-house", "PUMP-HOUSE", JucePlugin_VersionString);
    Als LETZTES Member der Editor-Klasse, damit es zuerst abgebaut wird:
        copycow::UpdateLamp updates;
    content = Component, in dem Plakette und Display liegen. badge = Component der Plakette mit dem Versions-Hinweis.
    Mit Platine unter der Plakette (hood.h) danach noch: updates.useHood (hood);  Dann oeffnet nur noch die Lampe die Neuerungen,
    der Rechtsklick auf die Platine zeigt weiter den Schalter fuers Nachschauen.
    In Testprogrammen COPYCOW_UPDATES_OFF=1 setzen, dann geht nichts ins Internet.                                    */
#pragma once
#include <juce_gui_basics/juce_gui_basics.h>

namespace copycow
{
#ifndef COPYCOW_UPDATES_URL
 #define COPYCOW_UPDATES_URL "https://timboletti.github.io/copycow-plugins/"      // hier liegen updates.json und <plugin>.html
#endif

class UpdateLamp : private juce::Thread, private juce::AsyncUpdater, private juce::MouseListener
{
public:
    struct Line { juce::String kind, text; };

    UpdateLamp() : Thread ("COPYCOW updates"), lamp (*this), panel (*this) {}
    ~UpdateLamp() override
    {
        if (badge != nullptr) badge->removeMouseListener (this);
        if (hood != nullptr) hood->removeMouseListener (this);
        signalThreadShouldExit();
        { const juce::ScopedLock l (lock); if (stream != nullptr) stream->cancel(); }
        stopThread (6000); cancelPendingUpdate();
    }

    void attach (juce::Component& parent, juce::Component& badgeComponent, juce::Rectangle<int> display, juce::Typeface::Ptr pixelFont,
                 const juce::String& folderName, const juce::String& shownName, const juce::String& currentVersion)
    {
        badge = &badgeComponent; face = pixelFont; slug = folderName; name = shownName; version = currentVersion;
        badge->addMouseListener (this, false);
        parent.addAndMakeVisible (lamp); parent.addChildComponent (panel);
        setLayout (badgeComponent.getBounds(), display);
        if (auto* c = dynamic_cast<juce::SettableTooltipClient*> (badge.getComponent())) c->setTooltip (name + " " + version);
       #if ! COPYCOW_UPDATES_OFF
        readCache();
        if (isEnabled() && isDue()) startThread (juce::Thread::Priority::background);
       #endif
    }

    /** Nur noetig, wenn Plakette oder Display spaeter woanders liegen. */
    void setLayout (juce::Rectangle<int> plate, juce::Rectangle<int> display)
    {
        const auto h = (float) plate.getHeight();
        lamp.setBounds (juce::Rectangle<float> (h * 0.84f, h * 0.84f).withCentre ({ (float) plate.getX() - h * 0.41f, (float) plate.getCentreY() }).toNearestInt());
        panel.setBounds (display);
    }

    /** Die Plakette gehoert jetzt der Platine: Linksklick tut hier nichts mehr, Rechtsklick geht auf beiden. */
    void useHood (juce::Component& board) { hood = &board; board.addMouseListener (this, false); }

    bool hasUpdate() const noexcept        { return latest.isNotEmpty(); }
    juce::String latestVersion() const     { return latest; }
    void showPanel (bool b)                { panel.setVisible (b && hasUpdate()); if (panel.isVisible()) panel.toFront (false); }
    bool isPanelShowing() const            { return panel.isVisible(); }
    void later()                           { settings ("later-" + slug, latest); latest = {}; showPanel (false); refresh(); }

    /** 1.10.0 ist neuer als 1.9.0. */
    static bool isNewer (const juce::String& a, const juce::String& b)
    {
        auto x = juce::StringArray::fromTokens (a, ".", ""), y = juce::StringArray::fromTokens (b, ".", "");
        for (int i = 0; i < 3; ++i) if (const auto d = x[i].getIntValue() - y[i].getIntValue(); d != 0) return d > 0;
        return false;
    }

    /** Wertet updates.json aus. Bei Unsinn oder Muell bleibt die Lampe einfach aus. */
    void read (const juce::String& json)
    {
        latest = {}; lines.clear();
        const auto entry = juce::JSON::parse (json).getProperty ("plugins", {}).getProperty (juce::Identifier (slug), {});
        const auto v = entry.getProperty ("version", {}).toString();
        const auto later = settings ("later-" + slug);
        if (v.isNotEmpty() && v.length() < 16 && v.containsOnly ("0123456789.") && isNewer (v, version) && (later.isEmpty() || isNewer (v, later)))
        {
            latest = v;
            if (auto* all = entry.getProperty ("changes", {}).getArray())
                for (auto* kind : { "new", "fixed", "changed" })             // alle verpassten Versionen, das Wichtigste zuerst
                    for (auto& c : *all)
                        if (isNewer (c.getProperty ("version", {}).toString(), version) && ! isNewer (c.getProperty ("version", {}).toString(), v))
                            if (auto* texts = c.getProperty (juce::Identifier (kind), {}).getArray())
                                for (auto& t : *texts)
                                    if (lines.size() < 40) lines.add ({ juce::String (kind).toUpperCase(), t.toString().substring (0, 300) });
        }
        refresh();
    }

private:
    //==============================================================================
    static juce::File folder()
    {
        auto f = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory);
       #if JUCE_MAC
        f = f.getChildFile ("Application Support");
       #endif
        return f.getChildFile ("COPYCOW");
    }
    static juce::File cacheFile()   { return folder().getChildFile ("updates.json"); }        // gemeinsam, damit nicht jedes Plugin einzeln fragt
    static juce::File triedFile()   { return folder().getChildFile ("updates-tried"); }
    static juce::File testFile()    { return folder().getChildFile ("updates-test.json"); }   // liegt die da, zaehlt nur sie. Zum Ausprobieren
    static juce::String settings (const juce::String& key)             { auto f = folder().getChildFile (key + ".txt"); return f.existsAsFile() ? f.loadFileAsString().trim() : juce::String(); }
    static void settings (const juce::String& key, const juce::String& v) { folder().createDirectory(); folder().getChildFile (key + ".txt").replaceWithText (v); }
    static bool isEnabled()                                            { return settings ("updates-off") != "1"; }

    static bool isDue()
    {
        if (testFile().existsAsFile()) return false;
        const auto now = juce::Time::getCurrentTime();
        auto older = [now] (const juce::File& f, double hours) { return ! f.existsAsFile() || std::abs ((now - f.getLastModificationTime()).inHours()) >= hours; };
        return older (cacheFile(), 24.0) && older (triedFile(), 1.0);         // ohne Internet fruehestens nach einer Stunde wieder
    }

    void readCache() { const auto t = testFile(); read ((t.existsAsFile() ? t : cacheFile()).loadFileAsString()); }

    void run() override
    {
        folder().createDirectory(); triedFile().replaceWithText ({});
        {
            const juce::ScopedLock l (lock);
            if (threadShouldExit()) return;
            stream = std::make_unique<juce::WebInputStream> (juce::URL (COPYCOW_UPDATES_URL "updates.json"), false);
            stream->withConnectionTimeout (4000);
        }
        juce::String text;
        if (stream->connect (nullptr) && stream->getStatusCode() == 200 && ! threadShouldExit())
        {
            juce::MemoryOutputStream out;
            char part[8192];
            while (! threadShouldExit() && out.getDataSize() < 1000000) { const auto got = stream->read (part, (int) sizeof (part)); if (got <= 0) break; out.write (part, (size_t) got); }
            text = out.toUTF8();
        }
        if (! threadShouldExit() && juce::JSON::parse (text).getProperty ("plugins", {}).isObject())
        {
            cacheFile().replaceWithText (text);                               // schreibt erst daneben, dann tauschen
            triggerAsyncUpdate();
        }
        const juce::ScopedLock l (lock); stream = nullptr;
    }
    void handleAsyncUpdate() override { if (! panel.isVisible()) readCache(); }

    void refresh()
    {
        const auto text = name + " " + version + (hasUpdate() ? " - " + latest + " is out" : juce::String());
        if (auto* c = dynamic_cast<juce::SettableTooltipClient*> (badge.getComponent())) c->setTooltip (text);
        lamp.setTooltip (text); lamp.setTitle (text); lamp.setMouseCursor (hasUpdate() ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); lamp.repaint(); panel.repaint();
    }

    void openPage (const char* anchor) { juce::URL (COPYCOW_UPDATES_URL + slug + ".html" + anchor).launchInDefaultBrowser(); }

    /** Klick auf die Plakette: links wie die Lampe, rechts der Schalter fuers Nachschauen. */
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (! e.mouseWasClicked()) return;
        if (! e.mods.isPopupMenu()) { if (hood == nullptr) showPanel (! panel.isVisible()); return; }
        juce::PopupMenu m; m.addItem (1, "Look for updates once a day", true, isEnabled());
        m.showMenuAsync (juce::PopupMenu::Options().withTargetComponent (badge.getComponent()), [safe = juce::Component::SafePointer<juce::Component> (&lamp), this] (int r)
        {
            if (safe == nullptr || r != 1) return;
            const auto off = isEnabled(); settings ("updates-off", off ? "1" : "0");
            if (off) { latest = {}; showPanel (false); refresh(); }
            else     { readCache(); if (isDue() && ! isThreadRunning()) startThread (juce::Thread::Priority::background); }
        });
    }

    //==============================================================================
    struct Lamp : juce::Component, juce::SettableTooltipClient
    {
        Lamp (UpdateLamp& u) : owner (u) {}
        void mouseUp (const juce::MouseEvent& e) override { if (e.mouseWasClicked()) owner.showPanel (! owner.panel.isVisible()); }
        void paint (juce::Graphics& g) override
        {
            using namespace juce;
            const auto b = getLocalBounds().toFloat(); const auto c = b.getCentre(); const auto R = b.getWidth() * 0.5f, r = R * 0.43f; const auto on = owner.hasUpdate();
            auto disc = [&] (float rad, Point<float> m = {}) { return Rectangle<float> (rad * 2, rad * 2).withCentre (c + m); };
            if (on)
            {
                ColourGradient glow (Colour (0xb4ff3c1e), c, Colour (0x00ff3c1e), c.translated (R, 0), true); glow.addColour (0.42, Colour (0x96ff3c1e));
                g.setGradientFill (glow); g.fillEllipse (b);
            }
            g.setColour (Colours::black.withAlpha (0.35f)); g.fillEllipse (disc (r * 1.04f, { 0, r * 0.12f }));
            g.setGradientFill (ColourGradient (Colour (0xffb9aaa6), c.translated (-r * 0.6f, -r), Colour (0xff4a3a38), c.translated (r * 0.6f, r), false)); g.fillEllipse (disc (r));
            g.setColour (Colour (0xff3a0f0a)); g.fillEllipse (disc (r * 0.82f));
            ColourGradient red (Colour (on ? 0xffff6a4c : 0xff74201a), c.translated (-r * 0.2f, -r * 0.3f), Colour (on ? 0xffd81c0c : 0xff2c0806), c.translated (r * 0.55f, r * 0.6f), true); red.addColour (0.45, Colour (on ? 0xfff5331f : 0xff531310));
            g.setGradientFill (red); g.fillEllipse (disc (r * 0.76f));
            Path shine; shine.addCentredArc (c.x, c.y, r * 0.5f, r * 0.5f, 0, -1.25f, -0.25f, true);
            g.setColour (Colours::white.withAlpha (on ? 0.55f : 0.3f)); g.strokePath (shine, PathStrokeType (r * 0.13f, PathStrokeType::curved, PathStrokeType::rounded));
        }
        UpdateLamp& owner;
    };

    struct Panel : juce::Component
    {
        Panel (UpdateLamp& u) : owner (u) {}
        juce::Font font (float h) const { return juce::Font (juce::FontOptions (owner.face).withHeight (h)); }
        void paint (juce::Graphics& g) override
        {
            using namespace juce;
            const Colour mint (0xff7ffbe0), pink (0xffff3d85), rose (0xffff4f8f), lilac (0xffa79ad8);
            // Bezug ist ein Display von 880 x 250. Kleinere Displays bekommen etwas kleinere Schrift, nie unter 80 %
            const auto k = jmax (0.8f * jmin (1.0f, (float) getWidth() / 700.0f), jmin ((float) getWidth() / 880.0f, (float) getHeight() / 250.0f));
            auto a = getLocalBounds().toFloat().reduced (18 * k, 11 * k);
            g.fillAll (Colour (0xff08061a));
            auto head = a.removeFromTop (32 * k);
            g.setColour (Colour (0xffffe45c)); g.setFont (font (30 * k)); g.drawText (owner.latest + " IS OUT", head, Justification::centredLeft, false);
            g.setColour (lilac); g.setFont (font (20 * k)); g.drawText ("YOU HAVE " + owner.version, head, Justification::centredRight, false);
            g.setColour (Colour (0xff28204f)); g.fillRect (a.removeFromTop (k)); a.removeFromTop (8 * k);

            auto foot = a.removeFromBottom (32 * k); a.removeFromBottom (6 * k);
            download = foot.removeFromLeft (102 * k); foot.removeFromLeft (12 * k); laterArea = foot.removeFromLeft (76 * k); all = foot.removeFromRight (100 * k);
            g.setColour (pink); g.fillRect (download); g.setColour (Colours::white); g.setFont (font (21 * k)); g.drawText ("DOWNLOAD", download, Justification::centred, false);
            g.setColour (Colour (0xff7a5cff)); g.drawRect (laterArea, k); g.setColour (mint); g.drawText ("LATER", laterArea, Justification::centred, false);
            g.setColour (lilac); g.drawText ("ALL CHANGES", all, Justification::centredRight, false);

            if (owner.lines.isEmpty()) { g.setColour (mint); g.setFont (font (21 * k)); g.drawText ("Click ALL CHANGES to see what is new", a.withHeight (22 * k), Justification::centredLeft, false); }
            const auto lineHeight = 22 * k; const auto kind = 84 * k;
            for (int i = 0; i < owner.lines.size(); ++i)
            {
                auto& l = owner.lines.getReference (i);
                AttributedString s; s.setText (l.text); s.setFont (font (21 * k)); s.setColour (mint);
                TextLayout t; t.createLayout (s, a.getWidth() - kind);
                const auto rows = jlimit (1, 2, t.getNumLines()); const auto h = lineHeight * (float) rows;
                const auto last = i + 1 == owner.lines.size();
                if (a.getHeight() < h + (last ? 0.0f : lineHeight) - 1.0f && i > 0)
                {
                    g.setColour (lilac); g.setFont (font (21 * k)); g.drawText ("+ " + String (owner.lines.size() - i) + " more", a.removeFromTop (lineHeight).withTrimmedLeft (kind), Justification::centredLeft, false);
                    break;
                }
                auto row = a.removeFromTop (h);
                g.setFont (font (21 * k)); g.setColour (rose); g.drawText (l.kind, row.removeFromLeft (kind).removeFromTop (lineHeight), Justification::centredLeft, false);
                g.setColour (mint); g.drawFittedText (l.text, row.toNearestInt(), Justification::topLeft, rows, 1.0f);
            }
            g.setColour (Colours::black.withAlpha (0.28f));
            for (float y = 0; y < (float) getHeight(); y += 3) g.fillRect (0.0f, y, (float) getWidth(), 1.0f);
        }
        void mouseMove (const juce::MouseEvent& e) override { const auto p = e.position; setMouseCursor (download.contains (p) || laterArea.contains (p) || all.contains (p) ? juce::MouseCursor::PointingHandCursor : juce::MouseCursor::NormalCursor); }
        void mouseUp (const juce::MouseEvent& e) override
        {
            if (download.contains (e.position))       { owner.showPanel (false); owner.openPage (""); }
            else if (laterArea.contains (e.position)) owner.later();
            else if (all.contains (e.position))       owner.openPage ("#manual");
        }
        UpdateLamp& owner; juce::Rectangle<float> download, laterArea, all;
    };

    juce::Component::SafePointer<juce::Component> badge, hood;
    juce::Typeface::Ptr face;
    juce::String slug, name, version, latest;
    juce::Array<Line> lines;
    juce::CriticalSection lock;
    std::unique_ptr<juce::WebInputStream> stream;
    Lamp lamp; Panel panel;
    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (UpdateLamp)
};
}
