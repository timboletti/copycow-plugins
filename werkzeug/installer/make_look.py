# Macht Hintergruende, Bilder und Texte fuer die Installer. Braucht Chrome, playwright, Pillow, numpy.
import asyncio,base64,io,os,numpy as np
from PIL import Image
from playwright.async_api import async_playwright
W,H=620,418
P={ # Name: Ausschnitt fuers kleine Display (x,y,b bei 490 Breite), Ueberschrift, Text, Zusatz am Ende
'FAT-COW':((325,80,140),'Full fat distortion for lean mixes.','Pick a calf, a cow or a bull, choose one of five kinds of dirt and turn the big knob. 420 presets are already in the trough.',''),
'MAD-COW':((92,84,78),'Udder destruction, six pedals long.','Line up RING, SMEAR, CRUSH, MOO and ZAP in any order and let them loose. The sub stays calm. 420 presets are already in the trough.',''),
'PITCH-FORK':((176,66,122),'Pitch happens.','Draw a curve and it bends the pitch in time, from a slight wobble to a full tape stop. 420 presets are already in the trough.',''),
'PUMP-HOUSE':((342,86,118),'Udderly rhythmic.','It pumps in time with your song along a curve you pick or draw. No kick track, no sidechain. 420 presets are already in the trough.',''),
'MOUHVE-OVER':((155,85,110),'Stop fighting, start mixing.','It listens to one track and turns down only the frequencies that are in its way on the other. 420 presets are already in the trough.',''),
'FILTER-FARM':((108,74,72),'Cultivate your groove.','Sixteen milk bottles, one per step: the fuller the bottle, the more open the filter. And if it all sounds too tidy, there is DRUNK. Plenty of presets are already in the trough.',''),
'ELECTRIC-COWBELL':((70,46,70),'Zappel beeple blub blub boink.','Two percussion channels and one big red button that rolls everything again. No samples. 420 presets are already in the trough.',''),
'MOUH-SAIC':((14,56,88),'Harvests sound into grains.','It mows down whatever comes in and bales it up again: dense, scattered, slow or frozen. 420 presets are already in the trough.',''),
'NOSE-RING':((340,65,118),'Ring my bull.','Half string, half tin can. As an effect it makes your tracks ring, as a synth you play it directly. 420 presets are already in the trough.',''),
'MOOSEQ':((40,88,110),'Feed the pattern.','Hold a chord and it walks through the notes step by step. Want surprises? Throw in some marbles.','MOOSEQ sends notes, so it needs a second track: put an instrument there and set its MIDI From to MOOSEQ.'),
'GRAZE':((60,108,96),'Let the beat wander.','Six grooves lie on the meadow and the beat is whatever grows near the cow. Drag her around or let her roam. 420 presets included.',''),
}
def fell(name):  # Fellfarben aus dem Plugin nehmen und das Schwarzweiss-Fell damit einfaerben
    i=np.asarray(Image.open(f'a/{name.lower()}-fell.png').convert('RGB')).astype(float); h,w,_=i.shape
    px=np.concatenate([i[int(.012*w):int(.10*w),int(.47*w):int(.69*w)].reshape(-1,3),i[int(.2*h):int(.85*h),int(.004*w):int(.02*w)].reshape(-1,3)])
    if name in('ELECTRIC-COWBELL','MOUH-SAIC'): px=i[int(.008*w):int(.066*w),int(.46*w):int(.77*w)].reshape(-1,3)
    l=px.mean(1); d,c=px[l<np.percentile(l,25)],px[l>np.percentile(l,75)]
    d,c=np.median(d,0),np.median(c,0)
    g=np.asarray(Image.open('a/fell.webp').convert('L')).astype(float); t=np.clip((g-38)/(178-38),0,1.25)[...,None]
    Image.fromarray(np.clip(d+(c-d)*t,0,255).astype('uint8')).save(f'a/f_{name}.jpg',quality=93)
def plate(x,y,w,h,dark,r=7,scr=True):
    f='brightness(.27) contrast(1.05)' if dark else 'brightness(1.18) contrast(.8)'; s=''
    if scr:
        for a,b in((x+6,y+6),(x+w-17,y+6),(x+6,y+h-17),(x+w-17,y+h-17)): s+=f'<img src="a/schraube.webp" style="position:absolute;left:{a}px;top:{b}px;width:11px">'
    return f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{h}px;border-radius:{r}px;overflow:hidden;box-shadow:0 2px 5px #000a,0 0 0 .5px #0008"><div style="position:absolute;inset:0;background:url(a/alu.webp) center/150% 150%;filter:{f}"></div><div style="position:absolute;inset:0;border-radius:{r}px;box-shadow:inset 0 1px 0 #fff{"3" if dark else "c"},inset 0 -1px 1px #0005"></div></div>'+s
