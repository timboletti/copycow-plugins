"""Builds the images in Assets/ from the COPYCOW design pack.

  for each look (metall, holz, fell):
    python3 render_device.py layout_mooseq.json a main_<look>_a.png 100 48 <look>
    python3 render_device.py layout_shake.json a shake_<look>_a.png 100 48 <look>
  python3 render_device.py layout_mooseq.json b main_metall_b.png 100 48 metall
  python3 render_device.py layout_shake.json b shake_metall_b.png 100 48 metall
  python3 make_assets.py <design pack folder> <folder with the renders> ../Assets

Needs: pip install pillow cairosvg. Coordinates are those of layout_mooseq.json and layout_shake.json.
Lettering is part of the picture, so only the display font ships with the plugin.
"""
import io, sys
from pathlib import Path
import cairosvg
from PIL import Image, ImageDraw, ImageFilter, ImageFont

pack, renders, out = map(Path, sys.argv[1:4])
S, H = 2, 926
F, R1, R2, KY = 897, 538, 708, 81          # footer, the two rows of plates, knobs below the edge of a plate
INK, LABEL, CREAM = '#111111', '#14110f', '#f6ecd0'
hand = lambda size: ImageFont.truetype(str(pack / 'BILLE-Tim-Regular-clean.ttf'), round(size * S))


def load(name, width):
    im = Image.new('RGBA', (width * S, H * S), '#0c0b0a')
    im.alpha_composite(Image.open(renders / name).convert('RGBA').resize(im.size, Image.LANCZOS))
    return im


def svg(name, width, colour=None):
    text = (pack / name).read_text()
    if colour:
        text = text.replace('#ffffff', colour)
    return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=text.encode(), output_width=round(width * S)))).convert('RGBA')


def label(d, x, y, text, size, anchor='m', colour=LABEL):
    """Centred on the visible letters, not on the line height."""
    f = hand(size)
    l, t, r, b = d.textbbox((0, 0), text, font=f, anchor='ls')
    px = x * S - l - {'m': (r - l) / 2, 'r': r - l, 'l': 0}[anchor]
    d.text((px, y * S - (t + b) / 2), text, font=f, fill=colour, anchor='ls', stroke_width=1, stroke_fill=colour)


def tag(im, x, y, text):
    """The small black sign in the corner of a plate."""
    d, f = ImageDraw.Draw(im), hand(18)
    w = sum(d.textlength(c, font=f) + 3 for c in text) / S + 20
    box = [(x + 10) * S, (y + 5) * S, (x + 10 + w) * S, (y + 28) * S]
    shadow = Image.new('RGBA', im.size, (0, 0, 0, 0))
    ImageDraw.Draw(shadow).rounded_rectangle([v + 4 for v in box], 4, fill=(0, 0, 0, 130))
    im.alpha_composite(shadow.filter(ImageFilter.GaussianBlur(3)))
    top, bottom = (42, 39, 45), (19, 17, 22)
    for i in range(int(box[1]), int(box[3])):
        u = (i - box[1]) / (box[3] - box[1])
        d.line([box[0], i, box[2], i], fill=tuple(round(a + (b - a) * u) for a, b in zip(top, bottom)))
    d.line([box[0] + 3, box[1], box[2] - 3, box[1]], fill=(90, 88, 92))
    px = box[0] + 22
    for c in text:
        d.text((px, (y + 23.3) * S), c, font=f, fill=CREAM, anchor='ls', stroke_width=1, stroke_fill=CREAM)
        px += d.textlength(c, font=f) + 3


def lettering(im):
    im.alpha_composite(svg('titel_mooseq.svg', 4593 * 54 / 1000, INK), (40 * S, 51))
    logo = svg('copycow_kopf_schriftzug_dunkel.svg', 174)
    edge = Image.new('RGBA', logo.size, (255, 255, 255, 0))
    edge.putalpha(logo.getchannel('A').point(lambda v: int(v * .55)))
    im.alpha_composite(edge, (719 * S, 37 * S))
    im.alpha_composite(logo, (718 * S, 36 * S))
    for x, y, text in ((24, R1, 'MELODY'), (364, R1, 'TIMING'), (762, R1, 'LOOP'), (24, R2, 'CHANCE'), (356, R2, 'MOOD'), (762, R2, 'LUCK')):
        tag(im, x, y, text)
    d = ImageDraw.Draw(im)
    label(d, 40, 84, 'FEED THE PATTERN', 27, 'l', INK)
    for x, row, text, size in ((94, R1, 'ARP', 25), (194, R1, 'CLIMB', 22), (292, R1, 'LENGTH', 22), (434, R1, 'RATE', 24), (524, R1, 'GATE', 22), (604, R1, 'SWING', 21), (694, R1, 'SKIP MUTED', 18), (849, R1, 'KEEP', 23),
                               (96, R2, 'WILD', 25), (198, R2, 'MARBLES', 22), (294, R2, 'MEMORY', 21), (424, R2, 'DRUNK', 22), (544, R2, 'STONED', 22), (664, R2, 'SPACED OUT', 22), (821, R2, 'STYLE', 17), (893, R2, 'RANDOM', 18)):
        label(d, x, row + 144, text, size)
    for x, text in ((868, 'MOD'), (88, 'SIZE'), (463, 'LOOKS')):
        label(d, x, F, text, 22, 'r', INK)
    bar = lambda x, w, h: d.rectangle([(x - w) * S, (F - h) * S, (x + w) * S, (F + h) * S], fill=CREAM)
    bar(108, 6, 1.3); bar(140, 6, 1.3); bar(140, 1.3, 6)
    f = ImageFont.truetype(str(pack / 'Heavitas.ttf'), 15 * S)
    for x, text in ((483, '1'), (515, '2'), (547, '3')):
        l, t, r, b = d.textbbox((0, 0), text, font=f, anchor='ls')
        d.text((x * S - (l + r) / 2, F * S - (t + b) / 2), text, font=f, fill=CREAM, anchor='ls')


