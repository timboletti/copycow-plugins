#include "Curve.h"

namespace pitchfork
{
static float smooth (float a, float b, float v) { const float t = std::clamp ((v - a) / (b - a), 0.0f, 1.0f); return t * t * (3 - 2 * t); }

float evaluateMutated (const Curve& c, float x, float m, uint32_t seed)
{
    if (m <= 0.0f) return c.evaluate (x);
    constexpr int cells = 8;
    // 1. Rhythmus: stueckweise lineare Zeitverbiegung, bleibt monoton
    const float px = x * cells;
    const int i = std::min (cells - 1, (int) px);
    auto node = [&] (int k) { return k <= 0 ? 0.0f : k >= cells ? 1.0f : ((float) k + 0.45f * m * randBi (seed, 11, (uint32_t) k)) / cells; };
    float y = c.evaluate (std::clamp (node (i) + (node (i + 1) - node (i)) * (px - (float) i), 0.0f, 1.0f));
    // 2. Intensitaet
    y *= 1.0f + 0.35f * m;
    // 3. Steps ergaenzen: Haelfte der 16tel-Zellen bekommt einen Versatz
    const auto cell = (uint32_t) std::min (15, (int) (x * 16));
    if (rand01 (seed, 12, cell) < 0.5f) y += 0.7f * smooth (0.2f, 1.0f, m) * randBi (seed, 13, cell);
    // 4. Abschnitte (Viertel des Zyklus) invertieren
    if (rand01 (seed, 14, (uint32_t) (i / 2)) < 0.5f) y *= 1.0f - 2.0f * smooth (0.45f, 1.0f, m);
    return std::clamp (y, -1.0f, 1.0f);
}

Curve makeShape (Shape s, uint32_t seed)
{
    Curve c;
    switch (s)
    {
        case Shape::sine:
            // 16 gerade Teilstuecke, Abweichung vom Sinus unter 2 %
            for (int i = 0; i < 16; ++i) c.add ({ (float) i / 16, std::sin (6.2831853f * (float) i / 16), 0 });
            c.add ({ 1, 0 });
            break;
        case Shape::triangle: c.add ({ 0, 0 }); c.add ({ .25f, 1 }); c.add ({ .75f, -1 }); c.add ({ 1, 0 }); break;
        case Shape::saw:      c.add ({ 0, 1 }); c.add ({ 1, -1 }); break;
        case Shape::square:   c.add ({ 0, 1, 0, true }); c.add ({ .5f, -1, 0, true }); c.add ({ 1, -1 }); break;
        case Shape::random:
            for (int i = 0; i <= 8; ++i) c.add ({ (float) i / 8, randBi (seed, 21, (uint32_t) (i % 8)), 0.4f * randBi (seed, 22, (uint32_t) i) });
            break;
        case Shape::step:
            for (int i = 0; i < 8; ++i) c.add ({ (float) i / 8, std::round (4 * randBi (seed, 23, (uint32_t) i)) / 4, 0, true });
            c.add ({ 1, 0 });
            break;
    }
    c.sanitise();
    return c;
}

Curve randomise (const Curve& cur, uint32_t seed, float amount, float range)
{
    range = std::max (1.0f, std::abs (range)); // negativer Range dreht nur die Richtung um
    // Zielwerte: konsonante Intervalle, soweit sie in den Pitch Range passen
    static constexpr float intervals[] = { 0, 3, 5, 7, 12, 19, 24, 36, 48 };
    const int grid = rand01 (seed, 31) < 0.6f ? 8 : 16;
    const float stepBias = rand01 (seed, 32);   // 0 = gleitend, 1 = Steps
    const float density = 0.35f + 0.5f * rand01 (seed, 33);
    auto level = [&] (int i)
    {
        const auto u = (uint32_t) i;
        if (range < 3.0f) return randBi (seed, 34, u);
        int n = 0; while (n < 9 && intervals[n] <= range) ++n;
        const float v = intervals[(size_t) (rand01 (seed, 34, u) * (float) n)] / range;
        return rand01 (seed, 35, u) < 0.6f ? -v : v;
    };
    Curve r;
    for (int i = 0; i < grid; ++i)
        // Schwere Zaehlzeiten bekommen eher einen Punkt
        if (i == 0 || rand01 (seed, 36, (uint32_t) i) < density * (i % 4 == 0 ? 1.4f : i % 2 == 0 ? 1.0f : 0.5f))
            r.add ({ (float) i / (float) grid, i == 0 && rand01 (seed, 37) < 0.5f ? 0.0f : level (i),
                     0.6f * randBi (seed, 38, (uint32_t) i), rand01 (seed, 39, (uint32_t) i) < stepBias });
    r.add ({ 1, rand01 (seed, 40) < 0.6f ? 0.0f : r.pts[0].y });
    amount = std::clamp (amount, 0.0f, 1.0f);
    for (int i = 0; i < r.num; ++i)
    {
        auto& p = r.pts[(size_t) i];
        p.y = cur.evaluate (p.x) * (1 - amount) + p.y * amount;
    }
    r.sanitise();
    return r;
}
} // namespace pitchfork
