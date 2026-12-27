# CC MOOSEQ

Arpeggiator mit einer Kuhherde (VST3, macOS). Der Akkord ist die Herde, das Pattern ist das Futter.
Mit eingebautem Klang, fuer eigene Synths braucht er in Ableton zwei Spuren, siehe `docs/ANLEITUNG.txt`.

![CC MOOSEQ](docs/screenshots/metall.png)

- Bauen: `scripts/build_mac.sh` (oeffnet danach den Installer), nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine/`: Ablauf, Herde, Futter, Launen, Presets und Modulation in reinem C++ ohne JUCE. Aufbau: `docs/ARCHITEKTUR.md`
- `Tests/`: Engine, Oberflaeche mit nachgestellten Mausklicks, fertiges VST3 in einem Test-Host. `UiSnapshot --screenshots <Ordner>` macht die Bilder in `docs/screenshots`
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit, `make_assets.py` macht daraus `Assets/`
- Pruefliste fuer Ableton: `docs/ABLETON-TEST.md`
