// Das Display: aus dem Euter fliesst die Milchstrasse, jeder klingende Ton ist eine Kopie der Kuh. Masse 1104 x 250, das Bild selbst ist auf 1200 x 293 gezeichnet und wird verkleinert.
// Ohne COWS steht dort, was man hoert: das Spektrum, die Toene an ihrer Tonhoehe und was die Regler damit machen
// Alles haengt am Klang: BOW der Bogen, SPOT wo er streicht, BLOW der Atem, STRIKE Funken, SHAPE das Material, LIGHT Mond und Augen,
// STRAY wie weit sie treiben, HERD die Schatten daneben, BULL das Sternbild, MOO das Maul, SPACE und Pegel die Milch.
#pragma once
#include "Editor.h"
#include <juce_dsp/juce_dsp.h>

struct MilkEditor::Stage : cowui::Screen
{
    using P = juce::Point<float>; using Graphics = juce::Graphics; using Colour = juce::Colour; using Path = juce::Path; using String = juce::String;
    explicit Stage (MilkEditor& e) : Screen (e.milk, 250, 1104), ed (e), proc (e.milk)
    {
        for (int i = 0; i < fftSize; ++i) window[(size_t) i] = 0.5f - 0.5f * std::cos (juce::MathConstants<float>::twoPi * (float) i / fftSize);
        juce::Random r (7); for (auto& s : stars) s = { r.nextFloat() * 1200, 36 + r.nextFloat() * 256, 0.2f + 0.8f * r.nextFloat(), r.nextFloat() * 6 }; for (auto& d : drops) d = { r.nextFloat(), r.nextFloat() * 2 - 1, 0.9f + r.nextFloat() * 2.4f, 0.6f + r.nextFloat() * 0.8f }; for (auto& c : cows) c.p = r.nextFloat() * 6;
    }
    static float mix (float a, float b, float k) { return a + (b - a) * k; } static float lim (float v, float a = 0, float b = 1) { return juce::jlimit (a, b, v); } static float soft (float u) { return u * u * (3 - 2 * u); }
    static constexpr int lo = 30, hi = 90; static float noteX (float n) { return 415 + lim ((n - lo) / (hi - lo)) * 745; }
    float v (int k) const { return proc.shownValue (k); }
    float band (float x) const { return 176 + 34 * std::sin (x / 215 + 0.4f) + 10 * std::sin (x / 92 + t * 0.15f); }
    float milk (float x) const { const float u = lim ((x - ux) / 250); return mix (uy, band (x) + 24, soft (u)) + 32 * std::sin (juce::MathConstants<float>::pi * u); }

    static constexpr float zoom = 1104.0f / 1200; static juce::Rectangle<float> cowBox() { return { 14, 224, 84, 21 }; }

    void tick() override
    {
        const float dt = 1.0f / 30; if (proc.cows == 0) listen(); t += dt; auto& s = proc.core.shown; open = s.open; saying = s.saying; mooing = s.moo; loud = 0; count = 0; const float herd = v (milky::Stray);
        for (size_t i = 0; i < 8; ++i)
        {
            auto& c = cows[i]; c.e = s.env[i]; c.gate = s.gate[i]; c.note = s.note[i]; c.slide = s.slide[i]; const int st = s.start[i]; loud += c.e; count += c.e > 0.02f && c.gate;
            if (st != c.start) { c.start = st; if (c.e < 0.3f || c.shownNote != c.note) { float best = -1; for (int k = 0; k < 3; ++k) { if (k == 0 && noteX ((float) c.note) < 480) continue; float near = 999; for (auto& o : cows) if (&o != &c && o.e > 0.05f && o.lane == k) near = juce::jmin (near, std::abs (noteX ((float) o.note) - noteX ((float) c.note))); if (near > best) { best = near; c.lane = k; } } } c.shownNote = c.note; c.spark = 1; }
            c.spark = juce::jmax (0.0f, c.spark - dt * 1.6f);
        }
        loud = lim (loud / 2.5f); for (auto& q : stars) { q[0] -= dt * (2 + 16 * herd + 70 * v (milky::Spaced)) * q[2]; if (q[0] < 0) q[0] += 1200; } for (auto& d : drops) { d[0] += dt * (0.012f + 0.022f * loud) * d[3]; if (d[0] > 1) d[0] -= 1; }
        const float blow = v (milky::Blow); if (blow > 0.05f && loud > 0.05f && std::cos (t * 0.9f) < 0 && rnd.nextFloat() < blow * 0.6f && puffs.size() < 60) puffs.push_back ({ mouth.x, mouth.y, 22 + 26 * rnd.nextFloat(), rnd.nextFloat() * 18 - 9, 1, 3 + 4 * rnd.nextFloat() });
        for (auto& p : puffs) { p[0] += p[2] * dt; p[1] += p[3] * dt; p[4] -= dt * 0.45f; } puffs.erase (std::remove_if (puffs.begin(), puffs.end(), [] (auto& p) { return p[4] <= 0; }), puffs.end());
    }

