# MOUHVE-OVER: DSP-Architektur

## Signalweg

    Main ------> Fenster + FFT ---------------------------> x Gain pro Bin -> IFFT + Fenster -> Overlap-Add -> Output
                     |                                           ^
                     +-> Bandpegel (Überlappung) --+             |
    Sidechain -> Fenster + FFT -> Bandpegel -> Zieltiefe -> Attack/Release -> B-Spline über log. Frequenz

## Entscheidungen

| Thema | Wahl | Grund |
|---|---|---|
| Verfahren | STFT mit Gain pro Bin | Der Gain ist reell, also gibt es keine Phasendrehung. Eine dynamische EQ-Bank hätte keine Latenz, dreht aber beim Ducken die Phase |
| Fenster | 2048 Punkte bis 50 kHz, 4096 bis 100 kHz, darüber 8192 | Immer rund 43 ms. Kürzer trennt Kick und Bass unter 100 Hz nicht mehr |
| Überlappung | 8-fach, Schritt 5,3 ms bei 48 kHz | Feine Zeitschritte für Attack und Release |
| Fensterform | Hann bei Analyse und Synthese | Gegenüber Wurzel-Hann sanken die Artefakte im Test beim 110-Hz-Ton von -64 auf -74 dB, beim 60-Hz-Ton von -73 auf -82 dB |
| Bänder | 32 fest, logarithmisch von 25 Hz bis 18 kHz, Dreiecksfilter | Unten nie schmaler als 1,5 FFT-Bins je Seite |
| Interpolation | Kubischer B-Spline in dB | Glatt und ohne Überschwingen, dadurch kurze Filterantwort |
| Stereo | Ein gemeinsamer Detektor für beide Kanäle | Geduckt wird auf ganzer Breite, die Balance bleibt stehen. Link und Mid/Side sind bewusst entfallen |
| Mix | Im Spektrum | Dry und Wet haben dieselbe Phase |

## Detektor

1. Bandpegel in dB, ohne weitere Gewichtung.
2. **Örtlicher Bezug:** Jedes Band merkt sich seinen Spitzenpegel (fällt mit 3 dB/s, Untergrenze -50 dBFS) und misst sich an der lautesten Stelle in seiner Nähe. Der Einfluss einer lauten Stelle nimmt mit 3 dB je Oktave ab. So duckt ein leiser Sidechain genauso stark wie ein lauter, und laute Hi-Hats rechnen die Kick nicht leise. Bis Version 0.3 gab es einen gemeinsamen Bezug für alle Bänder: in einem Drumloop wurde die Kick dadurch nur mit 8 statt 13 dB abgesenkt.
3. Die Absenkung beginnt 42 dB unter dem Bezug und steigt gerade bis zur vollen Tiefe. So folgt sie dem Spektrum des Sidechains über die ganze Breite. Bis Version 0.3 waren es 30 dB mit S-Kurve, dadurch blieben die Höhen einer Stimme fast unberührt.
   Der Sidechain wird dafür um einen Schritt (5,3 ms) verzögert ausgewertet, sonst begänne das Ducking hörbar vor dem Schlag.
4. Gate zwischen -72 und -58 dBFS, damit Grundrauschen nichts auslöst.
5. **Überschneidung:** Bänder, in denen der Hauptkanal praktisch nichts hat, werden nicht bewegt.
6. Drei Frames Halten gegen Flattern bei tiefen Tönen, danach getrennte Glättung für Attack und Release in dB.

Bänder außerhalb von Low Cut, High Cut und Protect zählen nicht für den Bezug. Wer die Kick auf ihren Klick eingrenzt, bekommt dort die volle Tiefe.

## Echtzeit

- Speicher wird nur in `prepare()` angefordert. Der Test zählt Allokationen in der laufenden Engine: 0.
- Keine Locks. Anzeigedaten gehen über atomare Einzelwerte an die Oberfläche, die sie 40-mal pro Sekunde liest.
- Die Engine rechnet pro Sample in festen Schritten. Das Ergebnis ist unabhängig von der Blockgröße.

## Aufbau

- `Source/shared`: Look, Rahmen der Oberfläche, Presets, Textformate. Das COPYCOW-Gerät mit Reglern, Schaltern, LEDs und Display
- `Source/space`: MOUHVE-OVER (`dsp`, `plugin`, `gui`)
- `Tests`: Testprogramm, dazu Werkzeuge zum Rendern von WAVs und Standbildern
