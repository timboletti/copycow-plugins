#!/usr/bin/env python3
"""Haelt Google Drive, Homepage, Change History und GitHub-Releases auf demselben Stand. Baut nichts.

  python3 werkzeug/abgleich.py pruefen              Changelogs und Versionsnummern im Quellcode, ohne Internet
  python3 werkzeug/abgleich.py lauf SEITE           was im Drive liegt, auf die Homepage bringen (SEITE = Klon von gh-pages)
  python3 werkzeug/abgleich.py releases SEITE       fehlende Releases aus dem Drive anlegen (braucht gh)

Massgeblich ist der Installer im Drive: Erst wenn er dort liegt, nennt die Homepage die neue Version,
sonst meldet die Update-Lampe etwas, das man noch nicht laden kann.
Texte: Zweige `homepage-*` (von gh-pages abgezweigt) werden uebernommen, sobald alle Versionen darin im Drive liegen.
"""
import glob, os, re, shutil, struct, subprocess, sys, tempfile, time, urllib.request, zlib
import xml.etree.ElementTree as ET
sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import homepage as HP
REPO = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GERAETE = {'ochs': 'COPYCOW OCHS.amxd', 'milk-bar': 'CC MILK-BAR.amxd'}   # Max-Devices, liegen fertig im Projekt
EIGEN = {'cow-boy': 'CC COW-BOY.zip', 'cow-tion': 'CC COW-TION.zip'}   # Paket liegt im Projekt und direkt auf der Homepage (download/), nicht im Drive (Tim, 31.12.2026)
n = HP.n
warnungen = []
def warne(t): warnungen.append(t); print('ACHTUNG ', t)

def plugins(): return sorted(os.path.basename(os.path.dirname(p)) for p in glob.glob(f'{REPO}/*/CHANGELOG.md'))

def quelle(p):
    """Versionsnummer im Quellcode"""
    for d, m in ((f'{p}/VERSION', r'(\d+\.\d+\.\d+)'), (f'{p}/src/version.h', r'"(\d+\.\d+\.\d+)"'), (f'{p}/CMakeLists.txt', r'(?i)project\s*\([^)]*VERSION\s+(\d+\.\d+\.\d+)')):
        if os.path.exists(f'{REPO}/{d}'):
            x = re.search(m, HP.lies(f'{REPO}/{d}'))
            if x: return x[1]

def fehler(p):
    """Was an Version und Changelog eines Plugins nicht stimmt, sonst None"""
    v = quelle(p); L = HP.eintraege(f'{REPO}/{p}/CHANGELOG.md')
    if not v: return f'{p}: keine Versionsnummer im Quellcode gefunden'
    if v not in L: return f'{p} {v}: fehlt in CHANGELOG.md'
    if max(L, key=n) != v: return f'{p}: Quellcode ist {v}, CHANGELOG.md nennt schon {max(L, key=n)}'
    if not L[v][0]: return f'{p} {v}: Datum fehlt in CHANGELOG.md'
    if not any(L[v][1].values()): return f'{p} {v}: Eintrag braucht ### New, ### Changed oder ### Fixed, auf Englisch'

def offen():
    """{plugin: [Regeln]} aus OFFEN.md: neue Regeln, die beim naechsten Update mit hinein sollen"""
    d = f'{REPO}/OFFEN.md'; o = {}
    if os.path.exists(d):
        for t, l in re.findall(r'^## (.+?)\n.*?^Offen:([^\n]*)', HP.lies(d), re.M | re.S):
            for p in re.findall(r'[a-z][a-z-]+', l): o.setdefault(p, []).append(t)
    return o

def stueck(kennung, a, laenge):
    """(Bytes ab a, Groesse der ganzen Datei). Holt nur dieses Stueck: Wer staendig alles laedt, den sperrt Google Drive aus (29.12.2026)"""
    for i in range(3):
        try:
            q = urllib.request.Request(f'https://drive.usercontent.google.com/download?id={kennung}&export=download&confirm=t', headers={'Range': f'bytes={a}-{a + laenge - 1}'})
            with urllib.request.urlopen(q, timeout=60) as r:
                if 'text/html' in (r.headers.get('Content-Type') or ''):
                    t = re.search(r'<title>(.*?)</title>', r.read(20000).decode('utf8', 'replace'), re.S)
                    raise ValueError('Google zeigt statt der Datei: ' + (t[1].strip() if t else 'eine Webseite'))
                g = re.search(r'/(\d+)$', r.headers.get('Content-Range') or '')
                if r.status == 206: return r.read(laenge), int(g[1]) if g else 0
                x = b''
                while len(x) < a + laenge:
                    y = r.read(min(1 << 16, a + laenge - len(x)))
                    if not y: break
                    x += y
                return x[a:], int(r.headers.get('Content-Length') or 0)
        except OSError as e:
            letzter = e; time.sleep(5 * (i + 1))
    raise letzter

