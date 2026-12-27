# Architektur

## Warum ein Instrument?

Live nimmt vor einem Instrument nur eigene MIDI-Effekte und Max-for-Live-Geräte an. Deshalb ist MOOSEQ ein VST3-Instrument mit MIDI-Ein- und -Ausgang und stummem Stereo-Ausgang. AU ist aus: Ableton bietet dort keinen MIDI-Ausgang.

## Module

- `Source/Engine/` – reines C++, ohne JUCE und ohne UI
  - `HeldNotes` – gehaltener Akkord je Kanal, Sustain-Pedal, HOLD
  - `ArpEngine` – Raster, Swing, Transport, welcher Step wann spielt
  - `Marbles` – Zufall in Runden: WILD, MEMORY, CHANCE
  - `Styles` – die Arten des ARP-Rads
  - `Shaker` – MILK-SHAKE, je Step berechnet; `milkshake.h` kommt aus dem Design-Kit
  - `Patterns` – fertige Pattern, RANDOM, Namen
  - `NoteOutput` – einzige Stelle, die Noten ausgibt; jede Note bekommt genau ein Note-off
- `PatternBank`, `ShakeBank` – Pattern und MILK-SHAKE-Presets, Speichern
- `PluginProcessor` – Host-Anbindung, Parameter
- `PluginEditor`, `DeviceParts`, `StepScreen`, `MilkshakeDrawer`, `MapOverlay` – Oberfläche

## Timing

Steps sitzen auf der Songposition des Hosts (Step n des Songs = Pattern-Step n mod 16, mit SKIP MUTED der n-te aktive Step), auf das Sample gerundet. Es gibt keine Systemtimer. Note-offs laufen auf einer eigenen musikalischen Uhr, die Sprünge ignoriert. Steht der Host, startet die erste Taste einen freien Takt im Host-Tempo. Wer bis zu 25 ms zu spät greift, bekommt den Step sofort.

## Murmeln

Jeder Step hat je Runde vier feste Zufallswerte. WILD ist die Schwelle, ab der ein Step rollt: Mehr WILD bringt weitere Murmeln dazu, statt alles neu zu mischen. MEMORY bestimmt, welche Werte in die nächste Runde mitgehen. Der Startwert liegt im Projekt; ab Play läuft dieselbe Folge.

Im Audio-Thread gibt es in der Engine keine Allokationen und keine Locks. Pattern gelangen über atomare Werte dorthin.
