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
