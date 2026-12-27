"""Recipes for the presets listed in preset_names.txt. Every name is its own seed, so the result is always the same.
Each category has several recipes; the names take turns, and some names ask for something special (see SPECIAL)."""
import json, math, os, random
HERE = os.path.dirname(os.path.abspath(__file__))
LP, HP, BP, NT, LD = range(5)
STR, TRI, DOT = 0, 1, 2
D1, D2, D4, D8, D16, D32 = range(6)
INST, SMOOTH, GLIDE = range(3)
FWD, REV, PING, RND, DRUNK = range(5)
DRY, SIL, HOLD = range(3)
CLEAN, WARM, ACID, GRIT = range(4)
NOTES = ["8 BARS","4 BARS","2 BARS","1/1","1/2D","1/2","1/4D","1/2T","1/4","1/8D","1/4T","1/8","1/8T","1/16","1/16T","1/32"]
clamp = lambda v, a=0.0, b=1.0: max(a, min(b, v))
norm = lambda hz: clamp(math.log2(hz / 20.0) / 9.965784)

def S(hz, res=.3, drv=.05, type=LP, gate=1.0, prob=1.0, on=1):
    return dict(on=on, cutoff=norm(clamp(hz, 45, 19000)), reso=clamp(res, 0, .93), drive=clamp(drv), type=type, prob=clamp(prob), gate=clamp(gate, .05))
def mod(shape, target, rate, depth, **extra):
    """rate: a note name (in time) or a number in Hz (free)."""
    sync = isinstance(rate, str)
    return dict(shape=shape, target=target, sync=int(sync), rate=round(NOTES.index(rate) / 15 if sync else clamp(math.log(rate / .02) / math.log(2000)), 4), depth=depth, **extra)
def euclid(hits, n, rot=0): return [((i + rot) * hits) % n < hits for i in range(n)]
def lift(p, octs, res=0, drv=0, types=None):
    out = []
    for i, s in enumerate(p):
        t = dict(s); t["cutoff"] = clamp(s["cutoff"] + octs / 9.965784, .12, .985); t["reso"] = clamp(s["reso"] + res, 0, .92); t["drive"] = clamp(s["drive"] + drv)
        if types: t["type"] = types[i % len(types)]
        out.append(t)
    return out
def rot(p, n): return p[n:] + p[:n]
def phrase(r, motif, spread=.35, turn=1.0):
    """Four quarters: motif, light variation, motif, turnaround. Works with motifs of 4 or 8 steps."""
    n = len(motif); reps = 16 // n; out = []
    for q in range(reps):
        for i, s in enumerate(motif):
            t = dict(s)
            if q % 2 and r.random() < .5: t["cutoff"] = clamp(t["cutoff"] + r.uniform(-spread, spread) / 9.97, .1, .98)
            if q == reps - 1 and i >= n - 2: t["cutoff"] = clamp(t["cutoff"] + r.choice([-1, 1]) * turn * r.uniform(.4, 1.2) / 9.97, .12, .97)
            out.append(t)
    return out
def wave(r, centre, octs, cycles, res, drv=.03, types=(LP,), phase=None, shape="sin", second=0):
    ph = r.random() if phase is None else phase; out = []
    for i in range(16):
        x = (cycles * i / 16 + ph) % 1
        y = math.sin(2 * math.pi * x) if shape == "sin" else 1 - 4 * abs(x - .5) if shape == "tri" else 2 * x - 1
        y += second * math.sin(4 * math.pi * x + 1)
        out.append(S(centre * 2 ** (octs * y), res + .08 * y, drv, types[i % len(types)]))
    return out

