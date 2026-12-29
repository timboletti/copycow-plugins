# Architektur und DSP

## Signalweg

    Host-Position -> ModulationEngine -> Halbtöne L/R pro Sample -> Pitchverhältnis -> Voice (Engine + Dry + Neutralblende) -> Formant -> Drive -> Dry/Wet -> Gain
    Kurve (GUI)   -> Triple Buffer (ohne Sperre) ----^

- Die Modulation kennt keine Pitch-Engine. Sie rechnet alle 8 Samples und interpoliert dazwischen.
- Pitchverlauf und Dry-Signal werden um genau die gemeldete Latenz verzögert. Nach dem Latenzausgleich des Hosts liegt die Kurve exakt im Takt.
- Alle Engines werden in `prepareToPlay` angelegt, es rechnet nur die aktive. Beim Umschalten läuft die neue unhörbar warm und wird in 20 ms übergeblendet.
- Steht der Pitch auf 0, kommt das Original bitgenau durch.

## Vergleich der Verfahren (48 kHz)

Reinheit = Energie auf den Sollfrequenzen gegen den Rest, höher ist besser. Kurvenfehler = Abweichung bei ±12 Halbtönen Sinus-Modulation.

```
engine | sine+7 | chord +7/-5/+12/-12 dB | bass +7/-5 dB | Latenz ms (0/+5/-5) | Hit-Breite ms | LFO1/2/4 Hz Fehler ct | Step ct
tape_hermite   | -17.5 |   0.8  90.9  -4.5  34.4 |  -9.0 110.2 |     0     0     0 |    0    0    0 |     0     0     0     0
tape_sinc      | -17.5 |   0.8  99.1  -4.5  34.4 |  -9.0 106.4 |     0     0     0 |    0    0    0 |     0     0     0     0
dual_40ms      |  17.2 |   7.4  35.2  -3.6   8.3 |  14.7  32.3 |    22    22    22 |    7   17   14 |    14    13    13     4
splice_ll      |  42.0 |   7.4  11.5   1.2   9.8 |  49.5  57.0 |    13     4     6 |    7    9   10 |     0     0     0     0
splice_bal     |  39.8 |  19.2  22.8  18.3  20.4 |  47.8  58.6 |    28     3    13 |    7    7   10 |     0     0     0     0
splice_70      |  42.5 |  19.9  23.5  19.5  20.9 |  48.5  60.0 |    38    14    66 |    7    6   10 |     0     0     0     0
splice_50c     |  39.8 |  19.5  23.0  18.9  20.5 |  46.1  59.8 |    28     4    10 |    7    7   10 |     0     0     0     0
splice_ll2     |  42.7 |   7.8  14.3   3.5  10.6 |  50.9  57.0 |    14     2    22 |    7    8    9 |     0     0     0     0
sig_50_12      |  51.8 |  10.2   7.9   8.9   9.4 |   5.8  10.4 |    64    64    64 |    7    6    8 |     6    17    49     5
sig_120_30     |  51.5 |  29.8  34.5  22.5  26.4 |  38.0  27.7 |   152   152   152 |    7    7    8 |    24    47   105     1
sig_120_15     |  72.5 |  19.9  24.5  17.4  23.0 |  19.1  26.1 |   137   137   137 |    7    6    9 |     9    37    72     2
hyb_50_12      |  55.6 |  10.0   9.6   3.9  17.9 |   7.2  15.1 |    65    55    77 |    7    6    9 |     0     0     0     0
hyb_80_20      |  58.6 |  18.9  24.8  15.5  35.2 |  13.4  14.5 |   102    87   122 |    7    6    9 |     0     0     0     0
hyb_100_25     |  52.1 |  23.1  37.5  17.3  38.5 |  18.9  37.8 |   127   108   152 |    7    6    9 |     0     0     1     0
hyb_160_40     |  49.2 |  27.1  54.4  33.2  49.4 |  53.6  55.3 |   202   172   242 |    7    7    9 |     0     0     1     0
hyb_120_30     |  50.2 |  21.7  51.1  22.1  49.4 |  29.5  55.3 |   152   129   182 |    7    7    9 |     0     0     0     0
hyb_120_15     | 106.2 |  16.9  18.0  13.8  39.4 |  16.7  14.5 |   137   118   162 |    7    6    9 |     0     0     0     0
rb_live_short  |  66.1 |  29.6  25.8  18.8  18.3 |  45.0  18.8 |    56    63    64 |    7    8   11 |    39   100   313     0
rb_live_medium |  66.1 |  29.4  25.5  18.8  18.3 |  45.1  18.9 |    67    75    76 |    7    9   10 |    57   142   315     0
```

