# main: metal_off wood_off fur_off on, then the drawer in the same order
import sys
from PIL import Image,ImageFilter
R=__import__('os').path.join(__import__('os').path.dirname(__import__('os').path.abspath(__file__)),'..','Resources',''); W=1420; f=sys.argv[1:]
def load(p,H,bg):
    b=Image.open(p).convert('RGBA'); g=Image.new('RGBA',b.size,bg); g.alpha_composite(b); g=g.convert('RGB'); return g if g.size==(W*2,H*2) else g.resize((W*2,H*2),Image.LANCZOS)
D=(23,24,26,255); G=(15,16,22,255); H=946
M=[load(q,H,D) for q in f[:4]]; E=[load(q,376,G) for q in f[4:8]]
def crop(i,x,y,w,h): return i.crop((x*2,y*2,(x+w)*2,(y+h)*2))
def sv(i,n,q=90): i.save(R+n+'.jpg',quality=q,subsampling=0)
for n,m,e in zip(('metal','wood','fur'),M,E): sv(m,'main_'+n); sv(e,'drawer_'+n)
sv(crop(M[3],24,392,1372,496),'plate_on'); sv(E[3],'drawer_on')
def glass(i,x,y,w,h,n):
    g=crop(i,x,y,w,h).convert('L').resize((w,h),Image.LANCZOS).filter(ImageFilter.GaussianBlur(1.5)); r=Image.new('RGBA',g.size,(255,255,255,0)); r.putalpha(g); r.save(R+n+'.png')
glass(M[0],40,130,1340,232,'reflection'); glass(E[0],40,76,1340,164,'reflection_drawer')
for n in ('up','down'):   # MOD switch, shadow baked in, 72 x 78 points at double size
    t=Image.open('toggle_%s.png'%n).convert('RGBA').resize((112,132),Image.LANCZOS); c=Image.new('RGBA',(144,156),(0,0,0,0)); s=Image.new('L',c.size,0); s.paste(t.split()[3],(22,18)); s=s.filter(ImageFilter.GaussianBlur(6)).point(lambda q:int(q*.5)); c.paste((0,0,0,255),(0,0),s); c.putalpha(s); c.alpha_composite(t,(16,12)); c.save(R+'mod_%s.png'%n)
