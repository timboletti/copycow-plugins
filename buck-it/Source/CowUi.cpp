#include "CowUi.h"

namespace cowui
{
struct CowEditor::Knob : Component, SettableTooltipClient, copycow::ArrowTarget
{
    Knob (CowEditor& e, int i) : ed (e), index (i) { setMouseCursor (e.specs[(size_t) i].slide > 0 ? MouseCursor::LeftRightResizeCursor : MouseCursor::UpDownResizeCursor); setTitle (spec().mapName); setTooltip (spec().tip); }
    const KnobSpec& spec() const { return ed.specs[(size_t) index]; }
    RangedAudioParameter& param() const { return *ed.proc.apvts.getParameter (spec().id()); }
    bool hitTest (int x, int y) override { if (spec().slide > 0) return true; return Point<float> ((float) x, (float) y).getDistanceFrom (getLocalBounds().toFloat().getCentre()) <= spec().r; }
    void paint (Graphics& g) override
    {
        const float r = spec().r, w = jmax (3.6f, r * 0.12f), v = param().getValue(); const auto mid = getLocalBounds().toFloat().getCentre();
        if (spec().steps > 0)
        {
            const int f = roundToInt (jlimit (0.0f, 1.0f, drawn) * 48), z = spec().strip.getWidth() / 7; const auto b = Rectangle<float> (2 * spec().half, 2 * spec().half).withCentre (mid).toNearestInt();
            Path round; round.addEllipse (b.toFloat().reduced (0.5f)); g.reduceClipRegion (round); g.setImageResamplingQuality (Graphics::highResamplingQuality); g.setOpacity (1); g.drawImage (spec().strip, b.getX(), b.getY(), b.getWidth(), b.getHeight(), f % 7 * z, f / 7 * z, z, z);
            if (arrowOn) { const float hf = spec().half, a = degreesToRadians (-105.0f + 210.0f * (float) f / 48), t = 0.072f * hf; copycow::ArrowKeys::glowRing (g, mid, 1.02f * hf); Path l; l.addRectangle (-t * 0.5f, -0.69f * hf, t, 0.662f * hf); l.applyTransform (AffineTransform::rotation (a).translated (mid)); copycow::ArrowKeys::glow (g, l, t); }   // sitzt auf dem Strich im Bild
            return;
        }
        if (spec().slide > 0)   // im Code gezeichnet, darum ohne neue Bilder
        {
            const float L = spec().slide, x = mid.x - L * 0.5f + L * v; const auto slot = Rectangle<float> (L + 14, 8).withCentre (mid);
            g.setColour (Colours::white.withAlpha (0.35f)); g.fillRoundedRectangle (slot.expanded (1).translated (0, 1), 5); g.setGradientFill ({ Colour (0xff050508), 0, slot.getY(), Colour (0xff2a2a30), 0, slot.getBottom(), false }); g.fillRoundedRectangle (slot, 4);
            const auto cap = Rectangle<float> (15, 20).withCentre ({ x, mid.y }); g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (cap.expanded (1.5f).translated (1, 2), 4); g.setGradientFill ({ Colour (0xff4a4a52), 0, cap.getY(), Colour (0xff141418), 0, cap.getBottom(), false }); g.fillRoundedRectangle (cap, 3); g.setColour (Colours::white.withAlpha (0.18f)); g.drawRoundedRectangle (cap.reduced (0.5f), 3, 1);
            Path l; l.addRoundedRectangle (x - 1.4f, cap.getY() + 3.5f, 2.8f, 13, 1.4f); if (arrowOn) copycow::ArrowKeys::glow (g, l, 2.8f); else { g.setColour (cream); g.fillPath (l); } return;
        }
        Path p; p.addRoundedRectangle (-w * 0.5f, -0.64f * r, w, 0.35f * r, w * 0.5f); p.applyTransform (AffineTransform::rotation (degreesToRadians (-135.0f + 270.0f * v)).translated (mid));
        if (arrowOn) { copycow::ArrowKeys::glowRing (g, mid, r); copycow::ArrowKeys::glow (g, p, w); } else { g.setColour (cream); g.fillPath (p); }
    }
    void mouseDown (const MouseEvent&) override { held = &param(); start = raw = held->getValue(); lastY = 0; held->beginChangeGesture(); moved = false; tell(); }
    void mouseDrag (const MouseEvent& e) override
    {
        if (held == nullptr) return;
        if (spec().slide > 0) { const float x = (float) e.getDistanceFromDragStartX(); raw = jlimit (0.0f, 1.0f, raw + (x - lastY) / (e.mods.isShiftDown() ? 5.0f : 1.0f) / spec().slide); lastY = x; set (raw); return; }
        if (spec().steps > 0) { const float d = (float) (e.getDistanceFromDragStartX() - e.getDistanceFromDragStartY()), n = (float) spec().steps - 1; if (std::abs (d) > 6) moved = true; if (moved) set (std::round (jlimit (0.0f, 1.0f, start + d / 26 / n) * n) / n); return; }
        const float y = (float) -e.getDistanceFromDragStartY(); raw = jlimit (0.0f, 1.0f, raw + (y - lastY) / (e.mods.isShiftDown() ? 900.0f : 180.0f)); lastY = y; const float n = (float) spec().snap; set (n > 0 && ! e.mods.isShiftDown() ? std::round (raw * n) / n : raw);
    }
    void mouseUp (const MouseEvent&) override { if (held) { held->endChangeGesture(); if (! moved && spec().next) spec().next(); } held = nullptr; }
    void mouseDoubleClick (const MouseEvent&) override { if (spec().steps > 0) return; auto& p = param(); p.beginChangeGesture(); set (p.getDefaultValue()); p.endChangeGesture(); }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& d) override
    {
        auto& p = param(); const int n = spec().steps > 0 ? spec().steps - 1 : spec().snap; if (n > 0) { const auto now = Time::getMillisecondCounter(); if (std::abs (d.deltaY) < 0.02f || now - wheelAt < (spec().steps > 0 ? 250u : 90u)) return; wheelAt = now; }
        p.beginChangeGesture(); set (n > 0 ? (std::round (p.getValue() * (float) n) + (d.deltaY > 0 ? 1.0f : -1.0f)) / (float) n : p.getValue() + d.deltaY * 0.25f); p.endChangeGesture();
    }
    void arrow (int d, bool fine) override { const float s = ed.knobStep (index); set (copycow::ArrowKeys::next (param(), d, fine, s)); }
    RangedAudioParameter* arrowParameter() override { return &param(); }
    // Die Nase dreht sich weich in die neue Stellung
    void glide() { if (spec().steps == 0) return; const float want = param().getValue(); if (std::abs (want - drawn) < 0.002f) { if (! approximatelyEqual (want, drawn)) { drawn = want; repaint(); } return; } drawn += (want - drawn) * 0.45f; repaint(); }
    void set (float v) { v = jlimit (0.0f, 1.0f, v); if (! approximatelyEqual (v, param().getValue())) { param().setValueNotifyingHost (v); if (const auto id = spec().id(); id != "level" && id != "dice") ed.proc.dirty = true; } tell(); repaint(); }
    void tell() { ed.say (spec().mapName, ed.knobText (index)); }
    CowEditor& ed; int index; RangedAudioParameter* held = nullptr; float start = 0, raw = 0, lastY = 0, last = -1, drawn = 0; bool moved = false; uint32 wheelAt = 0;
};

