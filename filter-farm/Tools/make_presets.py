#!/usr/bin/env python3
"""Writes the factory presets to Presets/: the 26 originals below, and the others from more_presets.py. Run it, then rebuild the plugin.
Only the names in preset_keep.txt are written. compare_presets.py shows which ones sound alike. Do not shorten preset_names.txt:
the place in that list decides the recipe of a preset."""
import math, os, sys
from xml.sax.saxutils import quoteattr
OUT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Presets")
LP, HP, BP, NT, LD = range(5)
def n(hz): return max(0.0, min(1.0, math.log2(hz / 20.0) / 9.965784))

def pat(cut, res=0.3, drive=0.0, type=LP, prob=1.0, gate=1.0, off=()):
    """Every argument is one value for all steps, or a list that repeats over 16 steps."""
    g = lambda v, i: v[i % len(v)] if isinstance(v, (list, tuple)) else v
    return [dict(on=0 if i + 1 in off else 1, cutoff=n(g(cut, i)), reso=g(res, i), drive=g(drive, i),
                 type=g(type, i), prob=g(prob, i), gate=g(gate, i)) for i in range(16)]
def wave(centre, octaves, cycles=1, phase=0.0, n_=16):
    return [centre * 2 ** (octaves * math.sin(2 * math.pi * (cycles * i / n_ + phase))) for i in range(n_)]

P = []
def add(cat, name, a, b, **params): P.append((cat, name, a, b, params))
STR, TRI, DOT = 0, 1, 2
D1, D2, D4, D8, D16, D32 = range(6)
INST, SMOOTH, GLIDE = range(3)
FWD, REV, PING, RND, DRUNK = range(5)
DRY, SIL, HOLD = range(3)
CLEAN, WARM, ACID, GRIT = range(4)

# ---------------------------------------------------------------- Drums
add("Drums", "Offbeat Opener",
    pat([420, 700, 5200, 900], [.25, .25, .42, .3], [.1, .1, .25, .1]),
    pat([900, 5200, 420, 2600], [.3, .5, .25, .45], [.1, .3, .1, .2], [LP, BP, LP, BP]),
    transition=SMOOTH, glide=35, character=WARM)
add("Drums", "Hat Gate Shuffle",
    pat([6000, 2400, 9000, 3500], .35, .1, [HP, HP, BP, HP], 1, [.5, .3, .8, .3], off=(6, 14)),
    pat([1200, 5000, 2500, 8000], .5, .2, [HP, BP, HP, NT], [1, .7, 1, .8], [.6, .4, .5, .25]),
    swing=62, transition=INST, rest=SIL, release=18, character=CLEAN)
add("Drums", "Tom Machine",
    pat([180, 260, 390, 260, 180, 520, 390, 180], [.72, .6, .7, .6], .35, BP, 1, [.8, .5, .6, .5]),
    pat([320, 180, 640, 240, 950, 320, 480, 180], .8, .5, BP, [1, .8, .9, .7], .5),
    transition=INST, rest=DRY, release=60, character=WARM, mix=85)
add("Drums", "Breathing Loop",
    pat(wave(1400, 1.6, 2, .75), .35, .1), pat(wave(700, 2.2, 4, .75), .5, .25),
    transition=GLIDE, glide=100, envCutoff=25, envSens=8, envRelease=90, character=WARM)
# ---------------------------------------------------------------- Bass
add("Bass", "Silver Box",
    pat([330, 330, 2600, 480, 330, 900, 330, 3400, 330, 660, 2600, 480, 520, 900, 1700, 3600],
        [.74, .74, .9, .76], [.3, .3, .6, .3], LD, 1, [1, .5, 1, .7]),
    pat([700, 330, 1400, 330, 4200, 480, 330, 1400, 700, 330, 2800, 480, 4200, 2400, 1200, 600],
        [.8, .74, .85, .74], [.4, .3, .5, .3], LD, 1, [.6, 1]),
    transition=SMOOTH, glide=30, character=ACID, envCutoff=20, envSens=6, rest=HOLD)
add("Bass", "Rubber Line",
    pat([240, 700, 380, 1100, 240, 520, 1600, 380], [.6, .7], .2, LD),
    pat([1100, 240, 520, 240, 1900, 380, 700, 240], .78, .4, LD),
    transition=GLIDE, glide=70, character=WARM, swing=56, rest=HOLD)
add("Bass", "Triplet Growl",
    pat([260, 900, 1900], [.6, .72, .8], [.5, .6, .75], [LD, LD, BP]),
    pat([1900, 420, 260], .8, .85, [BP, LD, LD]),
    division=D8, feel=TRI, length=12, transition=SMOOTH, glide=50, character=GRIT, output=-2)
