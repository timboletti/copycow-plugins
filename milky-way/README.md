# CC MILKY-WAY

Flaechen-Synthesizer (VST3 und AU, macOS). Pads from outer grass: jeder Ton ist eine Kopie der Kuh.

- Bauen: `scripts/build_mac.sh`, nur verpacken: `scripts/build_mac.sh --no-install`
- `ThirdParty/`: Klangkern von Emilie Gillet (Elements, MIT). Eigene Aenderungen sind mit `MILKY-WAY:` markiert
- `Source/MilkCore.*`: acht Stimmen, MOO, STRAY, HERD, BULL, Hall. 32 kHz in Bloecken zu 16 wie das Modul, danach Umrechnung auf den Host
- `Source/Processor.cpp`: Parameter und Presets. `Source/Trim.h`: welche Presets es gibt und ihre Lautheit, neu messen mit `CowTests trim`, aehnliche finden mit `CowTests proben`
- `Source/updatelamp.h`: Update-Lampe, in allen Plugins dieselbe Datei, nicht aendern
- `Source/Stage.h`: Display. `Source/Cow*`: Geruest, stammt aus TRI-MOO
- `design/`: Layouts fuer `render_device.py` aus dem Design-Kit

## CPU, geprueft am 30.12.2026 fuer 1.7.0

Gemessen mit `CowTests cpu` im Container (Prozent eines Kerns, Bild auf Retina-Groesse mit dem Software-Zeichner), 1.6.0 gegen 1.7.0:

| | vorher | nachher |
|---|---|---|
| Fenster offen, Stille | 121 | 10 |
| Fenster offen, 8 Toene | 110 | 38 |
| ohne Kuehe, Stille | 58 | 2 |
| Schublade dazu | 83 bis 126 | 16 |
| 8 Stimmen TONE, WIDE 50 % | 12 | 8 |
| Klang bei Stille | 1,7 | 0,3 |

- Das Geraetefoto wurde bei jedem Bild neu verkleinert. Jetzt haelt `cowui::Ready` es fertig in Bildschirmgroesse bereit, unter dem Display wird nichts gezeichnet
- Klingt nichts, zeichnet das Display 15 statt 30 Bilder je Sekunde, ohne Kuehe 5 (`Stage::pace`)
- `resonator.cc` rechnet vier Moden auf einmal, `ominous_voice.h` vier Filterwerte (markiert mit `COPYCOW:`)
- Nach einer Sekunde unter -120 dB schlaeft der Klang bis zur naechsten Note
- Abzug alt gegen neu ueber alle 90 Presets (`CowTests roh <datei>`): 74 bitgleich, die 16 mit DARK unter -73 dB
- SKIM, WHOLE, CREAM: nicht noetig, der Klang war nicht das Teure

## Gleicher Pegel, 31.12.2026 fuer 1.7.1

- `Trim.h`: dritte Zahl `down` = dB leiser fuer die 16 lauten Presets. Angewendet ganz am Ende von `processBlock`, hinter Platine und Tiefschnitt. LEVEL bleibt
- RANDOM, auch in der Schublade: `chordPeak` spielt den Akkord aus der Regel in sechs unhoerbaren Kopien, jede faengt woanders an, der lauteste Anschlag zaehlt. Ziel -3,6 dB
- Derselbe Klang schwankt von Anschlag zu Anschlag um 1 bis 3 dB. AUTO GAIN gehoert zur Messung dazu, ohne ihn kommt etwas anderes heraus
- Nachmessen: `CowTests laut`
