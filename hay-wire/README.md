# CC HAY-WIRE

Melodie-Sequencer (VST3 und AU, macOS). Eine Kuh huepft ueber acht Heustapel: die Hoehe ist der Ton, die Huepfer sind die Wiederholungen.
Prinzip "Stufen statt Schritte" angelehnt an Ryk M-185, eigener Code und eigene Patterns.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Ablauf ohne JUCE, alles folgt aus Songposition und Zufallswert, `Source/Presets.h`: 420 Presets
- `design/layout_hay_wire.json`: Layout fuer `render_device.py` aus dem Design-Kit, dazu im Skript das Holz `zebrano` und das Fell `jersey`
- `docs/ANLEITUNG.txt`: alle Regler, `docs/screenshots/`: Bilder der Oberflaeche in doppelter Groesse
- Bilder neu machen: `HayTests --bilder docs/screenshots`

![CC HAY-WIRE](docs/screenshots/metall.png)
