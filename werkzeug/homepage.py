#!/usr/bin/env python3
"""Bringt die Copycow-Homepage (Zweig gh-pages) auf den Stand eines neuen Installers.

  python3 werkzeug/homepage.py stand  SEITE               Versionen, die auf der Homepage stehen
  python3 werkzeug/homepage.py neu    SEITE graze 2.0.1   Version, Change History und Bilder uebernehmen

SEITE ist ein Klon des Zweigs gh-pages. Eintraege kommen aus <plugin>/CHANGELOG.md, wenn sie
### New, ### Changed oder ### Fixed haben (Englisch, siehe Design-Kit). Fehlt das Format, bricht
das Werkzeug ab, ohne etwas zu aendern. Dann erst den Eintrag in CHANGELOG.md uebersetzen.
Neue Plugins und Anleitungstexte kann es nicht, die brauchen Handarbeit. Braucht Pillow.
"""
import hashlib, html, os, re, sys
MON = 'Jan Feb Mar Apr May Jun Jul Aug Sep Oct Nov Dec'.split()
n = lambda v: tuple(int(x) for x in v.split('.'))

def zeile(v, tag, teile):
    m, d = tag.split('-')
    s = ''.join(f'<div class="w-{t.lower()}"><dt>{t}</dt><dd>' + ''.join(f'<p>{html.escape(x)}</p>' for x in teile[t]) + '</dd></div>' for t in ('New', 'Changed', 'Fixed') if teile.get(t))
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

def neu(seite, plugin, version):
    repo = os.path.dirname(os.path.dirname(os.path.abspath(__file__))); alt = stand(seite)
    if plugin not in alt: sys.exit(f'{plugin} gibt es auf der Homepage noch nicht. Neue Plugins brauchen eine eigene Seite.')
    if n(version) < n(alt[plugin]): sys.exit(f'{plugin}: auf der Homepage steht schon {alt[plugin]}')
    L = eintraege(f'{repo}/{plugin}/CHANGELOG.md'); dazu = [v for v in sorted(L, key=n, reverse=True) if n(alt[plugin]) < n(v) <= n(version)]
    if version != alt[plugin] and version not in L: sys.exit(f'{plugin} {version} steht nicht in CHANGELOG.md')
    for v in dazu:
        if not any(L[v][1].values()) or not L[v][0]: sys.exit(f'{plugin} {v}: Eintrag ohne New, Changed, Fixed oder ohne Datum. Erst in CHANGELOG.md auf Englisch umschreiben.')
    block = ''.join(zeile(v, *L[v]) for v in dazu); marke = f'<!--verlauf {plugin}-->'; seiten = [f'{seite}/{x}' for x in os.listdir(seite) if x.endswith('.html')]
    ziele = [f'{seite}/index.html', f'{seite}/{plugin}.html']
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
    frisch(seite)
    print(f'{plugin}: {alt[plugin]} -> {version}, neue Eintraege: {", ".join(dazu) or "keine"}')

if __name__ == '__main__':
    if len(sys.argv) == 3 and sys.argv[1] == 'stand': print('\n'.join(f'{k} {v}' for k, v in stand(sys.argv[2]).items()))
    elif len(sys.argv) == 5 and sys.argv[1] == 'neu': neu(*sys.argv[2:])
    else: sys.exit(__doc__)
