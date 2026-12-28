#include "Editor.h"
#include <map>
using namespace cowui;
using namespace lapse;
using LP = LapseProcessor;

namespace
{
const Colour tint[kFx + 1] = { Colour (0xffeef2ff), Colour (0xffff2d8e), Colour (0xffff8a3d), Colour (0xffffe14a), Colour (0xff4dff9d), Colour (0xff35dcff), Colour (0xffa98bff), Colour (0xffeef2ff) }, paper (0xffeef2ff), grey (0xffb4b4c2), dim (0xff4c4c5a), pit (0xff08080b);
const char* const tweakName[kFx + 1] = { "", "SIZE", "CHUNKS", "STRETCH", "TUNE", "CURVE", "GRIT", "HOLES" };
// Kurze Erklaerung im Display, solange die Maus darueber steht
String hintFor (const String& n)
{
    static const std::map<String, String> h { { "STRIPES", "HOW MANY CHOPS, 2 TO 32" }, { "SHIFT", "SLIDES THE CUTS, SO THEY SIT ON THE SYLLABLES" }, { "FADE", "FADES EVERY CUT IN AND OUT. ZERO = CLICKS ON PURPOSE" }, { "SHUFFLE", "MIXES THE ORDER OF THE CHOPS. ZERO = AS PLAYED" }, { "TWINS", "SOME CHOPS COME TWICE OR MORE" }, { "MUTATE", "HOW MUCH THE LOOP CHANGES EVERY ROUND" }, { "MIX", "NEW ORDER AGAINST THE OLD ONE. EFFECTS STAY" }, { "DRY WET", "ALL EFFECTS AGAINST THE CLEAN CHOPS" },
        { "SIZE", "HOW FINE REPEAT CHOPS" }, { "CHUNKS", "HOW MANY BACKWARD BITS" }, { "STRETCH", "HOW LONG IT GETS STRETCHED, SAME PITCH" }, { "TUNE", "UP OR DOWN IN SEMITONES" }, { "CURVE", "LEFT BRAKES LATE, RIGHT BRAKES EARLY" }, { "GRIT", "HOW BIG THE PIXELS ARE" }, { "HOLES", "HOW MANY HOLES, UP TO A GATE" },
        { "REPEAT AMOUNT", "HOW MUCH OF THE CHOP STUTTERS" }, { "REVERSE AMOUNT", "HOW MUCH OF THE CHOP RUNS BACKWARDS" }, { "HALF AMOUNT", "HOW MUCH OF THE CHOP RUNS IN HALF TIME" }, { "PITCH AMOUNT", "HOW FAR IT GOES UP OR DOWN" }, { "STOP AMOUNT", "HOW HARD IT BRAKES" }, { "CRUSH AMOUNT", "HOW BROKEN IT SOUNDS" }, { "MUTE AMOUNT", "HOW LONG THE HOLE IS" },
        { "ERASE", "CLICK A CHOP TO TAKE ALL ITS EFFECTS OFF" }, { "REPEAT", "STUTTERS. CLICK A CHOP OR ITS ROW" }, { "REVERSE", "BACKWARDS. CLICK A CHOP OR ITS ROW" }, { "HALF", "HALF TIME. CLICK A CHOP OR ITS ROW" }, { "PITCH", "UP OR DOWN. CLICK A CHOP OR ITS ROW" }, { "STOP", "TAPE STOP. CLICK A CHOP OR ITS ROW" }, { "CRUSH", "PIXELS. CLICK A CHOP OR ITS ROW" }, { "MUTE", "CUTS HOLES. CLICK A CHOP OR ITS ROW" },
        { "FX", "ALL EFFECTS IN OR OUT. SHUFFLE AND TWINS KEEP GOING" }, { "DICE", "ROLLS NEW EFFECTS, THE ORDER STAYS" }, { "WIPE", "TAKES ALL EFFECTS OFF, THE ORDER STAYS" }, { "CATCH", "HOLDS WHAT YOU JUST HEARD AND LOOPS IT" }, { "RANDOM", "ROLLS A WHOLE NEW GLITCH" }, { "BACK", "ONE STEP BACK" },
        { "GRID", "EVEN CHOPS" }, { "HITS", "CUTS WHERE THE SOUND STARTS, GOOD FOR VOCALS" }, { "FREE", "PULL THE SMALL ARROWS TO MOVE A CUT" }, { "SNAP", "WHERE THE EDGES OF THE PART CLICK IN" }, { "SORT", "ALL CHOPS BACK IN THEIR OLD ORDER" }, { "DRAG OUT", "PULL FROM HERE ONTO A TRACK: THE CAUGHT LOOP AS AUDIO" }, { "KEEP THE ONE", "KEEPS THE FIRST CHOP CLEAN, SO THE GROOVE HOLDS" }, { "BARS", "HOW MUCH IS CHOPPED: 1, 2 OR 4 BARS" }, { "PART", "PULL THE EDGES TO LOOP ONLY A PART. THAT CATCHES THE SOUND" }, { "COW", "DRAG A CHOP TO MOVE IT. CLICK IT TO ADD THE EFFECT" }, { "ARROW", "MOVES THIS CUT" }, { "LANES", "EVERY ROW IS ONE EFFECT. STACK AS MANY AS YOU LIKE" } };
    const auto i = h.find (n); return i == h.end() ? String() : i->second;
}
// Zeichen der Effekte, 16 x 16
Path icon (int fx)
{
    Path p; auto line = [&p] (std::initializer_list<Point<float>> l) { bool first = true; for (auto q : l) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } };
    switch (fx) { case 0: line ({ { 2, 8 }, { 14, 8 } }); break; case Repeat: for (float x : { 2.0f, 6.0f, 10.0f, 14.0f }) line ({ { x, 3 }, { x, 13 } }); break; case Reverse: line ({ { 14, 8 }, { 3, 8 } }); line ({ { 7, 4 }, { 3, 8 }, { 7, 12 } }); break; case Half: line ({ { 2, 4 }, { 2, 12 } }); line ({ { 14, 4 }, { 14, 12 } }); line ({ { 5, 8 }, { 11, 8 } }); break;
        case Pitch: line ({ { 3, 13 }, { 13, 3 } }); line ({ { 7, 3 }, { 13, 3 }, { 13, 9 } }); break; case Stop: p.startNewSubPath (2, 3); p.quadraticTo (12, 3, 14, 13); break; case Crush: line ({ { 2, 13 }, { 2, 9 }, { 6, 9 }, { 6, 5 }, { 10, 5 }, { 10, 2 }, { 14, 2 } }); break; default: line ({ { 4, 4 }, { 12, 12 } }); line ({ { 12, 4 }, { 4, 12 } }); } return p;
}
void drawIcon (Graphics& g, int fx, float x, float y, float size, Colour c) { g.setColour (c); g.strokePath (icon (fx), PathStrokeType (2.0f), AffineTransform::scale (size / 16).translated (x, y)); }
Path poly (std::initializer_list<Point<float>> l, bool close = true) { Path p; bool first = true; for (auto q : l) { if (first) p.startNewSubPath (q); else p.lineTo (q); first = false; } if (close) p.closeSubPath(); return p; }
}