add("Bass", "Sub Keeper",
    pat([140, 140, 420, 140, 220, 140, 620, 300], .3, .15, LP),
    pat([300, 140, 900, 220, 140, 420, 1300, 140], .42, .25, LP),
    transition=SMOOTH, glide=60, character=WARM, rest=HOLD, mix=90)
# ---------------------------------------------------------------- Pads
add("Pads", "Slow Tide",
    pat(wave(1100, 1.5), .38, .05), pat(wave(2200, 1.2, 1, .5), [.3, .5], .05, [LP, LP, LP, BP]),
    division=D4, transition=GLIDE, glide=100, character=CLEAN, lfoCutoff=8, lfoDiv=1)
add("Pads", "Glass Choir",
    pat([900, 1350, 1800, 2700, 3600, 2700, 1800, 1350], .68, 0, BP),
    pat([1800, 2700, 1200, 3600, 5400, 2400, 1600, 900], .75, 0, [BP, NT]),
    division=D8, feel=DOT, direction=PING, transition=GLIDE, glide=90, character=CLEAN, mix=75, output=3)
add("Pads", "Fog Lights",
    pat(wave(600, 1.0, 1), .25, .1, [LP, LP, LD, LP]), pat(wave(3200, 1.4, 2), .5, 0, [HP, NT, BP, NT]),
    division=D2, transition=GLIDE, glide=100, lfoMorph=40, lfoDiv=0, morph=40, character=WARM)
add("Pads", "Trance Gate Soft",
    pat([1800, 2600, 1800, 3600], .3, 0, LP, 1, [.55, .55, .35, .7], off=(4, 7, 12, 15)),
    pat([3600, 1800, 5200, 2600], .4, .1, LP, 1, [.4, .7], off=(2, 6, 10, 11)),
    transition=SMOOTH, glide=40, rest=SIL, release=45, character=WARM)
# ---------------------------------------------------------------- Vocals
add("Vocals", "Talking Walls",
    pat([730, 1090, 530, 1840, 660, 1720, 440, 1020], .7, .15, BP),
    pat([570, 840, 390, 1990, 490, 1350, 300, 870], .76, .2, BP),
    division=D8, transition=GLIDE, glide=45, character=WARM, mix=70, output=2)
add("Vocals", "Telephone Hop",
    pat([1500, 1500, 9000, 1500], [.5, .5, .2, .6], [.4, .4, 0, .5], [BP, BP, LP, HP], 1, 1),
    pat([800, 2400, 1500, 9000], .55, .5, [HP, BP, BP, LP]),
    division=D8, transition=INST, character=GRIT)
add("Vocals", "Whisper Chaser",
    pat([4000, 5200, 6500, 5200], .4, 0, [NT, HP, NT, HP], [1, .6, 1, .7]),
    pat([1200, 2600, 5200, 2600], .55, 0, [NT, BP], [1, .7]),
    envMorph=70, envAttack=15, envRelease=350, envSens=12, transition=SMOOTH, glide=80, character=CLEAN, mix=80)
# ---------------------------------------------------------------- Broken
add("Broken", "Three Three Two",
    pat([4200, 420, 420, 3600, 420, 420, 5200, 900], [.5, .3, .3, .5, .3, .3, .55, .4], [.3, .1, .1], [BP, LP, LP, BP, LP, LP, LP, HP], [1, .8, .7, 1, .8, .7, 1, .6], [.7, .5, .4]),
    pat([900, 5200, 420, 420, 4200, 420, 900, 3600], .6, .4, [LP, BP, LP, HP], [1, .9, .6, .8], [.4, .7]),
    transition=INST, rest=DRY, character=WARM)
add("Broken", "Dropped Tape",
    pat([2500, 2500, 700, 2500, 300, 2500, 1500, 120], .4, .35, [LP, LP, BP, LP, LD, LP, NT, LP], [1, 1, .6, 1, .5, .9, .6, .4], [1, .3, .5, 1, .4, .3, 1, .5], off=(11,)),
    pat([300, 1500, 6000, 700], .6, .6, [LD, BP, HP, NT], .7, [.3, .6]),
    transition=INST, swing=58, rest=SIL, release=12, character=GRIT, direction=FWD)
add("Broken", "Ratchet Alley",
    pat([3000, 3000, 3000, 500, 800, 5000, 5000, 500], .55, .3, [BP, BP, BP, LP, LP, HP, HP, LP], [1, 1, 1, .5], [.35, .35, .35, 1]),
    pat([500, 800, 1300, 2100, 3400, 5500, 900, 300], .65, .45, BP, .85, .4),
    division=D32, transition=INST, rest=DRY, release=8, character=WARM)
