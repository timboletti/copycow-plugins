"""Neuer Look ohne Rendern: faerbt das fertige Gehaeusebild um. Ein paar Sekunden statt Minuten.
  python3 werkzeug/umfaerben.py buck-it      schreibt die Bilder in den aktuellen Ordner
Liest design/layout_geraet.json (wo Platten, Regler, Lampen, Schrauben sitzen) und Assets/metall.jpg. Farben je Fassung stehen in V:
plate = Platten, body = Gehaeuse, acc = Akzent fuer Lampen, Taster, Zeiger, knob = leichter Farbstich der Regler.
Die Schrauben verschwinden, die Plakette bleibt silbern. Masse und Bildnamen sind auf BUCK-IT eingestellt, je Plugin anpassen.
Entstanden am Mockup "Copycow BUCK-IT slick Mockup". Braucht numpy, Pillow, opencv nicht."""
import json,numpy as np,colorsys
from PIL import Image,ImageDraw,ImageFilter
import sys
R=sys.argv[1].rstrip('/')+'/'; C=json.load(open(R+'design/layout_geraet.json')); W,H=2320,1850
V={'nacht':dict(plate=(42,49,72),body=(25,31,49),acc=(255,196,61),bs=.8,knob=(.90,.95,1.13)),
   'graphit':dict(plate=(66,66,72),body=(34,34,38),acc=(255,84,46),bs=.0,knob=(1,1,1.02)),
   'aubergine':dict(plate=(62,44,72),body=(38,25,47),acc=(255,170,92),bs=.7,knob=(1.03,.94,1.10))}
im=np.asarray(Image.open(R+'Assets/metall.jpg').convert('RGB')).astype(np.float32)
def M(f,blur=1.2): m=Image.new('L',(W,H),0); f(ImageDraw.Draw(m)); return np.asarray(m.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32)[...,None]/255
c=lambda d,x,y,r:d.ellipse([2*(x-r),2*(y-r),2*(x+r),2*(y+r)],fill=255)
# Schrauben weg: jede Zeile bekommt, was ein Stueck weiter innen auf derselben Hoehe liegt
src=im.copy()
for x,y,_ in C['screws']:
    p=next(p for p in C['plates'] if p[0]<=x<=p[0]+p[2] and p[1]<=y<=p[1]+p[3]); s=1 if x<p[0]+p[2]/2 else -1; X,Y,r=int(2*x),int(2*y),42; x0,x1=max(X-r,2*p[0]+5),min(X+r,2*(p[0]+p[2])-5); y0,y1=max(Y-r,2*p[1]+5),min(Y+r,2*(p[1]+p[3])-5)
    e=X+s*r; row=src[y0:y1,min(e,e+s*36):max(e,e+s*36)].mean(1,keepdims=True); d=s*r; fill=row+np.clip(src[y0:y1,x0+2*d:x1+2*d]-src[y0:y1,x0+2*d:x1+2*d].mean(1,keepdims=True),-9,9)
    yy,xx=np.mgrid[y0:y1,x0:x1]; a=np.clip((r-np.hypot(xx-X,yy-Y))/10,0,1)[...,None]; im[y0:y1,x0:x1]=src[y0:y1,x0:x1]*(1-a)+fill*a
plates=M(lambda d:[d.rounded_rectangle([2*x,2*y,2*(x+w),2*(y+h)],10,fill=255) for x,y,w,h in C['plates']])
kn=M(lambda d:[c(d,x,y,r+.5) for x,y,r in C['knobs']]); bt=M(lambda d:[c(d,x,y,r+4) for x,y,r in C['buttons']]); btred=M(lambda d:[c(d,x,y,26) for x,y,r in C['buttons']]); led=M(lambda d:[c(d,x,y,r+1.5) for x,y,r in C['leds']])
b=C['badge']; keep=M(lambda d:[d.rounded_rectangle([2*b[0]-2,2*b[1]-2,2*(b[0]+b[2])+2,2*(b[1]+b[3])+2],16,fill=255)]+[c(d,x,y,r+2) for x,y,r,_ in C['minis']])
sc=M(lambda d:[d.rounded_rectangle([2*(x-17),2*(y-17),2*(x+w+17),2*(y+h+17)],26,fill=255) for x,y,w,h in [C['screen']]+C['screens']])
lum=lambda a:(a@np.array([.299,.587,.114],np.float32))[...,None]
def plate(a,v): t=lum(a)/172; return np.clip(np.array(v['plate'],np.float32)*np.power(t,1.75)*1.0,0,255)
def red2acc(a,v):
    s=(a.max(-1,keepdims=True)-a.min(-1,keepdims=True)); w=np.clip(s/70,0,1); m=np.clip(a.max(-1,keepdims=True)/255*1.35,0,1); g=a.min(-1,keepdims=True)
    return a*(1-w)+(np.array(v['acc'],np.float32)*m*.92+g*.35)*w
