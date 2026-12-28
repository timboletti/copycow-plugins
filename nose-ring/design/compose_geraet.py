import sys; from lib import *
A='../../nosering/assets/'
def keep(im,boxes):
    o=Image.new('RGB',im.size)
    for b in boxes: b=tuple(int(v*2) for v in b); o.paste(im.crop(b),b[:2])
    return o
def lit(base,full,crop):   # the lit render covers only the crop, everything else stays as in the normal picture
    b=(crop[0]*2,crop[1]*2,(crop[0]+crop[2])*2,(crop[1]+crop[3])*2); o=base.copy(); o.paste(full.crop(b),b[:2]); return o
mb=[(682,400,776,516),(836,410,934,506),(836,612,934,708),(734,612,822,708)]
sv=lambda im,n: im.save(A+n+'.jpg',quality=95,subsampling=0)
for l in sys.argv[1:] or ('metall','holz','fell'):
    m=main('m_'+l+'.png',l); sv(m,'bg_'+l); sv(keep(lit(m,main(f'mb_{l}.png',l),(670,390,270,320)),mb),'on_'+l); print(l,m.size)