    //==========================================================================
    struct Skin { Colour line, fill, shade; float strings, glass, metal, bell; };
    Skin skin() const
    {
        const int m = juce::roundToInt (proc.value ("mode")); if (m == milky::Wire) return { Colour (0xff7dffe6), Colour (0xff123a44), Colour (0xff2df5d0), 1, 0, 0, 0 }; if (m == milky::Chord) return { Colour (0xffc9b2ff), Colour (0xff33205f), Colour (0xff8f7be0), 1, 0, 0, 0 }; if (m == milky::Omen) return { Colour (0xffff6a55), Colour (0xff3a0d1c), Colour (0xff8f2436), 0, 0, 0, 0 };
        static const Colour a[4][3] = { { Colour (0xfffff3dc), Colour (0xff4a3a35), Colour (0xffa88f80) }, { Colour (0xffcfe9ff), Colour (0xff3a5f8c), Colour (0xff8fc4ff) }, { Colour (0xffe3e6ee), Colour (0xff5b6274), Colour (0xffa3abbd) }, { Colour (0xffffe08a), Colour (0xff7a4d0e), Colour (0xffffb13d) } };
        const float s = v (milky::Shape), b = s < 0.28f ? 0 : s < 0.42f ? (s - 0.28f) / 0.14f : s < 0.57f ? 1 + (s - 0.42f) / 0.15f : lim (2 + (s - 0.57f) / 0.15f, 2, 3); const int i = juce::jmin (2, (int) b); const float f = b - (float) i; auto near = [b] (float m2) { return lim (1 - std::abs (b - m2)); }; auto q = [&] (int j) { return a[i][j].interpolatedWith (a[i + 1][j], f); }; return { q (0), q (1), q (2), 0, near (1), near (2), near (3) };
    }
    static Path oval (float x, float y, float rx, float ry, float turn = 0) { Path p; p.addEllipse (-rx, -ry, 2 * rx, 2 * ry); p.applyTransform (juce::AffineTransform::rotation (turn).translated (x, y)); return p; }

