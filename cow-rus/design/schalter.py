# Alle drei Kippschalter sehen aus wie der von DRUNK. Beim Rendern spiegelt sich das Licht je nach Platz anders,
# deshalb wird der erste Schalter nach dem Rendern auf die beiden anderen Plaetze gesetzt. Das Blech und die Schatten bleiben.
# python3 schalter.py metall.png an.png holz.png fell.png   (bei "an" zeigt der Hebel nach unten)
import json, os, sys
import cv2, numpy as np
T = json.load(open(os.path.join(os.path.dirname(os.path.abspath(__file__)), 'layout_geraet.json')))['toggles']
HX, HY, Z = 44, 58, 2                                  # halbes Feld in Punkten, Bilder sind doppelt so gross
yy, xx = np.mgrid[-HY*Z:HY*Z, -HX*Z:HX*Z].astype(np.float32) / Z
def maske(unten):   # Scheibe und Hebel, Kante etwas weich
    d = np.minimum(np.hypot(xx, yy) - 30.6, np.hypot(xx, yy - np.clip(yy, 0 if unten else -34, 34 if unten else 0)) - 8.6)
    return np.clip(1 - d / .7, 0, 1)[..., None]
for datei in sys.argv[1:]:
    i = cv2.imread(datei, cv2.IMREAD_UNCHANGED); f = i[..., :3].astype(np.float32)
    feld = lambda t: (slice((t[1]-HY)*Z, (t[1]+HY)*Z), slice((t[0]-HX)*Z, (t[0]+HX)*Z))
    q = f[feld(T[0])].copy(); m = maske(os.path.basename(datei).startswith('an'))
    for t in T[1:]:
        f[feld(t)] = f[feld(t)] * (1 - m) + q * m
    i[..., :3] = np.clip(f + .5, 0, 255).astype(np.uint8); cv2.imwrite(datei, i); print(datei)
