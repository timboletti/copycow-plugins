# Baut die Schublade (rechts, 424 breit) und den quer liegenden MOD-Hebel ein. Ersetzt seit 1.13.0 den Schubladen-Teil von bake.py.
# Vorher rendern: ../lactic-acid/design/render_device.py design/schublade.json, a = shake_metall/holz/fell.png, b = shake_b.png, je 100 48
# Aufruf im Projektordner: python3 design/schublade.py <Ordner mit den Renderbildern>
import sys,json,re,subprocess,io
from PIL import Image,ImageDraw,ImageFont,ImageChops,ImageFilter
R=sys.argv[1]; D=json.load(open('design/schublade.json')); S=2; A='../lactic-acid/Assets/'; W,H=D['w'],D['h']; INK='#14110f'
ROW=(H-181)/8; TOP=102; K=(ROW-88)/2; FY=933
F=lambda s:ImageFont.truetype(A+'Tim.ttf',round(s*S))
def load(n): g=Image.new('RGBA',(W*S,H*S),'#131211'); g.alpha_composite(Image.open(f'{R}/{n}.png').convert('RGBA').resize((W*S,H*S),Image.LANCZOS)); return g.convert('RGB')
def mid(d,x,y,s,f,c,al,st=1):   # senkrecht nach der sichtbaren Schrift mittig
    t=Image.new('L',(1200,300)); ImageDraw.Draw(t).text((100,100),s,font=f,fill=255,stroke_width=st); q=[v-100 for v in t.getbbox()]; d.text((round(x*S-{'l':q[0],'m':(q[0]+q[2])/2,'r':q[2]}[al]),round(y*S-(q[1]+q[3])/2)),s,font=f,fill=c,stroke_width=st,stroke_fill=c)
def text(im,name):
    x,y,w,h=D['screen']; box=[v*S for v in (x,y,x+w,y+h)]; raw=im.crop(box); im.paste(ImageChops.screen(Image.new('RGB',raw.size,'#08061a'),raw),box[:2]); d=ImageDraw.Draw(im,'RGBA')
    t=Image.open(io.BytesIO(subprocess.check_output(['rsvg-convert','-h','200',A+'ms_titel.svg']))).convert('RGBA'); t=t.crop(t.getbbox()); t=t.resize((round(t.width*22*S/t.height),22*S),Image.LANCZOS); k=Image.new('RGBA',t.size,name); k.putalpha(t.getchannel('A')); im.paste(k,(26*S,14*S),k)
    mid(d,26,47,'SHAKES THE WHOLE COW',F(17),name,'l')
    for (x,y,r),s in zip(D['buttons'],('RANDOM','CLEAR')): mid(d,x-28,y,s,F(18),name,'r')
    for i in range(8):
        y=TOP+ROW*i; mid(d,306,D['leds'][i][1],str(i+1),F(19),INK,'m')
        for x,s in ((295,'RATE'),(349,'DEPTH')): mid(d,x,y+75.8,s,F(12.5),INK,'m')
        d.rectangle([318.5*S,(y+K+14)*S,319.5*S-1,(y+K+76)*S],fill=(20,17,15,72)); d.rectangle([319.5*S,(y+K+14)*S,320.5*S-1,(y+K+76)*S],fill=(255,255,255,76))
    return im
for l in ('metall','holz','fell'): text(load('shake_'+l),'#111111' if l=='fell' else '#ffffff').save(f'Resources/schublade_{l}.jpg',quality=92,subsampling=0,optimize=True)
# Leuchtende Teile und Hebel in den Atlas, der Teil des Hauptgeraets bleibt
b=load('shake_b'); L=open('Source/ui/Layout.h').read(); lines=re.findall(r'^    \{ "(\w+)", [^}]*, (\d+) \},$',L[L.index('sprites[]'):],re.M); keep=int(next(x for n,x in lines if n in('shakeRandom','shakeLed0')))
old=Image.open('Resources/zustaende.png').convert('RGBA').crop((0,0,keep,Image.open('Resources/zustaende.png').height)); parts=[]; out=[]; X=keep
def add(n,t,x,y):
    global X
    parts.append((t,X)); out.append(f'    {{ "{n}", {x:.1f}f, {y:.1f}f, {t.width/S:.1f}f, {t.height/S:.1f}f, {X} }},'); X+=t.width
for n,(x,y,h) in [(n,(q[0],q[1],20)) for n,q in zip(('shakeRandom','shakeClear'),D['buttons'])]+[(f'shakeLed{i}',(q[0],q[1],8)) for i,q in enumerate(D['leds'])]:
    x0,y0=round((x-h)*S),round((y-h)*S); add(n,b.crop((x0,y0,x0+2*h*S,y0+2*h*S)).convert('RGBA'),x0/S,y0/S)
for n,f in (('modRight','hebel_auf'),('modLeft','hebel_ab')):   # im Uhrzeigersinn gedreht, damit das Licht von oben bleibt
    k=Image.open(A+f+'.png').convert('RGBA').resize((56*S,66*S),Image.LANCZOS).rotate(-90,expand=True); t=Image.new('RGBA',(82*S,72*S)); a=Image.new('L',t.size,0); a.paste(k.getchannel('A').point(lambda v:round(v*.6)),(11*S,12*S))
    t.putalpha(a.filter(ImageFilter.GaussianBlur(3*S))); t.alpha_composite(k,(8*S,8*S)); add(n,t,1140-41,FY-36)
at=Image.new('RGBA',(X,max(old.height,max(t.height for t,_ in parts)))); at.paste(old,(0,0))
for t,x in parts: at.paste(t,(x,0))
at.save('Resources/zustaende.png')
i=L.index('    { "shakeRandom"') if '    { "shakeRandom"' in L else L.index('    { "shakeLed0"'); L=L[:i]+'\n'.join(out)+'\n};\n}\n'
f=lambda v:f'{v:.3f}'.rstrip('0').rstrip('.')+('.0f' if float(v)==int(v) else 'f')
L=re.sub(r', shakeHeight = \d+',', shakeWidth = %d, shakeGap = 6'%W,L); L=re.sub(r', shakeWidth = \d+, shakeGap = \d+',', shakeWidth = %d, shakeGap = 6'%W,L)
L=re.sub(r'shakeScreen \{[^}]*\}','shakeScreen { '+', '.join(f(v) for v in D['screen'])+' }',L)
c=f'''// Schublade: Zeile n beginnt bei shakeTop + n * shakeRow, y-Werte zaehlen von dort
inline constexpr float shakeTop = {f(TOP)}, shakeRow = {f(ROW)}, shakeRateX = 295.0f, shakeRateY = {f(47+K)}, shakeRateR = 15.5f, shakeDepthX = 349.0f, shakeDepthY = {f(37+K)}, shakeDepthR = 22.5f, shakeRangeX = 393.0f, shakeRangeY = {f(50+K)};
'''
L=re.sub(r'(// Schublade: Zeile n[^\n]*\n)?inline constexpr float shake(Columns\[\]|Top)[^\n]*\n(inline constexpr float shakeRateX[^\n]*\n)?',lambda m:c,L)
L=L.replace('Automatisch erzeugt von design/bake.py.','Automatisch erzeugt von design/bake.py (Hauptgeraet) und design/schublade.py.').replace('zaehlen ab der Oberkante der Schublade','zaehlen ab der linken oberen Ecke der Schublade')
open('Source/ui/Layout.h','w').write(L)
