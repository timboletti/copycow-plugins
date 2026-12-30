#include "Fields.h"
using namespace juce;

namespace
{
// Alle Masse vom unteren Rand aus, damit die Hoehe des Bereichs frei bleibt
struct Land { float base, height, wave, start, speed; Colour earth, furrow; };
const Land lands[3] = { { 34, 20, .0052f, .4f, 1.2f, Colour (0xff130d33), Colour (0xff2b2160) },
                        { 25, 18, .0070f, 2.6f, 2.4f, Colour (0xff1a1144), Colour (0xff372a78) },
                        { 15, 14, .0056f, 4.4f, 4.0f, Colour (0xff22164f), Colour (0xff45348f) } };
const Colour wood (0xff4a1633), beam (0xff8a3a5c), window (0xffc9a93a), post (0xff5a47a8), sun (0xff4a3a1c);
constexpr float barnX = 236, postGap = 58;

void line (Graphics& g, std::initializer_list<Point<float>> pts, Colour c, float w)
{
    Path p; bool first = true; for (auto& a : pts) { if (first) p.startNewSubPath (a); else p.lineTo (a); first = false; }
    g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded));
}
}

void Fields::setMode (int m) { mode = m; setVisible (m != off); height = {}; speed = {}; bubbles = {}; energy = barnLift = barnSpeed = 0; flying = false; repaint(); }

void Fields::bubble (float x, float size)
{
    // Startet unter der Erde und wird vom vorderen Feld verdeckt: sie steigt aus dem Boden, statt aufzuploppen
    const float r = 3 + dice.nextFloat() * (3 + 9 * size);
    bubbles[(size_t) nextBubble] = { x, hill (2, x) + r + 8, r, (dice.nextFloat() - .5f) * 18, -(float) getHeight() * (.22f + .3f * dice.nextFloat()), 0, 1.1f + dice.nextFloat() * .9f, dice.nextInt (3) };
    nextBubble = (nextBubble + 1) % (int) bubbles.size();
}

void Fields::step (float centre, float width, float value)
{
    if (mode == off) return;
    value = jlimit (-1.0f, 1.0f, value); if (std::abs (value) < .07f) value = .07f;   // auch ein Step ohne Pitch tippt den Boden leicht an
    // Breite des Steps, mit weichem Rand. Schmale Steps brauchen mehr Schwung, weil die Nachbarn sie festhalten
    const float half = jmax (width * .75f, 2.2f / (float) nodes), push = reach() * value * (mode == lively ? 16.0f : 10.5f) * (1 + .035f / jmax (.03f, width));
    for (int i = 0; i < nodes; ++i) if (const float d = std::abs (((float) i + .5f) / (float) nodes - centre) / half; d < 1) speed[(size_t) i] += push * (.5f + .5f * std::cos (d * MathConstants<float>::pi));
    energy = jmax (energy, 1.0f);
    if (dice.nextFloat() < std::abs (value) * (mode == lively ? 1.1f : .12f)) bubble ((centre + (dice.nextFloat() - .5f) * width) * (float) getWidth(), std::abs (value));
}

void Fields::shake() { for (int i = 0; i < 9; ++i) step (((float) i + dice.nextFloat()) / 9, .1f, .4f + .6f * dice.nextFloat()); }

void Fields::tick (float pitch, bool moving)
{
    if (mode == off) return;
    constexpr float dt = .025f; constexpr int sub = 5; constexpr float h = dt / sub;
    if (moving)
    {
        drift += dt;
        for (int i = 0; i < 3; ++i) { auto& l = levels[(size_t) i]; l += (jlimit (-1.0f, 1.0f, pitch) - l) * (1 - std::exp (-dt * (9.0f + 2.0f * (float) i) / 6.0f)); }   // die Huegel selbst bleiben traege
    }
    const bool was = bouncing();
    if (was)
    {
        // Membran: jedes Stueck haengt an einer Feder und zieht seine Nachbarn mit
        // CALM ist weicher aufgehaengt und schwingt kaum nach
        const float stiff = mode == lively ? 150.0f : 70.0f, damp = mode == lively ? 5.5f : 9.0f; constexpr float pull = 900;
        const float barnAt = barnX / jmax (1.0f, (float) getWidth()) * (float) nodes - .5f; const int b = jlimit (1, nodes - 2, roundToInt (barnAt));
        for (int k = 0; k < sub; ++k)
        {
            float left = height[0];
            for (int i = 0; i < nodes; ++i)
            {
                const float y = height[(size_t) i], right = height[(size_t) jmin (nodes - 1, i + 1)];
                speed[(size_t) i] += h * (-stiff * y - damp * speed[(size_t) i] + pull * (left - 2 * y + right)); left = y;
            }
            for (int i = 0; i < nodes; ++i) height[(size_t) i] += h * speed[(size_t) i];
            // Die Scheune steht nur lose: der Boden wirft sie hoch, die Schwerkraft holt sie zurueck
            const float ground = bounce (barnX); barnSpeed -= 1100 * h; barnLift += barnSpeed * h;
            if (barnLift <= ground) { barnLift = ground; barnSpeed = jmax (barnSpeed, jlimit (-400.0f, 330.0f, speed[(size_t) b] * .6f)); if (speed[(size_t) b] < 0) barnSpeed = jmin (barnSpeed, 0.0f); }
        }
        energy = 0; for (int i = 0; i < nodes; ++i) energy = jmax (energy, std::abs (height[(size_t) i]), std::abs (speed[(size_t) i]) * .06f);
        if (energy <= .12f) { height = {}; speed = {}; barnLift = barnSpeed = 0; }
    }
    flying = false; for (auto& q : bubbles) if (q.age < q.life) { flying = true; q.age += dt; q.x += (q.vx + std::sin (q.age * 6 + q.radius) * 10) * dt; q.y += q.vy * dt; }
    if (was || bouncing() || (moving && (++skip & 1) == 0)) repaint();   // in Ruhe reichen 20 Bilder pro Sekunde
}

