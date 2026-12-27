# CC MOUH-SAIC

Granular-Effekt (VST3 und AU, macOS): zerkaut Klang in Grains. Mit RANDOM, Freak Show, 420 Presets und der Modulationsschublade MILK-SHAKE.
Alle Regler erklaert `docs/ANLEITUNG.txt`.

![CC MOUH-SAIC](docs/screenshots/metall.png)

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- Tests ohne Mac: `cmake -B build -DMOO_TESTS=ON`, dann `moo_dsp_tests` und `moo_plugin_tests` (Umgebungsvariable `MOOSAIC_PRESETS` auf einen leeren Ordner setzen)
- Bilder neu aufnehmen: `moo_plugin_tests screenshots docs/screenshots`

## Aufbau

- `ThirdParty/`: Originalcode von Mutable Instruments Beads (Emilie Gillet, MIT). Eigene Ergaenzungen: `beads/dsp/freak.h` und die mit `MOOSAIC` markierten Stellen. MOUH-SAIC ist kein Produkt von Mutable Instruments und wird von dort nicht unterstuetzt
- `Source/dsp/Engine.*`: Anbindung der Engine, Resampling und Latenz. `Source/dsp/milkshake.h`: Modulation
- `Source/Params.*`, `Source/Mods.*`: Parameter und Modulationsziele. Reihenfolge der Ziele nie aendern, gespeicherte Automation haengt daran
- `Source/Presets.inc`: 420 Presets, erzeugt von `tools/make_presets.py` aus `tools/families.py`
- `design/`: Layouts und Skripte fuer die gerenderten Gehaeusebilder in `Resources/`
- `Tests/compat.cpp`: vergleicht Projekte und Presets mit einer aelteren Version

Das Plugin hiess frueher MOOSAIC, dann MOOOH-SAIC. Plugin-Code, Bundle-ID, Parameter-IDs, Preset-Ordner und Projektformat behalten den alten Namen, damit alte Projekte weiter laufen.

## Lizenzen

Beads und stmlib: MIT. JUCE 8: AGPLv3 oder JUCE-Lizenz. VT323: SIL Open Font License (`Resources/OFL-vt323.txt`). BILLE-Tim: eigene Schrift. Heavitas ist nur als Grafik enthalten.
