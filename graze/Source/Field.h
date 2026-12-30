// Alles, was auf dem Land waechst und laeuft: Pflanzen je Genre und je Trommel, Felder, Kuh. Wird nur von Editor.cpp eingebunden.
// Vorlage: Artifact "Copycow GRAZE Mockup", Bild "GRAZE 6: das Land"
#pragma once

namespace field
{
using P = Point<float>;
const Colour ground (0xff07131a), line (0xff1d3d42), grassy (0xff5fd6a0), tip (0xffd9f7b8), milk (0xfff5ecd7), dim (0xff7fa39c), sun (0xffffd566), hot (0xffff6f91), tan (0xffd9a86c), rosy (0xffff7d95), orange (0xfff09a4e), leaf (0xff4fae83), pale (0xff456a68);
constexpr float pi = MathConstants<float>::pi;

inline float rn (float n) { const double x = std::sin (n * 127.1 + 311.7) * 43758.5453; return (float) (x - std::floor (x)); }
inline float wind (float x, float y, float t) { return std::sin (x * 0.011f + t * 1.1f) * 0.55f + std::sin (x * 0.023f - y * 0.02f + t * 1.9f) * 0.25f + std::sin (t * 0.4f + y * 0.01f) * 0.2f; }

// Ein Stift: merkt sich, wie hell ein frisch getroffener Halm leuchtet
struct Pen
{
    Graphics& g; float lit = 0;
    Colour c (Colour q) const { return lit > 0.02f ? q.interpolatedWith (milk, jmin (1.0f, lit) * 0.85f) : q; }
    void el (float x, float y, float a, float b, float r, Colour q) const { g.setColour (c (q)); if (std::abs (r) < 0.001f) { g.fillEllipse (x - a, y - b, 2 * a, 2 * b); return; } Path p; p.addEllipse (-a, -b, 2 * a, 2 * b); g.fillPath (p, AffineTransform::rotation (r).translated (x, y)); }
    void dome (float x, float y, float a, float b, Colour q) const { Path p; p.addCentredArc (x, y, a, b, 0, -pi * 0.5f, pi * 0.5f, true); p.closeSubPath(); g.setColour (c (q)); g.fillPath (p); }
    void blade (float x, float y, float h, float lean, float w, Colour q) const
    {
        const float tx = x + lean * h, ty = y - h * (1 - std::abs (lean) * 0.22f), mx = x + lean * h * 0.22f, my = y - h * 0.58f; Path p; p.startNewSubPath (x - w * 0.5f, y); p.quadraticTo (mx - w * 0.42f, my, tx, ty); p.quadraticTo (mx + w * 0.42f, my, x + w * 0.5f, y); p.closeSubPath(); g.setColour (c (q)); g.fillPath (p);
    }
    P stem (float x, float y, float h, float s, float w, Colour q) const { const P e (x + s * h, y - h); curve ({ x, y }, { x, y - h * 0.6f }, e, w, q); return e; }
    void curve (P a, P m, P b, float w, Colour q) const { Path p; p.startNewSubPath (a); p.quadraticTo (m, b); g.setColour (c (q)); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
    void straight (P a, P b, float w, Colour q) const { Path p; p.startNewSubPath (a); p.lineTo (b); g.setColour (c (q)); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); }
};

//==============================================================================
// Was je Genre waechst, Reihenfolge wie kGenreNames: Farbe der Pflanze, Ton des Bodens
struct Crop { const char* name; uint32 col, soil; };
const Crop crops[graze::kGenres] = { { "CABBAGE", 0xffa58be0, 0xff3a3560 }, { "TULIPS", 0xffff8f8a, 0xff5c3440 }, { "ASPARAGUS", 0xff8fe3d2, 0xff1f5058 }, { "CHILI", 0xffff5a4d, 0xff5a2a30 }, { "RADISH", 0xffff7fae, 0xff54304a }, { "FERN", 0xff3fbf7c, 0xff164a3c }, { "CORN", 0xffffd566, 0xff5c4c26 }, { "GRASS ;)", 0xff8fe06a, 0xff24563a },
                                       { "MUSHROOMS", 0xffe8d9bd, 0xff4a4038 }, { "DANDELION", 0xfff5f1e6, 0xff3c4c66 }, { "MILLET", 0xffe58a4a, 0xff5e3c28 }, { "PINEAPPLE", 0xfff7b84b, 0xff5a4422 }, { "COFFEE", 0xffe8524f, 0xff3d4430 }, { "STRELITZIA", 0xffff9d3c, 0xff1f5348 }, { "PALM", 0xff59cf9b, 0xff5a5034 }, { "LILY", 0xffcfa4ff, 0xff46365e } };

inline void crop (Graphics& g, int genre, float x, float y, float h, float s, float lit)
{
    const Pen p { g, lit }; const Colour col (crops[genre].col); const float r = h * 0.24f; h *= 1 + lit * 0.2f; P e;
    switch (genre)
    {
        case 0: p.el (x - r * 0.7f, y - r * 0.5f, r * 0.9f, r * 0.55f, 0.5f, leaf); p.el (x + r * 0.7f, y - r * 0.5f, r * 0.9f, r * 0.55f, -0.5f, leaf); p.el (x, y - r * 1.15f, r * 1.12f, r * 1.05f, 0, col); p.el (x - r * 0.3f, y - r * 1.4f, r * 0.35f, r * 0.5f, 0.5f, Colour (0xffc9b6f2)); break;
        case 1:
        {
            e = p.stem (x, y, h * 0.7f, s, 0.9f, leaf); p.blade (x, y, h * 0.5f, 0.5f, 1.6f, leaf); Path t; t.startNewSubPath (e.x - r * 0.7f, e.y - r); t.lineTo (e.x - r * 0.3f, e.y - r * 0.45f); t.lineTo (e.x, e.y - r * 1.2f); t.lineTo (e.x + r * 0.3f, e.y - r * 0.45f); t.lineTo (e.x + r * 0.7f, e.y - r); t.quadraticTo (e.x + r * 0.8f, e.y + r * 0.5f, e.x, e.y + r * 0.5f); t.quadraticTo (e.x - r * 0.8f, e.y + r * 0.5f, e.x - r * 0.7f, e.y - r); t.closeSubPath(); g.setColour (p.c (col)); g.fillPath (t); break;
        }
        case 2: p.straight ({ x, y }, { x + s * h * 0.3f, y - h * 0.85f }, h * 0.15f, col); p.el (x + s * h * 0.3f, y - h * 0.82f, h * 0.11f, h * 0.17f, 0, Colour (0xffd9f7f0)); break;
        case 3: e = p.stem (x, y, h * 0.8f, s, 0.9f, leaf); p.blade (x, y - h * 0.35f, h * 0.4f, -0.8f, 1.8f, leaf); p.curve ({ e.x + 0.5f, e.y }, { e.x + r, e.y + r * 0.4f }, { e.x + r * 0.7f, e.y + r * 1.7f }, h * 0.14f, col); break;
        case 4: p.el (x, y - r * 0.75f, r * 0.85f, r * 0.85f, 0, col); p.el (x, y - r * 0.15f, r * 0.35f, r * 0.3f, 0, milk); for (float q : { -1.0f, 1.0f }) p.blade (x, y - r * 1.4f, h * 0.5f, q * 0.45f + s, 2, leaf); break;
        case 5: for (float q : { -1.0f, -0.45f, 0.45f, 1.0f }) p.curve ({ x, y }, { x + q * h * 0.2f, y - h * 0.8f }, { x + (q + s) * h * 0.48f, y - h * (1.05f - std::abs (q) * 0.55f) }, h * 0.11f, q * q > 0.5f ? Colour (0xff2c9763) : col); break;
        case 6: p.stem (x, y, h, s * 0.5f, 1, leaf); p.blade (x, y - h * 0.1f, h * 0.75f, 0.55f + s, 2, leaf); p.blade (x, y - h * 0.1f, h * 0.6f, -0.6f + s, 2, leaf); p.el (x + s * h * 0.3f + r * 0.2f, y - h * 0.62f, r * 0.5f, r * 1.05f, 0.12f, col); break;
        case 7:
        {
            const float by = y - h * 0.3f; p.stem (x, y, h * 0.4f, 0, 0.9f, leaf);
            for (int i = -3; i <= 3; ++i) { const float n = h * (i ? 0.82f - (float) std::abs (i) * 0.15f : 0.84f); Path t; t.startNewSubPath (0, 0); t.quadraticTo (-n * 0.17f, -n * 0.5f, 0, -n); t.quadraticTo (n * 0.17f, -n * 0.5f, 0, 0); g.setColour (p.c (i % 2 ? Colour (0xff5fc254) : col)); g.fillPath (t, AffineTransform::rotation ((float) i * 0.46f + s * 0.8f).translated (x, by)); } break;
        }
        case 8: g.setColour (p.c (col)); g.fillRect (x - r * 0.24f, y - h * 0.5f, r * 0.48f, h * 0.5f); p.dome (x, y - h * 0.45f, r * 1.15f, r * 1.25f, Colour (0xffd9685f)); if (h > 6) { p.el (x - r * 0.4f, y - h * 0.56f, r * 0.2f, r * 0.16f, 0, col); p.el (x + r * 0.4f, y - h * 0.62f, r * 0.17f, r * 0.14f, 0, col); } break;
        case 9: e = p.stem (x, y, h * 0.75f, s, 0.8f, leaf); p.el (e.x, e.y, r * 1.15f, r * 1.15f, 0, col.withMultipliedAlpha (0.3f)); for (int i = 0; i < 7; ++i) p.el (e.x + std::cos ((float) i * 0.9f) * r * 0.85f, e.y + std::sin ((float) i * 0.9f) * r * 0.85f, r * 0.18f, r * 0.18f, 0, col); p.el (e.x, e.y, r * 0.25f, r * 0.25f, 0, col); break;
        case 10: { e = p.stem (x, y, h * 0.8f, s, 1, leaf); p.blade (x, y - h * 0.1f, h * 0.5f, 0.6f, 2, leaf); const P at[] = { { 0, -0.6f }, { -0.45f, 0 }, { 0.45f, 0 }, { 0, 0.35f }, { -0.25f, 0.8f }, { 0.25f, 0.8f } }; for (auto& q : at) p.el (e.x + q.x * r, e.y + q.y * r, r * 0.42f, r * 0.42f, 0, col); break; }
        case 11: p.el (x, y - r * 1.05f, r * 0.72f, r * 1.05f, 0, col); p.straight ({ x - r * 0.6f, y - r * 1.4f }, { x + r * 0.6f, y - r * 0.7f }, 0.7f, Colour (0xffb87a28)); p.straight ({ x + r * 0.6f, y - r * 1.4f }, { x - r * 0.6f, y - r * 0.7f }, 0.7f, Colour (0xffb87a28)); for (float q : { -1.0f, 0.0f, 1.0f }) p.blade (x, y - r * 1.95f, h * 0.4f, q * 0.55f + s, 1.8f, leaf); break;
        case 12: { p.stem (x, y, h * 0.8f, s, 1, Colour (0xff9a7a56)); for (float q : { -1.0f, 1.0f }) p.blade (x, y - h * 0.4f, h * 0.5f, q * 0.8f + s, 3, leaf); const P at[] = { { -0.62f, 0.34f }, { 0.62f, 0.4f }, { 0, 0.58f }, { -0.5f, 0.74f }, { 0.5f, 0.8f } }; for (auto& q : at) p.el (x + q.x * r, y - h * q.y, r * 0.42f, r * 0.42f, 0, col); break; }
        case 13: e = p.stem (x, y, h * 0.62f, s, 1.1f, leaf); p.blade (e.x, e.y + 1, h * 0.5f, 0.75f, 2.6f, col); p.blade (e.x, e.y + 1, h * 0.5f, 0.3f, 2.4f, sun); p.blade (e.x, e.y + 1, h * 0.42f, -0.3f, 2, Colour (0xff6fb6ff)); p.blade (x, y, h * 0.5f, -0.55f, 2.2f, leaf); break;
        case 14: e = p.stem (x, y, h * 0.75f, 0.16f + s * 0.6f, 1.4f, Colour (0xffb08a5c)); for (float q : { -1.0f, -0.5f, 0.5f, 1.0f }) p.curve (e, { e.x + q * r * 1.1f, e.y - r * 1.1f }, { e.x + q * r * 1.9f, e.y + r * (0.2f + 0.5f * (1 - std::abs (q))) }, h * 0.1f, col); break;
        default: e = p.stem (x, y, h * 0.62f, s, 1, leaf); p.blade (e.x, e.y + r * 0.4f, h * 0.46f, 0, 3, col); p.blade (e.x, e.y + r * 0.4f, h * 0.42f, 0.75f, 2.6f, col); p.blade (e.x, e.y + r * 0.4f, h * 0.42f, -0.75f, 2.6f, col); p.blade (x, y, h * 0.4f, 0.5f, 2, leaf); break;
    }
}

//==============================================================================
// Je Trommel eine Pflanze: Kick Kartoffel, Snare Mohn, Toms Kuerbis, Rim Moehre, Clap Gaensebluemchen, Hats Gras und Schilf, Crash Sonnenblume, Ride Weizen
inline void drum (Graphics& g, int lane, float x, float y, float h, float s, float lit)
{
    const Pen p { g, lit }; h *= 1 + lit * 0.16f;
    auto flower = [&] (Colour col, int n, float r, float a, float b, Colour heart) { const auto e = p.stem (x, y, h * 0.82f, s, 1.3f, leaf); p.blade (x, y, h * 0.42f, 0.7f, 2.4f, leaf); for (int i = 0; i < n; ++i) { const float q = (float) i / (float) n * 2 * pi + s; p.el (e.x + std::cos (q) * r * 0.72f, e.y + std::sin (q) * r * 0.72f, r * a, r * b, q, col); } p.el (e.x, e.y, r * 0.42f, r * 0.42f, 0, heart); };
    auto tuft = [&] { for (int i = 0; i < 5; ++i) { const float q = (float) i / 2 - 1; p.blade (x + q * h * 0.24f, y, h * (1 - std::abs (q) * 0.35f) * (0.86f + rn ((float) (i + lane)) * 0.25f), q * 0.32f + s * 1.3f, 2.7f, i % 2 ? tip : grassy); } };
    switch (lane)
    {
        case 0: for (float q : { -1.0f, 0.0f, 1.0f }) p.blade (x + q * 2, y, h * (std::abs (q) > 0.5f ? 0.55f : 0.72f), q * 0.75f + s, 5, std::abs (q) > 0.5f ? leaf : grassy); p.el (x - 4, y + 4.4f, 4.6f, 3.3f, 0.3f, tan); p.el (x + 4.2f, y + 4.8f, 4, 3, -0.4f, Colour (0xffc08e55)); p.el (x - 5, y + 3.6f, 0.7f, 0.6f, 0, Colour (0xff8a6238)); p.el (x + 5, y + 5, 0.7f, 0.6f, 0, Colour (0xff7a5530)); break;
        case 1: flower (rosy, 4, 3.4f, 0.82f, 0.72f, Colour (0xff4a2a2a)); break;
        case 2: case 3: case 4: { const float r = h * 0.34f; const Colour side (0xffd67f3a); p.el (x - r * 0.55f, y - r * 0.75f, r * 0.62f, r * 0.76f, 0, side); p.el (x + r * 0.55f, y - r * 0.75f, r * 0.62f, r * 0.76f, 0, side); p.el (x, y - r * 0.78f, r * 0.56f, r * 0.84f, 0, orange); p.blade (x, y - r * 1.5f, r * 0.8f, 0.5f + s, 2.6f, leaf); break; }
        case 5: { for (float q : { -1.0f, 0.0f, 1.0f }) p.blade (x, y, h * 0.62f, q * 0.5f + s, 2.6f, std::abs (q) > 0.5f ? leaf : grassy); Path c; c.startNewSubPath (x - 3.2f, y); c.lineTo (x + 3.2f, y); c.lineTo (x + 0.5f, y + 8.5f); c.lineTo (x - 0.5f, y + 8.5f); c.closeSubPath(); g.setColour (p.c (orange)); g.fillPath (c); break; }
        case 6: flower (milk, 8, 4, 0.62f, 0.3f, sun); break;
        case 7: tuft(); break;
        case 8: { tuft(); const auto e = p.stem (x, y, h * 1.12f, s, 1.2f, leaf); p.el (e.x, e.y + 2, 1.7f, 4.2f, s, tan); break; }
        case 9: flower (sun, 8, 5, 0.62f, 0.3f, Colour (0xff4a2a2a)); break;
        default: { const auto e = p.stem (x, y, h, s, 1.2f, Colour (0xffb98f43)); for (int i = 0; i < 4; ++i) for (float q : { -1.0f, 1.0f }) p.el (e.x + q * 1.7f - s * (float) i * 2.4f, e.y + (float) i * 3.1f, 1.2f, 2.4f, q * 0.5f + s, sun); break; }
    }
}
inline void sprout (Graphics& g, float x, float y, float s, float seed) { const Pen p { g }; for (int i = 0; i < 2; ++i) p.blade (x + (i ? 2.0f : -2.0f), y, 5.5f * (0.6f + rn (seed + (float) i) * 0.3f), (i ? 0.3f : -0.3f) + s, 1.7f, Colour (i ? 0xff3f9a80 : 0xff2f7a68)); }

// Fertig gezeichnete Pflanzen aufheben: je Art, Hoehe und Wind ein kleines Bild. Spart fast die ganze Zeichenarbeit
class Shed
{
public:
    void draw (Graphics& g, int kind, float x, float y, float h, float s)   // kind: 0 bis 15 Genre, ab 16 Trommel
    {
        const int hh = jmax (4, roundToInt (h * 2)), ss = roundToInt (s / 0.035f), key = kind * 65536 + hh * 256 + ss + 128; auto it = store.find (key);
        if (it == store.end())
        {
            if (store.size() > 3000) store.clear(); const float height = (float) hh * 0.5f, half = std::ceil (height * 1.1f) + 6; Image i (Image::ARGB, (int) (half * 2 * scale), (int) (half * 2 * scale), true);
            { Graphics q (i); q.addTransform (AffineTransform::scale (scale)); if (kind < graze::kGenres) crop (q, kind, half, half * 1.45f, height, (float) ss * 0.035f, 0); else drum (q, kind - graze::kGenres, half, half * 1.45f, height, (float) ss * 0.035f, 0); }
            it = store.emplace (key, Item { i, half }).first;
        }
        g.drawImageTransformed (it->second.image, AffineTransform::scale (1.0f / scale).translated (x - it->second.half, y - it->second.half * 1.45f));
    }
private:
    static constexpr float scale = 2.0f; struct Item { Image image; float half; }; std::map<int, Item> store;
};

//==============================================================================
// Das Land liegt leicht schraeg: Feldkoordinate 0 bis 8 zu Punkt im Display und zurueck
constexpr float top = 68, bottom = 332, middle = 256, back = 356, front = 472;
inline P at (float a, float b) { const float q = b / 8, z = q * 0.72f + q * q * 0.28f; return { middle + (a / 8 - 0.5f) * (back + (front - back) * z), top + (bottom - top) * z }; }
inline float near (float b) { const float q = b / 8; return 0.82f + 0.3f * (q * 0.72f + q * q * 0.28f); }
inline P inverse (P p) { float lo = 0, hi = 8; for (int k = 0; k < 20; ++k) { const float m = (lo + hi) * 0.5f; (at (0, m).y < p.y ? lo : hi) = m; } const float l = at (0, lo).x, r = at (8, lo).x; return { (p.x - l) / (r - l), lo / 8 }; }   // 0 bis 1
inline Path plot (float i, float j, float w, float h, float gapX = 0, float gapY = 0) { Path p; p.addQuadrilateral (at (i + gapX, j + gapY).x, at (i, j + gapY).y, at (i + w - gapX, j + gapY).x, at (i, j + gapY).y, at (i + w - gapX, j + h - gapY).x, at (i, j + h - gapY).y, at (i + gapX, j + h - gapY).x, at (i, j + h - gapY).y); return p; }

//==============================================================================
struct CowState { float time = 0, step = 0, walk = 0, sing = 0, stoned = 0; bool flip = false; };
inline void cow (Graphics& g, float x, float y, float size, const CowState& o)
{
    static const Path body = Drawable::parseSVGPath ("M-46,-57 C-30,-62 -8,-54 14,-58 C28,-61 38,-52 45,-38 L50,-30 C40,-22 34,-26 29,-21 C12,-13 -16,-13 -30,-19 C-46,-21 -54,-46 -46,-57 Z"), head = Drawable::parseSVGPath ("M-3,-4 C2,-9 9,-6 11,0 L20,19 C23,26 18,31 12,30 C6,30 4,26 2,20 L-5,6 C-7,2 -6,-1 -3,-4 Z"),
                      horns = Drawable::parseSVGPath ("M0,-7 C-1,-14 3,-19 10,-20 C7,-16 6,-12 7,-6 Z M7,-5 C9,-11 14,-14 20,-13 C16,-10 14,-7 12,-1 Z"), ear = Drawable::parseSVGPath ("M-4,0 C-13,-5 -17,0 -16,4 C-11,7 -7,6 -4,4 Z");
    Graphics::ScopedSaveState save (g); g.addTransform (AffineTransform::scale (o.flip ? -size : size, size).translated (x, y)); const float w = 1.7f / std::sqrt (size); const PathStrokeType pen (w, PathStrokeType::curved, PathStrokeType::rounded); const Colour hide (0xff0b1f26);
    const float swing = std::sin (o.step) * 6 * o.walk, wag = std::sin (o.time * 1.7f) * 4, chew = std::sin (o.time * 3.2f) * 1.2f;
    auto leg = [&] (float lx, float k, bool far) { Path p; p.startNewSubPath (lx - 4, -26); p.lineTo (lx - 3 + k, -1); p.lineTo (lx + 3.5f + k, -1); p.lineTo (lx + 5, -26); g.setColour (hide); g.fillPath (p); g.setColour (far ? Colour (0xff8d9d93) : milk); g.strokePath (p, pen); };
    leg (-30, -swing, true); leg (20, swing, true);
    { Path t; t.startNewSubPath (-47, -55); t.cubicTo (-58, -50, -60, -34, -57 + wag, -20); g.setColour (Colour (0xff8d9d93)); g.strokePath (t, pen); g.setColour (milk); g.fillEllipse (-59.4f + wag, -21, 4.8f, 10); }
    g.setColour (hide); g.fillPath (body); { Graphics::ScopedSaveState s2 (g); g.reduceClipRegion (body); const Pen p { g }; const Colour spot (0xff2f6f66); p.el (-34, -52, 15, 11, 0.3f, spot); p.el (-4, -30, 13, 9, -0.3f, spot); p.el (18, -56, 13, 10, 0.2f, spot); p.el (-46, -26, 8, 9, 0, spot); } g.setColour (milk); g.strokePath (body, pen);
    leg (-39, swing, false); leg (28, -swing, false);
    Graphics::ScopedSaveState s3 (g); g.addTransform (AffineTransform::rotation (0.12f + std::sin (o.time * 0.9f) * 0.05f).translated (46, -36)); g.setColour (milk); g.fillPath (horns); for (auto* q : { &head, &ear }) { g.setColour (hide); g.fillPath (*q); g.setColour (milk); g.strokePath (*q, pen); }
    { const Pen p { g }; p.el (13.5f, 25 + chew * 0.4f, 6 + o.sing * 1.6f, 4.2f + o.sing * 2.4f, 0.9f, hot.withAlpha (0.55f + 0.35f * o.sing)); p.el (6, 6, 1.9f, 1.9f, 0, sun); if (o.stoned > 0.05f) { g.setColour (hide); g.fillRect (3.6f, 3.8f, 4.8f, 0.8f + 2.0f * o.stoned); g.setColour (milk); g.fillRect (3.4f, 4.4f + 2.0f * o.stoned, 5.2f, 0.8f); } }
}
}
