#include "Settings.h"
using namespace juce;
using namespace pitchfork;

namespace lcd
{
static const Colour key { 0xff231650 }, picked { 0xff5b2f9c };
void text (Graphics& g, const String& t, Rectangle<float> r, float size, Colour c, Justification j) { g.setColour (c); g.setFont (CopycowLook::font (size)); g.drawText (t, r, j, false); }
static String valueText (const RangedAudioParameter& p, float norm)
{
    const auto t = p.getText (norm, 64); return dynamic_cast<const AudioParameterChoice*> (&p) != nullptr || dynamic_cast<const AudioParameterBool*> (&p) != nullptr ? t.toUpperCase() : t;
}
String shown (const RangedAudioParameter& p) { return valueText (p, p.getValue()); }

//==============================================================================
Entry::Entry()
{
    setFont (CopycowLook::font (18)); setJustification (Justification::centred); setBorder ({}); setIndents (2, 0);
    onReturnKey = [this] { close (true); }; onEscapeKey = [this] { close (false); }; onFocusLost = [this] { close (true); };
}
void Entry::open (RangedAudioParameter& p, Component& parent, Rectangle<int> r)
{
    param = &p; setText (shown (p), false); parent.addAndMakeVisible (this); setVisible (true); setBounds (r); selectAll(); grabKeyboardFocus();
}
void Entry::close (bool apply)
{
    auto* p = std::exchange (param, nullptr); if (p == nullptr) return;   // Fokusverlust ruft beim Ausblenden noch einmal hierher
    if (const auto t = getText(); apply && t != shown (*p) && t.containsAnyOf ("0123456789")) { p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (p->convertFrom0to1 (p->getValueForText (t)))); p->endChangeGesture(); }
    setVisible (false);
}

//==============================================================================
Chip::Chip (APVTS& s, const char* pid, const String& n, int longest, const String& tip) : param (*s.getParameter (pid)), att (param, [this] (float) { repaint(); }), name (n)
{
    setComponentID (pid); setTitle (param.getName (64)); setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor);
    setSize (roundToInt ((float) (name.length() + longest) * 7.2f) + (longest > 0 ? 19 : 14), 24);
}
void Chip::paint (Graphics& g)
{
    const auto r = getLocalBounds().toFloat(); const bool only = String (id::freeze) == getComponentID(), on = only && param.getValue() > .5f;
    g.setColour (on ? colours::value : isMouseOver() ? picked : key); g.fillRect (r);
    if (only) { text (g, name, r, 18, on ? colours::display : colours::value, Justification::centred); return; }
    text (g, name, r.withTrimmedLeft (6), 18, colours::name, Justification::centredLeft);
    text (g, live < 0 ? shown (param) : valueText (param, (float) live / (float) jmax (1, param.getNumSteps() - 1)), r.withTrimmedRight (6), 18, live < 0 ? colours::value : colours::dot, Justification::centredRight);
}
void Chip::mouseUp (const MouseEvent& e)
{
    if (! getLocalBounds().contains (e.getPosition())) return;
    if (param.getNumSteps() == 2) { att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getValue() > .5f ? 0.0f : 1.0f)); return; }
    PopupMenu m; const int n = param.getNumSteps(), at = roundToInt (param.getValue() * (float) (n - 1));
    for (int i = 0; i < n; ++i) m.addItem (param.getText ((float) i / (float) (n - 1), 64), true, i == at, [safe = SafePointer<Chip> (this), i, n] { if (safe) safe->att.setValueAsCompleteGesture (safe->param.convertFrom0to1 ((float) i / (float) (n - 1))); });
    m.setLookAndFeel (&getLookAndFeel()); m.showMenuAsync (PopupMenu::Options().withTargetComponent (this));
}