CPU in Prozent eines Kerns (Mittel) und Lastspitze bei 64er-Puffer, gemessen auf einem Linux-Server:

```
dual_40ms 0.22 2.2
hyb_100_25 2.02 7.8
hyb_120_15 3.75 16.7
hyb_120_30 2.55 12.6
hyb_160_40 2.16 15.5
hyb_50_12 1.93 8.1
hyb_80_20 1.97 9.4
rb_live_medium 9.32 204.3
rb_live_short 8.70 167.1
sig_120_15 2.54 7.6
sig_120_30 1.38 12.0
sig_50_12 1.25 8.3
splice_50c 0.34 36.2
splice_70 0.52 43.3
splice_bal 0.35 28.7
splice_ll 0.30 5.9
splice_ll2 0.25 8.3
tape_hermite 0.09 2.1
tape_sinc 0.61 2.8
```

`tape_*` läuft bei Dauer-Hochpitch leer, deshalb die negativen Werte. Das ist die Grenze jedes Varispeed in Echtzeit. `rb_live_*` meldete im Test wiederholt fehlende Samples bei schnellen Pitchwechseln.

## Entscheidung

| Modus | Verfahren | Grund |
|---|---|---|
| Low Latency, Balanced | Zeitbereich, WSOLA-Prinzip: sample-genauer Lesekopf, periodengerechte Sprünge per Korrelation | folgt der Kurve ohne messbaren Fehler, unter 1 % CPU |
| High Quality | Hybrid: Signalsmith Stretch dehnt nur die Zeit, ein Sinc-Lesekopf macht die Tonhöhe | Akkorde deutlich sauberer. Übliche Phase-Vocoder-Shifter verschmieren schnelle Kurven (24 bis 105 Cent Fehler), der Hybrid nicht |
| Tape | derselbe Lesekopf ohne Sprünge, Neuansatz am Zyklusanfang | echtes Bandverhalten, bleibt trotzdem im Takt |

Der Hybrid führt eine Zeitabbildung mit (siehe `HybridEngine.cpp`), damit der Inhalt unabhängig vom Pitch immer gleich alt ist.

## Formant und Drive

- **Formant:** Die Klanghüllkurve wird alle 5 ms per Cepstrum geschätzt, die Glättung passt sich der Tonhöhe an. Das Filter ist minimalphasig, deshalb kommt keine Latenz dazu. Im Test mit künstlichen Vokalen trafen +5 Halbtöne auf 4,9 und −7 auf −5,8. Mit Link aus blieben die Formanten bei Pitch −5 und +7 auf 0,1 Halbtöne genau stehen. CPU etwa 2,5 % eines Kerns bei 48 kHz, nur wenn aktiv.
- **Drive:** asymmetrische tanh-Kennlinie mit Antiderivative-Antialiasing, keine Latenz, unter 1 % CPU.
- **Drive in High Quality:** dieselbe Kennlinie bei 4-facher Rate (zwei linearphasige Halbbandstufen, rund 90 dB Sperrdämpfung) plus ADAA. Nur der verzerrte Anteil läuft durch die Filter, Dry und Original werden passend verzögert: 70 Samples zusätzlich, fest, auch bei Drive 0. Gemessen bei 48 kHz, 7 kHz Sinus, Drive 70 %: Aliasing -95 dB statt -35 dB. Der normale Drive hebt laute Höhen als Nebenwirkung von ADAA an, das fällt hier weitgehend weg: bei viel Drive klingt es dunkler. Rund 2 % CPU.

