# CC RUMI-NATE

Hall (VST3 und AU, macOS). Vier Maegen sind vier Raeume, dazu sieben Extras und ein Knopf zum Einfrieren.

- Bauen: `scripts/build_mac.sh`, ohne Installieren: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Rumi Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. RUMEN, OMASUM und ABOMASUM sind Netze aus 16 oder 8 Leitungen mit Hadamard-Rueckkopplung und einem Allpass je Leitung, RETICULUM besteht aus acht Federn mit eigenem Umlauf. Bei HOLD werden alle Laengen ganzzahlig, die Fahne steht verlustfrei
- `Source/Processor.cpp`: Parameter und Presets
- `Source/Editor.cpp`: die Kuh im Roentgenbild
- `Source/Cow*`: Geruest aus FAT-COW, hier 1120 breit und mit Schieber 100 bis 400 % in MILK-SHAKE
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `wenge` und Fell `murnau` stehen in `design/farben.txt`
