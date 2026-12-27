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
S, W, H = 2, 1920, 1628
F = 785                      # middle of the footer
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
    for x, y, text, size in ((112, 655, 'ARP', 25), (232, 655, 'RATE', 25), (352, 655, 'SKIP MUTED', 20), (112, 738, 'CLIMB', 22), (232, 738, 'GATE', 22), (352, 738, 'SWING', 22),
                             (512, 705, 'WILD', 28), (628, 655, 'MARBLES', 22), (628, 738, 'MEMORY', 22), (718, 655, 'DRUNK', 19), (798, 655, 'STONED', 19), (884, 655, 'SPACED OUT', 17), (752, 741, 'KEEP', 22), (852, 741, 'RANDOM', 22)):
        label(d, x, y, text, size)
    label(d, 868, F, 'MOD', 22, 'r', INK)
    label(d, 88, F, 'SIZE', 22, 'r', INK)
    label(d, 463, F, 'LOOKS', 22, 'r', INK)
    bar = lambda x, w, h: d.rectangle([(x - w) * S, (F - h) * S, (x + w) * S, (F + h) * S], fill=CREAM)
    bar(108, 6, 1.3); bar(140, 6, 1.3); bar(140, 1.3, 6)
    f = ImageFont.truetype(str(pack / 'Heavitas.ttf'), 15 * S)
    for x, text in ((483, '1'), (515, '2'), (547, '3')):
        l, t, r, b = d.textbbox((0, 0), text, font=f, anchor='ls')
        d.text((x * S - (l + r) / 2, F * S - (t + b) / 2), text, font=f, fill=CREAM, anchor='ls')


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
    box = (872 * S, (F - 33) * S, 928 * S, (F + 33) * S)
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
lit('skip_on.png', 352, 602, 34, 50, (34, 95))
lit('keep_on.png', 752, 698, 40, 60, (40, 95))
lit('random_on.png', 852, 698, 40, 60, (40, 95))

# The switches need a narrow cut-out so that they don't cover their lettering.
for name, x in (('drunk', 718), ('stoned', 798), ('spaced', 884)):
    lever = on.copy()
    mask = Image.new('L', (W, H), 0)
    ImageDraw.Draw(mask).rounded_rectangle([(x - 34) * S, 557 * S, (x + 34) * S, 645 * S], 12 * S, fill=255)
    lever.putalpha(mask.filter(ImageFilter.GaussianBlur(1.5 * S)))
    lever.crop([(x - 60) * S, 542 * S, (x + 60) * S, 662 * S]).save(out / f'{name}_on.png')

if len(sys.argv) > 4:        # "device": leave the drawer as it is
    sys.exit()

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
