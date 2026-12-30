#include "Drawer.h"
using namespace milkshake;

namespace
{
const juce::Rectangle<int> screenArea { 24, 74, (int) Drawer::Screen::width, (int) Drawer::Screen::height };
constexpr float ledX = 291.0f, rateX = 330.0f, depthX = 381.0f, buttonY = 865.0f, randomX = 158.0f, clearX = 356.0f;      // must match Design/drawer.json
const juce::Colour blue { 0xff3a6cff }, mainTarget { 0xfffff08c }, dots { 0xff6a5bb0 };
using Align = juce::Justification;

juce::String rateLabel (const Slot& s) { char b[32]; rateText (s.rate, s.sync, s.shape, b, 32); return b; }
juce::String percent (float a) { const int v = juce::roundToInt (a * 100.0f); return (v > 0 ? "+" : "") + juce::String (v) + "%"; }

/** Text on its base line. */
void text (juce::Graphics& g, const juce::String& t, float x, float base, juce::Colour c, float px, int align = 0)      // align: 0 left, 1 centred, 2 right
{
    g.setFont (theme::lcd (px)); g.setColour (c);
    const auto j = align == 0 ? Align::left : align == 1 ? Align::horizontallyCentred : Align::right;
    g.drawSingleLineText (t, juce::roundToInt (x), juce::roundToInt (base), j);
}
}

//==============================================================================
Drawer::Drawer (FilterFarmProcessor& p) : proc (p), screen (p)
{
    setTitle ("Milk-Shake modulation");
    setSize (panelWidth, theme::height);
    for (auto* h : { &metal, &wood, &fur }) { addAndMakeVisible (h); h->setBounds (getLocalBounds()); housings.add (*h); }
    addAndMakeVisible (leds);    leds.setBounds (274, 100, 34, 740);
    addAndMakeVisible (screen);  screen.setBounds (screenArea);

    for (int m = 0; m < kMods; ++m)
        for (int which = 0; which < 2; ++which)
        {
            const bool depth = which == 1;
            auto k = std::make_unique<Knob> ("Mod " + juce::String (m + 1) + (depth ? " Depth" : " Rate"), "",
                                             depth ? "How far the target moves. In the middle nothing moves, left turns it around." : "How fast it moves. With HIT and FOLLOW: how long it takes to calm down.");
            k->attach (p, FilterFarmProcessor::modId (m, depth ? "Depth" : "Rate"));
            if (! depth)
                k->textFromValueFunction = [this, m] (double v) { auto s = proc.modulation().slot[m]; s.rate = (float) v; return rateLabel (s); };
            if (! depth) k->notches = [this, m] { return proc.modulation().slot[m].sync ? (int) kNumNotes : 0; };
            if (depth) k->place (depthX, rowY (m) + 36.0f, 24.0f); else k->place (rateX, rowY (m) + 41.0f, 17.0f);
            addAndMakeVisible (*k);
            knobs.push_back (k.get());
            owned.push_back (std::move (k));
        }

    for (auto* b : { &random, &clear }) { b->sheet = &theme::drawerStates(); addAndMakeVisible (b); }
    random.place (randomX, buttonY, 17.0f); clear.place (clearX, buttonY, 17.0f);
    random.onClick = [this] { proc.setModulation (fs::randomModulation ((uint64_t) juce::Random::getSystemRandom().nextInt64())); for (int m = 0; m < kMods; ++m) proc.setModOn (m, true); };
    screen.onMap = [this] (int m) { if (onMap) onMap (m); };
    clear.onClick = [this]
    {
        auto s = proc.modulation();
        for (auto& m : s.slot) { m.depth = 0; for (auto& e : m.extra) e = 0; }
        proc.setModulation (s);
    };
}

void Drawer::useLook (int look)
{
    for (auto* b : { &random, &clear }) if (b->sheet != &theme::drawerStates (look)) { b->sheet = &theme::drawerStates (look); b->repaint(); }
    housings.show (look);
}

