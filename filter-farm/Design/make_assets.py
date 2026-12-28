#!/usr/bin/env python3
"""Turns the renders into the pictures the plugin uses. Render both layouts, states a and b, in three looks:
   python3 render_device.py layout.json a out/layout_a_metall.png 100 40 metall      (a: buttons and LEDs dark, levers up)
   python3 render_device.py layout.json b out/layout_b_metall.png 100 40 metall      (b: lit, levers down)
   ... the same with holz and fell. There, b holds only the area "cropb"; the rest is taken from metal. Without "cropb" no b is needed for them.
   python3 make_assets.py layout.json out/layout device states
   python3 make_assets.py drawer.json out/drawer drawer drawer_states"""
import json, os, sys
import numpy as np
from PIL import Image
here = os.path.dirname(os.path.abspath(__file__))
L = json.load(open(os.path.join(here, sys.argv[1])))
src, name, states = sys.argv[2:5]
LOOKS = (("metall", "", (16, 26, 8, 255)), ("holz", "_wood", (30, 18, 9, 255)), ("fell", "_fur", (20, 18, 16, 255)))
pic = {(z, k): Image.open(f"{src}_{z}_{k}.png").convert("RGBA") for z in "ab" for k, _, _ in LOOKS if z == "a" or k == "metall" or "cropb" in L}
a = pic["a", "metall"]; s = a.width / L["w"]
for k, suffix, back in LOOKS:
    base = Image.new("RGBA", a.size, back); base.alpha_composite(pic["a", k])
    base.convert("RGB").save(os.path.join(here, "assets", name + suffix + ".jpg"), quality=91, subsampling=0)
# Feathered cut-outs of state b
yy, xx = np.mgrid[0:a.height, 0:a.width].astype(np.float32) / s
alpha = np.zeros((a.height, a.width), np.float32)
def disc(x, y, r, feather):
    x0, x1, y0, y1 = (int(max(0, v * s)) for v in (x - r, x + r, y - r, y + r))
    d = np.hypot(xx[y0:y1, x0:x1] - x, yy[y0:y1, x0:x1] - y)
    alpha[y0:y1, x0:x1] = np.maximum(alpha[y0:y1, x0:x1], np.clip((r - d) / feather, 0, 1))
for x, y, r in L["buttons"]: disc(x, y, r * 1.3, 4)
for x, y, k in L.get("toggles", []): disc(x, y, 36, 4)
for x, y, r in L["leds"]: disc(x, y, r * 1.8, 3)
def cut(img, name):
    out = np.array(img); out[..., 3] = (alpha * 255).astype(np.uint8); out[alpha == 0] = 0
    Image.fromarray(out).save(os.path.join(here, "assets", name))
x, y, w, h = L.get("cropb", (0, 0, 0, 0)); box = tuple(int(v * s) for v in (x, y, x + w, y + h))
for k, suffix, _ in LOOKS:
    lit = pic["b", "metall"].copy()
    if k != "metall" and "cropb" in L: lit.paste(pic["b", k].crop(box), box[:2])
    cut(lit, states + suffix + ".png")