struct CowEditor::Device : Component
{
    explicit Device (CowEditor& e) : ed (e)
    {
        setOpaque (true); for (int i = 0; i < 2; ++i) title[i] = vector (BinaryData::titel_svg, BinaryData::titel_svgSize); if (title[1]) title[1]->replaceColour (Colours::white, black);
        minis = vector (BinaryData::minis_svg, BinaryData::minis_svgSize); logo = vector (BinaryData::logo_svg, BinaryData::logo_svgSize);
    }
    void paint (Graphics& g) override
    {
        g.fillAll (Colour (0xff1d1e20)); g.setImageResamplingQuality (Graphics::highResamplingQuality); const int look = ed.proc.look; const Colour name = look == 3 ? black : Colours::white; const float fy = (float) ed.H - 29;
        g.drawImage (look == 3 ? ed.pics.fur : look == 2 ? ed.pics.wood : ed.pics.metal, getLocalBounds().toFloat());
        if (auto& t = title[look == 3 ? 1 : 0]) t->draw (g, 1.0f); if (minis) minis->draw (g, 1.0f); handText (g, ed.motto, 40, 84, 27, 0, name); if (logo) logo->drawWithin (g, { 918, 36, 174, 46 }, RectanglePlacement::centred, 1.0f);
        handText (g, "SIZE", 88, fy, 22, 2, name, 0.5f); handText (g, "LOOKS", 563, fy, 22, 2, name, 0.5f); g.setOpacity (1.0f);
        ed.paintPanel (g); for (auto& s : ed.specs) handText (g, s.label(), s.x + s.shift, s.labelY, s.font, 1, ink, s.font < 20 ? 0.45f : 0.6f);
    }
    CowEditor& ed; std::unique_ptr<Drawable> title[2], minis, logo; OwnedArray<Knob> knobs; OwnedArray<Press> presses;
};

