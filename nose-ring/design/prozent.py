# the four values next to the range switch, one below the other
from lib import *
def pct(c):   # the handwriting has no percent sign, so it is drawn with the same pen
    k=8; m=Image.new('L',(64*k,28*k)); d=ImageDraw.Draw(m); r=1.25*k; P=lambda x,y:(x*k,y*k)
    x0,y0,x1,y1=47,22,57,6.5
    for t in range(101): x,y=P(x0+(x1-x0)*t/100,y0+(y1-y0)*t/100); d.ellipse((x-r,y-r,x+r,y+r),fill=255)
    for cx,cy in ((47.6,10),(57.2,18.8)): x,y=P(cx,cy); d.ellipse((x-3.4*k,y-3.9*k,x+3.4*k,y+3.9*k),outline=255,width=int(2.2*k))
    c.paste((0,0,0),(0,0),m.resize(c.size,Image.LANCZOS))
o=Image.new('RGBA',(64,28*4))
for i in range(4):
    c=Image.new('RGB',(64,28),(255,255,255)); word(c,f"{i+1}00",2,7,11.5,(0,0,0),20,align='l'); pct(c); a=c.convert('L').point(lambda v:255-v); f=Image.new('RGBA',c.size,(*INK,0)); f.putalpha(a); o.paste(f,(0,28*i))
o.save('../../nosering/assets/prozent.png')
