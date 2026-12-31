# python3 docs/pdf.py      deutsche Anleitung
# python3 docs/pdf.py en   englische fuer Homepage und Paket
import json,subprocess,base64,re,os,html,sys
from playwright.sync_api import sync_playwright as P
R=os.path.join(os.path.dirname(os.path.abspath(__file__)),'..'); V=open(R+'/VERSION').read().strip()
M=json.loads(subprocess.run(['node',R+'/Source/maps.mjs'],capture_output=True,text=True).stdout); A=json.load(open(R+'/docs/assets.json')); EN='en' in sys.argv
D=json.loads(subprocess.run(['node','-e',"const {COWS}=new Function(require('fs').readFileSync('"+R+"/Source/maps_data.js','utf8')+';return{COWS}')();const o={};for(const c in COWS)o[c]=COWS[c][0];console.log(JSON.stringify(o))"],capture_output=True,text=True).stdout)
fonts,title,logo,plate=(A[k] for k in('fonts','title','logo','plate'))
img=lambda f:'data:image/png;base64,'+base64.b64encode(open(f'{R}/build/{f}.png','rb').read()).decode()
C=['#4a74e8','#1ba8cf','#e0a800','#2fae55','#9a5fe0','#e0402c']; e=html.escape
def grid(k,p,c,n):
    o=''
    for i in range(16):
        a=k[i]; o+=f'<div class="k" style="--c:{C[c[i]] if a else "#d9ccb2"}">'+(f'<b>{e(a)}</b>' if a else '')+(f'<i>{e(re.sub(chr(94)+'CH[12] ','',p[i]))}</i>' if p[i] else '')+'</div>'
    return f'<div class="pg"><span>{n}</span><div class="g">{o}</div></div>'
cards=[];eins=[]
for n,m in M.items():
    two=any(m['k'][16:]) or any(m['p'][16:]); (cards if two else eins).append((n,f'<section class="cow"><h3>{n}<small>{e(D[n])}</small></h3><div class="ps">'+grid(m['k'][:16],m['p'][:16],m['c'][:16],'Seite 1')+(grid(m['k'][16:],m['p'][16:],m['c'][16:],'Seite 2') if two else '')+'</div></section>'))
