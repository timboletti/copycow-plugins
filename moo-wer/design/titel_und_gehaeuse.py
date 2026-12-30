import re
from PIL import Image
from fontTools.svgLib.path import parse_path
from fontTools.pens.recordingPen import RecordingPen
from fontTools.pens.boundsPen import BoundsPen
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
R='/home/claude/copycow-plugins/'
def contours(d):
    p=RecordingPen(); parse_path(d,p); r=[];cur=[]
    for o in p.value:
        cur.append(o)
        if o[0] in('closePath','endPath'):
            q=RecordingPen(); q.value=cur; b=BoundsPen(None); q.replay(b); r.append((b.bounds,q)); cur=[]
    return r
def glyphs(d):
    g=[]
    for b,c in sorted(contours(d),key=lambda x:x[0][0]):
        if g and b[0]<g[-1][0][2]-.01: a=g[-1]; g[-1]=((min(a[0][0],b[0]),min(a[0][1],b[1]),max(a[0][2],b[2]),max(a[0][3],b[3])),a[1]+[c])
        else: g.append((b,[c]))
    return g
def T(f): return glyphs(re.findall(r'<path[^>]*? d="([^"]+)"',open(R+f+'/Assets/titel.svg').read())[0])
m,c,h=T('moo-bius'),T('cow-lapse'),T('herd-again')
word=[(m[0],0),(m[1],126),(m[1],71),(m[3],70),(c[2],70),(h[1],78),(h[2],128)]
S=.054; pen=SVGPathPen(None,lambda v:('%.2f'%v).rstrip('0').rstrip('.')); x=57
for (b,cs),gap in word:
    x+=gap
    for q in cs: q.replay(TransformPen(pen,(S,0,0,S,41+(x-b[0]-57)*S,65)))
    x+=b[2]-b[0]
end=41+(x-57)*S
open(R+'moo-wer/Assets/titel.svg','w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 816" width="960" height="816"><path fill="#ffffff" d="{pen.getCommands()}"/></svg>')
print('Titel endet bei',end)
d=re.findall(r'<path[^>]*? d="([^"]+)"',open(R+'cow-lapse/Assets/minis.svg').read()); print(len(d))
for i,k in enumerate(d): print(i,[tuple(round(v,1) for v in b) for b,_ in glyphs(k)])
A='/home/claude/t/art/'
for a,b in(('metalN','metall'),('woodN','holz'),('hideN','fell')): Image.open(A+a+'.webp').convert('RGB').save(R+f'moo-wer/Assets/{b}.jpg',quality=93,subsampling=0)
Image.open(A+'on.webp').convert('RGBA').save(R+'moo-wer/Assets/an.png')
s=[]
for i,k in enumerate(d):
    pen=SVGPathPen(None,lambda v:('%.2f'%v).rstrip('0').rstrip('.'))
    for _,cs in glyphs(k):
        for q in cs: q.replay(TransformPen(pen,(1,0,0,1,0,43)))
    s.append(pen.getCommands())
open(R+'moo-wer/Assets/minis.svg','w').write('<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 960 816" width="960" height="816"><rect width="960" height="816" fill="none"/><path fill="#ffffff" d="'+' '.join(s)+'"/></svg>')
p=R+'moo-wer/Assets/titel.svg'; t=open(p).read()
if '<rect' not in t: open(p,'w').write(t.replace('height="816"><path','height="816"><rect width="960" height="816" fill="none"/><path'))