def disc(size, cx, cy, r, blur, level=255):
    m = Image.new('L', size, 0)
    ImageDraw.Draw(m).ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=level)
    return m.filter(ImageFilter.GaussianBlur(blur * S))


def lit(on, name, cx, cy, radius, half, glow):
    """Lit state of one part, cut out softly, with its red glow on top."""
    im = on.copy()
    im.putalpha(disc(im.size, cx, cy, radius, radius * .16))
    g = Image.new('RGBA', im.size, (255, 40, 20, 0))
    g.putalpha(disc(im.size, cx, cy, glow[0], glow[0] * .45, glow[1]))
    im.alpha_composite(g)
    im.crop([(cx - half) * S, (cy - half) * S, (cx + half) * S, (cy + half) * S]).save(out / name)


for look in ('metall', 'holz', 'fell'):
    base = load(f'main_{look}_a.png', 960)
    lettering(base)
    # The MOD switch: a part of the kit, 56 x 66, turned on its side. Left: closed. Right: open
    box = (867 * S, 869 * S, 933 * S, 925 * S)
    bare = base.crop(box)
    for state in ('down', 'up'):
        lever = Image.open(pack / f'toggle_{state}.png').convert('RGBA').resize((56 * S, 66 * S), Image.LANCZOS).rotate(-90, expand=True)
        shadow = Image.new('RGBA', lever.size, (0, 0, 0, 0))
        shadow.putalpha(lever.getchannel('A').point(lambda v: int(v * .45)).filter(ImageFilter.GaussianBlur(3)))
        part = bare.copy()
        part.alpha_composite(shadow.crop((0, 0, 66 * S - 4, 56 * S - 6)), (4, 6))
        part.alpha_composite(lever)
        if state == 'up':
            part.convert('RGB').save(out / f'mod_open_{look}.png')
        else:
            base.paste(part, box[:2])
    base.convert('RGB').save(out / f'device_{look}.jpg', quality=93, subsampling=0)

on = load('main_metall_b.png', 960)
lit(on, 'skip_on.png', 694, 619, 30, 50, (30, 95))
lit(on, 'keep_on.png', 849, 619, 35, 60, (35, 95))
lit(on, 'random_on.png', 893, 789, 31, 60, (31, 95))
lit(on, 'mood_led.png', 466, 757, 8, 18, (8, 120))

# --- MILK-SHAKE drawer
on = load('shake_metall_b.png', 424)
lit(on, 'shake_led.png', 290, 122, 8, 18, (8, 120))
lit(on, 'shake_random_on.png', 158, 889, 21, 40, (21, 95))
lit(on, 'shake_clear_on.png', 356, 889, 21, 40, (21, 95))
for look in ('metall', 'holz', 'fell'):
    base = load(f'shake_{look}_a.png', 424)
    base.alpha_composite(svg('titel_milkshake.svg', 6501 * 29 / 1000, INK), (26 * S, 14 * S))
    d = ImageDraw.Draw(base)
    label(d, 26, 48, 'SHAKES THE WHOLE COW', 17, 'l', INK)
    label(d, 130, 889, 'RANDOM', 18, 'r', INK)
    label(d, 328, 889, 'CLEAR', 18, 'r', INK)
    for i in range(8):
        y = 105 + 93 * i
        label(d, 306, y + 17, str(i + 1), 19)
        # A fine line: RATE here, DEPTH with its slider there
        d.line([318.5 * S, (y + 12) * S, 318.5 * S, (y + 76) * S], fill=(110, 110, 112), width=2)
        d.line([319.5 * S, (y + 12) * S, 319.5 * S, (y + 76) * S], fill=(225, 225, 226), width=1)
        label(d, 295, y + 73, 'RATE', 12.5)
        label(d, 349, y + 73, 'DEPTH', 12.5)
    base.convert('RGB').save(out / f'shake_{look}.jpg', quality=93, subsampling=0)
