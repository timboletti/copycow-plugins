# CC DUB-BULL

Dub-Echo zum Spielen (VST3 und AU, macOS) mit MILK-SHAKE. Mockup: Artifact "Copycow DUB-BULL Mockup".

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Dbbl Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang. Eine Schleife je Kanal, unter 60 kHz mit doppelter Abtastrate, Latenz 49 Samples, darueber keine
- REPEAT allein bestimmt die Laenge, HORNS ist nur Farbe und sitzt als Filter hinter der Schleife, deshalb drehen auch alte Echos mit
- TIME: Feder mit Masse in der logarithmischen Zeit (`tv`). Mit der Hand am Regler (`grab`) straff, danach locker, deshalb das Ueberschwingen. `grab` ist kein Parameter
- Sequencer: ein Schritt ist immer ein Sechzehntel, LENGTH 1 bis 64 Schritte, gezaehlt ab Songanfang (`countAt`, `wrap`), ungerade Laengen wandern. HORNS-Spur (`lane`) und STAMPEDE stehen als Text im Projekt, nicht als Parameter, laufen aber ueber `history` mit
- In der Spur heisst 0 kein Hit und 0.01 flacher Hit, der nimmt die Farbe des Reglers
- Parameter aus 1.0 bleiben alle, "(1.0)" im Namen heisst: kein Regler mehr, klingt nur in alten Projekten weiter. `DubProcessor::convert` rechnet sie um, auch BARS, das frueher die Schritte dehnte
- `history` in der Engine: was ins Echo ging, 100 Werte je Sekunde. Daraus zeichnet das Display jeden Umriss zu genau der Zeit, zu der das Echo klingt
- Platine: es leiert nur das Echo, vor MIX. Dahinter Tiefschnitt 25 Hz, laeuft nur mit, wenn die Platine etwas tut
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen. MIX und LEVEL fasst kein Preset an
- `Source/CowUi.*`: aus HERD-AGAIN 1.11.1 mit den Massen von MOO-BIUS. Neu in `KnobSpec`: `wide` (liegender Schieber), `snap`, `travel`, `detent`, `grab`
- Assets: `design/render_device.py` rendern (100 %, 48 Samples), auf #1d1e20 legen, als JPG
- `design/render_device.py`: Design-Kit mit Zusaetzen: Holz `robinie`, Fell `watusi`, `pads` (Schritt-Tasten), kleine Taster auf der Platte, runde Druckknoepfe (`pushes`), flaches Display auf der Platte (`slims`), Groesse der Hebel, `hoch` (bei b zeigt der Hebel nach oben)
- Tests: `-DCOW_TESTS=ON`, mit Ordner als Argument auch Bilder, Klangbeispiele und Bedienung

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026: Grundpreset 3.0 %, alles an mit MILK-SHAKE 3.5 % eines Kerns. Das Band liest seine 16 Punkte
am Stueck, das kann der Rechner auf einmal. Fuer einen Schalter SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen.
