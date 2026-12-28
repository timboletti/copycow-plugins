#include "Drawer.h"
using namespace milkshake;

namespace
{
constexpr float headW = 64.0f, colW = 137.0f, tabHeadW = 84.0f, tabTop = 24.0f, tabRow = 17.5f;
constexpr float tabCol = (1160.0f - tabHeadW) / (float) fs::kNumTargets;
constexpr float keyY = 135.0f, keyH = 24.0f, onX = 6, onW = 36, mapX = 46, mapW = 40, moreX = 94;     // ON, MAP and "+n" in a column
constexpr float rows[] = { 0, 34, 66, 98, 130, 164 };
const juce::Rectangle<int> screenArea { 40, 76, 1160, 164 };
float centreX (int m) { return 172.5f + colW * (float) m; }
const juce::Colour blue { 0xff3a6cff };

juce::String rateLabel (const Slot& s) { char b[32]; rateText (s.rate, s.sync, s.shape, b, 32); return b; }
juce::String percent (float a) { const int v = juce::roundToInt (a * 100.0f); return (v > 0 ? "+" : "") + juce::String (v); }
}

//==============================================================================
Drawer::Drawer (FilterFarmProcessor& p) : proc (p), screen (p)
{
    setTitle ("Milk-Shake modulation");
    setSize (theme::width, height);
    for (auto* h : { &metal, &wood, &fur }) { addAndMakeVisible (h); h->setBounds (getLocalBounds()); housings.add (*h); }
    addAndMakeVisible (leds);    leds.setBounds (0, 262, theme::width, 40);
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
            if (depth) k->place (centreX (m) + 22.0f, 305.0f, 26.0f); else k->place (centreX (m) - 38.0f, 311.0f, 17.0f);
            addAndMakeVisible (*k);
            knobs.push_back (k.get());
            owned.push_back (std::move (k));
        }

    for (auto* b : { &random, &clear }) { b->sheet = &theme::drawerStates(); addAndMakeVisible (b); }
    random.place (1066.0f, 34.0f, 17.0f); clear.place (1176.0f, 34.0f, 17.0f);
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
    theme::drawTitle (g, DesignData::title_milkshake_svg, DesignData::title_milkshake_svgSize, { 40, 12, 210, 21.9f }, colour);
    theme::drawHandAt (g, "SHAKES THE WHOLE COW", 41, 44.5f, 17.0f, colour);
    theme::drawHandAt (g, "RANDOM", 1040, 34, 18.0f, colour, true);
    theme::drawHandAt (g, "CLEAR", 1150, 34, 18.0f, colour, true);
    for (int m = 0; m < kMods; ++m)
    {
        const float c = centreX (m);
        theme::drawHand (g, juce::String (m + 1), { c - 42, 270, 24, 22 }, 18.0f, theme::ink);
        theme::drawHand (g, "RATE", { c - 62, 334, 48, 20 }, 15.5f, theme::ink);
        theme::drawHand (g, "DEPTH", { c - 8, 336, 60, 20 }, 17.0f, theme::ink);
    }
}

void Drawer::Leds::paint (juce::Graphics& g)
{
    for (int m = 0; m < kMods; ++m)
    {
        const float v = level[(size_t) m];
        if (v <= 0.004f) continue;
        const juce::Point<float> c { centreX (m) - 50.0f, 281.0f };
        const auto area = juce::Rectangle<int> (26, 26).withCentre (c.roundToInt());
        theme::drawState (g, area, area.getPosition().translated (0, -getY()), v, theme::drawerStates());
        theme::drawGlow (g, c.translated (0, (float) -getY()), 18.0f, v);
    }
}

void Drawer::tick (bool dimmed)
{
    const auto s = proc.modulation();
    for (int m = 0; m < kMods; ++m)
    {
        const float want = dimmed ? 0.0f : juce::jmin (1.0f, std::abs (proc.engine.display.modOut[(size_t) m].load()) * 1.6f);
        auto& l = leds.level[(size_t) m];
        if (std::abs (want - l) > 0.01f) { l = want; leds.repaint (juce::roundToInt (centreX (m)) - 74, 0, 48, leds.getHeight()); }
        knobs[(size_t) (m * 2)]->setEnabled (s.slot[m].shape != Dice);      // DICE has no speed of its own
    }
    random.animate(); clear.animate();
    screen.tick (dimmed);
}

