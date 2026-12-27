# Setzt Titel, Beschriftung und Plakette auf die gerenderten Gehaeuse (build/r_*.png) und schreibt Resources/
# Braucht: pip install cairosvg numpy pillow fonttools
import os,json
from pathlib import Path
HERE=Path(__file__).resolve().parent; ROOT=HERE.parent
import re,cairosvg,io,sys
sys.path.insert(0,str(ROOT/'Source'))
import numpy as np
from PIL import Image
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.boundsPen import BoundsPen
from layout import *
TITEL=json.load(open(HERE/'titel_pfade.json'))  # Umrisse von Titel und Tasterzeichen, die Schriftdatei selbst liegt nicht bei
BILLE=TTFont(HERE/'BilleTim.ttf'); GS=BILLE.getGlyphSet(); CM=BILLE.getBestCmap()
def glyph(font,c):
    if font=='Heavitas': return TITEL[c]
    g=GS[CM[ord(c)]]; p=SVGPathPen(GS); g.draw(p); b=BoundsPen(GS); g.draw(b); return g.width,p.getCommands(),b.bounds
def text(font,s,x,y,size,fill,stroke=0,anchor='start',vmid=False):
    k=size/(TITEL['unitsPerEm'] if font=='Heavitas' else BILLE['head'].unitsPerEm); o=[];cx=0;lo,hi=9e9,-9e9;x0=None
    for c in s:
        w,d,b=glyph(font,c)
        if b: lo=min(lo,b[1]);hi=max(hi,b[3]); x0=cx+b[0]*k if x0 is None else x0; x1=cx+b[2]*k
        o.append((cx,d)); cx+=w*k
    x-={'start':0,'middle':(x0+x1)/2,'end':x1}[anchor]
    if vmid: y+=(lo+hi)/2*k
    st=f' stroke="{fill}" stroke-width="{stroke/k}" stroke-linejoin="round"' if stroke else ''
    return ''.join(f'<path transform="translate({x+a},{y}) scale({k},{-k})" d="{d}" fill="{fill}"{st}/>' for a,d in o)
ink='#14110f'
plak=re.sub(r'^.*?<g',"<g",open(HERE/'plakette.svg').read(),flags=re.S).replace('</svg>','')
lin=lambda c:np.where(c<=.04045,c/12.92,((c+.055)/1.055)**2.4)
def make(n,look,out):
    g=geo(n=='klein'); W=g['W']; b=Image.open(ROOT/'build'/f'r_{n}_{look}.png').convert('RGBA'); base=Image.new('RGBA',b.size,(26,24,34,255)); base.alpha_composite(b)
    a=np.asarray(base).astype('float32').copy(); xs=np.arange(b.width)/2
    if n=='voll': a[:,:,:3]*=(1+np.clip((xs-430)/380,0,1)*.42)[None,:,None]
    base=Image.fromarray(a.clip(0,255).astype('uint8'),'RGBA')
    m=a[14:84,28:290,:3].reshape(-1,3).mean(0)/255; Lm=float((lin(m)*[.2126,.7152,.0722]).sum()); L=lambda c:(max(Lm,c)+.05)/(min(Lm,c)+.05)
    col='#ffffff' if look!='fell' and L(1)>L(.0056) else '#111111'; print(n,look,'weiss %.2f schwarz %.2f'%(L(1),L(.0056)),col)
    S=[text('Heavitas','OCHS',20,28.5,26,col),text('BILLE','EIGHT STOMACHS NO SYNC',20.5,40.5,11,col,.25)]
    x,y,w,h=g['BADGE']; k=23/1000; px,py=x+w/2-3831*k/2,y+h/2-11.5
    S+=[f'<g transform="translate({px+.5},{py+.5}) scale({k})" opacity=".55">{plak.replace("#111111","#ffffff")}</g>',f'<g transform="translate({px},{py}) scale({k})">{plak}</g>']
    lab=lambda s,x,y,z:S.append(text('BILLE',s,x,y,z,ink,.35,'middle'))
    lab('RATE',RATE[0],134,14); lab('DRIFT',DRIFT[0],134,14); lab('HOLD',g['HOLD'][0],108,13.5); lab('RANDOM',g['RND'][0],108,13.5)
    if n=='voll':
        for i in range(8):
            for s,q in(('DEPTH',14.5),('BASE',42),('MAP',66)): lab(s,CX0+CW*i+q,155,9.6)
            if i: S.append(f'<rect x="{CX0+CW*i-1.5}" y="107" width=".7" height="53" fill="#000" opacity=".28"/>')
    S+=[text('BILLE','SIZE',36.5,FY,11,col,.3,'end',True),text('BILLE','LOOKS',119.5,FY,11,col,.3,'end',True)]
    for s,q,z in [('−',g['SIZE'][0],11),('+',g['SIZE'][1],11)]+[(str(i+1),q,7.6) for i,q in enumerate(g['LOOK'])]:
        S.append(text('Heavitas',s if s in TITEL else '-',q,FY-.4,z,'#f6ecd0',0,'middle',True))
    svg=f'<svg xmlns="http://www.w3.org/2000/svg" width="{b.width}" height="{b.height}" viewBox="0 0 {W} {H}">{"".join(S)}</svg>'
    base.alpha_composite(Image.open(io.BytesIO(cairosvg.svg2png(svg.encode()))).convert('RGBA')); base.convert('RGB').save(out)
if __name__=='__main__':
    for n in ('voll','klein'):
        for l in ('metall','holz','fell'): make(n,l,ROOT/'Resources'/f'ochs3_{n}_{l}.png')
