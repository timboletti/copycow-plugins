import json,re,os,html,base64,glob,hashlib,shutil,sys
from fontTools.ttLib import TTFont
from fontTools.pens.svgPathPen import SVGPathPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.boundsPen import BoundsPen
from inhalt import *
from verlauf import V as VERLAUF
sys.path.insert(0,'/home/claude/repo/copycow-plugins/werkzeug'); import homepage as HP
Z='/home/claude/w/site'; T='/home/claude/w/'
kit={hashlib.sha256(open(f,'rb').read()).hexdigest()[:8]:f for f in glob.glob('/tmp/claude-tool-results/*/*') if os.path.isfile(f)}
os.makedirs(Z+'/img/geraete',exist_ok=True); os.makedirs(Z+'/js',exist_ok=True); os.makedirs(Z+'/css',exist_ok=True)
hv=kit['153e3021']; F=TTFont(hv); cm=F.getBestCmap(); gs=F.getGlyphSet(); 
try:
    kern={}
    for t in F['kern'].kernTables: kern.update(t.kernTable)
except KeyError: kern={}
def pfad(s):
    x=0; p=SVGPathPen(gs,ntos=lambda v:str(round(v))); b=BoundsPen(gs); prev=None
    for c in s:
        n=cm[ord(c)]
        if prev: x+=kern.get((prev,n),0)
        gs[n].draw(TransformPen(p,(1,0,0,-1,x,0))); gs[n].draw(TransformPen(b,(1,0,0,-1,x,0))); x+=gs[n].width; prev=n
    a=b.bounds; return dict(b=f'{a[0]:.0f} {a[1]:.0f} {a[2]-a[0]:.0f} {a[3]-a[1]:.0f}',d=p.getCommands(),w=a[2]-a[0],h=a[3]-a[1],y0=a[1],y1=a[3],x0=a[0])
def H(s,tag='h2',k=''):
    """Überschrift als Pfade, Wort für Wort, bricht normal um"""
    w=''
    for wort in s.split():
        p=pfad(wort); o=-930; hh=970   # gleiche Höhe für alle Wörter, Platz für Umlaute
        w+=f'<svg viewBox="{p["x0"]:.0f} {o} {p["w"]:.0f} {hh}" aria-hidden="true" style="aspect-ratio:{p["w"]:.0f}/{hh}"><path d="{p["d"]}"/></svg>'
    return f'<{tag} class="hv {k}"><span class="vo">{html.escape(s)}</span>{w}</{tag}>'
e=html.escape
# Echte Bilder: liegt img/echt/<id>.webp da, taucht es überall von selbst auf
ECHT={g['id']:f'img/echt/{g["id"]}.webp' for g in G if os.path.exists(f'{Z}/img/echt/{g["id"]}.webp')}
def masse(p):
    from PIL import Image
    return 'width="%d" height="%d"'%Image.open(Z+'/'+p).size
