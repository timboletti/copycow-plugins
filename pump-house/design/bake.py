# Baut aus den gerenderten Geraeten die Grafiken je Plugin und Look: Grundbild (aus) und Zustaende (an, unten). Siehe README.md
import json,io,re,sys,cairosvg,numpy as np
from PIL import Image,ImageDraw,ImageFont,ImageFilter
Z=2
exec(open('layouts.py').read())
WHITE,BLACK,CREAM='#ffffff','#111111','#f6ecd0'
LOOKS=(('metal',''),('wood','_holz'),('fur','_fell'))
import os
LOOKS=[l for l in LOOKS if os.path.exists(f'f_time{l[1]}_b.png')]      # nur, was schon gerendert ist
PRE=sys.argv[1] if len(sys.argv)>1 else 'f'        # 'd' = Entwurf in halber Aufloesung
def svg(p,w,col=None):
    t=open(p).read()
    if col: t=t.replace('#ffffff',col)
    return Image.open(io.BytesIO(cairosvg.svg2png(bytestring=t.encode(),output_width=round(w*Z)))).convert('RGBA')
def label(im,x,y,t,size,col='#14110f',anchor='mm',font='bille.ttf',edge=1,optical=False):
    l=Image.new('RGBA',im.size,(0,0,0,0)); d=ImageDraw.Draw(l); f=ImageFont.truetype(font,round(size*Z)); y*=Z
    if optical:                                    # Mitte der sichtbaren Schrift statt der Zeile, am Bild gemessen
        t0=Image.new('L',(600,300)); ImageDraw.Draw(t0).text((300,150),t,font=f,fill=255,anchor=anchor,stroke_width=edge); b=t0.point(lambda v:255*(v>127)).getbbox()
        y+=150-(b[1]+b[3])/2; x+=(300-(b[0]+b[2])/2)/Z if anchor[0]=='m' else 0
    d.text((x*Z,y),t,font=f,fill=col,anchor=anchor,stroke_width=edge,stroke_fill=col); im.alpha_composite(l)
def face(im,title,sub,col):
    w=float(re.search(r'viewBox="\S+ \S+ (\S+)',open(title).read())[1])*.054      # 54 px = 1000 Einheiten
    im.alpha_composite(svg(title,w,col),(40*Z,25*Z)); label(im,40,83,sub,27,col,'lm')
    k=svg('kopf.svg',174); e=Image.merge('RGBA',[Image.new('L',k.size,255)]*3+[k.getchannel('A').point(lambda v:int(v*.55))])
    im.alpha_composite(e,(718*Z,37*Z)); im.alpha_composite(k,(718*Z,36*Z))
    label(im,88,FY,'SIZE',22,col,'rm',optical=True); label(im,463,FY,'LOOKS',22,col,'rm',optical=True)
    for x,t,s in((108,'-',17),(140,'+',17),(483,'1',15),(515,'2',15),(547,'3',15)): label(im,x,FY,t,s,CREAM,font='Heavitas.ttf',edge=0,optical=True)
def build(name,title,sub,labels,cols,out):
    L=json.load(open(f'layout_{name}.json')); sz=(L['w']*Z,L['h']*Z)
    m=Image.new('L',sz,0); m2=m.copy(); c=lambda i,x,y,r:ImageDraw.Draw(i).ellipse([(x-r)*Z,(y-r)*Z,(x+r)*Z,(y+r)*Z],fill=255)
    for x,y,r in L['buttons']: c(m,x,y,47)
    for x,y in L['toggles']: c(m,x,y,48)
    for x,y,r in L['leds']: c(m2,x,y,12)
    m=Image.fromarray(np.maximum(np.array(m.filter(ImageFilter.GaussianBlur(6))),np.array(m2.filter(ImageFilter.GaussianBlur(5)))))
    for (look,suffix),col in zip(LOOKS,cols):
        ims={}
        for s in 'ab':
            im=Image.open(f"{PRE}_{name}{suffix}_{s}.png").convert('RGBA')
            if PRE=='d': im=im.resize(sz,Image.LANCZOS)
            assert im.size==sz
            if s=='b':
                g=Image.new('RGBA',sz)
                for x,y,r in L['leds']: ImageDraw.Draw(g).ellipse([(x-13.5)*Z,(y-13.5)*Z,(x+13.5)*Z,(y+13.5)*Z],fill=(255,40,20,110))
                im=Image.alpha_composite(im,g.filter(ImageFilter.GaussianBlur(13)))
            for l in labels: label(im,*l)
            face(im,title,sub,col); ims[s]=im
        o=f"{out}_{look}"
        bg=Image.new('RGBA',sz,(20,20,21,255)); bg.alpha_composite(ims['a']); bg.convert('RGB').save(o+'_off.jpg',quality=92,subsampling=0)
        a=np.array(ims['b']); a[...,3]=np.array(m); a[a[...,3]==0]=0; Image.fromarray(a).save(o+'_on.png')
G,M,K=28,25,22
R=lambda y,xs,ts:[(x,y,t,s) for x,(t,s) in zip(xs,ts)]
build('time','titel_time.svg','UDDERLY RHYTHMIC',R(L1,c6,(('AMOUNT',G),('SKEW',G),('RATE',G),('FREE',K),('PHASE',M),('SMOOTH',M)))+[(c6[3],R1-62,'SYNC',K)]+R(L2,(c6[0],c6[1],480,c6[4],c6[5]),(('LOW CUT',M),('HIGH CUT',M),('RANDOM',K),('OUTPUT',K),('ON',K))),(WHITE,BLACK,BLACK),'pump')
