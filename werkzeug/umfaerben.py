"""Neuer Look ohne Rendern: faerbt die fertigen Bilder eines Plugins um. Sekunden statt Minuten.
  python3 werkzeug/umfaerben.py buck-it graphit c0f5d407 ZIEL
Holt die alten silbernen Bilder aus dem genannten Git-Stand (metall, holz, fell, an, nase, nase2) und schreibt die neuen nach ZIEL.
design/layout_geraet.json sagt, wo Platten, Regler, Lampen, Schrauben und Lederstuecke sitzen. Farben stehen in V:
plate Platten, body Lack, acc Akzent (Lampen, Taster, Naht, Fellflecken), wood Holz, fur Fell, knob leichter Farbstich der Regler.
plates und buttons: eigene Toene fuer die ersten Platten und Taster, der Reihe nach (RUMP-SHOT: Clap, Snare, Rim).
Die Schrauben verschwinden, die Plakette bleibt silbern. Bilder in doppelter Groesse des Layouts. Braucht numpy und Pillow."""
import io,json,subprocess,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
PLUG,FARBE,STAND,ZIEL=sys.argv[1].rstrip('/'),sys.argv[2],sys.argv[3],sys.argv[4]; LADE=sys.argv[5:]==['schublade']   # schublade: die Bilder von MILK-SHAKE (ms_metall ...) nach layout_schublade.json
V={'nacht':dict(plate=(42,49,72),body=(25,31,49),acc=(255,196,61),wood=(46,52,70),fur=(38,45,66),knob=(.90,.95,1.13)),
   'graphit':dict(plate=(66,66,72),body=(34,34,38),acc=(255,90,48),wood=(62,59,59),fur=(40,40,44),knob=(1,1,1.02)),
   'weide':dict(plate=(47,66,56),body=(13,40,29),acc=(255,52,40),wood=(31,70,48),fur=(10,34,24),knob=(.98,1.01,1),plates=[(74,102,88)]*3+[(64,89,77)]*4,ruhig=1,rand=4,buttons=[(228,190,34),(255,118,180),(255,140,44)],fleck=(16,56,39),naht=(190,196,178),schraube=34),
   'eis':dict(plate=(178,196,213),body=(104,131,160),acc=(255,136,52),wood=(142,163,183),fur=(222,230,237),knob=(.90,1,1.07),plates=[(203,214,224),(195,208,221)]+[(203,214,224)]*6,ruhig=1,rand=4,fleck=(104,134,164),naht=(214,226,236),leder=(44,60,80),schraube=34,hell=(.95,108,.8)),   # hell: Exponent der Platten, Helligkeit des alten Lacks, Exponent des Lacks
   'lila':dict(plate=(86,66,112),body=(33,17,54),acc=(255,48,44),wood=(62,38,92),fur=(27,14,44),knob=(1.01,.98,1.04),plates=[(92,71,119)]*5+[(80,61,105)]*4,ruhig=1,rand=4,fleck=(70,40,108),naht=(196,180,214),schraube=34,quelle=(118,165),bunt=1,kante=9),   # quelle: so hell sind Lack und Holz im alten Bild, wenn der neue Look dunkler wird. bunt: altes Fell ist schwarzweiss. kante: Schrauben reichen bis an den Plattenrand
   'minze':dict(plate=(156,200,177),body=(27,64,50),acc=(255,128,98),wood=(34,72,56),fur=(20,46,36),knob=(.96,1.02,.99),plates=[(176,216,195)]*3+[(156,200,177)]*6,pexp=1.15,ruhig=1,rand=4,buttons=[(40,226,196),(158,120,255),(255,206,50)]+[(255,100,66)]*5,leds=[(40,226,196)]*2+[(170,130,255)]*2+[(255,206,50)]*2,fleck=(62,104,84),naht=(196,216,204),leder=(24,44,36),schraube=30,quelle=(128,100),bunt=1),   # TRI-MOO: Bull, Cow, Calf in ihren Farben aus dem Display. leds: eigene Toene fuer die ersten Lampen
   'aubergine':dict(plate=(62,44,72),body=(38,25,47),acc=(255,174,96),wood=(60,46,66),fur=(50,36,58),knob=(1.03,.94,1.10))}