NOINDEX=''   # für Suchmaschinen freigegeben
def kopf(titel,besch,seite):
    n=lambda h,t:f'<a href="{h}">{t}</a>'
    return f'''<!doctype html>
<html lang="en">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width,initial-scale=1">
<title>{e(titel)}</title>
<meta name="description" content="{e(besch)}">
<meta property="og:title" content="{e(titel)}"><meta property="og:description" content="{e(besch)}"><meta property="og:image" content="img/herde.jpg">
{NOINDEX}<link rel="icon" href="img/kuhkopf_dunkel.svg">
<link rel="stylesheet" href="css/schriften.css"><link rel="stylesheet" href="css/copycow.css">
<script>try{{document.documentElement.dataset.look=localStorage.getItem('copycow-look')||'metall'}}catch(e){{document.documentElement.dataset.look='metall'}}</script>
</head>
<body>
<a class="sprung" href="#inhalt">Skip to content</a>
<header class="schiene"><a class="logo" href="index.html"><img src="img/logo_dunkel.svg" alt="COPYCOW home" width="150" height="40"></a>
<nav aria-label="Main" class="hand">{n(('#herd' if seite else 'index.html#herd'),'PLUGINS')}{n(('#install' if seite else 'index.html#install'),'INSTALL')}{n(('#questions' if seite else 'index.html#questions'),'QUESTIONS')}</nav></header>
<main id="inhalt">'''
FUSS='''<section class="heu" data-heu hidden><div class="platte schraub"><a class="laden" data-spende href="#" rel="noopener" target="_blank"><span class="taster" aria-hidden="true"></span><span class="lt"><b>Buy the cow some hay</b><small>Donations welcome, on Ko-fi</small></span></a><p>The plugins are free and stay free. If one of them ended up in your track, the cow accepts hay.</p></div></section></main>
<footer class="fuss platte"><img src="img/logo_dunkel.svg" alt="COPYCOW" width="190" height="50">
<p>All plugins are free. This site sets no cookies and loads nothing from other servers. The look you pick is only remembered in your own browser.</p>
<nav aria-label="Legal"><a href="imprint.html">Imprint</a><a href="privacy.html">Privacy</a></nav></footer>
<script src="js/daten.js"></script><script src="js/downloads.js"></script><script src="js/geraet.js"></script><script src="js/seite.js"></script>
</body>
</html>
'''
KNOPF='<a class="laden" data-laden="{id}" href="#"><span class="taster" aria-hidden="true"></span><span class="lt"><b>Download</b><small></small></span></a><p class="leder zettel" data-heu hidden><a data-spende href="#" rel="noopener" target="_blank">Buy the cow some hay</a></p>'
def leiste(id):
    g=next(x for x in G if x['id']==id); da=id in ECHT
    bild=f'<a class="lupe" id="i-lupe" href="{ECHT.get(id,"")}"{"" if da else " hidden"}><img src="{ECHT.get(id,ECHT["pitch-fork"])}" alt="Show the real {g["name"]} in large"></a><span class="lupe bald hand" id="i-bald"{" hidden" if da else ""} aria-hidden="true">SOON</span>'
    return f'<div class="platte leiste">{bild}<p><b class="hand" id="i-titel">{"PICTURE OF THE REAL PLUGIN" if g.get("ohne") else "ONLINE DEMO VERSION - PLUGIN DIFFERS"}</b><span id="i-toy">{e(satz(g))}</span></p></div>'
def satz(g): return 'No online demo of this one yet. Hover over the picture to see it large.' if g.get('ohne') else f'Hover over the picture to see the real {g["name"]}.' if g['id'] in ECHT else f'Screenshot of the real {g["name"]} coming soon.'
def manual(id,erst=True):
    a=A[id]
    teile=''.join(f'<section><h3 class="hand">{e(t)}</h3><dl>'+''.join(f'<div><dt>{e(x)}</dt><dd>{e(y)}</dd></div>' for x,y in z)+'</dl></section>' for t,z in a['teile'])
    vor='<ol class="start">'+''.join(f'<li>{e(s)}</li>' for s in a['start'])+'</ol>'; tipp=f'<p class="leder tipp">{e(a["tipp"])}</p>'
    return f'<div data-manual="{id}"{"" if erst else " hidden"}>{vor}<div class="teile">{teile}</div>{tipp}{verlauf(id)}</div>'
def klappe(inhalt,name,offen=False):
    return f'''<section class="anleitung klappe" id="manual"><details class="platte schraub"{" open" if offen else ""}><summary>{H('MANUAL')}<span class="hand" id="i-man">{name}</span><i class="hebel" aria-hidden="true"></i></summary><div class="innen">{inhalt}</div></details></section>'''