void Drawer::Housing::paint (juce::Graphics& g)
{
    g.setImageResamplingQuality (juce::Graphics::highResamplingQuality);
    g.drawImage (theme::drawerHousing (look), getLocalBounds().toFloat());
    const auto colour = theme::letteringFor (look);
    theme::drawTitle (g, DesignData::title_milkshake_svg, DesignData::title_milkshake_svgSize, { 26, 14, 210, 21.9f }, colour);
    theme::drawHandAt (g, "SHAKES THE WHOLE COW", 27, 47, 17.0f, colour);
    theme::drawHandAt (g, "RANDOM", 130, buttonY, 18.0f, colour, true);
    theme::drawHandAt (g, "CLEAR", 328, buttonY, 18.0f, colour, true);
    for (int m = 0; m < kMods; ++m)
    {
        const float y = rowY (m);
        theme::drawHand (g, juce::String (m + 1), { ledX - 14, y + 41, 28, 24 }, 20.0f, theme::ink);
        theme::drawHand (g, "RATE",  { rateX - 24, y + 63, 48, 20 }, 13.5f, theme::ink);
        theme::drawHand (g, "DEPTH", { depthX - 28, y + 63, 56, 20 }, 13.5f, theme::ink);
    }
}

void Drawer::Leds::paint (juce::Graphics& g)
{
    for (int m = 0; m < kMods; ++m)
    {
        const float v = level[(size_t) m];
        if (v <= 0.004f) continue;
        const juce::Point<float> c { ledX, rowY (m) + 25.0f };
        const auto area = juce::Rectangle<int> (26, 26).withCentre (c.roundToInt());
        theme::drawState (g, area, area.getPosition() - getPosition(), v, theme::drawerStates());
        theme::drawGlow (g, c - getPosition().toFloat(), 18.0f, v);
    }
}

void Drawer::tick (bool dimmed)
{
    const auto s = proc.modulation(); const auto on = proc.modsOn();
    auto heard = s; fs::silence (heard, on);
    const auto& live = proc.engine.modulators();
    for (int m = 0; m < kMods; ++m)
    {
        const float want = dimmed ? 0.0f : juce::jmin (1.0f, std::abs (proc.engine.display.modOut[(size_t) m].load()) * 1.6f);
        auto& l = leds.level[(size_t) m];
        if (std::abs (want - l) > 0.01f) { l = want; leds.repaint (0, juce::roundToInt (rowY (m)) - leds.getY(), leds.getWidth(), 48); }
        auto *rate = knobs[(size_t) (m * 2)], *depth = knobs[(size_t) (m * 2 + 1)];
        rate->setEnabled (s.slot[m].shape != Dice);                          // DICE has no speed of its own
        bool faster = false, pushed = false;
        for (const auto& o : heard.slot) { faster |= std::abs (amount (o, fs::rateOf (m))) > 0.004f; pushed |= std::abs (amount (o, fs::depthOf (m))) > 0.004f; }
        rate->setModulation  (faster && ! dimmed, juce::jlimit (0.0f, 1.0f, s.slot[m].rate + live.rateMod[m].load()));
        depth->setModulation (pushed && ! dimmed, juce::jlimit (0.0f, 1.0f, 0.5f + 0.5f * (s.slot[m].depth + live.depthMod[m].load())));
    }
    random.animate(); clear.animate();
    screen.tick (dimmed);
}

//==============================================================================
Drawer::Screen::Screen (FilterFarmProcessor& p) : proc (p) { setTitle ("Milkshake display"); }

juce::RangedAudioParameter* Drawer::Screen::cellParam (int m, int t) const { return proc.apvts.getParameter (FilterFarmProcessor::cellId (m, t)); }

void Drawer::Screen::put (juce::RangedAudioParameter* p, float v)
{
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
}

void Drawer::Screen::tick (bool dimmed)
{
    const auto s = proc.modulation();
    const auto on = proc.modsOn();
    const int now = tracePos;
    tracePos = (tracePos + 1) % points; blink = (blink + 1) % 16;
    for (int m = 0; m < kMods; ++m)
    {
        const float o = proc.engine.display.modOut[(size_t) m].load();       // already times the largest amount, without its sign
        wave[(size_t) m][(size_t) now]  = proc.engine.modulators().wave[m].load();
        trace[(size_t) m][(size_t) now] = on[(size_t) m] ? (s.slot[m].depth < 0 ? -o : o) : 0.0f;
    }
    if (dim != dimmed) { dim = dimmed; repaint(); }
    else if (pick < 0) repaint();
}

