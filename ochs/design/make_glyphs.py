# Umrisse der Display-Schrift VT323 fuer die Oberflaeche: python3 design/make_glyphs.py   (braucht fonttools)
import json,os
from fontTools.ttLib import TTFont; from fontTools.pens.recordingPen import DecomposingRecordingPen
os.chdir(os.path.dirname(os.path.abspath(__file__)))
f=TTFont('VT323-Regular.ttf'); gs=f.getGlyphSet(); cm=f.getBestCmap(); G={}
for c in list(range(32,127))+list(range(161,256))+[0x2026]:
    if c not in cm: continue
    p=DecomposingRecordingPen(gs); gs[cm[c]].draw(p); cs=[];cur=[]
    for op,a in p.value:
        if op=='moveTo': cur=[*a[0]]
        elif op=='lineTo': cur+=a[0]
        elif op=='qCurveTo': cur+=a[-1]
        elif op in('closePath','endPath'): cs.append([round(v) for v in cur])
    G[chr(c)]=cs
json.dump(G,open('../Source/vt323_glyphs.json','w'),separators=(',',':'))
