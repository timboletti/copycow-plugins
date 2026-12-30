#!/usr/bin/env python3
"""Welche Plugins sollen jetzt fuer Windows gebaut werden? Gibt die Matrix fuer windows.yml aus.
plan.py <vorher> <nachher> [plugin]    Mit Plugin: nur dieses. Sonst alles, was seit <vorher> eine neue Version oder Zeile bekommen hat."""
import json, os, re, subprocess, sys
R = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
def liste(text): return {z.split()[0]: (z.split() + ['msvc'])[1] for z in text.splitlines() if z.strip() and not z.startswith('#')}
def git(*a): return subprocess.run(['git', '-C', R, *a], capture_output=True, text=True).stdout
def version(p):
    if not os.path.exists(f'{R}/{p}/CMakeLists.txt'): return re.search(r'"(\d+\.\d+\.\d+)"', open(f'{R}/{p}/src/version.h').read()).group(1)      # nose-ring, ohne JUCE
    v = re.search(r'^\s*project\s*\(\s*\w+\s+VERSION\s+([\d.]+)', open(f'{R}/{p}/CMakeLists.txt').read(), re.M); return v.group(1)
if __name__ == '__main__':
    vorher, nachher, eins = (sys.argv[1:] + ['', '', ''])[:3]; L = liste(open(f'{R}/windows/plugins.txt').read())
    if eins:
        if eins not in L: sys.exit(f'{eins} steht nicht in windows/plugins.txt')
        W = [eins]
    else:
        if not vorher.strip('0'): vorher = f'{nachher}~1'
        D = git('diff', '--name-only', vorher, nachher).split('\n'); alt = liste(git('show', f'{vorher}:windows/plugins.txt'))
        W = [p for p in L if L[p] != alt.get(p) or f'{p}/CHANGELOG.md' in D or f'{p}/CMakeLists.txt' in D]
    print(json.dumps([{'plugin': p, 'compiler': L[p], 'version': version(p)} for p in W]))
