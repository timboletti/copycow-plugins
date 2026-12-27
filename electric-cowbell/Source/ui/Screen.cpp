#include "Screen.h"
#include "Bell.h"
using namespace theme;
using namespace zap;

static constexpr int RX = 742; // randomizer column
static const Group lockGroups[8] = { Group::Osc, Group::Tune, Group::Env, Group::Filter, Group::Sweep, Group::Lfo, Group::SampleHold, Group::Analog };
static const char* lockNames[8] = { "OSC", "TUNE", "DECAY", "FILTER", "SWEEP", "LFO", "S/H", "ANALOG" };

static float word (juce::Graphics& g, const juce::String& t, float x, float midY, float size, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
{
    const auto f = screenFont (size); g.setFont (f); g.setColour (c); const float w = textWidth (f, t);
    g.drawText (t, juce::Rectangle<float> (j.testFlags (juce::Justification::right) ? x - w - 2 : x, midY - size, w + 4, size * 2), juce::Justification::centredLeft, false); return w;
}

// ---------------------------------------------------------------- preset browser
struct Screen::Browser : juce::Component
{
    static constexpr int Rows = 11, Cols = 3; static constexpr float CatY = 6, CatH = 13.2f, ListX = 174, ColW = 180, RowH = 17.2f, ListY = 9;
    Screen& s; juce::StringArray cats; std::vector<int> list; int cat = 0, scroll = 0, hover = -1, hoverCat = -1; Button bRename, bDelete, bRestore, bClose;
    std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText;
    explicit Browser (Screen& o) : s (o)
    {
        auto b = [this] (juce::TextButton& t, const char* n, juce::Rectangle<int> r, const char* tip, std::function<void()> f) { t.setButtonText (n); t.setBounds (r); t.setTooltip (tip); t.onClick = std::move (f); addAndMakeVisible (t); };
        b (bRename, "RENAME", { 176, 204, 74, 21 }, "Rename the selected user preset.", [this] { rename(); });
        b (bDelete, "DELETE", { 258, 204, 74, 21 }, "Move the selected user preset to the Trash.", [this] { erase(); });
        b (bRestore, "RESTORE FACTORY PRESETS", { 340, 204, 196, 21 }, "Undo every change you saved over a factory preset. Your own presets stay.", [this] { restore(); });
        b (bClose, "CLOSE", { 544, 204, 72, 21 }, "Back to the waveforms.", [this] { s.showBrowser (false); });
    }
    const std::vector<PresetInfo>& all() const { return s.proc.presets.all(); }
    int selected() const { for (int i = 0; i < (int) list.size(); ++i) { const auto& p = all()[(size_t) list[(size_t) i]]; if (p.name == s.proc.presetName && p.isUser() != s.proc.presetFactory) return i; } return -1; }
    int maxScroll() const { return juce::jmax (0, ((int) list.size() + Rows - 1) / Rows - Cols); }
    void refresh (bool reveal = false)
    {
        cats = { "All", "User" }; cats.addArray (s.proc.presets.categories()); list.clear(); const auto c = cats[cat];
        for (int i = 0; i < (int) all().size(); ++i) { const auto& p = all()[(size_t) i]; if (c == "All" || (c == "User" ? p.isUser() : p.category == c)) list.push_back (i); }
        const int sel = selected(); if (reveal && sel >= 0 && (sel / Rows < scroll || sel / Rows >= scroll + Cols)) scroll = sel / Rows - 1;
        scroll = juce::jlimit (0, maxScroll(), scroll); const bool user = sel >= 0 && all()[(size_t) list[(size_t) sel]].isUser(); bRename.setEnabled (user); bDelete.setEnabled (user);
        bRestore.setEnabled (std::any_of (all().begin(), all().end(), [] (auto& p) { return p.isChangedFactory(); })); repaint();
    }
    int catAt (juce::Point<float> p) const { const int i = (int) std::floor ((p.y - CatY) / CatH); return p.x < 170 && juce::isPositiveAndBelow (i, cats.size()) ? i : -1; }
    int itemAt (juce::Point<float> p) const { const int c = (int) std::floor ((p.x - ListX) / ColW), r = (int) std::floor ((p.y - ListY) / RowH); if (p.x < ListX || c < 0 || c >= Cols || r < 0 || r >= Rows) return -1; const int i = (scroll + c) * Rows + r; return i < (int) list.size() ? i : -1; }
    void mouseMove (const juce::MouseEvent& e) override { hover = itemAt (e.position); hoverCat = catAt (e.position); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = hoverCat = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (const int c = catAt (e.position); c >= 0) { cat = c; scroll = 0; refresh(); }
        else if (const int i = itemAt (e.position); i >= 0) s.proc.loadPreset (all()[(size_t) list[(size_t) i]]);
        else scrollTo (e);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (e.getMouseDownX() > 714) scrollTo (e); }
    void scrollTo (const juce::MouseEvent& e) { if (e.getMouseDownX() > 714 && maxScroll() > 0) { scroll = juce::jlimit (0, maxScroll(), (int) ((e.position.y - ListY) / (RowH * Rows) * (float) (maxScroll() + 1))); repaint(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { wheel += (w.isReversed ? -1.0f : 1.0f) * (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : w.deltaY) * 4; if (std::abs (wheel) >= 1) { scroll = juce::jlimit (0, maxScroll(), scroll - (wheel > 0 ? 1 : -1)); wheel = 0; repaint(); } }
    float wheel = 0;
    void paint (juce::Graphics& g) override
    {
        g.fillAll (screenBg);
        for (int i = 0; i < cats.size(); ++i) { const juce::Rectangle<float> r (8, CatY + (float) i * CatH, 160, CatH); if (i == cat || i == hoverCat) { g.setColour (i == cat ? bar : barDark); g.fillRect (r); } word (g, cats[i].toUpperCase(), 13, r.getCentreY(), 16, curve); }
        const int sel = selected();
        for (int i = scroll * Rows; i < juce::jmin ((int) list.size(), (scroll + Cols) * Rows); ++i)
        {
            const auto& p = all()[(size_t) list[(size_t) i]]; const juce::Rectangle<float> r (ListX + (float) (i / Rows - scroll) * ColW, ListY + (float) (i % Rows) * RowH, ColW - 6, RowH); const bool on = i == sel;
            if (on || i == hover) { g.setColour (on ? hot : barDark); g.fillRect (r); }
            word (g, p.name.toUpperCase().substring (0, 20), r.getX() + 4, r.getCentreY(), 18, on ? screenBg : curve);
            const juce::String tag = p.isUser() ? "USER" : p.isChangedFactory() ? "CHG" : ""; if (tag.isNotEmpty()) word (g, tag, r.getRight() - 2, r.getCentreY(), 15, on ? screenBg : name, juce::Justification::centredRight);
        }
        if (list.empty()) word (g, "NOTHING HERE YET. SAVE PUTS THE CURRENT SOUND IN THIS LIST.", ListX + 4, 60, 18, curve);
        if (maxScroll() > 0) { const float h = RowH * Rows, total = (float) (maxScroll() + Cols); g.setColour (barDark); g.fillRect (720.0f, ListY, 5.0f, h); g.setColour (curve); g.fillRect (720.0f, ListY + h * (float) scroll / total, 5.0f, h * (float) Cols / total); }
    }
    const PresetInfo* current() const { const int i = selected(); return i < 0 ? nullptr : &all()[(size_t) list[(size_t) i]]; }
    void rename()
    {
        if (const auto* p = current()) askText ("Rename preset", p->name, [safe = juce::Component::SafePointer<Browser> (this), info = *p] (juce::String n)
        {
            if (safe == nullptr) return;
            auto& pr = safe->s.proc; n = n.trim();
            if (pr.presets.rename (info, n)) { pr.presetName = n; pr.stateChanged.sendChangeMessage(); }
            else juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Not renamed", "A preset with this name already exists, or the name is empty.", "OK", safe->getTopLevelComponent());
        });
    }
    void erase()
    {
        if (const auto* p = current()) juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Delete \"" + p->name + "\"?", "The preset moves to the Trash. The current sound stays as it is.", "Delete", "Cancel", getParentComponent(),
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<Browser> (this), info = *p] (int r) { if (r == 1 && safe != nullptr) { safe->s.proc.presets.remove (info); safe->s.sync(); } }));
    }
    void restore()
    {
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Restore the factory presets?", "Changes you saved over factory presets move to the Trash. Your own presets stay.", "Restore", "Cancel", getParentComponent(),
            juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<Browser> (this)] (int r) { if (r == 1 && safe != nullptr) { safe->s.proc.presets.restoreFactory(); safe->s.sync(); } }));
    }
};

