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
# Welche Geraete eine Online-Demo haben, sagt geraet.js. Eine neue Demo braucht dort M['id'], eine Zeile in NEU und img/geraete/id-metall.webp
DEMO=set(re.findall(r"M\['([a-z-]+)'\] = ",open('geraet.js').read()))
for g in G: g['ohne']=int(g['id'] not in DEMO)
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
<nav aria-label="Main" class="hand">{n('jam.html','JAM')}{n(('#herd' if seite else 'index.html#herd'),'PLUGINS')}{n(('#downloads' if seite=='index.html' else 'index.html#downloads'),'DOWNLOADS')}{n(('#install' if seite else 'index.html#install'),'INSTALL')}{n(('#questions' if seite else 'index.html#questions'),'QUESTIONS')}</nav></header>
<main id="inhalt">'''
FUSS='''<section class="heu" data-heu hidden><div class="platte schraub"><a class="laden" data-spende href="#" rel="noopener" target="_blank"><span class="taster" aria-hidden="true"></span><span class="lt"><b>Buy the cow some hay</b><small>Donations welcome, on Ko-fi</small></span></a><p>The plugins are free and stay free. If one of them ended up in your track, the cow accepts hay.</p></div></section></main>
<footer class="fuss platte"><img src="img/logo_dunkel.svg" alt="COPYCOW" width="190" height="50">
<p>All plugins are free. This site sets no cookies and loads nothing from other servers. The look you pick and the jams you save are only remembered in your own browser.</p>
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
    herde=''.join(f'<div class="platte schraub gruppe{" strip" if "ochs" in x else " zwei" if len(x)==2 and n not in BALD else " vierer" if len(x)==4 else " fuenfer" if len(x) in (5,8) else ""}">'+H(KAT[n],"h3","kat")+''.join(karte(next(g for g in G if g['id']==i),n) for i in x)+(f'<div class="tier frei"><div class="fach">{H(BALD[n][0],"span")}<span class="hand">COMING SOON</span></div><span class="leder"><b>{BALD[n][1]}</b> {BALD[n][2]}</span></div>' if n in BALD else '')+'</div>' for n,x in enumerate(GRUPPEN))
    return f'''<section class="herde" id="herd"><div class="leder schild">{H('THE HERD')}<p>Every plugin has its own page with a manual and the download.</p></div>
<div class="weide">{herde}</div></section>
<section class="einbau" id="install"><div class="platte schraub">{H('IN THE BARN IN THREE STEPS')}
<ol><li><b>Download and open the installer</b><p>Google Drive says it cannot scan the file, as it does with every installer. Click “Download anyway”. The installer puts the plugin in the right place.</p></li>
<li><b>If your computer blocks it</b><p>The plugins have no paid certificate, so you get a warning the first time. On the Mac go to System Settings, Privacy &amp; Security, scroll down and click “Open Anyway”. On Windows click “More info”, then “Run anyway”. If the browser hesitates, choose “Keep”.</p></li>
<li><b>Find them in your program</b><p>In Ableton: Settings, Plug-Ins, Rescan. In Logic Pro and GarageBand look under Audio Units, COPYCOW. The names start with CC, for example CC PITCH-FORK. OCHS and MILK-BAR need no installer, just drag the file onto a MIDI track. COW-BOY comes with a small setup file, COW-TION goes last on the master.</p></li></ol></div></section>
<section class="fragen" id="questions"><div class="schirm"><h2 class="pixel">Questions from the barn</h2>
<details open><summary>What do they cost?</summary><p>Nothing. All plugins are free downloads, no sign-up. Donations welcome. <a data-spende hidden rel="noopener" target="_blank">Buy the cow some hay on Ko-fi</a></p></details>
<details><summary>Do the real plugins sound like the online demos?</summary><p>They sound better. The plugin pages have an online demo that your browser plays live. It shows the idea with a handful of knobs. The real plugins have many more controls and their own sound engines.</p></details>
<details><summary>Is there a Windows version?</summary><p>They are coming one by one, as VST3 for 64-bit Windows 10 and 11. If a plugin has a Windows version, its page shows a second link under the download button. “Beta” means it has not been tested on many computers yet. OCHS, MILK-BAR, COW-BOY and COW-TION run inside Ableton Live with Max for Live.</p></details>
<details><summary>What is MILK-SHAKE?</summary><p>A drawer with eight modulators that turn the knobs for you. In most of the real plugins you open it with the small MOD switch at the bottom right. Click MAP, then click a knob, and it moves. For every other knob in Ableton Live there is <a href="milk-bar.html">MILK-BAR</a>.</p></details>
<details><summary>What are LOOKS 1, 2 and 3?</summary><p>Every device comes in metal, wood and cowhide. It does not change the sound. Press the small buttons at the bottom of the device and the whole page changes clothes too.</p></details>
<details><summary>A plugin shows up twice in Ableton. Why?</summary><p>There is still an old version with an earlier name in your plug-in folder. Delete the old file, rescan, done.</p></details></div></section>
'''
# Die Zeilen der Download-Liste baut seite.js aus den Karten der Herde und downloads.js, hier ist nie etwas nachzutragen
LISTE='''<section class="liste" id="downloads" hidden><div class="platte schraub">@H@<p>Everything in one place, for when you already know what you want.</p>
<table><thead class="hand"><tr><th scope="col">NAME</th><th scope="col">WHAT IT IS</th><th scope="col">VERSION</th><th scope="col">MAC</th><th scope="col">WINDOWS</th></tr></thead><tbody id="d-liste"></tbody></table></div></section>
'''.replace('@H@',H('ALL DOWNLOADS'))
def startseite():
    # Nur zum Aussuchen: Schild und Herde. Karten und Zahl haelt homepage.py (uebersicht) aktuell
    return kopf('COPYCOW plugins: free-range effects and instruments for Mac','Free plugins by COPYCOW, built like home-made effect boxes. Try online demos right in your browser.','index.html')+f'''
<section class="herde landing" id="herd"><div class="leder schild">{H('FREE-RANGE PLUGINS','h1')}<p class="hand">TWENTY-TWO BOXES FOR YOUR MUSIC AND ALL OF THEM FREE</p></div>
<div class="spiel"><div id="spiel" class="stand"></div>
<div class="platte spielfuss"><p><b id="s-name"></b><span id="s-art"></span></p><button type="button" class="hand" id="s-neu">NEXT BOX</button><a id="s-mehr" href="#herd">Manual and download</a></div></div>
<div class="platte intro"><p>COPYCOW is a record label with a cow problem. They stood around the studio, chewed on the cables and had opinions about every kick drum. So we gave them something to do.</p>
<p>Now they stretch, chop, shake and digest your sound, and some of them even sing. No subscription, no account, no bull. They work for hay.</p>
<div class="probe"><p><b>Pick a box and play it right here in your browser.</b> The online demos are smaller than the real plugins, but they moo just as loud.<br>Or put several in one barn at the <a href="jam.html">barn jam</a>, all in time.</p><a class="laden" id="probe" href="hay-wire.html"><span class="taster" aria-hidden="true"></span><span class="lt"><b>Play one now</b><small>Surprise me, no download</small></span></a></div></div>
'''+unterteil().split('</div>\n',1)[1].replace('<section class="einbau"',LISTE+'<section class="einbau"',1)+FUSS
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
<aside class="platte wahl">{H(g['name'],'h1','klein')}<p class="art">{g['art'] if id in ('ochs','milk-bar','cow-boy','cow-tion') else g['art']+' for Mac'}, {form}</p><p>{e(g['lang'])}</p>{mehr}{KNOPF.format(id=id)}<p class="links"><a href="#manual">Read the manual</a><a href="#manual" data-geschichte>Change history</a></p></aside></div></section>'''
    return kopf(f'{g["name"]} by COPYCOW',g['kurz'],id)+oben+klappe(manual(id),g['name'],True)+f'''
