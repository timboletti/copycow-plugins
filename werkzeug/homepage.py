#!/usr/bin/env python3
"""Bringt die Copycow-Homepage (Zweig gh-pages) auf den Stand eines neuen Installers.

  python3 werkzeug/homepage.py stand  SEITE               Versionen, die auf der Homepage stehen
  python3 werkzeug/homepage.py neu    SEITE graze 2.0.1   Version, Change History und Bilder uebernehmen
  python3 werkzeug/homepage.py lampe  SEITE               nur updates.json neu schreiben

SEITE ist ein Klon des Zweigs gh-pages. Eintraege kommen aus <plugin>/CHANGELOG.md, wenn sie
### New, ### Changed oder ### Fixed haben (Englisch, siehe Design-Kit). Fehlt das Format, bricht
das Werkzeug ab, ohne etwas zu aendern. Dann erst den Eintrag in CHANGELOG.md uebersetzen.
updates.json ist die Datei, in der die Update-Lampe der Plugins nachschaut. Sie entsteht bei `neu` mit und
meldet genau das, was auf der Homepage steht. Darum erst den Installer ins Drive legen, dann `neu`.
Neue Plugins und Anleitungstexte kann es nicht, die brauchen Handarbeit. Braucht Pillow.
"""
import hashlib, html, os, re, sys
MON = 'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split()
n = lambda v: tuple(int(x) for x in v.split('.'))

def ohne_zahl(t):
    # Tim, 28.12.: keine Preset-Anzahl auf der Homepage, damit es offen bleibt
    t = re.sub(r'\b\d+ (new )?presets( in \d+ (categories|groups))?(, the \d+ existing ones unchanged)?', lambda m: f'many {m[1] or ""}presets', t)
    return t[:1].upper() + t[1:]

def zeile(v, tag, teile):
    m, d = tag.split('-')
    s = ''.join(f'<div class="w-{t.lower()}"><dt>{t}</dt><dd>' + ''.join(f'<p>{html.escape(ohne_zahl(x))}</p>' for x in teile[t]) + '</dd></div>' for t in ('New', 'Changed', 'Fixed') if teile.get(t))
    return f'<li><div class="nr"><b>{v}</b><span>{int(d)} {MON[int(m) - 1]}</span></div><dl>{s}</dl></li>'

def eintraege(datei):
    o = {}
    for b in re.split(r'^## ', open(datei, encoding='utf8').read(), flags=re.M)[1:]:
        m = re.match(r'(\d+\.\d+\.\d+)', b)
        if not m: continue
        a, c = re.search(r'\((\d+)-(\d+)-(\d+)\)', b[:40]), re.search(r'\((\d+)\.(\d+)\.(\d+)\)', b[:40])
        tag = f'{a[2]}-{a[3]}' if a else f'{c[2]}-{c[1]}' if c else None
        z = {t: [' '.join(x.split()) for x in re.split(r'^- ', y, flags=re.M)[1:]] for t, y in re.findall(r'^### (New|Changed|Fixed)\s*\n(.*?)(?=^### |\Z)', b, re.M | re.S)}
        o[m[1]] = (tag, z)
    return o

def lies(p): return open(p, encoding='utf8').read()
def schreib(p, s): open(p, 'w', encoding='utf8').write(s)
def stand(seite): return dict(re.findall(r"'([a-z-]+)': \{ version: '([\d.]*)'", lies(seite + '/js/downloads.js')))

def frisch(seite):
    """Haengt an CSS und JS eine Pruefsumme, damit Browser nach einer Aenderung nichts Altes zeigen"""
    def q(m):
        return m[1] + '?v=' + hashlib.sha256(open(f'{seite}/{m[1]}', 'rb').read()).hexdigest()[:8] + '"'
    for x in os.listdir(seite):
        if x.endswith('.html'):
            s = lies(f'{seite}/{x}'); t = re.sub(r'(?<=")((?:css|js)/[\w.-]+\.(?:css|js))(?:\?v=\w+)?"', q, s)
            if t != s: schreib(f'{seite}/{x}', t)

