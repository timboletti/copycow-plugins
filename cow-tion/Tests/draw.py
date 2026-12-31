# Zeichnet Geraet, Popup und CALF mit dem echten Code (jsui auf Canvas nachgebildet)
import os,json,base64
from playwright.sync_api import sync_playwright as P
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); G=json.load(open(R+'/Source/layout.json'))
u=lambda n:'data:image/png;base64,'+base64.b64encode(open(f'{R}/Resources/{n}.png','rb').read()).decode()
shim='''const c=document.getElementById('c'),q=c.getContext('2d');q.scale(2,2);var mgraphics={init(){},redraw(){},set_source_rgba(r,g,b,a){q.fillStyle=q.strokeStyle=`rgba(${r*255},${g*255},${b*255},${a})`},rectangle(x,y,w,h){q.beginPath();q.rect(x,y,w,h)},ellipse(x,y,w,h){q.beginPath();q.ellipse(x+w/2,y+h/2,w/2,h/2,0,0,7)},fill(){q.fill();q.beginPath()},stroke(){q.stroke();q.beginPath()},move_to(x,y){q.moveTo(x,y)},line_to(x,y){q.lineTo(x,y)},curve_to(...a){q.bezierCurveTo(...a)},close_path(){q.closePath()},set_line_width(w){q.lineWidth=w},set_line_cap(w){q.lineCap=w},set_line_join(w){q.lineJoin=w}};
function arrayfromargs(a){return Array.from(a)}function outlet(){window.O=[...arguments]}var jsarguments=%s;'''
def img(n,r): return f"<img src='{u(n)}' style='position:absolute;left:{r[0]}px;top:{r[1]}px;width:{r[2]}px;height:{r[3]}px'>"
def page(b,name,w,h,code,arg,js,pics):
    g=b.new_page(viewport={'width':w,'height':h},device_scale_factor=2); er=[]; g.on('pageerror',lambda e:er.append(str(e)))
    g.set_content(f"<body style='margin:0'>{pics}<canvas id=c width={2*w} height={2*h} style='position:relative;width:{w}px;height:{h}px;display:block'></canvas><script>{shim%json.dumps(arg)}\n{open(R+'/build/'+code).read()}\n{js};paint();</script>"); g.wait_for_timeout(150); g.screenshot(path=f'{R}/build/{name}.png'); print(name,er); return g
W=G['W']; case=img('cowtion_case',[0,0,W,169]); S='cowtion_screen.js'
with P() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox'])
    page(b,'a',W,169,S,['x'],'',case+img('cowtion_key1',G['keybox'][1]))
    g=page(b,'b',W,169,S,['x'],"learned(1);amount(6);row(0,1,0,1.4,6,'MasterSUM TOO HOT');row(1,0,0,2.4,4,'BASSCC FAT-COW');row(2,0,2,1.2,21,'Vocal Lead Doubled 02DEVICE');row(3,0,1,.4,5,'DRUMSFADER');done();feel(2)",case+img('cowtion_key2',G['keybox'][2])+img('cowtion_clear',G['clearbox']))
    print(g.evaluate("[[80,110],[612,116],[400,60]].map(a=>(onclick(...a),O.join()))"))
    page(b,'c',W,169,S,['x'],"place(0)",case+img('cowtion_key0',G['keybox'][0]))
    f=page(b,'d',330,112,S,['x','float'],"pop(1,1.4,1,6,'MasterLOUDEST: DRUMS')",''); print(f.evaluate("[[120,80],[190,80],[260,80]].map(a=>(onclick(...a),O.join()))"))
    page(b,'f',330,112,S,['x','float'],"pop(1,1.4,1,6,'MasterX');fixed()",'')
    page(b,'e',G['calfW'],169,'cowtion_calf.js',['x'],"name='CC FAT-COW';hold=2.1",img('cowtion_calf',[0,0,G['calfW'],169])); b.close()
from PIL import Image
o=Image.new('RGB',(1442,1500),'#666'); y=0
for n in 'abc': i=Image.open(f'{R}/build/{n}.png'); o.paste(i,(0,y)); y+=348
o.paste(Image.open(f'{R}/build/d.png'),(0,y)); o.paste(Image.open(f'{R}/build/e.png'),(720,y)); o.paste(Image.open(f'{R}/build/f.png'),(0,y+230)); o.save(R+'/build/all.png')
