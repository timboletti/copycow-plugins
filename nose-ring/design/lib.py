import cairosvg,io,math
from PIL import Image,ImageDraw,ImageFont,ImageFilter
WH=(255,255,255); BK=(17,17,17); INK=(0x14,0x11,0x0f); GL=(0xf6,0xec,0xd0)
TX={'metall':WH,'holz':WH,'fell':BK}; F=787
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
        g=_ink(t,ImageFont.truetype('../bille.ttf',int(round(sz))),st,col)
        if not maxw or g.width-4<=maxw*2: break
        sz-=1
    X={'c':x*2-g.width/2,'l':x*2-2,'r':x*2-g.width+2}[align]; im.paste(g,(int(round(X)),int(round(y*2-g.height/2))),g)
def glyph(im,t,x,y,cap):
    f=ImageFont.truetype('../heavitas.ttf',400); h=_ink('H',f,0,GL).height-4; g=_ink(t,ImageFont.truetype('../heavitas.ttf',int(round(cap*2/h*400))),0,GL)
    im.paste(g,(int(round(x*2-g.width/2)),int(round(y*2-g.height/2))),g)
def tag(im,t,x,y):
    # etwas gesperrt: Buchstabe fuer Buchstabe
    f=ImageFont.truetype('../bille.ttf',36); w=sum(f.getlength(c)+3 for c in t)-3; W=int(w+44);H=46;X,Y=x*2,y*2
    s=Image.new('L',im.size); ImageDraw.Draw(s).rounded_rectangle((X+2,Y+4,X+W+3,Y+H+5),5,fill=130); s=s.filter(ImageFilter.GaussianBlur(3)); im.paste((0,0,0),(0,0),s)
    gr=Image.new('RGB',(1,H)); 
    for i in range(H): k=i/H; gr.putpixel((0,i),tuple(int(a+(b-a)*k) for a,b in zip((0x2a,0x27,0x2d),(0x13,0x11,0x16))))
    m=Image.new('L',(W,H)); ImageDraw.Draw(m).rounded_rectangle((0,0,W-1,H-1),4,fill=255); im.paste(gr.resize((W,H)),(X,Y),m)
    d=ImageDraw.Draw(im); d.line((X+2,Y+1,X+W-3,Y+1),fill=(80,76,84),width=2)
    L=Image.new('L',(W,H+40)); dd=ImageDraw.Draw(L); a=22.
    for c in t: dd.text((a,10),c,font=f,fill=255,stroke_width=1,stroke_fill=255); a+=f.getlength(c)+3
    b=L.point(lambda v:255 if v>90 else 0).getbbox(); L=L.crop(b); im.paste(GL,(int(X+W/2-L.width/2),int(Y+H/2-L.height/2)),L)
def load(f):
    r=Image.open(f).convert('RGBA'); im=Image.new('RGBA',r.size,(15,16,22,255)); im.alpha_composite(r); im=im.convert('RGB')
    return im if im.width in (1920,848) else im.resize((im.width*2,im.height*2),Image.LANCZOS)
def sprite(name,w,h,pad=16):   # toggle with a soft shadow
    t=Image.open(name).convert('RGBA').resize((w*2,h*2),Image.LANCZOS); o=Image.new('RGBA',(w*2+2*pad,h*2+2*pad)); a=Image.new('L',o.size); a.paste(t.getchannel('A'),(pad+4,pad+6)); a=a.filter(ImageFilter.GaussianBlur(5)).point(lambda v:int(v*.55)); o.putalpha(a); o.alpha_composite(t,(pad,pad)); return o
def main(f,look):
    im=load(f); c=TX[look]; sh=0 if look=='fell' else .35
    put(im,svg('titel_nose_ring.svg',5930*.0575*2,c),40*2,25*2,sh); word(im,"RING MY BULL",41,83,27,c,align='l')
    B=svg('badge.svg',174*2); w=Image.new('RGBA',B.size,(255,255,255,0)); w.putalpha(B.getchannel('A').point(lambda v:int(v*.55))); im.paste(w,(718*2,36*2+2),w); im.paste(B,(718*2,36*2),B)
    for x,t,z,m in ((80,"TUNE",25,84),(198,"STRUCTURE",27,116),(328,"BRIGHT",27,116),(458,"DAMPING",27,116),(586,"POSITION",27,116),(728,"SOURCE",23,68),(806,"AUTO",22,70),(884,"PLUCK",23,64)): word(im,t,x,533,z,INK,m)
    for x,t,z,m in ((62,"MODE",21,60),(138,"POLY",21,60),(236,"DRUNK",22,76),(324,"STONED",22,80),(417,"SPACED OUT",22,96),(528,"DRIVE",22,76),(614,"MIX",22,76),(700,"LEVEL",22,78),(778,"ON",22,50),(884,"RANDOM",22,80)): word(im,t,x,720,z,INK,m)
    for t,x,y in (("BODY",54,356),("EXCITE",706,356),("VOICE",54,586),("MOOD",218,586),("OUTPUT",514,586),("LUCK",845,586)): tag(im,t,x,y)
    word(im,"SIZE",88,F,22,c,align='r'); word(im,"LOOKS",463,F,22,c,align='r'); word(im,"MOD",868,F,22,c,align='r')
    glyph(im,"-",108.2,F+.6,17); glyph(im,"+",140.2,F+.6,17)
    for i in range(3): glyph(im,str(i+1),483.2+32*i,F+.6,11)
    return im
def drawer(f,look):
    im=load(f); c=TX[look]; put(im,svg('titel_milkshake.svg',6501*.03*2,c),26*2,14*2,0 if look=='fell' else .35); word(im,"SHAKES THE WHOLE COW",27,46,17,c,align='l')
    word(im,"RANDOM",130,779,18,c,align='r'); word(im,"CLEAR",328,779,18,c,align='r'); px=im.load()
    for i in range(8):
        y=79*i; word(im,"RATE",295,168+y,12.5,INK); word(im,"DEPTH",349,168+y,12.5,INK); word(im,str(i+1),306,119+y,18,INK)
        for yy in range(int((116+y)*2),int((170+y)*2)):
            for x,k,a in ((637,0,.28),(638,0,.18),(639,255,.30)): px[x,yy]=tuple(int(v+(k-v)*a) for v in px[x,yy])
    return im
