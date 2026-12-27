# Bilder der Oberflaeche in 2-facher Groesse: fuehrt die echten Zeichenskripte des Geraets im Browser aus.
# Erst Source/build.py laufen lassen. Braucht: pip install playwright und Chrome (Pfad in CHROME)
import json,base64,os
from pathlib import Path
ROOT=Path(__file__).resolve().parent.parent; CHROME=os.environ.get('CHROME','/usr/bin/google-chrome')
from playwright.sync_api import sync_playwright
KS=['voll_metall','voll_holz','voll_fell']; bgs={k:base64.b64encode(open(ROOT/'Resources'/f'ochs3_{k}.png','rb').read()).decode() for k in KS}
html='''<body style="margin:0;background:#222"><canvas id=c width=1908 height=338></canvas><script>
const cv=document.getElementById('c').getContext('2d');
function mk(src){const m={init(){},redraw(){},set_source_rgba(r,g,b,a){this.c=`rgba(${r*255},${g*255},${b*255},${a})`},rectangle(x,y,w,h){this.b();cv.rect(x,y,w,h)},b(){if(!this.o){cv.beginPath();this.o=1}},
arc(...a){this.b();cv.arc(...a)},move_to(x,y){this.b();cv.moveTo(x,y)},line_to(x,y){this.b();cv.lineTo(x,y)},close_path(){cv.closePath()},fill(){cv.fillStyle=this.c;cv.fill('nonzero');this.o=0},stroke(){cv.strokeStyle=this.c;cv.stroke();this.o=0},
set_line_width(w){cv.lineWidth=w},set_line_cap(c){cv.lineCap=c},set_line_join(c){cv.lineJoin=c},translate(x,y){cv.translate(x,y)}};
return new Function('mgraphics','Task','arrayfromargs',src+';return {size,p,paint,link,target:typeof target=="undefined"?0:target,learn:typeof learn=="undefined"?0:learn,mooname:typeof mooname=="undefined"?0:mooname,phase:typeof phase=="undefined"?0:phase,up:typeof up=="undefined"?0:up}')(m,function(){this.cancel=this.schedule=this.repeat=()=>{}},a=>Array.from(a))}
const A=mk(PANEL),B=mk(SCREEN);
function draw(set){for(const k in set.v){A.p(k,set.v[k]);B.p(k,set.v[k])} A.size(set.s||0);B.size(set.s||0);A.up(); for(const k in set.t||{}){A.p(k,set.t[k]);B.p(k,set.t[k])}
 (set.n||[]).forEach((n,i)=>{if(n){A.target(i+1,n);A.link(i+1,1);B.link(i+1,1)}}); if(set.l)A.learn(set.l); A.mooname(set.m); [.9,.6,.3,.45,.7,.2,.55,.35].forEach((x,i)=>B.phase(i+1,x));
 const im=new Image();im.onload=()=>{cv.drawImage(im,0,0);cv.save();cv.scale(2,2);A.paint();cv.restore();cv.save();cv.scale(2,2);cv.translate(182,0);cv.beginPath();cv.rect(0,0,632,169);cv.clip();B.paint();cv.restore();document.title='ok'};im.src='data:image/png;base64,'+set.bg}
</script>'''.replace('PANEL',json.dumps(open(ROOT/'build'/'ochs3_panel.js',encoding='utf8').read())).replace('SCREEN',json.dumps(open(ROOT/'build'/'ochs3_screen.js',encoding='utf8').read()))
open(ROOT/'build'/'shot.html','w').write(html)
beispiel=dict(v=dict(rate=1.73,drift=35,driftsrc=5,src2=8,src3=12,src4=20,src5=17,src6=5,src7=22,src8=3,depth1=80,base1=45,depth2=60,base2=20,depth3=90,depth4=-70,base4=50,depth5=70,base5=15,depth6=95,depth7=85,depth8=40,base8=70),
 n=['Filter Freq','Dry/Wet','Resonance','Transpose','Macro 3','Reverb Size','Decay Time','Send A'],m='WOBBLY RUMINATOR')
sets={k:dict(beispiel,bg=bgs[k]) for k in KS}
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=CHROME); 
    for k,s in sets.items():
        g=b.new_page(viewport=dict(width=1908,height=338)); g.on('pageerror',lambda e:print(e)); g.goto((ROOT/'build'/'shot.html').as_uri()); g.evaluate('s=>draw(s)',s); g.wait_for_function("document.title=='ok'",timeout=8000); g.screenshot(path=ROOT/'docs'/'screenshots'/(k[5:]+'.png'))