# ------------------------------------------------------------------ recipes: (pattern A, pattern B, parameters, modulators)
def drums(r, k):
    if k == 0:      # accents on a euclidean rhythm, dark in between
        n = r.choice([8, 16]); h = euclid(r.choice([3, 5] if n == 8 else [5, 7, 9]), n, r.randrange(n)); hi, lo = r.uniform(3200, 8500), r.uniform(240, 700); ty = r.choice([LP, LP, BP])
        a = [S(hi * r.uniform(.8, 1.2), .42, .2, ty, r.uniform(.6, 1)) if h[i % n] else S(lo * r.uniform(.8, 1.3), .25, .08) for i in range(16)]
        return a, rot(lift(a, -.5, .15, .15), r.choice([1, 2, 3])), dict(transition=r.choice([INST, SMOOTH]), glide=r.randrange(15, 45), character=WARM), []
    if k == 1:      # hats: highpass and bandpass gate
        a = phrase(r, [S(r.uniform(2200, 9500), r.uniform(.2, .45), .1, r.choice([HP, HP, BP]), r.choice([.3, .45, .6, .9]), on=int(r.random() > .12 or i == 0)) for i in range(8)])
        return a, lift(a, r.uniform(-1.6, -.6), .15, .1, [HP, BP, HP, NT]), dict(transition=INST, rest=SIL, release=r.randrange(10, 35), swing=r.choice([50, 54, 58, 62, 66]), character=r.choice([CLEAN, WARM])), []
    if k == 2:      # tuned toms: ringing bandpass
        base = r.uniform(130, 230); sc = [1, 1.19, 1.5, 1.78, 2, 2.67, 3]
        a = phrase(r, [S(base * r.choice(sc), r.uniform(.6, .76), .3, BP, r.choice([.4, .55, .8])) for _ in range(8)], .1)
        return a, lift(rot(a, 3), 1, .08, .1), dict(transition=INST, rest=DRY, release=r.randrange(35, 90), character=WARM, mix=r.choice([70, 80, 90])), []
    if k == 3:      # pumping lowpass, rises after every beat
        lo = r.uniform(220, 600); a = [S(lo * 2 ** ((i % 4) * r.uniform(.9, 1.35)), .3, .12) for i in range(16)]
        return a, lift([S(lo * 2 ** (((i % 8) / 7) * 4.2), .4, .15, LD if i % 8 < 2 else LP) for i in range(16)], 0), dict(transition=r.choice([SMOOTH, GLIDE]), glide=r.randrange(40, 100), character=r.choice([WARM, GRIT]), output=-1), []
    if k == 4:      # crunchy break: drive and ladder
        a = phrase(r, [S(r.choice([500, 900, 1800, 3500, 7000]) * r.uniform(.8, 1.2), r.uniform(.25, .5), r.uniform(.35, .75), r.choice([LD, LP, BP]), r.choice([.5, .75, 1]), r.choice([1, 1, .8])) for _ in range(8)])
        return a, lift(a, .6, .15, .2, [LP, HP, LD, BP]), dict(transition=SMOOTH, glide=r.randrange(10, 35), character=GRIT, output=-2, swing=r.choice([50, 55, 60])), []
    a = phrase(r, [S(r.uniform(700, 2600), .35, .1, r.choice([LP, BP])) for _ in range(4)], .8)   # opens with every hit
    return a, lift(a, 1, .1, .1), dict(transition=SMOOTH, glide=30, character=WARM), [mod("HIT", "CUTOFF", r.choice(["1/8", "1/16", "1/4"]), round(r.uniform(.15, .35), 2)), mod("DICE", "RESONANCE", "1/4", round(r.uniform(.1, .3), 2))]

def bass(r, k):
    root = r.uniform(170, 330)
    if k == 0:      # rubbery ladder line
        a = phrase(r, [S(root * 2 ** r.choice([0, 0, .6, 1, 1.6, 2.2]), r.uniform(.5, .72), .22, LD) for _ in range(8)])
        return a, lift(a, .8, .1, .15), dict(transition=GLIDE, glide=r.randrange(45, 85), character=WARM, rest=HOLD, swing=r.choice([50, 54, 57])), []
    if k == 1:      # sub stays, the top moves
        a = [S(140 if i % 4 != r.choice([2, 3]) else r.uniform(380, 900), .28, .15) for i in range(16)]
        return a, lift(a, 1.1, .12, .1), dict(transition=SMOOTH, glide=r.randrange(40, 75), character=WARM, rest=HOLD, mix=r.choice([85, 90, 100])), []
    if k == 2:      # growl in triplets
        a = phrase(r, [S(root * 2 ** (o + r.uniform(-.2, .2)), .6 + .08 * o, .45, t) for o, t in ((0, LD), (1.6, LD), (2.7, BP), (.8, LD))])
        return a, lift(rot(a, 1), .4, .1, .25), dict(division=D8, feel=TRI, length=12, transition=SMOOTH, glide=r.randrange(30, 60), character=GRIT, output=-3), []
    if k == 3:      # wobble: free or synced sine on the cutoff
        a = [S(root * 1.6 * 2 ** (.4 * math.sin(i)), .45, .25, LD) for i in range(16)]
        return a, lift(a, .7, .15, .2), dict(division=D4, transition=GLIDE, glide=100, character=r.choice([WARM, ACID]), rest=HOLD), [mod(r.choice(["SINE", "TRIANGLE", "SAW DOWN"]), "CUTOFF", r.choice(["1/4", "1/8", "1/8T", "1/4T", "1/8D"]), round(r.uniform(.15, .3), 2)), mod("RANDOM", "NEXT RATE" if False else "DRIVE", "1/2", .15)]
    if k == 4:      # plucks: short gates on a closed filter
        a = phrase(r, [S(root * r.choice([2, 3, 4.5, 7]), .4, .3, LD, r.choice([.25, .4, .6])) for _ in range(4)], .7)
        return a, lift(a, -.6, .2, .1), dict(transition=INST, rest=HOLD, glide=20, character=r.choice([WARM, ACID])), [mod("HIT", "CUTOFF", r.choice(["1/8", "1/16"]), round(r.uniform(.12, .28), 2))]
    a = wave(r, root * 2.2, 1.3, r.choice([1, 2]), .45, .3, (LD,), shape="tri")     # slow digestion
    return a, lift(rot(a, 8), .3, .15, .15), dict(division=r.choice([D8, D4]), transition=GLIDE, glide=100, character=WARM, rest=HOLD), []