//==============================================================================
// Oben das Fenster mit dem Ausschnitt, darunter die Kuh in Streifen. Jeder Streifen zeigt genau das, was man hoert
struct LapseEditor::Stage : Screen
{
    Stage (LapseEditor& e) : Screen (e.lapseProc, 412), ed (e), proc (e.lapseProc) { nameEnd = -100; refresh(); }
    static constexpr float X0 = 16, WW = 848, OY = 36, OH = 56, CY = 114, CH = 182, LY = 304, LH = 13;
    struct Key { String name, text; float x, w; bool on; std::function<void()> go; bool frame = false; };

    void refresh() { live = proc.liveSettings(); cells = proc.engine.pattern.load(); F = proc.frame(); }
    void tick() override
    {
        refresh(); const int c = proc.engine.starts.load(); awake = c != seen ? 40 : jmax (0, awake - 1); seen = c; const int m = proc.engine.changes.load(); if (m != mutated) { mutated = m; proc.keep (before); } before = proc.now();
        for (int i = 0; i < 212; ++i) { float t = 0; for (int q = i * kBins / 212; q < (i + 1) * kBins / 212; ++q) t = jmax (t, proc.engine.peak[(size_t) q].load (std::memory_order_relaxed)); bars[(size_t) i] = t; }
        String want; if (isMouseOver (true) || ed.isMouseOver (true)) want = ed.hoverHint(); hint = want; layoutKeys();
    }
    int current() const { if (awake == 0) return -1; const float p = proc.engine.loopPos.load(); int k = 0; while (k < F.n - 1 && F.lay[(size_t) k + 1] <= p) ++k; return k; }
    void layoutKeys()
    {
        keys.clear(); float x = X0 + 34; auto add = [&] (const String& n, const String& t, bool on, std::function<void()> go, float gap = 3) { const float w = widthOf (pixel (20), t) + 14; keys.push_back ({ n, t, x, w, on, std::move (go) }); x += w + gap; };
        const char* modes[] = { "GRID", "HITS", "FREE" }; for (int i = 0; i < 3; ++i) add (modes[i], modes[i], live.mode == i, [this, i] { if (i == Free) proc.edit ([this] (Pattern& q) { takeCuts (q); }); proc.setParam ("cut", (float) i); proc.dirty = true; });
        x += 50; const char* snaps[] = { "OFF", "1/16", "1/8", "1/4", "BAR" }; for (int i = 0; i < 5; ++i) add ("SNAP", snaps[i], proc.snap == i, [this, i] { proc.snap = i; });
        x += 14; add ("SORT", "SORT", false, [this] { if (F.moved) { proc.sort(); message ("CHOPS", "SORTED"); } }); keys.back().frame = true;
        add ("DRAG OUT", "DRAG OUT", false, [this] { if (! live.caught) message ("NOTHING TO DRAG YET", "PRESS CATCH FIRST"); else drag = [this] (const MouseEvent& m) { if (m.getDistanceFromDragStart() < 6) return; drag = nullptr; const auto f = proc.renderLoop(); if (f.existsAsFile()) { message ("LOOP", "DROP IT ON A TRACK"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, true, this); } }; }); keys.back().frame = true;
        x = 690; add ("KEEP THE ONE", "KEEP THE ONE", live.one, [this] { proc.setParam ("keepOne", live.one ? 0.0f : 1.0f); proc.dirty = true; }); x = 806; add ("BARS", String (live.bars) + (live.bars > 1 ? " BARS" : " BAR"), false, [this] { const int i = (roundToInt (proc.value ("bars")) + 1) % 3; proc.setParam ("bars", (float) i); message ("LENGTH", String (1 << i) + (i ? " BARS" : " BAR")); }); keys.back().frame = true;
    }
    void takeCuts (Pattern& q) const { for (int i = 1; i < F.n; ++i) q.cut[(size_t) i - 1] = F.c[(size_t) i]; }

