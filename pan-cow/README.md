# CC PAN-COW

Auto-Panner mit bis zu vier Baendern (VST3 und AU, macOS), ohne MILK-SHAKE. "Time flies left and right".

- Bauen: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer. Tests: `Tests/Tests.cpp`, mit Ordner als Argument schreiben sie auch Bilder
- AU: Effekt, `aufx Pncw Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. Alle Bewegungen sind reine Funktionen des Schlags (`whereIs`), Klang und Display rechnen mit denselben
- Immer fuenf Teile: SUB und vier Baender, getrennt bei 250, 1100 und 4500 Hz (Linkwitz-Riley, Allpaesse halten die Summe flach). FLIES verteilt die Baender nur neu auf die Fliegen (`owner`), deshalb knackt nichts
- Als Ganzes wandert ein Band samt Stereobild (`moveWhole`), mit L R jeder Kanal einzeln (`moveEach`). WIDTH 0 ist in beiden Faellen das Original
- Ohne LINK startet jede Fliege eine Viertelrunde nach der davor. Mit LINK kommen Weg und Zeit von der ersten, die Regler der anderen drehen dann an ihr
- Im Display ist das Leuchten der wahre Ort. Die Fliegen selbst fliegen bei Runden unter zwei Sekunden in Zeitlupe, sonst wird das Bild hektisch
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen. Gemalte Routen stecken im Projekt
- `Source/CowUi.*`: Geruest aus BUCK-IT
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, `history.h`, `arrowkeys.h`, `updatelamp.h` sind in allen Plugins gleich, nicht hier aendern. Sie sitzt ganz am Ende, dahinter nimmt `LowCut` alles unter 20 Hz weg, nur wenn sie etwas tut. UNDO kennt auch die gemalten Routen
- `design/`: Lack Khaki, Holz `zeder`, Fell `longhorn`. `python3 render_device.py layout_geraet.json a metall.png 100 40 [holz|fell]`, mit `b` das Bild mit allen Lampen an (`Assets/an.jpg`)

## CPU

Geprueft am 31.12.2026 (48 kHz, ein Kern, nur der Klang): vier Fliegen mit Echo 0.55 % vorher, 0.43 % jetzt. Links und rechts laufen als Paar durch
dieselben Filter (`Two`), der SUB-Filter wird nur neu berechnet, wenn er sich bewegt. Gegen die alte Fassung abgezogen: Abweichung 0.
Kein SKIM, WHOLE, CREAM: Es gibt nichts, was mit mehr Aufwand besser klaenge, und unter einem halben Prozent nichts zu sparen.
