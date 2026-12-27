# CC HERD-AGAIN

Dual Looping Delay (VST3, macOS). Vier Modi mit je einer eigenen Szene, die Echos pitchen nach hinten weg.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Zwei Baender (A und B), bis zu 24 Lesekoepfe, jedes Echo hat seinen eigenen. Gepitcht wird durch schnelleres oder langsameres Lesen: Der Kopf springt an jedem Anschlag auf seinen Platz zurueck, dazwischen sucht er eine Stelle, an der die Welle gleich weiterlaeuft. Tape darf dabei weit wandern (Echos werden langsamer), DIGI kaum. Das letzte Echo laeuft zurueck aufs Band. Kein fremder Code
- `lay()` in `Engine.h` legt die Echos fuer Klang und Bild fest, beide koennen also nicht auseinanderlaufen
- `Source/Processor.cpp`: Parameter und 420 Presets
- `Source/Editor.cpp`: die vier Szenen, gesteuert von den Anschlaegen auf den Baendern
- `Source/Cow*`: Geruest aus RUMI-NATE, Schrift hier immer schwarz
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `laerche` und Fell `grauvieh` stehen in `design/farben.txt`
