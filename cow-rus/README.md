# CC COW-RUS

Widener (VST3 und AU, macOS): Juno-Chorus, verstimmte Zwillinge, Bass in der Mitte.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `Source/Engine.h`: Klang. Der Chorus laeuft in der Ueberabtastung, die Zwillinge springen nur an Stellen, an denen die Welle passt. Messwerte des Juno-60: github.com/pendragon-andyh/Juno60
- `Source/Processor.cpp`: Parameter und Presets. `convert` schreibt Projekte aus 1.2.0 bis 1.5.0 um (`shake` 3: Zustaende nur noch als Regler, ganz links ist aus). `cellIdFor` haelt die alten IDs der Modulation fest
- `Source/Editor.cpp`: die lange Kuh, ohne COWS der Klangfaecher (48 Baender aus dem Ausgang)
- `Source/Cow*`: Geruest aus FAT-COW, Oberflaeche und seitliche Schublade aus LACTIC-ACID
- `Source/updatelamp.h`: Update-Lampe aus dem Design-Kit, unveraendert lassen
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit. Holz `birke` und Fell `pinzgauer` stehen in `design/farben.txt`
- AU: `aufx Cwrs Cpcw`. `build_mac.sh` prueft sie mit auval, vorher entsteht kein Installer. Codes, Bundle-ID und Parameter-IDs nie aendern
- Mono hinein, Stereo heraus gibt es nur in der AU (`isBusesLayoutSupported`), damit die VST3 sich nicht aendert
- Platine unter der Plakette (`hood.h`, `hoodsound.h`), `history.h` und `arrowkeys.h` sind fuer alle Plugins gleich. Hier leiert nur der Effekt (`hood.wobble` in `Engine::process`), das Original bleibt gerade. Dahinter `RumbleCut` bei 22 Hz
- QUALITY im Display ist der alte Parameter `hq`: aus heisst WHOLE, an heisst CREAM

## CPU

Geprueft am 30.12.2026 (Linux-Server, 48 kHz, Puffer 128), Prozent eines Kerns, 1.5.0 gegen 1.6.0:
Startklang 1,8 auf 1,4, I und TWINS 1,8 auf 1,6, alles an 2,8 gleich. Mit CREAM 2,9 auf 2,2, 2,9 auf 2,7, 3,9 gleich.
Gespart: Zwillinge und Torkeln rechnen keinen Ton mehr, solange man sie nicht hoert. Alle 58 Presets und 60 Zufallsklaenge mit MILK-SHAKE sind bitgleich.
Kein SKIM, dafuer braucht das Plugin zu wenig. CREAM bleibt, weil es HQ schon gab: 4-fache Ueberabtastung, echte Eimer, laengere Interpolation.