def unterteil(hier=''):
    karte=lambda g,n:(f'<a class="tier{" hier" if g["id"]==hier else ""}" href="{g["id"]}.html"{' aria-current="page"' if g["id"]==hier else ""}><img src="{ECHT.get(g["id"],"img/geraete/karte-"+g["id"]+".webp")}" alt="{g["name"]}" {masse(ECHT[g["id"]]) if g["id"] in ECHT else 'width="960" height="650"'} loading="lazy"><span class="leder"><b>{KARTE.get((n,g["id"]),(g["art"],""))[0]}</b> {e(KARTE.get((n,g["id"]),("",g["kurz"]))[1])}</span></a>')
    herde=''.join(f'<div class="platte schraub gruppe{" strip" if "ochs" in x else " zwei" if len(x)==2 and n not in BALD else " vierer" if len(x)==4 else " fuenfer" if len(x)==5 else ""}">'+H(KAT[n],"h3","kat")+''.join(karte(next(g for g in G if g['id']==i),n) for i in x)+(f'<div class="tier frei"><div class="fach">{H(BALD[n][0],"span")}<span class="hand">COMING SOON</span></div><span class="leder"><b>{BALD[n][1]}</b> {BALD[n][2]}</span></div>' if n in BALD else '')+'</div>' for n,x in enumerate(GRUPPEN))
    return f'''<section class="herde" id="herd"><div class="leder schild">{H('THE HERD')}<p>Every plugin has its own page with a manual, pictures and the download.</p></div>
<div class="weide">{herde}</div></section>
<section class="milch"><div class="platte schraub"><div class="mt">{H('MILK-SHAKE')}<p>At the bottom right there is a small switch marked MOD. In most of the real plugins it opens a drawer with eight modulators, and suddenly the knobs turn by themselves.</p><p>Click MAP, then click a knob, and it is hooked up to the shake. In the online demos the switch just makes everything move.</p><p>Want it for every knob in Ableton Live? <a href="milk-bar.html">MILK-BAR</a> is MILK-SHAKE as a Max for Live device.</p></div>
<img src="img/milkshake.webp" alt="The MILK-SHAKE drawer with eight modulators, a display and knobs" width="1920" height="768" loading="lazy"></div></section>
<section class="einbau" id="install"><div class="platte schraub">{H('IN THE BARN IN THREE STEPS')}
<ol><li><b>Download and open the installer</b><p>Google Drive says it cannot scan the file, as it does with every installer. Click “Download anyway”. The installer puts the plugin in the right place on your Mac.</p></li>
<li><b>If macOS blocks it</b><p>The plugins have no paid Apple certificate, so your Mac complains the first time. Go to System Settings, Privacy &amp; Security, scroll down and click “Open Anyway”.</p></li>
<li><b>Rescan in Ableton</b><p>Settings, Plug-Ins, Rescan. Look under COPYCOW. The names start with CC, for example CC PITCH-FORK. OCHS and MILK-BAR need no installer, just drag the file onto a MIDI track.</p></li></ol></div></section>
<section class="fragen" id="questions"><div class="schirm"><h2 class="pixel">Questions from the barn</h2>
<details open><summary>What do they cost?</summary><p>Nothing. All plugins are free downloads, no sign-up. Donations welcome. <a data-spende hidden rel="noopener" target="_blank">Buy the cow some hay on Ko-fi</a></p></details>
<details><summary>Do the real plugins sound like the devices on this page?</summary><p>They sound better. The devices on this page are online demos that your browser plays live. They show the idea with a handful of knobs. The real plugins have many more controls and their own sound engines.</p></details>
<details><summary>Is there a Windows version?</summary><p>Not at the moment. The plugins run on the Mac as VST3, many of them also as AU. OCHS and MILK-BAR run inside Ableton Live with Max for Live.</p></details>
<details><summary>What are LOOKS 1, 2 and 3?</summary><p>Every device comes in metal, wood and cowhide. It does not change the sound. Press the small buttons at the bottom of the device and the whole page changes clothes too.</p></details>
<details><summary>A plugin shows up twice in Ableton. Why?</summary><p>There is still an old version with an earlier name in your plug-in folder. Delete the old file, rescan, done.</p></details></div></section>
'''
def startseite():
    von={g['id']:g for g in G}
    liste=''.join(f'<li class="kat"><h2>{KAT[n]}</h2><ul>'+''.join(f'<li><button type="button" data-waehle="{x}"><i aria-hidden="true"></i>{von[x]["name"]}</button></li>' for x in z)+'</ul></li>' for n,z in enumerate(GRUPPEN))
    return kopf('COPYCOW plugins: free-range effects and instruments for Mac','Seventeen free plugins by COPYCOW, built like home-made effect boxes. Try online demos right in your browser.','index.html')+f'''
<section class="buehne start-b">
<div class="stall"><div><div class="leder schild">{H('FREE-RANGE PLUGINS','h1')}<p class="hand">SEVENTEEN BOXES FOR YOUR MUSIC AND ALL OF THEM FREE</p></div>
<div id="geraet" class="stand" data-geraet="pitch-fork"></div>{leiste('pitch-fork')}</div>
<aside class="platte wahl schraub"><ul class="tiere" aria-label="Pick a device">{liste}</ul>
<div class="info" aria-live="polite"><p id="i-kurz"><b></b> <span></span></p>{KNOPF.format(id='pitch-fork')}<p class="links"><a id="i-mehr" href="pitch-fork.html">More pictures</a><a href="#manual">Read the manual</a><a href="#manual" data-geschichte>Change history</a></p></div></aside></div>
</section>
{klappe(''.join(manual(g['id'],g['id']=='pitch-fork') for i,g in enumerate(G)),'PITCH-FORK')}
'''+unterteil()+FUSS
GAL={g['id']:[(g['id']+s,t) for s,t in (('-holz','Wood'),('-fell','Cowhide'),('-shake','MILK-SHAKE'),('-gone','Totally gone'),('-grid','Grid')) if os.path.exists(f"{Z}/img/echt/{g['id']}{s}.webp")] for g in G}
def verlauf(id,erst=True):
    # CHANGELOG.md (nur Einträge mit New, Changed, Fixed) und die Übersetzungen aus verlauf.py, höchstens bis zur Version im Drive
    p=f'/home/claude/repo/copycow-plugins/{id}/CHANGELOG.md'; n=lambda v:tuple(int(x) for x in v.split('.')); L={v:(d,[('New',a),('Changed',b),('Fixed',c)]) for v,d,a,b,c in VERLAUF.get(id,[])}
    for b in re.split(r'^## ',open(p).read(),flags=re.M)[1:]:
        m=re.match(r'(\d+\.\d+\.\d+) \(\d+-(\d+)-(\d+)\)',b); z=re.findall(r'^### (New|Changed|Fixed)\n(.*?)(?=^### |\Z)',b,re.M|re.S)
        if m and z and n(m[1])<=n(VER[id]): L[m[1]]=(f'{m[2]}-{m[3]}',[(t,[' '.join(x.split()) for x in re.split(r'^- ',y,flags=re.M)[1:]]) for t,y in z])
    o=''.join(HP.zeile(v,L[v][0] if isinstance(L[v][0],str) else f'12-{L[v][0]}',dict(L[v][1])) for v in sorted(L,key=n,reverse=True))
    return f'<details class="geschichte"><summary><span class="hand">CHANGE HISTORY</span><i class="hebel" aria-hidden="true"></i></summary><div><ol class="verlauf"><!--verlauf {id}-->{o}</ol><button type="button" class="aelter"{" hidden" if len(L)<4 else ""}>Show older versions</button></div></details>'