def pads(r, k):
    c = r.uniform(700, 2600)
    if k == 0:      # one slow breath
        a = wave(r, c, r.uniform(.9, 1.7), 1, r.uniform(.2, .42), second=.25)
        return a, wave(r, c * 1.6, 1.1, 2, .4, types=(LP, LP, BP, LP)), dict(division=r.choice([D4, D2]), transition=GLIDE, glide=100, character=r.choice([CLEAN, WARM])), []
    if k == 1:      # singing bandpass chord
        a = [S(c * m, r.uniform(.5, .7), .02, BP) for m in r.sample([.5, .67, .75, 1, 1.12, 1.33, 1.5, 2], 8)] * 2
        return a, lift(rot(a, 3), .8, .05, 0, [BP, NT, BP, LP]), dict(division=D8, feel=r.choice([STR, DOT]), direction=r.choice([PING, FWD, REV]), transition=GLIDE, glide=r.randrange(75, 100), character=CLEAN, mix=r.choice([65, 75, 85]), output=3), []
    if k == 2:      # notches wander through
        a = wave(r, c * 1.3, 1.8, r.choice([1, 2, 3]), .3, types=(NT, NT, LP, NT))
        return a, wave(r, c * 2, 1.4, 1, .45, types=(HP, NT)), dict(division=D4, transition=GLIDE, glide=100, character=CLEAN), [mod("WANDER", "MORPH", r.choice(["2 BARS", "4 BARS", "1/1"]), round(r.uniform(.2, .45), 2))]
    if k == 3:      # soft gate
        off = set(r.sample(range(1, 16), 4)); a = [S(c * r.choice([1, 1.3, 1.7, 2.4]), .28, 0, LP, r.choice([.4, .55, .7, .9]), on=int(i not in off)) for i in range(16)]
        return a, lift(rot(a, 2), .6, .08), dict(transition=SMOOTH, glide=40, rest=SIL, release=r.randrange(35, 120), character=WARM, swing=r.choice([50, 50, 54])), []
    if k == 4:      # weather: random drift on cutoff and resonance
        a = wave(r, c, .5, 1, .25)
        return a, lift(a, 1.2, .2, 0, [LP, BP]), dict(division=D2, transition=GLIDE, glide=100, character=CLEAN), [mod("WANDER", "CUTOFF", r.choice(["1/1", "2 BARS", .15, .3]), round(r.uniform(.15, .32), 2)), mod("WANDER", "RESONANCE", r.choice(["1/2", "2 BARS"]), round(r.uniform(.15, .3), 2)), mod("SINE", "MIX", "4 BARS", -.15)]
    a = [S(c * 2 ** (1.6 * abs(math.sin(math.pi * i / r.choice([5, 7, 8])))), .33, .04, LP if i % 5 else BP) for i in range(16)]     # overlapping arcs
    return a, lift(rot(a, 5), .5, .1), dict(division=D8, direction=r.choice([PING, FWD]), transition=GLIDE, glide=95, character=r.choice([CLEAN, WARM])), []