def run(name,v):
    L=lum(im); chips=np.clip((L-105)/40,0,1)*np.clip(1-(im.max(-1,keepdims=True)-im.min(-1,keepdims=True)-14)/22,0,1)
    base=np.array(v['body'],np.float32)*np.power(np.clip(L/46,0,4),.8); body=base*(1-chips)+(im*.72)*chips
    o=body*(1-plates)+plate(im,v)*plates
    o=o*(1-sc)+(lum(im)*.8+np.array(v['body'],np.float32)*.16)*sc
    k=np.clip(im*np.array(v['knob'],np.float32)*.92,0,255); o=o*(1-kn)+k*kn; o=o*(1-bt)+red2acc(im,v)*bt; o=o*(1-led)+red2acc(im,v)*.62*led
    kb=im*.93; o=o*(1-keep)+red2acc(kb,v)*keep
    Image.fromarray(np.clip(o,0,255).astype(np.uint8)).save(f'{name}.jpg',quality=88)
    for f,h,r in (('nase',82,64),('nase2',51,40)):
        n=np.asarray(Image.open(R+f'Assets/{f}.jpg').convert('RGB')).astype(np.float32); z=n.shape[0]//7; yy,xx=np.mgrid[0:n.shape[0],0:n.shape[1]]; d=np.hypot(xx%z-z/2+.5,yy%z-z/2+.5)/(z/2)*h; m=np.clip((d-(r+1.2))/2,0,1)[...,None]
        q=np.clip(n*np.array(v['knob'],np.float32),0,255)*(1-m)+plate(n,v)*m; Image.fromarray(np.clip(q,0,255).astype(np.uint8)).resize((z*7*(1 if f=='nase2' else 1),)*2).save(f'{name}-{f}.jpg',quality=86)
for k,v in V.items(): run(k,v)

# Display aus dem echten Plugin-Bild: eine Farbe, Weiss und kuehles Grau
SH=np.asarray(Image.open(R+'docs/screenshots/metall.png').convert('RGB')).astype(np.float32)
BG={'nacht':(7,11,22),'graphit':(8,8,10),'aubergine':(13,8,19)}
def disp(a,v,bg):
    x=a/255; mx=x.max(-1); mn=x.min(-1); sat=(mx-mn)/np.maximum(mx,1e-3); r,g,b=x[...,0],x[...,1],x[...,2]
    warm=np.clip((np.minimum(r,g*1.25)-b)*3/np.maximum(mx,.05),0,1); pink=np.clip((r-g-.1)*3,0,1)*np.clip((r-.25)*4,0,1)*(1-warm); acc=np.maximum(warm,pink)[...,None]
    t=np.clip((mx-.115)/.885,0,1)[...,None]; mint=np.clip((g-r-.1)*3,0,1)[...,None]
    cool=np.array([226,230,240],np.float32)*np.clip(t*(.72+.4*mint),0,1); A=np.array(v['acc'],np.float32)*np.clip(t*1.02,0,1)
    return np.clip(np.array(bg,np.float32)*(1-t*.8)+cool*(1-acc)+A*acc,0,255)
for k,v in V.items():
    for n,(x,y,w,h) in dict(d=(43,133,998,244),m=(1083,133,34,244)).items(): Image.fromarray(disp(SH[2*y:2*(y+h),2*x:2*(x+w)],v,BG[k]).astype(np.uint8)).save(f'{k}-{n}.jpg',quality=92)
