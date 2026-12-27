#!/usr/bin/env python3
"""Writes the plugin title as an SVG path, so the font file itself is not shipped.
   python3 make_title.py Heavitas.ttf "FILTER-FARM" assets/title.svg"""
import sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen
font, text, out = sys.argv[1:4]
f = TTFont(font); gs = f.getGlyphSet(); cmap = f.getBestCmap()
missing = [c for c in text if ord(c) not in cmap]
if missing: sys.exit(f"font has no glyph for {missing}")
kern = {}
if "kern" in f:
    for t in f["kern"].kernTables: kern.update(t.kernTable)
x, prev, pen, box = 0, None, SVGPathPen(gs, ntos=lambda v: f"{v:.1f}"), BoundsPen(gs)
for c in text:
    n = cmap[ord(c)]; x += kern.get((prev, n), 0)
    for p in (pen, box): gs[n].draw(TransformPen(p, (1, 0, 0, -1, x, 0)))
    x += gs[n].width; prev = n
a, b, c, d = box.bounds
open(out, "w").write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{a:.1f} {b:.1f} {c-a:.1f} {d-b:.1f}" width="{c-a:.1f}" height="{d-b:.1f}"><path fill="#f3ead2" d="{pen.getCommands()}"/></svg>')
print("ratio", (c - a) / (d - b))
