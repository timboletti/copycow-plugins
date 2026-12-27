# Bilder der Oberflaeche in 2-facher Groesse: fuehrt die echten Skripte und die echte Berechnung im Browser aus.
# Erst Source/build.py laufen lassen. Braucht: pip install playwright und Chrome (Pfad in CHROME)
import json,base64,os,sys
from pathlib import Path
from playwright.sync_api import sync_playwright
ROOT=Path(__file__).resolve().parent.parent; CHROME=os.environ.get('CHROME','/usr/bin/google-chrome'); B=ROOT/'build'
rd=lambda p:open(p,encoding='utf8').read()
src={n:rd(B/f'milkbar_{n}.js') for n in('map','panel','screen','touch')}
gx=rd(ROOT/'Tests'/'genexpr.js').replace("const fs=require('fs');",'').replace("module.exports=","var GX=").replace("fs.readFileSync(file,'utf8')",'file')
html='''<body style="margin:0;background:#1e1e20"><canvas id=c height=338></canvas><script>GENX;HARN;
const cv=document.getElementById('c').getContext('2d');
const M={init(){},redraw(){},set_source_rgba(r,g,b,a){this.c=`rgba(${r*255},${g*255},${b*255},${a})`},b(){if(!this.o){cv.beginPath();this.o=1}},rectangle(x,y,w,h){this.b();cv.rect(x,y,w,h)},arc(...a){this.b();cv.arc(...a)},move_to(x,y){this.b();cv.moveTo(x,y)},line_to(x,y){this.b();cv.lineTo(x,y)},close_path(){cv.closePath()},fill(){cv.fillStyle=this.c;cv.fill('nonzero');this.o=0},stroke(){cv.strokeStyle=this.c;cv.stroke();this.o=0},set_line_width(w){cv.lineWidth=w},set_line_cap(c){cv.lineCap=c},set_line_join(c){cv.lineJoin=c},translate(x,y){cv.translate(x,y)}};
const G=GX(GEN,()=>Math.random()*2-1,3200),H=Harness(SRC,G,M);
const T=['Filter Freq','Dry/Wet','Resonance','Transpose','Macro 3','Reverb Size','Decay Time','Send A','Drive'];
T.forEach((n,i)=>H.live[11+i]={path:'x '+i,name:n,min:0,max:1,value:[.5,.4,.3,.5,.6,.5,.35,.5,.3][i]});
function run(o,bg){ let r=5;Math.random=()=>{r=(r*16807)%2147483647;return r/2147483647};
 H.map('init'); [[1,11,45,3/15],[2,12,60,5/15],[3,13,-55,8/15],[4,14,35,10/15],[5,15,50,6/15],[6,16,40,9/15],[7,17,70,8/15],[8,18,45,8/15]].forEach(([i,id,d,ra])=>{H.map('learn',i,0);H.click(id);H.control('depth'+i,d);H.control('rate'+i,ra)});
 H.map('learn',1,1);H.click(19);H.map('learn',3,1);H.click(12);H.control('x3_2',30);H.control('x5_13',25);H.control('on6',0);H.control('sync3',0);H.control('rate3',.62);H.map('moo',0);H.panel('mooname','STRAWBERRY STAMPEDE');H.panel('setsmall',o.small?1:0);H.screen('setsmall',o.small?1:0);H.panel('tempo',124);
 if(o.grid)H.map('grid'); if(o.menu)H.map('view','shape',4); if(o.target)H.map('view','target',2); G.P.play=1;G.P.bpm=124;
 for(let f=0;f<96;f++){ for(let s=0;s<128;s+=1){ if(s%32==0){G.P.ppq=(f*128+s)/3200*124/60} if(f%11==4&&s==0)G.P.hit++; G.step(); } for(let i=1;i<=8;i++){H.screen('setout',i,G.O[12+i]);H.screen('setphase',i,G.O[20+i])} H.screen('tick'); }
 return new Promise(ok=>{const im=new Image();im.onload=()=>{const w=im.width;document.getElementById('c').width=w;cv.drawImage(im,0,0);cv.save();cv.scale(2,2);H.panel('paint');cv.restore();if(!o.small){cv.save();cv.scale(2,2);cv.translate(182,0);H.screen('paint');cv.restore()}ok(w)};im.src='data:image/png;base64,'+bg})}
</script>'''.replace('GENX',gx).replace('HARN',rd(ROOT/'Tests'/'harness.js')).replace('GEN,',json.dumps(rd(B/'engine.genexpr'))+',',1).replace('Harness(SRC',"Harness("+json.dumps(src))
(B/'shot.html').write_text(html,encoding='utf8')
S=ROOT/'docs'/'screenshots'
shots=[('voll_metall',{},S/'metall.png'),('voll_holz',{},S/'holz.png'),('voll_fell',{},S/'fell.png'),('voll_metall',dict(grid=1),S/'grid.png'),('klein_metall',dict(small=1),B/'klein.png'),('voll_holz',dict(menu=1),B/'menu.png'),('voll_fell',dict(target=1),B/'target.png')]
with sync_playwright() as p:
    b=p.chromium.launch(executable_path=CHROME)
    for bg,o,out in shots:
        g=b.new_page(viewport=dict(width=1956,height=338)); g.on('pageerror',lambda e:print('FEHLER',e)); g.goto((B/'shot.html').as_uri())
        w=g.evaluate('([o,bg])=>run(o,bg)',[o,base64.b64encode((ROOT/'Resources'/f'milkbar_{bg}.png').read_bytes()).decode()]); g.screenshot(path=out,clip=dict(x=0,y=0,width=w,height=338))