//==============================================================================
Bar::Bar (APVTS& s, const char* pid, const String& n, const String& tip, bool c) : param (*s.getParameter (pid)), att (param, [this] (float) { repaint(); }), name (n), centre (c)
{
    setComponentID (pid); setTitle (param.getName (64)); setTooltip (tip); setMouseCursor (MouseCursor::LeftRightResizeCursor);
}
void Bar::paint (Graphics& g)
{
    const float a = isEnabled() ? 1.0f : .4f, w = (float) getWidth(), v = param.getValue(), zero = centre ? .5f : 0.0f; const Rectangle<float> top (0, 2, w, 20);
    text (g, name, top, 18, colours::name.withMultipliedAlpha (a), Justification::centredLeft); text (g, shown (param), top, 18, colours::value.withMultipliedAlpha (a), Justification::centredRight);
    g.setColour (key.withMultipliedAlpha (a)); g.fillRect (0.0f, 25.0f, w, 8.0f); g.setColour (picked.withMultipliedAlpha (a)); g.fillRect (w * jmin (zero, v), 25.0f, w * std::abs (v - zero), 8.0f);
    if (lit) { g.setColour (colours::curveGlow.withAlpha (.6f)); g.fillRect (w * jmin (v, live), 27.0f, w * std::abs (v - live), 4.0f); g.setColour (Colour (0xffe8fffa)); g.fillRect (jlimit (0.0f, w - 4, w * live - 2), 24.0f, 4.0f, 10.0f); }
    const Rectangle<float> grip (jlimit (0.0f, w - 4, w * v - 2), 22, 4, 14); if (arrowOn) { Path p; p.addRectangle (grip); copycow::ArrowKeys::glow (g, p, 4); } else { g.setColour (colours::value.withMultipliedAlpha (a)); g.fillRect (grip); }
}
void Bar::mouseDown (const MouseEvent& e)
{
    dragging = false; if (! isEnabled()) return;
    if (e.mods.isPopupMenu() || (e.y < 20 && e.x > getWidth() - 74)) { entry.open (param, *this, { getWidth() - 74, 2, 74, 19 }); return; }
    dragging = true; att.beginGesture(); start = param.getValue(); from = e.position.x;
    if (e.y >= 20 && std::abs (e.position.x - start * (float) getWidth()) > 8) { start = from / (float) getWidth(); put (from); }   // Klick in die Leiste springt dorthin
}
void Bar::mouseDrag (const MouseEvent& e) { if (dragging) put (e.position.x); }
void Bar::mouseUp (const MouseEvent&) { if (std::exchange (dragging, false)) att.endGesture(); }
void Bar::mouseDoubleClick (const MouseEvent& e) { if (isEnabled() && e.y >= 20) att.setValueAsCompleteGesture (param.convertFrom0to1 (param.getDefaultValue())); }

//==============================================================================
Choices::Choices (APVTS& s, const char* pid, const String& n, StringArray l, const String& tip) : param (*s.getParameter (pid)), att (param, [this] (float) { repaint(); }), name (n), labels (std::move (l))
{
    setComponentID (pid); setTitle (param.getName (64)); setTooltip (tip); setMouseCursor (MouseCursor::PointingHandCursor);
}
void Choices::paint (Graphics& g)
{
    text (g, name, { 0, 2, (float) getWidth(), 20 }, 18, colours::name, Justification::centredLeft); const float w = (float) (getWidth() + 3) / (float) labels.size();
    for (int i = 0; i < labels.size(); ++i) { const Rectangle<float> r ((float) i * w, 21, w - 3, 19); const bool on = i == current(); g.setColour (on ? picked : key); g.fillRect (r); text (g, labels[i], r, 16, on ? Colours::white : colours::violet, Justification::centred); }
}
void Choices::mouseDown (const MouseEvent& e)
{
    if (e.y < 18) return; const int n = labels.size(), i = jlimit (0, n - 1, e.x * n / getWidth()); if (i != current()) att.setValueAsCompleteGesture (param.convertFrom0to1 ((float) i / (float) (n - 1)));
}