v=V[FARBE]; v=dict(v,plates=v['plates'][:1]*8,buttons=[],leds=[]) if LADE and 'leds' in v else v; HELL=v.get('hell'); KALT=np.array(v.get('kalt',[.95,1.02,1.09]) if HELL else [1,1,1],np.float32); C=json.load(open(PLUG+('/design/layout_schublade.json' if LADE else '/design/layout_geraet.json'))); W,H=2*C['w'],2*C['h']; A=lambda k:np.array(v[k],np.float32)
def alt(n):
    b=subprocess.run(['git','show',f'{STAND}:{PLUG}/Assets/{"ms_" if LADE else ""}{n}.jpg'],capture_output=True).stdout; return np.asarray(Image.open(io.BytesIO(b)).convert('RGB')).astype(np.float32) if b else None
def neu(n,a): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{ZIEL}/{"ms_" if LADE else ""}{n}.jpg',quality=90,subsampling=0)
def M(f,blur=1.2): m=Image.new('L',(W,H),0); f(ImageDraw.Draw(m)); return np.asarray(m.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32)[...,None]/255
c=lambda d,x,y,r:d.ellipse([2*(x-r),2*(y-r),2*(x+r),2*(y+r)],fill=255); q=lambda d,x,y,w,h,g,r:d.rounded_rectangle([2*(x-g),2*(y-g),2*(x+w+g),2*(y+h+g)],r,fill=255)
lum=lambda a:(a@np.array([.299,.587,.114],np.float32))[...,None]; sat=lambda a:a.max(-1,keepdims=True)-a.min(-1,keepdims=True)
def schrauben(im):   # jede Zeile bekommt, was ein Stueck weiter innen auf derselben Hoehe liegt
    src=im.copy()
    for x,y,*_ in C.get('screws',[]):
        p=next(p for p in C['plates'] if p[0]<=x<=p[0]+p[2] and p[1]<=y<=p[1]+p[3]); s=1 if x<p[0]+p[2]/2 else -1; X,Y,r=int(2*x),int(2*y),v.get('schraube',42); x0,x1=max(X-r,2*p[0]+5),min(X+r,2*(p[0]+p[2])-5); y0,y1=max(Y-r,2*p[1]+5),min(Y+r,2*(p[1]+p[3])-5)
        d=s*r; e=X+d; row=src[y0:y1,min(e,e+s*36):max(e,e+s*36)].mean(1,keepdims=True); z=src[y0:y1,x0+2*d:x1+2*d]; fill=row+np.clip(z-z.mean(1,keepdims=True),-9,9)
        if 'ruhig' in v:   # nahtlos: der Unterschied am Rand laeuft wie eine gespannte Haut nach innen aus
            yy,xx=np.mgrid[y0:y1,x0:x1]; kopf=yy-2*p[1]; nah=np.hypot(xx-X,yy-Y); alt_=src[y0:y1,x0:x1]
            if 'kante' in v: oben=(np.clip((37-nah)/6,0,1)*(kopf<=v['kante']))[...,None]; alt_=alt_*(1-oben)+fill*oben   # am Plattenrand Zeile fuer Zeile fuellen
            innen=((nah<r-3)&(kopf>v.get('kante',-99)))[...,None]; d=np.where(innen,0,alt_-fill).astype(np.float32)
            for _ in range(2500): p=np.pad(d,((1,1),(1,1),(0,0)),'edge'); d=np.where(innen,(p[2:,1:-1]+p[:-2,1:-1]+p[1:-1,2:]+p[1:-1,:-2])/4,d)   # an der Plattenkante offen
            im[y0:y1,x0:x1]=np.where(innen,fill+d,alt_); continue
        yy,xx=np.mgrid[y0:y1,x0:x1]; a=np.clip((r-np.hypot(xx-X,yy-Y))/v.get('rand',10),0,1)[...,None]; im[y0:y1,x0:x1]=src[y0:y1,x0:x1]*(1-a)+fill*a
    return im
