"""Builds the images in Assets/ from the COPYCOW design pack.

  for each look (metall, holz, fell):
    python3 render_device.py layout_mooseq.json a full_<look>_a.png 100 48 <look>
    python3 render_device.py layout_shake.json a shake_<look>_a.png 100 48 <look>
  python3 render_device.py layout_mooseq.json b full_metall_b.png 100 48 metall
  python3 render_device.py layout_shake.json b shake_metall_b.png 100 48 metall
  python3 make_assets.py <design pack folder> <folder with the renders> ../Assets

Needs: pip install pillow cairosvg. Coordinates are those of layout_mooseq.json.
Lettering is part of the picture, so only the display font ships with the plugin.
"""
import io, sys
from pathlib import Path
import cairosvg
from PIL import Image, ImageDraw, ImageFilter, ImageFont

pack, renders, out = map(Path, sys.argv[1:4])
S, W, H = 2, 1920, 1300
INK, LABEL, CREAM = '#111111', '#14110f', '#f6ecd0'
load = lambda name: Image.open(renders / name).convert('RGBA').resize((W, H), Image.LANCZOS)
hand = lambda size: ImageFont.truetype(str(pack / 'BILLE-Tim-Regular-clean.ttf'), size * S)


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


def lettering(im):
    im.alpha_composite(svg('titel_mooseq.svg', 4593 * 54 / 1000, INK), (40 * S, 51))
    logo = svg('copycow_kopf_schriftzug_dunkel.svg', 174)
    edge = Image.new('RGBA', logo.size, (255, 255, 255, 0))
    edge.putalpha(logo.getchannel('A').point(lambda v: int(v * .55)))
    im.alpha_composite(edge, (719 * S, 37 * S))
    im.alpha_composite(logo, (718 * S, 36 * S))
    d = ImageDraw.Draw(im)
    label(d, 40, 84, 'FEED THE PATTERN', 27, 'l', INK)
    for x, text, size in ((82, 'ARP', 25), (180, 'RATE', 22), (278, 'GATE', 25), (372, 'SWING', 22), (460, 'MARBLE', 22),
                          (566, 'WILD', 28), (676, 'MEMORY', 25), (780, 'KEEP', 25), (875, 'RANDOM', 22)):
        label(d, x, 553, text, size)
    label(d, 460, 430, 'FIX', 22)
    label(d, 230, 417, 'SKIP MUTED', 22, 'r')
    label(d, 868, 621, 'MOD', 22, 'r', INK)
    label(d, 88, 621, 'SIZE', 22, 'r', INK)
    label(d, 463, 621, 'LOOKS', 22, 'r', INK)
    bar = lambda x, w, h: d.rectangle([(x - w) * S, (621 - h) * S, (x + w) * S, (621 + h) * S], fill=CREAM)
    bar(108, 6, 1.3); bar(140, 6, 1.3); bar(140, 1.3, 6)
    f = ImageFont.truetype(str(pack / 'Heavitas.ttf'), 15 * S)
    for x, text in ((483, '1'), (515, '2'), (547, '3')):
        l, t, r, b = d.textbbox((0, 0), text, font=f, anchor='ls')
        d.text((x * S - (l + r) / 2, 621 * S - (t + b) / 2), text, font=f, fill=CREAM, anchor='ls')


def disc(cx, cy, r, blur, level=255):
    m = Image.new('L', (W, H), 0)
    ImageDraw.Draw(m).ellipse([(cx - r) * S, (cy - r) * S, (cx + r) * S, (cy + r) * S], fill=level)
    return m.filter(ImageFilter.GaussianBlur(blur * S))


def lit(name, cx, cy, radius, half, glow):
    """Lit state of one part, cut out softly, with its red glow on top."""
    im = on.copy()
    im.putalpha(disc(cx, cy, radius, radius * .16))
    g = Image.new('RGBA', (W, H), (255, 40, 20, 0))
    g.putalpha(disc(cx, cy, glow[0], glow[0] * .45, glow[1]))
    im.alpha_composite(g)
    im.crop([(cx - half) * S, (cy - half) * S, (cx + half) * S, (cy + half) * S]).save(out / name)


for look in ('metall', 'holz', 'fell'):
    base = Image.new('RGBA', (W, H), '#0c0b0a')
    base.alpha_composite(load(f'full_{look}_a.png'))
    lettering(base)
    # The MOD switch: a part of the kit, 56 x 66, with a soft shadow. Up: closed
    box = (872 * S, 588 * S, 928 * S, 654 * S)
    bare = base.crop(box)
    for state, target in (('toggle_down', bare), ('toggle_up', None)):
        lever = Image.open(pack / f'{state}.png').convert('RGBA').resize((56 * S, 66 * S), Image.LANCZOS)
        shadow = Image.new('RGBA', lever.size, (0, 0, 0, 0))
        shadow.putalpha(lever.getchannel('A').point(lambda v: int(v * .45)).filter(ImageFilter.GaussianBlur(3)))
        part = target if target is not None else base.crop(box)
        part.alpha_composite(shadow.crop((0, 0, 56 * S - 4, 66 * S - 6)), (4, 6))
        part.alpha_composite(lever)
        if target is not None:
            part.convert('RGB').save(out / f'mod_open_{look}.png')
        else:
            base.paste(part, box[:2])
    base.convert('RGB').save(out / f'device_{look}.jpg', quality=93, subsampling=0)

on = load('full_metall_b.png')
for i in range(8):
    lit(f'led{i}.png', 640 + 36 * i, 418, 15, 40, (15, 120))
lit('keep_on.png', 780, 487, 54, 110, (52, 95))
lit('random_on.png', 884, 487, 54, 110, (52, 95))
lit('skip_on.png', 262, 417, 24, 40, (24, 95))

# The switch needs a narrow cut-out so that it doesn't cover its lettering.
lever = on.copy()
mask = Image.new('L', (W, H), 0)
ImageDraw.Draw(mask).rounded_rectangle([426 * S, 442 * S, 495 * S, 542 * S], 12 * S, fill=255)
lever.putalpha(mask.filter(ImageFilter.GaussianBlur(1.5 * S)))
lever.crop([380 * S, 407 * S, 540 * S, 567 * S]).save(out / 'marble_on.png')

# --- MILK-SHAKE drawer
H = 752
on = load('shake_metall_b.png')
for i in range(8):
    lit(f'shake_led{i}.png', 124 + 102 * i, 280, 9, 24, (9, 120))
lit('shake_random_on.png', 786, 34, 24, 40, (24, 95))
lit('shake_clear_on.png', 896, 34, 24, 40, (24, 95))
for look in ('metall', 'holz', 'fell'):
    base = Image.new('RGBA', (W, H), '#0c0b0a')
    base.alpha_composite(load(f'shake_{look}_a.png'))
    base.alpha_composite(svg('titel_milkshake.svg', 6501 * 29 / 1000, INK), (40 * S, 12 * S))
    d = ImageDraw.Draw(base)
    label(d, 40, 43, 'SHAKES THE WHOLE COW', 17, 'l', INK)
    label(d, 760, 34, 'RANDOM', 18, 'r', INK)
    label(d, 870, 34, 'CLEAR', 18, 'r', INK)
    for i in range(8):
        label(d, 155 + 102 * i - 22.5, 338, 'RATE', 12)
        label(d, 155 + 102 * i + 18.5, 338, 'DEPTH', 12)
    base.convert('RGB').save(out / f'shake_{look}.jpg', quality=93, subsampling=0)
