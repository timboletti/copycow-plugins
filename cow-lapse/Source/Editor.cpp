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
        { "FX", "ALL EFFECTS IN OR OUT. SHUFFLE AND TWINS KEEP GOING" }, { "DICE", "ROLLS NEW EFFECTS, THE ORDER STAYS" }, { "WIPE", "TAKES ALL EFFECTS OFF, THE ORDER STAYS" }, { "LOOP", "ON: REPEATS WHAT YOU JUST HEARD, FOREVER. OFF: LIVE INPUT" }, { "RANDOM", "ROLLS A WHOLE NEW GLITCH" }, { "BACK", "TAKES BACK THE LAST CHANGE, A PRESET OR RANDOM TOO" }, { "UNDO", "TAKES BACK THE LAST CHANGE, A PRESET OR RANDOM TOO" }, { "REDO", "BRINGS BACK WHAT YOU JUST TOOK BACK" },
        { "GRID", "EVEN CHOPS" }, { "HITS", "CUTS WHERE THE SOUND STARTS, GOOD FOR VOCALS" }, { "FREE", "PULL THE SMALL ARROWS TO MOVE A CUT" }, { "SNAP", "WHERE THE EDGES OF THE PART CLICK IN" }, { "SORT", "ALL CHOPS BACK IN THEIR OLD ORDER" }, { "DRAG OUT", "PULL FROM HERE ONTO A TRACK: YOUR LOOP AS AUDIO" }, { "KEEP THE ONE", "KEEPS THE FIRST CHOP CLEAN, SO THE GROOVE HOLDS" }, { "BARS", "HOW MUCH IS CHOPPED: 1, 2 OR 4 BARS" }, { "PART", "PULL THE EDGES TO LOOP ONLY A PART. THAT SWITCHES LOOP ON" }, { "COW", "DRAG A CHOP TO MOVE IT. CLICK IT TO ADD THE EFFECT" }, { "WAVE", "DRAG A CHOP TO MOVE IT. PINK IS WHAT YOU HEAR NOW" }, { "SWITCH", "THE COW, OR THE REAL WAVEFORM. SOUNDS THE SAME" }, { "MASTER", "HOW LOUD IT LEAVES THE PLUGIN. DOUBLE-CLICK = 0 DB" }, { "METER", "OUTPUT LEFT AND RIGHT. PINK = TOO LOUD. CLICK CLEARS THE PEAK" }, { "ARROW", "MOVES THIS CUT" }, { "LANES", "EVERY ROW IS ONE EFFECT. STACK AS MANY AS YOU LIKE" } };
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
    Stage (LapseEditor& e) : Screen (e.lapseProc, 402), ed (e), proc (e.lapseProc) { nameEnd = -100; refresh(); }
    static constexpr float X0 = 16, WW = 848, OY = 36, OH = 46, CY = 104, CH = 182, LY = 294, LH = 13;
    struct Key { String name, text; float x, w; bool on; std::function<void()> go; bool frame = false; };

    void refresh() { live = proc.liveSettings(); cells = proc.engine.pattern.load(); F = proc.frame(); }
    void tick() override
    {
        refresh(); const int c = proc.engine.starts.load(); awake = c != seen ? 40 : jmax (0, awake - 1); seen = c; const int m = proc.engine.changes.load(); if (m != mutated) { mutated = m; proc.keep(); }
        for (int i = 0; i < 212; ++i) { float t = 0; for (int q = i * kBins / 212; q < (i + 1) * kBins / 212; ++q) t = jmax (t, proc.engine.peak[(size_t) q].load (std::memory_order_relaxed)); bars[(size_t) i] = t; }
        String want; if (isMouseOver (true) || ed.isMouseOver (true)) want = ed.hoverHint(); hint = want; layoutKeys();
    }
    // Alles, was im Bild steht. Steht der Song und ruehrt sich nichts, wird nicht gezeichnet
    int64 look() override
    {
        uint64_t x = 1469598103934665603ull; auto add = [&x] (const void* d, size_t n) { auto* b = static_cast<const uint8_t*> (d); for (size_t i = 0; i < n; ++i) x = (x ^ b[i]) * 1099511628211ull; }; auto num = [&] (double v) { add (&v, sizeof (v)); };
        const int cur = current(); num (cur); num (cur >= 0 ? proc.engine.loopPos.load() : 0.0f); add (bars.data(), sizeof (bars)); add (live.v.data(), sizeof (live.v)); add (&cells, sizeof (cells)); add (F.c.data(), sizeof (F.c)); add (F.lay.data(), sizeof (F.lay)); add (F.o.data(), sizeof (F.o)); for (double v : { (double) live.mode, (double) live.bars, (double) live.one, (double) live.fx, (double) live.caught, (double) live.a, (double) live.b, proc.bpmNow.load(), proc.engine.beatsShown.load(), (double) F.n }) num (v);
        const auto m = getMouseXYRelative().toFloat(); for (int v : { proc.cow, proc.snap, grab, (int) browser, bank, page, proc.presetIndex, (int) proc.dirty, (int) (Time::getMillisecondCounter() < msgUntil), (int) proc.history.canUndo(), (int) proc.history.canRedo(), turnAt (m) }) num (v); for (auto* s : { &hint, &msgA, &msgB, &proc.presetName }) num ((double) s->hashCode64()); return (int64) (x >> 1);
    }
    int current() const { if (awake == 0) return -1; const float p = proc.engine.loopPos.load(); int k = 0; while (k < F.n - 1 && F.lay[(size_t) k + 1] <= p) ++k; return k; }
    void layoutKeys()
    {
        keys.clear(); float x = X0 + 34; auto add = [&] (const String& n, const String& t, bool on, std::function<void()> go, float gap = 3) { const float w = widthOf (pixel (20), t) + 14; keys.push_back ({ n, t, x, w, on, std::move (go) }); x += w + gap; };
        const char* modes[] = { "GRID", "HITS", "FREE" }; for (int i = 0; i < 3; ++i) add (modes[i], modes[i], live.mode == i, [this, i] { if (i == Free) proc.edit ([this] (Pattern& q) { takeCuts (q); }); proc.setParam ("cut", (float) i); proc.dirty = true; });
        x += 50; const char* snaps[] = { "OFF", "1/16", "1/8", "1/4", "BAR" }; for (int i = 0; i < 5; ++i) add ("SNAP", snaps[i], proc.snap == i, [this, i] { proc.snap = i; });
        x += 14; add ("SORT", "SORT", false, [this] { if (F.moved) { proc.sort(); message ("CHOPS", "SORTED"); } }); keys.back().frame = true;
        add ("DRAG OUT", "DRAG OUT", false, [this] { if (! live.caught) ed.setLoop (true); drag = [this] (const MouseEvent& m) { if (m.getDistanceFromDragStart() < 6) return; drag = nullptr; const auto f = proc.renderLoop(); if (f.existsAsFile()) { message ("LOOP", "DROP IT ON A TRACK"); DragAndDropContainer::performExternalDragDropOfFiles ({ f.getFullPathName() }, true, this); } else message ("NOTHING THERE YET", "PLAY SOMETHING FIRST"); }; }); keys.back().frame = true;
        x = 603; add ("KEEP THE ONE", "KEEP THE ONE", live.one, [this] { proc.setParam ("keepOne", live.one ? 0.0f : 1.0f); proc.dirty = true; }); x = 715; add ("BARS", String (live.bars) + (live.bars > 1 ? " BARS" : " BAR"), false, [this] { const int i = (roundToInt (proc.value ("bars")) + 1) % 3; proc.setParam ("bars", (float) i); message ("LENGTH", String (1 << i) + (i ? " BARS" : " BAR")); }); keys.back().frame = true;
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
    struct Shown { int src = 0, dy = 0, px = 0; float a = 0, wave = 0; bool operator== (const Shown& o) const { return src == o.src && dy == o.dy && px == o.px && a == o.a && wave == o.wave; } };   // was in einer Spalte gerade zu sehen ist
    void compose (float sc)
    {
        const int w = roundToInt (WW * sc), hh = roundToInt (CH * sc); if (! canvas.isValid() || canvas.getWidth() != w || canvas.getHeight() != hh) { canvas = Image (Image::RGB, w, hh, false); buildCow (sc); shownCols.clear(); } for (auto& l : col) l.assign ((size_t) w, {}); wave.resize ((size_t) w);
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
        canvasScale = sc; if (proc.cow == 0) return;
        // Nur Spalten neu rechnen, die sich seit dem letzten Bild geaendert haben, das sind meist die paar unter dem Zeiger
        const bool all = shownCols.size() != (size_t) w; if (all) shownCols.assign ((size_t) w, {}); due.clear();
        for (int x = 0; x < w; ++x) { std::array<Shown, 4> now; for (size_t k = 0; k < 4; ++k) { const auto& c = col[k][(size_t) x]; if (c.a > 0) now[k] = { c.src, c.dy, c.px, c.a, wave[(size_t) c.src] }; } if (all || ! (now == shownCols[(size_t) x])) { shownCols[(size_t) x] = now; due.push_back (x); } }
        if (due.empty()) return; const Image::BitmapData src (cow, Image::BitmapData::readOnly), dst (canvas, Image::BitmapData::readWrite); const float mid = (float) hh / 2;
        for (int y = 0; y < hh; ++y) { auto* const line = dst.getLinePointer (y); for (const int x : due)
        {
            auto* const out = line + x * dst.pixelStride; float R = 4, G = 4, B = 6; for (auto& l : col) { const auto& c = l[(size_t) x]; if (c.a <= 0) continue; int sy = y - c.dy; if (c.px > 1) sy = sy / c.px * c.px + c.px / 2; if (sy < 0 || sy >= hh) continue; const auto& p = *reinterpret_cast<const PixelARGB*> (src.getPixelPointer (c.src, sy)); const float k = 1 - (float) p.getAlpha() / 255, bar = std::abs ((float) sy - mid) < wave[(size_t) c.src] ? 1.0f : 0.0f; R += c.a * ((float) p.getRed() + k * bar * 43); G += c.a * ((float) p.getGreen() + k * bar * 43); B += c.a * ((float) p.getBlue() + k * bar * 54); }
            reinterpret_cast<PixelRGB*> (out)->setARGB (255, (uint8) jmin (255.0f, R), (uint8) jmin (255.0f, G), (uint8) jmin (255.0f, B));
        } }
    }
    // Schalter auf Aus: nur der Klang, feine Linien und viel Luft. Pink ist, was gerade klingt
    static constexpr float MID = CY + 98;
    struct Line { float up = 0, dy = 0, px = 1; };
    Line sound (float from, float to) const   // Hoehe und Lage zwischen zwei Stellen der Breite
    {
        const int w = (int) wave.size(), i0 = jlimit (0, w - 1, (int) (from * (float) w)), i1 = jlimit (i0 + 1, w, (int) std::ceil (to * (float) w)); Line r; float sum = 0;
        for (int x = i0; x < i1; ++x) for (auto& l : col) { const auto& c = l[(size_t) x]; if (c.a <= 0) continue; const float at = (live.a + (live.b - live.a) * (float) c.src / (float) w) * kBins; float t = 0; for (int q = (int) at - 3; q <= (int) at + 3; ++q) t += proc.engine.peak[(size_t) jlimit (0, kBins - 1, q)].load (std::memory_order_relaxed); r.up += c.a * jmin (1.0f, t / 7); r.dy += c.a * (float) c.dy; sum += c.a; if (c.px > 1) r.px = (float) c.px; }
        const float n = (float) (i1 - i0); r.up = r.up / n * 78; if (sum > 0) r.dy /= sum; if (r.px > 1) r.up = std::round (r.up / 9) * 9; return r;
    }
    void paintWave (Graphics& g, int cur, float pos, float fade)
    {
        for (int i = 0; i < F.n; ++i)
        {
            const float x = X0 + F.lay[(size_t) i] * WW, w = (F.lay[(size_t) i + 1] - F.lay[(size_t) i]) * WW, gap = jmin (4.0f, w * 0.12f); const bool here = i == cur, moved = F.o[(size_t) i] != i; const Colour c = here ? neon : paper.withAlpha (0.8f);
            const float room = w - gap * 2; const int n = jmax (2, (int) (room / 4)); const float d = room / (float) n;
            for (int k = 0; k < n; ++k)
            {
                const float u = x + gap + ((float) k + 0.5f) * d; auto l = sound ((u - d / 2 - X0) / WW, (u + d / 2 - X0) / WW); if (fade > 0.7f) l.up *= jlimit (0.0f, 1.0f, jmin (u - x, x + w - u) / jmin (fade, w / 2)); const float m = MID + l.dy * 0.4f / canvasScale;
                if (l.up < 0.6f) { g.setColour (c.withMultipliedAlpha (0.35f)); g.fillEllipse (u - 0.7f, m - 0.7f, 1.4f, 1.4f); } else { g.setColour (c); g.fillRoundedRectangle (u - 0.75f, m - l.up, 1.5f, l.up * 2, 0.75f); }
            }
            if (w > 20) text (g, String (F.o[(size_t) i] + 1), x + gap, CY + 9, moved ? neon.withAlpha (0.9f) : Colour (0xff6c6c7a), 15);
            const int raw = cells.cells[(size_t) i], use = cellsAt (live, cells, i);
            for (int q = 1; q <= kFx; ++q) { const float y = LY + (float) (q - 1) * LH + 5.5f; if (raw >> q & 1) { const bool on = use >> q & 1; g.setColour (tint[q].withAlpha (0.25f)); g.fillRoundedRectangle (x + gap, y - 1.5f, room, 3, 1.5f); if (on) { g.setColour (tint[q]); g.fillRoundedRectangle (x + gap, y - 1.5f, jmax (3.0f, room * live.v[(size_t) amountKnob (q)]), 3, 1.5f); } } else { g.setColour (Colour (here ? 0xff5a5a68 : 0xff2c2c36)); g.fillEllipse (x + w / 2 - 1, y - 1, 2, 2); } }
            if (i == grab) { g.setColour (paper); g.drawRoundedRectangle (x + 1, CY - 2, w - 2, CH + 2, 4, 1.2f); } if (here) { g.setColour (paper); g.fillRect (X0 + pos * WW - 0.5f, CY + 14, 1.0f, CH - 16); }
        }
        for (int q = 1; q <= kFx; ++q) drawIcon (g, q, 4, LY + (float) (q - 1) * LH + 0.5f, 10, tint[q].withAlpha (live.fx ? 0.8f : 0.3f));
        for (int i = 1; i < F.n; ++i) { const float x = X0 + F.lay[(size_t) i] * WW; g.setColour (realCut (i) ? Colour (0xff9a9aa8) : Colour (0xff34343e)); g.fillPath (poly ({ { x - 4, CY - 13 }, { x + 4, CY - 13 }, { x, CY - 7 } })); }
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
        for (int i = 0; i < 2; ++i) turnBack (g, turnBox (i), i == 1, i ? proc.history.canRedo() : proc.history.canUndo(), turnAt (getMouseXYRelative().toFloat()) == i);
        // Das ganze Fenster mit dem gewaehlten Ausschnitt
        const float a = live.a, b = live.b; const bool caught = live.caught; { g.setColour (neon.withAlpha ((caught ? 0.18f : 0.07f) * (proc.cow ? 1.0f : 0.5f))); g.fillRect (XX (a), OY, (b - a) * WW, OH); }
        for (int i = 0; i < 212; ++i) { const float u = (float) i / 212, t = jmax (1.0f, jmin (1.0f, bars[(size_t) i]) * OH * (proc.cow ? 0.95f : 0.72f)); g.setColour (u >= a && u < b ? paper.withAlpha (proc.cow ? 1.0f : 0.6f) : dim); g.fillRect (X0 + (float) i * 4 + (proc.cow ? 0.0f : 1.0f), OY + OH / 2 - t / 2, proc.cow ? 2.4f : 1.2f, t); }
        if (const int d = grid(); d > 0) { g.setColour (Colour (0xff5c5c6c)); for (int i = 0; i <= d; ++i) g.fillRect (XX ((float) i / (float) d) - 0.5f, OY + OH - 5, 1.0f, 5.0f); }
        g.setColour (neon.withAlpha (caught ? 1.0f : 0.4f)); for (float u : { a, b }) { g.fillRect (XX (u) - 1.5f, OY, 3.0f, OH); g.fillEllipse (XX (u) - 7, OY + OH / 2 - 7, 14, 14); }
        if (cur >= 0) { const float s = F.c[(size_t) F.o[(size_t) cur]] + pos - F.lay[(size_t) cur]; g.setColour (Colours::white); g.fillRect (XX (a + (b - a) * jlimit (0.0f, 1.0f, s)), OY, 1.5f, OH); }
        // Die Kuh
        const float sc = jlimit (0.5f, 2.0f, g.getInternalContext().getPhysicalPixelScaleFactor()); compose (sc);   // genau die Aufloesung des Bildschirms, dann wird nur kopiert
        const bool wide = proc.cow == 0; if (! wide) { g.setOpacity (1); g.setImageResamplingQuality (Graphics::mediumResamplingQuality); g.drawImageTransformed (canvas, AffineTransform::scale (1 / sc).translated (X0, CY)); }
        const float fade = (float) (fadeOf (live) / jmax (0.01, (b - a) * proc.engine.beatsShown.load() * 60 / proc.bpmNow.load())) * WW;
        if (wide) paintWave (g, cur, pos, fade); else
        {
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
        }
        const bool msg = Time::getMillisecondCounter() < msgUntil; if (msg) { const float wa = widthOf (pixel (18), msgA), all = wa + 10 + widthOf (pixel (18), msgB); text (g, msgA, SW / 2 - all / 2, 397, neon, 18); text (g, msgB, SW / 2 - all / 2 + wa + 10, 397, paper, 18); } else text (g, hint.isNotEmpty() ? hint : hintFor (proc.cow ? "COW" : "WAVE"), SW / 2, 397, grey, 18, 1);
        // Unten links steht immer, was gerade laeuft
        { const bool on = live.caught; const float beats = (live.b - live.a) * (float) live.bars * 4; const String what = ! on ? String ("LIVE") : "LOOP " + (std::abs (beats - live.bars * 4) < 0.01f ? String (live.bars) + (live.bars > 1 ? " BARS" : " BAR") : String (beats, 2).trimCharactersAtEnd ("0").trimCharactersAtEnd (".") + " BEATS"); const Rectangle<float> r (18, 387, 10, 10); if (on) { g.setColour (neon.withAlpha (0.3f)); g.fillEllipse (r.expanded (3)); g.setColour (neon); g.fillEllipse (r); } else { g.setColour (grey); g.drawEllipse (r.reduced (0.8f), 1.5f); } text (g, what, 34, 397, on ? neon : grey, 18); }
        { const bool on = proc.cow != 0; const Colour c = on ? paper : Colour (0xff7a7a88); text (g, "COW", 828, 397, c, 18, 2); const Rectangle<float> r (834, 385.5f, 29, 13); g.setColour (c.withAlpha (on ? 0.3f : 0.12f)); g.fillRoundedRectangle (r, 6.5f); g.setColour (c); g.drawRoundedRectangle (r, 6.5f, 1.3f); g.fillEllipse (on ? r.getRight() - 11 : r.getX() + 2, r.getY() + 2, 9, 9); }
    }

    //==========================================================================
    // UNDO und REDO, fest ganz rechts oben, jeder in seinem Kaestchen (Regel vom 30.12.2026, Vorlage DEJA-MOO)
    static Rectangle<float> turnBox (int i) { return { 792 + 40 * (float) i, 8, 36, 24 }; } static int turnAt (Point<float> p) { for (int i = 0; i < 2; ++i) if (turnBox (i).expanded (2, 6).contains (p)) return i; return -1; }
    static void turnBack (Graphics& g, Rectangle<float> r, bool forward, bool can, bool over)
    {
        g.setColour (can ? over ? neon : Colour (0xff2b2b35) : Colour (0xff17171d)); g.fillRoundedRectangle (r, 3); g.setColour (can ? over ? neon : Colour (0xff6a6a7a) : Colour (0xff30303a)); g.drawRoundedRectangle (r.reduced (0.5f), 3, 1);
        const auto t = AffineTransform::scale (forward ? 1.0f : -1.0f, 1.0f).translated (r.getCentre()); Path a, tip; a.startNewSubPath (-8, 7.5f); a.cubicTo (-10, -1.5f, -3, -4.5f, 4, -3.5f); tip.addTriangle (11.5f, -2.5f, 2.5f, -9.5f, 2.0f, 4.5f);
        g.setColour (can ? over ? pit : paper : Colour (0xff565664)); g.strokePath (a, PathStrokeType (3.2f), t); g.fillPath (tip, t);
    }
    static bool onState (Point<float> p) { return p.x < 150 && p.y >= LY + 7 * LH - 1; }
    static bool onSwitch (Point<float> p) { return p.x >= 794 && p.y >= LY + 7 * LH - 1; }
    int grid() const { const int beats = live.bars * 4; const int f[] = { 0, beats * 4, beats * 2, beats, live.bars }; return f[proc.snap]; }
    bool realCut (int i) const { const auto q = (size_t) i; return F.o[q] == F.o[q - 1] + 1 && F.l[q] == F.o[q] && F.l[q - 1] == F.o[q - 1]; }
    int placeAt (float u) const { int k = 0; while (k < F.n - 1 && F.lay[(size_t) k + 1] <= u) ++k; return k; }
    static float unit (Point<float> p) { return (p.x - X0) / WW; }
    void paintCell (int i, int fx, int to) { auto q = proc.engine.pattern.load(); auto& c = q.cells[(size_t) i]; if (fx == 0) c = 0; else c = (uint8_t) (to ? c | (1 << fx) : c & ~(1 << fx)); proc.engine.pattern.store (q); proc.dirty = true; message (kFxNames[fx], fx == 0 ? "" : to ? "ON" : "OFF"); refresh(); }
    void clickMain (const MouseEvent& e) override
    {
        const auto p = e.position; drag = nullptr; done = nullptr; refresh(); const float u = unit (p);
        if (const int t = turnAt (p); t >= 0) { ed.turn (t == 1); return; }
        if (p.y < 34) { for (auto& k : keys) if (p.x >= k.x && p.x < k.x + k.w) { auto go = k.go; go(); refresh(); layoutKeys(); return; } return; }
        if (onState (p)) { ed.setLoop (! live.caught); return; }
        if (onSwitch (p)) { ed.setCow (proc.cow == 0); return; }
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
    void mouseDrag (const MouseEvent& e) override { if (drag) { drag (e); proc.keep(); } }   // solange man zieht, ist es ein Schritt fuer UNDO
    void mouseUp (const MouseEvent&) override { if (drag || done) proc.keep(); drag = nullptr; if (done) done(); done = nullptr; }
    String hintAt (Point<float> p) const { if (browser) return {}; if (const int t = turnAt (p); t >= 0) return hintFor (t ? "REDO" : "UNDO"); if (p.y < 34) { for (auto& k : keys) if (p.x >= k.x && p.x < k.x + k.w) return hintFor (k.name); return {}; } if (onSwitch (p)) return hintFor ("SWITCH"); if (onState (p)) return hintFor ("LOOP"); return hintFor (p.y < OY + OH + 4 ? "PART" : p.y < CY ? "ARROW" : p.y < CY + CH ? (proc.cow ? "COW" : "WAVE") : p.y >= LY && p.y < LY + 7 * LH ? "LANES" : ""); }

    LapseEditor& ed; LP& proc; Settings live; Pattern cells; Frame F; Image cow, canvas; std::array<std::vector<Column>, 4> col; std::vector<float> wave; std::vector<std::array<Shown, 4>> shownCols; std::vector<int> due; std::array<float, 212> bars {}; std::vector<Key> keys; std::function<void (const MouseEvent&)> drag; std::function<void()> done; String hint; int awake = 0, seen = 0, mutated = 0, grab = -1, last = -1; bool far = false; float canvasScale = 1;
};

//==============================================================================
struct LapseEditor::NameBox : Component, SettableTooltipClient
{
    explicit NameBox (LapseEditor& e) : ed (e) { setTitle ("Presets"); setTooltip ("Presets"); setMouseCursor (MouseCursor::PointingHandCursor); }
    void paint (Graphics& g) override { auto r = getLocalBounds().toFloat(); g.setColour (Colours::white.withAlpha (0.18f)); g.fillRoundedRectangle (r, 6); g.setColour (Colour (0xff1c1c22)); g.fillRoundedRectangle (r.withTrimmedBottom (1), 6); g.setColour (Colour (0xff050507)); g.fillRoundedRectangle (r.reduced (2), 4); text (g, "<", 12, 28, neon, 24); text (g, ">", 34, 28, neon, 24); shown = ed.proc.presetName + (ed.proc.dirty ? " *" : ""); text (g, shown, 62, 27, paper, widthOf (pixel (20), shown) > (float) getWidth() - 74 ? 17.0f : 20.0f); }
    void mouseDown (const MouseEvent& e) override { auto& s = *ed.screen; auto& p = ed.proc; if (e.x < 28) p.loadPreset (p.presetIndex - 1); else if (e.x < 54) p.loadPreset (p.presetIndex + 1); else { s.browser = ! s.browser; s.bank = p.bankOf (p.presetIndex); s.page = (p.presetIndex - p.bankStart (s.bank)) / (s.rows() * Screen::cols); } repaint(); }
    LapseEditor& ed; String shown;
};

//==============================================================================
// Schmales Display rechts: Pegel am Ausgang, darunter MASTER
struct LapseEditor::Out : Component, copycow::ArrowTarget
{
    static constexpr float WD = 64, HT = 402, mid = WD / 2, top = 34, low = 280, KY = 328, R = 19;
    explicit Out (LapseEditor& e) : ed (e), param (*e.proc.apvts.getParameter ("master")) { setTitle ("Master"); }
    static float place (float db) { return jlimit (0.0f, 1.0f, (db + 48) / 54); }   // -48 bis +6 dB
    String number() const { const float g = LP::masterGain (param.getValue()); if (g <= 0) return "OFF"; const float d = Decibels::gainToDecibels (g); return std::abs (d) < 0.05f ? String ("0.0") : (d > 0 ? "+" : "") + String (d, 1); }
    void paint (Graphics& g) override
    {
        g.setColour (pit); g.fillRect (3.0f, 3.0f, WD - 6, HT - 6); const bool hot = held > 0.05f; text (g, held < -59 ? String ("-") : (hot ? "+" : "") + String (held, 1), mid, 24, hot ? neon : grey, 16, 1);
        const int n = 52; const float step = (low - top) / n; for (int c = 0; c < 2; ++c) { const float x = mid + (c ? 3.0f : -15.0f), on = place (level[c]); for (int i = 0; i < n; ++i) { const float u = ((float) i + 0.5f) / n; const bool lit = level[c] > -47.9f && u <= on, over = u > place (0); g.setColour (lit ? over ? neon : paper.withAlpha (0.8f) : over ? neon.withAlpha (0.22f) : Colour (0xff25252e)); g.fillRoundedRectangle (x, low - ((float) i + 0.5f) * step - 0.75f, 12, 1.5f, 0.75f); } }
        const float v = param.getValue(); auto rad = [] (float x) { return degreesToRadians (-135.0f + 270.0f * x); }; auto arc = [&] (float a, float b, Colour c, float w) { Path p; p.addCentredArc (mid, KY, R, R, 0, rad (a), rad (b), true); g.setColour (c); g.strokePath (p, PathStrokeType (w, PathStrokeType::curved, PathStrokeType::rounded)); };
        arc (0, 1, Colour (0xff33333e), 2); if (v > 0.01f) { arc (0, v, neon.withAlpha (0.25f), 6); arc (0, v, neon, 2); } const Point<float> c (mid, KY); { Path l; l.addLineSegment ({ c.getPointOnCircumference (R * 0.34f, rad (v)), c.getPointOnCircumference (R * 0.72f, rad (v)) }, 2); if (arrowOn) copycow::ArrowKeys::glow (g, l, 3.5f); else { g.setColour (paper); g.fillPath (l); } }
        { const auto a = c.getPointOnCircumference (R + 4, rad (0.75f)), b = c.getPointOnCircumference (R + 7, rad (0.75f)); g.setColour (grey); g.drawLine ({ a, b }, 1.2f); }
        text (g, number(), mid, 368, paper, 18, 1); text (g, "MASTER", mid, 386, grey, 15, 1); g.setColour (Colours::black.withAlpha (0.3f)); for (int y = 3; y < (int) HT - 3; y += 3) g.fillRect (3, y, (int) WD - 6, 1);
    }
    static bool onKnob (Point<float> p) { return p.y > low + 8; }
    void tick() { for (int c = 0; c < 2; ++c) { const float db = Decibels::gainToDecibels (ed.lapseProc.outPeak[(size_t) c].exchange (0), -60.0f); level[c] = jmax (db, level[c] - 1.1f, -60.0f); if (db > held) { held = db; heldFor = 90; } } if (heldFor > 0) --heldFor; else if (held < 0.05f) held = jmax (-60.0f, held - 0.7f); setMouseCursor (onKnob (getMouseXYRelative().toFloat()) ? MouseCursor::UpDownResizeCursor : MouseCursor::PointingHandCursor); const std::array<float, 4> now { level[0], level[1], held, param.getValue() }; if (now != drawn) { drawn = now; repaint (getLocalBounds().reduced (cowui::inner)); } }   // zu laut bleibt stehen, bis man klickt
    void set (float v) { param.setValueNotifyingHost (jlimit (0.0f, 1.0f, v)); ed.say ("MASTER", number() + (number() == "OFF" ? "" : " DB")); repaint(); }
    void mouseDown (const MouseEvent& e) override { turning = onKnob (e.position); if (! turning) { held = -60; return; } start = param.getValue(); param.beginChangeGesture(); }
    void mouseDrag (const MouseEvent& e) override { if (turning) set (start - (float) e.getDistanceFromDragStartY() / (e.mods.isShiftDown() ? 900.0f : 180.0f)); }
    void mouseUp (const MouseEvent&) override { if (turning) param.endChangeGesture(); turning = false; }
    void mouseDoubleClick (const MouseEvent& e) override { if (onKnob (e.position)) { param.beginChangeGesture(); set (param.getDefaultValue()); param.endChangeGesture(); } }
    void mouseWheelMove (const MouseEvent&, const MouseWheelDetails& w) override { param.beginChangeGesture(); set (param.getValue() + w.deltaY * 0.15f); param.endChangeGesture(); }
    void arrow (int d, bool fine) override { set (copycow::ArrowKeys::next (param, d, fine)); }
    RangedAudioParameter* arrowParameter() override { return &param; }
    LapseEditor& ed; RangedAudioParameter& param; float level[2] { -60, -60 }, held = -60, start = 0; std::array<float, 4> drawn {}; int heldFor = 0; bool turning = false;
};

//==============================================================================
#define PIC(n) picture (BinaryData::n##_jpg, BinaryData::n##_jpgSize)
static Rectangle<int> cell (int c, int row) { return Rectangle<float> (148 + 97 * (float) c, row == 0 ? 572.0f : row == 1 ? 614.0f : 657.0f, 89, row ? 38.0f : 36.0f).toNearestInt(); }
LapseEditor::LapseEditor (LapseProcessor& p) : CowEditor (p, 934, "COW-LAPSE", "CONTROLLED BREAKDOWN", { PIC (metall), PIC (holz), PIC (fell), PIC (an) }, { PIC (ms_metall), PIC (ms_holz), PIC (ms_fell), PIC (ms_an) }, "COW-LAPSE"), lapseProc (p)
{
    if (p.cow < 0) { ApplicationProperties a; a.setStorageParameters (prefs()); p.cow = a.getUserSettings()->getIntValue ("cow", 1) ? 1 : 0; }
    auto x = std::make_unique<Stage> (*this); stage = x.get(); stage->layoutKeys(); setScreen (std::move (x), 128); nameBox = std::make_unique<NameBox> (*this); addPress ({ 0, 0, 1, 1 }, "", {}); screen->getParentComponent()->addAndMakeVisible (*nameBox); nameBox->setBounds (428, 38, 300, 42); out = std::make_unique<Out> (*this); place (*out, { 960, 128, 64, 402 }); covers.push_back (out.get());
    auto round = [this] (int k, float kx, float r, float font) { const char* label = kKnobNames[k]; const String id = LP::knobId (k); knobOf.push_back (k); addKnob ({ [label] { return String (label); }, [id] { return id; }, kx, 790, r, 851, font, k, label }); };
    round (Stripes, 84, 34, 21); round (Shift, 168, 30, 21); round (Fade, 248, 30, 21); round (Shuffle, 350, 47, 25); round (Twins, 466, 47, 25); round (Mutate, 582, 47, 25); round (Mix, 690, 34, 21);
    auto slider = [this] (int k, Rectangle<int> b, const String& name, const String& full, Colour c) { const String id = LP::knobId (k); const auto f = b.toFloat(); knobOf.push_back (k); addKnob ({ [full] { return full; }, [id] { return id; }, f.getCentreX(), f.getCentreY(), 18, 0, 0, k < kOwn ? k : -1, full, f, c, name }); };
    slider (DryWet, cell (0, 1), "DRY/WET", "DRY WET", Colours::white); for (int q = 1; q <= kFx; ++q) { slider (amountKnob (q), cell (q + 1, 1), "AMT", String (kFxNames[q]) + " AMOUNT", tint[q]); slider (tweakKnob (q), cell (q + 1, 2), tweakName[q], tweakName[q], tint[q]); }
    button (cell (0, 0), "FX", [this] { toggle ("fx", "EFFECTS"); redraw(); }); for (int q = 0; q <= kFx; ++q) button (cell (q + 1, 0), kFxNames[q], [this, q] { setBrush (q); });
    { button (cell (1, 1).reduced (0, 3), "DICE", [this] { lapseProc.diceEffects(); say ("DICE", "NEW EFFECTS"); }); button (cell (1, 2).reduced (0, 3), "WIPE", [this] { lapseProc.wipe(); say ("WIPE", "ALL EFFECTS OFF"); }); }
    button ({ 802, 754, 72, 72 }, "LOOP", [this] { setLoop (proc.value ("catch") < 0.5f); }); button ({ 898, 764, 52, 52 }, "RANDOM", [this] { proc.randomise(); hit (1); screen->browser = false; }); button ({ 966, 764, 52, 52 }, "BACK", [this] { turn (false); hit (2); });
    finish(); attachLamp (updates, "cow-lapse");
    hood.attach (*screen->getParentComponent(), *badge, pixelFace(), "COW-LAPSE", JucePlugin_VersionString, p.hood, [this] (const String& a, const String& b) { say (a, b); lapseProc.keep(); proc.updateHostDisplay (AudioProcessorListener::ChangeDetails().withNonParameterStateChanged (true)); }); updates.useHood (hood);
}
void LapseEditor::hit (int which) { flash = 6; flashed = which; }
void LapseEditor::turn (bool forward) { const auto what = lapseProc.turn (forward); say (forward ? "REDO" : "UNDO", what.isEmpty() ? String ("NOTHING LEFT") : what); redraw(); }
float LapseEditor::knobStep (int i) const { switch (knobOf[(size_t) i]) { case Stripes: return 1.0f / 30; case Size: return 1.0f / 7; case Tune: return 1.0f / 24; case Chunks: case Holes: return 1.0f / 5; case Stretch: return 1.0f / 4; default: return 0.01f; } }   // was rastet, geht eine Stufe weiter
void LapseEditor::setCow (bool on) { lapseProc.cow = on ? 1 : 0; ApplicationProperties a; a.setStorageParameters (prefs()); a.getUserSettings()->setValue ("cow", on ? 1 : 0); a.saveIfNeeded(); say (on ? "COW" : "WAVEFORM", on ? "BACK ON DUTY" : "COW IS ON A BREAK"); }
void LapseEditor::setLoop (bool on) { const int b = 1 << roundToInt (proc.value ("bars")); proc.setParam ("catch", on ? 1.0f : 0.0f); say (on ? "LOOP" : "LIVE", on ? "KEEPS THE LAST " + String (b) + (b > 1 ? " BARS" : " BAR") : String ("CHOPS WHAT COMES IN")); }
void LapseEditor::setBrush (int q) { brush = q; redraw ({ 140, 560, 890, 56 }); }
void LapseEditor::button (Rectangle<int> r, const String& n, std::function<void()> f) { areas.push_back ({ r, n }); addPress (r, n, std::move (f)); }
String LapseEditor::hoverHint() const
{
    const auto p = screen->getMouseXYRelative(); if (screen->getLocalBounds().contains (p)) return stage->hintAt (p.toFloat()); if (out != nullptr && out->isMouseOver()) return hintFor (Out::onKnob (out->getMouseXYRelative().toFloat()) ? "MASTER" : "METER"); const auto q = p + Point<int> (40, screenY); for (auto& s : specs) if (s.box.isEmpty() ? q.toFloat().getDistanceFrom ({ s.x, s.y }) <= s.r : s.box.contains (q.toFloat())) return hintFor (s.mapName); for (auto& a : areas) if (a.first.contains (q)) return hintFor (a.second); return {};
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
    const int l = lights(); const bool fx = l & 4; if (l & 1) light (g, { 802, 754, 72, 72 }, 1, true, 14); if (flash > 0) light (g, flashed == 1 ? Rectangle<float> (898, 764, 52, 52) : Rectangle<float> (966, 764, 52, 52), 1, true, 11); g.setOpacity (1);
    tag (g, "EFFECTS", 44, 576); tag (g, "CHOPS", 44, 734); tag (g, "PLAY", 800, 734); plateText (g, "LOOP", 838, 851, 25, 1, ink); plateText (g, "RANDOM", 920, 851, 21, 1, ink); plateText (g, "BACK", 994, 851, 21, 1, ink); plateText (g, "AMOUNT", 44, 634, 22, 0, ink); plateText (g, "TWEAK", 44, 677, 22, 0, ink);
    auto key = [&g] (Rectangle<float> r, float alpha) { g.setColour (Colours::black.withAlpha (0.6f * alpha)); g.fillRoundedRectangle (r.translated (0, 2.5f).expanded (1), 6); g.setGradientFill (ColourGradient (Colour (0xff34343c).withAlpha (alpha), 0, r.getY(), Colour (0xff141418).withAlpha (alpha), 0, r.getBottom(), false)); g.fillRoundedRectangle (r, 5); g.setColour (Colours::white.withAlpha (0.2f * alpha)); g.fillRect (r.getX() + 4, r.getY(), r.getWidth() - 8, 1.0f); };
    { const auto r = cell (0, 0).toFloat(); g.setColour (Colour (0xff0b0b0e)); g.fillRoundedRectangle (r, 5); g.setColour (fx ? neon : Colour (0xff4a4a56)); g.drawRoundedRectangle (r.reduced (0.5f), 5, 1.2f); if (fx) { g.setColour (neon.withAlpha (0.35f)); g.fillEllipse (r.getX() + 8, r.getY() + 9, 18, 18); } g.setColour (fx ? neon : Colour (0xff33333c)); g.fillEllipse (r.getX() + 11, r.getY() + 12, 12, 12); text (g, fx ? "FX ON" : "FX OFF", r.getX() + 30, r.getY() + 24, paper, 20); }
    for (int q = 0; q <= kFx; ++q) { const auto r = cell (q + 1, 0).toFloat(); const bool on = q == brush; const float al = fx ? 1.0f : 0.4f; if (on) { g.setColour (tint[q].withAlpha (0.25f * al)); g.fillRoundedRectangle (r.expanded (4), 8); g.setColour (tint[q].withAlpha (al)); g.fillRoundedRectangle (r, 5); } else key (r, al); const float w = 20 + widthOf (pixel (20), kFxNames[q]), x = r.getCentreX() - w / 2; drawIcon (g, q, x, r.getCentreY() - 7, 14, (on ? pit : tint[q]).withAlpha (al)); text (g, kFxNames[q], x + 20, r.getCentreY() + 6, (on ? pit : paper).withAlpha (al), 20); }
    for (int k = 0; k < 2; ++k) { const auto r = cell (1, 1 + k).reduced (0, 3).toFloat(); key (r, 1); text (g, k ? "WIPE" : "DICE", r.getCentreX(), r.getCentreY() + 6, paper, 20, 1); }
}
void LapseEditor::tickPanel() { if (out) out->tick(); if (nameBox && nameBox->shown != proc.presetName + (proc.dirty ? " *" : "")) nameBox->repaint(); }
