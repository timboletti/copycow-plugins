# CC DEJA-MOO

Digitales Delay (VST3 und AU, macOS). Jedes Echo ist eine Murmel mit eigener Zeit, Tonhoehe, eigenem Ort und eigener Lautstaerke.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Effekt, `aufx Deja Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. Jeder Anschlag ist eine Aufnahme (vom Anschlag bis zum naechsten), jedes Echo spielt sie als Ganzes in seiner Tonhoehe ab, gelesen mit 48-Punkt-Sinc. Haltende Toene werden weich in lange Stuecke geteilt. Keine Grains, keine Rueckkopplung, 0 Samples Latenz
- Die Murmeln liegen in einem Ring aus 16. Der Klang darf ihn veraendern (DEJA MOO links), das Fenster tauscht einzelne aus. Er steht im Projekt, damit ein festgehaltenes Muster bleibt
- HOLES und RATTLE sind Schwellen auf festen Zufallszahlen je Murmel (`e`, `f`): dieselbe Murmel ist immer zuerst still oder splittert zuerst. `hole` ist der Eingriff von Hand. TONES und BEAT entscheiden, welche Haelfte einer Murmel neu gewuerfelt oder getauscht wird
- Die Idee kommt vom DEJA-VU-Regler von Mutable Instruments Marbles, es steckt kein fremder Code darin
- `Source/Processor.cpp`: Parameter und Presets. Welche in der Liste stehen, sagt `kept`, die Nummern dort sind fest. `throwRing()` wuerfelt je Preset 60 Muster und nimmt das melodischste
- `Source/Editor.cpp`: die Monitorwand, gezeichnet mit `Source/Monitors.h` (Murmel, Neonkuh, Waechterkuh, Monitor). Die Echos kommen fertig vom Klang, Bild und Ton koennen nicht auseinanderlaufen. Die Kuh ist eine eigene, grafische Zeichnung, nicht die aus den anderen Plugins
- `Source/Cow*`: Geruest aus MOO-BIUS 1.3.0, hier 1128 breit, Schublade 424
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, es leiern nur die Echos. Dahinter der sanfte Tiefschnitt bei 25 Hz (`LowCut` in `Engine.h`), nur wenn die Platine etwas tut
- UNDO und REDO: `history.h`. Die Murmeln sind keine Parameter, deshalb laeuft der gemerkte Ring (`Engine::home`) dort mit. Wer sie aendert, ruft `DejaEditor::changed()`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `ulme` und Fell `normande` stehen in `design/farben.txt`

## CPU

Gemessen in der Cloud bei 48 kHz, 30.12.2026. Klang allein: Drums 0,6 %, Flaeche 0,9 %, teuerster Fall 1,9 % eines Kerns, das ganze Plugin mit
Grundpreset 1,0 %. Stille Stellen der Aufnahme und die Seite bei Monomaterial werden nicht mehr gerechnet, das spart 10 bis 30 % und ist bitgleich.
Fuer SKIM, WHOLE, CREAM ist das zu wenig, es gibt keinen Schalter. Das Bild kostete mehr als der Ton: Die Mattscheiben werden jetzt gemerkt und
der Glanz nur gezeichnet, wo man ihn sieht, 9,6 statt 13,4 ms je Bild in Retina-Aufloesung (JUCE-Software-Renderer). Nachmessen: `CowTests x bild`