platte=lambda a,t=None:np.clip((A('plate') if t is None else t)*np.power(np.clip(lum(a),0,255)/172,HELL[0] if HELL else v.get('pexp',1.75)),0,255)
def rot(a,hell=1.35,t=None):
    t=A('acc') if t is None else t; w=np.clip(sat(a)/70,0,1); m=np.clip(a.max(-1,keepdims=True)/255*hell,0,1); return a*(1-w)+(t*m*.92+a.min(-1,keepdims=True)*.35)*w
def lack(a):
    L=lum(a)
    if 'quelle' in v: h=v['quelle'][0]; chip=np.clip((L-h-28)/40,0,1)*np.clip(1-(sat(a)-4)/12,0,1); return A('body')*np.power(np.clip(L/h,0,1.7),1.1)*(1-chip)+a*.5*chip
    if HELL: chip=np.clip(1-(sat(a)-26)/22,0,1)*np.clip((225-L)/30,0,1); return A('body')*np.power(np.clip(L/HELL[1],0,1)+.45*np.tanh(np.clip(L/HELL[1]-1,0,9)/.9),HELL[2])*(1-chip)+lum(a)*.95*KALT*chip
    chip=np.clip((L-105)/40,0,1)*np.clip(1-(sat(a)-14)/22,0,1); return A('body')*np.power(np.clip(L/46,0,4),.8)*(1-chip)+a*.72*chip
def holz(a):
    L=lum(a)
    if 'quelle' in v: return A('wood')*np.power(np.clip(L/v['quelle'][1],0,1.6),2.1)
    return A('wood')*(np.clip(L/125,0,1)+.36*np.tanh(np.clip(L/125-1,0,9)/.7) if HELL else np.power(np.clip(L/118,0,2.2),2.1))
def fell(a):
    fl=np.clip((sat(a)-42)/46,0,1); L=lum(a); hell=A('fur')*np.power(np.clip(L/205,0,1.3),1 if HELL else 2.2); fleck=(A('fleck') if 'fleck' in v else A('acc')*.68)*np.power(np.clip(L/(118 if HELL else 70),0,1.5),1.1); o=hell*(1-fl)+fleck*fl
    if 'bunt' in v:   # Schwarz wird fur, Weiss wird fleck, die Haare bleiben
        t=np.clip((L-60)/60,0,1); o=A('fur')*(.75+np.clip(L,0,60)/60*.7)*(1-t)+A('fleck')*np.power(np.clip(L/175,0,1.4),1.5)*t
    pm=M(lambda d:[q(d,x,y,w,h,1,14) for x,y,w,h in C.get('patches',[])]); naht=np.clip((L-172)/28,0,1)*np.clip((95-sat(a))/40,0,1); leder=np.array(v.get('leder',(30,29,31)),np.float32)*np.power(np.clip(L/150,0,1.6),1.6); return o*(1-pm)+(leder*(1-naht)+A('naht' if 'naht' in v else 'acc')*.9*naht)*pm
plates=M(lambda d:[q(d,*p,0,10) for p in C['plates']]); kn=M(lambda d:[c(d,x,y,r+.5) for x,y,r in C['knobs']]); bt=M(lambda d:[c(d,x,y,r+min(4,r*.16)) for x,y,r in C['buttons']]); led=M(lambda d:[c(d,x,y,r+1.5) for x,y,r in C['leds']])
bd=M(lambda d:'badge' in C and q(d,*C['badge'],0,14)); keep=M(lambda d:[c(d,x,y,r+.8) for x,y,r,_ in C.get('minis',[])]); sc=M(lambda d:[q(d,*s,17,26) for s in ([C['screen']] if 'screen' in C else [])+C.get('screens',[])])
def toene(liste,formen,grund):   # Bild, das an jeder Stelle den passenden Ton hat
    o=np.empty((H,W,3),np.float32); o[:]=A(grund)
    for t,(x,y,w,h) in zip(v.get(liste,[]),formen): o[int(2*y):int(2*(y+h)),int(2*x):int(2*(x+w))]=t
    return o
