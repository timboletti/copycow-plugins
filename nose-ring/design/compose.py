import sys; from lib import *
A='../assets/'; test='test' in sys.argv
def keep(im,boxes):
    o=Image.new('RGB',im.size)
    for b in boxes: b=tuple(int(v*2) for v in b); o.paste(im.crop(b),b[:2])
    return o
def lit(base,full,crop):   # the lit render covers only the crop, everything else stays as in the normal picture
    b=(crop[0]*2,crop[1]*2,(crop[0]+crop[2])*2,(crop[1]+crop[3])*2); o=base.copy(); o.paste(full.crop(b),b[:2]); return o
mb=[(734,384,850,496),(816,390,940,502),(704,538,828,650),(816,538,940,650),(304,342,656,390)]
db=[(746,0,936,74)]+[(155+102*i-31-21,259,155+102*i-31+21,301) for i in range(8)]
sv=lambda im,n: im.save(A+n+'.jpg',quality=95,subsampling=0)
for l in ('metall','holz','fell'):
    m=main(('q_' if test else 'm_')+l+'.png',l); d=drawer(('qd_' if test else 'd_')+l+'.png',l); sv(m,'bg_'+l); sv(d,'bg2_'+l)
    M=m if test else lit(m,main(f'mb_{l}.png',l),(310,348,630,290)); D=d if test else lit(d,drawer(f'db_{l}.png',l),(100,8,850,290)); sv(keep(M,mb),'on_'+l); sv(keep(D,db),'on2_'+l); print(l,m.size,d.size)
for a,b in (('up','up'),('down','down')): sprite(f'toggle_{a}.png',56,66).save(A+f'mod_{b}.png')