void Drawer::Screen::paint (juce::Graphics& g)
{
    g.fillAll (theme::screen);
    const auto s = proc.modulation();
    if (pick >= 0) paintList (g, s); else if (table) paintTable (g, s); else paintRows (g, s);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
    if (dim) g.fillAll (theme::screen.withAlpha (0.65f));
}

void Drawer::Screen::paintRows (juce::Graphics& g, const Settings& set)
{
    const auto switched = proc.modsOn();
    text (g, "MODULATORS", 10, 20, theme::yellow, 19);
    g.setColour (theme::bar); g.fillRect (width - 58, 4.0f, 52.0f, 21.0f);
    text (g, "GRID", width - 32, 20, theme::neon, 19, 1);

    for (int m = 0; m < kMods; ++m)
    {
        const auto& s = set.slot[m];
        const bool on = switched[(size_t) m];                      // only modulators that are switched off are dimmed
        const float y = head + pitch * (float) m, a = on ? 1.0f : 0.42f;
        g.setColour (theme::barDark.withAlpha (on ? 0.42f : 0.2f)); g.fillRect (4.0f, y + 2, width - 8, pitch - 4);
        g.setColour ((on ? theme::violet : theme::raster).withAlpha (0.9f)); g.fillRect (4.0f, y + 2, width - 8, 1.5f);

        // Curve: faint the whole shape, bright the part of it that arrives at the target
        const bool oneSided = isUnipolar (s.shape);
        const float mid = y + curveMid, w = curveR - curveL, sign = s.depth < 0 ? -1.0f : 1.0f;
        const float zero = oneSided ? mid + sign * curveAmp : mid, tall = oneSided ? 2 * curveAmp : curveAmp;
        g.setColour (juce::Colour (0xff0b0820).withAlpha (0.75f)); g.fillRect (curveL - 2, y + 6, w + 6, 2 * curveAmp + 6);
        g.setColour (theme::violet.withAlpha (0.3f * a)); for (float x = curveL; x < curveR; x += 7) g.fillRect (x, zero - (oneSided ? sign : 0.5f), 3.0f, 1.0f);
        juce::Path whole, arrives, area; juce::Point<float> tip;
        area.startNewSubPath (curveL, zero);
        for (int k = 0; k < points; ++k)
        {
            const auto i = (size_t) ((tracePos + k) % points);
            const float x = curveL + w * (float) k / (float) (points - 1), full = juce::jlimit (mid - curveAmp, mid + curveAmp, zero - sign * wave[(size_t) m][i] * tall);
            tip = { x, juce::jlimit (mid - curveAmp, mid + curveAmp, zero - trace[(size_t) m][i] * tall) };
            if (k == 0) { whole.startNewSubPath (x, full); arrives.startNewSubPath (tip); } else { whole.lineTo (x, full); arrives.lineTo (tip); }
            area.lineTo (tip);
        }
        area.lineTo (curveR, zero); area.closeSubPath();
        g.setColour (theme::violet.withAlpha (0.55f * a)); g.strokePath (whole, juce::PathStrokeType (1.2f));
        if (on)
        {
            g.setColour (theme::neon.withAlpha (0.16f)); g.fillPath (area);
            g.setColour (theme::neon); g.strokePath (arrives, juce::PathStrokeType (2.2f, juce::PathStrokeType::curved));
            g.setColour (theme::yellow.withAlpha (0.3f)); g.fillEllipse (juce::Rectangle<float> (12, 12).withCentre (tip));
            g.setColour (theme::yellow); g.fillEllipse (juce::Rectangle<float> (6.4f, 6.4f).withCentre (tip));
        }

        const bool choosing = mapping == m;
        if (choosing) { g.setColour (juce::Colours::white); g.drawRect (4.0f, y + 1, width - 8, pitch - 2, 2.5f); }
        text (g, juce::String (m + 1), 10, y + 21, choosing ? juce::Colours::white : theme::yellow.withAlpha (a), 22);
        int more = 0;
        for (int t = 0; t < fs::kNumTargets; ++t) if (t != s.target && std::abs (amount (s, t)) > 0.004f) ++more;
        if (more > 0) text (g, "+" + juce::String (more), 7, y + 58, theme::pinkText.withAlpha (a), 17);

        const float r = width - 9; const bool dice = s.shape == Dice;
        text (g, percent (s.depth), r, y + 21, theme::pinkText.withAlpha (a), 19, 2);
        if (! dice) text (g, s.sync ? "SYNC" : "FREE", r, y + 40, theme::pinkText.withAlpha (0.8f * a), 17, 2);
        text (g, rateLabel (s), r, y + (dice ? 49.0f : 59.0f), theme::neon.withAlpha (a), 19, 2);

        // One line: ON, MAP, X, target, shape
        const juce::Rectangle<float> keyOn (8, y + 69, 25, 18), keyMap (35, y + 69, 30, 18); const float base = y + 83;
        if (on) { g.setColour (theme::bar); g.fillRect (keyOn); } else { g.setColour (theme::raster); g.drawRect (keyOn, 1.0f); }
        text (g, on ? "ON" : "OFF", keyOn.getCentreX(), base, on ? juce::Colours::white : theme::pinkText, 18, 1);
        if (choosing) { g.setColour (juce::Colours::white.withAlpha (blink < 8 ? 1.0f : 0.75f)); g.fillRect (keyMap); } else { g.setColour (theme::violet.withAlpha (a)); g.drawRect (keyMap, 1.0f); }
        text (g, "MAP", keyMap.getCentreX(), base, choosing ? theme::screen : theme::neon.withAlpha (a), 18, 1);
        if (fs::isActive (s))
        {
            const auto box = clearBox (m); const auto c = box.getCentre();
            g.setColour (box.contains (getMouseXYRelative().toFloat()) ? juce::Colours::white : theme::pinkText); g.drawRect (box, 1.0f);
            g.drawLine (c.x - 4, c.y - 4, c.x + 4, c.y + 4, 2); g.drawLine (c.x - 4, c.y + 4, c.x + 4, c.y - 4, 2);
        }
        const float room = r - theme::textWidth (theme::lcd (18), kShapeNames[s.shape]) - 6 - 88, need = theme::textWidth (theme::lcd (18), fs::kTargetNames[s.target]);
        text (g, fs::kTargetNames[s.target], 88, base, (on ? theme::yellow : theme::neon).withAlpha (a), need > room ? 18 * room / need : 18.0f);
        text (g, kShapeNames[s.shape], r, base, theme::neon.withAlpha (a), 18, 2);
    }
}

