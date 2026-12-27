# CC MILKY-WAY

Flaechen-Synthesizer (VST3, macOS). Pads from outer grass: jeder Ton ist eine Kopie der Kuh.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `ThirdParty/`: Klangkern von Emilie Gillet (Elements, MIT). Eigene Aenderungen sind mit `MILKY-WAY:` markiert
- `Source/MilkCore.*`: acht Stimmen, MOO, STRAY, HERD, BULL, Hall. 32 kHz in Bloecken zu 16 wie das Modul, danach Umrechnung auf den Host
- `Source/Processor.cpp`: Parameter und 420 Presets. `Source/Trim.h`: gemessene Lautheit, neu mit `CowTests trim`
- `Source/Stage.h`: Display. `Source/Cow*`: Geruest, stammt aus TRI-MOO
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit
