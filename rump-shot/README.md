# CC RUMP-SHOT

Clap, Snare und Rimshot in einem Instrument (VST3 und AU, macOS), eine Note spielt alle drei, ohne MILK-SHAKE.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Rump Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. Doppelte Abtastrate, mit HQ vierfache. Alle Stimmen teilen sich einen Zufall, die Reihenfolge der `rnd()`-Aufrufe gehoert deshalb zum Klang
- `Source/Tables.h`: die Typen. `LG` gleicht die Lautstaerke je Typ aus, gemessen
- `design/rs6.js` ist dieselbe Rechnung aus dem Mockup, `Tests/vergleich.js` vergleicht beide Probe fuer Probe
- Verzoegerung: 35 Samples, mit und ohne HQ gleich, dem Host gemeldet
- Reihen im Code: 0 Clap, 1 Rim, 2 Snare. Am Geraet von links: Clap, Snare, Rim
- MIDI: C1 (36) Clap, D1 (38) Snare, E1 (40) Rim, alle anderen Tasten alle drei. Was mit ON schlaeft, bleibt auch dort still
- LOOSE hiess in 1.0.0 SYNC und lief andersherum. Die Parameter-ID ist `clapSync` geblieben. Projekte ohne `fassung` stammen aus 1.0.0, `convert` rechnet LOOSE und den Clap-DECAY um
- Kostprobe (`audition`): nur wenn der Song steht und gerade keine Noten kommen
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, `updatelamp.h`, `arrowkeys.h` unveraendert aus HERD-AGAIN. Das Leiern geht ueber `bendTo` auf die Tonhoehe jedes Sounds statt ueber `wobble`, so bleiben die Schlaege puenktlich
- CPU, gemessen in der Cloud bei 8 Schlaegen je Sekunde und 48 kHz: ohne HQ 7.9 auf 6.1 %, mit HQ 15.1 auf 11.5 % eines Kerns (1.0.1). Gleicher Klang, Abzug unter -100 dB. Sparen geht schon mit dem Schalter HQ, SKIM, WHOLE und CREAM bringen hier nichts dazu
- CROWD: erste Hand auf der Note und in der Mitte, die anderen zufaellig danach. Das Prinzip stammt aus dem Max-for-Live-Device Palmas von Bill Bowen, eigener Code und eigener Klang, keine Aufnahmen daraus
- `trim`: Presets und RANDOM messen sich nach dem Laden selbst (`even`) und kommen aehnlich laut heraus
- Ausgang: `kOutGain` (-4 dB, Tim, 31.12.2026) steht am Ende von `stretch`, hinter allem. Lauter oder leiser nur dort, sonst aendert sich der Klang
- `design/presets.js` schreibt `Source/Presets.h`. Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/Cows.h`: die drei Kuehe. `Ink` bildet die Canvas-Befehle des Mockups nach
- `Source/CowUi.*`: Geruest aus HAY-HAT. UNDO: alle Parameter, neue Regler sind von selbst dabei
- `design/layout_geraet.json` und `render_geraet.py`: das Gehaeuse
- Tiefschnitt hinter der Platine (`LowCut`): 80 Hz, laeuft nur, wenn die Platine etwas tut
- Windows: `near`, `far` und `small` sind dort als Namen vergeben, nicht benutzen
- Look (Tim, 31.12.2026): `python3 werkzeug/umfaerben.py rump-shot weide 83e76535 rump-shot/Assets`, umgefaerbt aus den silbernen Bildern von 1.0.3. Akzente `tone` und `hot` in `CowUi.h`: Clap gelb, Snare rosa, Rim orange, Gemeinsames rot, Reglerstriche unten creme. Gelb ist mit Absicht dunkler, sonst sticht es heraus
- Eigene Presets: `userpresets.h` unveraendert aus TRI-MOO, liegt ueber allen drei Displays (Liste und Formular Mitte, Knoepfe rechts). `trim` steht mit in der Datei
- Pegel, gemessen 31.12.2026 bei Anschlag 100: Presets hoechstens -4.1 dB, RANDOM (300 Wuerfe, auch von den lautesten Presets aus) hoechstens -4.1 dB