def pkg_version(kennung):
    b, _ = stueck(kennung, 0, 65536)
    if b[:4] != b'xar!': raise ValueError('kein Installer')
    hs, = struct.unpack('>H', b[4:6]); c, = struct.unpack('>Q', b[8:16])
    if hs + c > len(b): b, _ = stueck(kennung, 0, hs + c)
    for f in ET.fromstring(zlib.decompress(b[hs:hs + c])).iter('file'):
        if f.findtext('name') == 'PackageInfo':
            d = f.find('data'); o = hs + c + int(d.findtext('offset')); l = int(d.findtext('length'))
            x = b[o:o + l] if o + l <= len(b) else stueck(kennung, o, l)[0]
            if len(x) < l: raise ValueError('unvollstaendig')
            return ET.fromstring(zlib.decompress(x) if 'gzip' in d.find('encoding').get('style') else x).get('version')
    raise ValueError('ohne Versionsnummer')

def links(seite): return {k: i for k, i in re.findall(r"'([a-z-]+)': \{[^}]*?[?&]id=([\w-]+)'", HP.lies(f'{seite}/js/downloads.js'))}

def hole(kennung):
    for i in range(3):
        try:
            with urllib.request.urlopen(f'https://drive.usercontent.google.com/download?id={kennung}&export=download&confirm=t', timeout=120) as r: return r.read()
        except OSError as e:
            letzter = e; time.sleep(5 * (i + 1))
    raise letzter

_drive = {}
def drive(seite):
    """{plugin: (version, Kennung im Drive)} fuer alles, was die Homepage verlinkt"""
    if not _drive:
        for p in EIGEN:
            if p in HP.stand(seite): _drive[p] = (quelle(p), None)
        for p, i in links(seite).items():
            try:
                if p in GERAETE:
                    if stueck(i, 0, 16)[1] == os.path.getsize(f'{REPO}/{p}/{GERAETE[p]}'): _drive[p] = (quelle(p), i)
                    else: warne(f'{p}: das Device im Drive ist nicht das aus dem Projekt ({quelle(p)})')
                else: _drive[p] = (pkg_version(i), i)
            except Exception as e: warne(f'{p}: Datei im Drive nicht lesbar ({e})')
    return _drive

def git(seite, *a, ok=False):
    r = subprocess.run(['git', '-C', seite, *a], capture_output=True, text=True)
    if r.returncode and not ok: sys.exit(f'git {" ".join(a)}: {r.stderr}')
    return r

def fein(seite, f, neuer):
    """Seiten bestehen aus sehr langen Zeilen: je Tag eine Zeile daraus machen und noch einmal zusammenfuehren. None = echter Konflikt"""
    x = {}
    for i in '123':
        r = subprocess.run(['git', '-C', seite, 'show', f':{i}:{f}'], capture_output=True)
        if r.returncode: return None
        x[i] = r.stdout.decode('utf8')
    W = [re.search(WEIDE, x[i], re.S) for i in '123']; w = None
    if all(W):                                                                # die Karten vorweg, sie sind der haeufigste Streitpunkt
        w = herde(*(m[0] for m in W), neuer)
        if w: x = {i: re.sub(WEIDE, lambda m: w, x[i], count=1, flags=re.S) for i in '123'}
    with tempfile.TemporaryDirectory() as T:
        for i in '123':
            HP.schreib(f'{T}/{i}', re.sub(r'\?v=\w+', '', x[i]).replace('\n', '\n\x02\n').replace('><', '>\x01\n<'))
        r = subprocess.run(['git', 'merge-file', '-p', f'{T}/2', f'{T}/1', f'{T}/3'], capture_output=True)
        # beide Seiten haben an derselben Stelle etwas ergaenzt: steckt eins im andern, gilt das laengere
        t = re.sub(r'^<{7}[^\n]*\n(.*?)^={7}\n(.*?)^>{7}[^\n]*\n', lambda m: m[1] if m[2] in m[1] else m[2] if m[1] in m[2] else m[0], r.stdout.decode('utf8'), flags=re.M | re.S)
        if '<<<<<<<' in t:                                                    # Plugin-Seite: ganz von dem, der die neuere Version hat
            return x['3' if neuer(f[:-5]) > 0 else '2'] if w and os.path.exists(f'{REPO}/{f[:-5]}/CHANGELOG.md') else None
        return t.replace('\x01\n', '').replace('\n\x02\n', '\n')

