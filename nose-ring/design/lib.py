import cairosvg,io,math
from PIL import Image,ImageDraw,ImageFont,ImageFilter
import os; HEAVITAS=os.environ.get('HEAVITAS','Heavitas.ttf')   # Schriftdatei liegt nicht im Projekt
WH=(255,255,255); BK=(17,17,17); INK=(0x14,0x11,0x0f); GL=(0xf6,0xec,0xd0)
TX={'metall':WH,'holz':WH,'fell':BK}; F=705
def svg(f,w,col=None):
    s=open(f).read()
    if col: s=s.replace('#ffffff','#%02x%02x%02x'%col)
    return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=s.encode(),output_width=int(round(w))))).convert('RGBA')
def put(im,l,x,y,sh=.35):
    if sh: im.paste((0,0,0),(int(x)+2,int(y)+3),l.getchannel('A').point(lambda v:int(v*sh)))
    im.paste(l,(int(x),int(y)),l)
def _ink(t,f,st,col):   # draw on its own, then use what is really visible
    im=Image.new('L',(int(f.getlength(t))+200,int(f.size*2)+200)); ImageDraw.Draw(im).text((100,100),t,font=f,fill=255,stroke_width=st,stroke_fill=255); b=im.point(lambda v:255 if v>90 else 0).getbbox(); im=im.crop((b[0]-2,b[1]-2,b[2]+2,b[3]+2)); o=Image.new('RGBA',im.size,col+(0,)); o.putalpha(im); return o
def word(im,t,x,y,size,col,maxw=None,align='c',st=1):   # x, y = middle of the visible letters (or their left / right edge)
    sz=size*2
    while True:
        g=_ink(t,ImageFont.truetype('bille.ttf',int(round(sz))),st,col)
        if not maxw or g.width-4<=maxw*2: break
        sz-=1
    X={'c':x*2-g.width/2,'l':x*2-2,'r':x*2-g.width+2}[align]; im.paste(g,(int(round(X)),int(round(y*2-g.height/2))),g)
def glyph(im,t,x,y,cap):
    f=ImageFont.truetype(HEAVITAS,400); h=_ink('H',f,0,GL).height-4; g=_ink(t,ImageFont.truetype(HEAVITAS,int(round(cap*2/h*400))),0,GL)
    im.paste(g,(int(round(x*2-g.width/2)),int(round(y*2-g.height/2))),g)
def load(f):
    r=Image.open(f).convert('RGBA'); im=Image.new('RGBA',r.size,(15,16,22,255)); im.alpha_composite(r); im=im.convert('RGB')
    return im if im.width==1920 else im.resize((1920,im.height*2),Image.LANCZOS)
def sprite(name,w,h,pad=16):   # toggle with a soft shadow
    t=Image.open(name).convert('RGBA').resize((w*2,h*2),Image.LANCZOS); o=Image.new('RGBA',(w*2+2*pad,h*2+2*pad)); a=Image.new('L',o.size); a.paste(t.getchannel('A'),(pad+4,pad+6)); a=a.filter(ImageFilter.GaussianBlur(5)).point(lambda v:int(v*.55)); o.putalpha(a); o.alpha_composite(t,(pad,pad)); return o
def main(f,look):
    im=load(f); c=TX[look]; sh=0 if look=='fell' else .35
    put(im,svg('titel_nose_ring.svg',5930*.0575*2,c),40*2,25*2,sh); word(im,"RING MY BULL",41,83,27,c,align='l')
    B=svg('badge.svg',174*2); w=Image.new('RGBA',B.size,(255,255,255,0)); w.putalpha(B.getchannel('A').point(lambda v:int(v*.55))); im.paste(w,(718*2,36*2+2),w); im.paste(B,(718*2,36*2),B)
    for x,t,z,m in ((80,"TUNE",25,84),(198,"STRUCTURE",28,120),(328,"BRIGHT",28,120),(458,"DAMPING",28,120),(588,"POSITION",28,120),(704,"MIX",25,84),(786,"SOURCE",24,74),(880,"PLUCK",24,72)): word(im,t,x,515,z,INK,m)
    for x,t,z,m in ((92,"MODE",22,64),(184,"POLY",22,84),(284,"AUTO",22,84),(394,"DRUNK",25,90),(506,"DRIVE",25,90),(614,"LEVEL",22,84),(766,"RANDOM",25,92),(872,"ON",25,60)): word(im,t,x,652,z,INK,m)
    word(im,"SIZE",88,F,22,c,align='r'); word(im,"LOOKS",463,F,22,c,align='r'); word(im,"MOD",868,F,22,c,align='r')
    glyph(im,"-",108.2,F+.6,17); glyph(im,"+",140.2,F+.6,17)
    for i in range(3): glyph(im,str(i+1),483.2+32*i,F+.6,11)
    return im
def drawer(f,look):
    im=load(f); c=TX[look]; put(im,svg('titel_milkshake.svg',6501*.03*2,c),40*2,12*2,0 if look=='fell' else .35); word(im,"SHAKES THE WHOLE COW",41,43,17,c,align='l')
    word(im,"RANDOM",760,34,18,c,align='r'); word(im,"CLEAR",870,34,18,c,align='r')
    for i in range(8):
        x=155+102*i; word(im,"RATE",x-22.5,337,12.5,INK); word(im,"DEPTH",x+18.5,337,12.5,INK); word(im,str(i+1),x-16,280,19,INK)
    return im