    // Eine Kuh um x, y. plain: nur Umriss fuer die Schatten von HERD
    P cow (Graphics& g, const Skin& k, float x, float y, float z, float snd, float ph, float alpha, bool plain) const
    {
        juce::Graphics::ScopedSaveState save (g); const bool mini = z < 1; const float stray = v (milky::Stray), blow = v (milky::Blow), turn = -0.12f + std::sin (t * 0.31f + ph) * (0.05f + 0.22f * stray) + 0.35f * v (milky::Drunk) * std::sin (t * 1.7f); g.addTransform (juce::AffineTransform::rotation (turn).scaled (z).translated (x, y));
        auto stroke = [&] (const Path& p, Colour c, float w = 2.6f) { g.setColour (c.withMultipliedAlpha (alpha)); g.strokePath (p, juce::PathStrokeType (w, juce::PathStrokeType::curved, juce::PathStrokeType::rounded)); }; auto fill = [&] (const Path& p, Colour c) { g.setColour (c.withMultipliedAlpha (alpha)); g.fillPath (p); };
        auto line = [&] (std::initializer_list<float> q, Colour c, float w = 2.6f) { Path p; auto i = q.begin(); p.startNewSubPath (i[0], i[1]); for (size_t n = 2; n + 1 < q.size(); n += 2) p.lineTo (i[n], i[n + 1]); stroke (p, c, w); };
        const float inh = std::sin (t * 0.9f + ph) * (0.03f + 0.13f * blow * (0.35f + 0.65f * snd)), rx = 42 * (1 + inh * 0.35f), ry = 25 * (1 + inh); const auto body = oval (0, 0, rx, ry);
        const float legs[4][2] = { { -28, -9 }, { -17, -3 }, { 17, 4 }, { 28, 10 } };
        for (int j = 0; j < 4; ++j) { const float a = legs[j][0], d = legs[j][1], w = std::sin (t * 0.8f + (float) j * 1.4f + ph) * 5; Path p; p.startNewSubPath (a - 5, ry * 0.6f); p.quadraticTo (a - 5 + d * 0.3f, ry + 9, a - 5 + d + w, ry + 21); p.lineTo (a + 4 + d + w, ry + 21); p.quadraticTo (a + 6 + d * 0.3f, ry + 9, a + 6, ry * 0.6f); fill (p, k.fill.withAlpha (1 - k.glass * 0.4f)); stroke (p, k.line); }
        if (plain) { fill (body, k.fill); stroke (body, k.line); const auto head = oval (rx + 12, -17, 14, 14); fill (head, k.fill); stroke (head, k.line); return {}; }
        const float tw = std::sin (t * 0.7f + ph) * 12; Path tail; tail.startNewSubPath (-rx + 2, -6); tail.cubicTo (-rx - 16, -14, -rx - 12, -30 + tw * 0.4f, -rx - 26, -28 + tw); stroke (tail, k.line); fill (oval (-rx - 28, -28 + tw, 5, 4), k.line);
        const Colour pinkish (0xffff8fb8); if (! omen()) { fill (oval (-6, ry + 2, 10, 7), pinkish); Path teats; teats.addRectangle (-12, ry + 6, 3, 6); teats.addRectangle (-4, ry + 6, 3, 6); fill (teats, pinkish); }
        g.setGradientFill ({ k.shade.withMultipliedAlpha (alpha), 0, -ry, k.fill.withMultipliedAlpha (alpha * (1 - k.glass * 0.35f)), 0, -ry * 0.1f, false }); if (k.glass < 0.9f) { g.fillPath (body); } else { fill (body, Colour (0xff0d0a26)); g.setGradientFill ({ k.shade.withMultipliedAlpha (alpha * 0.6f), 0, -ry, k.fill.withMultipliedAlpha (alpha * 0.5f), 0, 0, false }); g.fillPath (body); }
        {
            juce::Graphics::ScopedSaveState clip (g); g.reduceClipRegion (body); const float al = 0.85f - 0.5f * k.glass - 0.5f * k.strings; for (auto& s : { std::array<float, 4> { -24, -10, 13, 11 }, { 4, -4, 12, 15 }, { 29, -15, 10, 10 }, { -9, 18, 12, 7 } }) fill (oval (s[0], s[1], s[2], s[3]), k.line.withAlpha (al));
            if (k.strings > 0) for (int j = mini ? -3 : -4; j < (mini ? 4 : 5); ++j) { Path p; for (float u = -rx; u <= rx; u += mini ? 8.0f : 5.0f) { const float yy = (float) j * (mini ? 7.0f : 5.4f) + std::sin ((u + rx) / (2 * rx) * 3.1416f * (float) (1 + (j + 4) % 4)) * std::sin (t * 11 + (float) j) * 2.6f * snd; if (u > -rx) p.lineTo (u, yy); else p.startNewSubPath (u, yy); } stroke (p, k.line.withAlpha (k.strings), 1.5f); }
            if (k.metal > 0.05f) { const auto c = k.line.withAlpha (k.metal); line ({ -14, -30, -14, 30 }, c, 1.2f); line ({ 16, -30, 16, 30 }, c, 1.2f); for (int j = -3; j < 4; ++j) { fill (oval (-18, (float) j * 7, 1.3f, 1.3f), c); fill (oval (20, (float) j * 7, 1.3f, 1.3f), c); } }
            fill (oval (-10, -ry * 0.62f, 19, 3.5f), juce::Colours::white.withAlpha (0.22f + 0.55f * k.glass));
        }
        stroke (body, k.line);
        if (k.bell > 0.05f) { const auto a = juce::AffineTransform::rotation (std::sin (t * 2.2f + ph) * 0.35f * (0.2f + snd)).translated (rx - 7, 13); Path b; b.startNewSubPath (-6, 0); b.lineTo (6, 0); b.lineTo (12, 20); b.lineTo (-12, 20); b.closeSubPath(); b.applyTransform (a); fill (b, Colour (0xffffb13d).withAlpha (k.bell)); stroke (b, Colour (0xfffff2c4).withAlpha (k.bell), 1.6f); auto c = oval (0, 23, 4, 4); c.applyTransform (a); fill (c, Colour (0xfffff2c4).withAlpha (k.bell)); }
        // Kopf mit Helm
        const float hx = rx + 9, hy = -17 + std::sin (t * 0.6f + ph) * 1.5f; g.addTransform (juce::AffineTransform::translation (hx, hy)); const bool om = omen();
        if (om) { Path h; h.startNewSubPath (-6, -11); h.quadraticTo (-17, -14, -14, -27); h.startNewSubPath (8, -11); h.quadraticTo (20, -14, 17, -27); stroke (h, Colour (0xfff6ecd0), 4); } else { line ({ -6, -12, -9, -20 }, k.line, 2.4f); line ({ 7, -12, 11, -20 }, k.line, 2.4f); }
        for (auto& e : { std::array<float, 3> { -16, -5, -0.35f }, { 20, -5, 0.35f } }) { const auto p = oval (e[0], e[1], 8, 4.5f, e[2]); fill (p, k.fill); stroke (p, k.line, 2.4f); } Path face; face.addRoundedRectangle (-11, -13, 26, 27, 9); fill (face, k.fill); stroke (face, k.line, 2.4f);
        const float mo = juce::jmax (snd, saying) * (1 + open * (2 + 10 * mooing)); if (mo > 0.4f) { const auto p = oval (5, 16 + mo * 0.75f, 6 + mo * 0.28f, 1.5f + mo * 0.8f); fill (p, cowui::pink); stroke (p, k.line, 2.4f); }
        const auto nose = oval (5, 11, 13, 7.5f); fill (nose, om ? Colour (0xffb5485e) : pinkish); stroke (nose, k.line, 2.4f); fill (oval (0, 10, 1.7f, 1.7f), cowui::dark); fill (oval (10, 10, 1.7f, 1.7f), cowui::dark); if (om) { Path ring; ring.addCentredArc (5, 16, 5, 5, 0, 1.8f, 4.5f, true); stroke (ring, cowui::yellow, 2); }
        const float lid = juce::jmax (mix (0.9f, 0.1f, v (milky::Light)), 1.05f * v (milky::Stoned)); for (float a : { -3.0f, 8.0f }) { fill (oval (a, -3, 4, 4), om ? cowui::yellow : juce::Colours::white); fill (oval (a + 1, -2.4f, 2, 2), cowui::dark); juce::Graphics::ScopedSaveState s2 (g); Path r; r.addRectangle (a - 5, -8, 10, 9.5f * lid); g.reduceClipRegion (r); fill (oval (a, -3, 4.4f, 4.4f), k.shade); }
        const auto helmet = oval (3, 0, 28, 28); fill (helmet, Colour (0xffa0d7ff).withAlpha (0.13f)); stroke (helmet, Colour (0xffe8f6ff), 2); Path shine; shine.addCentredArc (3, 0, 22, 22, 0, -1.1f, -0.35f, true); stroke (shine, Colour (0xffe8f6ff), 3); g.addTransform (juce::AffineTransform::translation (-hx, -hy));
        // Der Bogen streicht dort, wo SPOT steht
        const float bow = mini ? 0 : v (milky::Bow); if (bow > 0.05f) { const float bx = -26 + 44 * v (milky::Spot) + std::sin (t * 0.75f) * 30 * (0.25f + 0.75f * snd); g.addTransform (juce::AffineTransform::rotation (-0.22f).translated (bx, -ry - 3)); line ({ -58, 2, 56, 2 }, Colour (0xffffe9c4).withAlpha (bow), 1.6f); Path b; b.startNewSubPath (-62, 1); b.quadraticTo (0, -13, 60, 1); stroke (b, Colour (0xffd98a3a).withAlpha (bow), 3.2f); Path grip; grip.addRectangle (-60, -3, 9, 7); fill (grip, Colour (0xffd98a3a).withAlpha (bow)); }
        return { x + 72 * z, y - 6 * z };
    }
    bool omen() const { return juce::roundToInt (proc.value ("mode")) == milky::Omen; }