foot=lambda n:f'<footer><span>COW-BOY {V}</span><span>{n}</span></footer>'
key=lambda c,t:f'<li><u style="background:{C[c]}"></u>{t}</li>'
H=f'''<!DOCTYPE html><html lang="de"><head><meta charset="utf-8"><title>COW-BOY Anleitung</title><style>{fonts}
@page{{size:A4;margin:0}}*{{box-sizing:border-box}}body{{margin:0;font:11pt/1.45 "DejaVu Sans","Liberation Sans",Arial,sans-serif;font-family:"Inter","Liberation Sans",Arial,sans-serif;color:#231a12;-webkit-print-color-adjust:exact}}
.p{{width:210mm;height:297mm;padding:14mm 15mm 16mm;position:relative;break-after:page;overflow:hidden;background:#f6ead2}}
footer{{position:absolute;left:15mm;right:15mm;bottom:8mm;display:flex;justify-content:space-between;font-size:9pt;color:#7a6243}}
.head{{margin:-14mm -15mm 7mm;padding:12mm 15mm 7mm;background:#365781;color:#fff;display:flex;justify-content:space-between;align-items:center}}.head .title{{width:92mm;display:block}}.hand{{font-family:Bille;text-transform:uppercase;font-size:20pt;line-height:1.1;margin-top:3mm}}
.plate{{width:46mm;height:13.5mm;background:url({plate}) center/100% 100%;display:grid;place-items:center}}.plate img{{width:34mm}}
h2{{font-size:17pt;line-height:1.15;margin:6mm 0 2.5mm}}h2:first-child{{margin-top:0}}p{{margin:0 0 2.5mm}}.dev{{width:100%;display:block;border-radius:2mm;margin:0 0 5mm}}
ol.s{{list-style:none;margin:0;padding:0;counter-reset:s}}ol.s>li{{counter-increment:s;position:relative;padding-left:13mm;margin-bottom:4.2mm}}ol.s>li::before{{content:counter(s);position:absolute;left:0;top:-.5mm;width:9mm;height:9mm;border-radius:50%;background:#365781;color:#fff;font-weight:700;display:grid;place-items:center;font-size:12.5pt}}ol.s b.t{{display:block;font-size:12.5pt}}
table{{border-collapse:collapse;width:100%}}td{{padding:1.7mm 3mm 1.7mm 0;vertical-align:top;border-top:1px solid #d3bd93}}td:first-child{{font-weight:700;width:40mm}}
.key{{list-style:none;padding:0;margin:0 0 2mm;columns:2}}.key li{{margin-bottom:1.5mm}}.key u{{display:inline-block;width:8mm;height:3mm;border-radius:1mm;margin-right:2.5mm}}
.two{{display:grid;grid-template-columns:72mm 1fr;gap:8mm;align-items:start}}.two img{{width:100%;border-radius:2mm;display:block}}
.cow{{margin-bottom:5mm}}h3{{font-size:14pt;margin:0 0 1.4mm;line-height:1}}h3 small{{font-weight:400;font-size:9.5pt;color:#7a6243;margin-left:3mm}}.ps{{display:grid;grid-template-columns:1fr 1fr;gap:5mm}}.pg>span{{font-size:8.5pt;color:#7a6243;display:block;margin-bottom:.6mm}}
.g{{display:grid;grid-template-columns:repeat(4,1fr);gap:1mm;background:#1b1b1f;border-radius:2mm;padding:1.6mm}}.k{{background:#2b2b31;border-bottom:1mm solid var(--c);border-radius:.8mm;height:11.1mm;padding:.9mm .5mm 0;text-align:center;color:#fff;display:flex;flex-direction:column;justify-content:center;line-height:1.02;overflow:hidden}}.k b{{font-size:7.6pt;font-weight:600}}.k i{{font-style:normal;font-size:6.6pt;color:#ff9c88;margin-top:.5mm}}.drei{{display:grid;grid-template-columns:repeat(3,1fr);gap:9mm 5mm}}.drei .ps{{display:block}}.drei .k b{{font-size:6.7pt}}.drei .k i{{font-size:5.9pt}}.drei h3 small{{display:block;margin:1mm 0 0}}
</style></head><body>
<div class="p"><div class="head"><div>{title}<div class="hand">Rounds up every knob</div></div><div class="plate"><img src="{logo}"></div></div>
<img class="dev" src="{img('g')}">
<p>COW-BOY legt deinen Controller automatisch auf das Plugin, das du in Ableton gerade anklickst. Jede Cow hat ihre eigene Belegung, in der Reihenfolge ihres Designs.</p>
<h2>Einmal einrichten</h2><ol class="s">
<li><b class="t">Live beenden, dann „COW-BOY einrichten.command“ doppelklicken</b>Das legt COW-BOY in Lives Bibliothek und gibt die Regler aller Cows frei, für AU und VST3. Blockt der Mac die Datei: Systemeinstellungen, Datenschutz &amp; Sicherheit, „Dennoch öffnen“.</li>
<li><b class="t">Controller anstecken und Live starten</b>Der Controller muss vor Live angesteckt sein.</li>
<li><b class="t">In Live: Einstellungen, Tempo &amp; MIDI</b>In einer freien Zeile bei Bedienoberfläche „MaxForLive“ wählen. Bei Eingang <b>und</b> Ausgang deinen Controller. Weiter unten beim Controller „Track“ und „Remote“ ausschalten.</li>
<li><b class="t">COW-BOY auf eine MIDI-Spur ziehen</b>Links in Live: User Library, Presets, MIDI Effects, Max MIDI Effect. Einmal pro Projekt reicht.</li>
<li><b class="t">Controller auswählen und einen Regler drehen</b>In COW-BOY rechts auf CONTROLLER klicken und deinen antippen. Beim Drehen zeigt es, was ankommt, zum Beispiel „CH14 CC0=45“. Am Twister danach einen Regler einmal <b>drücken</b>: So findet COW-BOY den Kanal für die Farben. Das merkt es sich.</li></ol>{foot(1)}</div>
<div class="p"><h2>Spielen</h2><p><b>Cow in Live anklicken, fertig.</b> Klick unten in Live auf den Gerätetitel oder dreh im Plugin-Fenster einen Regler. COW-BOY belegt den Controller sofort. Alle Belegungen stehen ab Seite 3.</p>
<div class="two"><img src="{img('h')}"><div><p>Das Fenster von SHOW bleibt über Live liegen und zeigt immer, was gerade auf welchem Regler liegt. Rot steht, was beim Drücken passiert.</p><p>Der Balken zeigt den Wert. Ein weißer Strich zeigt, wo dein Regler steht. Er greift, sobald du am Wert vorbeikommst.</p></div></div>
<h2>Knöpfe</h2><table><tr><td>LOCK</td><td>COW-BOY bleibt auf dieser Cow, auch wenn du etwas anderes anklickst.</td></tr><tr><td>SHOW</td><td>Schaltet das Fenster mit der Belegung an und aus.</td></tr><tr><td>PAGE</td><td>Seite 1 oder 2. Am Twister wechselst du über die Bank, die Anzeige folgt von selbst. Bank 3 und 4 machen dasselbe wie 1 und 2.</td></tr><tr><td>MAP</td><td>Eigene Belegung: MAP an, Regler anfassen, in Live einen Parameter anklicken, MAP aus. Eigene Plätze tragen ein M. Bei MAP wird daraus ein X zum Löschen. Gespeichert wird im Projekt.</td></tr></table>
<h2>Licht am Twister</h2><p>Der Ring zeigt den Wert. Hell: Die Drück-Funktion ist an. Dunkel: Hier liegt nichts.</p><ul class="key">{key(1,'Zeit')}{key(2,'Ton und Breite')}{key(3,'Filter, Raum und Zerre')}{key(4,'DRUNK, STONED, SPACED OUT')}{key(5,'Mix und Lautstärke')}{key(0,'Alles andere')}</ul>
<h2>Wenn etwas nicht geht</h2><table>
<tr><td>NOT SET UP</td><td>In Live fehlt „MaxForLive“, siehe Schritt 3.</td></tr>
<tr><td>TURN A KNOB</td><td>Es kommt kein Signal an. Controller ab- und wieder anstecken. Heißen in Live zwei Geräte gleich, das andere wählen.</td></tr>
<tr><td>? am Regler</td><td>Live zeigt diesen Regler nicht. Das Einrichten nochmal starten und die Cow neu auf die Spur ziehen. In alten Projekten: Dreieck am Gerät, „Configure“, Regler im Plugin anfassen.</td></tr>
<tr><td>Anderes Plugin</td><td>COW-BOY nimmt die ersten 32 Regler, die Live zeigt. Mit MAP änderst du sie.</td></tr></table>{foot(2)}</div>'''
n=3
for i in range(0,len(cards),4):
    H+=f'<div class="p">'+''.join(x[1] for x in (cards[i:i+4]))+foot(n)+'</div>'; n+=1