'''+unterteil(id)+FUSS
def recht(t,body): return kopf(t.title()+' | COPYCOW',t.title(),'')+f'<section class="anleitung"><div class="platte schraub recht">{H(t)}{body}</div></section>'+FUSS
def w(p,s): open(Z+'/'+p,'w').write(s)
# ---------- Jam: mehrere Demos im selben Takt ----------
def jamseite():
    k=kopf('Barn jam: play several COPYCOW boxes at once','Put your favourite COPYCOW boxes in one barn and play them together in your browser. All in time, no download.','')
    herden=''.join(f'<button type="button" class="jk hand" data-herde="{i}">{n}</button>' for i,n in (('techno','TECHNO'),('house','HOUSE'),('dub','DUB'),('ambient','AMBIENT'),('zufall','SURPRISE ME')))
    return k+f'''<section class="jam"><div class="leder schild">{H('BARN JAM','h1')}<p class="hand">EVERYBODY MOOS ON THE ONE</p></div>
<div class="platte intro"><p>Each row is a chain. The sequencer plays the instrument, the effects bend it. Pick your boxes, press PLAY, and everything stays in time.</p><p>These are the small online demos. The real plugins can do a lot more.</p><p id="j-name" hidden></p>
<div class="herden"><span>Start with a herd:</span>{herden}</div><div class="tonart"><label for="j-ton">Everybody plays in</label><select id="j-ton"><option value="0">A minor</option><option value="1">B flat minor</option><option value="2">B minor</option><option value="3">C minor</option><option value="4">C sharp minor</option><option value="5">D minor</option><option value="6">E flat minor</option><option value="-5">E minor</option><option value="-4">F minor</option><option value="-3">F sharp minor</option><option value="-2">G minor</option><option value="-1">G sharp minor</option><option value="x">Free, anything goes</option></select></div></div>
<div id="stall"></div>
<section class="platte" id="j-ablauf"><h2 class="hand">TURN IT INTO A SONG</h2><p>One field is four bars. Click to let a row play or rest, click a number to jump there.</p>
<div class="akn"><button type="button" class="jk hand" id="j-song" aria-pressed="false">PLAY AS SONG</button><button type="button" class="jk hand" id="j-vor">WRITE ONE FOR ME</button><button type="button" class="jk hand kl" id="j-kurz" aria-label="Shorter">-</button><output id="j-dauer"></output><button type="button" class="jk hand kl" id="j-lang" aria-label="Longer">+</button></div>
<div class="rw"><div id="j-raster" role="group" aria-label="Song"></div></div>
<div class="akn" style="margin:16px 0 8px"><button type="button" class="jk hand" id="j-mp3">SAVE AS MP3</button><a class="jk hand" id="j-mlink" hidden>DOWNLOAD AGAIN</a><button type="button" class="jk hand" id="j-msend" hidden>SEND THE MP3</button></div>
<p id="j-mstand" role="status"></p><p class="klein">The song plays once while it is recorded, all on your own computer. MP3 by <a href="https://lame.sourceforge.io/">LAME</a>.</p></section>
<div class="platte pult" role="group" aria-label="Jam controls"><div id="j-mini" role="group" aria-label="Overview"></div><button type="button" class="jplay hand" id="j-play"><i aria-hidden="true"></i><b id="j-wort">PLAY</b></button>
<label class="jtempo hand"><span>TEMPO</span><input type="range" id="j-tempo" min="60" max="180" value="122"><output id="j-bpm" for="j-tempo">122 BPM</output></label>
<div class="jpf"><button type="button" id="j-undo" aria-label="Undo" title="Undo" disabled><svg viewBox="0 0 32 32" aria-hidden="true"><path d="M12 6 5 13l7 7M5 13h14a7 7 0 0 1 0 14h-5"/></svg></button><button type="button" id="j-redo" aria-label="Redo" title="Redo" disabled><svg viewBox="0 0 32 32" aria-hidden="true"><path d="m20 6 7 7-7 7M27 13H13a7 7 0 0 0 0 14h5"/></svg></button></div>
<button type="button" class="jk hand" id="j-rein">ADD A ROW</button><button type="button" class="jk hand" id="j-zufall">RANDOM ALL</button><button type="button" class="jk hand" id="j-link">SHARE</button></div>
<dialog class="platte" id="j-wahl" aria-label="Choose boxes"><div class="wkopf hand"><span id="j-titel">WHO JOINS THE JAM?</span><button type="button" class="jk hand" id="j-fertig">CLOSE</button></div><div id="j-gruppen"></div></dialog>
<dialog class="platte" id="j-teil" aria-label="Save and share"><div class="wkopf hand"><span>SAVE AND SHARE</span><button type="button" class="jk hand" id="j-tzu">CLOSE</button></div><div class="teil"><label for="j-nfeld">Name of your jam</label><input type="text" id="j-nfeld" maxlength="40" autocomplete="off">
<div class="tknopf"><button type="button" class="jk hand" id="j-sende">SEND TO FRIENDS</button><button type="button" class="jk hand" id="j-kopier">COPY LINK</button><button type="button" class="jk hand" id="j-merk">SAVE HERE</button></div>
<p id="j-meldung" role="status"></p><p>The whole jam is inside the link. Your friends open it, press PLAY and can turn every knob. Your own version stays as it is.</p>
<h2 class="hand" id="j-lkopf" hidden>SAVED IN THIS BROWSER</h2><ul id="j-liste"></ul></div></dialog></section>'''+FUSS.replace('<script src="js/seite.js">','<script src="js/jam.js"></script><script src="js/seite.js">')
w('index.html',startseite()); w('jam.html',jamseite())
for i,g in enumerate(G): w(g['id']+'.html',geraeteseite(i))
ICH='<p>Tim Reichelt<br>Büssemstr. 2<br>45136 Essen<br>Germany</p><p>Email: <a href="mailto:tim@rei-chelt.de">tim@rei-chelt.de</a></p>'
w('imprint.html',recht('IMPRINT',ICH+'<p>COPYCOW is a small label from Essen. The plugins are free and come without any warranty.</p>'))
w('privacy.html',recht('PRIVACY',"""<p>No cookies, no tracking, no ads. The look you pick and the jams you save stay in your own browser and nowhere else. A shared jam is stored in the link itself, we never see it.</p>
<h3 class="hand">WHO GETS WHAT</h3>
<p><b>GitHub</b> (USA) hosts this site and sees your IP address when you visit. Without it, no page would load (Art. 6 (1) f GDPR). <a href="https://docs.github.com/en/site-policy/privacy-policies/github-general-privacy-statement" rel="noopener" target="_blank">GitHub privacy</a></p>
<p><b>The plugins</b> with an update light look on this site once a day for a new version, when you open their window. GitHub sees your IP address then, too. The plugins send nothing about you or your music. To switch it off, right-click the COPYCOW badge.</p>
<p><b>MOO-BIENT</b> asks for your location when you start it. If you allow it (Art. 6 (1) a GDPR), your browser sends your position, rounded to about a kilometre, to the weather service <b>Open-Meteo</b> (OpenMeteo GmbH, Switzerland), which sees your IP address as well. We never get it and do not store it. Say no and you set place and weather by hand, then nothing is sent. You can take your permission back any time in your browser settings. Movement and compass stay on your phone, your settings in your own browser. <a href="https://open-meteo.com/en/terms" rel="noopener" target="_blank">Open-Meteo privacy</a></p>
<p><b>Google Drive</b> holds the downloads and <b>Ko-fi</b> takes the donations. They only hear from you if you click. <a href="https://policies.google.com/privacy" rel="noopener" target="_blank">Google privacy</a></p>
<p><b>We</b> only have your email if you write to us. We use it to answer you and delete it when we are done.</p>
<h3 class="hand">YOUR RIGHTS</h3>
<p>You can ask to see, correct, copy, restrict or delete your data, or object to its use. Just write to us. You can also complain to a data protection authority. Ours is the LDI NRW.</p>
<h3 class="hand">WHO WE ARE</h3>"""+ICH))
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
for f in ('geraet.js','seite.js','jam.js','mp3.js','lame.min.js'): shutil.copy(f,Z+'/js/'+f)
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
