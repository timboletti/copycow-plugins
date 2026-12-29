# Baut das Hauptgeraet (seit 1.14.0, ersetzt bake.py und layout.py): Beschriftung, Schilder, leuchtende Teile und den ersten Teil von Layout.h.
# Vorher rendern: ../rumi-nate/design/render_device.py design/geraet.json, a = main_metall/holz/fell.png (100 48), b = main_b.png (100 32)
# Aufruf im Projektordner: python3 design/geraet.py <Ordner mit den Renderbildern>.  Kopf- und Fusszeile kommen aus den vorhandenen Bildern in Resources.
import sys,json,re,math
from PIL import Image,ImageDraw,ImageFont,ImageChops,ImageFilter
R=sys.argv[1]; L=json.load(open('design/geraet.json')); S=2; W,H=L['w'],L['h']; INK='#14110f'
F=lambda s:ImageFont.truetype('../lactic-acid/Assets/Tim.ttf',round(s*S))
KNOBS=['range','formant','drive','rate','smoothing','drunk','stoned','spaced','mutate','stereoOffset','stereoSpread','mix','gain']
NAMES=['PITCH','FORMANT','DRIVE','RATE','SMOOTH','DRUNK','STONED','SPACED OUT','MUTATE','OFFSET','SPREAD','DRY WET','GAIN']
BUTTONS=['randomize','bypass']; TOGGLES=['formantLink','character','sync']; TAGS=['VOICE','SOUND','TIME','MOOD','LUCK','STEREO','OUTPUT']
SCREENS=[L['screen']]+L['screens']
def load(n): g=Image.new('RGBA',(W*S,H*S),'#131211'); g.alpha_composite(Image.open(f'{R}/{n}.png').convert('RGBA').resize((W*S,H*S),Image.LANCZOS)); return g.convert('RGB')
def hand(d,s,x,y,size,c=INK,st=1):
    f=F(size); b=f.getbbox('RATE',anchor='ls'); d.text((x*S,y*S-b[1]/2),s,font=f,fill=c,anchor='ms',stroke_width=st,stroke_fill=c)
def tag(im,s,x,y):
    f=F(22.5); sp=1.9*S; w=sum(f.getlength(c) for c in s)+sp*(len(s)-1)+28*S; h=29*S; x*=S; y*=S
    k=Image.new('RGBA',im.size); ImageDraw.Draw(k).rounded_rectangle([x+3,y+5,x+w+3,y+h+5],6,fill=(0,0,0,85)); im.paste(k.convert('RGB'),(0,0),k.getchannel('A'))
    m=Image.new('L',im.size); ImageDraw.Draw(m).rounded_rectangle([x,y,x+w,y+h],5,fill=255); g=Image.new('RGB',im.size); q=ImageDraw.Draw(g)
    for i in range(h+1): t=i/h; q.line([x,y+i,x+w,y+i],fill=tuple(round(a+(b-a)*t) for a,b in zip((42,39,45),(19,17,22))))
    im.paste(g,(0,0),m); d=ImageDraw.Draw(im); d.rectangle([x+3,y,x+w-3,y+1],fill='#525056'); b=f.getbbox('RATE',anchor='ls'); cx=x+14*S
    for c in s: d.text((cx,y+h/2-b[1]/2),c,font=f,fill='#f6ecd0',anchor='ls',stroke_width=.6,stroke_fill='#f6ecd0'); cx+=f.getlength(c)+sp