// ---------------------------------------------------------------- screen
Screen::Screen (UiContext& c, std::function<void()> askSave, std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText, std::function<void (bool)> lm) : ctx (c), proc (c.proc), onLockMode (std::move (lm))
{
    setBounds (X, Y, Width, Height);
    add (bPrev, "<", { 10, 8, 26, 24 }, "Previous preset.", [this] { stepPreset (-1); });
    add (bPreset, "", { 40, 8, 250, 24 }, "Open the preset browser.", [this] { showBrowser (true); });
    add (bNext, ">", { 294, 8, 26, 24 }, "Next preset.", [this] { stepPreset (1); });

    int x = 10, y = 194; // setup fields
    struct F { int g; const char* l; }; const F fs[] = { { gNote1, "CH 1 NOTE" }, { gNote2, "CH 2 NOTE" }, { gNoteBoth, "BOTH NOTE" }, { gMidiCh, "MIDI CH" }, { gVoices, "VOICES" }, { gKeys, "KEYS" }, { gBend, "WHEEL" }, { gESrc, "MODE E" } };
    for (int i = 0; i < 8; ++i)
    {
        if (i == 5) { x = 10; y = 212; }
        fields.push_back (std::make_unique<ParamCell> (ctx, glParam (fs[i].g), nullptr, fs[i].l)); const int w = (int) std::ceil (ParamCell::fieldWidth (glParam (fs[i].g), fs[i].l)); fields.back()->setBounds (x, y, w, 17); addAndMakeVisible (*fields.back()); x += w + 14;
    }

    static const char* st[] = { "FULL", "SUBTLE", "EXTREME", "CHARACTER" }; static const char* tip[] = { "A completely new sound that still makes musical sense.", "Small changes. The sound keeps its character.", "No rules. Expect trouble.", "A new sound of the kind chosen below." };
    const int w4[] = { 66, 84, 92, 122 }; x = RX; for (int i = 0; i < 4; ++i) { add (bStyle[i], st[i], { x, 29, w4[i], 22 }, tip[i], [this, i] { proc.request.style = (RandomStyle) i; sync(); }); x += w4[i] + 4; }
    for (int i = 0; i < (int) Character::Count; ++i) characterBox.addItem (juce::String (characterName ((Character) i)).toUpperCase(), i + 1);
    characterBox.setBounds (RX, 55, 376, 22); characterBox.setTooltip ("The kind of sound CHARACTER aims for."); characterBox.setTitle ("Random character");
    characterBox.onChange = [this] { proc.request.character = (Character) (characterBox.getSelectedId() - 1); proc.request.style = RandomStyle::Character; sync(); }; addAndMakeVisible (characterBox);
    amount.setSliderStyle (juce::Slider::LinearHorizontal); amount.setTextBoxStyle (juce::Slider::NoTextBox, true, 0, 0); amount.setRange (0, 1, 0.01); amount.setTitle ("Random amount"); amount.setBounds (RX + 56, 81, 276, 20); amount.setDoubleClickReturnValue (true, 1.0);
    amount.setTooltip ("How far RANDOM moves away from the current sound. 0 % changes nothing, 100 % goes all the way."); amount.onValueChange = [this] { proc.request.amount = (float) amount.getValue(); repaint (RX, 78, 390, 26); }; addAndMakeVisible (amount);
    for (int i = 0; i < 8; ++i) add (bGroup[i], lockNames[i], juce::Rectangle<float> ((float) RX + (float) (i % 4) * 94.7f, 118.0f + (float) (i / 4) * 24.0f, 92, 21).toNearestInt(), juce::String ("Lock ") + groupName (lockGroups[i]) + ": RANDOM leaves it alone on the channels chosen below the RANDOM button.", [this, i]
    {
        const bool on = ! bGroup[i].getToggleState(); for (int c2 = 0; c2 < 2; ++c2) if (proc.request.channel[c2]) proc.locks.group[(size_t) c2][(size_t) lockGroups[i]] = on;
        proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); sync(); proc.stateChanged.sendChangeMessage();
    });
    add (bLock, "", { RX, 169, 376, 22 }, "Turn on, then click any control to lock or free it. The right-click menu does the same.", [this] { onLockMode (! lockOn); }); setLockButton (false);
    add (bUndo, "UNDO", { RX, 197, 186, 22 }, "Back to the sound before.", [this] { proc.undo(); });
    add (bSave, "SAVE AS PRESET", { RX + 190, 197, 186, 22 }, "Keep this one.", askSave);
    browser = std::make_unique<Browser> (*this); browser->askText = std::move (askText); addChildComponent (*browser); browser->setBounds (0, 0, RX - 8, Height);
}
Screen::~Screen() = default;
void Screen::add (juce::TextButton& b, const juce::String& t, juce::Rectangle<int> r, const juce::String& tip, std::function<void()> f) { b.setButtonText (t); b.setBounds (r); b.setTooltip (tip); b.onClick = std::move (f); addAndMakeVisible (b); }
void Screen::setLockButton (bool on) { lockOn = on; bLock.setToggleState (on, juce::dontSendNotification); bLock.setButtonText (on ? "DONE LOCKING" : "PICK SINGLE CONTROLS TO LOCK"); }
void Screen::stepPreset (int d)
{
    const auto& all = proc.presets.all(); if (all.empty()) return;
    int i = proc.presets.indexOf (proc.presetName, proc.presetFactory); const int n = (int) all.size(); i = i < 0 ? 0 : (i + d + n) % n; proc.loadPreset (all[(size_t) i]);
}
void Screen::showBrowser (bool s) { if (s) { proc.presets.refresh(); browser->refresh (true); } browser->setVisible (s); browser->toFront (false); }
void Screen::sync()
{
    bPreset.setButtonText (proc.presetName.isEmpty() ? "INIT" : proc.presetName.toUpperCase()); bUndo.setEnabled (proc.canUndo());
    for (int i = 0; i < 4; ++i) bStyle[i].setToggleState ((int) proc.request.style == i, juce::dontSendNotification);
    characterBox.setSelectedId ((int) proc.request.character + 1, juce::dontSendNotification); characterBox.setAlpha (proc.request.style == RandomStyle::Character ? 1.0f : 0.6f);
    amount.setValue (proc.request.amount, juce::dontSendNotification);
    for (int i = 0; i < 8; ++i) { bool on = true; for (int c = 0; c < 2; ++c) if (proc.request.channel[c]) on = on && proc.locks.group[(size_t) c][(size_t) lockGroups[i]]; bGroup[i].setToggleState (on, juce::dontSendNotification); }
    if (browser->isVisible()) browser->refresh();
    repaint();
}
void Screen::tick (const State& s, int extChannel)
{
    if (first || extChannel != ext || ! std::equal (s.v, s.v + kModFirst, shown.v)) { shown = s; ext = extChannel; first = false; waveDirty = true; repaint(); }
    const auto now = juce::Time::getMillisecondCounter();
    if (waveDirty && now - lastWave > 90) { lastWave = now; waveDirty = false; updateWaves (s); repaint (0, 34, RX, 100); }
}
void Screen::updateWaves (const State& st) // the picture of a full hit, rendered by the real engine
{
    constexpr double fs = 24000;
    for (int c = 0; c < 2; ++c)
    {
        State s = st; s.gl (gMaster) = 0; s.gl (gWidth) = 1; s.ch (c, pMute) = 0; s.ch (c, pSense) = 5; s.ch (c, pPan) = 0; s.ch (c, pOutput) = 7; s.ch (c, xSpread) = 0;
        length[c] = (float) juce::jlimit (0.12, 1.6, decaySec (s.ch (c, pDecay) * 0.1, s.ch (c, pTune) * 0.1) * 1.1 + (s.ch (c, xAttack) + s.ch (c, xHold)) * 0.001);
        const int n = (int) (length[c] * fs); std::vector<float> L ((size_t) n), R ((size_t) n);
        auto e = std::make_unique<Engine>(); e->prepare (fs); e->setState (s); e->hit (c, 1.0f); e->render (L.data(), R.data(), n);
        float peak = 0.02f; for (float v : L) peak = juce::jmax (peak, std::abs (v));
        // the time axis is stretched at the start, where the zap happens: x = sqrt (t)
        wave[c].assign ((size_t) Cols * 2, {}); const int total = Cols * 2; auto at = [n, total] (int i) { const double u = (double) i / total; return juce::jmin (n - 1, (int) (u * u * n)); };
        for (int i = 0; i < total; ++i) { const int a0 = at (i), b0 = juce::jmax (a0 + 1, at (i + 1)); float lo = L[(size_t) a0], hi = lo; for (int k = a0; k < juce::jmin (n, b0 + 1); ++k) { lo = juce::jmin (lo, L[(size_t) k]); hi = juce::jmax (hi, L[(size_t) k]); } wave[c][(size_t) i] = { lo / peak, hi / peak }; }
    }
}
void Screen::hit (int c) { bellFrom[c] = bellPose (c).angle; rungAt[c] = juce::Time::getMillisecondCounterHiRes(); hitAt[c] = juce::Time::getMillisecondCounterHiRes(); startTimerHz (60); }
float Screen::playPosition (int c) const
{
    if (hitAt[c] < 0) return -1;
    const double t = (juce::Time::getMillisecondCounterHiRes() - hitAt[c]) / 1000.0 / length[c]; return t >= 1 ? -1.0f : (float) std::sqrt (juce::jmax (0.0, t));
}
BellPose Screen::bellPose (int c) const
{
    BellPose b; b.x = 10 + (float) (c + 1) * 359 - 52; b.top = 39; b.number = c + 1; const float tune = juce::jlimit (0.0f, 1.0f, shown.ch (c, pTune) / 10); b.size = juce::jmap (tune, 1.16f, 0.74f);
    const int mode = (int) shown.ch (c, pMode); b.rough = juce::jmin (1.0f, shown.ch (c, xNoise) + (mode == 5 ? 1.0f : mode == 4 ? 0.5f : 0.0f));
    if (shown.ch (c, pMute) > 0.5f) { b.alpha = 0.35f; return b; }
    b.alpha = (int) shown.gl (gPlay) == 2 - 2 * c ? 0.55f : 1.0f;
    const double since = rungAt[c] < 0 ? 99.0 : (juce::Time::getMillisecondCounterHiRes() - rungAt[c]) / 1000.0; if (since > bellTime (c)) return b;
    const float s = (float) since, fade = std::exp (-4.0f * s / bellTime (c)), speed = juce::jmap (tune, 9.0f, 17.0f), dir = c == 0 ? 1.0f : -1.0f;
    b.age = s; b.angle = dir * 0.46f * std::sin (s * speed) * fade + bellFrom[c] * std::exp (-s * 25); b.clapper = -dir * 0.62f * std::sin (s * speed - 0.9f) * fade * juce::jmin (1.0f, s * 12);
    if (const float pos = playPosition (c); pos >= 0) { const auto& w = wave[c]; const size_t at = (size_t) (pos * (float) (w.size() - 1)); for (size_t i = at > 12 ? at - 12 : 0; i < juce::jmin (w.size(), at + 13); ++i) b.ring = juce::jmax (b.ring, w[i].second, -w[i].first); b.ring = juce::jmin (1.0f, b.ring); }
    return b;
}
void Screen::timerCallback()
{
    bool any = false; for (int c = 0; c < 2; ++c) { if (playPosition (c) < 0) hitAt[c] = -1; else any = true; if (rungAt[c] >= 0 && juce::Time::getMillisecondCounterHiRes() - rungAt[c] < bellTime (c) * 1000.0) any = true; }
    if (! any) stopTimer();
    if (! browser->isVisible()) repaint (0, 34, RX - 8, 100);
}
void Screen::typeValue (int index)
{
    typing = std::make_unique<juce::TextEditor>(); addAndMakeVisible (*typing); typing->toFront (true); touch (index); auto& p = proc.param (index);
    typing->setFont (screenFont (20)); typing->setBounds (590, 8, 134, 24); typing->setText (p.getCurrentValueAsText(), false); typing->selectAll(); typing->grabKeyboardFocus();
    auto close = [this] { juce::MessageManager::callAsync ([safe = juce::Component::SafePointer<Screen> (this)] { if (safe != nullptr) { safe->typing.reset(); safe->repaint(); } }); };
    typing->onReturnKey = [this, index, close] { const float n = proc.param (index).getValueForText (typing->getText()); for (int i : { index, ctx.partner (index) }) if (i >= 0) { auto& q = proc.param (i); q.beginChangeGesture(); q.setValueNotifyingHost (n); q.endChangeGesture(); } close(); };
    typing->onEscapeKey = close; typing->onFocusLost = close;
}
void Screen::paint (juce::Graphics& g)
{
    g.fillAll (screenBg);
    g.setColour (grid); g.fillRect ((float) RX - 6, 4.0f, 1.0f, (float) Height - 8);
    word (g, "RANDOMIZER", RX, 15, 22, name); word (g, "AMOUNT", RX, 91, 18, name); word (g, juce::String (juce::roundToInt (amount.getValue() * 100)) + " %", RX + 376, 91, 18, curve, juce::Justification::centredRight);
    word (g, "KEEP THESE AS THEY ARE", RX, 109, 17, name);
    // value of the control under the hand
    {
        const auto& p = proc.param (touched); const bool onOff = touched < 2 * NumP && touched % NumP == pMute; const auto v = onOff ? juce::String (p.value() > 0.5f ? "Off" : "On") : p.getCurrentValueAsText().replace ("  ", " "); const auto n = onOff ? "CHANNEL " + juce::String (channelOf (touched) + 1) : (p.getName (64).startsWith ("CH") ? p.getName (64).substring (4) + " " + p.getName (64).substring (0, 3) : p.getName (64)).toUpperCase();
        const auto f = screenFont (22); const float wv = textWidth (f, v), wn = textWidth (f, n); word (g, v, 726 - wv, 20, 22, curve); word (g, n, 726 - wv - 8 - wn, 20, 22, name);
    }
    // waveforms
    const float x0 = 10, x1 = 728, y0 = 38, y1 = 128, mid = (y0 + y1) / 2, half = (x1 - x0) / 2;
    g.setColour (grid); for (int i = 0; i <= 12; ++i) g.fillRect (x0 + (x1 - x0) * (float) i / 12, y0, 0.8f, y1 - y0); for (int i = 0; i <= 4; ++i) g.fillRect (x0, y0 + (y1 - y0) * (float) i / 4, x1 - x0, 0.8f);
    g.setColour (zero); for (float x = x0; x < x1; x += 10) g.fillRect (x, mid - 0.5f, 6.0f, 1.0f);
    for (int c = 0; c < 2; ++c)
    {
        if (! wave[c].empty())
        {
            juce::RectangleList<float> core[2], halo[2]; const float ox = x0 + (float) c * half + (c ? 4.0f : 1.0f), pos = playPosition (c); const auto head = (size_t) (juce::jmax (0.0f, pos) * (float) wave[c].size()); float pa = 0, pb = 0; const bool mute = shown.ch (c, pMute) > 0.5f, playing = pos >= 0;
            for (size_t i = 0; i < wave[c].size(); ++i)
            {
                float a = wave[c][i].first, b = wave[c][i].second; const float a0 = a, b0 = b; if (i) { a = juce::jmin (a, pb); b = juce::jmax (b, pa); } pa = a0; pb = b0;
                const float top = mid - b * 42 - 0.7f, h = (b - a) * 42 + 1.4f; const size_t part = playing && i > head ? 1 : 0; core[part].addWithoutMerging ({ ox + (float) i * 0.5f, top, 0.8f, h }); halo[part].addWithoutMerging ({ ox + (float) i * 0.5f, top - 2.5f, 0.5f, h + 5 });
            }
            const float bright = mute ? 0.25f : (int) shown.gl (gPlay) == 2 - 2 * c ? 0.45f : 1.0f; // not chosen: the keys leave it out
            g.setColour (curveGlow.withAlpha (0.22f * bright)); g.fillRectList (halo[0]); g.setColour (curve.withAlpha (bright)); g.fillRectList (core[0]);
            g.setColour (curve.withAlpha (0.30f * bright)); g.fillRectList (core[1]); // still to come
            if (playing) // the dot rides on the curve; where the curve is a solid block, on its upper edge
            {
                const auto& w = wave[c][juce::jmin (head, wave[c].size() - 1)]; const float v = w.second - w.first > 0.45f ? w.second : 0.5f * (w.first + w.second), hx = ox + (float) head * 0.5f, hy = mid - v * 42;
                g.setColour (hot.withAlpha (0.75f)); g.fillRect (hx - 0.75f, y0, 1.5f, y1 - y0); g.setColour (dot.withAlpha (0.30f)); g.fillEllipse (hx - 9, hy - 9, 18, 18); g.setColour (dot); g.fillEllipse (hx - 4.5f, hy - 4.5f, 9, 9);
            }
        }
        { juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (juce::Rectangle<float> (x0 + (float) c * half + 1, y0 + 1, half - 3, y1 - y0 - 1).toNearestInt()); paintBell (g, bellPose (c)); }
        if (shown.ch (c, pMute) > 0.5f) { g.setColour (screenBg); g.fillRect (x0 + ((float) c + 0.5f) * half - 24, mid - 12, 48.0f, 24.0f); word (g, "OFF", x0 + ((float) c + 0.5f) * half - 14, mid, 24, hot); }
    }
    g.setColour (hot); g.fillRect (x0 + half - 1, y0, 2.5f, y1 - y0);
    // values
    auto val = [this] (int c, int p) { return juce::String (formatValue (channelDefs()[(size_t) p], shown.ch (c, p))); };
    auto pairs = [&g] (std::initializer_list<std::pair<const char*, juce::String>> l, float x, float y) { for (auto& i : l) { x += word (g, i.first, x, y, 17, name) + 5; x += word (g, i.second, x, y, 17, curve) + 11; } };
    for (int c = 0; c < 2; ++c)
    {
        const float x = x0 + (float) c * half + (c ? 8.0f : 0.0f); const bool sw = (int) shown.ch (c, pSwDir) != 1, lf = (int) shown.ch (c, pLfoWave) != 1;
        pairs ({ { "MODE", val (c, pMode).substring (0, 1) }, { "TUNE", val (c, pTune) }, { "DECAY", val (c, pDecay) }, { "WIDTH", val (c, pWidth) } }, x, 140);
        pairs ({ { "SWEEP", (int) shown.ch (c, pMode) == 3 ? juce::String ("NOT CONNECTED IN MODE D") : val (c, pSwDir).toUpperCase() + (sw ? " " + val (c, pSwSpeed) + " " + val (c, pSwRange) : juce::String()) } }, x, 155);
        pairs ({ { "LFO", val (c, pLfoWave).toUpperCase() + (lf ? " " + val (c, pLfoSpeed) + " " + val (c, pLfoDepth) : juce::String()) }, { "S/H", val (c, pSH).toUpperCase() }, { "OUT", val (c, pOutput) } }, x, 170);
    }
    pairs ({ { "CH", (int) shown.gl (gPlay) == 1 ? juce::String ("1+2") : juce::String (ext + 1) }, { "OSC 1", val (ext, xWave1).toUpperCase() }, { "OSC 2", val (ext, xWave2).toUpperCase() }, { "PHASE", val (ext, xPhase).toUpperCase() }, { "FILTER", val (ext, xFType).toUpperCase() }, { "LFO 2 WAVE", val (ext, xL2Wave).toUpperCase() }, { "TARGET", val (ext, xL2Dest).toUpperCase() } }, x0, 186);
}
void Screen::paintOverChildren (juce::Graphics& g)
{
    g.setColour (juce::Colours::black.withAlpha (0.32f)); for (int y = 0; y < Height; y += 3) g.fillRect (0.0f, (float) y, (float) Width, 1.0f);
    juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.055f), 0, 0, juce::Colours::white.withAlpha (0.0f), (float) Width * 0.55f, (float) Height, false); g.setGradientFill (sheen); g.fillRect (getLocalBounds());
}