## MILK-SHAKE

`Source/dsp/milkshake.h` ist die unveränderte gemeinsame Copycow-Datei. Der Kern wertet sie alle 32 Samples aus. Ziele, die auf das fertig gepitchte Signal wirken (Formant, Drive, Mix, Level), werden um die Latenz verzögert, damit sie im Takt sitzen. Ohne Modulation wird der alte Rechenweg benutzt: 48 Einstellungen lieferten bitgleiche Ergebnisse wie 1.2.1.

Parameter: `mod1Shape`, `mod1Rate`, `mod1Depth`, `mod1Target`, `mod1Sync`, `mod1On`, `mod1Range` und `mod1To<Ziel>` für die Tabelle, jeweils 1 bis 8. Die Reihenfolge der Ziele darf sich nicht ändern, sonst verrutschen Automationen. Neue eigene Ziele kommen vor MOD1 RATE.

Seit 1.14.0 gibt es DRUNK, STONED und SPACED OUT (`drunk`, `stoned`, `spaced`, 0 bis 100). Sie rechnen in `ModulationEngine`: `target` verschiebt die Stelle in der Kurve und setzt Oktavsprünge, `sway` schwankt hinter dem Einrasten, `stagger` ist Trägheit und Feder hinter der Hüllkurve. STONED legt in `PitchForkCore` zusätzlich zwei Tiefpässe auf die gepitchte Stimme. Bei 0 läuft alles bitgenau wie vorher. Die drei stehen in `ModTarget` vor den Modulator-Zielen, Projekte und Presets speichern Ziele als Namen.

Seit 1.13.0 (Projektversion 4) gibt es 30 statt 16 Notenwerte, und jeder Modulator kann jeden bewegen. `migrateToV4` rechnet ältere Projekte und Presets beim Laden um: `modnRate` bei SYNC, Ziel NEXT RATE und NEXT DEPTH, `modnToNextRate` und `modnToNextDepth`. Gegentest mit 229 Projekten aus 1.12.0: 214 bitgleich. Anders klingen nur Projekte, in denen NEXT RATE einen Modulator im Takt bewegt, weil er durch die längere Liste springt.

Gehäuse der Schublade: `design/schublade.json` und `design/schublade.py`.

## Bekannte Grenzen

- Low und Balanced: Anschläge können bei verschobener Tonhöhe bis etwa 16 bzw. 20 ms wandern. High: etwa 2 ms.
- Akkorde klingen in Low Latency bei großen Sprüngen rau. Dafür ist High Quality da.
- High Quality: über +12 Halbtönen schweben Töne leicht (bis etwa 30 Cent bei tiefen Tönen und +24). Unter −12 Halbtönen kommt der Inhalt vorübergehend etwas später.
- High Quality braucht beim Hochpitchen mehr CPU: auf dem Testserver 3 % bei +12, 13 % bei +24, 60 % bei dauerhaft +48 Halbtönen. Für so extreme Sprünge Balanced nehmen (unter 1 %).
- Tape pitcht nur so lange fließend hoch, wie der Vorrat reicht (Latenz des Modus), danach springt es wie Clean.

## Bewusst nicht in 1.0

- **MIDI-Trigger:** AU-Effekte mit MIDI sind ein eigener Plugin-Typ, den nicht jeder Host anbietet. Audio-Trigger deckt den Hauptfall ab.
- **MIDI Learn, Motion Recorder:** Das leisten Hosts bereits über Mapping und Automation, alle Regler sind automatisierbar.
- **Transient Protection:** Ein kurzer Rücksprung auf Originaltonhöhe pro Anschlag wäre selbst als Sprung hörbar. Braucht erst Hörtests.
- **CLAP:** über clap-juce-extensions nachrüstbar.
