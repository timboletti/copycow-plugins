#pragma once
#include <juce_gui_basics/juce_gui_basics.h>
#include <vector>

namespace ducks
{
/** Gemerkte Zeichnung aus fertig gerechneten Flächen. Linien in Flächen zu verwandeln ist das Teuerste am Bild,
    das passiert so nur noch, wenn sich etwas ändert. Bleibt in jeder Größe scharf. */
class Drawing
{
public:
    void clear() { parts.clear(); }
    bool isEmpty() const { return parts.empty(); }
    void fill (juce::Path p, juce::Colour c) { parts.push_back ({ std::move (p), c }); }
    void rect (float x, float y, float w, float h, juce::Colour c) { juce::Path p; p.addRectangle (x, y, w, h); fill (std::move (p), c); }
    void stroke (const juce::Path& p, float width, juce::Colour c)
    {
        juce::Path s;
        juce::PathStrokeType (width, juce::PathStrokeType::curved, juce::PathStrokeType::rounded).createStrokedPath (s, p, {}, 3.0f);
        fill (std::move (s), c);
    }
    void draw (juce::Graphics& g) const { for (auto& [p, c] : parts) { g.setColour (c); g.fillPath (p); } }

    /** Linie durch viele Punkte ohne die, die ohnehin auf der Geraden liegen (Abweichung unter 0,04 Punkt). */
    static juce::Path simplified (const std::vector<juce::Point<float>>& points)
    {
        juce::Path p;
        if (points.empty()) return p;
        p.startNewSubPath (points[0]);
        for (size_t from = 0; from + 1 < points.size();)
        {
            auto to = from + 1;
            for (; to + 1 < points.size() && to - from < 64; ++to)
            {
                const auto a = points[from], d = points[to + 1] - a;
                const auto length = juce::jmax (1.0e-6f, d.getDistanceFromOrigin());
                bool straight = true;
                for (auto i = from + 1; i <= to && straight; ++i) straight = std::abs ((points[i].x - a.x) * d.y - (points[i].y - a.y) * d.x) / length < 0.04f;
                if (! straight) break;
            }
            p.lineTo (points[to]);
            from = to;
        }
        return p;
    }
private:
    std::vector<std::pair<juce::Path, juce::Colour>> parts;
};
}