plT=toene('plates',C['plates'],'plate'); btT=toene('buttons',[(x-r-6,y-r-6,2*r+12,2*r+12) for x,y,r in C['buttons']],'acc')
ledT=toene('leds',[(x-r-6,y-r-6,2*r+12,2*r+12) for x,y,r in C['leds']],'acc')
btD=np.ones((H,W,1),np.float32)   # Taster mit eigenem Ton sind aus deutlich dunkler
for x,y,r in C['buttons'][:len(v.get('buttons',[]))]: btD[int(2*(y-r-6)):int(2*(y+r+6)),int(2*(x-r-6)):int(2*(x+r+6))]=v.get('aus',.42)
kipp=lambda an:M(lambda d:[(c(d,x,y,30.5),q(d,x-8,y if an else y-42,16,42,0,14)) for x,y in C.get('toggles',[])],2)
fen=M(lambda d:[q(d,*s[:4],6,12) for s in C.get('fenster',[])])
def weich(a,z=16,n=8):   # grosser Weichzeichner fuer Kommazahlen: verkleinern, glaetten, vergroessern
    k=np.exp(-(np.arange(-n,n+1)/2.8)**2/2); k/=k.sum(); m=np.asarray(Image.fromarray(a.astype(np.float32)).resize((a.shape[1]//z,a.shape[0]//z),Image.BOX))
    for ax in (0,1): m=np.apply_along_axis(lambda r:np.convolve(np.pad(r,n,'edge'),k,'valid'),ax,m)
    return np.asarray(Image.fromarray(m.astype(np.float32)).resize((a.shape[1],a.shape[0]),Image.BICUBIC))
schr=M(lambda d:[c(d,x,y,17) for x,y,*_ in C.get('screws',[])],2)
mal={}   # je Platte der Ausgleich aus dem ersten Bild, damit auch das Licht-Bild (an, nur in Teilen gefuellt) genau passt
def ruhe(L):   # ruhig: grosse Flecken im Metall ausgleichen, der Buerstenstrich bleibt. Dazu ueberall derselbe weiche Schein von oben. Nur fuer Platten mit eigenem Ton
    o=L.copy(); frei=1-np.maximum(np.maximum(kn,bt),schr)[...,0]
    for x,y,w,h in C['plates'][:len(v.get('plates',[]))]:
        S=np.s_[int(2*y):int(2*(y+h)),int(2*x):int(2*(x+w))]; l,f=L[S][...,0],frei[S]; b=weich
        g=np.clip(b(l*f)/np.maximum(b(f),.02),40,255); yy,xx=np.mgrid[0:l.shape[0],0:l.shape[1]]; yy=yy/l.shape[0]; xx=xx/l.shape[1]
        ziel=176-40*yy+20*np.exp(-((xx+.35*yy-.42)/.24)**2); k=v['ruhig']; o[S]=(l*mal.setdefault((x,y),np.power(ziel/g,k)))[...,None]
    return o
def lampen(o,an):   # Taster und Laempchen werden immer neu gezeichnet: gewoelbte Kappe mit Glanz, der Chromring bleibt sauber. Nur umgefaerbt sehen sie flach und schmutzig aus (Tim, 31.12.2026)
    if not v.get('lampen',1): return o
    def kappe(x,y,R,t,rille):
        X,Y,n=2*x,2*y,int(R+rille+4); x0,y0=int(X)-n,int(Y)-n; S=np.s_[y0:y0+2*n,x0:x0+2*n]; yy,xx=np.mgrid[y0:y0+2*n,x0:x0+2*n]; u,w=(xx+.5-X)/R,(yy+.5-Y)/R; d=np.hypot(u,w); t=np.array(t,np.float32)/255; e=lambda r,s=1.:np.clip((r-d)*R/s+.5,0,1)[...,None]; g=lambda a,b,s:np.exp(-((u-a)**2+(w-b)**2)/s)[...,None]
        rand=np.clip(d,0,1)[...,None]
        if an: k=t*(1-.42*rand**5); k=k+(np.power(t,.38)-k)*(.66*g(0,.12,.34)+.12*g(0,.6,.12)); k=k*(1-.10*np.clip(-w,0,1)[...,None])
        else: tief=np.power(t,1.5)*.50; k=tief*(1.12-.62*rand**3); k=k+t*(.34*g(.18,.62,.16)+.16*g(-.25,-.3,.35))
        bogen=np.clip((.86-d)/.05,0,1)*np.clip((np.hypot(u,w-.42)-.98)/.10,0,1)*np.clip(1-(w+.86)/.62,0,1); k=k+(1-k)*(bogen*(.50 if an else .34))[...,None]   # weicher Bogen vom Licht oben
        k=k+(1-k)*.9*np.exp(-(((u+.34)/.17)**2+((w+.56+.35*(u+.34))/.075)**2))[...,None]
        a=o[S]; a=a*(1-e(1+rille/R,1.5))+np.array([12,16,14],np.float32)*e(1+rille/R,1.5); o[S]=a*(1-e(1))+np.clip(k,0,1)*255*e(1)
    for i,(x,y,r) in enumerate(C['buttons']): b=v.get('buttons',[]); kappe(x,y,r*1.70,b[i] if i<len(b) else v['acc'],min(3,r*.12))
    for i,(x,y,r) in enumerate(C['leds']): b=v.get('leds',[]); kappe(x,y,r*1.72,b[i] if i<len(b) else v['acc'],3.5)
    return o
def geraet(im,grund,an=False):
    eben=schrauben(ruhe(lum(im)))*np.ones(3,np.float32) if 'ruhig' in v else None   # erst das Licht ausgleichen, dann die Schrauben fuellen, so bleibt keine Naht
    im=schrauben(im); o=grund(im); o=o*(1-plates)+platte(im if eben is None else eben,plT)*plates; kp=kipp(an); o=o*(1-kp)+lum(im)*.82*KALT*kp; both=np.maximum(sc,fen); o=o*(1-both)+(lum(im)*.8+(np.array([5,8,13],np.float32) if HELL else A('body')*.16))*both
    o=o*(1-kn)+np.clip(im*A('knob')*.92,0,255)*kn; o=o*(1-bt)+rot(im,1.35,btT if an else btT*btD)*bt; o=o*(1-led)+rot(im,1.35,ledT)*(1 if an else .62)*led; o=o*(1-bd)+(lum(im)*.7+im*.3)*.93*KALT*bd; return lampen(o*(1-keep)+rot(im*.93)*keep,an)
for n,g in (('metall',lack),('holz',holz),('fell',fell),('an',lack)):
    if (a:=alt(n)) is not None: neu(n,geraet(a,g,n=='an'))
# Raeder mit Nase: 7 x 7 Bilder, aussen herum Platte. Halbe Kantenlaenge und Radius des Rads
for n,h,r in (('nase',82,64),('nase2',51,40)):
    if (a:=alt(n)) is None: continue
    z=a.shape[0]//7; yy,xx=np.mgrid[0:a.shape[0],0:a.shape[1]]; d=np.hypot(xx%z-z/2+.5,yy%z-z/2+.5)/(z/2)*h; m=np.clip((d-(r+1.2))/2,0,1)[...,None]; neu(n,np.clip(a*A('knob'),0,255)*(1-m)+platte(a)*m)
