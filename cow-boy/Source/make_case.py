# Rendert das Gehaeuse (Metall) aus der Mockup-Seite, 2-fach: Resources/cowboy_case.png und lock_on.png, dazu Source/layout.json
import json,os
from playwright.sync_api import sync_playwright as P
H=os.path.dirname(os.path.abspath(__file__)); R=os.path.join(H,'..')
with P() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); k=169/211; g=b.new_page(viewport={'width':1000,'height':900},device_scale_factor=2*k)
    g.goto('file:///PFAD/ZUM/MOCKUP/index.html'); g.wait_for_timeout(400)
    g.evaluate('''()=>{document.querySelectorAll('body style').forEach(s=>document.head.append(s));const d=document.querySelector('.dev');document.body.innerHTML='';document.body.style.cssText='margin:0;padding:0;background:#365781';document.body.append(d);d.style.borderRadius='0';d.style.boxShadow='inset 0 2px 2px #a9c4e6aa,inset 0 -3px 5px #14253d';document.getElementById('lcd').innerHTML='';document.getElementById('dc').textContent='';const l=document.getElementById('dc').parentNode;l.style.height='40px'}''')
    c={'x':0,'y':0,'width':900,'height':211}
    g.screenshot(path=os.path.join(R,'Resources/cowboy_case.png'),clip=c)
    q=lambda s:g.evaluate('s=>{const r=document.querySelector(s).getBoundingClientRect();return[r.x,r.y,r.width,r.height]}',s)
    L=q('#lcd');K=q('#lock');C=g.evaluate("(()=>{const r=document.getElementById('dc').parentNode.getBoundingClientRect();return[r.x,r.y,r.width,r.height]})()")
    g.evaluate("document.getElementById('lock').setAttribute('aria-pressed',true)"); g.wait_for_timeout(100)
    m=14; box={'x':K[0]-m,'y':K[1]-m,'width':K[2]+2*m,'height':K[3]+2*m}; g.screenshot(path=os.path.join(R,'Resources/cowboy_lock.png'),clip=box)
    s=lambda a:[round(v*k,2) for v in a]
    json.dump(dict(W=round(900*k),lcd=s(L),ctl=s(C),lock=s([K[0]+K[2]/2,K[1]+K[3]/2]),lockbox=s(list(box.values()))),open(os.path.join(H,'layout.json'),'w')); b.close()