KARTE = r'<a class="tier(?: hier)?" href="([\w-]+)\.html".*?</a>'
WEIDE = r'<div class="weide">.*?</div></section>'
def je_stueck(basis, hier, dort_, neuer):
    """Fuehrt Listen aus (Schluessel, Text) je Plugin zusammen: die neuere Version gewinnt (neuer(p) > 0 dort, < 0 hier),
    bei gleicher Version das Geaenderte. Neues kommt hinter seinen Vorgaenger"""
    B, D = dict(basis), dict(dort_); o = []
    for k, x in hier:
        y = D.get(k, x)
        o.append((k, y if neuer(k) > 0 or (neuer(k) == 0 and x == B.get(k)) else x))
    for i, (k, x) in enumerate(dort_):
        if k in dict(o) or k in B: continue
        v = [j for j, (q, _) in enumerate(o) if i and q == dort_[i - 1][0]]
        o.insert(v[0] + 1 if v else len(o), (k, x))
    return o

def herde(basis, hier, dort_, neuer):
    """Karten der Herde, je Kategorie"""
    teile = [re.split(r'(?=<div class="platte schraub gruppe)', x) for x in (basis, hier, dort_)]
    if len({len(t) for t in teile}) > 1:                                      # Kategorien umgebaut: Aufteilung von hier, nur die Karten abgleichen
        L = []
        for x in (basis, hier, dort_):
            z = {}; L.append([])
            for m in re.finditer(KARTE, x, re.S): z[m[1]] = z.get(m[1], 0) + 1; L[-1].append((f'{m[1]}#{z[m[1]]}', m[0]))
        K = je_stueck(*L, lambda k: neuer(k.split('#')[0])); da = dict(L[1]); o = hier; vor = None
        for k, x in K:
            if k in da: o = o.replace(da[k], x, 1)
            elif vor: o = o.replace(vor, vor + x, 1)
            else: return None
            vor = x
        return o
    o = []
    for b, h, d in zip(*teile):
        L = [[(m[1], m[0]) for m in re.finditer(KARTE, x, re.S)] for x in (b, h, d)]
        if not L[1]: o.append(h); continue
        i = h.index(L[1][0][1]); j = h.rindex(L[1][-1][1]) + len(L[1][-1][1]); K = je_stueck(*L, neuer)
        kopf = d[:d.index(L[2][0][1])] if len(L[2]) == len(K) else h[:i]        # der Kopf traegt die Spaltenzahl
        o.append(kopf + ''.join(x for _, x in K) + h[j:])
    return ''.join(o)

KN = r"var KN = \{ (.*?) \};"
def taster(x, neuer):
    """Die Zeile KN in seite.js (wo die LOOKS-Taster auf den Bildern sitzen), je Plugin zusammengefuehrt"""
    L = [re.findall(r"'([a-z-]+)': (\[\[.*?\], [\d.]+\])", re.search(KN, y)[1]) for y in x]
    return 'var KN = { ' + ', '.join(f"'{k}': {y}" for k, y in je_stueck(*L, neuer)) + ' };'

