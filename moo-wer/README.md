# CC MOO-WER

Glaettet Resonanzen (VST3 und AU, macOS), in der Art von oeksound Soothe. Kein fremder Code.

- Bauen: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Effekt, `aufx Mowr Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: Klang. Eine FFT hoert nur zu (150 Baender, 40 Hz bis 16 kHz) und vergleicht jedes Band mit seiner Umgebung und den Nachbarspitzen, damit Obertoene keine Resonanz sind. Aus der Kurve wird ueber das Cepstrum ein minimalphasiges Filter, links und rechts dasselbe
- Normal: ueberlappende Stuecke, 1024 Samples Latenz (bei 96 kHz 2048), in allen drei Stufen gleich. LIVE: dasselbe Filter als FIR im Zeitbereich, 0 Samples
- `Source/Processor.cpp`: Parameter und Presets. `Source/Panel.h`: alles, was man sieht. `Source/Editor.cpp`: Fenster
- SOFT haengt nicht am Pegel, HARD schon. Beim Umschalten auf HARD stellt sich die Linie nach dem Klang (`fitLine`)
- BYPASS gleicht die Lautheit an (K-Kurve, etwa drei Sekunden). Der Bypass der DAW tut das nicht
- QUALITY, LIVE, COW und das Tempo des Bildes sind keine Parameter, stehen aber im Projekt. Presets fassen sie nicht an
- `hood.h`, `hoodsound.h`, `updatelamp.h`, `history.h`, `arrowkeys.h` sind fuer alle Plugins gleich. BARN FIND leiert hier auf dem ganzen Signal
- Kein MILK-SHAKE (Tim, 30.12.2026)

## CPU
Gemessen am 30.12.2026 auf einem Linux-Rechner mit der einfachen FFT von JUCE, ein Kern, 48 kHz: SKIM 2,0 %, WHOLE 4,4 %, CREAM 8,5 %, bei Stille um 1 %.
LIVE kostet etwa so viel wie die normale Rechnung. Auf dem Mac rechnet Apples FFT, das sollte weniger sein.
SKIM und CREAM unterscheiden sich in der Schrittweite des Filters (512, 256, 128 Samples), SKIM hoert ausserdem mit einem statt zwei Fenstern zu.
