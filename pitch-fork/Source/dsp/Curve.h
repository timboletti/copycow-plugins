#pragma once
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>

namespace pitchfork
{
/** Ein Kontrollpunkt. x = Position im Zyklus (0..1), y = -1..1,
    tension = Biegung des Segments NACH dem Punkt (-1..1), step = Wert halten statt gleiten. */
struct CurvePoint
{
    float x = 0, y = 0, tension = 0;
    bool step = false;
};

/** Kurve fester Groesse: kopierbar ohne Speicherallokation, daher audio-thread-tauglich. */
struct Curve
{
    static constexpr int maxPoints = 64;
    std::array<CurvePoint, maxPoints> pts {};
    int num = 0;

    bool add (CurvePoint p)
    {
        if (num >= maxPoints) return false;
        pts[(size_t) num++] = p;
        return true;
    }

    /** Sortiert, begrenzt und erzwingt Randpunkte bei x = 0 und x = 1. */
    void sanitise()
    {
        auto finite = [] (float v, float lo, float hi) { return std::isfinite (v) ? std::clamp (v, lo, hi) : 0.0f; };
        num = std::clamp (num, 0, maxPoints);
        for (int i = 0; i < num; ++i)
        {
            auto& p = pts[(size_t) i];
            p.x = finite (p.x, 0, 1);
            p.y = finite (p.y, -1, 1);
            p.tension = finite (p.tension, -1, 1);
        }
        std::stable_sort (pts.begin(), pts.begin() + num, [] (auto& a, auto& b) { return a.x < b.x; });
        if (num == 0) { add ({ 0, 0 }); add ({ 1, 0 }); }
        if (num == 1) add ({ 1, pts[0].y });
        pts[0].x = 0;
        pts[(size_t) num - 1].x = 1;
    }

    static float bend (float t, float tension)
    {
        if (tension == 0.0f) return t;
        // tension > 0: langsam beginnen, < 0: schnell beginnen
        return tension > 0 ? std::pow (t, 1.0f + 5.0f * tension) : 1.0f - std::pow (1.0f - t, 1.0f - 5.0f * tension);
    }

    float evaluate (float x) const
    {
        if (num < 2) return num == 1 ? pts[0].y : 0.0f;
        int lo = 0, hi = num - 1; // letzter Punkt mit pts[lo].x <= x
        while (hi - lo > 1) { const int m = (lo + hi) / 2; (pts[(size_t) m].x <= x ? lo : hi) = m; }
        const auto &a = pts[(size_t) lo], &b = pts[(size_t) hi];
        if (a.step) return x >= 1.0f && hi == num - 1 ? b.y : a.y;
        const float w = b.x - a.x;
        if (w <= 1.0e-6f) return b.y;
        return a.y + (b.y - a.y) * bend (std::clamp ((x - a.x) / w, 0.0f, 1.0f), a.tension);
    }
};

/** Uebergabe eines Wertes an den Audio-Thread ohne Sperre (Triple Buffer).
    Genau ein Schreiber (vom Aufrufer zu serialisieren), genau ein Leser. */
template <typename T>
class TripleBuffer
{
public:
    void write (const T& v)
    {
        slots[(size_t) back] = v;
        back = middle.exchange (back | dirty, std::memory_order_acq_rel) & 3;
    }
    /** true, wenn ein neuer Wert vorlag. */
    bool read (T& out)
    {
        if ((middle.load (std::memory_order_relaxed) & dirty) == 0) return false;
        front = middle.exchange (front, std::memory_order_acq_rel) & 3;
        out = slots[(size_t) front];
        return true;
    }
private:
    static constexpr int dirty = 4;
    std::array<T, 3> slots {};
    std::atomic<int> middle { 1 };
    int back = 0, front = 2;
};

/** Deterministischer Zufall: gleicher Seed und gleiche Position ergeben immer denselben Wert. */
inline uint32_t hash (uint32_t a, uint32_t b = 0, uint32_t c = 0)
{
    uint32_t h = a * 0x9E3779B1u ^ (b + 0x7F4A7C15u) * 0x85EBCA77u ^ (c + 0x165667B1u) * 0xC2B2AE3Du;
    h ^= h >> 15; h *= 0x2C1B3C6Du; h ^= h >> 12; h *= 0x297A2D39u; h ^= h >> 15;
    return h;
}
inline float rand01 (uint32_t a, uint32_t b = 0, uint32_t c = 0) { return (float) (hash (a, b, c) >> 8) / 16777216.0f; }
inline float randBi (uint32_t a, uint32_t b = 0, uint32_t c = 0) { return 2.0f * rand01 (a, b, c) - 1.0f; }

/** MUTATE: Wert der Kurve an Position x nach Veraenderung um amount (0..1).
    Stetig in amount, bei 0 exakt die Originalkurve. Reihenfolge der hoerbaren Eingriffe:
    Timing verbiegen -> Intensitaet -> zusaetzliche Steps -> einzelne Abschnitte invertieren. */
float evaluateMutated (const Curve&, float x, float amount, uint32_t seed);

enum class Shape { sine, triangle, saw, square, random, step };
Curve makeShape (Shape, uint32_t seed);

/** RANDOMIZE: musikalische Kurve im Raster; amount blendet zwischen alter (0) und neuer Kurve (1). */
Curve randomise (const Curve& current, uint32_t seed, float amount, float rangeSemitones);
} // namespace pitchfork
