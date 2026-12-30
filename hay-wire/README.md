# CC HAY-WIRE

Melodie-Sequencer (VST3 und AU, macOS). Eine Kuh huepft ueber acht Heustapel: die Hoehe ist der Ton, die Huepfer sind die Wiederholungen.
Prinzip "Stufen statt Schritte" angelehnt an Ryk M-185, eigener Code und eigene Patterns.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Ablauf ohne JUCE, alles folgt aus Songposition und Zufallswert, `Source/Presets.h`: Presets
- `design/layout_hay_wire.json`: Layout fuer `render_device.py` daneben, mit dem Holz `zebrano` und dem Fell `jersey`
- `docs/ANLEITUNG.txt`: alle Regler, `docs/screenshots/`: Bilder der Oberflaeche in doppelter Groesse
- Bilder neu machen: `HayTests --bilder docs/screenshots`

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026. Klang: Grundpreset 0,34 %, teuerstes Preset 2,8 % eines Kerns (vorher 0,45 und 3,8 %), gestoppt 0,05 %.
Die Lautstaerke je Ton wird nur noch beim Anschlag gerechnet, das Ergebnis ist bitgleich. Schnellere Naeherungen fuer Sinus und Tangens
haben nichts gebracht. Fuer SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen Schalter. Das Bild kostete mehr als der Ton: Unter dem Display und
ausserhalb des geaenderten Bereichs wird nichts mehr gemalt, 2,6 statt 9,3 ms je Bild und 0,3 statt 4,3 ms je Lampe (Retina, JUCE-Software-Renderer).

![CC HAY-WIRE](docs/screenshots/metall.png)