def einig(seite):
    """Loest Scheinkonflikte. Je Plugin gewinnt die neuere Version, die Pruefsummen ?v= und updates.json entstehen ohnehin neu"""
    v = [dict(re.findall(r"'([a-z-]+)': \{ version: '([\d.]+)'", git(seite, 'show', f'{x}:js/downloads.js').stdout)) for x in ('HEAD', 'MERGE_HEAD')]
    dort = lambda p: (n(v[1].get(p, '0')) > n(v[0].get(p, '0'))) - (n(v[1].get(p, '0')) < n(v[0].get(p, '0')))   # 1: im Zweig neuer, -1: hier neuer
    for f in git(seite, 'diff', '--name-only', '--diff-filter=U').stdout.split('\n')[:-1]:
        b = re.match(r'img/echt/(.+?)(-holz|-fell|-shake|-gone|-grid)?\.webp$', f)
        if f in ('updates.json', 'index.html'): git(seite, 'checkout', '--ours', f)   # beide entstehen neu
        elif b and b[1] in v[0]: git(seite, 'checkout', '--theirs' if dort(b[1]) > 0 else '--ours', f)
        elif f == 'js/downloads.js':
            x = [git(seite, 'show', f':{i}:{f}').stdout for i in '123']
            L = [re.findall(r"^  '([a-z-]+)': (\{.*?\}),?$", y, re.M) for y in x]
            a, e = x[1].index("  '" + L[1][0][0]), x[1].rindex(L[1][-1][1]) + len(L[1][-1][1])
            HP.schreib(f'{seite}/{f}', x[1][:a] + ',\n'.join(f"  '{k}': {y}" for k, y in je_stueck(*L, dort)) + x[1][e:])
        elif f == 'js/seite.js':
            x = [git(seite, 'show', f':{i}:{f}').stdout for i in '123']; k = taster(x, dort)
            with tempfile.TemporaryDirectory() as T:
                for i, y in zip('123', x): HP.schreib(f'{T}/{i}', re.sub(KN, lambda m: k, y, count=1))
                m = subprocess.run(['git', 'merge-file', '-p', f'{T}/2', f'{T}/1', f'{T}/3'], capture_output=True)
            if m.returncode: return False
            HP.schreib(f'{seite}/{f}', m.stdout.decode('utf8'))
        elif f.endswith('.html'):
            t = fein(seite, f, dort)
            if t is None: return False
            HP.schreib(f'{seite}/{f}', t)
        else: return False
        git(seite, 'add', f)
    # Auch ohne Konflikt darf ein aelterer Zweig nichts Neueres zuruecksetzen: Liste, Karten, Seite und Bilder nachpruefen
    basis = git(seite, 'merge-base', 'HEAD', 'MERGE_HEAD').stdout.split()[0]
    alt = lambda f: [git(seite, 'show', f'{x}:{f}', ok=True).stdout for x in (basis, 'HEAD', 'MERGE_HEAD')]
    x = alt('js/downloads.js'); L = [re.findall(r"^  '([a-z-]+)': (\{.*?\}),?$", y, re.M) for y in x]
    a, e = x[1].index("  '" + L[1][0][0]), x[1].rindex(L[1][-1][1]) + len(L[1][-1][1])
    HP.schreib(f'{seite}/js/downloads.js', x[1][:a] + ',\n'.join(f"  '{k}': {y}" for k, y in je_stueck(*L, dort)) + x[1][e:])
    k = taster(alt('js/seite.js'), dort); HP.schreib(f'{seite}/js/seite.js', re.sub(KN, lambda m: k, HP.lies(f'{seite}/js/seite.js'), count=1))
    for p in v[0]:
        if dort(p) < 0: git(seite, 'checkout', 'HEAD', '--', f'{p}.html', *git(seite, 'ls-files', f'img/echt/{p}.webp', f'img/echt/{p}-*.webp').stdout.split())
    W = [re.search(WEIDE, y, re.S) for y in alt('ochs.html')]
    w = herde(*(m[0].replace('class="tier hier"', 'class="tier"').replace(' aria-current="page"', '') for m in W), dort) if all(W) else None
    if not w: return False
    for f in glob.glob(f'{seite}/*.html'):
        q = f'href="{os.path.basename(f)}"'; y = HP.lies(f)
        t = re.sub(WEIDE, lambda m: w.replace(f'class="tier" {q}', f'class="tier hier" {q} aria-current="page"'), y, count=1, flags=re.S)
        if t != y: HP.schreib(f, t)
    git(seite, 'add', '-A')
    return git(seite, 'commit', '--no-edit', ok=True).returncode == 0

def zweige(seite, D):
    """Uebernimmt fertige Zweige. Liefert Plugins, deren Zweig noch wartet: die springen erst mit ihm zusammen um"""
    S = HP.stand(seite); halt = set()
    for z in git(seite, 'for-each-ref', '--format=%(refname:short)', 'refs/remotes/origin/homepage-*').stdout.split():
        if git(seite, 'merge-base', '--is-ancestor', z, 'HEAD', ok=True).returncode == 0: continue
        s = git(seite, 'show', f'{z}:js/downloads.js', ok=True).stdout
        fehlt = [f'{p} {v}' for p, v in re.findall(r"'([a-z-]+)': \{ version: '([\d.]+)'", s) if p not in D or n(D[p][0]) < n(v)]
        if fehlt:
            warne(f'{z} wartet auf das Drive: {", ".join(fehlt)}')
            # hoechstens einen Tag warten, sonst bliebe die Homepage wegen eines vergessenen Zweigs stehen
            if time.time() - int(git(seite, 'log', '-1', '--format=%ct', z).stdout) < 86400:
                halt |= {p for p, v in re.findall(r"'([a-z-]+)': \{ version: '([\d.]+)'", s) if p in S and n(v) > n(S[p])}
            continue
        git(seite, 'merge', '--no-ff', '--no-commit', '-m', f'{z.split("/")[1]} uebernommen', z, ok=True)
        if not einig(seite):
            git(seite, 'merge', '--abort', ok=True); warne(f'{z} laesst sich nicht zusammenfuehren, bitte von Hand'); continue
        print(f'{z} uebernommen')
    return halt

