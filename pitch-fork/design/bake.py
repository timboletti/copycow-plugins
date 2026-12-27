# Baut aus den Renderbildern (a = aus, b = an) die Plugin-Grafiken und Layout.h
# Aufruf: python3 bake.py <Ordner mit main_metall/holz/fell/b, shake_metall/holz/fell/b> <Projektordner>   (Schriften und Logo aus dem Artifact in ../pack)
import json,sys,io,math
from PIL import Image,ImageDraw,ImageFont,ImageChops,ImageFilter
import cairosvg
R,P=sys.argv[1:3]; C=json.load(open('controls.json')); L=C['layout']; D=C['shake']; CX=C['cx']; S=2
INK='#14110f'; CR='#ffffff'; FT=lambda n,s:ImageFont.truetype(f'../pack/{n}.ttf',round(s*S))
def load(n,l):
    size=(l['w']*S,l['h']*S); g=Image.new('RGBA',size,'#131211'); g.alpha_composite(Image.open(f'{R}/{n}.png').convert('RGBA').resize(size,Image.LANCZOS)); return g.convert('RGB')
def lcd(im,raw,x,y,w,h,name=''):
    box=[round(v*S) for v in (x,y,x+w,y+h)]; t=Image.new('RGB',(box[2]-box[0],box[3]-box[1]),'#08061a')
    if name: ImageDraw.Draw(t).text((5*S,8*S),name,font=FT('VT323',14),fill='#ff6ba6',anchor='lm')
    im.paste(ImageChops.screen(t,raw.crop(box)),box[:2])
def tx(d,x,y,s,f,c,an='mm',st=1): d.text((x*S,y*S),s,font=f,fill=c,anchor=an,stroke_width=st,stroke_fill=c)
FY=L['minis'][0][1]   # Mitte der Fusszeile
def svg(n,h): return Image.open(io.BytesIO(cairosvg.svg2png(url='../pack3/'+n,output_height=round(h*S)))).convert('RGBA')
def title(im,n,x,y,caps):   # caps = Versalhoehe
    t=svg(n,200); t=t.crop(t.getbbox()); t=t.resize((round(t.size[0]*caps*S/t.size[1]),round(caps*S)),Image.LANCZOS); k=Image.new('RGBA',t.size,CR); k.putalpha(t.getchannel('A')); im.paste(k,(round(x*S),round(y*S)),k)
def mid(d,x,y,s,f,c,al,st=1):   # senkrecht nach der sichtbaren Schrift mittig, al = l, m oder r
    t=Image.new('L',(1200,300)); ImageDraw.Draw(t).text((100,100),s,font=f,fill=255,stroke_width=st); q=[v-100 for v in t.getbbox()]; d.text((round(x*S-{'l':q[0],'m':(q[0]+q[2])/2,'r':q[2]}[al]),round(y*S-(q[1]+q[3])/2)),s,font=f,fill=c,stroke_width=st,stroke_fill=c)
def main(im):
    raw=im.copy(); d=ImageDraw.Draw(im)
    for x,y,w,h,name in L['strips']+[L['screen']+['']]: lcd(im,raw,x,y,w,h,name)
    for c in C['controls']: tx(d,c['x'],c['ly']+c['font']*.5,c['label'],FT('BILLE-Tim',c['font']),INK)
    title(im,'titel_pitchfork.svg',40,25,41); mid(d,40,83,'PITCH HAPPENS',FT('BILLE-Tim',27),CR,'l')
    x,y,w,h=L['badge']; lg=svg('kopf.svg',46); lx,ly=round((x+28)*S),round((y+10)*S)
    e=Image.new('RGBA',lg.size,'#ffffff'); e.putalpha(lg.getchannel('A').point(lambda v:round(v*.55))); im.paste(e,(lx,ly+S),e); im.paste(lg,(lx,ly),lg)
    g=FT('BILLE-Tim',22)
    for x,s in ((88,'SIZE'),(583,'LOOKS'),(1108,'MOD')): mid(d,x,FY,s,g,CR,'r')
    for (x,y,*_),s in zip(L['minis'],'-+123'): mid(d,x,y-.5,s,FT('Heavitas',22 if s in '-+' else 14.5),'#f6ecd0','m',0)
    return im
def shake(im):
    raw=im.copy(); d=ImageDraw.Draw(im); lcd(im,raw,*D['screen'])
    for i,x in enumerate(CX): mid(d,x-22,280,str(i+1),FT('BILLE-Tim',19),INK,'m'); tx(d,x-33,345,'RATE',FT('BILLE-Tim',16),INK); tx(d,x+24,345,'DEPTH',FT('BILLE-Tim',16),INK)
    title(im,'titel_milkshake.svg',40,14,22); mid(d,40,46,'SHAKES THE WHOLE COW',FT('BILLE-Tim',17),CR,'l')
    for (x,y,r),s in zip(D['buttons'],('RANDOM','CLEAR')): mid(d,x-26,y,s,FT('BILLE-Tim',18),CR,'r')
    return im
