# CC COW-RUS

Widener (VST3, macOS): Juno-Chorus, verstimmte Zwillinge, Bass in der Mitte.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Der Chorus laeuft in der Ueberabtastung, die Zwillinge springen nur an Stellen, an denen die Welle passt. Messwerte des Juno-60: github.com/pendragon-andyh/Juno60
- `Source/Processor.cpp`: Parameter und Presets. Die IDs heissen nach der Funktion (`width`), der Regler nach der Kuh (STRETCH)
- `Source/Editor.cpp`: die lange Kuh
- `Source/Cow*`: Geruest aus FAT-COW
- `Source/updatelamp.h`: Update-Lampe aus dem Design-Kit, unveraendert lassen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `birke` und Fell `pinzgauer` stehen in `design/farben.txt`
