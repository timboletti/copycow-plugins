#include "Fields.h"
using namespace juce;

namespace
{
// Alle Masse vom unteren Rand aus, damit die Hoehe des Bereichs frei bleibt
struct Land { float base, height, wave, start, speed; Colour earth, furrow; };
const Land lands[3] = { { 14, 20, .0052f, .4f, 1.2f, Colour (0xff130d33), Colour (0xff2b2160) },
                        { 6, 18, .0070f, 2.6f, 2.4f, Colour (0xff1a1144), Colour (0xff372a78) },
                        { -3, 14, .0056f, 4.4f, 4.0f, Colour (0xff22164f), Colour (0xff45348f) } };
const Colour wood (0xff4a1633), beam (0xff8a3a5c), window (0xffc9a93a), post (0xff5a47a8), sun (0xff4a3a1c);
constexpr float barnX = 236, postGap = 58;

void line (Graphics& g, std::initializer_list<Point<float>> pts, Colour c, float w)
{
    Path p; bool first = true; for (auto& a : pts) { if (first) p.startNewSubPath (a); else p.lineTo (a); first = false; }
    g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
}
}

bool Fields::boiling() const
{
    for (auto& b : bumps) if (b.age < 1.8f) return true;
    for (auto& b : bubbles) if (b.age < b.life) return true;
    return false;
}

void Fields::bubble (float x, float power)
{
    // Viele kleine, wenige richtig dicke. Kleine steigen schneller
    const float big = dice.nextFloat(), r = 3 + big * big * (8 + 13 * power), rise = (float) getHeight() * (.35f + .5f * dice.nextFloat()) * (1.25f - r / 60);
    bubbles[(size_t) nextBubble] = { x, hill (2, x) + r, r, (dice.nextFloat() - .5f) * 40, -rise, -dice.nextFloat() * .3f, .7f + dice.nextFloat() * 1.1f, dice.nextInt (3) };
    nextBubble = (nextBubble + 1) % (int) bubbles.size();
}

void Fields::burst (float strength, float where)
{
    if (mode == off || strength < .03f) return;
    const float power = strength * (mode == lively ? 1.7f : .95f), w = (float) getWidth();
    const int beulen = where < 0 ? (mode == lively ? 5 : 3) : 2;
    for (int i = 0; i < beulen; ++i)
    {
        const float x = where < 0 ? ((float) i + dice.nextFloat()) / (float) beulen * w : where * w + (dice.nextFloat() - .5f) * 110;
        bumps[(size_t) nextBump] = { x, 38 + dice.nextFloat() * 50, power * (34 + dice.nextFloat() * 30), 0 }; nextBump = (nextBump + 1) % (int) bumps.size();
        for (int n = roundToInt (power * (5 + dice.nextFloat() * 4)); --n >= 0;) bubble (x + (dice.nextFloat() - .5f) * 100, jmin (1.0f, power * .6f));
    }
}

void Fields::tick (float pitch, float phase, bool moving, float mix)
{
    if (mode == off) return;
    constexpr float dt = .025f; pitch = jlimit (-1.0f, 1.0f, pitch); quiet += dt;
    if (moving)
    {
        drift += dt;
        for (int i = 0; i < 3; ++i)
        {   // hinten traeger als vorne
            const float seconds = (mode == lively ? 2.0f : 6.0f) / (9.0f + 2.0f * (float) i); auto& l = levels[(size_t) i];
            l += (pitch - l) * (1 - std::exp (-dt / seconds));
        }
        // Kommen die Ereignisse dicht, wird jedes kleiner: dann koechelt es durchgehend, statt zu flackern
        const bool start = phase < lastPhase - .02f; const float jump = std::abs (pitch - lastPitch);
        if (start || jump > .2f) { const float room = jlimit (.3f, 1.0f, quiet / .35f) * mix; burst (room * (start ? 1.0f : jlimit (.3f, 1.0f, jump)), start ? -1.0f : phase); quiet = 0; }
        // Dazwischen brodelt es weiter, je weiter der Ton verschoben ist, desto mehr
        if (dice.nextFloat() < std::abs (pitch) * (mode == lively ? .55f : .2f)) bubble (dice.nextFloat() * (float) getWidth(), .25f + std::abs (pitch) * .4f);
    }
    lastPhase = phase; lastPitch = pitch;
    const bool busy = boiling(); for (auto& b : bumps) b.age += dt;
    for (auto& b : bubbles) if (b.age < b.life) { b.age += dt; if (b.age > 0) { b.x += (b.vx + std::sin (b.age * 9 + b.radius) * 16) * dt; b.y += b.vy * dt; } }
    if (busy || (moving && (++skip & 1) == 0)) repaint();   // in Ruhe reichen 20 Bilder pro Sekunde
}

float Fields::swell (int i, float x) const
{
    float sum = 0;
    for (auto& b : bumps)
    {   // hoch, zurueck, nachwabbeln. Die hinteren Felder folgen etwas spaeter
        const float t = b.age - .05f * (float) (2 - i); if (t <= 0 || t > 1.8f) continue;
        const float d = (x - b.x) / b.width; if (std::abs (d) > 2.6f) continue;
        sum += b.size * std::exp (-2.4f * t) * std::sin (10 * t) * 1.35f * std::exp (-d * d);
    }
    const float room = (float) getHeight() * .62f; sum *= .7f + .15f * (float) i;
    return sum > 0 ? room * std::tanh (sum / room) : sum * .6f;   // nie ueber den Rand hinaus, nach unten nur halb so tief
}