    //==========================================================================
    void buildCow (float sc)
    {
        cow = Image (Image::ARGB, roundToInt (WW * sc), roundToInt (CH * sc), true); Graphics g (cow); g.addTransform (AffineTransform::scale (0.95f, 0.85f).translated (20, 3).scaled (sc));
        const auto body = poly ({ { 140, 62 }, { 178, 46 }, { 330, 56 }, { 540, 46 }, { 626, 40 }, { 664, 26 }, { 700, 24 }, { 762, 58 }, { 806, 84 }, { 808, 108 }, { 784, 120 }, { 722, 108 }, { 692, 122 }, { 668, 150 }, { 630, 166 }, { 626, 206 }, { 592, 206 }, { 588, 168 }, { 566, 166 }, { 560, 206 }, { 528, 206 }, { 524, 160 }, { 430, 172 }, { 330, 164 }, { 318, 186 }, { 274, 186 }, { 262, 160 }, { 252, 206 }, { 220, 206 }, { 218, 158 }, { 198, 150 }, { 188, 206 }, { 156, 206 }, { 150, 140 }, { 130, 104 } });
        g.setColour (pit.withAlpha (0.86f)); g.fillPath (body); { Graphics::ScopedSaveState save (g); g.reduceClipRegion (body); g.setColour (neon); for (auto& p : { poly ({ { 196, 40 }, { 300, 44 }, { 322, 92 }, { 262, 126 }, { 206, 98 } }), poly ({ { 392, 100 }, { 470, 78 }, { 520, 116 }, { 488, 180 }, { 402, 176 } }), poly ({ { 566, 36 }, { 630, 34 }, { 640, 88 }, { 596, 118 }, { 556, 84 } }), poly ({ { 150, 150 }, { 190, 146 }, { 186, 180 }, { 150, 178 } }), poly ({ { 715, 20 }, { 775, 60 }, { 742, 70 }, { 712, 52 } }) }) g.fillPath (p); }
        g.setColour (neon.withAlpha (0.22f)); g.strokePath (body, PathStrokeType (10)); g.setColour (Colours::white); const PathStrokeType pen (2.5f); g.strokePath (body, pen); g.strokePath (poly ({ { 140, 62 }, { 108, 84 }, { 96, 128 }, { 102, 150 } }, false), pen); g.setColour (neon); g.fillPath (poly ({ { 102, 146 }, { 112, 172 }, { 92, 176 } }));
        const auto ear = poly ({ { 664, 28 }, { 622, 42 }, { 614, 64 }, { 652, 58 } }); g.setColour (pit); g.fillPath (ear); g.setColour (Colours::white); g.strokePath (ear, pen); g.fillPath (poly ({ { 680, 25 }, { 678, 2 }, { 700, 24 } })); g.fillRect (728, 74, 11, 11); g.fillRect (790, 92, 6, 6); g.strokePath (poly ({ { 782, 120 }, { 764, 106 }, { 748, 104 } }, false), pen);
    }
    // Spalte fuer Spalte: woher auf der Kuh, wie weit verschoben, wie grob
    struct Column { int src = 0, dy = 0, px = 1; float a = 0; };
    void compose (float sc)
    {
        const int w = roundToInt (WW * sc), hh = roundToInt (CH * sc); if (! canvas.isValid() || canvas.getWidth() != w || canvas.getHeight() != hh) { canvas = Image (Image::RGB, w, hh, false); buildCow (sc); } for (auto& l : col) l.assign ((size_t) w, {}); wave.resize ((size_t) w);
        for (int x = 0; x < w; ++x) { const float u = live.a + (live.b - live.a) * (float) x / (float) w; const int unit = (int) ((float) x / sc); wave[(size_t) x] = unit % 4 < 2 ? jmax (0.5f, bars[(size_t) jlimit (0, 211, (int) (u * 212))] * CH * 0.47f) * sc : 0; }
        const double loop = (live.b - live.a) * proc.engine.beatsShown.load() * 60 / proc.bpmNow.load(); std::array<Piece, kPieces> list;
        for (int i = 0; i < F.n; ++i)
        {
            const float at = F.lay[(size_t) i], width = F.lay[(size_t) i + 1] - at; const uint8_t e = cellsAt (live, cells, i); const float wetness = e ? live.v[DryWet] : 1, mx = F.moved ? live.v[Mix] : 1;
            for (int side = 0; side < 2; ++side)
            {
                const float am = side ? 1 - mx : mx, from = side ? at : F.c[(size_t) F.o[(size_t) i]]; if (am < 0.005f) continue;
                if (wetness < 0.995f) lay (col[(size_t) side * 2 + 1], w, at, width, { 0, 1, from, width, 0, 0, 1, false, 1, 0, 1 }, am * (1 - wetness), sc); if (wetness > 0.005f) { const int n = makePieces (live, e, from, width, width * loop, list.data()); for (int k = 0; k < n; ++k) lay (col[(size_t) side * 2], w, at, width, list[(size_t) k], am * wetness, sc); }
            }
        }
        const Image::BitmapData src (cow, Image::BitmapData::readOnly), dst (canvas, Image::BitmapData::writeOnly); const float mid = (float) hh / 2;
        for (int y = 0; y < hh; ++y) { auto* out = dst.getLinePointer (y); for (int x = 0; x < w; ++x, out += dst.pixelStride)
        {
            float R = 4, G = 4, B = 6; for (auto& l : col) { const auto& c = l[(size_t) x]; if (c.a <= 0) continue; int sy = y - c.dy; if (c.px > 1) sy = sy / c.px * c.px + c.px / 2; if (sy < 0 || sy >= hh) continue; const auto& p = *reinterpret_cast<const PixelARGB*> (src.getPixelPointer (c.src, sy)); const float k = 1 - (float) p.getAlpha() / 255, bar = std::abs ((float) sy - mid) < wave[(size_t) c.src] ? 1.0f : 0.0f; R += c.a * ((float) p.getRed() + k * bar * 43); G += c.a * ((float) p.getGreen() + k * bar * 43); B += c.a * ((float) p.getBlue() + k * bar * 54); }
            reinterpret_cast<PixelRGB*> (out)->setARGB (255, (uint8) jmin (255.0f, R), (uint8) jmin (255.0f, G), (uint8) jmin (255.0f, B));
        } }
    }
    static void lay (std::vector<Column>& l, int w, float at, float width, const Piece& p, float a, float sc)
    {
        const float x0 = (at + p.x0 * width) * (float) w, x1 = (at + p.x1 * width) * (float) w; const int i0 = jlimit (0, w, roundToInt (x0)), i1 = jlimit (0, w, roundToInt (x1)); if (i1 <= i0) return; const int px = p.cr > 0.02f ? jmax (1, roundToInt (sc * 9 * p.cr)) : 1; const float top = jmax (0.02f, p.speed (p.x0)); float run = 0;
        for (int x = i0; x < i1; ++x) { const float u = ((float) x + 0.5f - x0) / jmax (1.0f, x1 - x0); float f = u; if (p.brake > 0) { run += p.speed (p.x0 + (p.x1 - p.x0) * u) / top / (float) (i1 - i0); f = run; } float s = (p.s + (p.rev ? 1 - f : f) * p.len) * (float) w; int q = (int) s; if (px > 1) q = q / px * px + px / 2; l[(size_t) x] = { jlimit (0, w - 1, q), roundToInt (-p.dy * 3 * sc), px, a }; }
    }

