# Zeichnet Display und Fenster mit dem echten Code (jsui auf Canvas nachgebildet)
import os,json,base64,subprocess
from playwright.sync_api import sync_playwright as P
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); code=open(R+'/build/cowboy_screen.js').read(); G=json.load(open(R+'/Source/layout.json'))
maps=json.loads(subprocess.run(['node',R+'/Source/maps.mjs'],capture_output=True,text=True).stdout)
img='data:image/png;base64,'+base64.b64encode(open(R+'/Resources/cowboy_case.png','rb').read()).decode()
shim='''const c=document.getElementById('c'),q=c.getContext('2d');q.scale(2,2);var mgraphics={init(){},redraw(){},set_source_rgba(r,g,b,a){q.fillStyle=q.strokeStyle=`rgba(${r*255},${g*255},${b*255},${a})`},rectangle(x,y,w,h){q.beginPath();q.rect(x,y,w,h)},fill(){q.fill();q.beginPath()},move_to(x,y){q.moveTo(x,y)},line_to(x,y){q.lineTo(x,y)},close_path(){q.closePath()}};
function Task(){this.schedule=this.cancel=function(){}}function arrayfromargs(a){return Array.from(a)}function outlet(){window.O=[...arguments]}var jsarguments=%s;'''
def page(b,name,cow,fl,extra=''):
    w,h=(420,300) if fl else (G['W'],169); g=b.new_page(viewport={'width':w,'height':h},device_scale_factor=2); er=[]; g.on('pageerror',lambda e:er.append(str(e)))
    m=maps[cow]; s=''.join(f"slot({i},{json.dumps(m['k'][i] or '-')},{json.dumps(m['p'][i] or '-')},{0 if i==13 and cow=='NOSE-RING' else 1},{m['c'][i]},{1 if i==2 and 'setmap' in extra else 0});val({i},{(i*37%100)/100});" for i in range(32))
    g.set_content(f"<body style='margin:0;background:url({img}) 0 0/{w}px 169px'><canvas id=c width={2*w} height={2*h} style='width:{w}px;height:{h}px;display:block'></canvas><script>{shim%json.dumps(['x','float'] if fl else ['x'])}\n{code}\nsettitle('{cow}');controller('XONE:K1','K2','K3');surface(2);{s}{extra};paint();</script>")
    g.wait_for_timeout(150); g.screenshot(path=f'{R}/build/{name}.png'); print(name,er); return g
with P() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    g=page(b,'a','DUB-BULL',0); print(g.evaluate("onclick(170+394-30,24),O"),g.evaluate("onclick(52,111),O"),g.evaluate("onclick(600,92),O"),g.evaluate("onclick(600,108),O"),g.evaluate("onclick(180,50),O"))
    page(b,'b','ELECTRIC-COWBELL',0,"setmap(1,5)"); page(b,'c','DUB-BULL',1)
    d=page(b,'d','LACTIC-ACID',0,"menu=1;controller('MF TWISTER')"); page(b,'e','LACTIC-ACID',0,"menu=1;surface(0);controller('MF TWISTER')"); L=G['lcd']
    page(b,'g','LACTIC-ACID',0,"controller('MF TWISTER');came(189,0,45);say('')"); page(b,'h','LACTIC-ACID',1,"say('')"); print(d.evaluate(f"onclick({L[0]+120},{L[1]+30}),O.join()+menu"),d.evaluate("onclick(600,100),menu"))
    b.close()
