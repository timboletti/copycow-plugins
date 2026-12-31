#include "Screen.h"
#include "Bell.h"
using namespace theme;
using namespace zap;

static float word (juce::Graphics& g, const juce::String& t, float x, float midY, float size, juce::Colour c, juce::Justification j = juce::Justification::centredLeft)
{
    const auto f = screenFont (size); g.setFont (f); g.setColour (c); const float w = textWidth (f, t);
    g.drawText (t, juce::Rectangle<float> (j.testFlags (juce::Justification::right) ? x - w - 2 : x, midY - size, w + 4, size * 2), juce::Justification::centredLeft, false); return w;
}

// ---------------------------------------------------------------- preset browser
struct Screen::Browser : juce::Component
{
    // left screen: categories, right screen: their presets
    static constexpr int Rows = 10, Cols = 3, CatRows = 9; static constexpr float CatY = 10, CatH = 20, CatW = 134, ListX = Second + 12, ColW = 205, RowH = 18, ListY = 10, BarX = Second + Half - 16;
    Screen& s; juce::StringArray cats; std::vector<int> list; int cat = 0, scroll = 0, hover = -1, hoverCat = -1; Button bRename, bDelete, bRestore, bClose;
    std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText;
    explicit Browser (Screen& o) : s (o)
    {
        auto b = [this] (juce::TextButton& t, const char* n, juce::Rectangle<int> r, const char* tip, std::function<void()> f) { t.setButtonText (n); t.setBounds (r); t.setTooltip (tip); t.onClick = std::move (f); addAndMakeVisible (t); };
        b (bRename, "RENAME", { 296, 98, 134, 24 }, "Rename the selected user preset.", [this] { rename(); });
        b (bDelete, "DELETE", { 438, 98, 134, 24 }, "Move the selected user preset to the Trash.", [this] { erase(); });
        b (bRestore, "RESTORE FACTORY PRESETS", { 296, 128, 276, 24 }, "Undo every change you saved over a factory preset. Your own presets stay.", [this] { restore(); });
        b (bClose, "CLOSE", { 296, 166, 276, 24 }, "Back to the waveforms.", [this] { s.showBrowser (false); });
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
    void go (int dx, int dy, bool wholeGroup) // up and down: one preset, left and right: one column, past the edge: the next group that is not empty
    {
        refresh(); const int d = dx + dy, n = (int) list.size(), i = selected(); int to;
        auto turn = [this] (int by) { do { cat = (cat + by + cats.size()) % cats.size(); scroll = 0; refresh(); } while (list.empty()); return (int) list.size(); };
        if (wholeGroup || n == 0) { turn (d); to = 0; }
        else if (i < 0) to = d > 0 ? 0 : n - 1; // the group was only clicked
        else if (dy != 0) { to = i + dy; if (to < 0) to = turn (-1) - 1; else if (to >= n) { turn (1); to = 0; } }
        else { to = i + dx * Rows; if (to >= n) { if (i / Rows < (n - 1) / Rows) to = n - 1; else { const int m = turn (1); to = juce::jmin (i % Rows, m - 1); } } else if (to < 0) { const int m = turn (-1); to = juce::jmin (m - 1, (m - 1) / Rows * Rows + i % Rows); } }
        const auto info = all()[(size_t) list[(size_t) to]]; s.proc.loadPreset (info); refresh (true);
    }
    juce::Rectangle<float> catArea (int i) const { return { 12 + (float) (i / CatRows) * (CatW + 4), CatY + (float) (i % CatRows) * CatH, CatW, CatH }; }
    int catAt (juce::Point<float> p) const { for (int i = 0; i < cats.size(); ++i) if (catArea (i).contains (p)) return i; return -1; }
    bool hitTest (int x, int) override { return x < Half || x >= Second; }
    int itemAt (juce::Point<float> p) const { const int c = (int) std::floor ((p.x - ListX) / ColW), r = (int) std::floor ((p.y - ListY) / RowH); if (p.x < ListX || c < 0 || c >= Cols || r < 0 || r >= Rows) return -1; const int i = (scroll + c) * Rows + r; return i < (int) list.size() ? i : -1; }
    void mouseMove (const juce::MouseEvent& e) override { hover = itemAt (e.position); hoverCat = catAt (e.position); repaint(); }
    void mouseExit (const juce::MouseEvent&) override { hover = hoverCat = -1; repaint(); }
    void mouseDown (const juce::MouseEvent& e) override
    {
        if (const int c = catAt (e.position); c >= 0) { cat = c; scroll = 0; refresh(); }
        else if (const int i = itemAt (e.position); i >= 0) s.proc.loadPreset (all()[(size_t) list[(size_t) i]]);
        else scrollTo (e);
        if (s.onKeys) s.onKeys (true);
    }
    void mouseDrag (const juce::MouseEvent& e) override { if ((float) e.getMouseDownX() > BarX - 6) scrollTo (e); }
    void scrollTo (const juce::MouseEvent& e) { if ((float) e.getMouseDownX() > BarX - 6 && maxScroll() > 0) { scroll = juce::jlimit (0, maxScroll(), (int) ((e.position.y - ListY) / (RowH * Rows) * (float) (maxScroll() + 1))); repaint(); } }
    void mouseWheelMove (const juce::MouseEvent&, const juce::MouseWheelDetails& w) override { wheel += (w.isReversed ? -1.0f : 1.0f) * (std::abs (w.deltaX) > std::abs (w.deltaY) ? -w.deltaX : w.deltaY) * 4; if (std::abs (wheel) >= 1) { scroll = juce::jlimit (0, maxScroll(), scroll - (wheel > 0 ? 1 : -1)); wheel = 0; repaint(); } }
    float wheel = 0;
    void paint (juce::Graphics& g) override
    {
        g.setColour (screenBg); g.fillRect (0, 0, Half, Height); g.fillRect (Second, 0, Half, Height);
        word (g, "PRESETS", 296, 22, 24, name); word (g, s.proc.presetName.toUpperCase(), 296, 48, 22, curve); word (g, s.proc.presetCategory.toUpperCase(), 296, 70, 17, name);
        for (int i = 0; i < cats.size(); ++i) { const auto r = catArea (i); if (i == cat || i == hoverCat) { g.setColour (i == cat ? bar : barDark); g.fillRect (r); } word (g, cats[i].toUpperCase(), r.getX() + 5, r.getCentreY(), 17, curve); }
        word (g, "ARROW KEYS BROWSE", Half - 14, 22, 17, name.withAlpha (0.75f), juce::Justification::centredRight);
        const int sel = selected();
        for (int i = scroll * Rows; i < juce::jmin ((int) list.size(), (scroll + Cols) * Rows); ++i)
        {
            const auto& p = all()[(size_t) list[(size_t) i]]; const juce::Rectangle<float> r (ListX + (float) (i / Rows - scroll) * ColW, ListY + (float) (i % Rows) * RowH, ColW - 6, RowH); const bool on = i == sel;
            if (on || i == hover) { g.setColour (on ? hot : barDark); g.fillRect (r); }
            word (g, p.name.toUpperCase().substring (0, 22), r.getX() + 4, r.getCentreY(), 18, on ? screenBg : curve);
            const juce::String tag = p.isUser() ? "USER" : p.isChangedFactory() ? "CHG" : ""; if (tag.isNotEmpty()) word (g, tag, r.getRight() - 2, r.getCentreY(), 15, on ? screenBg : name, juce::Justification::centredRight);
        }
        if (list.empty()) word (g, "NOTHING HERE YET. SAVE PUTS THE CURRENT SOUND HERE.", ListX + 4, 60, 18, curve);
        if (maxScroll() > 0) { const float h = RowH * Rows, total = (float) (maxScroll() + Cols); g.setColour (barDark); g.fillRect (BarX, ListY, 6.0f, h); g.setColour (curve); g.fillRect (BarX, ListY + h * (float) scroll / total, 6.0f, h * (float) Cols / total); }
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

// ---------------------------------------------------------------- BELLS: a small slider in the second screen, only the drawing stops
struct Screen::Bells : juce::Component, juce::SettableTooltipClient
{
    Screen& s; explicit Bells (Screen& o) : s (o) { setTitle ("Bells"); setTooltip ("Lets the drawn bells swing or hang still. The sound stays the same."); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void paint (juce::Graphics& g) override
    {
        const bool on = s.proc.bells; const auto c = on ? curve : juce::Colour (0xff9a9ca6); word (g, "BELLS", 0, 11, 18, c); const juce::Rectangle<float> r (42, 4, 30, 14);
        g.setColour (on ? curveGlow.withAlpha (0.35f) : juce::Colour (0xff24252b)); g.fillRoundedRectangle (r, 7); g.setColour (c); g.drawRoundedRectangle (r, 7, 1.4f); g.fillEllipse (on ? 60.0f : 44.0f, 6.0f, 10.0f, 10.0f);
    }
    void mouseDown (const juce::MouseEvent&) override { s.proc.setBells (! s.proc.bells); repaint(); s.repaint(); }
};
// ---------------------------------------------------------------- UNDO and REDO: two bent arrows at the right end of the second screen
struct Screen::Turns : juce::Component, juce::SettableTooltipClient
{
    static constexpr int W = 36, H = 24, Gap = 4; Screen& s; int over = -1; bool can[2] {};
    explicit Turns (Screen& o) : s (o) { setTitle ("Undo and redo"); setMouseCursor (juce::MouseCursor::PointingHandCursor); }
    void tick() { const bool a = s.proc.history.canUndo(), b = s.proc.history.canRedo(); if (a != can[0] || b != can[1]) { can[0] = a; can[1] = b; repaint(); } }
    void paint (juce::Graphics& g) override
    {
        for (int i = 0; i < 2; ++i) // bright: there is something to take back, pale: nothing at the moment
        {
            const juce::Rectangle<float> r ((float) (i * (W + Gap)), 0, W, H); const bool hot = over == i; g.setColour (can[i] ? (hot ? name : bar) : barDark.withAlpha (0.7f)); g.fillRect (r); const auto t = juce::AffineTransform::scale (i ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
            juce::Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
            g.setColour (can[i] ? (hot ? screenBg : curve) : name.withAlpha (0.42f)); g.strokePath (a, juce::PathStrokeType (3.2f), t); g.fillPath (tip, t);
        }
    }
    int at (float x) const { return x < W + Gap / 2 ? 0 : 1; }
    void point (int i) { if (i == over) return; over = i; repaint(); s.repaint (s.valueArea (1)); }
    juce::String getTooltip() override { return at ((float) getMouseXYRelative().x) ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; }
    void mouseMove (const juce::MouseEvent& e) override { point (at (e.position.x)); } void mouseExit (const juce::MouseEvent&) override { point (-1); }
    void mouseDown (const juce::MouseEvent& e) override { if (at (e.position.x)) s.proc.redo(); else s.proc.undo(); tick(); }
};
// ---------------------------------------------------------------- screen
Screen::Screen (UiContext& c, std::function<void (juce::String, juce::String, std::function<void (juce::String)>)> askText) : ctx (c), proc (c.proc)
{
    setBounds (X, Y, Width, Height);
    add (bPrev, "<", { 122, 8, 26, 22 }, "Previous preset.", [this] { stepPreset (-1); });
    add (bPreset, "", { 184, 8, 204, 22 }, "Open the preset browser.", [this] { showBrowser (true); });
    add (bNext, ">", { 151, 8, 26, 22 }, "Next preset.", [this] { stepPreset (1); });
    bells = std::make_unique<Bells> (*this); addAndMakeVisible (*bells); bells->setBounds (Second + 122, 8, 76, 22);
    for (int c = 0; c < 2; ++c) { addAndMakeVisible (bars[c]); bars[c].setBounds (c * Second + Half - 12 - LevelBars::W, WaveY, LevelBars::W, LevelBars::H); }
    turns = std::make_unique<Turns> (*this); addAndMakeVisible (*turns); turns->setBounds (Second + Half - 12 - 2 * Turns::W - Turns::Gap, 7, 2 * Turns::W + Turns::Gap, Turns::H);
    struct Line { int g; const char* l; }; const Line lines[2][4] = { { { gKeys, "KEYS" }, { gBend, "WHEEL" }, { gMidiCh, "MIDI CH" }, { gVoices, "VOICES" } }, { { gNote1, "CH 1 NOTE" }, { gNote2, "CH 2 NOTE" }, { gNoteBoth, "BOTH NOTE" }, { gESrc, "MODE E" } } };
    for (int s = 0; s < 2; ++s) // setup fields along the bottom
    {
        int w[4], sum = 0; for (int i = 0; i < 4; ++i) sum += w[i] = (int) std::ceil (ParamCell::fieldWidth (glParam (lines[s][i].g), lines[s][i].l));
        int x = s * Second + 12; for (int i = 0; i < 4; ++i) { fields.push_back (std::make_unique<ParamCell> (ctx, glParam (lines[s][i].g), nullptr, lines[s][i].l)); fields.back()->setBounds (x, 179, w[i], 17); addAndMakeVisible (*fields.back()); x += w[i] + (Half - 24 - sum) / 3; }
    }
    browser = std::make_unique<Browser> (*this); browser->askText = std::move (askText); addChildComponent (*browser); browser->setBounds (0, 0, Width, Height);
}
Screen::~Screen() = default;
void Screen::add (juce::TextButton& b, const juce::String& t, juce::Rectangle<int> r, const juce::String& tip, std::function<void()> f) { b.setButtonText (t); b.setBounds (r); b.setTooltip (tip); b.onClick = std::move (f); addAndMakeVisible (b); }
void Screen::stepPreset (int d)
{
    const auto& all = proc.presets.all(); if (all.empty()) return;
    int i = proc.presets.indexOf (proc.presetName, proc.presetFactory); const int n = (int) all.size(); i = i < 0 ? 0 : (i + d + n) % n; proc.loadPreset (all[(size_t) i]);
}
void Screen::showBrowser (bool s) { if (s) { proc.presets.refresh(); browser->refresh (true); } browser->setVisible (s); browser->toFront (false); if (onKeys) onKeys (s); }
bool Screen::browsing() const { return browser->isVisible(); }
void Screen::browse (int dx, int dy, bool g) { browser->go (dx, dy, g); }
void Screen::sync()
{
    bPreset.setButtonText (proc.presetName.isEmpty() ? "INIT" : proc.presetName.toUpperCase());
    if (browser->isVisible()) browser->refresh();
    bells->repaint(); repaint();
}
void Screen::touch (int i) { const int c = channelOf (i) == 1 ? 1 : 0; touched[c] = i; repaint (valueArea (c)); }
void Screen::tick (const State& s)
{
    turns->tick();
    if (first || ! std::equal (s.v, s.v + kModFirst, shown.v)) { shown = s; first = false; waveDirty = true; repaint(); }
    const auto now = juce::Time::getMillisecondCounter();
    if (waveDirty && now - lastWave > 90) { lastWave = now; waveDirty = false; updateWaves (s); repaint (0, WaveY - 2, Width, BellH + 4); }
}
void Screen::updateWaves (const State& st) // the picture of a full hit, rendered by the real engine
{
    constexpr double fs = 24000;
    for (int c = 0; c < 2; ++c)
    {
        State s = st; s.gl (gMaster) = 0; s.ch (c, pMute) = 0; s.ch (c, pSense) = 5; s.ch (c, pPan) = 0; s.ch (c, pOutput) = 7;
        length[c] = (float) juce::jlimit (0.12, 1.6, decaySec (s.ch (c, pDecay) * 0.1, s.ch (c, pTune) * 0.1) * 1.1);
        const int n = (int) (length[c] * fs); std::vector<float> L ((size_t) n), R ((size_t) n);
        auto e = std::make_unique<Engine>(); e->prepare (fs); e->setState (s); e->hit (c, 1.0f); e->render (L.data(), R.data(), n);
        float peak = 0.02f; for (float v : L) peak = juce::jmax (peak, std::abs (v));
        // the time axis is stretched at the start, where the zap happens: x = sqrt (t)
        wave[c].assign ((size_t) WaveW * 2 - 4, {}); const int total = WaveW * 2 - 4; auto at = [n, total] (int i) { const double u = (double) i / total; return juce::jmin (n - 1, (int) (u * u * n)); };
        for (int i = 0; i < total; ++i) { const int a0 = at (i), b0 = juce::jmax (a0 + 1, at (i + 1)); float lo = L[(size_t) a0], hi = lo; for (int k = a0; k < juce::jmin (n, b0 + 1); ++k) { lo = juce::jmin (lo, L[(size_t) k]); hi = juce::jmax (hi, L[(size_t) k]); } wave[c][(size_t) i] = { lo / peak, hi / peak }; }
    }
}
void Screen::hit (int c) { bellFrom[c] = bellPose (c).angle; rungAt[c] = juce::Time::getMillisecondCounterHiRes(); hitAt[c] = juce::Time::getMillisecondCounterHiRes(); startTimerHz (40); }
float Screen::playPosition (int c) const
{
    if (hitAt[c] < 0) return -1;
    const double t = (juce::Time::getMillisecondCounterHiRes() - hitAt[c]) / 1000.0 / length[c]; return t >= 1 ? -1.0f : (float) std::sqrt (juce::jmax (0.0, t));
}
BellPose Screen::bellPose (int c) const
{
    BellPose b; b.x = (float) (c * Second + BellX) + BellW * 0.5f; b.number = c + 1; const float tune = juce::jlimit (0.0f, 1.0f, shown.ch (c, pTune) / 10); b.size = juce::jmap (tune, 1.06f, 0.86f); b.top = (float) WaveY + 78 - 57 * b.size;
    const int mode = (int) shown.ch (c, pMode); b.rough = juce::jmin (1.0f, shown.ch (c, xNoise) + (mode == 5 ? 1.0f : mode == 4 ? 0.5f : 0.0f));
    if (shown.ch (c, pMute) > 0.5f) { b.alpha = 0.35f; return b; }
    b.alpha = (int) shown.gl (gPlay) == 2 - 2 * c ? 0.55f : 1.0f;
    if (! proc.bells) return b;
    const double since = rungAt[c] < 0 ? 99.0 : (juce::Time::getMillisecondCounterHiRes() - rungAt[c]) / 1000.0; if (since > bellTime (c)) return b;
    const float s = (float) since, fade = std::exp (-4.0f * s / bellTime (c)), speed = juce::jmap (tune, 9.0f, 17.0f), dir = c == 0 ? 1.0f : -1.0f;
    b.angle = dir * 0.34f * std::sin (s * speed) * fade + bellFrom[c] * std::exp (-s * 25); b.clapper = -dir * 0.62f * std::sin (s * speed - 0.9f) * fade * juce::jmin (1.0f, s * 12);
    if (const float pos = playPosition (c); pos >= 0) { const auto& w = wave[c]; const size_t at = (size_t) (pos * (float) (w.size() - 1)); for (size_t i = at > 12 ? at - 12 : 0; i < juce::jmin (w.size(), at + 13); ++i) b.ring = juce::jmax (b.ring, w[i].second, -w[i].first); b.ring = juce::jmin (1.0f, b.ring); }
    return b;
}
void Screen::timerCallback()
{
    bool any = false;
    for (int c = 0; c < 2; ++c) // only what moves is drawn again
    {
        bool moves = hitAt[c] >= 0; if (playPosition (c) < 0) hitAt[c] = -1;
        if (rungAt[c] >= 0) { moves = true; if (juce::Time::getMillisecondCounterHiRes() - rungAt[c] >= bellTime (c) * 1000.0) rungAt[c] = -1; }
        any |= moves; if (moves && ! browser->isVisible()) repaint (c * Second, WaveY - 2, BellX + BellW + 2, BellH + 4);
    }
    if (! any) stopTimer();
}
void Screen::typeValue (int index)
{
    typing = std::make_unique<juce::TextEditor>(); addAndMakeVisible (*typing); typing->toFront (true); touch (index); auto& p = proc.param (index);
    typing->setFont (screenFont (20)); typing->setBounds (channelOf (index) == 1 ? Second + 398 : BellX, 7, BellW, 24); typing->setText (p.getCurrentValueAsText(), false); typing->selectAll(); typing->grabKeyboardFocus();
    const juce::Component::SafePointer<Screen> self (this); auto close = [self] { juce::MessageManager::callAsync ([safe = self] { if (safe != nullptr) { safe->typing.reset(); safe->repaint(); } }); };
    typing->onReturnKey = [this, index, close] { auto& q = proc.param (index); q.beginChangeGesture(); q.setValueNotifyingHost (q.getValueForText (typing->getText())); q.endChangeGesture(); close(); };
    typing->onEscapeKey = close; typing->onFocusLost = close;
}
void Screen::paint (juce::Graphics& g)
{
    for (int c = 0; c < 2; ++c)
    {
        juce::Graphics::ScopedSaveState half (g); g.setOrigin (c * Second, 0); g.reduceClipRegion (0, 0, Half, Height); g.fillAll (screenBg);
        const bool mute = shown.ch (c, pMute) > 0.5f, chosen = (int) shown.gl (gPlay) != 2 - 2 * c; const float bright = mute ? 0.25f : chosen ? 1.0f : 0.45f; // not chosen: the keys leave it out
        word (g, "CHANNEL " + juce::String (c + 1), 12, 19, 22, theme::name);
        { // the control under the hand
            const auto& p = proc.param (touched[c]); const bool onOff = touched[c] < 2 * NumP && touched[c] % NumP == pMute;
            const auto v = onOff ? juce::String (p.value() > 0.5f ? "OFF" : "ON") : p.getCurrentValueAsText().replace ("  ", " ").toUpperCase().replace (" HZ", " Hz").replace (" KHZ", " kHz").replace (" MS", " ms").replace (" DB", " dB").replace (" ST", " st").replace (" OCT", " oct"), n = juce::String (onOff ? "CHANNEL" : p.def.label);
            const auto f = screenFont (22); const float right = Half - (c ? 106.0f : 13.0f); if (c && turns->over >= 0) word (g, turns->over ? "REDO" : "UNDO", right, 19, 22, curve, juce::Justification::centredRight); else { const float wv = textWidth (f, v); word (g, v, right - wv, 19, 22, curve); if (const float wn = textWidth (f, n); wn + wv + 8 < 180) word (g, n, right - 8 - wv - wn, 19, 22, theme::name); }
        }
        // waveform
        const float x0 = WaveX, y0 = WaveY, w0 = WaveW, h0 = WaveH, mid = y0 + h0 / 2, amp = 46;
        g.setColour (grid.withAlpha (0.7f)); for (int i = 1; i < 6; ++i) g.fillRect (x0 + w0 * (float) i / 6, y0, 0.8f, h0); g.setColour (grid); g.drawRect (x0, y0, w0, h0, 1.0f);
        g.setColour (zero); for (float x = x0 + 2; x < x0 + w0 - 6; x += 12) g.fillRect (x, mid - 0.5f, 7.0f, 1.0f);
        if (! wave[c].empty())
        {
            juce::RectangleList<float> core[2], halo[2]; const float ox = x0 + 1, pos = playPosition (c); const auto head = (size_t) (juce::jmax (0.0f, pos) * (float) wave[c].size()); float pa = 0, pb = 0; const bool playing = pos >= 0;
            for (size_t i = 0; i < wave[c].size(); ++i)
            {
                float a = wave[c][i].first, b = wave[c][i].second; const float a0 = a, b0 = b; if (i) { a = juce::jmin (a, pb); b = juce::jmax (b, pa); } pa = a0; pb = b0;
                const float top = mid - b * amp - 0.7f, h = (b - a) * amp + 1.4f; const size_t part = playing && i > head ? 1 : 0; core[part].addWithoutMerging ({ ox + (float) i * 0.5f, top, 0.8f, h }); halo[part].addWithoutMerging ({ ox + (float) i * 0.5f, top - 2.5f, 0.5f, h + 5 });
            }
            g.setColour (hot.withAlpha (0.22f * bright)); g.fillRectList (halo[0]); g.setColour (hot.withAlpha (bright)); g.fillRectList (core[0]);
            g.setColour (hot.withAlpha (0.30f * bright)); g.fillRectList (core[1]); // still to come
            if (playing) // the dot rides on the curve; where the curve is a solid block, on its upper edge
            {
                const auto& w = wave[c][juce::jmin (head, wave[c].size() - 1)]; const float v = w.second - w.first > 0.45f ? w.second : 0.5f * (w.first + w.second), hx = ox + (float) head * 0.5f, hy = mid - v * amp;
                g.setColour (curve.withAlpha (0.75f)); g.fillRect (hx - 0.75f, y0, 1.5f, h0); g.setColour (curve.withAlpha (0.30f)); g.fillEllipse (hx - 9, hy - 9, 18, 18); g.setColour (curve); g.fillEllipse (hx - 4.5f, hy - 4.5f, 9, 9);
            }
        }
        if (mute) { g.setColour (screenBg); g.fillRect (x0 + w0 / 2 - 24, mid - 12, 48.0f, 24.0f); word (g, "OFF", x0 + w0 / 2 - 14, mid, 24, hot); }
        // bell
        { const juce::Rectangle<int> b (BellX, WaveY, BellW, BellH); juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (b); g.setColour (grid.withAlpha (0.35f)); for (int i = 1; i < 8; ++i) g.fillRect ((float) (BellX + i * 19), (float) WaveY, 0.8f, (float) BellH); for (int i = 1; i < 7; ++i) g.fillRect ((float) BellX, (float) WaveY + (float) i * 19.7f, (float) BellW, 0.8f); g.setColour (grid); g.drawRect (b, 1); auto pose = bellPose (c); pose.x -= (float) (c * Second); paintBell (g, pose); }
        // values
        auto val = [this, c] (int p) { return juce::String (formatValue (channelDefs()[(size_t) p], shown.ch (c, p))); };
        auto pairs = [&g] (std::initializer_list<std::pair<const char*, juce::String>> l, float y) { float x = 12; for (auto& i : l) { x += word (g, i.first, x, y, 17, theme::name) + 5; x += word (g, i.second, x, y, 17, curve) + 11; } };
        const bool sweep = shown.ch (c, pSwRange) > 0.005f, lfo = shown.ch (c, pLfoDepth) > 0.005f;
        pairs ({ { "MODE", val (pMode).substring (0, 1) }, { "TUNE", val (pTune) }, { "DECAY", val (pDecay) }, { "WIDTH", val (pWidth) }, { "OUT", val (pOutput) } }, 151);
        pairs ({ { "SWEEP", (int) shown.ch (c, pMode) == 3 ? juce::String ("BY HIT") : sweep ? val (pSwDir).toUpperCase() + " " + val (pSwRange) : juce::String ("OFF") }, { "LFO", lfo ? juce::String ((int) shown.ch (c, pLfoWave) == kSquare ? "SQR " : "TRI ") + val (pLfoSpeed) + " " + val (pLfoDepth) : juce::String ("OFF") }, { "S/H", val (pSH).toUpperCase() } }, 168);
    }
}
void Screen::paintOverChildren (juce::Graphics& g)
{
    for (int c = 0; c < 2; ++c)
    {
        g.setColour (juce::Colours::black.withAlpha (0.32f)); for (int y = 0; y < Height; y += 3) g.fillRect ((float) (c * Second), (float) y, (float) Half, 1.0f);
        juce::ColourGradient sheen (juce::Colours::white.withAlpha (0.055f), (float) (c * Second), 0, juce::Colours::white.withAlpha (0.0f), (float) (c * Second) + Half * 0.55f, (float) Height, false); g.setGradientFill (sheen); g.fillRect (c * Second, 0, 474, Height); // further right it is clear
    }
}
