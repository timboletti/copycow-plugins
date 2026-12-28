#include "PluginEditor.h"
#include "ui/Glyphs.h"
using namespace theme;
using namespace zap;

// ---------------------------------------------------------------- printed parts of the front panel
static void bracket (juce::Graphics& g, float x0, float x1, float y, const juce::String& t, float size)
{
    const float w = handWidth (t, size) + 14, m = (x0 + x1) / 2; g.setColour (label);
    if (x1 - x0 > w + 10) { for (float x : { x0, x1 }) g.fillRect (x - 0.65f, y - 0.65f, 1.3f, 7.0f); g.fillRect (x0, y - 0.65f, m - w / 2 - x0, 1.3f); g.fillRect (m + w / 2, y - 0.65f, x1 - m - w / 2, 1.3f); }
    handText (g, t, m, y, size, label);
}
void ZapEditor::Backdrop::paint (juce::Graphics& g)
{
    drawCasing (g, Assets::Panel, fade, getLocalBounds().toFloat());
    // name, line below it, name plate: places and sizes from the design pack
    const auto tb = assets().title->getDrawableBounds(); const float titleH = 41.0f, titleW = titleH * tb.getWidth() / tb.getHeight();
    assets().title->drawWithin (g, { 40, 25, titleW, titleH }, juce::RectanglePlacement::centred, 1.0f);
    handText (g, "ZAPPEL BEEPLE BLUB BLUB BOINK", 40, 83, 27, ink, juce::Justification::left);
    const juce::Rectangle<float> print (1198, 36, 174, 46); assets().badgeEdge->drawWithin (g, print.translated (0, 1), juce::RectanglePlacement::centred, 0.55f); assets().badge->drawWithin (g, print, juce::RectanglePlacement::centred, 1.0f);
    inkText (g, "SIZE", panel::SizeX[0] - 20, panel::FootY, 22); inkText (g, "LOOKS", panel::LookX[0] - 20, panel::FootY, 22); inkText (g, "MOD", panel::ModX - 32, panel::FootY, 22);

    for (int c = 0; c < 2; ++c)
    {
        const float y = c == 0 ? 408.0f : 548.0f;
        bracket (g, 586, 770, y + 15, "SWEEP", 17); bracket (g, 818, 1016, y + 15, "LFO", 17);
    }
    auto col = [] (int i) { return 82.0f + (float) i * 71.9f; };
    struct B { int a, b; const char* t; float y; };
    for (auto& b : { B { 2, 8, "OSCILLATORS", 708 }, B { 9, 10, "PUNCH", 708 }, B { 11, 15, "ENVELOPE", 708 }, B { 0, 4, "SECOND FILTER", 812 }, B { 5, 9, "LFO 2", 812 }, B { 10, 11, "S/H", 812 }, B { 12, 14, "ANALOG", 812 } }) bracket (g, col (b.a) - 22, col (b.b) + 22, b.y, b.t, 16);
    bracket (g, 1258, 1388, 708, "MASTER", 16);
    for (auto& i : panel::items) if (i.kind == panel::Kind::Button) handText (g, i.label, i.x, i.labelY, juce::String (i.id) == "random" ? 26.0f : i.y > 660 ? 17.0f : 19.0f, label);
}

void ZapEditor::Legends::paint (juce::Graphics& g) // above the switches, whose levers cast shadows
{
    for (int c = 0; c < 2; ++c)
    {
        const float cy = c == 0 ? 474.0f : 614.0f;
        handText (g, "UP", 738, cy - 31, 14, label); handText (g, "DOWN", 738, cy + 32, 14, label); handText (g, "OFF", 773, cy, 13, label); handText (g, "OFF", 1013, cy, 13, label);
        const juce::PathStrokeType st (1.7f); juce::Path q; float x = 980, yy = cy - 31; q.startNewSubPath (x - 9, yy + 4); q.lineTo (x - 9, yy - 4); q.lineTo (x, yy - 4); q.lineTo (x, yy + 4); q.lineTo (x + 9, yy + 4);
        yy = cy + 32; q.startNewSubPath (x - 10, yy + 4); q.lineTo (x - 4, yy - 5); q.lineTo (x + 4, yy + 4); q.lineTo (x + 10, yy - 5); g.setColour (label); g.strokePath (q, st);
    }
    struct T { const char* id; const char* up; const char* down; };
    for (auto& t : { T { "play", "1", "2" }, T { "gate", "ON", "" }, T { "lfo2_sync", "ON HIT", "FREE" }, T { "sh_mode", "LFO SPEED", "HIT" }, T { "c1_sh", "ON", "" }, T { "c2_sh", "ON", "" }, T { "c1_mute", "ON", "OFF" }, T { "c2_mute", "ON", "OFF" } })
        for (auto& i : panel::items) if (juce::String (i.id) == t.id) { handText (g, t.up, i.x, i.y - 29, 12.5f, label); handText (g, t.down, i.x, i.y + 28, 12.5f, label); if (juce::String (i.id) == "play") handText (g, "1+2", i.x + 33, i.y, 12.5f, label); }
}

