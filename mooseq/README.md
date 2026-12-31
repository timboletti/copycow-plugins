# CC MOOSEQ

Arpeggiator mit einer Kuhherde (VST3 und AU, macOS). Der Akkord ist eine Leiter, der Arp klettert darauf, das Futter bestimmt den Klang jedes Schritts.
Mit eingebautem Klang, fuer eigene Synths braucht er in Ableton zwei Spuren, siehe `docs/ANLEITUNG.txt`.

![CC MOOSEQ](docs/screenshots/metall.png)

- Bauen: `scripts/build_mac.sh` (oeffnet danach den Installer), nur verpacken: `scripts/build_mac.sh --no-install`
- AU: Instrument `aumu Carp Cpcw` und MIDI-Effekt fuer Logic `aumi Carm Cpcw` (`CC MOOSEQ MIDI`). Codes und Parameter-IDs nie aendern. Bestehen sie Apples `auval` nicht, entsteht kein Installer
- `Source/Engine/`: Ablauf, Herde, Futter, Launen, Presets und Modulation in reinem C++ ohne JUCE. Aufbau: `docs/ARCHITEKTUR.md`
- `Tests/`: Engine, Oberflaeche mit nachgestellten Mausklicks, fertiges VST3 in einem Test-Host. `UiSnapshot --screenshots <Ordner>` macht die Bilder in `docs/screenshots`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit, `make_assets.py` macht daraus `Assets/`
- `Source/hood.h`, `hoodsound.h`, `history.h`, `arrowkeys.h`, `updatelamp.h`: fuer alle Plugins dieselben Dateien, hier nicht aendern
- Pruefliste fuer Ableton: `docs/ABLETON-TEST.md`

## CPU

Gemessen am 31.12.2026 mit 1.4.0 (`UiSnapshot --cpu`, ein Kern, 48 kHz, Release, Linux-Rechner in der Cloud):

| | Kern |
|---|---|
| ohne Noten | 0,05 % |
| Start-Preset, 3 Tasten | 0,4 % |
| das Teuerste: 6 Tasten, ganze Akkorde dreifach, Echos, Modulation | 1,9 % |
| dasselbe mit BARN FIND und NOISE | 2,2 % |

Der Klang braucht so wenig, dass sich SKIM nicht lohnt, und er hat keine Ueberabtastung, die CREAM verbessern koennte: **kein Schalter**.
Das Bild war teurer als der Ton. Seit 1.4.0 zeichnet das Display nur, was sich bewegt: 3,6 statt 7,0 ms je Bild, und ohne Wiedergabe nur sechsmal in der Sekunde.
