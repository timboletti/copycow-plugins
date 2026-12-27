# CC TRI-MOO

Synthesizer mit drei Stimmen und drei Sequencern (VST3, macOS). BULL, COW und CALF spielen je 24 Klaenge.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `ThirdParty/`: Klangkern von Emilie Gillet (MIT). Eigene Aenderungen sind mit `TRI-MOO:` markiert
- `Source/PlaitsVoice.*`: eine Stimme, 48 kHz in Bloecken zu 12, danach Umrechnung auf die Samplerate des Hosts
- `Source/Engine.h`: Sequencer, Tasten, Mischung, Filter, Drive
- `Source/Processor.cpp`: Parameter und 420 Presets
- `Source/Stage.h`: Display. `Source/Cow*`: Geruest, stammt aus FAT-COW
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
