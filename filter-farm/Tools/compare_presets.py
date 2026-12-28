#!/usr/bin/env python3
"""Finds presets that sound alike. First render them: FilterFarmTests --compare folder. Then: compare_presets.py folder [number of pairs]

Each preset is described by what it does to the same test sound: 20 bands from 40 Hz to 16 kHz, 32nd notes, 4 bars.
timbre   average level and movement of each band: which frequencies are left, and how much they move
rhythm   how fast the movement is, and which 16th notes of the bar stand out
The distance is in dB, so 0 means the same and presets below about 3 dB are hard to tell apart."""
import glob, os, re, sys
import numpy as np
N, HOP = 2048, 1500                      # 48 kHz, 120 bpm: one 32nd is 3000 samples
edges = np.geomspace(40, 16000, 21); freq = np.fft.rfftfreq(N, 1 / 48000)
W = np.array([(freq >= a) & (freq < b) if ((freq >= a) & (freq < b)).any() else np.abs(freq - np.sqrt(a * b)) == np.abs(freq - np.sqrt(a * b)).min() for a, b in zip(edges, edges[1:])], float)
def bands(x):
    f = np.lib.stride_tricks.sliding_window_view(x, N)[::HOP] * np.hanning(N)
    return 10 * np.log10(np.abs(np.fft.rfft(f)) ** 2 @ W.T + 1e-7)
def load(d, name): return np.fromfile(os.path.join(d, name + ".raw"), np.float32)
def describe(d, name, dry):
    g = np.clip(bands(load(d, name)) - dry, -36, 18)
    mean, std = g.mean(0), g.std(0)
    c = g - mean; spec = np.abs(np.fft.rfft(c, axis=0)) * 2 / len(g)                         # speed of the movement
    k = np.arange(spec.shape[0]); lim = [1, 2, 3, 5, 9, 17, 33, 65, spec.shape[0]]          # 4 bars ... 1/32 and faster
    speed = np.array([np.sqrt((spec[a:b] ** 2).sum(0).mean() / 2) for a, b in zip(lim, lim[1:])])
    return dict(mean=mean, std=std, speed=speed, g=g)
def features(d, names):
    dry = bands(load(d, "dry")); out = []
    for n in names:
        f = []
        for side, w in (("A", 1.0), ("B", 0.5)):
            x = describe(d, f"{n} {side}", dry)
            f += [w * x["mean"] / np.sqrt(20), w * x["std"] / np.sqrt(20) * 1.5, w * x["speed"] / np.sqrt(8) * 2.5]
        out.append(np.concatenate(f))
    return np.array(out)
def catalogue(folder):
    out = {}
    for f in glob.glob(os.path.join(folder, "*.filterfarm")):
        t = open(f, encoding="utf-8").read(); m = re.search(r'name="([^"]*)" category="([^"]*)"', t); out[os.path.basename(f)[:-11]] = m.group(2)
    return out
if __name__ == "__main__":
    d = sys.argv[1]; cat = catalogue(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "Presets")); names = sorted(cat)
    F = features(d, names); D = np.sqrt(((F[:, None] - F[None]) ** 2).sum(-1)); np.fill_diagonal(D, 99)
    print(len(names), "presets. Nearest neighbour: median %.1f dB, smallest %.1f dB" % (np.median(D.min(1)), D.min()))
    for i, j in sorted(((i, j) for i in range(len(names)) for j in range(i)), key=lambda p: D[p])[:int(sys.argv[2]) if len(sys.argv) > 2 else 20]:
        print("%5.1f  %s (%s)  /  %s (%s)" % (D[i, j], names[i], cat[names[i]], names[j], cat[names[j]]))