/** Columns are modulators, rows are targets. Bars rise and fall the way you drag them. */
void Drawer::Screen::paintTable (juce::Graphics& g, const Settings& set)
{
    const auto switched = proc.modsOn();
    g.setColour (theme::barDark.withAlpha (0.7f)); g.fillRect (3.0f, 3.0f, width - 6, head - 4);
    g.setColour (theme::bar); g.fillRect (5.0f, 5.0f, gridL - 10, head - 8);
    text (g, "BACK", gridL * 0.5f, 20, theme::neon, 18, 1);
    for (int m = 0; m < kMods; ++m) text (g, juce::String (m + 1), gridL + ((float) m + 0.5f) * gridCol, 20, switched[(size_t) m] ? theme::yellow : theme::pinkText.withAlpha (0.5f), 19, 1);
    for (int t = 0; t < fs::kNumTargets; ++t)
    {
        const float mid = head + ((float) t + 0.5f) * gridRow, half = gridRow * 0.5f - 1.5f;
        text (g, fs::kTargetNames[t], 7, mid + 4.5f, t < fs::kNumOwnTargets ? theme::neon : theme::pinkText, 15);
        for (int m = 0; m < kMods; ++m)
        {
            const auto& s = set.slot[m]; const bool on = switched[(size_t) m];
            const float a = amount (s, t), x = gridL + (float) m * gridCol + 1, w = gridCol - 2;
            g.setColour (theme::barDark.withAlpha (0.35f)); g.fillRect (x, mid - half, w, 2 * half);
            if (std::abs (a) < 0.004f) { g.setColour (dots); g.fillRect (x + w * 0.5f - 1.5f, mid - 1, 3.0f, 2.0f); continue; }
            g.setColour ((a > 0 ? theme::pink : blue).withAlpha (on ? 0.75f : 0.22f)); g.fillRect (x, a > 0 ? mid - a * half : mid, w, std::abs (a) * half);
            text (g, juce::String (std::abs (juce::roundToInt (a * 100.0f))), x + w * 0.5f + 0.5f, mid + 4.5f, (t == s.target ? mainTarget : juce::Colours::white).withAlpha (on ? 1.0f : 0.5f), 14, 1);
        }
    }
}

