import sys; from lib import *
A='../../nosering/assets/'
def keep(im,boxes):
    o=Image.new('RGB',im.size)
    for b in boxes: b=tuple(int(v*2) for v in b); o.paste(im.crop(b),b[:2])
    return o
bx=[(x-31,748,x+31,810) for x in (158,356)]+[(276,105+79*i,304,133+79*i) for i in range(8)]
sv=lambda im,n: im.save(A+n+'.jpg',quality=95,subsampling=0)
for l in sys.argv[1:] or ('metall','holz','fell'): d=drawer(f'da_{l}.png',l); sv(d,'bg2_'+l); sv(keep(drawer(f'db_{l}.png',l),bx),'on2_'+l); print(l,d.size)
# the MOD switch lies on its side: left closed, right open. Turned before the shadow, so the light stays above
def quer(name,out,pad=16):
    t=Image.open(name).convert('RGBA').resize((112,132),Image.LANCZOS).transpose(Image.ROTATE_270); o=Image.new('RGBA',(t.width+2*pad,t.height+2*pad)); a=Image.new('L',o.size); a.paste(t.getchannel('A'),(pad+4,pad+6)); a=a.filter(ImageFilter.GaussianBlur(5)).point(lambda v:int(v*.55)); o.putalpha(a); o.alpha_composite(t,(pad,pad)); o.save(A+out); print(out,o.size)
quer('toggle_down.png','mod_zu.png'); quer('toggle_up.png','mod_auf.png')