def windows(seite):
    """Windows-Knopf auf der Homepage: die neueste Windows-Fassung, die nicht weiter ist als die Mac-Fassung dort. Baut windows.yml."""
    import json
    liste = {z.split()[0]: z.split()[1:] for z in open(f'{REPO}/windows/plugins.txt') if z.strip() and z[0] != '#'}
    W = f"repos/{os.environ.get('GH_REPO', 'timboletti/copycow-plugins')}"
    def api(*a):
        r = subprocess.run(['gh', 'api', *a], capture_output=True, text=True); return json.loads(r.stdout or '{}') if r.returncode == 0 else None
    da, L = {}, api(f'{W}/releases/tags/windows-test')
    if L is None: return
    for a in L['assets']:
        m = re.match(r'CC\.(.+?)\.(\d[\d.]*)\.Windows', a['name'])
        if m: da.setdefault(m[1].lower(), {})[m[2]] = a
    # Fehlt eine Version, etwa weil ein Push [skip ci] hatte: einmal nachbauen. War sie schon dran, muss ein Chat nachsehen
    fehlt = [p for p in liste if quelle(p) and quelle(p) not in da.get(p, {})]
    if fehlt and os.environ.get('GITHUB_ACTIONS'):
        dran = {j['name'] for r in (api(f'{W}/actions/workflows/windows.yml/runs?per_page=25') or {}).get('workflow_runs', []) for j in (api(f"{W}/actions/runs/{r['id']}/jobs") or {}).get('jobs', [])}
        for p in fehlt:
            if f'{p} {quelle(p)}' in dran: warne(f'{p} {quelle(p)}: Windows-Bau laeuft noch oder ist fehlgeschlagen, siehe Actions > Windows')
            else: subprocess.run(['gh', 'api', '-X', 'POST', f'{W}/actions/workflows/windows.yml/dispatches', '-f', 'ref=main', '-f', f'inputs[plugin]={p}']); print(f'Windows-Bau angestossen: {p}')
    d = f'{seite}/js/downloads.js'; s = HP.lies(d); S = HP.stand(seite)
    for p, w in liste.items():
        passt = sorted((v for v in da.get(p, {}) if n(v) <= n(S.get(p, '0'))), key=n)
        if not passt: continue
        v = passt[-1]; beta = '' if 'geprueft' in w else ', winbeta: 1'
        s = re.sub(rf"('{p}': \{{ version: '[^']*', datei: '[^']*')[^}}]*\}}", lambda m: f"{m[1]}, win: '{v}', windatei: '{da[p][v]['browser_download_url']}'{beta} }}", s)
        for alt in passt[:-2]: subprocess.run(['gh', 'api', '-X', 'DELETE', da[p][alt]['url'].split('github.com/')[1]], capture_output=True)   # die vorletzte bleibt liegen: scheitert danach das Hochladen der Seite, zeigt der alte Knopf sonst ins Leere
        if v != S[p]: warne(f'{p}: Windows ist noch bei {v}, Mac bei {S[p]}')
    HP.schreib(d, s)

