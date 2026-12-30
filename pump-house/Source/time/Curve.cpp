#include "Curve.h"
#include <algorithm>
#include <cmath>

namespace timeduck
{
namespace
{
    /** Krümmung: 0 gerade, positiv erst schnell dann langsam, negativ umgekehrt. */
    float bent (float t, float bend) noexcept
    {
        if (std::abs (bend) < 0.001f) return t;
        const auto k = std::exp2 (std::abs (bend) * 3.5f);
        return bend > 0 ? 1.0f - std::pow (1.0f - t, k) : std::pow (t, k);
    }
}

Curve Curve::forShape (Shape s)
{
    switch (s)
    {
        case Shape::hold:     return Curve ({ { 0, 0, 0 }, { 0.2f, 0, -0.25f }, { 0.45f, 0.5f, 0.25f }, { 0.7f, 1, 0 }, { 1, 1, 0 } });
        case Shape::sine:     return Curve ({ { 0, 0, -0.24f }, { 0.25f, 0.5f, 0.24f }, { 0.5f, 1, -0.24f }, { 0.75f, 0.5f, 0.24f }, { 1, 0, 0 } });
        case Shape::triangle: return Curve ({ { 0, 0, 0 }, { 0.5f, 1, 0 }, { 1, 0, 0 } });
        case Shape::sawUp:    return Curve ({ { 0, 0, 0 }, { 1, 1, 0 } });
        case Shape::sawDown:  return Curve ({ { 0, 1, 0 }, { 1, 0, 0 } });
        case Shape::square:   return Curve ({ { 0, 0, 0 }, { 0.5f, 0, 0 }, { 0.5f, 1, 0 }, { 1, 1, 0 } });
        case Shape::pump:
        case Shape::custom:   break;
    }
    return Curve ({ { 0, 0, 0 }, { 0.06f, 0, 0.32f }, { 0.8f, 1, 0 }, { 1, 1, 0 } });
}

float Curve::valueAt (float x) const noexcept
{
    x = juce::jlimit (0.0f, 1.0f, x);
    // letzter Punkt mit p.x <= x: an senkrechten Kanten gilt der spätere Wert
    size_t i = 0;
    while (i + 2 < points.size() && points[i + 1].x <= x) ++i;
    const auto& a = points[i];
    const auto& b = points[i + 1];
    const auto width = b.x - a.x;
    if (width < 1.0e-6f) return b.y;
    return a.y + (b.y - a.y) * bent (juce::jlimit (0.0f, 1.0f, (x - a.x) / width), a.bend);
}

int Curve::addPoint (float x, float y)
{
    if ((int) points.size() >= maxPoints) return -1;
    x = juce::jlimit (0.0f, 1.0f, x);
    int i = 1;
    while (i < (int) points.size() - 1 && points[(size_t) i].x <= x) ++i;
    points.insert (points.begin() + i, { x, juce::jlimit (0.0f, 1.0f, y), 0 });
    return i;
}

void Curve::removePoint (int i)
{
    if (i > 0 && i < (int) points.size() - 1) points.erase (points.begin() + i);
}

void Curve::movePoint (int i, float x, float y)
{
    if (! juce::isPositiveAndBelow (i, (int) points.size())) return;
    auto& p = points[(size_t) i];
    p.y = juce::jlimit (0.0f, 1.0f, y);
    if (i > 0 && i < (int) points.size() - 1)
        p.x = juce::jlimit (points[(size_t) i - 1].x, points[(size_t) i + 1].x, x);
}

int Curve::wrapPoint (int i)
{
    const auto last = (int) points.size() - 2;          // letzter Punkt vor dem Taktende
    if (last < 1 || (i != 1 && i != last)) return i;
    auto p = points[(size_t) i];
    const auto toStart = last > 1 ? i == last : p.x > 0.5f;
    p.x = toStart ? 0.0f : 1.0f;
    points.erase (points.begin() + i);
    const auto target = toStart ? 1 : last;
    points.insert (points.begin() + target, p);
    return target;
}

void Curve::setBend (int i, float bend)
{
    if (juce::isPositiveAndBelow (i, (int) points.size() - 1)) points[(size_t) i].bend = juce::jlimit (-1.0f, 1.0f, bend);
}

void Curve::sanitise()
{
    for (auto& p : points)
    {
        if (! std::isfinite (p.x) || ! std::isfinite (p.y) || ! std::isfinite (p.bend)) { points.clear(); break; }
        p.x = juce::jlimit (0.0f, 1.0f, p.x);
        p.y = juce::jlimit (0.0f, 1.0f, p.y);
        p.bend = juce::jlimit (-1.0f, 1.0f, p.bend);
    }
    if (points.size() < 2 || (int) points.size() > maxPoints) { points = forShape (Shape::pump).points; return; }
    std::stable_sort (points.begin(), points.end(), [] (auto& a, auto& b) { return a.x < b.x; });
    points.front().x = 0;
    points.back().x = 1;
}

juce::String Curve::toString() const
{
    juce::StringArray a;
    for (auto& p : points) a.add (juce::String (p.x, 5) + " " + juce::String (p.y, 5) + " " + juce::String (p.bend, 4));
    return a.joinIntoString (";");
}

Curve Curve::fromString (const juce::String& s)
{
    std::vector<CurvePoint> v;
    for (auto& part : juce::StringArray::fromTokens (s.substring (0, 4096), ";", ""))
    {
        const auto n = juce::StringArray::fromTokens (part, " ", "");
        if (n.size() == 3) v.push_back ({ n[0].getFloatValue(), n[1].getFloatValue(), n[2].getFloatValue() });
    }
    return Curve (std::move (v));
}
}
