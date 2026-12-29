# Architektur

## Warum ein Instrument?

Live nimmt vor einem Instrument nur eigene MIDI-Effekte und Max-for-Live-Geräte an. Deshalb ist MOOSEQ ein VST3-Instrument mit MIDI-Ein- und -Ausgang und Stereo-Ausgang für den eingebauten Klang. In Ableton ist die VST3 die richtige Fassung, weil Live von AUs keinen MIDI-Ausgang anbietet. Für Logic gibt es dieselbe Quelle ein zweites Mal als MIDI-Effekt (`MooseqMidi`, ohne Audio-Busse, `JucePlugin_IsMidiEffect`); er lässt Räder, Pedale außer Sustain und Druck durch.

## Module

- `Source/Engine/` – reines C++, ohne JUCE und ohne UI
  - `HeldNotes` – gehaltener Akkord je Kanal, Sustain-Pedal, HOLD
  - `ArpEngine` – Raster, Swing, Transport, welcher Step wann spielt
  - `Herd` – die Musik als reine Funktion der Schrittnummer: Weg durch die Herde, Futter, WILD, Launen, KEEP
  - `Shaker` – MILK-SHAKE, je Schritt berechnet; `milkshake.h` kommt aus dem Design-Kit
  - `Presets.h` – Presets und RANDOM
  - `Voices.h` – eingebauter Klang
  - `NoteOutput` – einzige Stelle, die Noten ausgibt; jede Note bekommt genau ein Note-off
- `ShakeBank` – MILK-SHAKE-Presets
- `PluginProcessor` – Host-Anbindung, Parameter, Band und Herde, UNDO, MIDI-Clip, Speichern
- `PluginEditor`, `DeviceParts`, `HerdScreen`, `MilkshakeDrawer`, `MapOverlay` – Oberfläche

## Timing

Steps sitzen auf der Songposition des Hosts (Schritt n des Songs = Platz n mod 16, mit SKIP MUTED der n-te volle Platz), auf das Sample gerundet. Es gibt keine Systemtimer. Note-offs laufen auf einer eigenen musikalischen Uhr, die Sprünge ignoriert. Steht der Host, startet die erste Taste einen freien Takt im Host-Tempo. Wer bis zu 25 ms zu spät greift, bekommt den Step sofort.

## Zufall

Alles Zufällige folgt aus Startwert und Schrittnummer, dieselbe Songstelle klingt immer gleich. Wer dran ist, ergibt sich aus der Zahl der vollen Plätze seit Rundenanfang (ohne RESTART: seit Songanfang); leere Plätze verbrauchen niemanden. MEMORY sucht rückwärts die Runde, in der ein Platz zuletzt gewürfelt wurde, statt sich etwas zu merken. Das Notenraster im Display rechnet mit denselben Funktionen. KEEP bildet die Schrittnummer auf die festgehaltene Runde ab, damit wiederholt sich alles samt Launen.

DRUNK verschiebt Schritte auch nach vorn, auf ganzen Vierteln aber nur nach hinten. Sonst ginge am Anfang einer Songschleife die erste Note verloren.

Schnelle Bisse und Echos warten in einer Liste auf der musikalischen Uhr. Im Audio-Thread gibt es keine Allokationen und keine Locks; Band und Herde gelangen über atomare Werte dorthin.