H+='<div class="p"><h2>Diese Cows passen auf eine Seite</h2><div class="drei" style="margin-top:6mm">'+''.join(x[1] for x in eins)+'</div>'+foot(n)+'</div>'
H+='</body></html>'
if EN:
    for a,b in sorted(json.load(open(R+'/docs/en.json')).items(),key=lambda x:-len(x[0])):
        assert a in H,a
        H=H.replace(a,b)
    assert not re.search('[äöüßÄÖÜ„]',re.sub(r'data:[^\"\')]*','',H)),re.findall('.{20}[äöüß„].{20}',H)[:5]
with P() as p:
    b=p.chromium.launch(executable_path='/usr/bin/google-chrome',args=['--no-sandbox']); g=b.new_page(); g.set_content(H); g.wait_for_timeout(400)
    print(g.evaluate("""()=>[...document.querySelectorAll('.p')].map((p,i)=>{const f=p.querySelector('footer').getBoundingClientRect().top;const m=Math.max(...[...p.children].filter(x=>x.tagName!='FOOTER').map(x=>x.getBoundingClientRect().bottom));return [i+1,Math.round(f-m)]})"""), g.evaluate("[...document.querySelectorAll('.k')].filter(k=>k.scrollHeight>k.clientHeight+1||k.scrollWidth>k.clientWidth+1).map(k=>k.innerText).slice(0,20)"))
    g.pdf(path=R+('/docs/COW-BOY Manual.pdf' if EN else '/docs/COW-BOY Anleitung.pdf'),format='A4',print_background=True,margin=dict(top='0',bottom='0',left='0',right='0')); b.close()
