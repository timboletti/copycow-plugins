# CC DUB-BULL

Dub-Echo zum Spielen (VST3 und AU, macOS) mit MILK-SHAKE. Mockup: Artifact "Copycow DUB-BULL Mockup".

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Dbbl Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang. Eine Schleife je Kanal, unter 60 kHz mit doppelter Abtastrate, Latenz 49 Samples, darueber keine
- REPEAT allein bestimmt die Laenge. HORNS ist Tuer und Farbe: Mitte zu, sonst offen (`openAt`), als Filter hinter der Schleife, deshalb drehen auch alte Echos mit
- Hits sind Impulse (`shape`, DECAY). Ist HORNS zu, faerben sie vor der Schleife, was sie hineinwerfen (`print`), sonst waere die Farbe weg, bis das Echo kommt. Ist es offen, drehen sie den Filter dahinter
- `missed`: Band mit allem, was nicht ins Echo ging. Oeffnet die Hand HORNS, wird es dazugelesen, deshalb antwortet ein Wurf sofort
- TIME: Feder mit Masse in der logarithmischen Zeit (`tv`). Mit der Hand am Regler (`grab`) straff, danach locker, deshalb das Ueberschwingen. `grab` ist kein Parameter
- Sequencer: ein Schritt ist immer ein Sechzehntel, LENGTH 1 bis 64 Schritte, gezaehlt ab Songanfang (`countAt`, `wrap`), ungerade Laengen wandern. Hits (`lane`, ueber 0 THIN, unter 0 DARK) stehen als Text im Projekt, nicht als Parameter, laufen aber ueber `history` mit
- Alte Parameter bleiben alle, "(1.0)" und "(1.1)" im Namen heisst: kein Regler mehr, klingt nur in alten Projekten weiter. `DubProcessor::convert` rechnet Projekte ohne `made` = 12 um
- `hits` aus heisst: Echo immer offen, auch in der Mitte. Das gibt es nur noch in Projekten bis 1.1, Presets und die Hand an HORNS schalten es ein (`plainOld`, `hornHand`)
- GLIDE bleibt als Ziel von MILK-SHAKE in der Reihe stehen, sonst verrutschen alte Projekte, ist aber blass und nicht waehlbar (`deadTarget`)
- `history` in der Engine: was ins Echo ging, 100 Werte je Sekunde. Daraus zeichnet das Display jeden Umriss zu genau der Zeit, zu der das Echo klingt
- Platine: es leiert nur das Echo, vor MIX. Dahinter Tiefschnitt 25 Hz, laeuft nur mit, wenn die Platine etwas tut
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen. MIX und LEVEL fasst kein Preset an
- `Source/CowUi.*`: aus HERD-AGAIN 1.11.1 mit den Massen von MOO-BIUS. Neu in `KnobSpec`: `wide` (liegender Schieber), `snap`, `travel`, `detent`, `grab`
- Assets: `design/render_device.py` rendern (100 %, 48 Samples), auf #1d1e20 legen, als JPG
- `design/render_device.py`: Design-Kit mit Zusaetzen: Holz `robinie`, Fell `watusi`, `pads` (Schritt-Tasten), kleine Taster auf der Platte, runde Druckknoepfe (`pushes`), flaches Display auf der Platte (`slims`), Groesse der Hebel, `hoch` (bei b zeigt der Hebel nach oben)
- Tests: `-DCOW_TESTS=ON`, mit Ordner als Argument auch Bilder, Klangbeispiele und Bedienung

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026: Grundpreset 2.6 %, alles an mit MILK-SHAKE 4.0 % eines Kerns (1.2.0). Das Band liest seine 16 Punkte
am Stueck, das kann der Rechner auf einmal. Fuer einen Schalter SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen.
