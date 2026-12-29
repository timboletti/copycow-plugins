# Bedienung

**Gerät:** Werte stehen im Display über dem jeweiligen Regler. Klick auf einen Wert öffnet die Liste, schaltet um oder lässt dich eine Zahl eintippen. Doppelklick auf einen Regler setzt ihn zurück.
**RATE** (Time und LFO) stellt mit SYNC oben Notenwerte ein, mit SYNC unten Hertz.
**ON** ist der Bypass: leuchtet, wenn der Effekt an ist. Die acht LEDs zeigen, wie weit die Tonhöhe gerade verschoben ist.

**Farm:** Bei jedem Step federt das Stück Boden darunter, so stark wie der Pitch dort ist. GRID bestimmt die Zahl der Steps. FIELDS unten rechts im Display schaltet OFF, CALM oder LIVELY.

**Kurve:** Im Display: Doppelklick setzt oder löscht einen Punkt. Linie nach oben oder unten ziehen biegt sie. Rechtsklick: Stufe, umdrehen, spiegeln. Alt ignoriert das Raster. DRAW zeichnet frei, STEPS malt Stufen.

| Bereich | Regler | Wirkung |
|---|---|---|
| Kopf | CLEAN / TAPE | Clean behält das Timing. Tape ändert Tonhöhe und Tempo gemeinsam und setzt an jedem Zyklusanfang neu an |
| | Quality | siehe unten |
| Pitch | Range | Ausschlag der Kurve in ganzen Halbtönen, −48 bis +48. Negativ = auf den Kopf gestellt. Für kleinere Bewegungen Depth zurücknehmen |
| | Fine | feste Verstimmung, ±100 Cent |
| | Depth | Stärke der Kurve, negativ = auf den Kopf gestellt |
| | Motion | alle Bewegungen zusammen: Kurve, LFO, Humanize, Drift |
| | Scale snap | rastet auf Intervalle ein, gerechnet ab dem Originalton. Die Tonart des Materials wird nicht erkannt |
| Time | Rate, Feel, Length | Zykluslänge: Note, gerade/punktiert/triolisch, mal 1 bis 8. Bis 64 Takte |
| | Retrigger | Host: an die Songposition gekoppelt. Audio: jeder Anschlag startet die Kurve |
| | Every | Kurve nur in jedem 2., 4. oder 8. Zyklus (jeweils im letzten) |
| Envelope | Attack / Release | bremst die Bewegung weg von / zurück zur Originaltonhöhe |
| | Freeze | hält die Kurve an der aktuellen Stelle an |
| Voice | Formant | Stimmcharakter höher oder tiefer, der Ton bleibt |
| | Link | oben: Formanten wandern mit der Tonhöhe. Unten: die Stimme behält ihren Charakter, während der Pitch sich bewegt |
| Output | Drive | Röhrensättigung, wirkt nur auf das gepitchte Signal |
| Variation | Randomize | neue Kurve im Raster, ändert sonst nur den Seed |
| | Mutate | verbiegt stufenlos Timing, Intensität, Stufen und Richtung |
| | Lock | hält den Seed fest, das Ergebnis ist wiederholbar |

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
| MAP | Danach einen leuchtenden Regler anklicken, er wird das Ziel, auch RATE und DEPTH in der Schublade. Klick ins Display = Pitch, RANGE = DEPTH. Mit Umschalt kommen weitere Ziele dazu. Esc oder ein Klick daneben bricht ab |
| GRID | Tabelle: Spalten sind die Modulatoren, Zeilen die Ziele. Klick ins leere Feld = +40 %, ziehen ändert, Umschalt = fein, Doppelklick löscht |
| RANDOM | mischt 2 bis 5 Modulatoren neu. Regler bleiben stehen, GAIN bleibt außen vor |
| CLEAR | alle Stärken auf null, alle Schieber auf 100 %. Formen, Tempi und Ziele bleiben |

- HIT und DICE lösen am Anfang jedes Kurvendurchlaufs aus, mit Retrigger auf Audio bei jedem erkannten Anschlag.
- RATE, LENGTH und LFO RATE springen mit SYNC von Stufe zu Stufe und bleiben am Takt, ohne SYNC gleitet das Tempo.
- PITCH addiert bis ±12 Halbtöne auf die Kurve, mit dem Schieber bis ±48.
- Jeder Modulator kann Tempo und Stärke von jedem anderen bewegen, auch von sich selbst.
- Steht ein Regler am Anschlag, kann ihn die Modulation nur in eine Richtung bewegen.

**Presets:** Ein Klick auf den Presetnamen öffnet die Presets, nach Kategorien sortiert, die Pfeile blättern durch.

**Look:** LOOKS unten in der Mitte wählt 1 Metall, 2 Holz oder 3 Kuhfell. Die Wahl steht im Projekt, neue Instanzen starten mit der letzten Wahl.

**Fenstergröße:** SIZE − und +, Klick auf SIZE = Standardgröße 90 %. Passt das aufgeklappte Gerät nicht auf den Bildschirm, wird es kleiner und beim Zuklappen wieder so groß wie vorher.

**Tape-Stop:** Tape, Range 36 oder mehr. Ab −24 Halbtönen bremst das Band, bei −36 steht es.

| Quality | Latenz | Gut für |
|---|---|---|
| Low Latency | 12,5 ms | live, einstimmiges Material |
| Balanced | 26 ms | Standard, Drums, Bass, Vocals |
| High Quality | 243 ms | Akkorde, ganze Mixe, genaues Timing. Drive mit 4-fachem Oversampling, dadurch sauberer und bei viel Drive dunkler. Nur zum Mischen, nicht zum Einspielen |

Im Tape-Modus ist der Klang ohne Drive in allen drei Stufen gleich. Die Stufe bestimmt dort nur, wie viel Vorrat das Band beim Hochpitchen hat, bevor es springen muss.