ZAHL = 'ZERO ONE TWO THREE FOUR FIVE SIX SEVEN EIGHT NINE TEN ELEVEN TWELVE THIRTEEN FOURTEEN FIFTEEN SIXTEEN SEVENTEEN EIGHTEEN NINETEEN'.split()
def zahlwort(x):
    z = 'TWENTY THIRTY FORTY FIFTY SIXTY SEVENTY EIGHTY NINETY'.split()
    return ZAHL[x] if x < 20 else z[x // 10 - 2] + ('-' + ZAHL[x % 10] if x % 10 else '')

def uebersicht(seite):
    """Die Startseite zeigt nur die Karten der Herde. Sie entstehen hier aus einer Plugin-Seite, index.html also nie von Hand aendern"""
    muster = r'<div class="weide">.*?</div></section>'
    w = re.search(muster, lies(f'{seite}/ochs.html'), re.S)[0].replace('class="tier hier"', 'class="tier"').replace(' aria-current="page"', '')
    z = zahlwort(len(set(re.findall(r'<a class="tier" href="([\w-]+)\.html"', w)))); s = lies(f'{seite}/index.html')
    t = re.sub(r'[A-Z]+(-[A-Z]+)? BOXES FOR', z + ' BOXES FOR', re.sub(muster, lambda m: w, s, count=1, flags=re.S))
    if t != s: schreib(f'{seite}/index.html', t)
    for x in os.listdir(seite):                                               # aeltere Zweige bringen die Tafel noch mit Schrauben mit
        if x.endswith('.html') and 'platte wahl schraub' in lies(f'{seite}/{x}'): schreib(f'{seite}/{x}', lies(f'{seite}/{x}').replace('platte wahl schraub', 'platte wahl'))

def lampe(seite):
    """Versionen und Neuerungen von der Homepage nach updates.json, fuer die Update-Lampe in den Plugins"""
    import json
    o = {}
    for p, v in stand(seite).items():
        if p in ('ochs', 'milk-bar', 'cow-boy', 'cow-tion') or not v: continue                       # Max-Devices haben keine Lampe
        s = lies(f'{seite}/{p}.html'); s = s[s.index(f'<!--verlauf {p}-->'):].split('</ol>')[0]; L = []
        for x, teile in re.findall(r'<li><div class="nr"><b>([\d.]+)</b>.*?<dl>(.*?)</dl></li>', s, re.S):
            e = {'version': x}
            for t, y in re.findall(r'<dt>(New|Changed|Fixed)</dt><dd>(.*?)</dd>', teile, re.S): e[t.lower()] = [html.unescape(z) for z in re.findall(r'<p>(.*?)</p>', y, re.S)]
            L.append(e)
        if not L or L[0]['version'] != v: print(f'Hinweis: {p} {v} hat keinen Eintrag in der Change History, die Lampe zeigt dafuer keinen Text')
        o[p] = {'version': v, 'changes': L[:12]}
    schreib(f'{seite}/updates.json', json.dumps({'format': 1, 'plugins': o}, ensure_ascii=False, indent=1) + '\n')
    return len(o)

def neu(seite, plugin, version):
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); alt = stand(seite)
    if plugin not in alt: sys.exit(f'{plugin} gibt es auf der Homepage noch nicht. Neue Plugins brauchen eine eigene Seite.')
    if n(version) < n(alt[plugin]): sys.exit(f'{plugin}: auf der Homepage steht schon {alt[plugin]}')
    L = eintraege(f'{repo}/{plugin}/CHANGELOG.md'); dazu = [v for v in sorted(L, key=n, reverse=True) if n(alt[plugin]) < n(v) <= n(version)]
    dazu = [v for v in dazu if f'<div class="nr"><b>{v}<' not in lies(f'{seite}/{plugin}.html')]          # steht schon da, wenn ein Zweig sie mitgebracht hat
    if version != alt[plugin] and version not in L: sys.exit(f'{plugin} {version} steht nicht in CHANGELOG.md')
    for v in dazu:
        if not any(L[v][1].values()) or not L[v][0]: sys.exit(f'{plugin} {v}: Eintrag ohne New, Changed, Fixed oder ohne Datum. Erst in CHANGELOG.md auf Englisch umschreiben.')
    block = ''.join(zeile(v, *L[v]) for v in dazu); marke = f'<!--verlauf {plugin}-->'; seiten = [f'{seite}/{x}' for x in os.listdir(seite) if x.endswith('.html')]
    ziele = [f'{seite}/{plugin}.html']
    for p in ziele:
        if lies(p).count(marke) != 1: sys.exit(f'Marke fehlt in {p}')
    for p in ziele: schreib(p, lies(p).replace(marke, marke + block))
    p = seite + '/js/downloads.js'; schreib(p, re.sub(rf"('{plugin}': {{ version: ')[\d.]*", rf'\g<1>{version}', lies(p)))
    from PIL import Image
    for q, k in (('metall', ''), ('holz', '-holz'), ('fell', '-fell'), ('milkshake', '-shake'), ('totally_gone', '-gone'), ('grid', '-grid')):
        a, b = f'{repo}/{plugin}/docs/screenshots/{q}.png', f'img/echt/{plugin}{k}.webp'
        if not (os.path.exists(a) and os.path.exists(f'{seite}/{b}')): continue
        im = Image.open(a).convert('RGB')
        if im.width > 1920: im = im.resize((1920, round(im.height * 1920 / im.width)), Image.LANCZOS)
        im.save(f'{seite}/{b}', quality=84, method=5)
        for h in seiten:
            s = lies(h); t = re.sub(rf'(src="{re.escape(b)}" alt="[^"]*") width="\d+" height="\d+"', rf'\1 width="{im.width}" height="{im.height}"', s)
            if t != s: schreib(h, t)
    uebersicht(seite); frisch(seite); lampe(seite)
    print(f'{plugin}: {alt[plugin]} -> {version}, neue Eintraege: {", ".join(dazu) or "keine"}')

if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'stand': print('\n'.join(f'{k} {v}' for k, v in stand(sys.argv[2]).items()))
    elif len(sys.argv) == 5 and sys.argv[1] == 'neu': neu(*sys.argv[2:])
    elif len(sys.argv) == 3 and sys.argv[1] == 'lampe': print(f'updates.json: {lampe(sys.argv[2])} Plugins')
    else: sys.exit(__doc__)
