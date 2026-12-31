# CC MOOCHLA

Synthesizer im Geist des Buchla Music Easel (VST3 und AU, macOS), mit Patchkabeln.

- Bauen: `scripts/build_mac.sh --no-install` (Regeln in der README ganz oben). Besteht die AU Apples `auval` nicht, bricht der Bau ab und es entsteht kein Installer
- AU: Instrument, `aumu Moch Cpcw`. Codes und Parameter-IDs nie aendern
- `Source/Engine.h`: der ganze Klang, ohne JUCE. Oszillator, Falter und Gate mit vierfacher Abtastrate, 12 Stimmen. Dazu der Ring (`Ring`) und die Messung fuer Auto Gain (`Scout`)
- `Source/Processor.cpp`: `modulate` rechnet alle 32 Samples Kabel, CHEW und die Feder der Kuh aus. LOOP und Ring sitzen auf dem Sample
- Auto Gain: `Scout` spielt den Klang unhoerbar vor und misst ihn, im Hintergrund, beim Exportieren im Audio-Thread. Die Sicherung danach zieht nur runter. Ziel ist FIRST FOLD (-16,3)
- LOOP: aus dem Keyboard nur, solange eine Taste liegt. Aus der Oberflaeche bleibt der Ton liegen (`latch`), nach Stopp ist Ruhe (`awake`)
- Ring: am Songanfang und nach Spruengen zaehlt er vom Song aus. Steht der Song, spielt `preview` eine Runde
- `Walk` in `Source/Engine.h`: Weg durch den Ring mit WAY, START, STRAY und Variationsrad (`breakout`, haengt nur am Schritt, nicht an der Runde). Haengt nur von Runde und Schritt ab, `writeMidi` geht denselben Weg
- MILK-SHAKE: Ziele sind alle Regler (`Knob`) und dahinter STEPS, WAY, Rad und Tempo der Kabel (`Goal`). Neue Ziele kommen vor MOD1 RATE, deshalb rechnet `setStateInformation` alte Projekte um. Bei der naechsten Erweiterung dort eine weitere Stufe einbauen. Es passt nur noch ein Ziel (`kMaxOwn` 30).
- PATCH: Schieber = Tempo (`tloop` und so weiter, .75 klingt wie vor 1.3.0), Potis = Staerke (`aloop` und so weiter)
- UNDO: Schnappschuesse wie in HAY-HAT
- MILK-SHAKE: Die Schublade kommt aus TRI-MOO, Layout `design/layout_schublade.json`
- Noten wie in Ableton: MIDI 36 ist C1. Tasten transponieren den Ring, C2 ist normal
- LEVEL, SEQ und SYNC bleiben bei Presets und RANDOM stehen, die Folge im Ring kommt mit dem Preset
- `Source/Presets.h`: Projekte finden ihr Preset ueber den Namen, deshalb nichts umbenennen. Die Folge von FIRST FOLD ist Tims Lieblings-Riff und bleibt
- Keine Kuh-Deko auf der Platte (Tim, 29.12.2026): Kuh heisst hier verspielte Bedienung
- `Source/CowUi.*`: Geruest aus HAY-HAT. `design/`: Layout und `render_device.py` mit Schlitzen, Buchsen und Schieberkappen (`layout_kappen.json`)
- Mockup: Artifact "Copycow MOOCHLA Mockup", Seite Easel
- Platine unter der Plakette: `hood.h`, `hoodsound.h`, `arrowkeys.h`, `updatelamp.h` sind fuer alle Plugins gleich. Leiern je Stimme ueber `Engine::detune`, Waerme und Rauschen ganz am Ende, dahinter `LowCut` bei 25 Hz. Gehoert zum UNDO, nicht zu den Presets
- Pfeiltasten: `arrowkeys.h`. Jede Aenderung ruft `keyed()`, sonst verliert UNDO sie
- Ausgang: `kOutput` (-5 dB, Tim, 31.12.2026) steht hinter Auto Gain, Saettigung, Platine und Tiefschnitt. Lauter oder leiser nur dort, sonst aendert sich der Klang
- Cmd Z nicht abfangen, das gehoert der DAW

## CPU (geprueft 30.12.2026, Version 1.4.0)

- Nur der Klang, ohne Fenster, 48 kHz, ein Kern des Linux-Testrechners, clang -O3: vorher 7 bis 9 %, jetzt 6 bis 9 %, je nach Klang 15 bis 25 % weniger Rechenschritte. Auf Tims Mac nicht gemessen
- Schlanker: Sinus fuer vier Unterschritte zugleich (`sines`), `pow2` und `tangent` statt der Systemfunktionen, Filter vor dem Ausduennen links und rechts zugleich
- Alt gegen neu abgezogen, vier Klaenge bei 44,1, 48 und 96 kHz: Rest unter -120 dB
- Stimmen frueher abschalten spart kaum etwas und aendert den Klang, deshalb nicht gemacht
- Fenster: nur das Display, bewegte Schieber und Kabel werden neu gezeichnet, geschlossen nichts
- Kein Schalter SKIM, WHOLE, CREAM: Der Klang ist schon leicht, die vierfache Abtastrate gehoert zum Falten