def finish(im,old):
    raw=im.copy()
    for y,h,top in ((0,112,0),(910,52,1)):   # Titel, Plakette und Fusszeile, weich eingeblendet
        a=Image.new('L',(W*S,h*S),255); q=ImageDraw.Draw(a)
        for i in range(h*S): t=i/(h*S); q.line([0,i,W*S,i],fill=round(255*min(1,t/.12 if top else (1-t)/.06)))
        im.paste(old.crop((0,y*S,W*S,(y+h)*S)),(0,y*S),a)
    for x,y,w,h in SCREENS: b=[v*S for v in (x,y,x+w,y+h)]; im.paste(ImageChops.screen(Image.new('RGB',(w*S,h*S),'#08061a'),raw.crop(b)),b[:2])
    for p,s in zip(L['plates'],TAGS): tag(im,s,p[0]+11,p[1]+7)
    d=ImageDraw.Draw(im)
    for (x,y,r),s in zip(L['knobs'],NAMES): hand(d,s,x,668 if y<700 else 863,27 if y<700 else 23)
    for (x,y,r),s in zip(L['buttons'],('RANDOMIZE','ON')): hand(d,s,x,863,23)
    for (x,y),(u,v) in zip(L['toggles'],(('','LINK'),('CLEAN','TAPE'),('SYNC','FREE'))): u and hand(d,u,x,538,22); hand(d,v,x,668,22)
    (a,y,r),(b,_,_),t=L['knobs'][0],L['knobs'][1],L['toggles'][0]
    for u,v in ((a+59,t[0]-34),(t[0]+34,b-59)): d.rounded_rectangle([u*S,t[1]*S-2,v*S,t[1]*S+2],2,fill=INK)   # PITCH - LINK - FORMANT
    return im
old={l:Image.open(f'Resources/geraet_{l}.jpg').convert('RGB') for l in ('metall','holz','fell')}
for l,o in old.items(): finish(load('main_'+l),o).save(f'Resources/geraet_{l}.jpg',quality=92,subsampling=0,optimize=True)
# Leuchtende Teile und Hebel unten in den Atlas, der Teil der Schublade bleibt
b=finish(load('main_b'),old['metall']); T=open('Source/ui/Layout.h').read(); at=Image.open('Resources/zustaende.png').convert('RGBA'); shake=re.findall(r'^    \{ "(shake\w+|mod\w+)", (.*), (\d+) \},$',T[T.index('sprites[]'):],re.M); keep=min(int(q[2]) for q in shake)
it=[(n,x,y,math.ceil(r*1.2),math.ceil(r*1.2)) for n,(x,y,r) in zip(BUTTONS,L['buttons'])]+[(n,x,y,30,38) for n,(x,y) in zip(TOGGLES,L['toggles'])]
parts=[]; out=[]; X=0
for n,x,y,hw,hh in it:
    x0,y0=round((x-hw)*S),round((y-hh)*S); t=b.crop((x0,y0,x0+2*hw*S,y0+2*hh*S)).convert('RGBA')
    if n in TOGGLES: m=Image.new('L',t.size,0); ImageDraw.Draw(m).rectangle([8,4,t.width-8,t.height-4],fill=255); t.putalpha(m.filter(ImageFilter.BoxBlur(3)))
    parts.append((t,X)); out.append(f'    {{ "{n}", {x0/S:.1f}f, {y0/S:.1f}f, {2*hw:.1f}f, {2*hh:.1f}f, {X} }},'); X+=t.width
tail=at.crop((keep,0,at.width,at.height)); q=Image.new('RGBA',(X+tail.width,max(tail.height,max(t.height for t,_ in parts))))
for t,x in parts: q.paste(t,(x,0))
q.paste(tail,(X,0)); q.save('Resources/zustaende.png'); out+=[f'    {{ "{n}", {v}, {int(a)-keep+X} }},' for n,v,a in shake]
f=lambda v:f'{float(v):.1f}f'; rect=lambda r:'{ '+', '.join(map(f,r))+' }'
T=re.sub(r'(rect|Rect) screen \{[^}]*\}',lambda m:'Rect screen '+rect(L['screen']),T); T=re.sub(r'struct Control \{[^}]*\};','struct Control { const char* id; float x, y, r; };',T)
T=re.sub(r'strips\[\] = \{.*?\n\};',lambda m:'strips[] = {\n    '+rect(L['screens'][0])+',\n};',T,flags=re.S)
T=re.sub(r'controls\[\] = \{.*?\n\};',lambda m:'controls[] = {\n'+''.join(f'    {{ "{n}", {f(x)}, {f(y)}, {f(r)} }},\n' for n,(x,y,r) in zip(KNOBS,L['knobs']))+'};',T,flags=re.S)
T=re.sub(r'sprites\[\] = \{.*?\n\};',lambda m:'sprites[] = {\n'+'\n'.join(out)+'\n};',T,flags=re.S).replace('design/bake.py (Hauptgeraet)','design/geraet.py (Hauptgeraet)')
open('Source/ui/Layout.h','w').write(T)
