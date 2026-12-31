"""New look without rendering: recolours the finished renders (a_, b_, milk_a_, milk_b_, nose) before make_assets.py cuts them up.
  python3 design/umfaerben.py RENDERS TARGET [orange|schwarz]     needs main.json and milk.json from layout.py in the current folder
Same formulas as werkzeug/umfaerben.py. orange: rich orange paint, black plates; schwarz: black casing, orange frames round the screens."""
import glob,json,os,sys
import numpy as np
from PIL import Image,ImageDraw,ImageFilter
SRC,DST,ART=sys.argv[1],sys.argv[2],(sys.argv+['schwarz'])[3]; os.makedirs(DST,exist_ok=True)
V=dict(plate=(68,66,66),body=(35,34,35),acc=(255,122,16),orange=(214,86,10),wood=(66,60,54),fur=(44,41,40),knob=(1,1,1.01)); A=lambda k:np.array(V[k],np.float32)
lum=lambda a:(a@np.array([.299,.587,.114],np.float32))[...,None]; sat=lambda a:a.max(-1,keepdims=True)-a.min(-1,keepdims=True)
platte=lambda a:np.clip(A('plate')*np.power(lum(a)/172,1.75),0,255)
def acc(a,hell=1.35): w=np.clip(sat(a)/70,0,1); m=np.clip(a.max(-1,keepdims=True)/255*hell,0,1); return a*(1-w)+(A('acc')*m*.95+a.min(-1,keepdims=True)*.35)*w
def lack(a):
    L=lum(a); chip=np.clip((L-105)/40,0,1)*np.clip(1-(sat(a)-40)/30,0,1); P=np.clip(L/128,0,4); c=A('orange')*np.power(P,1.25)+np.clip(P-1.05,0,1)*np.array([70,75,60],np.float32) if ART=='orange' else A('body')*np.power(P,1.15); return c*(1-chip)+(a*.6 if ART=='orange' else A('acc')*np.clip(L/190,0,1))*chip