//==============================================================================
Drawer::Screen::Screen (FilterFarmProcessor& p) : proc (p)
{
    setTitle ("Milkshake display");
    idle.prepare (1);
}

juce::RangedAudioParameter* Drawer::Screen::cellParam (int m, int t) const { return proc.apvts.getParameter (FilterFarmProcessor::cellId (m, t)); }

void Drawer::Screen::put (juce::RangedAudioParameter* p, float v)
{
    p->beginChangeGesture(); p->setValueNotifyingHost (p->convertTo0to1 (v)); p->endChangeGesture();
}

void Drawer::Screen::tick (bool dimmed)
{
    const auto s = proc.modulation();
    tracePos = (tracePos + 1) & 63; blink = (blink + 1) % 16;
    const auto& d = proc.engine.display;
    const auto on = proc.modsOn();
    auto full = s;
    for (auto& m : full.slot) { m.depth = 1; m.target = 0; for (auto& e : m.extra) e = 0; }
    if (const int step = d.running ? d.step.load() : -1; step != idleStep) { idleStep = step; if (step >= 0 && d.stepPlays) idle.hit(); }
    idle.process (1.0 / 30.0, full, { d.running, d.beat, d.bpm }, d.level);
    for (int m = 0; m < kMods; ++m)
    {
        const bool active = fs::isActive (s.slot[m]);
        const float o = active ? d.modOut[(size_t) m].load() : idle.out[m].load();
        trace[(size_t) m][(size_t) ((tracePos + 63) & 63)] = ! on[(size_t) m] ? 0.0f : active && s.slot[m].depth < 0 ? -o : o;
    }
    if (dim != dimmed) { dim = dimmed; repaint(); }
    else if (pick < 0) repaint();
}

void Drawer::Screen::paint (juce::Graphics& g)
{
    g.fillAll (theme::screen);
    const auto s = proc.modulation();
    if (pick >= 0) paintPicker (g, s); else if (table) paintTable (g, s); else paintColumns (g, s);
    g.setColour (juce::Colours::black.withAlpha (0.28f));
    for (int y = 0; y < getHeight(); y += 3) g.fillRect (0, y, getWidth(), 1);
    if (dim) g.fillAll (theme::screen.withAlpha (0.65f));
}