    void paintMain (Graphics& g) override
    {
        g.setColour (pit); g.fillRect (3, 3, SW - 6, h - 6); const int cur = current(); const float pos = proc.engine.loopPos.load(); auto XX = [] (float u) { return X0 + u * WW; };
        text (g, "CUT", X0, 26, grey, 20); text (g, "SNAP", keys[3].x - 42, 26, grey, 20);
        for (auto& k : keys) { const bool lit = k.name == "SORT" && F.moved; if (k.on) { g.setColour (k.name == "KEEP THE ONE" ? paper : neon); g.fillRoundedRectangle (k.x, 8, k.w, 24, 3); } if (k.frame) { g.setColour (lit ? neon : Colour (0xff5a5a68)); g.drawRoundedRectangle (k.x + 0.5f, 8.5f, k.w - 1, 23, 3, 1); } text (g, k.text, k.x + k.w / 2, 26, k.on ? pit : lit ? neon : k.name == "SORT" ? Colour (0xff8a8a98) : paper, 20, 1); }
        // Das ganze Fenster mit dem gewaehlten Ausschnitt
        const float a = live.a, b = live.b; const bool caught = live.caught; { g.setColour (neon.withAlpha (caught ? 0.18f : 0.07f)); g.fillRect (XX (a), OY, (b - a) * WW, OH); }
        for (int i = 0; i < 212; ++i) { const float u = (float) i / 212, t = jmax (1.0f, jmin (1.0f, bars[(size_t) i]) * OH * 0.95f); g.setColour (u >= a && u < b ? paper : dim); g.fillRect (X0 + (float) i * 4, OY + OH / 2 - t / 2, 2.4f, t); }
        if (const int d = grid(); d > 0) { g.setColour (Colour (0xff5c5c6c)); for (int i = 0; i <= d; ++i) g.fillRect (XX ((float) i / (float) d) - 0.5f, OY + OH - 5, 1.0f, 5.0f); }
        g.setColour (neon.withAlpha (caught ? 1.0f : 0.4f)); for (float u : { a, b }) { g.fillRect (XX (u) - 1.5f, OY, 3.0f, OH); g.fillEllipse (XX (u) - 7, OY + OH / 2 - 7, 14, 14); }
        if (cur >= 0) { const float s = F.c[(size_t) F.o[(size_t) cur]] + pos - F.lay[(size_t) cur]; g.setColour (Colours::white); g.fillRect (XX (a + (b - a) * jlimit (0.0f, 1.0f, s)), OY, 1.5f, OH); }
        // Die Kuh
        const float sc = jlimit (1.0f, 1.5f, g.getInternalContext().getPhysicalPixelScaleFactor()); compose (sc); g.setOpacity (1); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); g.drawImage (canvas, Rectangle<float> (X0, CY, WW, CH));
        const float fade = (float) (fadeOf (live) / jmax (0.01, (b - a) * proc.engine.beatsShown.load() * 60 / proc.bpmNow.load())) * WW;
        for (int i = 0; i < F.n; ++i)
        {
            const float x = XX (F.lay[(size_t) i]), w = (F.lay[(size_t) i + 1] - F.lay[(size_t) i]) * WW; const bool here = i == cur; if (here) { g.setColour (neon.withAlpha (0.2f)); g.fillRect (x, CY, w, CH); }
            if (fade > 0.7f) { const float f = jmin (fade, w / 2); g.setColour (Colours::black.withAlpha (0.7f)); g.fillPath (poly ({ { x, CY }, { x + f, CY }, { x, CY + CH } })); g.fillPath (poly ({ { x + w, CY }, { x + w - f, CY }, { x + w, CY + CH } })); }
            if (w > 13) { const int o = F.o[(size_t) i]; int many = 0; for (int k = 0; k < F.n; ++k) many += F.o[(size_t) k] == o; text (g, String (o + 1) + (many > 1 && w > 30 ? " x" + String (many) : String()), x + 4, CY + 12, o != i ? neon : Colour (0xff9a9aa8), 16); }
            const int raw = cells.cells[(size_t) i], use = cellsAt (live, cells, i); for (int q = 1; q <= kFx; ++q) { const float y = LY + (float) (q - 1) * LH; g.setColour (Colour (0xff1c1c24)); g.fillRect (x + 1, y, jmax (1.0f, w - 2), LH - 2); if (raw >> q & 1) { const bool on = use >> q & 1; g.setColour (tint[q].withAlpha (on ? 0.38f : 0.25f)); g.fillRect (x + 1, y, w - 2, LH - 2); if (on) { g.setColour (tint[q]); g.fillRect (x + 1, y, (w - 2) * live.v[(size_t) amountKnob (q)], LH - 2); } } if (here) { g.setColour (Colours::white.withAlpha (0.2f)); g.fillRect (x + 1, y, w - 2, LH - 2); } }
            if (i == grab) { g.setColour (Colours::white); g.drawRect (x + 1, CY + 1, w - 2, CH - 2, 2.5f); } if (here) { g.setColour (Colours::white); g.fillRect (XX (pos), CY, 2.0f, CH); }
        }
        for (int q = 1; q <= kFx; ++q) drawIcon (g, q, 4, LY + (float) (q - 1) * LH + 0.5f, 10, tint[q].withAlpha (live.fx ? 1.0f : 0.4f));
        for (int i = 1; i < F.n; ++i) { const float x = XX (F.lay[(size_t) i]); g.setColour (Colour (0xff6a6a7a)); g.fillRect (x - 0.5f, CY - 4, 1.0f, CH + 4); g.setColour (realCut (i) ? paper : Colour (0xff44444f)); g.fillPath (poly ({ { x - 6, CY - 14 }, { x + 6, CY - 14 }, { x, CY - 4 } })); }
        const bool msg = Time::getMillisecondCounter() < msgUntil; if (msg) { const float wa = widthOf (pixel (18), msgA), all = wa + 10 + widthOf (pixel (18), msgB); text (g, msgA, SW / 2 - all / 2, 407, neon, 18); text (g, msgB, SW / 2 - all / 2 + wa + 10, 407, paper, 18); } else text (g, hint.isNotEmpty() ? hint : hintFor ("COW"), SW / 2, 407, grey, 18, 1);
    }

    //==========================================================================
    int grid() const { const int beats = live.bars * 4; const int f[] = { 0, beats * 4, beats * 2, beats, live.bars }; return f[proc.snap]; }
    bool realCut (int i) const { const auto q = (size_t) i; return F.o[q] == F.o[q - 1] + 1 && F.l[q] == F.o[q] && F.l[q - 1] == F.o[q - 1]; }
    int placeAt (float u) const { int k = 0; while (k < F.n - 1 && F.lay[(size_t) k + 1] <= u) ++k; return k; }
    static float unit (Point<float> p) { return (p.x - X0) / WW; }
    void paintCell (int i, int fx, int to) { auto q = proc.engine.pattern.load(); auto& c = q.cells[(size_t) i]; if (fx == 0) c = 0; else c = (uint8_t) (to ? c | (1 << fx) : c & ~(1 << fx)); proc.engine.pattern.store (q); proc.dirty = true; message (kFxNames[fx], fx == 0 ? "" : to ? "ON" : "OFF"); refresh(); }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; drag = nullptr; done = nullptr; refresh(); const float u = unit (p);
        if (p.y < 34) { for (auto& k : keys) if (p.x >= k.x && p.x < k.x + k.w) { auto go = k.go; go(); refresh(); layoutKeys(); return; } return; }
        if (p.y < OY + OH + 4)
        {
            const float a0 = live.a, b0 = live.b; proc.setParam ("catch", 1); const float da = std::abs (u - a0) * WW, db = std::abs (u - b0) * WW; const int part = da < 18 && da <= db ? 0 : db < 18 ? 1 : u > a0 && u < b0 ? 2 : 3;
            drag = [this, a0, b0, u, part] (const MouseEvent& m) { const int d = grid(); auto sn = [d] (float x) { return d > 0 ? std::round (x * (float) d) / (float) d : x; }; const float least = d > 0 ? 1 / (float) d : 0.01f, q = jlimit (0.0f, 1.0f, unit (m.position)); float a = a0, b = b0; if (part == 0) a = jlimit (0.0f, b0 - least, sn (q)); else if (part == 1) b = jlimit (a0 + least, 1.0f, sn (q)); else if (part == 2) { const float l = b0 - a0; a = jlimit (0.0f, 1 - l, sn (a0 + q - u)); b = a + l; } else { a = jmin (sn (jlimit (0.0f, 1.0f, jmin (u, q))), 1 - least); b = jlimit (a + least, 1.0f, sn (jmax (u, q))); } proc.setParam ("from", a); proc.setParam ("to", b); message ("PART", String ((b - a) * (float) live.bars * 4, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " BEATS"); }; return;
        }
        if (p.y < CY)
        {
            int i = 1; for (int k = 2; k < F.n; ++k) if (std::abs (F.lay[(size_t) k] - u) < std::abs (F.lay[(size_t) i] - u)) i = k; if (std::abs (F.lay[(size_t) i] - u) * WW > 14) return; if (! realCut (i)) { message ("THIS CUT WAS MOVED", "SORT FIRST"); return; }
            const int v = F.o[(size_t) i]; const float c0 = F.c[(size_t) v]; proc.edit ([this] (Pattern& q) { takeCuts (q); }); proc.setParam ("cut", Free); drag = [this, v, c0, u] (const MouseEvent& m) { auto q = proc.engine.pattern.load(); const float lo = v > 1 ? q.cut[(size_t) v - 2] : 0, hi = v < F.n - 1 ? q.cut[(size_t) v] : 1; q.cut[(size_t) v - 1] = jlimit (lo + 0.003f, jmax (lo + 0.003f, hi - 0.003f), c0 + unit (m.position) - u); proc.engine.pattern.store (q); message ("CUT", "FREE"); }; return;
        }
        if (p.y >= LY && p.y < LY + 7 * LH && u >= 0 && u < 1)
        {
            const int fx = 1 + jmin (6, (int) ((p.y - LY) / LH)), i = placeAt (u), to = cells.cells[(size_t) i] >> fx & 1 ? 0 : 1; ed.setBrush (fx); proc.keep(); last = i; paintCell (i, fx, to); drag = [this, fx, to] (const MouseEvent& m) { const float q = unit (m.position); if (q < 0 || q >= 1) return; const int k = placeAt (q); if (k != last) { last = k; paintCell (k, fx, to); } }; if (i == 0 && live.one && to) message ("KEEP THE ONE IS ON", "FIRST CHOP STAYS CLEAN"); return;
        }
        if (p.y >= CY && p.y < CY + CH && u >= 0 && u < 1)
        {
            grab = placeAt (u); far = false; const int first = grab; drag = [this] (const MouseEvent& m)
            {
                if (! far && std::abs (m.getDistanceFromDragStartX()) > 5) { far = true; proc.keep(); proc.bake(); refresh(); } if (! far) return; const float q = jlimit (0.0f, 0.9999f, unit (m.position)); const int k = placeAt (q); const float mid = (F.lay[(size_t) k] + F.lay[(size_t) k + 1]) / 2; if (k == grab || (k > grab ? q < mid : q > mid)) return;
                if (live.one && (grab == 0 || k == 0)) { message ("THE FIRST CHOP IS LOCKED", "KEEP THE ONE"); return; } proc.moveChop (grab, k); grab = k; refresh(); message ("CHOP " + String (F.o[(size_t) k] + 1), "NOW AT PLACE " + String (k + 1));
            };
            done = [this, first] { grab = -1; if (! far) { proc.keep(); const int fx = ed.brush; paintCell (first, fx, fx && ! (cells.cells[(size_t) first] >> fx & 1)); } };
        }
    }
    void mouseDrag (const MouseEvent& e) override { if (drag) drag (e); }
    void mouseUp (const MouseEvent&) override { drag = nullptr; if (done) done(); done = nullptr; }
    String hintAt (Point<float> p) const { if (browser) return {}; if (p.y < 34) { for (auto& k : keys) if (p.x >= k.x && p.x < k.x + k.w) return hintFor (k.name); return {}; } return hintFor (p.y < OY + OH + 4 ? "PART" : p.y < CY ? "ARROW" : p.y < CY + CH ? "COW" : p.y >= LY && p.y < LY + 7 * LH ? "LANES" : ""); }

    LapseEditor& ed; LP& proc; Settings live; Pattern cells; Frame F; LP::Step before; Image cow, canvas; std::array<std::vector<Column>, 4> col; std::vector<float> wave; std::array<float, 212> bars {}; std::vector<Key> keys; std::function<void (const MouseEvent&)> drag; std::function<void()> done; String hint; int awake = 0, seen = 0, mutated = 0, grab = -1, last = -1; bool far = false;
};