def geraeteseite(i):
    g=G[i]; id=g['id']
    hh=774 if id=='graze' else 650
    form=FORMAT.get(id,'VST3 and AU')
    mehr='<h2 class="hand">'+('WHAT IT CAN DO' if g.get('ohne') else 'THE REAL ONE ADDS')+'</h2><ul class="kann">'+''.join(f'<li>{e(m)}</li>' for m in MEHR[id])+'</ul>' if id in MEHR else ''
    oben=f'''<section class="buehne einzel"><div class="stall"><div><div id="geraet" class="stand" data-geraet="{id}"></div>{leiste(id)}</div>
<aside class="platte wahl schraub">{H(g['name'],'h1','klein')}<p class="art">{g['art'] if id in ('ochs','milk-bar') else g['art']+' for Mac'}, {form}</p><p>{e(g['lang'])}</p>{mehr}{KNOPF.format(id=id)}<p class="links"><a href="#manual">Read the manual</a><a href="#manual" data-geschichte>Change history</a></p></aside></div></section>'''
    if id in GAL and id in ECHT:
        bilder=''.join(f'<a class="lupe" href="img/echt/{f}.webp"><img src="img/echt/{f}.webp" alt="The real {g["name"]}: {t}" {masse(f"img/echt/{f}.webp")} loading="lazy"><span class="hand">{t.upper()}</span></a>' for f,t in [(id,'Metal')]+GAL[id])
        gal=f'<section class="bilder"><div class="leder schild">{H("THE REAL PLUGIN")}<p>Hover over a picture or tap it to see it large.</p></div><div class="drei{" vier" if len(GAL[id])==3 else ""}{" lang" if id in ("ochs","milk-bar") else ""}">{bilder}</div></section>'
    else:
        bilder=''.join(f'<button type="button" data-look="{l}"><img src="img/geraete/karte-{id}{"" if l=="metall" else "-"+l}.webp" alt="{g["name"]} in {t}" width="960" height="{hh}" loading="lazy"><span class="hand">{t.upper()}</span></button>' for l,t in (('metall','Metal'),('holz','Wood'),('fell','Cowhide')))
        gal=f'<section class="bilder"><div class="leder schild">{H("THREE LOOKS")}<p>Click a picture and the device changes clothes.</p></div><div class="drei">{bilder}</div></section>'
    return kopf(f'{g["name"]} by COPYCOW',g['kurz'],id)+oben+klappe(manual(id),g['name'],True)+gal+f'''
'''+unterteil(id)+FUSS
def recht(t,body): return kopf(t.title()+' | COPYCOW',t.title(),'')+f'<section class="anleitung"><div class="platte schraub recht">{H(t)}{body}</div></section>'+FUSS
def w(p,s): open(Z+'/'+p,'w').write(s)
w('index.html',startseite())
for i,g in enumerate(G): w(g['id']+'.html',geraeteseite(i))
ICH='<p>Tim Reichelt<br>Büssemstr. 2<br>45136 Essen<br>Germany</p><p>Email: <a href="mailto:tim@rei-chelt.de">tim@rei-chelt.de</a></p>'
w('imprint.html',recht('IMPRINT',ICH+'<p>COPYCOW is a small label from Essen. The plugins are free and come without any warranty.</p>'))
w('privacy.html',recht('PRIVACY','<h3 class="hand">WHO IS RESPONSIBLE</h3>'+ICH+"""<h3 class="hand">THIS SITE</h3><p>This site sets no cookies, counts no visits and loads its fonts and pictures from its own server. The look you pick is stored in your browser and never sent anywhere.</p>
<h3 class="hand">HOSTING</h3><p>This site is hosted by GitHub Pages, a service of GitHub, Inc. in the USA. When you open a page, GitHub receives your IP address and may log it for security reasons. This is needed to show you the site at all (Art. 6 (1) f GDPR, our interest in a site that works and is secure). <a href="https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement" rel="noopener" target="_blank">GitHub’s privacy statement</a></p>
<h3 class="hand">DOWNLOADS</h3><p>The installers are stored on Google Drive. Only when you click a download button does your browser contact Google and fetch the file from there. <a href="https://policies.google.com/privacy" rel="noopener" target="_blank">Google’s privacy policy</a></p>
<h3 class="hand">DONATIONS</h3><p>The donation button is a plain link to Ko-fi. Nothing is loaded from there until you click it. From there on, the privacy policies of Ko-fi and of the payment service you choose apply.</p>
<h3 class="hand">EMAIL</h3><p>If you write to us, we use your address and your message to answer you, and delete them when they are no longer needed.</p>
<h3 class="hand">YOUR RIGHTS</h3><p>You can ask what data we hold about you and have it corrected, deleted or restricted, ask for a copy, and object to its use. Just send an email. You can also complain to a data protection authority, for example the one of North Rhine-Westphalia (LDI NRW).</p>"""))
for alt in ('impressum.html','datenschutz.html'):
    if os.path.exists(Z+'/'+alt): os.remove(Z+'/'+alt)
