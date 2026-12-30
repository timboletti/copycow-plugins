# CC RUMI-NATE

Hall (VST3 und AU, macOS). Vier Maegen sind vier Raeume, dazu sieben Extras und ein Knopf zum Einfrieren.

- Bauen: `scripts/build_mac.sh`, ohne Installieren: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Rumi Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. RUMEN, OMASUM und ABOMASUM sind Netze aus 16 oder 8 Leitungen mit Hadamard-Rueckkopplung und einem Allpass je Leitung, RETICULUM besteht aus acht Federn mit eigenem Umlauf. Bei HOLD werden alle Laengen ganzzahlig, die Fahne steht verlustfrei
- `Source/Processor.cpp`: Parameter und Presets
- `Source/Editor.cpp`: die Kuh im Roentgenbild
- `Source/Cow*`: Geruest auf dem Stand von DUB-BULL 1.1.0, hier 1280 breit und mit den Kuehen (`motion`). `arrowkeys.h`, `history.h`, `hood.h`, `hoodsound.h`, `milkshake.h` und `updatelamp.h` sind in allen Plugins gleich, hier nichts daran aendern
- Platine: es leiert nur der Hall (`hood.wobble`), gefaerbt wird die Summe, dahinter der sanfte Tiefschnitt `SubCut`. CLEAN ohne NOISE ist bitgleich mit 1.4.3
- Projekte bis 1.4.3 rechnet `RumiProcessor::convert` um (NEXT RATE, NEXT DEPTH, 16 Notenwerte)
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `wenge` und Fell `murnau` stehen in `design/farben.txt`

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026, Klang allein, beste von vier Messungen: im Mittel aller Presets 3,1 % eines Kerns (1.4.3: 4,6 %),
Startpreset FRESH ORBIT 3,5 % (5,9 %), teuerstes 4,9 %. Ganzes Plugin mit Startpreset 3,8 %, mit und ohne Ton gleich. Die Hall-Leitungen werden in Schritten
ueber alle 16 gerechnet statt einzeln, Potenzen nur wenn sich etwas bewegt, HERD dreht seinen Sinus. Unterschied zu 1.4.3 hoechstens -174 dB.
Fuer SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen Schalter.