void Drawer::Screen::paintColumns (juce::Graphics& g, const Settings& set)
{
    const auto put = [&g] (const juce::String& t, float x, int row, float px, juce::Colour c, float w = 130.0f, juce::Justification j = juce::Justification::centredLeft)
    { g.setFont (theme::lcd (px)); g.setColour (c); g.drawText (t, juce::Rectangle<float> (x, rows[row], w, rows[row + 1] - rows[row]), j, false); };

    const auto switched = proc.modsOn();
    g.setColour (theme::barDark.withAlpha (0.55f)); g.fillRect (0.0f, 0.0f, headW, 164.0f);
    static const char* const heads[] = { "MOD", "SHAPE", "TIMING", "TARGET" };
    for (int i = 0; i < 4; ++i) put (heads[i], 7, i, 18, theme::yellow);
    g.setColour (theme::bar); g.fillRect (4.0f, rows[4] + 4, headW - 8, 26.0f);
    put ("GRID", 0, 4, 20, theme::neon, headW, juce::Justification::centred);

    for (int m = 0; m < kMods; ++m)
    {
        const auto& s = set.slot[m];
        const float x0 = headW + colW * (float) m, tx = x0 + 9;
        const bool lit = switched[(size_t) m], on = lit;            // only modulators that are switched off are dimmed
        const float a = on ? 1.0f : 0.42f;
        g.setColour (theme::barDark.withAlpha (on ? 0.42f : 0.2f)); g.fillRect (x0 + 2, 3.0f, colW - 5, 158.0f);
        g.setColour ((on ? theme::violet : theme::raster).withAlpha (0.9f)); g.fillRect (x0 + 2, 3.0f, colW - 5, 1.5f);

        put (juce::String (m + 1), tx, 0, 22, theme::yellow.withAlpha (a));
        juce::Path line;
        for (int k = 0; k < 64; ++k)
        {
            const float x = tx + 15 + (float) k * 0.85f, y = 18.0f - trace[(size_t) m][(size_t) ((tracePos + k) & 63)] * 11.0f;
            if (k == 0) line.startNewSubPath (x, y); else line.lineTo (x, y);
        }
        g.setColour (theme::neon.withAlpha (a)); g.strokePath (line, juce::PathStrokeType (1.7f));
        if (on) { g.setColour (theme::yellow); g.fillEllipse (juce::Rectangle<float> (5, 5).withCentre (line.getCurrentPosition())); }
        put (percent (s.depth) + " %", x0, 0, 18, theme::pinkText.withAlpha (a), colW - 8, juce::Justification::centredRight);

        put (kShapeNames[s.shape], tx, 1, 20, theme::neon.withAlpha (a));
        float x = tx;
        if (s.shape != Dice) { put (s.sync ? "SYNC" : "FREE", x, 2, 19, theme::pinkText.withAlpha (a)); x += theme::textWidth (theme::lcd (19), "SYNC "); }
        put (rateLabel (s), x, 2, 19, theme::neon.withAlpha (a));
        put (fs::kTargetNames[s.target], tx, 3, 20, (on ? theme::yellow : theme::neon).withAlpha (a));
        int more = 0;
        for (int t = 0; t < fs::kNumTargets; ++t) if (t != s.target && std::abs (amount (s, t)) > 0.004f) ++more;
        if (more > 0) put ("+" + juce::String (more), x0 + moreX, 4, 19, theme::pinkText.withAlpha (a), colW - moreX);

        const auto key = [&g] (const char* t, juce::Rectangle<float> r, juce::Colour fill, juce::Colour frame, juce::Colour text)
        {
            g.setColour (fill);  g.fillRect (r);
            g.setColour (frame); g.drawRect (r, 1.5f);
            g.setFont (theme::lcd (18)); g.setColour (text); g.drawText (t, r, juce::Justification::centred, false);
        };
        const auto none = juce::Colours::transparentBlack;
        key (lit ? "ON" : "OFF", { x0 + onX, keyY, onW, keyH }, lit ? theme::bar : none, lit ? theme::bar : theme::raster, lit ? juce::Colours::white : theme::pinkText);
        const bool choosing = mapping == m;
        key ("MAP", { x0 + mapX, keyY, mapW, keyH }, ! choosing ? none : blink < 8 ? theme::pink : theme::bar,
             choosing ? theme::pink : theme::violet.withAlpha (a), choosing ? juce::Colours::white : theme::neon.withAlpha (a));
    }
}