sp=re.findall(r'\{ "(\w+)", (\{ \{.*\} \}) \}',__import__('subprocess').check_output(['git','-C','/home/claude/repo/copycow-plugins','show','1ffbde5:graze/Source/PresetData.h'],text=True))[:6]
weide=[[n,json.loads(z.replace('{','[').replace('}',']'))] for n,z in sp]; assert len(weide)==6
gd={g['id']:dict(ohne=g.get('ohne',0),name=g['name'],zusatz=g['zusatz'],kurz=g['kurz'],art=g['art'],lack=g['lack'],tinte=g['tinte'],bpm=g['bpm'],regler=g['regler'],taster=g['taster'],schalter=g['schalter'],echt=ECHT.get(g['id'],''),satz=satz(g),hinweis=HINWEIS.get(g['id'],'PRESS ON FOR SOUND'),titel={k:pfad(g['name'])[k] for k in 'bdwh'}) for g in G}
w('js/daten.js','/* Namen, Farben, Regler und Schriftzüge der Geräte. Wird von geraet.js gelesen. */\nwindow.COPYCOW='+json.dumps(dict(geraete=gd,zeichen={c:{k:pfad(c)[k] for k in 'bd'} for c in '-+123'},weide=weide),ensure_ascii=False,separators=(',',':'))+';\n')
w('js/downloads.js','''/* HIER DIE DOWNLOADS EINTRAGEN
   Die Installer liegen in Google Drive im Ordner COPYCOW PLUGINS. Wird eine Datei dort
   überschrieben, bleibt der Link gleich. Nie löschen und neu anlegen, sonst ändert er sich.
   version: steht am Knopf und wird von homepage.py mit geändert
   Ist datei leer, steht am Knopf "Coming soon". */
window.COPYCOW_SPENDE = 'https://ko-fi.com/timboletti';   // Ko-fi-Link, leer = kein Spendenknopf

window.COPYCOW_DOWNLOADS = {
'''+',\n'.join(f"  '{g['id']}': {{ version: '{VER[g['id']]}', datei: '{DL.get(g['id'],('',''))[1]}' }}" for g in G)+'\n};\n')
for f in ('geraet.js','seite.js'): shutil.copy(f,Z+'/js/'+f)
shutil.copy('copycow.css',Z+'/css/copycow.css')
# Schriften eingebettet, damit sie auch per Doppelklick in jedem Browser laden
def woff(f,uni=None):
    from fontTools import subset
    o=subset.Options(); o.flavor='woff2'; o.layout_features=['*']; ft=subset.load_font(f,o); s=subset.Subsetter(o); s.populate(unicodes=uni or range(32,0x2030)); s.subset(ft); subset.save_font(ft,'/tmp/x.woff2',o); return base64.b64encode(open('/tmp/x.woff2','rb').read()).decode()
b=lambda f:base64.b64encode(open(f,'rb').read()).decode()
bar=T+'f_fontsource-barlow-6.0.1.tgz/package/files/barlow-latin-%s-normal.woff2'
w('css/schriften.css','/* Tim = eigene Handschrift. Display = VT323, Text = Barlow, beide SIL Open Font License. */\n'+''.join(f"@font-face{{font-family:{n};font-weight:{g_};font-display:block;src:url(data:font/woff2;base64,{d}) format('woff2')}}\n" for n,g_,d in (('Tim',400,woff(kit['541efcd7'])),('Display',400,woff(kit['4542fb89'],list(range(32,256))+[0x2013])),('Text',400,b(bar%400)),('Text',600,b(bar%600)))))
HP.frisch(Z)
print('Seiten ok')
