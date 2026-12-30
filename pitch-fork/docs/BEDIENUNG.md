# Bedienung

**Gerät:** Name und Wert des Reglers unter der Maus stehen unten im Display. Doppelklick setzt ihn zurück, Rechtsklick lässt dich eine Zahl eintippen. Neben dem Display steht der Pegel am Eingang (IN) und am Ausgang (FX).
**ON** ist der Bypass: leuchtet, wenn der Effekt an ist.
**Leiste und MORE:** Was man einmal einstellt, liegt unten im Display. MORE öffnet die feineren Einstellungen, ein gelber Punkt heißt, dass dort etwas wirkt.

**Farm:** Bei jedem Step federt das Stück Boden darunter, so stark wie der Pitch dort ist. GRID bestimmt die Zahl der Steps. FIELDS unten rechts im Display schaltet OFF, CALM oder LIVELY.

**Kurve:** Im Display: Doppelklick setzt oder löscht einen Punkt. Linie nach oben oder unten ziehen biegt sie. Rechtsklick: Stufe, umdrehen, spiegeln. Alt ignoriert das Raster. DRAW zeichnet frei, STEPS malt Stufen.

| Bereich | Regler | Wirkung |
|---|---|---|
| Voice | Pitch | Ausschlag der Kurve in ganzen Halbtönen, −48 bis +48. Negativ = auf den Kopf gestellt |
| | Link | oben: Pitch und Formant drehen zusammen und behalten ihren Abstand, die Formanten wandern mit der Tonhöhe. Unten: die Stimme behält ihren Charakter |
| | Formant | Stimmcharakter höher oder tiefer, der Ton bleibt |
| Sound | Clean / Tape | Clean behält das Timing. Tape ändert Tonhöhe und Tempo gemeinsam und setzt an jedem Zyklusanfang neu an |
| | Drive | Röhrensättigung, wirkt nur auf das gepitchte Signal |
| Time | Rate, Sync, Smooth | Zykluslänge als Note oder in Hertz, Ecken abrunden |
| Mood | Drunk | torkelt um den Beat, schießt über das Ziel hinaus, trifft ab und zu daneben |
| | Stoned | spät, sackt ab, dumpfer, bleibt manchmal hängen |
| | Spaced out | springt eine Oktave hoch und schwebt zurück, links und rechts driften auseinander |
| Luck | Randomize | neue Kurve im Raster, ändert sonst nur den Seed |
| | Mutate | verbiegt stufenlos Timing, Intensität, Stufen und Richtung |
| Stereo | Offset, Spread | rechts folgt später, links gegen rechts verstimmt |
| Leiste | Feel, Length, Loop, Retrigger, Scale, Freeze, Quality | Quality siehe unten. Scale rechnet ab dem Originalton |
| More | Depth, Fine, Attack, Release | Anteil von Pitch, feste Verstimmung, Bremse weg vom und zurück zum Original |
| | Phase, Every, Thresh | Kurve verschieben, nur jeder 2., 4. oder 8. Zyklus, Schwelle für Retrigger Audio |
| | Amount, Steps, Seed, Lock seed | wie weit und womit gewürfelt wird |
| | Vibrato | Schwingung über der Kurve |
| | Humanize, Drift, Motion | kleine Ungenauigkeiten, Motion regelt alle Bewegungen zusammen |

## MILK-SHAKE

**MOD** unten rechts klappt rechts neben dem Gerät acht Modulatoren auf. Jeder bewegt einen Regler von selbst. Mit DEPTH in der Mitte ist er aus. Hell ist im Display, was am Ziel ankommt, matt die ganze Form.

| Was | Wirkung |
|---|---|
| Depth | Stärke. Nach links läuft die Bewegung umgekehrt |
| Schieber | 100 bis 400 %, vervielfacht DEPTH |
| Rate | Tempo. Bei FOLLOW und HIT die Ausklingzeit |
| Kurve anklicken | Form wählen |
| SYNC oder FREE anklicken | im Takt oder frei in Hertz |
| Zeit anklicken | Liste mit 30 Notenwerten |
| Gelben Namen anklicken | Ziel wählen |
| ON | Modulator aus- und einschalten, Einstellungen bleiben stehen. Ohne Wirkung startet der Klick mit +40 % |
| MAP | Danach einen leuchtenden Regler anklicken, er wird das Ziel, auch RATE und DEPTH in der Schublade. Klick in die Kurve = Pitch, weitere Ziele auf der Seite MORE. Mit Umschalt kommen weitere Ziele dazu. Weiß umrandet ist, was der Modulator schon bewegt, noch einmal klicken lässt es los. CLEAR oben im Display leert ihn. Esc oder ein Klick daneben bricht ab |
| X neben MAP | leert nur diesen einen Modulator |
| GRID | Tabelle: Spalten sind die Modulatoren, Zeilen die Ziele. Klick ins leere Feld = +40 %, ziehen ändert, Umschalt = fein, Doppelklick löscht |
| RANDOM | mischt 2 bis 5 Modulatoren neu. Regler bleiben stehen, GAIN bleibt außen vor |
| CLEAR | alle Stärken auf null, alle Schieber auf 100 %. Formen, Tempi und Ziele bleiben |

- HIT und DICE lösen am Anfang jedes Kurvendurchlaufs aus, mit Retrigger auf Audio bei jedem erkannten Anschlag.
- RATE, LENGTH und LFO RATE springen mit SYNC von Stufe zu Stufe und bleiben am Takt, ohne SYNC gleitet das Tempo.
- PITCH addiert bis ±12 Halbtöne auf die Kurve, mit dem Schieber bis ±48.
- Jeder Modulator kann Tempo und Stärke von jedem anderen bewegen, auch von sich selbst.
- Steht ein Regler am Anschlag, kann ihn die Modulation nur in eine Richtung bewegen.

**Presets:** Ein Klick auf den Presetnamen öffnet die Presets, nach Kategorien sortiert, die Pfeile blättern durch.

**Pfeiltasten:** Regler oder Schieber anklicken, dann Pfeil hoch und runter, mit Shift feiner. PITCH geht in Halbtönen, RATE im Takt von Note zu Note.

**Unter der Plakette:** Maus auf die COPYCOW-Plakette, darunter liegt eine Platine. CLEAN lässt alles, wie es ist, ANALOG ist wärmer und etwas ungenau, BARN FIND leiert und klingt dumpf. NOISE gibt Rauschen dazu, das der Musik folgt.

**Look:** LOOKS unten in der Mitte wählt 1 Metall, 2 Holz oder 3 Kuhfell. Die Wahl steht im Projekt, neue Instanzen starten mit der letzten Wahl.

**Fenstergröße:** SIZE − und +, Klick auf SIZE = Standardgröße 90 %. Passt das aufgeklappte Gerät nicht auf den Bildschirm, wird es kleiner und beim Zuklappen wieder so groß wie vorher.

**Tape-Stop:** Tape, Pitch 36 oder mehr. Ab −24 Halbtönen bremst das Band, bei −36 steht es.

| Quality | Latenz | Gut für |
|---|---|---|
| Low Latency | 12,5 ms | live, einstimmiges Material |
| Balanced | 26 ms | Standard, Drums, Bass, Vocals |
| High Quality | 243 ms | Akkorde, ganze Mixe, genaues Timing. Drive mit 4-fachem Oversampling, dadurch sauberer und bei viel Drive dunkler. Nur zum Mischen, nicht zum Einspielen |

Im Tape-Modus ist der Klang ohne Drive in allen drei Stufen gleich. Die Stufe bestimmt dort nur, wie viel Vorrat das Band beim Hochpitchen hat, bevor es springen muss.
