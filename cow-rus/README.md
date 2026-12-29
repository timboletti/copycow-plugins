# CC COW-RUS

Widener (VST3 und AU, macOS): Juno-Chorus, verstimmte Zwillinge, Bass in der Mitte.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Der Chorus laeuft in der Ueberabtastung, die Zwillinge springen nur an Stellen, an denen die Welle passt. Messwerte des Juno-60: github.com/pendragon-andyh/Juno60
- `Source/Processor.cpp`: Parameter und Presets. `convert` schreibt Projekte aus 1.2.0 und 1.3.0 um. `cellIdFor` haelt die alten IDs der Modulation fest
- `Source/Editor.cpp`: die lange Kuh, ohne COWS der Klangfaecher (48 Baender aus dem Ausgang)
- `Source/Cow*`: Geruest aus FAT-COW, Oberflaeche und seitliche Schublade aus LACTIC-ACID
- `Source/updatelamp.h`: Update-Lampe aus dem Design-Kit, unveraendert lassen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `birke` und Fell `pinzgauer` stehen in `design/farben.txt`
- `design/schalter.py`: nach dem Rendern ausfuehren, setzt den Kippschalter von DRUNK auch bei STONED und SPACED OUT ein
- AU: `aufx Cwrs Cpcw`. `build_mac.sh` prueft sie mit auval, vorher entsteht kein Installer. Codes, Bundle-ID und Parameter-IDs nie aendern
- Mono hinein, Stereo heraus gibt es nur in der AU (`isBusesLayoutSupported`), damit die VST3 sich nicht aendert