float Fields::bounce (float x) const
{
    const float p = jlimit (0.0f, (float) nodes - 1.001f, x / jmax (1.0f, (float) getWidth()) * (float) nodes - .5f); const int i = (int) p; const float f = p - (float) i, y = height[(size_t) i] + (height[(size_t) i + 1] - height[(size_t) i]) * f, room = y > 0 ? reach() * 1.15f : mode == lively ? 23.0f : 14.0f;   // nach unten nur so tief, dass kein Loch entsteht
    return room * std::tanh (y / room);   // nie ueber den Rand hinaus
}

float Fields::hill (int i, float x) const
{
    const auto& l = lands[i]; const float u = levels[(size_t) i];
    const float shape = (std::sin (x * l.wave + l.start + drift * l.speed * .02f) + .45f * std::sin (x * l.wave * 2.1f + l.start * 2 + drift * l.speed * .03f)) * .5f + .6f;
    return jmin ((float) getHeight() + 6, (float) getHeight() - l.base - shape * l.height * (1 + u * .8f) - bounce (x) * (.6f + .2f * (float) i));
}

void Fields::paintField (Graphics& g, int i) const
{
    const auto& l = lands[i]; const float w = (float) getWidth(), h = (float) getHeight(); const float step = bouncing() ? 9.0f : 14.0f;
    std::array<float, 128> top; int n = 0; for (float x = 0; x <= w + step && n < (int) top.size(); x += step) top[(size_t) n++] = hill (i, x);   // einmal rechnen, fuenfmal zeichnen
    auto edge = [&] (float down) { Path p; p.preallocateSpace (3 * n + 8); for (int k = 0; k < n; ++k) { const Point<float> q ((float) k * step, top[(size_t) k] + down); if (k == 0) p.startNewSubPath (q); else p.lineTo (q); } return p; };
    Path area = edge (0); area.lineTo (w + step, h); area.lineTo (0, h); area.closeSubPath(); g.setColour (l.earth); g.fillPath (area);
    g.setColour (l.furrow); for (float d : { 7.0f, 16.0f, 27.0f, 40.0f }) if (*std::min_element (top.begin(), top.begin() + n) + d < h + 1) g.strokePath (edge (d), PathStrokeType (1, PathStrokeType::beveled));   // Furchen, nur wenn etwas davon zu sehen ist
    g.strokePath (edge (0), PathStrokeType (2, PathStrokeType::beveled));
}

void Fields::paintBarn (Graphics& g) const
{
    const float ground = hill (1, barnX) + 4, lift = jmax (0.0f, barnLift - bounce (barnX)), lean = jlimit (-.45f, .45f, (hill (1, barnX + 14) - hill (1, barnX - 14)) / 28 * (1 - jmin (1.0f, lift / 30)));
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (.68f).rotated (lean).translated (barnX, jmax (27.0f, ground - lift)));
    Path p; p.startNewSubPath (-19, 0); for (auto q : { Point<float> (-19, -19), { -12, -31 }, { 0, -37 }, { 12, -31 }, { 19, -19 }, { 19, 0 } }) p.lineTo (q); p.closeSubPath();
    g.setColour (wood); g.fillPath (p); g.setColour (beam); g.strokePath (p, PathStrokeType (2)); g.drawRect (-7.0f, -15.0f, 14.0f, 15.0f, 1.6f);
    line (g, { { -7, -15 }, { 7, 0 } }, beam, 1.4f); line (g, { { 7, -15 }, { -7, 0 } }, beam, 1.4f); g.setColour (window); g.fillRect (-3.0f, -28.0f, 6.0f, 6.0f);
}

void Fields::paintFence (Graphics& g) const
{
    const float step = bouncing() ? 9.0f : postGap / 2;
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
        const float grow = jmin (1.0f, .35f + b.age * 1.6f), r = b.radius * grow, squash = std::sin (b.age * 9) * .07f; const Rectangle<float> e (b.x - r * (1 + squash), b.y - r * (1 - squash), 2 * r * (1 + squash), 2 * r * (1 - squash));
        g.setColour (c.withAlpha (.22f)); g.fillEllipse (e); g.setColour (c.withAlpha (.85f)); g.drawEllipse (e, 1.6f); g.setColour (Colours::white.withAlpha (.7f)); g.fillEllipse (b.x - r * .5f, b.y - r * .55f, r * .4f, r * .4f);
    }
}

void Fields::paint (Graphics& g)
{
    const float x = (float) getWidth() * .8f, y = (float) getHeight() - 60 - levels[0] * 9; g.setColour (sun); g.fillEllipse (x - 12, y - 12, 24, 24);
    paintField (g, 0); paintField (g, 1); paintBarn (g); paintBubbles (g); paintField (g, 2); paintFence (g);
}
