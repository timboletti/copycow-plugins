// Die COPYCOW-Kuh fuers Display, gezeichnet wie in HAY-WIRE und TRI-MOO. Wird nur von Editor.cpp eingebunden.
#pragma once

struct CowPose
{
    float time = 0, step = 0;      // step = Schrittphase der Beine
    float walk = 0, graze = 0;     // 0..1: laeuft, frisst
    float sing = 0;                // 0..1: Maul auf bei jedem Kick
    float stoned = 0;              // 0..1: Lider haengen
    bool tipsy = false, blink = false;
    Colour col { 0xffb79bff }, fill { 0xff33205f };
};

// Fuesse bei 0/0, Blick nach rechts, etwa 110 breit und 80 hoch
inline void drawCow (Graphics& g, const CowPose& o)
{
    const float t = o.time, rx = 35, ry = 20, bob = std::abs (std::sin (o.step)) * 2.5f * o.walk, cy = -41 - bob; const Colour col = o.col, dk = o.fill, rose (0xffff6ba6), pink (0xffff3d8b), dark (0xff08061a);
    auto line = [&] (std::initializer_list<float> q, float w = 2.6f) { Path p; auto i = q.begin(); p.startNewSubPath (i[0], i[1]); for (size_t n = 2; n < q.size(); n += 2) p.lineTo (i[n], i[n + 1]); g.setColour (col); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
    auto dot = [&] (float x, float y, float a, float b, Colour f, bool edge = false) { g.setColour (f); g.fillEllipse (x - a, y - b, 2 * a, 2 * b); if (edge) { g.setColour (col); g.drawEllipse (x - a, y - b, 2 * a, 2 * b, 2.6f); } };
    auto shape = [&] (const Path& p) { g.setColour (dk); g.fillPath (p); g.setColour (col); g.strokePath (p, PathStrokeType (2.6f, PathStrokeType::curved, PathStrokeType::rounded)); };

    int j = 0;
    for (float k : { -0.68f, -0.42f, 0.4f, 0.64f })
    {
        const float ph = o.step + (j++ % 2 ? MathConstants<float>::pi : 0.0f) + (k > 0 ? 0.8f : 0.0f), s = std::sin (ph) * 7 * o.walk, up = jmax (0.0f, std::cos (ph)) * 4 * o.walk, a = rx * k, b = cy + ry * 0.72f;
        Path p; p.startNewSubPath (a - 4, b); p.lineTo (a - 3 + s, -up); p.lineTo (a + 4 + s, -up); p.lineTo (a + 4, b); shape (p);
    }
    const float wag = std::sin (t * 4 + 1) * 7; { Path p; p.startNewSubPath (-rx + 2, cy - ry * 0.3f); p.quadraticTo (-rx - 14, cy - 6, -rx - 10 + wag * 0.5f, cy + 14); g.setColour (col); g.strokePath (p, PathStrokeType (2.6f)); } dot (-rx - 10 + wag * 0.5f, cy + 17, 3.5f, 5, col);
    dot (-4, cy + ry, 9, 6, rose); g.setColour (rose); g.fillRect (-9.0f, cy + ry + 3, 3.0f, 6.0f); g.fillRect (-2.0f, cy + ry + 3, 3.0f, 6.0f);
    Path body; body.addRoundedRectangle (-rx, cy - ry, rx * 2, ry * 2, ry * 0.85f); g.setColour (dk); g.fillPath (body);
    { Graphics::ScopedSaveState save (g); g.reduceClipRegion (body); const float spots[3][4] = { { -0.6f, -0.4f, 0.3f, 0.5f }, { 0.05f, 0.35f, 0.28f, 0.5f }, { 0.45f, -0.6f, 0.25f, 0.45f } }; for (auto& q : spots) dot (q[0] * rx, cy + q[1] * ry, q[2] * rx, q[3] * ry, col.withAlpha (0.75f)); }
    g.setColour (col); g.strokePath (body, PathStrokeType (2.6f));

    // Kopf: beim Fressen unten im Gras, sonst oben
    Graphics::ScopedSaveState head (g);
    const float hx = rx + 5 + 5 * o.graze, hy = cy - ry * 0.55f + std::sin (t * 2.4f + 1) * 1.5f + (32 + std::sin (t * 7) * 1.5f) * o.graze;
    if (o.graze > 0.05f) { Path neck; neck.startNewSubPath (rx - 14, cy - 10); neck.lineTo (hx - 5, hy); g.setColour (col); g.strokePath (neck, PathStrokeType (19)); g.setColour (dk); g.strokePath (neck, PathStrokeType (14)); }
    g.addTransform (AffineTransform::translation (hx, hy));
    line ({ -6, -12, -9, -20 }); line ({ 7, -12, 11, -20 });
    { Path p; p.startNewSubPath (-10, -7); p.quadraticTo (-23, -14, -20, 0); p.quadraticTo (-14, 3, -10, 0); p.closeSubPath(); shape (p); } { Path p; p.addRoundedRectangle (-12, -13, 27, 27, 9); shape (p); }
    const float mo = o.sing * 7; if (mo > 0.5f) dot (6, 17 + mo * 0.5f, 9, 3 + mo * 0.7f, pink, true); dot (6, 12, 13, 7.5f, rose, true); dot (1, 11, 1.7f, 1.7f, dark); dot (11, 11, 1.7f, 1.7f, dark);
    if (o.blink) { line ({ -5, -3, 0, -3 }, 2); line ({ 7, -3, 12, -3 }, 2); }
    else
    {
        const float r = o.tipsy ? 4.4f : 3.6f; dot (-2, -3, r, r, Colours::white); dot (9, -3, r, r, Colours::white);
        dot (o.tipsy ? -4.0f : -1.5f, o.graze > 0.5f ? -1.4f : -2.4f, 1.8f, 1.8f, dark); dot (o.tipsy ? 10.5f : 9.5f, o.tipsy ? -4.5f : o.graze > 0.5f ? -1.4f : -2.4f, 1.8f, 1.8f, dark); if (o.tipsy) dot (-7, 5, 3, 2, pink.withAlpha (0.7f));
        if (o.stoned > 0.15f) { const float lid = 2.5f + o.stoned * 3.2f; g.setColour (dk); g.fillRect (-7.5f, -8.5f, 21.5f, lid); line ({ -6, -8.5f + lid, 2, -8.5f + lid }, 1.6f); line ({ 5, -8.5f + lid, 13, -8.5f + lid }, 1.6f); }
    }
}