VOWELS = [(730, 1090), (530, 1840), (390, 1990), (570, 840), (300, 870), (660, 1720), (490, 1350), (440, 1020)]
def vocals(r, k):
    if k == 0:      # vowels
        v = r.sample(VOWELS, 4); f = r.uniform(.85, 1.25); a = [S(v[(i // 2) % 4][i % 2] * f, r.uniform(.62, .76), .15, BP) for i in range(16)]
        return a, lift(rot(a, 3), .25, .05, .1), dict(division=r.choice([D8, D16]), transition=GLIDE, glide=r.randrange(35, 70), character=WARM, mix=r.choice([60, 70, 80]), output=2), []
    if k == 1:      # telephone and full range take turns
        a = phrase(r, [S(1500 * r.uniform(.7, 1.4), .5, .4, BP) if r.random() < .6 else S(r.uniform(7000, 13000), .15, 0, LP) for _ in range(4)], .2, .3)
        return a, lift(a, -.4, .1, .3, [BP, HP, BP, BP]), dict(division=r.choice([D8, D4]), transition=INST, character=GRIT, output=-1), []
    if k == 2:      # airy notches and highpass
        a = phrase(r, [S(r.uniform(2500, 7000), .35, 0, r.choice([NT, HP, NT]), 1, r.choice([1, 1, .7])) for _ in range(8)], .5)
        return a, lift(a, -1, .15, 0, [NT, BP]), dict(transition=SMOOTH, glide=r.randrange(50, 90), character=CLEAN, mix=r.choice([70, 80, 90])), [mod("FOLLOW", "MORPH", r.choice([1.5, 3.0, 5.0]), round(r.uniform(.35, .7), 2))]
    if k == 3:      # stutter gate
        a = phrase(r, [S(r.uniform(3500, 9000), .2, .05, LP, r.choice([.2, .35, .5]), 1, int(i == 0 or r.random() > .25)) for i in range(8)], .3)
        return a, lift(a, -1.3, .3, .2, [BP, LP]), dict(division=r.choice([D16, D16, D32]), transition=INST, rest=SIL, release=r.randrange(6, 25), character=CLEAN, mix=r.choice([80, 90, 100])), []
    if k == 4:      # robot: ringing filter, stepped
        b = r.uniform(280, 520); a = [S(b * r.choice([1, 1.5, 2, 3, 4]), .78, .35, r.choice([BP, BP, LD])) for _ in range(8)] * 2
        return a, lift(a, .58, .05, .2, [BP, NT]), dict(transition=INST, character=ACID, mix=r.choice([50, 60, 70]), output=1), [mod("SQUARE", "RESONANCE", r.choice(["1/8", "1/4", "1/16"]), .12)]
    a = wave(r, 1700, 1.0, 2, .4, .08, (LP, LP, BP, LP))            # gentle opening behind the voice
    return a, wave(r, 2600, 1.2, 3, .5, .05, (BP, NT)), dict(division=D8, transition=GLIDE, glide=100, character=WARM, mix=r.choice([55, 70])), [mod("FOLLOW", "CUTOFF", 4.0, round(r.uniform(.15, .3), 2))]

def broken(r, k):
    if k == 0:      # 3 3 2 and relatives
        g = r.choice([[3, 3, 2], [3, 2, 3], [2, 3, 3], [3, 3, 3, 3, 4], [5, 5, 6]]); hits = set(); p = 0
        while p < 16:
            for x in g:
                if p < 16: hits.add(p)
                p += x
        a = [S(r.uniform(3000, 7000), .5, .3, r.choice([BP, LP, HP]), .7) if i in hits else S(r.uniform(300, 700), .3, .1, LP, .5, r.choice([1, .8, .7])) for i in range(16)]
        return a, lift(rot(a, 2), -.4, .2, .2), dict(transition=INST, rest=DRY, character=WARM), []
    if k == 1:      # everything may fail
        a = [S(r.choice([200, 450, 900, 2200, 5200, 9000]), r.uniform(.3, .65), r.uniform(.2, .7), r.randrange(5), r.choice([.25, .4, .7, 1]), r.choice([1, .85, .6, .45]), int(i % 4 == 0 or r.random() > .15)) for i in range(16)]
        return a, lift(rot(a, 5), .5, .15, .1), dict(transition=INST, rest=r.choice([DRY, SIL]), release=r.randrange(5, 25), swing=r.choice([50, 56, 60, 64]), character=GRIT, output=-1), []
    if k == 2:      # ratchets
        a = []; 
        while len(a) < 16:
            n = r.choice([2, 3, 4]); s = S(r.uniform(400, 6500), .5, .3, r.choice([BP, HP, LP]), .35, r.choice([1, 1, .7])); a += [dict(s) for _ in range(n)]
        a = a[:16]; return a, lift(a, .8, .15, .2), dict(division=D32, transition=INST, rest=DRY, release=r.randrange(5, 14), character=WARM), []
    if k == 3:      # stumbling direction
        a = phrase(r, [S(r.uniform(350, 5000), .45, .3, r.choice([LP, LD, BP])) for _ in range(8)], 1)
        return a, lift(a, -.5, .25, .2, [NT, BP, LD]), dict(direction=r.choice([DRUNK, RND, PING]), transition=r.choice([INST, SMOOTH]), glide=20, swing=r.choice([50, 58, 66]), character=r.choice([WARM, GRIT])), []
    a = phrase(r, [S(r.uniform(500, 7000), .4, .25, r.choice([LP, HP, BP]), r.choice([.3, .6, 1])) for _ in range(8)], .8)      # dice on every hit
    return a, lift(a, .3, .2, .2, [NT, LP, LD]), dict(transition=INST, rest=r.choice([DRY, SIL]), release=15, character=r.choice([WARM, GRIT]), output=-1), [mod("DICE", "CUTOFF", "1/4", round(r.uniform(.15, .4), 2)), mod("DICE", "DRIVE", "1/4", round(r.uniform(.15, .35), 2))]

def experimental(r, k):
    if k == 0:      # two cycles of odd length against each other
        n1, n2 = r.choice([(5, 3), (7, 4), (6, 5), (3, 7), (5, 7)]); c = [r.uniform(120, 9000) for _ in range(n1)]; t = [r.randrange(5) for _ in range(n2)]
        a = [S(c[i % n1], .3 + .5 * (i % n2) / n2, .1 + .4 * (i % n1 == 0), t[i % n2], .4 if i % n2 == 0 else 1, r.choice([1, 1, .7])) for i in range(16)]
        return a, lift(rot(a, n2), .7, .1, .15), dict(transition=r.choice([SMOOTH, GLIDE]), glide=r.randrange(20, 80), character=r.choice([ACID, WARM, GRIT]), output=-1), []
    if k == 1:      # free-running resonators
        a = [S(r.uniform(250, 6000), r.uniform(.7, .86), .2, r.choice([BP, BP, NT, HP])) for _ in range(16)]
        return a, lift(a, -.7, .04, .2, [BP, LD]), dict(sync=1, freeRate=round(r.uniform(3, 22), 1), length=r.choice([5, 7, 9, 11]), direction=r.choice([RND, DRUNK]), transition=SMOOTH, glide=r.randrange(40, 90), character=ACID, mix=r.choice([65, 75, 85])), [mod("WANDER", "CUTOFF", round(r.uniform(.1, .6), 2), round(r.uniform(.15, .35), 2))]
    if k == 2:      # audio-rate shimmer: very fast modulation
        a = wave(r, r.uniform(500, 1800), 1.6, r.choice([1, 2, 3]), .5, .2, (LD, BP, LP, NT), shape="saw")
        return a, lift(rot(a, 6), .6, .2, .2), dict(transition=GLIDE, glide=60, character=r.choice([WARM, GRIT]), output=-1), [mod(r.choice(["SINE", "TRIANGLE"]), "CUTOFF", round(r.uniform(12, 36), 1), round(r.uniform(.1, .25), 2)), mod("WANDER", "NEXT RATE", "1/2", .5), mod("SAW DOWN", "RESONANCE", "1/8", .2)]
    if k == 3:      # chain: one modulator drives the next
        a = [S(r.uniform(200, 5000), r.uniform(.4, .75), r.uniform(0, .5), r.randrange(5)) for _ in range(16)]
        return a, lift(a, .5, .1, .2, [NT, HP, BP]), dict(division=r.choice([D8, D16]), direction=r.choice([DRUNK, PING, FWD, REV]), transition=GLIDE, glide=r.randrange(30, 100), character=ACID), [mod("SINE", "NEXT RATE", "2 BARS", .6), mod("RANDOM", "CUTOFF", "1/8", round(r.uniform(.2, .4), 2)), mod("WANDER", "MORPH", "1/2", .6), mod("SAW UP", "DRIVE", "1/1", .3)]
    st, top, lo, ty = r.uniform(.28, 1.7), r.uniform(4.2, 6.8), r.uniform(80, 260), r.sample([LD, BP, NT, HP, LP], r.choice([2, 3, 4]))       # endless stairs
    a = [S(lo * 2 ** (i * st % top), r.uniform(.5, .72), .25, ty[i % len(ty)], .8) for i in range(16)]
    return a, a[::-1], dict(division=r.choice([D16, D32, D8]), direction=r.choice([FWD, REV, PING]), transition=r.choice([SMOOTH, GLIDE]), glide=r.randrange(20, 70), character=r.choice([ACID, CLEAN]), mix=r.choice([70, 85, 100]), cutoffOffset=r.randrange(-7, 8)), [mod("SAW UP", "MORPH", r.choice(["1/1", "2 BARS"]), .4)]

def mix(r, k):
    if k == 0:      # top end breathes
        a = wave(r, r.uniform(7000, 11000), r.uniform(.4, .7), 1, .06, 0)
        return a, wave(r, 5000, .7, 2, .1, 0), dict(division=r.choice([D4, D2]), transition=GLIDE, glide=100, character=CLEAN, mix=r.choice([60, 75, 90])), []
    if k == 1:      # low end moves aside on the beat
        a = [S([r.uniform(110, 190), 80, 60, 55][i % 4], .12, 0, HP) for i in range(16)]
        return a, lift(a, 1.3, .1), dict(transition=GLIDE, glide=r.randrange(70, 100), character=CLEAN, mix=r.choice([80, 100])), []
    if k == 2:      # pump without a compressor
        a = [S(r.uniform(1800, 3200) * 2 ** ((i % 4) * .85), .08, .04) for i in range(16)]
        return a, lift(a, -.9, .08, .04), dict(transition=GLIDE, glide=100, character=r.choice([CLEAN, WARM]), mix=r.choice([50, 65, 80])), []
    if k == 3:      # shallow notch, wandering
        a = wave(r, r.uniform(900, 2800), 1.2, r.choice([1, 2]), .15, 0, (NT,))
        return a, lift(a, .9, .15), dict(division=D4, transition=GLIDE, glide=100, character=CLEAN, mix=r.choice([50, 65, 80])), []
    a = [S(r.uniform(11000, 16000) if i % 8 not in (3, 6) else r.uniform(4500, 8000), .1, .06, LP, 1, 1 if i % 8 != 6 else .7) for i in range(16)]     # small movements in the bus
    return a, lift(a, -1, .1, .05), dict(transition=SMOOTH, glide=r.randrange(60, 95), character=WARM, mix=r.choice([70, 85])), [mod("FOLLOW", "CUTOFF", 3.0, round(r.uniform(-.12, -.06), 2))]

def acid(r, k):
    root = r.uniform(210, 460); res = r.uniform(.68, .84); oc = [0, 0, 0, 1, 1.58, 2, 2.6, 3.2]
    a = []
    for i in range(16):
        acc = i % 4 and r.random() < .3; a.append(S(root * 2 ** (r.uniform(2.4, 3.5) if acc else r.choice(oc)), res + (.08 if acc else 0), .6 if acc else .3, LD, r.choice([1, 1, .5, .6])))
    p = dict(transition=SMOOTH, glide=r.randrange(18, 45), character=ACID, rest=HOLD); m = []
    if k == 0: m = [mod("HIT", "CUTOFF", r.choice(["1/8", "1/16", "1/8D"]), round(r.uniform(.1, .25), 2))]
    if k == 1: p.update(transition=GLIDE, glide=r.randrange(50, 85), swing=r.choice([54, 58, 62]))
    if k == 2: p.update(character=GRIT, output=-3); a = lift(a, 0, 0, .25)
    if k == 3: m = [mod(r.choice(["SINE", "TRIANGLE"]), "CUTOFF", r.choice(["2 BARS", "4 BARS", "1/1"]), round(r.uniform(.12, .22), 2)), mod("RANDOM", "RESONANCE", "1/8", .1)]
    if k == 4: p.update(length=r.choice([7, 9, 11, 12, 14]), direction=r.choice([FWD, PING]))
    if k == 5: a = phrase(r, a[:8], .4); p.update(division=r.choice([D16, D8]), feel=r.choice([STR, TRI, DOT]), direction=r.choice([FWD, REV, DRUNK]))
    b = [dict(s, cutoff=clamp(norm(root * 1.4) + (r.choice(oc) / 9.97)), reso=clamp(res + .04, 0, .88), type=LD if i % 7 else BP) for i, s in enumerate(a)]
    return a, b, p, m

def chords(r, k):
    c = r.uniform(900, 2400)
    if k == 0:      # offbeat stabs open up
        o = r.choice([2, 2, 3]); a = [S(c * r.uniform(2.6, 4), .35, .12, LP, .8) if i % 4 == o else S(c * .45, .25, .05, LP, r.choice([.6, 1])) for i in range(16)]
        return a, lift(rot(a, 1), .4, .2, .1, [LP, BP]), dict(transition=SMOOTH, glide=r.randrange(20, 50), character=WARM, swing=r.choice([50, 55, 58])), []
    if k == 1:      # house sweep over a bar
        lo, octs, bend, every = r.uniform(200, 600), r.uniform(2.6, 4.6), r.uniform(.6, 1.7), r.choice([2, 3, 4, 5]); re_ = r.uniform(.25, .5)
        a = [S(lo * 2 ** (octs * (i / 15) ** bend + (.7 if i % every == every - 1 else 0)), re_, .08) for i in range(16)]; a = a if r.random() < .5 else a[::-1]
        return a, wave(r, c, 1.4, 2, .45, types=(LP, BP)), dict(division=r.choice([D8, D4, D2]), transition=GLIDE, glide=100, character=r.choice([WARM, CLEAN]), resOffset=r.randrange(-6, 10)), []
    if k == 2:      # gate pattern
        h = euclid(r.choice([9, 10, 11]), 16, r.randrange(16)); a = [S(c * r.choice([1.6, 2, 3]), .25, .05, LP, r.choice([.35, .5, .75]), 1, int(h[i] or i == 0)) for i in range(16)]
        return a, lift(rot(a, 2), .3, .15, .05, [LP, BP, LP, HP]), dict(transition=INST, rest=SIL, release=r.randrange(20, 60), character=WARM, swing=r.choice([50, 54, 60])), []
    if k == 3:      # organ drawbars: bandpass steps in harmony
        a = phrase(r, [S(r.choice([440, 660, 880, 1320, 1760, 2640]) * r.uniform(.98, 1.02), .55, .15, BP) for _ in range(8)], .1, .3)
        return a, lift(a, .58, .08, .1), dict(division=r.choice([D8, D16]), transition=SMOOTH, glide=r.randrange(30, 70), character=WARM, mix=r.choice([65, 75]), output=2), []
    if k == 4:      # pump with a wink
        a = [S(c * [.4, 1, 1.9, 2.8][i % 4] * r.uniform(.9, 1.1), .28, .08) for i in range(16)]
        return a, lift(a, .5, .2, .1), dict(transition=GLIDE, glide=r.randrange(60, 95), character=WARM), [mod("SAW UP", "MIX", "1/4", round(r.uniform(-.25, -.12), 2)), mod("SINE", "RESONANCE", "1/1", .15)]
    a = wave(r, c * 1.4, 1.1, r.choice([1, 2, 3]), .3, .05, (LP, LP, NT, LP))     # sunny drift
    return a, lift(rot(a, 4), .4, .15), dict(division=D8, feel=r.choice([STR, DOT]), direction=r.choice([PING, FWD]), transition=GLIDE, glide=90, character=r.choice([WARM, CLEAN])), []

def dub(r, k):
    c = r.uniform(380, 900)
    if k == 0:      # skank: the offbeat comes through, the rest is under water
        a = [S(c * r.uniform(4, 6), .45, .15, BP, .7) if i % 4 == 2 else S(c * .6, .4, .1, LP) for i in range(16)]
        return a, lift(rot(a, r.choice([3, 1])), .3, .15, .1), dict(transition=SMOOTH, glide=r.randrange(35, 70), character=WARM, swing=r.choice([50, 56, 60])), []
    if k == 1:      # slow lowpass tide with a loose hand on the knob
        a = wave(r, c * 1.5, 1.4, 1, .45, .12)
        return a, wave(r, c * 2.5, 1.5, 2, .6, .1, (LP, BP)), dict(division=D4, transition=GLIDE, glide=100, character=WARM), [mod("WANDER", "CUTOFF", r.choice(["1/2", "1/1", .4]), round(r.uniform(.1, .22), 2)), mod("WANDER", "RESONANCE", "2 BARS", .2)]
    if k == 2:      # dotted echo feel
        a = [S(c * 2 ** (2.6 * (1 - (i % 4) / 3)), .5, .12, BP if i % 4 else LP, .85) for i in range(16)]
        return a, lift(a, -.5, .15, .1), dict(division=D8, feel=DOT, transition=SMOOTH, glide=r.randrange(40, 80), character=WARM, mix=r.choice([70, 85])), []
    if k == 3:      # submarine: resonant and deep
        a = phrase(r, [S(c * r.choice([.5, .6, .8, 1.3]), .66, .2, LD) for _ in range(4)], .4)
        return a, lift(a, 1.4, .08, .05, [BP, LD]), dict(division=r.choice([D8, D4]), transition=GLIDE, glide=80, character=WARM, rest=HOLD, output=2), [mod("SINE", "CUTOFF", "2 BARS", .15)]
    a = [S(c * r.uniform(1.5, 5), .4, .1, r.choice([LP, BP, HP]), r.choice([.5, .8, 1]), r.choice([1, .75, .5]), int(i % 4 != 1 or r.random() < .4)) for i in range(16)]    # desk mutes
    return a, lift(rot(a, 6), -.4, .2, .1), dict(division=r.choice([D8, D16]), transition=SMOOTH, glide=50, rest=r.choice([DRY, HOLD]), release=r.randrange(60, 200), character=WARM), []

def odd(r, k):
    n = r.choice([5, 6, 7, 9, 10, 11, 13, 14, 15]); mute = k == 1
    c = r.uniform(400, 1000); acc = r.choice([2, 3, 4])
    ty = r.choice([(LP, BP, LP), (LP,), (LD, LP), (BP, HP, LP, NT), (LP, NT)])
    a = [S(c * 2 ** r.uniform(2, 3.4) if i % n in (0, acc) else c * 2 ** r.uniform(-.6, 1.3), r.uniform(.3, .62), .3 if i % n == 0 else .12, ty[i % len(ty)], r.choice([1, .8, .55])) for i in range(16)]
    p = dict(length=n, transition=r.choice([INST, SMOOTH, SMOOTH, GLIDE]), glide=r.randrange(20, 80), character=r.choice([WARM, WARM, ACID, CLEAN])); m = []
    if mute:        # all 16 steps, but the muted ones are skipped
        off = r.sample(range(1, 16), r.choice([1, 2, 3, 5]));
        for i in off: a[i]["on"] = 0
        p.update(length=16, skipMuted=1)
    if k == 2: p.update(division=D8, feel=TRI)
    if k == 3: p.update(direction=r.choice([PING, REV]), restart=1)
    if k == 4: m = [mod("RANDOM", "CUTOFF", r.choice(["1/4D", "1/8D", "1/4T"]), round(r.uniform(.12, .28), 2)), mod("SINE", "MORPH", r.choice(["1/2D", "1/4D"]), .3)]
    if k == 5: p.update(swing=r.choice([56, 60, 64]), rest=SIL, release=20)
    return a, lift(rot(a, acc), r.uniform(-.6, .6), .15, .12), p, m

def shaken(r, k):
    """MILKSHAKE does the work: calm patterns, two to four modulators."""
    c = r.uniform(700, 2200); base = r.choice([lambda: phrase(r, [S(c * r.uniform(.75, 1.35), r.uniform(.25, .5), .1) for _ in range(8)], .3, .5), lambda: wave(r, c, .6, 1, .35, .08), lambda: phrase(r, [S(c * r.choice([.7, 1, 1.5, 2]), .38, .12, r.choice([LP, LP, BP])) for _ in range(4)], .3)])
    a = base(); p = dict(division=r.choice([D4, D8, D16]), transition=r.choice([SMOOTH, GLIDE]), glide=r.randrange(40, 100), character=r.choice([WARM, CLEAN, ACID]))
    d = lambda lo, hi: round(r.uniform(lo, hi) * r.choice([1, 1, -1]), 2)
    if k == 0: m = [mod("SINE", "CUTOFF", r.choice(["1/4", "1/8", "1/4D", "1/2"]), d(.15, .32)), mod("SINE", "NEXT DEPTH", "2 BARS", .5), mod("TRIANGLE", "RESONANCE", "1/8D", d(.12, .25))]
    if k == 1: m = [mod("RANDOM", "CUTOFF", r.choice(["1/8", "1/16", "1/8T"]), d(.2, .38)), mod("RANDOM", "DRIVE", "1/4", d(.12, .3)), mod("WANDER", "MORPH", "1/1", .4)]
    if k == 2: m = [mod("HIT", "CUTOFF", r.choice(["1/8", "1/4", "1/16"]), d(.15, .35)), mod("DICE", "RESONANCE", "1/4", d(.15, .3)), mod("DICE", "MORPH", "1/4", .4)]
    if k == 3: m = [mod("FOLLOW", "CUTOFF", round(r.uniform(2, 9), 1), d(.18, .4)), mod("SAW DOWN", "MIX", r.choice(["1/4", "1/8"]), -.2), mod("WANDER", "RESONANCE", "1/2", .2)]
    if k == 4: m = [mod("SAW UP", "NEXT RATE", r.choice(["1/1", "2 BARS"]), .5), mod(r.choice(["TRIANGLE", "SQUARE"]), "CUTOFF", "1/8", d(.15, .3)), mod("SINE", "MORPH", "4 BARS", .5), mod("SQUARE", "RELEASE", "1/2", .2)]
    return a, lift(a, r.uniform(.3, 1), .2, .1, r.choice([None, [BP, LP], [NT, LP, BP], [LD]])), p, m

RECIPES = {"Drums": (drums, 6), "Bass": (bass, 6), "Pads": (pads, 6), "Vocals": (vocals, 6), "Broken": (broken, 5), "Experimental": (experimental, 5),
           "Mix": (mix, 5), "Acid": (acid, 6), "Chords": (chords, 6), "Dub": (dub, 5), "Odd Time": (odd, 6), "Shaken": (shaken, 5)}

WIDTH = {"Mix": .3, "Pads": .45, "Acid": .3, "Dub": .85, "Bass": .75, "Vocals": .3}
def groove(r, pat, width):
    """A short repeating contour on top of the recipe, so that no two presets share a pattern."""
    n = r.choice([3, 4, 5, 6, 8, 8]); up = [r.uniform(-width, width) for _ in range(n)]; res = [r.uniform(-.07, .07) for _ in range(n)]
    gate = r.choice([None, None, [1, .8], [1, .7, .85], [.8, 1, .9, .65]]) if width > .4 else None
    for i, s in enumerate(pat):
        s["cutoff"] = clamp(s["cutoff"] + up[i % n] / 9.965784, .115, .985); s["reso"] = clamp(s["reso"] + res[i % n], 0, .9)
        if gate and s["gate"] >= 1: s["gate"] = gate[i % len(gate)]

# Names that promise something keep it.
LEN = lambda n: lambda a, b, p, m: p.update(length=n, skipMuted=0)
def ramp(a, b, up):
    for i in range(16): a[i].update(cutoff=norm(250 * 2 ** (6 * (i if up else 15 - i) / 15)), type=LP, on=1, gate=1.0, prob=1.0)
SPECIAL = {
    "Three Legged Stool": LEN(3), "Five Legged Cow": LEN(5), "Quintuple Bypass": LEN(5), "Half A Dozen Eggs": LEN(6), "Seven League Boots": LEN(7), "Prime Cattle": LEN(7),
    "Nine Lives": LEN(9), "Ten Gallon Hat": LEN(10), "Eleven Hens": LEN(11), "Thirteen Crows": LEN(13), "Unlucky Number": LEN(13), "Fifteen Minutes": LEN(15),
    "Limping Waltz": lambda a, b, p, m: p.update(length=9, division=D8, feel=STR, skipMuted=0), "Three Oh Moo": lambda a, b, p, m: p.update(length=16, direction=FWD, division=D16, feel=STR),
    "Backwards Bull": lambda a, b, p, m: p.update(direction=REV), "Upside Down Barn": lambda a, b, p, m: p.update(direction=REV), "Skipping Record": lambda a, b, p, m: p.update(direction=PING, length=6),
    "Dice And Cream": lambda a, b, p, m: m.__setitem__(slice(None), [mod("DICE", "CUTOFF", "1/4", .3), mod("DICE", "RESONANCE", "1/4", .25), mod("DICE", "DRIVE", "1/4", .25)]),
    "Following Foam": lambda a, b, p, m: m.__setitem__(slice(None), [mod("FOLLOW", "CUTOFF", 4.0, .35), mod("FOLLOW", "MORPH", 1.5, .5)]),
    "Tremolo Truffle": lambda a, b, p, m: m.__setitem__(slice(None), [mod("SINE", "OUTPUT", "1/8", -.12), mod("SINE", "CUTOFF", "1/8", .15), mod("WANDER", "RESONANCE", "1/1", .2)]),
    "Filter Up": lambda a, b, p, m: (ramp(a, b, True), p.update(division=D1, transition=GLIDE, glide=100, mix=100)),
    "Filter Down": lambda a, b, p, m: (ramp(a, b, False), p.update(division=D1, transition=GLIDE, glide=100, mix=100)),
    "Long Fade In": lambda a, b, p, m: (ramp(a, b, True), p.update(division=D2, transition=GLIDE, glide=100, mix=100, character=WARM)),
    "Drop Preparation": lambda a, b, p, m: ([s.update(cutoff=norm(60 * 2 ** (i * .36)), type=HP, on=1, gate=1.0, prob=1.0) for i, s in enumerate(a)], p.update(division=D4, transition=GLIDE, glide=100, mix=100)),
}

def build():
    """Yields (category, name, A, B, parameters, modulators). preset_levels.json holds measured output corrections in dB."""
    f = os.path.join(HERE, "preset_levels.json"); trim = json.load(open(f)) if os.path.exists(f) else {}
    for line in open(os.path.join(HERE, "preset_names.txt"), encoding="utf-8"):
        cat, names = line.strip().split(": ", 1); fn, count = RECIPES[cat]
        for i, name in enumerate(names.split(", ")):
            r = random.Random("filter-farm " + name)
            a, b, p, m = fn(r, i % count)
            a = [dict(s) for s in a]; b = [dict(s) for s in b]; p = dict(p); m = list(m)
            for pat in (a, b): groove (r, pat, WIDTH.get(cat, .5))
            if name in SPECIAL: SPECIAL[name](a, b, p, m)
            if name in trim: p["output"] = round(p.get("output", 0) + trim[name], 1)
            yield cat, name, a, b, p, m
