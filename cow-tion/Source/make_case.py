# Rendert die Gehaeuse aus der Mockup-Seite, 2-fach. Aufruf: python3 Source/make_case.py /pfad/zum/mockup/index.html
import json,os,sys
from playwright.sync_api import sync_playwright as P
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); k=169/211
with P() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); g=b.new_page(viewport={'width':1000,'height':900},device_scale_factor=2*k)
    g.route('**/*',lambda r:r.continue_() if r.request.url.startswith(('file:','data:')) else r.abort())
    g.goto('file://'+os.path.abspath(sys.argv[1])); g.wait_for_timeout(500)
    g.evaluate('''()=>{for(let i=1;i<9999;i++)clearInterval(i);document.querySelectorAll('body style').forEach(s=>document.head.append(s));const d=document.querySelector('.dev');document.body.innerHTML='';document.body.style.cssText='margin:0;padding:0;background:#e9b01f';document.body.append(d);d.style.borderRadius='0';d.style.boxShadow='inset 0 2px 2px #fff3c4cc,inset 0 -3px 5px #7a5200';document.getElementById('list').innerHTML='';document.getElementById('scene').innerHTML='';document.querySelectorAll('#keys button').forEach(e=>e.setAttribute('aria-pressed',false))}''')
    q=lambda s,n=0:g.evaluate('([s,n])=>{const r=document.querySelectorAll(s)[n].getBoundingClientRect();return[r.x,r.y,r.width,r.height]}',[s,n])
    s=lambda a:[round(v*k,2) for v in a]; L={'W':round(900*k),'lcd':s(q('.lcd')),'clear':s(q('#clear')),'keys':[s(q('#keys button',i)) for i in range(3)]}
    shot=lambda n,c:g.screenshot(path=f'{R}/Resources/{n}.png',clip=dict(zip(('x','y','width','height'),c)))
    shot('cowtion_case',[0,0,900,211])
    g.evaluate("document.querySelectorAll('#keys button').forEach(e=>e.setAttribute('aria-pressed',true))"); g.evaluate("document.getElementById('clear').style.filter='brightness(1.35) saturate(1.25) drop-shadow(0 0 7px #ff2814)'"); g.wait_for_timeout(100)
    L['keybox']=[]
    for i in range(3): c=q('#keys button',i); c=[c[0]-2,c[1]-2,c[2]+4,c[3]+5]; shot(f'cowtion_key{i}',c); L['keybox'].append(s(c))
    c=q('#clear'); c=[c[0]-12,c[1]-12,c[2]+24,c[3]+24]; shot('cowtion_clear',c); L['clearbox']=s(c)
    # CALF: nur Titel und Display
    g.evaluate('''()=>{const d=document.querySelector('.dev'),t=d.querySelector('.title').outerHTML;d.style.cssText+='width:240px;display:block;padding:11px';d.innerHTML=t+'<div class="hand" style="font-size:19px;line-height:1.1">Calf</div><div class="lcd" id="l" style="position:absolute;left:12px;top:70px;width:216px;height:129px;margin:0"></div>'}'''); g.wait_for_timeout(100)
    L['calfW']=round(240*k); L['calf']=s(q('#l')); shot('cowtion_calf',[0,0,240,211]); json.dump(L,open(R+'/Source/layout.json','w')); print(L); b.close()
