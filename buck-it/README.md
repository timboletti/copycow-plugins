# CC BUCK-IT

Kick-Drum-Instrument (VST3 und AU, macOS), acht Schaltungen, ohne MILK-SHAKE.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`. Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Bukt Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. 4- oder 8-fache Abtastrate in 64 Bit, bei DRAG WAV 16-fach, erst am Ende ein linearphasiges Filter zurueck
- Keine Latenz: die Engine rechnet 21 Samples voraus und merkt sich je Sample ihren Zustand. Kommt eine Note, geht es zurueck und das Stueck entsteht neu. Neue Zustaende gehoeren deshalb in `State` oder `Voice`, sonst stimmen sie nach dem Ruecksprung nicht
- PUNCH loest ein Diodenpaar je Schritt mit Newton, MOO den Schwingkreis der 808 mit seinem Seufzer, HOOF kommt aus Plaits (MIT)
- Verlauf von Tonhoehe und Pegel (`sweepAt`, `levelAt`, `bend`) ist an echten Kicks gemessen: erst sehr schnell, dann langsam, und der Pegel steht laenger, bevor er faellt
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen
- `Source/CowUi.*`: Geruest aus MOO-BIUS, ohne Schublade. Die Raeder sind `Assets/nase.jpg` und `nase2.jpg`, je 7 x 7 Bilder von -105 bis 105 Grad
- Lautstaerke: `level` ist der Regler LEVEL. `out` (in der DAW Trim) gleicht die Presets untereinander an und hat keinen Regler mehr, alte Projekte brauchen ihn
- `design/`: Layouts fuer `render_nase.py`, Holz `eibe`, Fell `telemark`
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, `history.h`, `arrowkeys.h`, `updatelamp.h` sind in allen Plugins gleich, nicht hier aendern. Das Leiern geht als `Engine::lean` auf die Tonhoehe. Dahinter gleicht `MakeUp` die Lautheit aus, `LowCut` nimmt alles unter 16 Hz weg

## CPU

Geprueft am 30.12.2026, 48 kHz, in Prozent eines Kerns auf dem Testrechner: WHOLE (4-fach) im Mittel 2.1, hoechstens 3.3.
CREAM (8-fach) im Mittel 3.8, hoechstens 5.9. Stille 0.2. Der Klang war schon in 1.1.2 schlanker gerechnet.
- CREAM bleibt: Spiegelfrequenzen gegen 16-fach im Mittel 12 dB leiser als bei WHOLE, bei viel DRIVE am deutlichsten
- Kein SKIM: WHOLE liegt schon unter 5 %
- Parameter `hq`: aus = WHOLE, an = CREAM, neue Instanzen starten wie bisher mit CREAM
- Das Display zeichnet nur noch, wenn sich etwas bewegt, die ruhig stehende Kuh mit halber Bildrate

## Gemessene Kurven

`Source/Curves.h` haelt je Kick Tonhoehe und Lautstaerke als Punkte. TRACED sind 20 echte Kicks, CROSSBRED 40 Mischungen aus je zwei davon.
Abweichung zum Vorbild im Mittel 0.7 dB in der Lautstaerke und 0.2 Halbtoene in der Tonhoehe. Der Parameter `curve` merkt sich die Nummer, darum die Reihenfolge
nie aendern, nur hinten anhaengen (hoechstens 127). Kurven laufen bei SKIN, PUNCH, HARD, METAL und DUST, die anderen Schaltungen haben ihren eigenen Verlauf.
`mix` ist DRY/WET, `kTrim` sind die 3 dB ganz am Ausgang.
