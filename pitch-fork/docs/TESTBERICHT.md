# Testbericht 1.3.0

1.15.0 (31.12.2026): alle Tests neu gelaufen, 486 DSP-Prüfungen und die Plugin-Tests auf zwei Bildschirmgrößen ohne Fehler. 242 Projekte gegen 1.14.0 verglichen, größter Unterschied −122 dB. CPU: siehe README.

1.4.0 und 1.5.0 ändern nur Oberfläche und Presets. Dafür liefen die Plugin-Tests neu, der Rest stammt von 1.3.0. Für 1.5.0 zusätzlich: 17 Projekte und Presets aus 1.4.0 geladen, Ausgang bitgleich. Alle 420 Presets auf Pegel und Wirkung geprüft.

Umgebung: Linux x86-64, Clang 18 und GCC 13. Version 1.0.0 wurde am 25.12.2026 auf macOS gebaut, dort bestanden alle Tests und Apples auval. 1.2.1 wurde dort am 26.12.2026 gebaut, 1.3.0 noch nicht. Das Build-Skript führt dieselben Tests und zusätzlich Apples `auval` auf dem Mac aus.

| Prüfung | Ergebnis |
|---|---|
| DSP-Tests | 352 bestanden |
| Plugin-Tests (State, Presets, Undo, Latenz, Mono/Stereo, Editor, MILK-SHAKE) | bestanden |
| pluginval 1.0.4, VST3, Strenge 10, 44,1 bis 96 kHz, Puffer 32 bis 1024 | bestanden |
| AU | 1.0.0 mit auval bestanden, 1.3.0 prüft das Build-Skript auf dem Mac |

Die DSP-Tests decken ab: bitgenaue Neutralstellung bei 44,1 bis 192 kHz, keine Speicheranforderung im Audio-Thread, Tonhöhe von −24 bis +24 Halbtönen, Kurvenlage im Takt, Timing der Anschläge, wechselnde Puffergrößen, Transportsprünge, Moduswechsel während der Wiedergabe, defekte Eingangswerte, Dauerlauf über 3 Minuten.

MILK-SHAKE zusätzlich: alle Formen und Ziele, Lage im Takt in allen Qualitätsstufen, keine Knackser, unabhängig von der Puffergröße, Stärke null = bitgleich zu ohne.

## CPU (ohne MILK-SHAKE, gemessen mit 1.2.0, Prozent eines Kerns, Puffer 512, Linux-Server)

| Sample-Rate | Modus | Qualität | Latenz | CPU |
|---|---|---|---|---|
| 44100 | clean | low | 12.5 ms | 0.75 % |
| 44100 | clean | balanced | 26.0 ms | 0.79 % |
| 44100 | clean | high | 242.2 ms | 2.44 % |
| 44100 | tape | low | 12.5 ms | 0.70 % |
| 44100 | tape | balanced | 26.0 ms | 0.71 % |
| 44100 | tape | high | 242.2 ms | 0.61 % |
| 48000 | clean | low | 12.5 ms | 0.83 % |
| 48000 | clean | balanced | 26.0 ms | 0.80 % |
| 48000 | clean | high | 242.0 ms | 2.40 % |
| 48000 | tape | low | 12.5 ms | 0.77 % |
| 48000 | tape | balanced | 26.0 ms | 0.76 % |
| 48000 | tape | high | 242.0 ms | 0.67 % |
| 96000 | clean | low | 12.5 ms | 1.58 % |
| 96000 | clean | balanced | 26.0 ms | 1.52 % |
| 96000 | clean | high | 241.0 ms | 4.99 % |
| 96000 | tape | low | 12.5 ms | 1.49 % |
| 96000 | tape | balanced | 26.0 ms | 1.49 % |
| 96000 | tape | high | 241.0 ms | 1.36 % |