void Drawer::Screen::paintTable (juce::Graphics& g, const Settings& set)
{
    g.setColour (theme::barDark.withAlpha (0.7f)); g.fillRect (0.0f, 0.0f, 1160.0f, tabTop);
    g.setColour (theme::bar); g.fillRect (4.0f, 3.0f, tabHeadW - 10, tabTop - 5);
    g.setFont (theme::lcd (18)); g.setColour (theme::neon); g.drawText ("BACK", juce::Rectangle<float> (4, 0, tabHeadW - 10, tabTop), juce::Justification::centred, false);
    const auto switched = proc.modsOn();
    const auto cell = [] (int m, int t) { return juce::Rectangle<float> (tabHeadW + tabCol * (float) t, tabTop + tabRow * (float) m, tabCol, tabRow); };
    for (int t = 0; t < fs::kNumTargets; ++t)
    {
        g.setColour (theme::yellow.withAlpha (0.95f));
        g.drawText (fs::kTargetNames[t], cell (0, t).withY (0).withHeight (tabTop), juce::Justification::centred, false);
    }
    for (int m = 0; m < kMods; ++m)
    {
        const auto& s = set.slot[m];
        const bool lit = switched[(size_t) m], on = lit && fs::isActive (s);
        g.setFont (theme::lcd (17));
        g.setColour (on ? theme::neon : theme::pinkText.withAlpha (0.5f));
        g.drawText (juce::String (m + 1) + " " + kShapeNames[s.shape], juce::Rectangle<float> (7, tabTop + tabRow * (float) m, tabHeadW, tabRow), juce::Justification::centredLeft, false);
        for (int t = 0; t < fs::kNumTargets; ++t)
        {
            const auto c = cell (m, t).reduced (2, 1.2f);
            const float a = amount (s, t), mid = c.getCentreX(), end = mid + a * c.getWidth() * 0.5f;
            g.setColour (theme::barDark.withAlpha (0.35f)); g.fillRect (c);
            if (std::abs (a) < 0.004f) { g.setColour (theme::raster); g.fillRect (juce::Rectangle<float> (4, 2).withCentre (c.getCentre())); continue; }
            g.setColour ((a > 0 ? theme::pink : blue).withAlpha (lit ? 0.6f : 0.22f));
            g.fillRect (juce::jmin (mid, end), c.getY(), std::abs (end - mid), c.getHeight());
            g.setColour ((t == s.target ? juce::Colour (0xfffff08c) : juce::Colours::white).withAlpha (lit ? 1.0f : 0.5f));
            g.drawText (percent (a), c, juce::Justification::centred, false);
        }
    }
}

void Drawer::Screen::paintPicker (juce::Graphics& g, const Settings& set)
{
    const int m = pick / 2; const bool target = (pick & 1) != 0;
    g.setColour (theme::barDark.withAlpha (0.7f)); g.fillRect (0, 0, getWidth(), 28);
    g.setFont (theme::lcd (22)); g.setColour (theme::yellow);
    g.drawText ("MOD " + juce::String (m + 1) + (target ? " TARGET" : " SHAPE"), 12, 0, 300, 28, juce::Justification::centredLeft, false);
    g.setColour (theme::pinkText); g.drawText ("CLOSE", getWidth() - 80, 0, 68, 28, juce::Justification::centredRight, false);
    const int count = target ? fs::kNumTargets : (int) kNumShapes, current = target ? set.slot[m].target : set.slot[m].shape;
    const float w = (float) getWidth() / 6.0f;
    for (int i = 0; i < count; ++i)
    {
        const juce::Rectangle<float> r ((float) (i % 6) * w + 4, 34.0f + (float) (i / 6) * 39.0f, w - 8, 32);
        if (i == current) { g.setColour (theme::pink.withAlpha (0.55f)); g.fillRect (r); }
        g.setColour (theme::neon); g.drawText (target ? fs::kTargetNames[i] : kShapeNames[i], r.withTrimmedLeft (10), juce::Justification::centredLeft, false);
    }
}

juce::String Drawer::Screen::hintAt (juce::Point<int> at) const
{
    const auto x = (float) at.x, y = (float) at.y;
    if (pick >= 0) return (pick & 1) != 0 ? "Click the knob this modulator should move." : "Click a shape. RANDOM and WANDER roam, FOLLOW hears the input, HIT and DICE react to every step.";
    if (table) return x < tabHeadW ? (y < tabTop ? "Back to the normal view." : "Click to choose another shape.") : "Click a field to add a target. Drag up or down for more or less, double-click for 0.";
    if (x < headW) return y >= rows[4] ? "Shows all targets at once, so one modulator can move several knobs." : juce::String();
    if (y < rows[2]) return "Click to choose the shape of the movement.";
    if (y < rows[3]) return "Click to switch: SYNC moves in time with the song, FREE runs on its own.";
    if (y < rows[4]) return "What this modulator moves. Click to choose something else.";
    const float in = std::fmod (x - headW, colW);
    return in < onX + onW + 2 ? "Switches this modulator on or off. All its settings stay." : in < mapX + mapW + 4 ? "Click MAP, then the knob it should move. With Shift you can pick several." : juce::String();
}

