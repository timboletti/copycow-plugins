"""Neuer Look ohne Rendern: faerbt die fertigen Bilder eines Plugins um. Sekunden statt Minuten.
  python3 werkzeug/umfaerben.py buck-it graphit c0f5d407 ZIEL
Holt die alten silbernen Bilder aus dem genannten Git-Stand (metall, holz, fell, an, nase, nase2) und schreibt die neuen nach ZIEL.
design/layout_geraet.json sagt, wo Platten, Regler, Lampen, Schrauben und Lederstuecke sitzen. Farben stehen in V:
plate Platten, body Lack, acc Akzent (Lampen, Taster, Naht, Fellflecken), wood Holz, fur Fell, knob leichter Farbstich der Regler.
Die Schrauben verschwinden, die Plakette bleibt silbern. Bilder in doppelter Groesse des Layouts. Braucht numpy und Pillow."""
import io,json,subprocess,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
PLUG,FARBE,STAND,ZIEL=sys.argv[1].rstrip('/'),sys.argv[2],sys.argv[3],sys.argv[4]
V={'nacht':dict(plate=(42,49,72),body=(25,31,49),acc=(255,196,61),wood=(46,52,70),fur=(38,45,66),knob=(.90,.95,1.13)),
   'graphit':dict(plate=(66,66,72),body=(34,34,38),acc=(255,90,48),wood=(62,59,59),fur=(40,40,44),knob=(1,1,1.02)),
   'aubergine':dict(plate=(62,44,72),body=(38,25,47),acc=(255,174,96),wood=(60,46,66),fur=(50,36,58),knob=(1.03,.94,1.10))}
v=V[FARBE]; C=json.load(open(PLUG+'/design/layout_geraet.json')); W,H=2*C['w'],2*C['h']; A=lambda k:np.array(v[k],np.float32)
def alt(n):
    b=subprocess.run(['git','show',f'{STAND}:{PLUG}/Assets/{n}.jpg'],capture_output=True).stdout; return np.asarray(Image.open(io.BytesIO(b)).convert('RGB')).astype(np.float32) if b else None
def neu(n,a): Image.fromarray(np.clip(a,0,255).astype(np.uint8)).save(f'{ZIEL}/{n}.jpg',quality=90,subsampling=0)
def M(f,blur=1.2): m=Image.new('L',(W,H),0); f(ImageDraw.Draw(m)); return np.asarray(m.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32)[...,None]/255
c=lambda d,x,y,r:d.ellipse([2*(x-r),2*(y-r),2*(x+r),2*(y+r)],fill=255); q=lambda d,x,y,w,h,g,r:d.rounded_rectangle([2*(x-g),2*(y-g),2*(x+w+g),2*(y+h+g)],r,fill=255)
lum=lambda a:(a@np.array([.299,.587,.114],np.float32))[...,None]; sat=lambda a:a.max(-1,keepdims=True)-a.min(-1,keepdims=True)
def schrauben(im):   # jede Zeile bekommt, was ein Stueck weiter innen auf derselben Hoehe liegt
    src=im.copy()
    for x,y,_ in C.get('screws',[]):
        p=next(p for p in C['plates'] if p[0]<=x<=p[0]+p[2] and p[1]<=y<=p[1]+p[3]); s=1 if x<p[0]+p[2]/2 else -1; X,Y,r=int(2*x),int(2*y),42; x0,x1=max(X-r,2*p[0]+5),min(X+r,2*(p[0]+p[2])-5); y0,y1=max(Y-r,2*p[1]+5),min(Y+r,2*(p[1]+p[3])-5)
        d=s*r; e=X+d; row=src[y0:y1,min(e,e+s*36):max(e,e+s*36)].mean(1,keepdims=True); z=src[y0:y1,x0+2*d:x1+2*d]; fill=row+np.clip(z-z.mean(1,keepdims=True),-9,9)
        yy,xx=np.mgrid[y0:y1,x0:x1]; a=np.clip((r-np.hypot(xx-X,yy-Y))/10,0,1)[...,None]; im[y0:y1,x0:x1]=src[y0:y1,x0:x1]*(1-a)+fill*a
    return im
platte=lambda a:np.clip(A('plate')*np.power(lum(a)/172,1.75),0,255)
def rot(a,hell=1.35): w=np.clip(sat(a)/70,0,1); m=np.clip(a.max(-1,keepdims=True)/255*hell,0,1); return a*(1-w)+(A('acc')*m*.92+a.min(-1,keepdims=True)*.35)*w
def lack(a): L=lum(a); chip=np.clip((L-105)/40,0,1)*np.clip(1-(sat(a)-14)/22,0,1); return A('body')*np.power(np.clip(L/46,0,4),.8)*(1-chip)+a*.72*chip
def holz(a): L=lum(a); return A('wood')*np.power(np.clip(L/118,0,2.2),2.1)
def fell(a):
    fl=np.clip((sat(a)-42)/46,0,1); L=lum(a); hell=A('fur')*np.power(np.clip(L/205,0,1.3),2.2); fleck=A('acc')*.68*np.power(np.clip(L/70,0,1.5),1.1); o=hell*(1-fl)+fleck*fl
    pm=M(lambda d:[q(d,x,y,w,h,1,14) for x,y,w,h in C.get('patches',[])]); naht=np.clip((L-172)/28,0,1)*np.clip((95-sat(a))/40,0,1); leder=np.array([30,29,31],np.float32)*np.power(np.clip(L/150,0,1.6),1.6); return o*(1-pm)+(leder*(1-naht)+A('acc')*.9*naht)*pm
plates=M(lambda d:[q(d,*p,0,10) for p in C['plates']]); kn=M(lambda d:[c(d,x,y,r+.5) for x,y,r in C['knobs']]); bt=M(lambda d:[c(d,x,y,r+4) for x,y,r in C['buttons']]); led=M(lambda d:[c(d,x,y,r+1.5) for x,y,r in C['leds']])
bd=M(lambda d:q(d,*C['badge'],0,14)); keep=M(lambda d:[c(d,x,y,r+.8) for x,y,r,_ in C['minis']]); sc=M(lambda d:[q(d,*s,17,26) for s in [C['screen']]+C.get('screens',[])])
def geraet(im,grund,an=False):
    im=schrauben(im); o=grund(im); o=o*(1-plates)+platte(im)*plates; o=o*(1-sc)+(lum(im)*.8+A('body')*.16)*sc
    o=o*(1-kn)+np.clip(im*A('knob')*.92,0,255)*kn; o=o*(1-bt)+rot(im)*bt; o=o*(1-led)+rot(im)*(1 if an else .62)*led; o=o*(1-bd)+(lum(im)*.7+im*.3)*.93*bd; return o*(1-keep)+rot(im*.93)*keep
for n,g in (('metall',lack),('holz',holz),('fell',fell),('an',lack)):
    if (a:=alt(n)) is not None: neu(n,geraet(a,g,n=='an'))
# Raeder mit Nase: 7 x 7 Bilder, aussen herum Platte. Halbe Kantenlaenge und Radius des Rads
for n,h,r in (('nase',82,64),('nase2',51,40)):
    if (a:=alt(n)) is None: continue
    z=a.shape[0]//7; yy,xx=np.mgrid[0:a.shape[0],0:a.shape[1]]; d=np.hypot(xx%z-z/2+.5,yy%z-z/2+.5)/(z/2)*h; m=np.clip((d-(r+1.2))/2,0,1)[...,None]; neu(n,np.clip(a*A('knob'),0,255)*(1-m)+platte(a)*m)
