# Architektur

## Warum ein Instrument?

Live nimmt vor einem Instrument nur eigene MIDI-Effekte und Max-for-Live-Geräte an. Deshalb ist MOOSEQ ein VST3-Instrument mit MIDI-Ein- und -Ausgang und Stereo-Ausgang für den eingebauten Klang. In Ableton ist die VST3 die richtige Fassung, weil Live von AUs keinen MIDI-Ausgang anbietet. Für Logic gibt es dieselbe Quelle ein zweites Mal als MIDI-Effekt (`MooseqMidi`, ohne Audio-Busse, `JucePlugin_IsMidiEffect`); er lässt Räder, Pedale außer Sustain und Druck durch.

## Module

- `Source/Engine/` – reines C++, ohne JUCE und ohne UI
  - `HeldNotes` – gehaltener Akkord je Kanal, Sustain-Pedal, HOLD
  - `ArpEngine` – Raster, Swing, Transport, welcher Step wann spielt
  - `Herd` – die Musik als reine Funktion der Schrittnummer: Weg durch die Herde, Futter, WILD, Launen, KEEP
  - `Shaker` – MILK-SHAKE, je Schritt berechnet; `milkshake.h` kommt aus dem Design-Kit
  - `Presets.h` – Presets und RANDOM mit den Rezepten von STYLE (`cook`)
  - `Voices.h` – eingebauter Klang
  - `NoteOutput` – einzige Stelle, die Noten ausgibt; jede Note bekommt genau ein Note-off
- `ShakeBank` – MILK-SHAKE-Presets
- `PluginProcessor` – Host-Anbindung, Parameter, Band und Herde, UNDO, MIDI-Clip, Speichern
- `PluginEditor`, `DeviceParts`, `LadderScreen`, `MilkshakeDrawer`, `MapOverlay` – Oberfläche

## Timing

Steps sitzen auf der Songposition des Hosts (Schritt n des Songs = Platz n mod 16, mit SKIP MUTED der n-te volle Platz), auf das Sample gerundet. Es gibt keine Systemtimer. Note-offs laufen auf einer eigenen musikalischen Uhr, die Sprünge ignoriert. Steht der Host, startet die erste Taste einen freien Takt im Host-Tempo. Wer bis zu 25 ms zu spät greift, bekommt den Step sofort.

## Muster

Eine Runde sind 16 Plätze. `bars` Runden mit je `split` Teilen bilden das Muster, `partOf` und `figureOf` liefern Teil und Figur. Die Figur des ersten Teils ist der Parameter `order`, die übrigen liegen im Projekt. `order` hat 17 Stellungen: auf jeder zweiten sitzen die neun Figuren aus 1.2, damit alte Automation weiter passt, dazwischen die neuen.

SHUFFLE, STROLL und SPLIT mit DICE hängen vom Ton davor ab. `Memory` spielt sie deshalb für jeden Schritt ab einer festen Stelle (vier bis acht Runden vorher) durch, statt sich etwas zu merken. So klingt auch hier jede Songstelle immer gleich.

STUTTER und das Malen bilden die Schrittnummer auf die letzten Schritte oder die laufende Runde ab, danach geht es im Takt weiter.

## Alte Projekte

`MooseqProcessor::convert` rechnet Projekte vor 1.3 um: Schalter zu Reglern (an = 50 % plus die Hälfte von WILD, das entspricht genau der alten Stärke), Notenwerte und NEXT-Ziele von MILK-SHAKE. `steady` (erster Ton bleibt exakt) ist dort aus, damit sie klingen wie vorher.

## Zufall

Alles Zufällige folgt aus Startwert und Schrittnummer, dieselbe Songstelle klingt immer gleich. Wer dran ist, ergibt sich aus der Zahl der vollen Plätze seit Rundenanfang (mit RESTART BAR: seit Anfang des Teils, mit RESTART LOOP: seit Songanfang); leere Plätze verbrauchen niemanden. MEMORY sucht rückwärts die Runde, in der ein Platz zuletzt gewürfelt wurde, statt sich etwas zu merken. Die Leiter im Display rechnet mit denselben Funktionen. KEEP bildet die Schrittnummer auf die festgehaltene Runde ab, damit wiederholt sich alles samt Launen.

DRUNK verschiebt Schritte auch nach vorn, auf ganzen Vierteln aber nur nach hinten. Sonst ginge am Anfang einer Songschleife die erste Note verloren.

Schnelle Bisse und Echos warten in einer Liste auf der musikalischen Uhr. Im Audio-Thread gibt es keine Allokationen und keine Locks; Band und Herde gelangen über atomare Werte dorthin.