void Drawer::Screen::mouseDown (const juce::MouseEvent& e)
{
    const auto x = (float) e.x, y = (float) e.y;
    const auto set = proc.modulation();
    if (pick >= 0)
    {
        if (y < 30) { if (x > (float) getWidth() - 90) pick = -1; repaint(); return; }
        const int c = (int) (x / ((float) getWidth() / 6.0f)), r = (int) ((y - 32) / 39.0f), i = r * 6 + c, m = pick / 2;
        const bool target = (pick & 1) != 0;
        if (y < 32 || c > 5 || i >= (target ? fs::kNumTargets : (int) kNumShapes)) return;
        if (target) put (cellParam (m, i), 0.0f);            // the main target must not count twice
        put (param (m, target ? "Target" : "Shape"), (float) i);
        pick = -1; repaint();
        return;
    }
    if (table)
    {
        if (y < tabTop) { if (x < tabHeadW) showTable (false); return; }
        const int m = (int) ((y - tabTop) / tabRow), t = (int) ((x - tabHeadW) / tabCol);
        if (m >= kMods) return;
        if (x < tabHeadW) { pick = m * 2; repaint(); return; }
        if (t >= fs::kNumTargets) return;
        int main = set.slot[m].target;
        if (! fs::isActive (set.slot[m]) && t != main) { put (param (m, "Target"), (float) t); main = t; }   // the first field becomes the main target
        dragged = t == main ? param (m, "Depth") : cellParam (m, t);
        dragStart = dragged->convertFrom0to1 (dragged->getValue()); moved = false;
        dragged->beginChangeGesture();
        return;
    }
    if (x < headW) { if (y >= rows[4]) showTable (true); return; }
    const int m = (int) ((x - headW) / colW);
    if (m >= kMods) return;
    if (y < rows[2]) pick = m * 2;
    else if (y < rows[3]) { if (set.slot[m].shape != Dice) put (param (m, "Sync"), set.slot[m].sync ? 0.0f : 1.0f); }
    else if (y < rows[4]) pick = m * 2 + 1;
    else
    {
        const float in = x - headW - colW * (float) m;
        if (in < onX + onW + 2) proc.clickModOn (m);
        else if (in < mapX + mapW + 4) { if (onMap) onMap (m); }
        else for (int t = 0; t < fs::kNumTargets; ++t) if (t != set.slot[m].target && std::abs (amount (set.slot[m], t)) > 0.004f) { showTable (true); break; }
    }
    repaint();
}

void Drawer::Screen::mouseDrag (const juce::MouseEvent& e)
{
    if (dragged == nullptr || std::abs (e.getDistanceFromDragStartY()) < 2) return;
    moved = true;
    const float v = dragStart - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 600.0f : 110.0f);
    dragged->setValueNotifyingHost (dragged->convertTo0to1 (juce::jlimit (-1.0f, 1.0f, std::round (v * 100.0f) / 100.0f)));
    repaint();
}

void Drawer::Screen::mouseUp (const juce::MouseEvent&)
{
    if (dragged == nullptr) return;
    if (! moved && std::abs (dragStart) < 0.004f) dragged->setValueNotifyingHost (dragged->convertTo0to1 (0.4f));     // a plain click adds the target
    dragged->endChangeGesture();
    dragged = nullptr;
    repaint();
}

void Drawer::Screen::mouseDoubleClick (const juce::MouseEvent& e)
{
    if (! table || pick >= 0) return;
    const int m = (int) (((float) e.y - tabTop) / tabRow), t = (int) (((float) e.x - tabHeadW) / tabCol);
    if ((float) e.y < tabTop || (float) e.x < tabHeadW || m >= kMods || t >= fs::kNumTargets) return;
    if (dragged != nullptr) { dragged->endChangeGesture(); dragged = nullptr; }
    if (proc.modulation().slot[m].target == t) put (param (m, "Depth"), 0.0f);
    put (cellParam (m, t), 0.0f);
    repaint();
}
