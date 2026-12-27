# adds a percent sign to the handwriting font: the stroke is its own I, the rings are its own O, with the pen as thick as everywhere else
import sys,math
from fontTools.ttLib import TTFont
from fontTools.ttLib.tables._g_l_y_f import Glyph,GlyphCoordinates
from array import array
f=TTFont(sys.argv[1]); g=f['glyf']; cm=f.getBestCmap(); assert ord('%') not in cm
def parts(ch):
    c,e,fl=g[cm[ord(ch)]].getCoordinates(g); o=[]; s=0
    for x in e: o.append(([tuple(p) for p in c[s:x+1]],[v&1 for v in fl[s:x+1]])); s=x+1
    return o
def box(p): X=[a for a,_ in p]; Y=[b for _,b in p]; return min(X),min(Y),max(X),max(Y)
def fit(p,cx,cy,w,h,rot=0):
    x0,y0,x1,y1=box(p); a=math.radians(rot); q=[]
    for x,y in p: u=(x-(x0+x1)/2)*w/(x1-x0); v=(y-(y0+y1)/2)*h/(y1-y0); q.append((cx+u*math.cos(a)-v*math.sin(a),cy+u*math.sin(a)+v*math.cos(a)))
    return q
PEN=62; out=[]
i,=parts('I'); out.append((fit(i[0],325,290,72,745,-24),i[1]))
O=sorted(parts('O'),key=lambda c:-(box(c[0])[2]-box(c[0])[0]))
for cx,cy,w,h,r in ((168,455,232,280,-6),(468,118,236,272,170)):
    for k,(p,fl) in enumerate(O): out.append((fit(p,cx,cy,w-2*PEN*k,h-2*PEN*k,r),fl))
G=Glyph(); G.numberOfContours=len(out); pts=[(round(x),round(y)) for p,_ in out for x,y in p]; G.coordinates=GlyphCoordinates(pts); G.flags=array('B',[v for _,fl in out for v in fl]); n=-1; G.endPtsOfContours=[]
for p,_ in out: n+=len(p); G.endPtsOfContours.append(n)
from fontTools.ttLib.tables.ttProgram import Program
G.program=Program(); G.program.fromBytecode(b''); G.recalcBounds(g)
f.setGlyphOrder(f.getGlyphOrder()+['percent']) if 'percent' not in f.getGlyphOrder() else None
g.glyphs['percent']=G; g.glyphOrder=f.getGlyphOrder(); f['hmtx']['percent']=(G.xMax+54,G.xMin)
for t in f['cmap'].tables:
    if t.isUnicode() or t.format in (0,4,6): t.cmap[ord('%')]='percent'
f.save(sys.argv[2]); print(G.xMin,G.yMin,G.xMax,G.yMax)
