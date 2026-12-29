# Installation

**Installer:** `CC PITCH-FORK 1.14.0 Installer.pkg` öffnen. Danach die DAW neu scannen lassen.

**Von Hand:**
- `CC PITCH-FORK.vst3` nach `/Library/Audio/Plug-Ins/VST3`
- `CC PITCH-FORK.component` nach `/Library/Audio/Plug-Ins/Components`

Bis Version 1.5.1 hieß das Plugin `COPYCOW PITCHFORK`. Diese alten Dateien aus beiden Ordnern löschen, sonst erscheint es doppelt. Alte Projekte finden die neue Datei von selbst.

Das Plugin ist nicht bei Apple beglaubigt (dafür ist ein kostenpflichtiges Apple-Entwicklerkonto nötig). Auf fremden Macs blockiert macOS deshalb zunächst den Installer: einmal versuchen zu öffnen, dann Systemeinstellungen > Datenschutz & Sicherheit > „Trotzdem öffnen“.

Eigene Presets liegen in `~/Library/Audio/Presets/Copycow/COPYCOW PITCHFORK`. Darf das Plugin dort nicht schreiben, nimmt es `~/Library/Application Support/Copycow/COPYCOW PITCHFORK`.
