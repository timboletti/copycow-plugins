# CC HERD-AGAIN

Dual Looping Delay (VST3 und AU, macOS). Vier Modi mit je einer eigenen Szene, die Echos pitchen nach hinten weg.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Effekt, `aufx Herd Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. Zwei Baender (A und B), bis zu 24 Lesekoepfe, jedes Echo hat seinen eigenen. Gepitcht wird durch schnelleres oder langsameres Lesen: Der Kopf springt an jedem Anschlag auf seinen Platz zurueck, dazwischen sucht er eine Stelle, an der die Welle gleich weiterlaeuft. Tape darf dabei weit wandern (Echos werden langsamer), DIGI kaum. Das letzte Echo laeuft zurueck aufs Band. Kein fremder Code
- Klangqualitaet: Lesen mit 48-Punkt-Sinc (Grenze sinkt beim Hochpitchen), Band (`Tape.h`, aus FAT-COW) und Begrenzer 8-fach ueberabgetastet. Die Verzoegerung davon gleichen die Lesekoepfe aus, das Plugin meldet darum 0 Samples. Messwerte: `CowTests klang`
- `lay()` in `Engine.h` legt die Echos fuer Klang und Bild fest, beide koennen also nicht auseinanderlaufen
- `Source/Processor.cpp`: Parameter und Presets. Welche es gibt, steht in `kept`
- `Source/Editor.cpp`: die vier Szenen, gesteuert von den Anschlaegen auf den Baendern
- `Source/Cow*`: Geruest aus RUMI-NATE, Schrift hier immer schwarz
- Kreise ohne Kuehe: `Engine::levels` merkt sich den Pegel auf jedem Band, `Stage::rings` schlaegt fuer jedes Echo die Stelle nach, die es gerade spielt
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `laerche` und Fell `grauvieh` stehen in `design/farben.txt`
- Platine unter der Plakette: Klang `Source/hoodsound.h`, Bild `Source/hood.h`, beide fuer alle Plugins gleich. Hier leiern nur die Echos (`hood.wobble` in `Engine::finish`), Waerme und NOISE liegen auf dem ganzen Ausgang. Stellung steht in `HoodState`, kein Parameter
- `Source/arrowkeys.h` (Pfeiltasten) und `Source/history.h` (Rueckgaengig) sind fuer alle Plugins gleich
- CPU, geprueft am 30.12.2026: 8 bis 10 % eines Kerns im Schnitt ueber die Presets (Linux-Server, 48 kHz, Puffer 128). Davon gut ein Drittel fuer die Lesekoepfe, knapp die Haelfte fuer Band, Begrenzer und ihre achtfache Ueberabtastung. Versucht: Gewichte der Lesekoepfe merken (bringt nichts, durch das Leiern aendern sie sich immer) und eigene Halbbandfilter statt JUCE (rund 1 Prozentpunkt, dafuer nicht mehr bitgleich). Beides verworfen. Kein Schalter fuer die Qualitaet, es lohnt sich nicht
- DRUNK, STONED und SPACED OUT: `Settings::mood`, 1 in der Mitte des Reglers ist so stark wie die Schalter bis 1.11.1. Alte Projekte rechnet `HerdProcessor::convert` um (`shake` 4)