for l in ('metall','holz','fell'):
    CR='#111111' if l=='fell' else '#ffffff'
    for g,n,q,o in ((main,'main',L,'geraet'),(shake,'shake',D,'schublade')): g(load(f'{n}_{l}',q)).save(P+f'/Resources/{o}_{l}.jpg',quality=92,subsampling=0,optimize=True)
CR='#ffffff'; mb,sb=main(load('main_b',L)),shake(load('shake_b',D))
# Zustandsbilder in einen Atlas. Beschriftung steckt auch in b, Ueberschneidungen fallen deshalb nicht auf
it=[(mb,c['id'],c['kind'],c['x'],c['y'],(30,38) if c['kind']=='toggle' else (math.ceil(c['r']*1.2),)*2) for c in C['controls'] if c['kind']!='knob']
it+=[(mb,f'led{i}','led',l[0],l[1],(9,9)) for i,l in enumerate(L['leds'])]+[(sb,n,'button',b[0],b[1],(20,20)) for n,b in zip(('shakeRandom','shakeClear'),D['buttons'])]+[(sb,f'shakeLed{i}','led',l[0],l[1],(8,8)) for i,l in enumerate(D['leds'])]
at=Image.new('RGBA',(sum(i[5][0]*2*S for i in it),max(i[5][1] for i in it)*2*S)); X=0; out=[]
for src,id_,k,x,y,(hw,hh) in it:
    x0,y0=round((x-hw)*S),round((y-hh)*S); t=src.crop((x0,y0,x0+2*hw*S,y0+2*hh*S)).convert('RGBA')
    if k=='toggle': m=Image.new('L',t.size,0); F=6*S; ImageDraw.Draw(m).rectangle([F,2*S,t.size[0]-F,t.size[1]-2*S],fill=255); t.putalpha(m.filter(ImageFilter.BoxBlur(2*S)))
    at.paste(t,(X,0)); out.append((id_,x0/S,y0/S,2*hw,2*hh,X)); X+=2*hw*S
for id_,n in (('modUp','toggle_up'),('modDown','toggle_down')):   # Bauteil aus dem Kit, 56 x 66, weicher Schatten nach rechts unten
    k=Image.open(f'../pack3/{n}.png').convert('RGBA').resize((56*S,66*S),Image.LANCZOS); t=Image.new('RGBA',(72*S,82*S)); a=Image.new('L',t.size,0); a.paste(k.getchannel('A').point(lambda v:round(v*.6)),(11*S,12*S))
    t.putalpha(a.filter(ImageFilter.GaussianBlur(3*S))); t.alpha_composite(k,(8*S,8*S)); w=at.size[0]; q=Image.new('RGBA',(w+t.size[0],max(at.size[1],t.size[1]))); q.paste(at,(0,0)); q.paste(t,(w,0)); at=q; out.append((id_,1140-36,FY-41,72,82,w))
at.save(P+'/Resources/zustaende.png')
f=lambda v:f'{float(v):.1f}f'
h='#pragma once\n// Automatisch erzeugt von design/bake.py. Koordinaten in Fensterpixeln bei 100 %.\nnamespace layout\n{\n'
h+=f"inline constexpr int width = {L['w']}, height = {L['h']}, shakeHeight = {D['h']}, footerY = {FY}, spriteScale = {S};\nstruct Rect {{ float x, y, w, h; }};\nstruct Control {{ const char* id; float x, y, r, valueX, valueY, valueW; }};\nstruct Sprite {{ const char* id; float x, y, w, h; int atlasX; }};\n"
h+='inline constexpr Rect screen { '+', '.join(map(f,L['screen']))+' }, shakeScreen { '+', '.join(map(f,D['screen']))+' };\n'
k=D['knobs']; h+='inline constexpr Rect badge { '+', '.join(map(f,L['badge']))+' };\n'; h+=f"inline constexpr float shakeColumns[] = {{ {', '.join(map(f,CX))} }};\ninline constexpr float shakeRateX = {f(k[0][0]-CX[0])}, shakeRateY = {f(k[0][1])}, shakeRateR = {f(k[0][2])}, shakeDepthX = {f(k[8][0]-CX[0])}, shakeDepthY = {f(k[8][1])}, shakeDepthR = {f(k[8][2])};\n"
h+='inline constexpr Rect strips[] = {\n'+''.join('    { '+', '.join(map(f,s[:4]))+' },\n' for s in L['strips'])+'};\n'
h+='inline constexpr Control controls[] = {\n'+''.join(f"    {{ \"{c['id']}\", {f(c['x'])}, {f(c['y'])}, {f(c['r'])}, {f(c['x'])}, {f(c['vy']-1)}, {f(c['w'])} }},\n" for c in C['controls'])+'};\n'
h+='// Hauptgeraet; Eintraege mit "shake" zaehlen ab der Oberkante der Schublade\ninline constexpr Sprite sprites[] = {\n'+''.join(f'    {{ "{i}", {f(x)}, {f(y)}, {f(w)}, {f(hh)}, {ax} }},\n' for i,x,y,w,hh,ax in out)+'};\n}\n'
open(P+'/Source/ui/Layout.h','w').write(h)