//==============================================================================
CowEditor::CowEditor (BuckProcessor& p, int height, String n, String m, Pictures a) : AudioProcessorEditor (p), proc (p), H (height), title (n), motto (m), pics (a)
{
    if (proc.look == 0) { ApplicationProperties ap; ap.setStorageParameters (prefs()); proc.look = jlimit (1, 3, ap.getUserSettings()->getIntValue ("look", 1)); }
    device = std::make_unique<Device> (*this); addAndMakeVisible (*device); device->setBounds (0, 0, W, H); setResizable (false, false); tooltips.setLookAndFeel (&tipLook); arrows.attach (*this);
}
CowEditor::~CowEditor() { stopTimer(); tooltips.setLookAndFeel (nullptr); }
void CowEditor::attachLamp (copycow::UpdateLamp& u, const String& folder) { u.attach (*device, *badge, screen->getBounds().reduced (3), pixelFace(), folder, title, JucePlugin_VersionString); }
void CowEditor::setScreen (std::unique_ptr<Screen> s, int y) { screen = std::move (s); device->addAndMakeVisible (*screen); screen->setBounds (40, y, SW, screen->h); screenY = y;
    userUi = std::make_unique<copycow::UserPresetsUi> (proc.user, pixelFace()); auto& u = *userUi; device->addAndMakeVisible (u); u.setBounds (screen->getBounds()); u.list = { Screen::listX, 38, Screen::listW, (float) screen->h - 46 }; u.barRight = SW - 90; u.barY = 7; u.columns = screen->userCols; u.resized(); dropTo = &u;
    u.isDirty = [this] { return proc.dirty; }; u.openUser = [this] { screen->browser = true; screen->bank = -1; screen->browsing(); };
    u.changed = [this] { proc.history.poke(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); if (std::exchange (proc.freshUser, false)) proc.audition(); screen->repaint(); if (screen->browser && ! userUi->formOpen()) screen->focus(); };
    screen->browsing = [this] { userUi->show (screen->browser, screen->bank < 0); };
    screen->turnUser = [this] { userUi->show (true, false); userUi->show (true, true); };   // beim Betreten der Gruppe schlaegt der Baustein die Seite mit dem gewaehlten Preset auf
    screen->focus = [this] { listKeys = true; if (isShowing() && ! userUi->formOpen() && ! hasKeyboardFocus (false)) grabKeyboardFocus(); };
}
bool CowEditor::keyPressed (const KeyPress& k)
{
    if (screen == nullptr || ! screen->browser || userUi->formOpen() || arrows.selected() != nullptr) return false;   // ein gewaehlter Regler geht vor
    const auto m = k.getModifiers(); if (m.isCommandDown() || m.isCtrlDown() || m.isAltDown()) return false; auto is = [&k] (int code) { return k.isKeyCode (code); };
    const int dx = is (KeyPress::rightKey) ? 1 : is (KeyPress::leftKey) ? -1 : 0, dy = is (KeyPress::downKey) ? 1 : is (KeyPress::upKey) ? -1 : 0; const bool shut = is (KeyPress::escapeKey) || is (KeyPress::returnKey);
    if (dx == 0 && dy == 0 && ! shut) return false; if (userUi->asking()) { if (is (KeyPress::escapeKey)) userUi->press (copycow::UserPresetsUi::keep); return true; }   // DELETE fragt gerade
    if (shut) { screen->browser = false; screen->browsing(); screen->repaint(); } else screen->go (dx, dy, m.isShiftDown()); return true;
}
void CowEditor::place (Component& c, Rectangle<int> r) { device->addAndMakeVisible (c); c.setBounds (r); }
void CowEditor::addKnob (KnobSpec s) { specs.push_back (std::move (s)); }
Press* CowEditor::addPress (Rectangle<int> r, const String& n, std::function<void()> f, const String& tip) { auto* b = device->presses.add (new Press (n, std::move (f))); b->setTooltip (tip.isEmpty() ? n : tip); b->setBounds (r); device->addAndMakeVisible (b); return b; }
void CowEditor::redraw() { device->repaint(); }
void CowEditor::redraw (Rectangle<int> r) { device->repaint (r); }
void CowEditor::finish()
{
    for (int i = 0; i < (int) specs.size(); ++i) { auto& s = specs[(size_t) i]; auto* k = device->knobs.add (new Knob (*this, i)); device->addAndMakeVisible (k); k->setBounds (Rectangle<float> (s.x - s.r, s.y - s.r, 2 * s.r, 2 * s.r).expanded (s.steps > 0 ? s.half - s.r : 6).toNearestInt()); if (s.slide > 0) k->setBounds (Rectangle<float> (s.slide + 24, 28).withCentre ({ s.x, s.y }).toNearestInt()); k->drawn = k->param().getValue(); }
    const int fy = H - 29; addPress ({ 30, fy - 17, 60, 34 }, "90 %", [this] { proc.sizePercent = 90; applySize(); say ("SIZE", "90%"); }, "Back to 90 %"); addPress ({ 92, fy - 17, 32, 34 }, "Smaller", [this] { stepSize (-1); }); addPress ({ 124, fy - 17, 32, 34 }, "Bigger", [this] { stepSize (1); });
    badge = addPress ({ 890, 26, 230, 66 }, title + " " + JucePlugin_VersionString, {}); badge->setMouseCursor (MouseCursor::NormalCursor);
    const char* looks[] = { "Metal", "Wood", "Cowhide" }; for (int i = 0; i < 3; ++i) addPress ({ 567 + 32 * i, fy - 17, 32, 34 }, looks[i], [this, i] { setLook (i + 1); });
    applySize(); startTimerHz (40);
}
void CowEditor::light (Graphics& g, Rectangle<float> r, float amount, bool round, float spread)
{
    if (amount < 0.02f) return; Graphics::ScopedSaveState save (g); const Colour red (255, 40, 20);
    if (spread > 0) { const auto c = r.getCentre(); ColourGradient q (red.withAlpha (0.45f * amount), c, red.withAlpha (0.0f), c.translated (r.getWidth() * 0.5f + spread, 0), true); q.addColour (0.55, red.withAlpha (0.4f * amount)); g.setGradientFill (q); g.fillEllipse (r.expanded (spread)); }
    Path clip; if (round) clip.addEllipse (r); else clip.addRectangle (r); g.reduceClipRegion (clip); g.setOpacity (jmin (1.0f, amount)); g.drawImage (pics.lit, Rectangle<float> (0, 0, (float) W, (float) H));
}
void CowEditor::resized() { if (device) device->setTransform (AffineTransform::scale ((float) proc.sizePercent / 100.0f)); }
void CowEditor::applySize() { setSize (roundToInt (W * proc.sizePercent / 100.0), roundToInt (H * proc.sizePercent / 100.0)); resized(); }
void CowEditor::stepSize (int dir) { int i = 0; while (i < numElementsInArray (sizes) - 1 && sizes[i] < proc.sizePercent) ++i; proc.sizePercent = sizes[jlimit (0, numElementsInArray (sizes) - 1, i + dir)]; applySize(); say ("SIZE", String (proc.sizePercent) + "%"); }
void CowEditor::setLook (int l) { proc.look = l; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("look", l); a.saveIfNeeded(); device->repaint(); }
void CowEditor::tag (Graphics& g, const String& t, float x, float y)
{
    const auto f = tim (18); GlyphArrangement a; float at = 0; for (int i = 0; i < t.length(); ++i) { const String c = t.substring (i, i + 1); a.addLineOfText (f, c, at, 0); at += widthOf (f, c) + 1.5f; }
    Path p; a.createPath (p); const auto b = p.getBounds(); const Rectangle<float> r (x, y, b.getWidth() + 22, 23);
    g.setColour (Colours::black.withAlpha (0.2f)); g.fillRoundedRectangle (r.translated (1, 2).expanded (1), 3); g.setColour (Colours::black.withAlpha (0.3f)); g.fillRoundedRectangle (r.translated (1, 1.5f), 2);
    g.setGradientFill (ColourGradient (Colour (0xff2a272d), 0, r.getY(), Colour (0xff131116), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 2); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRect (r.getX() + 1, r.getY(), r.getWidth() - 2, 1.0f);
    p.applyTransform (AffineTransform::translation (r.getCentreX() - b.getCentreX(), r.getCentreY() - b.getCentreY())); g.setColour (cream); g.fillPath (p); g.strokePath (p, PathStrokeType (0.5f));
}
void CowEditor::timerCallback()
{
    if (flash > 0) --flash; const int now = lights() * 2 + (flash > 0 ? 1 : 0); if (now != state) { state = now; device->repaint(); screen->setAlpha (proc.value ("on") > 0.5f ? 1.0f : 0.35f); }
    for (auto* k : device->knobs) { const float v = k->param().getValue(); if (! approximatelyEqual (k->last, v)) { k->last = v; k->repaint(); } k->glide(); }
    tickPanel(); if (screen->tick()) screen->repaint(); screen->browsing();
    if (listKeys && ! screen->browser) { listKeys = false; if (arrows.selected() == nullptr && hasKeyboardFocus (false)) { giveAwayKeyboardFocus(); unfocusAllComponents(); } }   // Liste zu: Tasten wieder an die DAW
}
} // namespace cowui