def lauf(seite):
    D = drive(seite); halt = zweige(seite, D); S = HP.stand(seite)
    for p, f in EIGEN.items():
        if p in D: os.makedirs(f'{seite}/download', exist_ok=True); shutil.copy(f'{REPO}/{p}/{f}', f'{seite}/download/{f.replace(" ", "-")}')
    for p in plugins():
        f = fehler(p)
        if f: warne(f)
        if p not in S: warne(f'{p}: hat noch keine Seite auf der Homepage'); continue
        if p not in D: continue
        v = D[p][0]
        if n(v) > n(S[p]) and p in halt: warne(f'{p}: {v} liegt im Drive und kommt mit dem wartenden Zweig auf die Homepage')
        elif n(v) > n(S[p]):
            try: HP.neu(seite, p, v)
            except SystemExit as e: warne(str(e.code)); v = S[p]
        elif n(v) < n(S[p]): warne(f'{p}: Homepage nennt {S[p]}, im Drive liegt nur {v}')
        q = quelle(p)
        if q and n(q) > n(D[p][0]): warne(f'{p}: neu ist {q}, im Drive liegt noch {D[p][0]}')
    windows(seite)
    HP.uebersicht(seite); HP.frisch(seite); HP.lampe(seite)
    S = HP.stand(seite)
    z = ['| Plugin | Quellcode | Drive | Homepage |', '|---|---|---|---|'] + [f'| {p} | {quelle(p) or "?"} | {D[p][0] if p in D else "-"} | {S.get(p, "-")} |' for p in plugins()]
    t = '\n'.join(z) + '\n\n' + ('\n'.join('- ' + w for w in warnungen) if warnungen else 'Alles auf demselben Stand.') + '\n'
    print('\n' + t)
    if os.environ.get('GITHUB_STEP_SUMMARY'): open(os.environ['GITHUB_STEP_SUMMARY'], 'a').write(t)

def releases(seite):
    gh = lambda *a: subprocess.run(['gh', *a], capture_output=True, text=True)
    import random
    L = list(drive(seite).items()); random.shuffle(L)                         # jedes Mal ein anderes zuerst, damit keins hängen bleibt
    for p, (v, b) in L:
        name = GERAETE.get(p) or EIGEN.get(p, f'CC {p.upper()} {v} Installer.pkg'); tag = f'{p}-{v}'; titel = f'CC {p.upper()} {v}'
        da = gh('release', 'view', tag, '--json', 'assets', '--jq', '.assets[].name')
        if da.returncode == 0 and name.replace(' ', '.') in da.stdout.split('\n'): continue
        e = HP.eintraege(f'{REPO}/{p}/CHANGELOG.md').get(v)
        if not e: warne(f'{p} {v}: kein Release, weil der Eintrag in CHANGELOG.md fehlt'); continue
        text = '\n\n'.join(f'### {t}\n' + '\n'.join(f'- {x}' for x in e[1][t]) for t in ('New', 'Changed', 'Fixed') if e[1].get(t)) or titel
        with tempfile.TemporaryDirectory() as T:
            try: b = open(f'{REPO}/{p}/{EIGEN[p]}', 'rb').read() if p in EIGEN else hole(b)                                                  # ganz geladen wird nur, was als Release noch fehlt
            except OSError as x: warne(f'{p} {v}: Installer nicht ladbar ({x})'); continue
            if p not in GERAETE and p not in EIGEN and b[:4] != b'xar!': warne(f'{p} {v}: Google sperrt gerade (zu oft geladen), Releases beim naechsten Lauf'); break   # nicht weiter anklopfen, sonst haelt die Sperre an
            open(f'{T}/{name}', 'wb').write(b)
            if da.returncode:
                r = gh('release', 'create', tag, '--title', titel, '--notes', text, f'{T}/{name}')
            else: r = gh('release', 'upload', tag, f'{T}/{name}')
        print(f'Release {tag}' if r.returncode == 0 else f'Release {tag} FEHLER: {r.stderr}')
        if r.returncode: warnungen.append(tag)

if __name__ == '__main__':
    a = sys.argv[1:]
    if a == ['pruefen']:
        F = [f for f in map(fehler, plugins()) if f]
        print('\n'.join(F) or f'{len(plugins())} Changelogs in Ordnung')
        ohne = [p for p in plugins() if p not in GERAETE and p not in EIGEN and not any(re.search(r'(APPEND \w+|FORMAT) AU\b', open(f, errors='ignore').read()) for f in [f'{REPO}/{p}/CMakeLists.txt'] if os.path.exists(f)) and not os.path.exists(f'{REPO}/{p}/packaging/Info-AU.plist')]   # ohne JUCE: nose-ring
        if ohne: print('\nOhne AU, es muss immer VST3 und AU geben: ' + ', '.join(ohne))
        O = offen()
        if O: print('\nBeim naechsten Update mit hinein, siehe OFFEN.md:\n' + '\n'.join(f'  {p}: {", ".join(r)}' for p, r in sorted(O.items())))
        sys.exit(bool(F))
    elif len(a) == 2 and a[0] == 'lauf': lauf(a[1])
    elif len(a) == 2 and a[0] == 'releases': releases(a[1]); sys.exit(any('-' in w and ' ' not in w for w in warnungen))
    else: sys.exit(__doc__)