void Drawer::Screen::paintList (juce::Graphics& g, const Settings& set)
{
    const int kind = pick % 3, m = pick / 3, n = listCount(); const auto& s = set.slot[m];
    const int current = kind == Targets ? s.target : kind == Shapes ? s.shape : s.sync ? noteIndex (s.rate) : -1;
    text (g, "MOD " + juce::String (m + 1) + (kind == Targets ? " TARGET" : kind == Shapes ? " SHAPE" : " TIME"), 10, 22, theme::yellow, 20);
    text (g, "CLOSE", width - 10, 22, theme::pinkText, 20, 2);
    for (int i = 0; i < n; ++i)
    {
        const float x = (float) (i % 2) * width * 0.5f, y = 36 + (float) (i / 2) * listRow;
        if (i == current) { g.setColour (theme::pink.withAlpha (0.55f)); g.fillRect (x + 5, y, width * 0.5f - 9, listRow - 6); }
        text (g, kind == Targets ? fs::kTargetNames[i] : kind == Shapes ? kShapeNames[i] : kNoteNames[i], x + 11, y + 21, i == current ? juce::Colours::white : theme::neon, 20);
    }
}

//==============================================================================
juce::String Drawer::Screen::hintAt (juce::Point<float> p) const
{
    static const char* const shapes[] = { "Smooth wave up and down.", "Straight up and down.", "Rises, then jumps back.", "Falls, then jumps back.", "Jumps between two values.",
        "Jumps to a new random value every time.", "Wanders smoothly between random values.", "Follows the input: the louder, the further it moves.", "Jumps up on every step that plays, then calms down.", "Rolls a new value on every step that plays." };
    if (pick >= 0)
    {
        const int i = listItem (p);
        if (i < 0) return p.x > width - 70 ? "Back without changing anything." : juce::String();
        if (i >= listCount()) return {};
        if (pick % 3 == Shapes) return shapes[i];
        if (pick % 3 == Times)  return "Runs at this speed, in time with the song. T means triplet.";
        if (i >= fs::depthOf (0)) return "Changes the DEPTH of modulator " + juce::String (i - fs::depthOf (0) + 1) + ".";
        if (i >= fs::rateOf (0))  return "Changes the RATE of modulator " + juce::String (i - fs::rateOf (0) + 1) + ".";
        return i == fs::mtRate || i == fs::mtSwing || i == fs::mtLength ? "Moves this one. It changes from step to step, so nothing plays twice." : "Moves this one.";
    }
    if (table)
        return p.y < head ? (p.x < gridL ? "Back to the eight modulators." : "Each column is one modulator. Click to choose another shape.")
             : p.x < gridL ? "What can be moved." : "Drag up or down: how far this modulator moves it. Double-click for 0.";
    if (p.y < head) return p.x > width - 62 ? "Shows every modulator and every target in one table." : juce::String();
    const int m = (int) ((p.y - head) / pitch);
    if (m >= kMods) return {};
    const float y = p.y - head - (float) m * pitch;
    if (y < line)
    {
        if (p.x < curveR + 6) return "Bright: what arrives at the target. Faint: the whole shape. Click to choose another one.";
        if (y < 25) return "How far it moves the target. Click for the table with all targets.";
        if (proc.modulation().slot[m].shape == Dice) return "Rolls on every step that plays, so it has no speed.";
        return y < 44 ? "SYNC moves in time with the song, FREE runs on its own. Click to switch." : "Its speed. Click for the list of note values.";
    }
    if (clearBox (m).contains (p) && fs::isActive (proc.modulation().slot[m])) return "Clears only this modulator. The others stay.";
    return p.x < 34 ? "Switches this modulator on or off. All its settings stay." : p.x < 66 ? "Click MAP, then the knob it should move. Shift picks several, a white one lets go when you click it."
         : p.x < 156 ? "What this modulator moves. Click to choose something else." : "The shape of the movement. Click to choose another one.";
}