//==============================================================================
static const char* const heads[] = { "PITCH", "TIME", "LUCK", "VIBRATO", "WOBBLE" };
MorePage::MorePage (APVTS& s) : state (s)
{
    setOpaque (true);
    auto place = [this] (Component* c, int x, int y) { addAndMakeVisible (c); c->setBounds (16 + x * column, rowTop + y * row, wide, 42); };
    auto bar = [&] (int x, int y, const char* pid, const char* n, const char* tip, bool c = false) { place (bars.add (new Bar (state, pid, n, tip, c)), x, y); };
    auto pick = [&] (int x, int y, const char* pid, const char* n, StringArray l, const char* tip) { place (choices.add (new Choices (state, pid, n, std::move (l), tip)), x, y); };
    bar (0, 0, id::depth, "DEPTH", "How much of PITCH is used, for movements smaller than a semitone. Left of the middle the curve is upside down.", true);
    bar (0, 1, id::fine, "FINE", "Shifts everything by up to one semitone. In the middle nothing changes.", true);
    bar (0, 2, id::attack, "ATTACK", "How slowly the pitch leaves the original note. 0 jumps at once.");
    bar (0, 3, id::release, "RELEASE", "How slowly the pitch comes back to the original note. 0 jumps back at once.");
    bar (1, 0, id::phase, "PHASE", "Starts the curve at a later point, so it shifts against the beat. 0 is on the beat.");
    pick (1, 1, id::every, "EVERY", { "1", "2", "4", "8" }, "Bends only every 2nd, 4th or 8th pass, good for fills. In between the pitch stays put.");
    bar (1, 2, id::threshold, "THRESH", "How loud a hit must be to start the curve. Only works with RETRIGGER on AUDIO.");
    bar (2, 0, id::randomAmount, "AMOUNT", "How far RANDOMIZE moves away from the curve you have. 0 changes nothing, 100 is a new one.");
    bar (2, 1, id::stepChance, "STEPS", "How often a part of the curve jumps to a random pitch. 0 is off.");
    bar (2, 2, id::seed, "SEED", "Picks another variation for RANDOMIZE, MUTATE, MOOD, HUMANIZE and STEPS. The same number sounds the same.");
    pick (2, 3, id::seedLock, "LOCK SEED", { "OFF", "ON" }, "ON: RANDOMIZE keeps this SEED, so you can repeat a result.");
    bar (3, 0, id::lfoDepth, "DEPTH", "Adds a vibrato on top of the curve. It grows with PITCH. 0 is off.");
    bar (3, 1, id::lfoRate, "RATE", "Speed of the vibrato."); bar (3, 1, id::lfoNote, "RATE", "Length of one vibrato swing, in time with the song.");
    pick (3, 2, id::lfoShape, "SHAPE", { "SINE", "TRI", "SAW", "SQR", "S&H" }, "Shape of the vibrato: sine, triangle and saw glide, square jumps, S&H rolls random steps.");
    pick (3, 3, id::lfoSync, "SYNC", { "OFF", "ON" }, "ON: the vibrato follows the song tempo. OFF: free speed in hertz.");
    bar (4, 0, id::humanize, "HUMANIZE", "Every pass gets slightly different timing and strength, as if played by hand. 0 is off.");
    bar (4, 1, id::drift, "DRIFT", "The pitch wanders slowly like a tired tape machine. 0 is off.");
    bar (4, 2, id::motion, "MOTION", "Turns all pitch movement up or down at once: curve, vibrato, HUMANIZE, DRIFT and MOOD. 0 stands still.");
    update();
}
void MorePage::update()
{
    auto on = [this] (const char* pid) { return state.getRawParameterValue (pid)->load() > .5f; };
    bar (id::lfoRate)->setVisible (! on (id::lfoSync)); bar (id::lfoNote)->setVisible (on (id::lfoSync)); bar (id::threshold)->setEnabled (on (id::trigger));
}
bool MorePage::busy() const
{
    for (auto* pid : { id::depth, id::fine, id::attack, id::release, id::phase, id::every, id::stepChance, id::lfoDepth, id::humanize, id::drift, id::motion }) { const auto* p = state.getParameter (pid); if (std::abs (p->getValue() - p->getDefaultValue()) > 1.0e-4f) return true; }
    return false;
}
void MorePage::paint (Graphics& g)
{
    g.fillAll (colours::display);
    for (int i = 0; i < 5; ++i) { const float x = (float) (16 + i * column); text (g, heads[i], { x, 13, (float) wide, 22 }, 21, colours::dot, Justification::centredLeft); g.setColour (colours::grid); g.fillRect (x, 35.0f, (float) wide, 1.0f); }
}

void MoreButton::paintButton (Graphics& g, bool over, bool down)
{
    const auto r = getLocalBounds().toFloat(); g.setColour (down ? colours::active : over ? Colour (0xff7440bd) : picked); g.fillRect (r); lcd::text (g, open ? "BACK" : "MORE", r, 18, Colours::white, Justification::centred);
    if (dot) { g.setColour (colours::dot); g.fillRect (r.getRight() - 12, r.getY() + 5, 6.0f, 6.0f); }
}

void Readout::paint (Graphics& g)
{
    if (name.isEmpty()) return; const auto r = getLocalBounds().toFloat(); const float w = GlyphArrangement::getStringWidth (CopycowLook::font (18), value) + 10;
    text (g, name, r.withTrimmedRight (w + 6), 18, colours::name, Justification::centredRight);
    const auto b = Rectangle<float> (r.getRight() - w, 5, w, 19); if (hot) { g.setColour (colours::value); g.fillRect (b); }
    text (g, value, b, 18, hot ? colours::display : colours::value, Justification::centred);
}

//==============================================================================
Meter::Meter() { setBounds (hw::rect (layout::strips[0]).toNearestInt()); setTooltip ("IN is what comes in, FX is what goes out after DRY WET and GAIN. Pink is too loud."); }
void Meter::tick (float in, float out)
{
    bool changed = false; const float now[] = { in, out };
    for (int i = 0; i < 2; ++i) { level[i] = jmax (now[i], level[i] * .84f); if (const int n = cellsFor (level[i]); n != lit[i]) { lit[i] = n; changed = true; } }
    if (changed) repaint();
}
void Meter::paint (Graphics& g)
{
    for (int c = 0; c < 2; ++c)
    {
        const float x = 9.0f + 21.0f * (float) c;
        for (int i = 0; i < cells; ++i) { const bool on = i < lit[c]; g.setColour (Colour (i > 30 ? (on ? 0xffff3d8b : 0xff3a1234) : i > 25 ? (on ? 0xffffe45c : 0xff3a3322) : on ? 0xff7dffe6 : 0xff163240)); g.fillRect (x, 294 - (float) i * 8.4f, 15.0f, 5.6f); }
        text (g, c == 0 ? "IN" : "FX", { x - 5, 302, 25, 16 }, 15, colours::violet, Justification::centred);
    }
}
}