    //==========================================================================
    // Saubere Ansicht. Waagerecht die Tonhoehe von 27 Hz bis 7 kHz, senkrecht die Lautstaerke
    static constexpr float x0 = 14, x1 = 1090, low = 214, high = 46; static constexpr int bands = 180; static float pitchX (float note) { return x0 + (note - 21) / 96 * (x1 - x0); } static float hzX (float hz) { return pitchX (69 + 12 * std::log2 (hz / 440)); }
    void listen()
    {
        const double sr = juce::jmax (8000.0, proc.getSampleRate()); auto& s = proc.core.shown; const int now = s.tapPos.load(); const bool runs = now != lastTap; lastTap = now;
        if (runs) { std::fill (spec.begin(), spec.end(), 0.0f); for (int i = 0; i < fftSize; ++i) spec[(size_t) i] = (s.heard (0, now - fftSize + i) + s.heard (1, now - fftSize + i)) * 0.5f * window[(size_t) i]; fft.performFrequencyOnlyForwardTransform (spec.data(), true); }
        const float hang = 0.05f - 0.044f * v (milky::Space);
        for (int i = 0; i < bands; ++i)
        {
            float want = 0; if (runs) { const double f = 440 * std::pow (2.0, (21 + 96.0 * i / bands - 69) / 12), k = f * fftSize / sr; const int k0 = (int) k; float top = mix (spec[(size_t) k0], spec[(size_t) k0 + 1], (float) (k - k0)); for (int q = k0 + 1; q < (int) (k * 1.041); ++q) top = juce::jmax (top, spec[(size_t) q]); want = lim ((juce::Decibels::gainToDecibels (top * 4 / fftSize, -120.0f) + 66 + (float) i * 0.09f) / 60); }
            auto& n = level[(size_t) i]; n += (want - n) * (want > n ? 0.6f : 0.25f); auto& m = after[(size_t) i]; m = juce::jmax (n, m - hang);
        }
    }
    void paintClean (Graphics& g)
    {
        auto yOf = [] (float k) { return low - k * (low - high); }; const float stray = v (milky::Stray), herd = v (milky::Herd), bull = v (milky::Bull), shape = v (milky::Shape); const auto k = skin(); const bool chord = juce::roundToInt (proc.value ("mode")) == milky::Chord;
        g.setColour (Colour (0xff3b2f78).withAlpha (0.45f)); for (int i = 0; i < 5; ++i) g.fillRect (x0, yOf ((float) i * 0.25f), x1 - x0, 1.0f); for (int c = 24; c < 118; c += 12) { g.setColour (Colour (0xff3b2f78).withAlpha (0.8f)); g.fillRect (pitchX ((float) c), high, 1.0f, low - high); }
        auto curve = [&] (const std::array<float, bands>& a, bool closed) { Path p; for (int i = 0; i < bands; ++i) { const float x = pitchX (21 + 96.0f * (float) i / bands), y = yOf (a[(size_t) i]); if (i) p.lineTo (x, y); else p.startNewSubPath (x, y); } if (closed) { p.lineTo (x1, low); p.lineTo (x0, low); p.closeSubPath(); } return p; };
        g.setColour (cowui::violet.withAlpha (0.28f)); g.fillPath (curve (after, true)); { const auto p = curve (level, true); g.setGradientFill ({ k.shade.withAlpha (0.42f), 0, high, k.shade.withAlpha (0.04f), 0, low, false }); g.fillPath (p); }
        const auto edge = curve (level, false); g.setColour (cowui::mint.withAlpha (0.22f)); g.strokePath (edge, juce::PathStrokeType (7)); g.setColour (cowui::mint); g.strokePath (edge, juce::PathStrokeType (2, juce::PathStrokeType::curved));
        if (mooing > 0.02f)   // die beiden wichtigsten Vokalberge von MOO, genau dort, wo das Filter gerade steht
        {
            Path p; float f[3], a[3]; milky::MilkCore::mouth (open, f, a); for (float x = x0; x <= x1; x += 6) { const float n = 21 + (x - x0) / (x1 - x0) * 96; float h = 0; for (int i = 0; i < 3; ++i) { const float d = (n - (69 + 12 * std::log2 (f[i] / 440))) / 3.4f; h = juce::jmax (h, a[i] * 0.55f / (1 + d * d)); } const P q (x, yOf (h * 0.92f * mooing)); if (x > x0) p.lineTo (q); else p.startNewSubPath (q); }
            g.setColour (cowui::rose.withAlpha (0.35f + 0.65f * mooing)); g.strokePath (p, juce::PathStrokeType (1.8f)); cowui::text (g, "MOO", hzX (f[0]), yOf (0.92f * mooing) - 5, cowui::rose.withAlpha (0.35f + 0.65f * mooing), 17, 1);
        }
        for (auto& c : cows)
        {
            if (c.e < 0.02f) continue; const float a = lim (c.gate ? 0.3f + c.e : c.e * 1.2f), n = (float) c.note + c.slide + (float) proc.shownTune(), x = pitchX (n) + std::sin (t * 0.37f + c.p) * 7 * stray, y = yOf (0.12f + 0.68f * c.e);
            auto post = [&] (float px, float py, Colour col, float w) { g.setColour (col); g.fillRect (px - w * 0.5f, py, w, low - py); }; if (herd > 0.05f) for (float d : { -1.0f, 1.0f }) post (x + d * (3 + 11 * herd), y + 14, (d < 0 ? cowui::rose : Colour (0xff5a9bff)).withAlpha (a * (0.25f + 0.55f * herd)), 1.6f);
            if (bull > 0.02f) { const float bx = pitchX (n - 12); post (bx, yOf (0.1f + 0.5f * c.e * bull), Colour (0xffff8a5c).withAlpha (a * (0.3f + 0.7f * bull)), 3); }
            if (chord) for (int i = 0; i < 5; ++i) { const float s = milky::MilkCore::chordNote (shape, i); if (std::abs (s) > 0.1f) post (pitchX (n + s), y + 30, Colour (0xffc9b2ff).withAlpha (a * 0.7f), 1.6f); }
            post (x, y, cowui::yellow.withAlpha (a), 2.4f); g.setColour (cowui::yellow.withAlpha (a * 0.25f)); g.fillEllipse (x - 10, y - 10, 20, 20); g.setColour (cowui::yellow.withAlpha (a)); g.fillEllipse (x - 5, y - 5, 10, 10); cowui::text (g, juce::MidiMessage::getMidiNoteName (c.note, true, true, 3), x, y - 13, cowui::yellow.withAlpha (a), 19, 1);
        }
        g.setColour (cowui::violet); g.fillRect (x0, low, x1 - x0, 1.5f);
        for (int c = 24; c < 118; c += 12) cowui::text (g, "C" + String (c / 12 - 2), pitchX ((float) c) + 5, low - 5, Colour (0xffc9b2ff), 16);
    }
    int groundKey() const override { return proc.cows ? 1 : 0; }
    void paintGround (Graphics& g) override
    {
        if (proc.cows == 0) return; g.addTransform (juce::AffineTransform::scale (zoom).translated (0, -8)); g.reduceClipRegion (3, 36, 1194, 257);
        for (auto& n : { std::tuple<float, float, float, juce::uint32> { 235, 100, 250, 0xff33205f }, { 910, 230, 300, 0xff1b2a6b }, { 610, 66, 220, 0xff5b2f9c } }) { const auto [x, y, r, c] = n; g.setGradientFill ({ Colour (c).withAlpha (0.55f), x, y, Colour (c).withAlpha (0.0f), x + r, y, true }); g.fillEllipse (x - r, y - r, 2 * r, 2 * r); }
    }
    // Klingt nichts, treiben nur die Sterne: 15 Bilder je Sekunde, ohne Kuehe 5
    int pace() const override { return loud > 0.001f || saying > 0.01f || count > 0 || ! puffs.empty() || held >= 0 || isMouseButtonDown() ? 1 : proc.cows ? 2 : 6; }
    static void turnBack (Graphics& g, juce::Rectangle<float> r, bool forward, bool hover, bool can)
    {
        const Colour key (0xff2a2168); g.setColour (can ? (hover ? cowui::mint : key) : key.withAlpha (0.55f)); g.fillRect (r); const auto t = juce::AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre());
        Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? (hover ? cowui::dark : cowui::mint) : cowui::pale.withAlpha (0.42f)); g.strokePath (a, juce::PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    // UNDO und REDO im Kaestchen ganz rechts, gespiegelt zu den Preset-Pfeilen. Unter der Maus macht die Anzeige links daneben dem Wort Platz
    static juce::Rectangle<float> turnBox (int i) { return { 1014 + 40 * (float) i, 7, 36, 24 }; }
    int over = -1; int turnAt (P p) const { for (int i = 0; i < 2; ++i) if (! browser && turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    void mouseMove (const juce::MouseEvent& e) override { const int now = turnAt (e.position); if (now != over) { over = now; refresh(); } } void mouseExit (const juce::MouseEvent&) override { over = -1; refresh(); }
    void paintTop (Graphics& g, const String& idle)
    {
        const bool can[2] = { proc.history.canUndo(), proc.history.canRedo() }, busy = juce::Time::getMillisecondCounter() < msgUntil; for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, over == i, can[i]);
        const float x = turnBox (0).getX() - 18; header (g, x, over < 0 || busy ? idle : String(), cowui::pale); if (over >= 0 && ! busy) cowui::text (g, over ? "REDO" : "UNDO", x, 27, can[over] ? cowui::mint : cowui::pale.withAlpha (0.45f), 24, 2);
    }
    void paintMain (Graphics& g) override
    {
        const bool withCows = proc.cows != 0; if (! withCows) paintClean (g); else
        {
            juce::Graphics::ScopedSaveState save (g); g.addTransform (juce::AffineTransform::scale (zoom).translated (0, -8)); g.reduceClipRegion (3, 36, 1194, 257); const float light = v (milky::Light), space = v (milky::Space), bull = v (milky::Bull), stray = v (milky::Stray), herd = v (milky::Herd), strike = v (milky::Strike); const auto k = skin();
            for (size_t i = 0; i < stars.size(); ++i) { auto& s = stars[i]; g.setColour ((i % 9 ? juce::Colours::white : i % 2 ? Colour (0xffb79bff) : Colour (0xffffe9a0)).withAlpha ((0.3f + 0.7f * light) * (0.35f + 0.65f * std::abs (std::sin (t * 0.7f + s[3]))) * s[2])); const float r = s[2] * (1.2f + light); g.fillRect (s[0], s[1], r, r); }
            // Mond mit Kuhflecken
            { const float a = 0.3f + 0.7f * light; juce::Graphics::ScopedSaveState m (g); const auto moon = oval (1136, 78, 27, 27); g.setColour (Colour (0xfff4ecd8).withAlpha (a)); g.fillPath (moon); g.reduceClipRegion (moon); g.setColour (Colour (0xff4a4160).withAlpha (a)); g.fillPath (oval (1123, 65, 13, 9, 0.5f)); g.fillPath (oval (1151, 84, 10, 14, 0.3f)); g.fillPath (oval (1128, 99, 11, 6)); g.fillPath (oval (1153, 56, 7, 5)); }
            // BULL: das Sternbild Stier
            if (bull > 0.02f) { static const P q[] = { { 1010, 270 }, { 980, 244 }, { 965, 210 }, { 935, 186 }, { 897, 175 }, { 1040, 244 }, { 1055, 210 }, { 1085, 186 }, { 1123, 175 }, { 993, 221 }, { 1027, 221 } }; const float a = bull * (0.4f + 0.6f * loud); Path p; for (auto& l : { std::vector<int> { 0, 1, 2, 3, 4 }, { 0, 5, 6, 7, 8 }, { 2, 9, 10, 6 } }) for (size_t i = 0; i < l.size(); ++i) { if (i) p.lineTo (q[l[i]]); else p.startNewSubPath (q[l[i]]); } g.setColour (Colour (0xffff8a5c).withAlpha (a * 0.75f)); g.strokePath (p, juce::PathStrokeType (1.7f)); for (int i = 0; i < 11; ++i) { const float r = i > 8 ? 4.8f : 2.8f; g.setColour ((i > 8 ? Colour (0xffff3d2e) : Colour (0xffffd9a8)).withAlpha (a)); g.fillEllipse (q[i].x - r, q[i].y - r, 2 * r, 2 * r); } }
            // Milchstrasse
            const float Z = 1.3f, cx = 190 + std::sin (t * 0.17f) * (7 + 30 * stray), cy = 124 + std::sin (t * 0.43f) * (3 + 9 * stray); ux = cx - 5; uy = cy + 41 * Z; const float W = (1 + space * 1.2f) * (0.75f + 0.25f * loud); auto width = [this] (float x) { return 0.06f + 0.94f * soft (lim ((x - ux) / 330)); };
            float ys[96], ws[96]; int n = 0; for (float x = ux; x <= 1205 && n < 96; x += 12, ++n) { ys[n] = milk (x); ws[n] = width (x); }
            for (auto& [w, a] : { std::pair<float, float> { 66, .04f }, { 57, .045f }, { 48, .05f }, { 40, .06f }, { 31, .075f }, { 23, .1f }, { 15, .16f }, { 6, .32f } }) { Path p; p.startNewSubPath (ux, uy); for (int i = 0; i < n; ++i) p.lineTo (ux + 12 * (float) i, ys[i] - w * W * 0.5f * ws[i] - 1); for (int i = n; --i >= 0;) p.lineTo (ux + 12 * (float) i, ys[i] + w * W * 0.5f * ws[i] + 1); p.closeSubPath(); g.setColour (Colour (0xffe9f3ff).withAlpha (a * (0.65f + 0.5f * loud))); g.fillPath (p); }
            for (auto& d : drops) { const float x = ux + d[0] * (1205 - ux), y = milk (x) + d[1] * 26 * W * width (x); g.setColour (juce::Colours::white.withAlpha (0.75f * juce::jmin (1.0f, d[0] * 9))); g.fillEllipse (x - d[2], y - d[2], 2 * d[2], 2 * d[2]); }
            // Die Kopien
            const bool chord = juce::roundToInt (proc.value ("mode")) == milky::Chord; const float shape = v (milky::Shape);
            for (auto& c : cows)
            {
                if (c.e < 0.02f) continue; static const float lanes[] = { 100, 172, 240 }; const float q = c.gate ? 1 - (1 - c.e) * (1 - c.e) : 1, x = mix (cx + 34, noteX ((float) c.note + c.slide), q) + std::sin (t * 0.37f + c.p) * 24 * stray, y = mix (cy, lanes[c.lane], q) + std::sin (t * 0.6f + c.p * 2) * (2 + 9 * stray) - (c.gate ? 0 : (1 - c.e) * 36), z = 0.54f * (c.gate ? 0.35f + 0.65f * q : 0.55f + 0.45f * c.e), a = lim (c.gate ? 0.3f + c.e : c.e * 1.2f);
                if (strike > 0.08f && c.spark > 0) { const float tx = v (milky::Texture), u = 1 - c.spark; const int m = 5 + (int) (tx * 9); for (int i = 0; i < m; ++i) { const float an = (float) i * 2.4f + c.p, r = (18 + 34 * u) * (0.7f + 0.3f * std::sin (an * 5)), px = tx > 0.75f ? x + std::sin (an * 3) * 44 : x + std::cos (an) * r, py = tx > 0.75f ? y - 34 + 74 * std::fmod (u * 1.4f + (float) i * 0.13f, 1.0f) : y + std::sin (an) * r * 0.8f, d = tx > 0.75f ? 1.5f : 2.4f; g.setColour (cowui::yellow.withAlpha (lim (c.spark * strike * 1.6f))); g.fillEllipse (px - d, py - d * (tx > 0.75f ? 2.4f : 1), 2 * d, 2 * d * (tx > 0.75f ? 2.4f : 1)); } }
                if (chord) for (int i = 0; i < 5; ++i) { const float s = milky::MilkCore::chordNote (shape, i); if (std::abs (s) < 0.1f) continue; cow (g, k, mix (x, noteX ((float) c.note + c.slide + s), q) + 5 * (float) i, y + (i % 2 ? 26.0f : -26.0f) * q, z * 0.55f, c.e, c.p + (float) i, a * 0.75f, false); }
                if (herd > 0.05f) for (float d : { -1.0f, 1.0f }) cow (g, k, x + d * 34 * herd * q, y + 3 * d, z * 0.92f, c.e, c.p + d, a * herd * 0.32f, true);
                cow (g, k, x, y, z, c.e, c.p, a, false); cowui::text (g, juce::MidiMessage::getMidiNoteName (c.note, true, true, 3), x - 4, y + 38 * z + 20, cowui::yellow.withAlpha (a), 22, 1);
            }
            mouth = cow (g, k, cx, cy, Z, juce::jmax (loud, saying), 0, 1, false);
            if (mooing > 0.12f && juce::jmax (loud, saying) > 0.15f) { const float a = lim (juce::jmax (loud, saying) * mooing * 1.6f) * lim (open * 3); String s ("M"); for (int i = 0; i < 1 + juce::roundToInt (open * 5); ++i) s << "O"; cowui::text (g, s, mouth.x + 26, mouth.y - 10 - open * 8, cowui::rose.withAlpha (a), 31); }
            for (auto& p : puffs) { const float r = p[5] + (1 - p[4]) * 16; g.setColour (Colour (0xffdff3ff).withAlpha (p[4] * 0.32f)); g.fillEllipse (p[0] - r, p[1] - r, 2 * r, 2 * r); }
        }
        { const auto b = cowBox(); g.setColour (withCows ? Colour (0xff14504f) : Colour (0xff120e30)); g.fillRoundedRectangle (b.getX() + 1, 228, 30, 14, 7); g.setColour (withCows ? cowui::mint : cowui::violet); g.drawRoundedRectangle (b.getX() + 1, 228, 30, 14, 7, 1.4f); g.setColour (withCows ? cowui::yellow : cowui::pale); g.fillEllipse (b.getX() + (withCows ? 24.0f : 8.0f) - 4.6f, 230.4f, 9.2f, 9.2f); cowui::text (g, "COWS", b.getX() + 38, 241, withCows ? cowui::mint : cowui::pale, 19); }
        if (proc.value ("auto") > 0.5f) { const int db = juce::roundToInt (proc.core.shown.autoDb.load()); cowui::text (g, "AUTO GAIN " + (db > 0 ? String ("+") : String()) + String (db) + " DB", 1090, 241, cowui::pale, 19, 2); }
        paintTop (g, count ? String (count) + (withCows ? " OF 8 COPIED COWS" : " OF 8 VOICES") : withCows ? "CLICK THE SKY" : "CLICK TO PLAY");
    }
    // Himmel antippen spielt, gleiten geht auch
    int noteAt (P p) const { return juce::jlimit (lo, hi, proc.cows == 0 ? juce::roundToInt (21 + (p.x - x0) / (x1 - x0) * 96) : juce::roundToInt ((p.x / zoom - 415) / 745 * (hi - lo) + lo)); }
    void clickMain (const juce::MouseEvent& e) override { if (cowBox().expanded (4, 3).contains (e.position)) { const bool on = proc.cows == 0; ed.setCows (on); message ("COWS", on ? "BACK IN SPACE" : "JUST THE SOUND"); return; } if (const int k = turnAt (e.position); k >= 0) { const auto what = k ? proc.history.redo() : proc.history.undo(); message (k ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); return; } if (e.position.y < 36) return; play (noteAt (e.position)); }
    String tipMain (P p) override
    {
        if (cowBox().expanded (4, 3).contains (p)) return "Cows or clean view. Switches only the picture, never the sound."; if (const int k = turnAt (p); k >= 0) return k ? "Redo: brings back what you just took back." : "Undo: takes back the last change you made, a preset or RANDOM too."; if (p.y < 36) return {}; if (p.y > 222 && p.x > 850) return "How much AUTO GAIN is turning up or down right now.";
        return proc.cows ? "Click to play a note, drag to glide. Left is low, right is high." : "What you hear, low notes left, high notes right. Yellow posts are your notes. Click to play.";
    }
    void mouseDrag (const juce::MouseEvent& e) override { if (held >= 0) { const int n = noteAt (e.position); if (n != held) play (n); } }
    void mouseUp (const juce::MouseEvent&) override { play (-1); }
    void play (int n) { if (held >= 0) proc.keyboard.noteOff (1, held, 0); held = n; if (n >= 0) { proc.keyboard.noteOn (1, n, 0.8f); message ("NOTE", juce::MidiMessage::getMidiNoteName (n, true, true, 3)); } }
    ~Stage() override { play (-1); }

    struct Copy { float e = 0, p = 0, spark = 0, slide = 0; bool gate = false; int note = 0, start = 0, lane = 1, shownNote = -1; };
    MilkEditor& ed; MilkProcessor& proc; std::array<Copy, 8> cows; std::array<std::array<float, 4>, 190> stars; std::array<std::array<float, 4>, 90> drops; std::vector<std::array<float, 6>> puffs; juce::Random rnd;
    float t = 12, open = 0, saying = 0, mooing = 0, loud = 0, ux = 185, uy = 177; P mouth { 280, 116 }; int count = 0, held = -1, lastTap = 0;
    static constexpr int fftSize = 8192; juce::dsp::FFT fft { 13 }; std::array<float, fftSize> window {}; std::array<float, fftSize * 2> spec {}; std::array<float, bands> level {}, after {};
};
