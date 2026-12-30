#pragma once
#include <juce_core/juce_core.h>
#include <vector>

namespace timeduck
{
enum class Shape { pump = 0, hold, sine, triangle, sawUp, sawDown, square, custom };
inline const juce::StringArray shapeNames { "Pump", "Hold", "Sine", "Triangle", "Saw Up", "Saw Down", "Square", "Custom" };

/** Ein Punkt der Kurve. x = Position im Zyklus, y = Lautstärke (1 offen, 0 geduckt).
    bend krümmt die Strecke bis zum nächsten Punkt, -1..1. */
struct CurvePoint { float x = 0, y = 1, bend = 0; };

/** Kurve aus höchstens 32 Punkten. Erster Punkt liegt immer auf x = 0, letzter auf x = 1. */
class Curve
{
public:
    static constexpr int maxPoints = 32;

    Curve() : points { { 0, 0, 0 }, { 1, 1, 0 } } {}
    explicit Curve (std::vector<CurvePoint> p) : points (std::move (p)) { sanitise(); }
    static Curve forShape (Shape);

    float valueAt (float x) const noexcept;
    const std::vector<CurvePoint>& getPoints() const noexcept { return points; }

    int addPoint (float x, float y);           // liefert den Index, -1 wenn voll
    void removePoint (int index);              // Endpunkte bleiben
    void movePoint (int index, float x, float y);
    int wrapPoint (int index);                 // vom Ende an den Anfang oder zurück, liefert den neuen Index
    void setBend (int index, float bend);

    juce::String toString() const;
    static Curve fromString (const juce::String&);     // ungültige Daten ergeben die Pump-Kurve

private:
    void sanitise();
    std::vector<CurvePoint> points;
};
}