# ---------------------------------------------------------------- Experimental
add("Experimental", "Drunk Cow",
    pat([200, 340, 560, 950, 1600, 2700, 4500, 7500], .7, .3, [LD, LP, BP, NT]),
    pat([7500, 200, 4500, 340, 2700, 560, 1600, 950], .85, .5, [BP, LD, HP, LP]),
    direction=DRUNK, transition=GLIDE, glide=35, character=ACID, lfoMorph=50, lfoShape=4, lfoDiv=4, morph=30)
add("Experimental", "Metal Shop",
    pat([260, 1900, 300, 2700], [.5, .85, .5, .9], [.8, .9, .7, 1], [LD, BP, LD, NT], 1, [.5, .25, .6, .2]),
    pat([1900, 260, 5400, 180], .9, 1, [BP, LD, HP, LD], [1, .8, .7, 1], .35),
    transition=INST, rest=SIL, release=25, character=GRIT, output=-3)
add("Experimental", "Free Radio",
    pat([300, 5000, 900, 2200, 7000, 500, 1500], .8, .2, [BP, NT, BP, HP, BP]),
    pat([2200, 300, 7000, 900, 500], .88, .4, BP),
    sync=1, freeRate=13.3, length=7, direction=RND, transition=SMOOTH, glide=60, character=ACID, mix=80,
    lfoCutoff=30, lfoSync=0, lfoRate=.21)
add("Experimental", "Seven Against Eight",
    pat([400, 1200, 2400, 700, 3600, 1800, 5200], [.5, .7, .6], .25, [LP, BP, LP, LD, BP, NT, HP]),
    pat([5200, 700, 1800, 400, 2400, 3600, 1200], .7, .4, [HP, LD, BP]),
    length=7, transition=SMOOTH, glide=25, character=WARM, lfoRes=25, lfoDiv=1)
# ---------------------------------------------------------------- Mix
add("Mix", "Slow Air",
    pat(wave(13000, .35, 1), .05, 0), pat(wave(6000, .6, 1), .1, 0),
    division=D4, transition=GLIDE, glide=100, character=CLEAN, mix=60)
add("Mix", "Gentle Pump",
    pat([2600, 7000, 13000, 16000], .08, 0), pat([1200, 3500, 9000, 14000], .15, .05),
    transition=GLIDE, glide=100, character=CLEAN, mix=70)
add("Mix", "Build And Release",
    pat(18000, .1, 0), pat([90 * 2 ** (i * .36) for i in range(16)], .5, .1, HP),
    division=D4, transition=GLIDE, glide=100, character=CLEAN)
add("Mix", "Side Street",
    pat([16000, 16000, 9000, 16000, 16000, 6000, 16000, 12000], .15, .05, LP, [1, 1, .8, 1, 1, .7, 1, .6]),
    pat([60, 120, 60, 250], .15, 0, HP),
    transition=SMOOTH, glide=80, character=WARM, mix=75)

os.makedirs(OUT, exist_ok=True)
for f in os.listdir(OUT):
    if f.endswith(".filterfarm"): os.remove(os.path.join(OUT, f))
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import more_presets
keep = {n for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)), "preset_keep.txt"), encoding="utf-8") for n in line.strip().split(": ", 1)[1].split(", ")}
for cat, name, a, b, params, mods in [(*p, []) for p in P] + list(more_presets.build()):
    if name not in keep: continue
    x = [f'<?xml version="1.0" encoding="UTF-8"?>\n<FILTERFARM version="1" name={quoteattr(name)} category={quoteattr(cat)}>']
    x.append("  <PARAMS " + " ".join(f'{k}="{v}"' for k, v in params.items()) + "/>")
    if mods:
        x.append("  <MILKSHAKE>")
        for m in mods + [dict(shape="SINE", target="CUTOFF", sync=1, rate=.5333, depth=0)] * (8 - len(mods)): x.append("    <MOD " + " ".join(f'{k}="{v}"' for k, v in m.items()) + "/>")
        x.append("  </MILKSHAKE>")
    for pid, p in (("A", a), ("B", b)):
        x.append(f'  <PATTERN id="{pid}">')
        x += ["    <STEP " + " ".join(f'{k}="{round(v, 4)}"' for k, v in s.items()) + "/>" for s in p]
        x.append("  </PATTERN>")
    x.append(f'  <EDITOR seed="{len(name) * 37 + ord(name[0])}"/>\n</FILTERFARM>\n')
    open(os.path.join(OUT, name + ".filterfarm"), "w").write("\n".join(x))
assert sorted(f[:-11] for f in os.listdir(OUT)) == sorted(keep), "a name in preset_keep.txt does not exist"
print(len(keep), "presets")
