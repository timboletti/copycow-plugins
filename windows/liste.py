#!/usr/bin/env python3
"""Text der Seite "windows-test" aus den Installern, die dort liegen."""
import json, re, subprocess
A = json.loads(subprocess.run(['gh', 'release', 'view', 'windows-test', '--json', 'assets'], capture_output=True, text=True, check=True).stdout)['assets']
Z = {}
for n, v, u, d in sorted((((m.group(1), m.group(2), a['url'], a['createdAt'][:10]) for a in A if (m := re.match(r'CC\.(.+?)\.(\d[\d.]*)\.Windows', a['name']))), key=lambda z: [int(x) for x in z[1].split('.')]): Z[n] = (n, v, u, d)      # nur die neueste je Plugin
print('''Test versions for Windows. Not officially released yet, please report anything odd.

**How to install**
1. Close your DAW, download the installer below and open it.
2. Your browser may say the file is not commonly downloaded: choose **Keep**.
3. Windows may show a blue window, "Windows protected your PC": click **More info**, then **Run anyway**. That is because the installers are not signed with a paid certificate.
4. Rescan your plugins. Format: VST3, 64-bit, Windows 10 or 11.

**What to check**
- Does the plugin show up and open? Are texts, knobs and the display drawn properly, also at 125 % or 150 % Windows scaling?
- Does it sound right, without clicks? Do presets change the sound?
- Save the project, reopen it: is everything as before?
- Click a knob, press space: does the DAW still start and stop?

| Plugin | Version | Built | Download |
|---|---|---|---|''')
for n, v, u, d in (Z[k] for k in sorted(Z)): print(f'| {n} | {v} | {d} | [Installer]({u}) |')
