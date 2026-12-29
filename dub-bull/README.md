# CC DUB-BULL

Dub-Echo zum Spielen (VST3 und AU, macOS), ohne MILK-SHAKE. Mockup: Artifact "Copycow DUB-BULL Mockup".

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, entsteht kein Installer
- AU: Effekt, `aufx Dbbl Cpcw`. Codes, Bundle-ID und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang. Eine Schleife je Kanal, unter 60 kHz mit doppelter Abtastrate, Latenz 49 Samples, darueber keine
- TIME: Feder mit Masse in der logarithmischen Zeit (`tv`). Mit der Hand am Regler (`grab`) straff, danach locker, deshalb das Ueberschwingen. `len` faehrt je Sample
- `grab` ist kein Parameter, sondern kommt aus der Oberflaeche. Automation von TIME rastet immer auf Notenwerte, ausser FREE ist an
- Schalter und Schritte sind dasselbe (`lit`). Schritte laufen nur, wenn der Song laeuft, und haengen an der Songposition
- Die drei Schrittmuster stehen als `steps1` bis `steps3` im Projekt, nicht als Parameter
- `history`: was ins Echo ging, 100 Werte je Sekunde. Daraus zeichnet das Display jeden Umriss zu genau der Zeit, zu der das Echo klingt
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/CowUi.*`: Geruest aus BUCK-IT. Neu in `KnobSpec`: `travel`, `detent`, `grab`
- `design/render_device.py`: Design-Kit mit Zusaetzen: Holz `robinie`, Fell `watusi`, `pads` (Schritt-Tasten), kleine Taster auf der Platte, Groesse der Hebel, `hoch` (bei b zeigt der Hebel nach oben)
- Tests: `-DCOW_TESTS=ON`, mit Ordner als Argument auch Bilder, Klangbeispiele und Bedienung