// ---------------------------------------------------------------- editor
ZapEditor::ZapEditor (ZapProcessor& p) : AudioProcessorEditor (p), proc (p), ctx { p, {}, {}, {}, {} }
{
    setLookAndFeel (&look); tips.setLookAndFeel (&look);
    addAndMakeVisible (content); content.setBounds (0, 0, W, H); backdrop.setBounds (0, 0, W, H); content.addAndMakeVisible (backdrop);
    ctx.onTouch = [this] (int i) { if (screen != nullptr) screen->touch (i); }; ctx.onGrab = [this] (int i) { if (channelOf (i) >= 0 && ! defOf (i).ext) choose (channelOf (i)); }; ctx.partner = [this] (int i) { const int c = channelOf (i); return c >= 0 && defOf (i).ext && (int) proc.param (glParam (gPlay)).value() == 1 ? chParam (1 - c, i % NumP) : -1; }; ctx.onTypeValue = [this] (int i) { screen->showBrowser (false); screen->typeValue (i); };
    screen = std::make_unique<Screen> (ctx, [this] { askSave(); }, [this] (juce::String t, juce::String s, std::function<void (juce::String)> f) { askText (t, s, std::move (f)); }, [this] (bool on) { setLockMode (on); });
    content.addAndMakeVisible (*screen);
    for (int c = 0; c < 2; ++c) { extPage[c].setBounds (0, 0, W, H); extPage[c].setInterceptsMouseClicks (false, true); content.addChildComponent (extPage[c]); }

    auto put = [this] (std::unique_ptr<RedButton>& b, const panel::Item& i, const juce::String& tip) { b = std::make_unique<RedButton> (i); b->setTooltip (tip); content.addAndMakeVisible (*b); };
    for (auto& i : panel::items) // the layout table decides what exists and where
    {
        const juce::String id (i.id); auto cell = [&] (int index, juce::Component& parent) { cells.push_back (std::make_unique<ParamCell> (ctx, index, &i)); parent.addAndMakeVisible (*cells.back()); };
        if (i.kind == panel::Kind::Led)
        {
            auto l = std::make_unique<Led> (i); content.addAndMakeVisible (*l);
            meter[id.substring (5, 6).getIntValue()][id.getTrailingIntValue()] = std::move (l);
        }
        else if (id == "modsw") { modLever = std::make_unique<ModLever> (i); modLever->onClick = [this] { openDrawer (! proc.drawerOpen); }; content.addAndMakeVisible (*modLever); }
        else if (id == "hit1" || id == "hit2") { const int c = id.getTrailingIntValue() - 1; put (hit[c], i, "Hit channel " + juce::String (c + 1) + ". Lower on the button hits harder."); hit[c]->onStrike = [this, c] (float y) { proc.triggerFromGui (c, 0.2f + 0.8f * y); choose (c); }; }
        else if (id == "sel1" || id == "sel2") { const int c = id.getTrailingIntValue() - 1; put (sel[c], i, "Channel " + juce::String (c + 1) + " in or out: what the keys play and the lower plate edits. Same as the CHANNEL switch."); sel[c]->onClick = [this, c] { toggleChannel (c); }; }
        else if (id == "random") { put (bRandom, i, "Roll a new sound with the randomizer settings on the screen."); bRandom->onClick = [this] { proc.randomize(); }; }
        else if (id == "rnd1" || id == "rnd12" || id == "rnd2")
        {
            const int k = id == "rnd1" ? 0 : id == "rnd12" ? 1 : 2; put (bRoll[k], i, k == 1 ? juce::String ("RANDOM rolls both channels.") : "RANDOM rolls channel " + juce::String (k / 2 + 1) + " only.");
            bRoll[k]->onClick = [this, k] { proc.request.channel[0] = k != 2; proc.request.channel[1] = k != 0; proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); screen->sync(); };
        }
        else if (id == "undo") { put (bUndo, i, "Back to the sound before the last RANDOM or preset change. Works many steps back."); bUndo->onClick = [this] { proc.undo(); }; }
        else if (id == "save") { put (bSave, i, "Save this sound as a preset."); bSave->onClick = [this] { askSave(); }; }
        else if (const int ix = indexOfId (id.toStdString()); ix >= 0) cell (ix, content);
        else for (int c = 0; c < 2; ++c) { const int e = indexOfId ((c == 0 ? "c1_" : "c2_") + id.toStdString()); jassert (e >= 0); if (e >= 0) cell (e, extPage[c]); }
    }
    for (int c = 0; c < 2; ++c) { tag[c] = std::make_unique<ChannelTag> (c); tag[c]->onClick = [this, c] { toggleChannel (c); }; content.addAndMakeVisible (*tag[c]); }
    legends.setBounds (0, 0, W, H); content.addAndMakeVisible (legends);
    arcs = std::make_unique<ModArcs> (ctx); content.addAndMakeVisible (*arcs);
    sizeWord.setBounds (36, juce::roundToInt (panel::FootY) - 17, 54, 34); sizeWord.setTooltip ("Standard window size, 90 %."); sizeWord.onClick = [this] { stepSize (0); }; content.addAndMakeVisible (sizeWord);
    badgeTip.setBounds (1170, 26, 230, 66); badgeTip.setTitle ("Version"); badgeTip.setTooltip ("ELECTRIC-COWBELL " JucePlugin_VersionString); content.addAndMakeVisible (badgeTip);
    for (int k = 0; k < 2; ++k) { bSize[k] = std::make_unique<FootButton> (k == 0 ? glyphs::minus : glyphs::plus, 17.0f, panel::SizeX[k], 32.0f, k == 0 ? "Smaller" : "Larger", k == 0 ? "Smaller window." : "Larger window."); bSize[k]->onClick = [this, k] { stepSize (k == 0 ? -1 : 1); }; content.addAndMakeVisible (*bSize[k]); }
    static const char* const lookName[] = { "Metal", "Wood", "Cowhide and leather" }; static const char* const digit[] = { glyphs::one, glyphs::two, glyphs::three };
    for (int k = 0; k < 3; ++k) { bLook[k] = std::make_unique<FootButton> (digit[k], 11.0f, panel::LookX[k], 32.0f, lookName[k], lookName[k]); bLook[k]->onClick = [this, k] { proc.setLook (k); timerCallback(); }; content.addAndMakeVisible (*bLook[k]); }
    milkshake = std::make_unique<Milkshake> (ctx); milkshake->setTopLeftPosition (0, H + milk::Gap); content.addChildComponent (*milkshake);
    map = std::make_unique<MapLayer> (ctx, [this] (int c) { setExtChannel (c); map->setShown (c); }); content.addChildComponent (*map); ctx.onMap = [this] (int m) { setMapping (m); };
    setExtChannel (0); proc.stateChanged.addChangeListener (this); screen->sync();
    const float startScale = proc.uiScale; // resizing below would overwrite it
    setResizable (true, true); milkshake->setVisible (proc.drawerOpen); fade.from = fade.to = proc.look; resizeTo (startScale);
    showCasing(); timerCallback(); startTimerHz (30);
    updates.attach (content, badgeTip, screen->getBounds(), theme::assets().screen, "electric-cowbell", "ELECTRIC-COWBELL", JucePlugin_VersionString);
}
ZapEditor::~ZapEditor() { proc.stateChanged.removeChangeListener (this); tips.setLookAndFeel (nullptr); setLookAndFeel (nullptr); }
void ZapEditor::resized() { const float s = (float) getWidth() / (float) W; content.setTransform (juce::AffineTransform::scale (s)); proc.uiScale = s; }
void ZapEditor::showCasing()
{
    backdrop.fade = fade; backdrop.repaint(); milkshake->setCasing (fade); modLever->set (proc.drawerOpen, fade.look());
    for (auto& row : meter) for (auto& l : row) l->setLook (fade.look());
}
void ZapEditor::resizeTo (float scale)
{
    const int h = contentHeight(); scale = juce::jlimit (0.38f, 2.0f, scale); content.setSize (W, h);
    getConstrainer()->setFixedAspectRatio ((double) W / h); setResizeLimits (W * 38 / 100, h * 38 / 100, W * 2, h * 2);
    setSize (juce::roundToInt ((float) W * scale), juce::roundToInt ((float) h * scale));
}
void ZapEditor::openDrawer (bool open)
{
    if (open == proc.drawerOpen) return;
    setMapping (-1); float scale = proc.uiScale; proc.drawerOpen = open;
    if (open) // the open device is tall: shrink it to fit the screen, and go back when it closes
    {
        closedScale = 0; if (const auto* d = juce::Desktop::getInstance().getDisplays().getDisplayForRect (getScreenBounds())) { const float fits = juce::jmax (0.38f, std::floor ((float) (d->userArea.getHeight() - 40) / (float) contentHeight() * 50.0f) / 50.0f); if (scale > fits) { closedScale = scale; autoScale = scale = fits; } }
    }
    else if (closedScale > 0 && std::abs (scale - autoScale) < 0.01f) scale = closedScale;
    milkshake->setVisible (open); modLever->set (open, fade.look()); resizeTo (scale);
    proc.updateHostDisplay (juce::AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true));
}
void ZapEditor::stepSize (int d)
{
    static const int steps[] = { 50, 60, 70, 80, 90, 100, 115, 130, 150 }; const int now = juce::roundToInt (proc.uiScale / ZapProcessor::fullSize * 100); int next = d == 0 ? 90 : now;
    if (d == 0) {} else if (d > 0) { for (int s : steps) if (s > now + 1) { next = s; break; } } else for (int s : steps) if (s < now - 1) next = s;
    closedScale = 0; resizeTo ((float) next / 100.0f * ZapProcessor::fullSize);
}
void ZapEditor::setMapping (int m)
{
    if (m == ctx.mapping) m = -1;
    ctx.mapping = m; if (m >= 0) { screen->showBrowser (false); map->start (m, extChannel); } else { map->setVisible (false); map->giveAwayKeyboardFocus(); } // the computer keyboard goes back to the host
}
void ZapEditor::setExtChannel (int c) { extChannel = c; for (int i = 0; i < 2; ++i) extPage[i].setVisible (i == c); }
void ZapEditor::toggleChannel (int c)
{
    auto& p = proc.param (glParam (gPlay)); const int now = (int) p.value(), next = now == 1 ? 2 - 2 * c : now == 2 * c ? now : 1; // 0: channel 1, 1: both, 2: channel 2
    if (next != now) { p.beginChangeGesture(); p.setValueNotifyingHost (toNorm (p.def, (float) next)); p.endChangeGesture(); }
    setExtChannel (next == 1 ? c : next / 2);
}
void ZapEditor::choose (int c)
{
    auto& p = proc.param (glParam (gPlay)); setExtChannel (c);
    if ((int) p.value() != 1 && (int) p.value() != 2 * c) { p.beginChangeGesture(); p.setValueNotifyingHost (toNorm (p.def, 2.0f * (float) c)); p.endChangeGesture(); }
}
void ZapEditor::setLockMode (bool on) { screen->setLockButton (on); if (on) screen->showBrowser (false); forCells ([on] (ParamCell& c) { c.setLockMode (on); }); }
void ZapEditor::askText (juce::String title, juce::String start, std::function<void (juce::String)> done)
{
    auto* w = new juce::AlertWindow (title, {}, juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&look); w->addTextEditor ("n", start); w->addButton ("OK", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<ZapEditor> (this), w, done] (int r) { const auto t = w->getTextEditorContents ("n"); w->setLookAndFeel (nullptr); if (r == 1 && safe != nullptr) done (t); }), true);
}
void ZapEditor::askSave()
{
    auto* w = new juce::AlertWindow ("Save preset", {}, juce::MessageBoxIconType::NoIcon, this); w->setLookAndFeel (&look);
    w->addTextEditor ("n", proc.presetFactory ? juce::String() : proc.presetName, "Name"); auto cats = proc.presets.categories(); w->addComboBox ("c", cats, "Category"); w->getComboBoxComponent ("c")->setSelectedItemIndex (juce::jmax (0, cats.indexOf (proc.presetCategory)));
    w->addButton ("SAVE", 1, juce::KeyPress (juce::KeyPress::returnKey)); w->addButton ("CANCEL", 0, juce::KeyPress (juce::KeyPress::escapeKey));
    w->enterModalState (true, juce::ModalCallbackFunction::create ([safe = juce::Component::SafePointer<ZapEditor> (this), w] (int r)
    {
        const auto n = w->getTextEditorContents ("n").trim(), c = w->getComboBoxComponent ("c")->getText(); w->setLookAndFeel (nullptr);
        if (r != 1 || safe == nullptr) return;
        auto& pr = safe->proc;
        if (n.isEmpty()) { juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Not saved", "Give the preset a name first.", "OK", safe.getComponent()); return; }
        auto doSave = [safe, n, c] { if (safe != nullptr && ! safe->proc.savePreset (n, c)) juce::AlertWindow::showMessageBoxAsync (juce::MessageBoxIconType::NoIcon, "Not saved", "The preset folder is not writable:\n" + PresetManager::folder().getFullPathName(), "OK", safe.getComponent()); };
        const bool fac = pr.presets.indexOf (n, true) >= 0, usr = pr.presets.indexOf (n, false) >= 0;
        if (! fac && ! usr) { doSave(); return; }
        juce::AlertWindow::showOkCancelBox (juce::MessageBoxIconType::NoIcon, "Replace \"" + n + "\"?", fac ? "This is a factory preset. The browser can bring the original back." : "A preset with this name already exists.", "Replace", "Cancel", safe.getComponent(), juce::ModalCallbackFunction::create ([doSave] (int k) { if (k == 1) doSave(); }));
    }), true);
}
void ZapEditor::timerCallback()
{
    if (fade.to != proc.look) { fade.from = fade.to = proc.look; fade.mix = 1; showCasing(); } // at once, no cross-fade
    const auto s = proc.currentState(); const int play = (int) s.gl (gPlay); if (ctx.mapping < 0 && play != 1 && extChannel != play / 2) setExtChannel (play / 2);
    for (int c = 0; c < 2; ++c) sel[c]->tick (play == 1 || play == 2 * c ? 1.0f : 0.0f); // lit: channel selected
    screen->tick (s, extChannel); arcs->tick (s, extChannel); if (proc.drawerOpen) milkshake->tick (s); map->tick (s);
    for (int c = 0; c < 2; ++c)
    {
        const float struck = proc.hitMeter[c].exchange (0.0f); if (struck > 0) screen->hit (c);
        glow[c] = juce::jmax (struck, proc.envMeter[c].exchange (0.0f), glow[c] * 0.6f); hit[c]->tick (glow[c]);
        level[c] = juce::jmax (proc.outMeter[c].exchange (0.0f), level[c] * 0.84f); const float x = (juce::Decibels::gainToDecibels (level[c], -60.0f) + 42.0f) / 45.0f * 8.0f; for (int i = 0; i < 8; ++i) meter[c][i]->set (x - (float) i);
    }
    { const bool* r = proc.request.channel; const int k = r[0] && r[1] ? 1 : r[0] ? 0 : 2; for (int i = 0; i < 3; ++i) bRoll[i]->tick (i == k ? 1.0f : 0.0f); } // the chosen one stays lit
    bRandom->tick(); bUndo->tick(); bSave->tick();
    forCells ([&] (ParamCell& cp) // controls that have no effect right now are dimmed, but stay usable
    {
        const int i = cp.index, c = channelOf (i); bool on = true;
        if (c < 0) { if (i == glParam (gESrc)) on = (int) s.ch (0, pMode) == 4 || (int) s.ch (1, pMode) == 4; if (i == glParam (gNote1) || i == glParam (gNote2) || i == glParam (gNoteBoth)) on = (int) s.gl (gKeys) == 0; cp.setConnected (on); return; }
        const int p = i % NumP, mode = (int) s.ch (c, pMode); const bool osc2 = mode != 0 && mode != 5, hear2 = osc2 || (mode == 0 && s.ch (c, xMix) > 0);
        const bool sweepOn = mode != 3 && (int) s.ch (c, pSwDir) != 1, lfoOn = (int) s.ch (c, pLfoWave) != 1, sh = s.ch (c, pSH) > 0.5f, flt = s.ch (c, xFType) > 0.5f;
        switch (p)
        {
            case pSwSpeed: case pSwRange: on = sweepOn; break;
            case pLfoSpeed: on = lfoOn || sh; break;
            case pLfoDepth: on = lfoOn; break;
            case xWave1: case xMix: on = mode != 5; break;
            case xWave2: case xDetune: case xFM: on = mode != 5 && hear2; break;
            case xRelease: on = s.ch (c, xGate) > 0.5f; break;
            case xFCut: case xFRes: case xFDrive: case xFEnv: on = flt; break;
            case xSHMode: case xSHAmt: on = sh; break;
            default: break;
        }
        if (p != pMute && s.ch (c, pMute) > 0.5f) on = false; // channel switched off
        cp.setConnected (on);
    });
}
