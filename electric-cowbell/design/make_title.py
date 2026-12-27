# Turns the title into an outline (Resources/title.svg). The Heavitas font file itself is not shipped.
import sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen
f=TTFont(sys.argv[1]); text,out=sys.argv[2:4]; gs=f.getGlyphSet(); cm=f.getBestCmap(); hm=f['hmtx']
kern={}
if 'kern' in f:
    for t in f['kern'].kernTables: kern.update(getattr(t,'kernTable',{}))
def run(pen):
    x=0; prev=None
    for ch in text:
        g=cm[ord(ch)]; x+=kern.get((prev,g),0); gs[g].draw(TransformPen(pen,(1,0,0,-1,x,0))); x+=hm[g][0]; prev=g
b=BoundsPen(gs); run(b); p=SVGPathPen(gs); run(p); x0,y0,x1,y1=b.bounds
open(out,'w').write(f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="{x0} {y0} {x1-x0} {y1-y0}"><path fill="#17120a" d="{p.getCommands()}"/></svg>')
print((x1-x0)/(y1-y0),'GPOS' in f,len(kern),[n.toUnicode()[:200] for n in f['name'].names if n.nameID in(0,13,14)][:4])