void Drawer::Screen::mouseDown (const juce::MouseEvent& e)
{
    const auto p = e.position;
    const auto set = proc.modulation();
    dragged = nullptr;
    if (pick >= 0)
    {
        const int kind = pick % 3, m = pick / 3, i = listItem (p);
        if (i < 0) { if (p.x > width - 70) pick = -1; repaint(); return; }
        if (i >= listCount()) return;
        if (kind == Times) { put (param (m, "Sync"), 1.0f); put (param (m, "Rate"), (float) i / (float) (kNumNotes - 1)); }
        else
        {
            if (kind == Targets) put (cellParam (m, i), 0.0f);            // the main target must not count twice
            put (param (m, kind == Targets ? "Target" : "Shape"), (float) i);
        }
        pick = -1; repaint();
        return;
    }
    if (table)
    {
        if (p.x < gridL) { if (p.y < head) table = false; repaint(); return; }
        const int m = (int) ((p.x - gridL) / gridCol), t = (int) ((p.y - head) / gridRow);
        if (m >= kMods) return;
        if (p.y < head) { pick = m * 3 + Shapes; repaint(); return; }
        if (t >= fs::kNumTargets) return;
        int main = set.slot[m].target;
        if (! fs::isActive (set.slot[m]) && t != main) { put (param (m, "Target"), (float) t); main = t; }   // the first field becomes the main target
        dragged = t == main ? param (m, "Depth") : cellParam (m, t);
        dragStart = dragged->convertFrom0to1 (dragged->getValue()); moved = false;
        dragged->beginChangeGesture();
        return;
    }
    if (p.y < head) { if (p.x > width - 62) table = true; repaint(); return; }
    const int m = (int) ((p.y - head) / pitch);
    if (m >= kMods) return;
    const float y = p.y - head - (float) m * pitch; const auto& s = set.slot[m];
    if (y < line)
    {
        if (p.x < curveR + 6) pick = m * 3 + Shapes;
        else if (y < 25) table = true;
        else if (s.shape == Dice) {}
        else if (y < 44) put (param (m, "Sync"), s.sync ? 0.0f : 1.0f);
        else pick = m * 3 + Times;
    }
    else if (p.x < 34) proc.clickModOn (m);
    else if (p.x < 66) { if (onMap) onMap (m); }
    else if (fs::isActive (s) && clearBox (m).contains (p)) proc.clearMod (m);
    else pick = m * 3 + (p.x < 156 ? Targets : Shapes);
    repaint();
}

void Drawer::Screen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged == nullptr || (! moved && std::abs (e.getDistanceFromDragStartY()) < 3)) return;
    moved = true;
    const float v = juce::jlimit (-1.0f, 1.0f, dragStart - (float) e.getDistanceFromDragStartY() / 110.0f);
    dragged->setValueNotifyingHost (dragged->convertTo0to1 (std::round (v * 100.0f) * 0.01f));
    repaint();
}

void Drawer::Screen::mouseUp (const juce::MouseEvent&)
{
    if (dragged == nullptr) return;
    if (! moved && std::abs (dragStart) < 0.004f) dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.4f));
    dragged->endChangeGesture(); dragged = nullptr;
    repaint();
}

void Drawer::Screen::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! table || pick >= 0 || e.position.y < head || e.position.x < gridL) return;
    const int m = (int) ((e.position.x - gridL) / gridCol), t = (int) ((e.position.y - head) / gridRow);
    if (m >= kMods || t >= fs::kNumTargets) return;
    if (dragged != nullptr) { dragged->endChangeGesture(); dragged = nullptr; }
    if (proc.modulation().slot[m].target == t) put (param (m, "Depth"), 0.0f);
    put (cellParam (m, t), 0.0f);
    repaint();
}