//==============================================================================
struct LapseEditor::NameBox : Component, SettableTooltipClient
{
    explicit NameBox (LapseEditor& e) : ed (e) { setTitle ("Presets"); setTooltip ("Presets"); setMouseCursor (MouseCursor::PointingHandCursor); }
    void paint (Graphics& g) override { auto r = getLocalBounds().toFloat(); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRoundedRectangle (r, 6); g.setColour (Colour (0xff1c1c22)); g.fillRoundedRectangle (r.withTrimmedBottom (1), 6); g.setColour (Colour (0xff050507)); g.fillRoundedRectangle (r.reduced (2), 4); text (g, "<", 12, 28, neon, 24); text (g, ">", (float) getWidth() - 12, 28, neon, 24, 2); shown = ed.proc.presetName + (ed.proc.dirty ? " *" : ""); text (g, shown, (float) getWidth() / 2, 27, paper, widthOf (pixel (20), shown) > (float) getWidth() - 50 ? 17.0f : 20.0f, 1); }
    void mouseDown (const MouseEvent& e) override { auto& s = *ed.screen; auto& p = ed.proc; if (e.x < 28) p.loadPreset (p.presetIndex - 1); else if (e.x > getWidth() - 28) p.loadPreset (p.presetIndex + 1); else { s.browser = ! s.browser; s.bank = p.bankOf (p.presetIndex); s.page = (p.presetIndex - p.bankStart (s.bank)) / (s.rows() * Screen::cols); } repaint(); }
    LapseEditor& ed; String shown;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
static Rectangle<int> cell (int c, int row) { return Rectangle<float> (150 + 94.75f * (float) c, row == 0 ? 579.0f : row == 1 ? 621.0f : 664.0f, 86.75f, row ? 38.0f : 36.0f).toNearestInt(); }
LapseEditor::LapseEditor (LapseProcessor& p) : CowEditor (p, 906, "COW-LAPSE", "CONTROLLED BREAKDOWN", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COW-LAPSE"), lapseProc (p)
{
    auto x = std::make_unique<Stage> (*this); stage = x.get(); stage->layoutKeys(); setScreen (std::move (x), 128); nameBox = std::make_unique<NameBox> (*this); addPress ({ 0, 0, 1, 1 }, "", {}); screen->getParentComponent()->addAndMakeVisible (*nameBox); nameBox->setBounds (428, 38, 204, 42);
    auto round = [this] (int k, float kx, float r, float font) { const char* label = kKnobNames[k]; const String id = LP::knobId (k); knobOf.push_back (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, 757, r, k == Stripes ? 0.0f : 818.0f, font, k, label }); };
    round (Stripes, 80, 34, 21); round (Shift, 162, 30, 21); round (Fade, 240, 30, 21); round (Shuffle, 335, 47, 25); round (Twins, 447, 47, 25); round (Mutate, 559, 47, 25); round (Mix, 658, 34, 21);
    auto slider = [this] (int k, Rectangle<int> b, const String& name, const String& full, Colour c) { const String id = LP::knobId (k); const auto f = b.toFloat(); knobOf.push_back (k); addKnob ({ [full] { return full; }, [id] { return id; }, f.getCentreX(), f.getCentreY(), 18, 0, 0, k < kOwn ? k : -1, full, f, c, name }); };
    slider (DryWet, cell (0, 1), "DRY/WET", "DRY WET", Colours::white); for (int q = 1; q <= kFx; ++q) { slider (amountKnob (q), cell (q, 1), "AMT", String (kFxNames[q]) + " AMOUNT", tint[q]); slider (tweakKnob (q), cell (q, 2), tweakName[q], tweakName[q], tint[q]); }
    button ({ 60, 579, 82, 36 }, "FX", [this] { toggle ("fx", "EFFECTS"); redraw(); }); for (int q = 0; q <= kFx; ++q) button (cell (q, 0), kFxNames[q], [this, q] { setBrush (q); });
    { auto c = cell (0, 2).reduced (0, 4); button (c.removeFromLeft (41), "DICE", [this] { lapseProc.diceEffects(); say ("DICE", "NEW EFFECTS"); }); button (c.removeFromRight (41), "WIPE", [this] { lapseProc.wipe(); say ("WIPE", "ALL EFFECTS OFF"); }); }
    button ({ 710, 726, 62, 62 }, "CATCH", [this] { const bool on = proc.value ("catch") > 0.5f; proc.setParam ("catch", on ? 0.0f : 1.0f); say ("CATCH", on ? "LIVE AGAIN" : "GOT IT"); }); button ({ 790, 731, 52, 52 }, "RANDOM", [this] { proc.randomise(); hit (1); screen->browser = false; }); button ({ 860, 731, 52, 52 }, "BACK", [this] { say ("BACK", lapseProc.back() ? "ONE STEP" : "NOTHING LEFT"); hit (2); });
    finish(); attachLamp (updates, "cow-lapse");
}
void LapseEditor::hit (int which) { flash = 6; flashed = which; }
void LapseEditor::setBrush (int q) { brush = q; redraw ({ 60, 570, 840, 50 }); }
void LapseEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { areas.push_back ({ r, n }); addPress (r, n, std::move (f)); }
String LapseEditor::hoverHint() const
{
    const auto p = screen->getMouseXYRelative(); if (screen->getLocalBounds().contains (p)) return stage->hintAt (p.toFloat()); const auto q = p + Point<int> (40, screenY); for (auto& s : specs) if (s.box.isEmpty() ? q.toFloat().getDistanceFrom ({ s.x, s.y }) <= s.r : s.box.contains (q.toFloat())) return hintFor (s.mapName); for (auto& a : areas) if (a.first.contains (q)) return hintFor (a.second); return {};
}
int LapseEditor::lights() const { return (proc.value ("catch") > 0.5f ? 1 : 0) | (proc.value ("on") > 0.5f ? 2 : 0) | (proc.value ("fx") > 0.5f ? 4 : 0); }
String LapseEditor::knobText (int i) const
{
    const auto s = lapseProc.settings(); const int k = knobOf[(size_t) i]; const float v = s.v[(size_t) k]; const String pc (roundToInt (v * 100)); auto t = [&s] (int fx) { return tweak (s, fx); };
    switch (k)
    {
        case Stripes: return String (stripesOf (s)); case Shift: { const int q = roundToInt (v * 100 - 50); return (q > 0 ? "+" : "") + String (q) + "%"; } case Fade: return v < 0.02f ? String ("OFF") : String (fadeOf (s) * 1000, 1) + " MS";
        case Size: return "1/" + String ((int) t (Repeat)); case Tune: { const int q = (int) t (Pitch); return (q > 0 ? "+" : "") + String (q); } case Chunks: return String ((int) t (Reverse)); case Holes: return String ((int) t (Hole)); case Stretch: return "x" + String (t (Half), t (Half) < 2 ? 1 : 0); case Curve: case Grit: return pc; default: return k >= Amount1 || k == DryWet ? pc : pc + "%";
    }
}
void LapseEditor::paintPanel (Graphics& g)
{
    const int l = lights(); const bool fx = l & 4; if (l & 1) light (g, { 710, 726, 62, 62 }, 1, true, 13); if (flash > 0) light (g, flashed == 1 ? Rectangle<float> (790, 731, 52, 52) : Rectangle<float> (860, 731, 52, 52), 1, true, 11); g.setOpacity (1);
    handText (g, "STRIPES", 90, 817, 19, 1, ink); handText (g, "CATCH", 741, 818, 20, 1, ink); handText (g, "RANDOM", 812, 817, 19, 1, ink); handText (g, "BACK", 880, 817, 18, 1, ink); handText (g, "AMOUNT", 60, 641, 22, 0, ink); handText (g, "TWEAK", 60, 684, 22, 0, ink);
    auto key = [&g] (Rectangle<float> r, float alpha) { g.setColour (Colours::black.withAlpha (0.6f * alpha)); g.fillRoundedRectangle (r.translated (0, 2.5f).expanded (1), 6); g.setGradientFill (ColourGradient (Colour (0xff34343c).withAlpha (alpha), 0, r.getY(), Colour (0xff141418).withAlpha (alpha), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 5); g.setColour (Colours::white.withAlpha (0.2f * alpha)); g.fillRect (r.getX() + 4, r.getY(), r.getWidth() - 8, 1.0f); };
    { const Rectangle<float> r (60, 579, 82, 36); g.setColour (Colour (0xff0b0b0e)); g.fillRoundedRectangle (r, 5); g.setColour (fx ? neon : Colour (0xff4a4a56)); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1.2f); if (fx) { g.setColour (neon.withAlpha (0.35f)); g.fillEllipse (68, 588, 18, 18); } g.setColour (fx ? neon : Colour (0xff33333c)); g.fillEllipse (71, 591, 12, 12); text (g, fx ? "FX ON" : "FX OFF", 91, 603, paper, 20); }
    for (int q = 0; q <= kFx; ++q) { const auto r = cell (q, 0).toFloat(); const bool on = q == brush; const float al = fx ? 1.0f : 0.4f; if (on) { g.setColour (tint[q].withAlpha (0.25f * al)); g.fillRoundedRectangle (r.expanded (4), 8); g.setColour (tint[q].withAlpha (al)); g.fillRoundedRectangle (r, 5); } else key (r, al); const float w = 20 + widthOf (pixel (20), kFxNames[q]), x = r.getCentreX() - w / 2; drawIcon (g, q, x, r.getCentreY() - 7, 14, (on ? pit : tint[q]).withAlpha (al)); text (g, kFxNames[q], x + 20, r.getCentreY() + 6, (on ? pit : paper).withAlpha (al), 20); }
    { auto c = cell (0, 2).reduced (0, 4).toFloat(); for (auto* n : { "DICE", "WIPE" }) { const auto r = n[0] == 'D' ? c.withWidth (41) : c.withTrimmedLeft (c.getWidth() - 41); key (r, 1); text (g, n, r.getCentreX(), r.getCentreY() + 5.5f, paper, 18, 1); } }
}
void LapseEditor::tickPanel() { if (nameBox && nameBox->shown != proc.presetName + (proc.dirty ? " *" : "")) nameBox->repaint(); }