holz=lambda a:A('wood')*np.power(np.clip(lum(a)/118,0,2.2),2.1)
class G:
    def __init__(s,C):
        s.C=C; s.W,s.H=2*C['w'],2*C['h']; M=s.M; c=lambda d,x,y,r:d.ellipse([2*(x-r),2*(y-r),2*(x+r),2*(y+r)],fill=255); q=lambda d,x,y,w,h,g,r:d.rounded_rectangle([2*(x-g),2*(y-g),2*(x+w+g),2*(y+h+g)],r,fill=255); s.q=q
        s.plates=M(lambda d:[q(d,*p,0,10) for p in C['plates']]); s.kn=M(lambda d:[c(d,x,y,r+.5) for x,y,r in C['knobs']+C.get('noses',[])]); s.bt=M(lambda d:[c(d,x,y,r*1.18+2) for x,y,r in C['buttons']]); s.led=M(lambda d:[c(d,x,y,r+1.8) for x,y,r in C['leds']])
        s.bd=M(lambda d:q(d,*C['badge'],0,14)) if 'badge' in C else 0*s.plates; s.keep=M(lambda d:[c(d,x,y,r+.8) for x,y,r,_ in C.get('minis',[])]); s.sc=M(lambda d:[q(d,*r,17,26) for r in ([C['screen']] if C['screen'] else [])+C.get('screens',[])]+[q(d,*r,9,14) for r in C.get('lcds',[])])
        s.fr=np.clip(M(lambda d:[q(d,*r,15,24) for r in ([C['screen']] if C['screen'] else [])+C.get('screens',[])])-M(lambda d:[q(d,*r,5,14) for r in ([C['screen']] if C['screen'] else [])+C.get('screens',[])]),0,1)
        def lever(d,t,down):
            x,y,k=t[:3]
            if len(t)>3: c(d,x,y,19*k); d.line([2*(x-(0 if down else 30*k)),2*y,2*(x+(30*k if down else 0)),2*y],fill=255,width=int(20*k)); d.line([2*(x-30*k),2*y,2*(x+30*k),2*y],fill=255,width=int(20*k)); return
            c(d,x,y,17.5*k); e=y+(27 if down else -27)*k; d.line([2*x,2*y,2*x,2*e],fill=255,width=int(17*k)); c(d,x,e,6*k)
        s.tg=[M(lambda d:[lever(d,t,n) for t in C['toggles']]) for n in (0,1)]; s.pm=M(lambda d:[q(d,x,y,w,h,1,14) for x,y,w,h in C.get('patches',[])])
    def M(s,f,blur=1.2): m=Image.new('L',(s.W,s.H),0); f(ImageDraw.Draw(m)); return np.asarray(m.filter(ImageFilter.GaussianBlur(blur))).astype(np.float32)[...,None]/255
    def fell(s,a):
        fl=np.clip((sat(a)-42)/46,0,1); L=lum(a); o=A('fur')*np.power(np.clip(L/205,0,1.3),2.2)*(1-fl)+A('acc')*.62*np.power(np.clip(L/70,0,1.5),1.1)*fl
        n=np.clip((L-172)/28,0,1)*np.clip((95-sat(a))/40,0,1); return o*(1-s.pm)+(np.array([30,29,31],np.float32)*np.power(np.clip(L/150,0,1.6),1.6)*(1-n)+A('acc')*.9*n)*s.pm
    def schrauben(s,im): # what lies a little further in on the same height covers them
        src=im.copy()
        for x,y,_ in s.C['screws']:
            p=next(p for p in s.C['plates'] if p[0]<=x<=p[0]+p[2] and p[1]<=y<=p[1]+p[3]); g=1 if x<p[0]+p[2]/2 else -1; X,Y,r=int(2*x),int(2*y),25; x0,x1=max(X-r,2*p[0]+5),min(X+r,2*(p[0]+p[2])-5); y0,y1=max(Y-r,2*p[1]+5),min(Y+r,2*(p[1]+p[3])-5)
            e=X+g*r; row=src[y0:y1,min(e,e+g*8):max(e,e+g*8)].mean(1,keepdims=True); yy,xx=np.mgrid[y0:y1,x0:x1]; m=np.clip((r-np.hypot(xx-X,yy-Y))/6,0,1)[...,None]; im[y0:y1,x0:x1]=src[y0:y1,x0:x1]*(1-m)+(row+np.random.default_rng(int(X)).normal(0,1.5,(y1-y0,x1-x0,1)))*m
        return im
    def go(s,im,look,an,screws=True):
        if screws: im=s.schrauben(im)
        o={'metall':lack,'holz':holz,'fell':s.fell}[look](im); o=o*(1-s.plates)+platte(im)*s.plates; o=o*(1-s.sc)+(lum(im)*.8+A('body')*.1)*s.sc
        if ART=='schwarz': o=o*(1-s.fr)+A('acc')*np.clip(.30+lum(im)/75,0,1.15)*.82*s.fr
        t=s.tg[an]; o=o*(1-t)+(lum(im)*.82+im*.1)*t; o=o*(1-s.kn)+np.clip(im*A('knob')*.92,0,255)*s.kn; o=o*(1-s.bt)+(acc(im) if an else acc(im)*(1-.27*np.clip(sat(im)/70,0,1)))*s.bt; o=o*(1-s.led)+acc(im)*(1 if an else .62)*s.led
        o=o*(1-s.bd)+(lum(im)*.7+im*.3)*.93*s.bd; return o*(1-s.keep)+acc(im*.93)*s.keep
main,milk=G(json.load(open('main.json'))),G(json.load(open('milk.json')))
for f in sorted(glob.glob(SRC+'/*.png')):
    n=os.path.basename(f); I=Image.open(f).convert('RGBA'); g=milk if n.startswith('milk') else main
    if n.startswith('nose'):
        a=np.asarray(I).astype(np.float32); z=a.shape[0]; yy,xx=np.mgrid[0:z,0:z]; d=np.hypot(xx-z/2+.5,yy-z/2+.5)/z*68; m=np.clip((d-31.2)/1.5,0,1)[...,None]; o=a[...,:3]*(1-m)+platte(a[...,:3])*m
    else:
        if I.width!=g.W: I=I.resize((g.W,I.height*g.W//I.width),Image.LANCZOS)
        a=np.asarray(I).astype(np.float32); look=next(k for k in('metall','holz','fell') if k in n); o=g.go(a[...,:3].copy(),look,int('b_' in n),'b_' not in n)
    Image.fromarray(np.dstack([np.clip(o,0,255),a[...,3:4]]).astype(np.uint8)).save(DST+'/'+n,compress_level=1)