float Fields::hill (int i, float x) const
{
    const auto& l = lands[i]; const float u = levels[(size_t) i], tall = mode == lively ? 1.35f : 1.0f;
    const float shape = (std::sin (x * l.wave + l.start + drift * l.speed * .02f) + .45f * std::sin (x * l.wave * 2.1f + l.start * 2 + drift * l.speed * .03f)) * .5f + .6f;
    return jmin ((float) getHeight() + 6, (float) getHeight() - l.base - shape * l.height * tall * (1 + u * .8f) - swell (i, x));
}

void Fields::paintField (Graphics& g, int i) const
{
    const auto& l = lands[i]; const float w = (float) getWidth(), h = (float) getHeight(); const float step = boiling() ? 9.0f : 14.0f;
    auto edge = [&] (float down) { Path p; for (float x = 0; x <= w + step; x += step) { const Point<float> q (x, hill (i, x) + down); if (x == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; };
    Path area = edge (0); area.lineTo (w + step, h); area.lineTo (0, h); area.closeSubPath(); g.setColour (l.earth); g.fillPath (area);
    g.setColour (l.furrow); for (float d : { 7.0f, 16.0f, 28.0f }) g.strokePath (edge (d), PathStrokeType (1));   // Furchen
    g.strokePath (edge (0), PathStrokeType (2));
}

void Fields::paintBarn (Graphics& g) const
{
    // Bei einer Beule hebt sie ab und kippt
    const float lift = swell (1, barnX), lean = jlimit (-.5f, .5f, (swell (1, barnX + 14) - swell (1, barnX - 14)) * -.03f);
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (.68f * (1 - lift * .004f), .68f * (1 + lift * .008f)).rotated (lean).translated (barnX, jmax (27.0f, hill (1, barnX) + 4 - jmax (0.0f, lift) * .55f)));
    Path p; p.startNewSubPath (-19, 0); for (auto q : { Point<float> (-19, -19), { -12, -31 }, { 0, -37 }, { 12, -31 }, { 19, -19 }, { 19, 0 } }) p.lineTo (q); p.closeSubPath();
    g.setColour (wood); g.fillPath (p); g.setColour (beam); g.strokePath (p, PathStrokeType (2)); g.drawRect (-7.0f, -15.0f, 14.0f, 15.0f, 1.6f);
    line (g, { { -7, -15 }, { 7, 0 } }, beam, 1.4f); line (g, { { 7, -15 }, { -7, 0 } }, beam, 1.4f); g.setColour (window); g.fillRect (-3.0f, -28.0f, 6.0f, 6.0f);
}

void Fields::paintFence (Graphics& g) const
{
    const float step = boiling() ? 9.0f : postGap / 2;
    for (float down : { 4.0f, 8.0f })
    { Path p; for (float x = 24; x < (float) getWidth(); x += step) { const Point<float> q (x, hill (2, x) - down); if (x < 25) p.startNewSubPath (q); else p.lineTo (q); } g.setColour (post); g.strokePath (p, PathStrokeType (1.4f)); }
    for (float x = 24; x < (float) getWidth(); x += postGap) { const float y = hill (2, x); line (g, { { x, y + 2 }, { x, y - 11 } }, post, 2.4f); }
}

void Fields::paintBubbles (Graphics& g) const
{
    static const Colour tints[] = { colours::zero, colours::active, colours::curveGlow };
    for (auto& b : bubbles)
    {
        if (b.age <= 0 || b.age >= b.life) continue;
        const float left = b.life - b.age, top = jmax (b.radius, b.y); const Colour c = tints[b.tint];
        if (left < .13f || b.y < b.radius)
        {   // geplatzt: kurzer Kranz aus Spritzern
            const float p = 1 - jlimit (0.0f, 1.0f, left / .13f); if (b.y < b.radius && left > .13f) continue;
            for (int k = 0; k < 6; ++k) { const float a = (float) k * 1.0472f + b.radius, r0 = b.radius * (1 + p * .5f), r1 = b.radius * (1.4f + p * .9f); line (g, { { b.x + std::cos (a) * r0, top + std::sin (a) * r0 }, { b.x + std::cos (a) * r1, top + std::sin (a) * r1 } }, c.withAlpha (1 - p * .7f), 1.6f); }
            continue;
        }
        const float grow = jmin (1.0f, b.age * 7), r = b.radius * grow, squash = std::sin (b.age * 16) * .1f; const Rectangle<float> e (b.x - r * (1 + squash), b.y - r * (1 - squash), 2 * r * (1 + squash), 2 * r * (1 - squash));
        g.setColour (c.withAlpha (.22f)); g.fillEllipse (e); g.setColour (c.withAlpha (.85f)); g.drawEllipse (e, 1.6f); g.setColour (Colours::white.withAlpha (.7f)); g.fillEllipse (b.x - r * .5f, b.y - r * .55f, r * .4f, r * .4f);
    }
}

void Fields::paint (Graphics& g)
{
    const float x = (float) getWidth() * .8f, y = (float) getHeight() - 38 - levels[0] * 9; g.setColour (sun); g.fillEllipse (x - 12, y - 12, 24, 24);
    paintField (g, 0); paintField (g, 1); paintBarn (g); paintField (g, 2); paintFence (g); paintBubbles (g);
}