def bg(n,dark):
    pic='a/holz.webp' if n=='SUITE' else f'a/f_{n}.jpg'
    h=f'<div style="position:absolute;inset:0;background:url({pic}) center/{"cover" if n=="SUITE" else "118%"};filter:brightness({(.6 if n=="SUITE" else .62) if dark else (1.15 if n=="SUITE" else 1)})"></div>'+plate(22,20,W-44,H-40,dark)
    if n=='SUITE':
        x,y,w=40,228,112
        return h+f'<div style="position:absolute;left:{x}px;top:{y}px;width:{w}px;height:{w*.86}px;border-radius:9px;background:url(a/leder.webp) center/cover;box-shadow:0 2px 5px #000a"><div style="position:absolute;inset:5px;border:1.4px dashed #f4d9b0;border-radius:6px"></div><img src="a/kuhkopf_dunkel.svg" style="position:absolute;left:50%;top:13%;height:46%;transform:translateX(-50%)"><div style="position:absolute;left:22.2%;top:64%;width:53%;height:24%;overflow:hidden"><img src="a/logo_dunkel.svg" style="position:absolute;right:0;top:0;height:100%"></div></div>'
    x,y,b=P[n][0]; k=94/b
    h+=f'<div style="position:absolute;left:40px;top:226px;width:106px;height:82px;border:6px solid #17161a;border-radius:7px;background:#0b0820;overflow:hidden;box-shadow:0 1px 0 #fff6,0 2px 4px #0008"><img src="a/{n.lower()}.png" style="position:absolute;width:{490*k}px;left:{-x*k}px;top:{-y*k}px"></div>'
    return h+plate(40,326,106,30,False,5,False)+'<img src="a/logo_dunkel.svg" style="position:absolute;left:55px;top:331.5px;width:76px;height:19px;object-fit:contain">'
def herd():
    row=lambda l:'<div style="display:flex;justify-content:center;gap:7px">'+''.join(f'<img src="a/{n.lower()}.png" style="height:41px;border-radius:3px">' for n in l)+'</div>'
    k=list(P); k=k[:6]+k[6:]; return f'<div style="display:flex;flex-direction:column;gap:10px;padding-top:2px">{row(k[:6])}{row(k[6:])}</div>'
def dev(n,h=170): return f'<div style="display:flex;justify-content:center"><img src="a/{n.lower()}-fell.png" style="height:{h}px;border-radius:5px"></div>'
CSS='<style>:root{color-scheme:light dark}body{font-family:-apple-system,"Helvetica Neue",sans-serif;font-size:13px;line-height:18px;margin:10px 14px;color:#161616}h2{font-size:18px;line-height:23px;margin:9px 0 5px}p{margin:0 0 7px}img{display:block;margin:0 auto 8px}@media(prefers-color-scheme:dark){body{color:#f2f2f2}}</style>'
def seite(f,img,w,body):
    b=base64.b64encode(open(img,'rb').read()).decode()
    open(f'look/{f}.html','w').write(f'<!DOCTYPE html><html><head><meta charset="utf-8"><meta name="color-scheme" content="light dark">{CSS}</head><body><img width="{w}" src="data:image/png;base64,{b}" alt="">{body}</body></html>')
SCAN='<p><strong>In Ableton Live:</strong> open Settings, go to Plug-Ins and click Rescan. '
async def main():
    for n in P: fell(n)
    async with async_playwright() as p:
        b=await p.chromium.launch(executable_path='/usr/bin/google-chrome')
        async def shot(html,w,h,out,trans=False):
            open('t.html','w').write('<!doctype html><style>*{margin:0;box-sizing:border-box}body{background:transparent}</style>'+f'<div style="position:relative;width:{w}px;height:{h}px;overflow:hidden">{html}</div>')
            pg=await b.new_page(viewport={'width':w,'height':h},device_scale_factor=2); await pg.goto('file://'+os.path.abspath('t.html')); await pg.wait_for_timeout(150)
            i=Image.open(io.BytesIO(await pg.screenshot(omit_background=trans))); await pg.close()
            if trans: i.convert('RGBA').quantize(256,method=Image.Quantize.FASTOCTREE).save(out,dpi=(144,144))
            else: i.convert('RGB').save(out,quality=90,dpi=(144,144))
        for n in ['SUITE']+list(P):
            for d,s in((False,'hell'),(True,'dunkel')): await shot(bg(n,d),W,H,f'look/{n}-{s}.jpg')
        await shot(herd(),370,100,'herde.png',True)
        seite('SUITE-start','herde.png',370,'<h2>The whole herd in one go.</h2><p>Eleven free-range plugins move into your studio. No sign-up, no serial number, no bull.</p><p>Not all of them? Click Customize on the way and leave some out in the field.</p>')
        seite('SUITE-ende','herde.png',370,'<h2>The herd is in the barn.</h2>'+SCAN+'Every COPYCOW plugin starts with CC, so typing “CC” in the browser finds them all.</p><p>Now go make some noise. Moo.</p>')
        for n,(_,h,t,z) in P.items():
            await shot(dev(n),370,170,'d.png',True)
            seite(n+'-start','d.png',370,f'<p><strong>{h}</strong> {t}</p>')
            await shot(dev(n,118),370,118,'d.png',True)
            seite(n+'-ende','d.png',370,f'<p><strong>{n} is in the barn.</strong></p>'+SCAN+f'Then look for CC {n} in the browser.</p>'+(f'<p>{z}</p>' if z else '')+'')
        await b.close()
asyncio.run(main())
