# Was beim naechsten Update mit hinein soll

Neue Regeln von Tim, die noch nicht in jedem Plugin stecken. **Vor jedem Update hier nachsehen**, die offenen Punkte
des Plugins mit erledigen und den Namen dann aus der Liste loeschen. Nichts extra dafuer bauen und keine Klangtests dafuer.
Trifft ein Punkt auf das Plugin nicht zu oder steckt er schon drin: Namen einfach loeschen.
Kommt eine neue Regel dazu, bekommt sie hier einen Abschnitt mit allen Plugins, die sie noch brauchen.

Genaueres steht in `project/designpack/DESIGN.md` im Artifact "Copycow Plugins Design"
(https://claude.ai/artifact/1QomqYRYk32Q9LtCZVE8Q5), jeweils im genannten Abschnitt.

## Schalter fuer Animationen

Kleiner, dezenter An/Aus-Schalter nahe am Display, Schieber oder Wippe. Aus haelt nur die Deko an, Kurven, Schritte und
Pegel laufen weiter. Platz und Form ueberlegt sich jedes Plugin selbst.
**Erst Tim ein Mockup am echten Geraet zeigen, an und aus, und fragen, ob es so gut ist. Dann einbauen.**
Kit-Abschnitt: "Schalter fuer Animationen".

Offen: mouh-saic

## Hinweise beim Drueberfahren

Jedes Bedienelement erklaert beim Hover kurz und auf Englisch, was man hoert. Am Code pruefen, nicht aus dem Namen raten.
Vorhandene Hinweise mit pruefen. Tim muss die Texte nicht vorher sehen, nur melden, wenn ein Regler etwas anderes tut,
als Name oder Anleitung versprechen. Kit-Abschnitt: "Hinweise beim Drueberfahren".

Offen: mouh-saic

## Zwei Schrauben je Platte, Schilder auf den Platten

Je Platte nur noch zwei Schrauben: unten links und oben rechts. Jede Platte bekommt oben links ein kleines schwarzes
Schild, das sagt, wozu sie da ist, und mehr Luft zwischen Schild, Regler und Schrift. Dafuer muss das Gehaeuse neu
gerendert werden. Vorlage: MOO-BIUS 1.2.1, Schild in `CowEditor::tag` (`moo-bius/Source/CowUi.cpp`).
Aendert sich dabei die Aufteilung, erst Tim ein Mockup zeigen. Kit-Abschnitt: "Schilder auf den Platten".

Offen: mouh-saic

## MILK-SHAKE nach dem neuen Standard

Seit 28.12.2026 gilt die Schublade aus LACTIC-ACID 1.3.0: klappt nach rechts auf, MOD liegt quer, hohe Kurven, ON, MAP,
Ziel und Form in einer Zeile, 30 Notenwerte wie in Ableton und ein paar krumme, jeder Modulator bewegt RATE und DEPTH von
jedem, auch Laengen wie STEPS sind Ziele. Der Schieber 100 bis 400 % steht senkrecht direkt neben DEPTH, RATE links
hinter einer feinen Linie, die kleinen Bleche haben keine Schrauben. **Alte Projekte dabei umrechnen**, Muster:
`AcidProcessor::convert` (`lactic-acid/Source/Processor.cpp`). Vorlage: `lactic-acid/Source/CowUi.cpp`, `CowCore.h`,
`milkshake.h`, Layout `lactic-acid/design/layout_schublade.json`. Kit: `MILKSHAKE.md`, Abschnitt "Stand 28.12.2026".

Offen: mouh-saic

## MILK-SHAKE: Weiss heisst zugewiesen, CLEAR fuer einen Modulator

Von Tim am 30.12.2026 gewuenscht. Bei MAP war schlecht zu sehen, was schon zugewiesen ist (Gelb neben Tuerkis).

- **Weiss statt Gelb** fuer alles, was dieser Modulator schon bewegt: dicker Ring, weiss gefuellt, auch an RATE und DEPTH in der
  Schublade. Was er noch bewegen koennte, bleibt tuerkis und duenner.
- Der Modulator, der gerade zuweist, hat in der Schublade einen weissen Rahmen, seine Taste MAP ist weiss mit dunkler Schrift.
- In der Zeile am Display steht, was er bewegt (`MOD 1  MOVES FOLD, TONE +2`).
- **Klick auf ein weisses Ziel laesst es wieder los**, der Modus bleibt an.
- **CLEAR fuer nur einen Modulator:** ein kleines `X` in einem Kaestchen direkt rechts neben ON und MAP (Tim, 30.12.2026, nicht auf
  der Kurve und nicht als Wort darunter), dazu CLEAR in der Zeile am Display, solange MAP an ist. Nur sichtbar, wenn es etwas zu leeren gibt.
  Setzt DEPTH und alle Zusatzziele auf 0 und den Schieber auf 100 %. Der Knopf CLEAR unten leert weiter alle acht.

Nichts neu rendern, alles im Code gezeichnet. Kein Mockup noetig. Vorlage: MOOCHLA 1.4.0, `moochla/Source/CowUi.cpp`: `MapLayer`,
`Mini::paint`, `Panel::paintNormal`, `clearAt`, `assign`, `clearSlot`, dazu `clearMod` in `Processor.cpp`.

Offen: mouh-saic

## COW-Schalter ohne geoeffnetes Fenster (Fehler, gefunden bei DEJA-MOO 1.3.0)

Wird ein Projekt gesichert, bevor das Fenster des Plugins je offen war, steht `cows` auf -1 und landet als "aus" im Projekt.
Nach dem Laden fehlt dann die Kuh. Loesung: `cows` nur sichern, wenn es 0 oder 1 ist, und beim Laden ohne Eintrag -1 lassen.
Vorlage: `getStateInformation` und `setStateInformation` in `deja-moo/Source/CowCore.h`.

Offen: nichts

## Platine unter der Plakette

Maus auf die COPYCOW-Plakette: Darunter liegt eine kleine Platine mit Version, Schalter CLEAN / ANALOG / BARN FIND und
Knopf NOISE. Fertige Dateien `hood.h`, `hoodsound.h` und `updatelamp.h` (ab Fassung 3) aus `herd-again/Source` uebernehmen,
nichts nachbauen und nicht je Plugin aendern. Standard ist CLEAN mit NOISE 0, alte Projekte klingen wie vorher.
Kein Mockup noetig, sie sieht ueberall gleich aus. Reine MIDI-Plugins brauchen sie nicht.
Einbau, auch wo das Leiern hingehoert: Kit-Datei `PLATINE.md`. Vorlage: HERD-AGAIN 1.10.0.

Offen: mouh-saic

## Sanfter Tiefschnitt hinter der Platine

ANALOG, BARN FIND und NOISE machen leises Rumpeln bis 20 Hz, das vorher nicht da war (bei HAY-HAT etwa 25 dB unter dem Rest).
Deshalb ganz am Ende, hinter `finish`, ein sanfter Tiefschnitt mit 12 dB je Oktave. Nicht steiler, sonst klingt es duenn.
**Die Frequenz richtet sich nach dem Plugin**, sie liegt dort, wo dessen Klang unten von selbst aufhoert: Hats 1000 Hz, Clap und
Snare tiefer, Kick, Bass und Effekte auf dem ganzen Song hoechstens 20 bis 30 Hz. Dem Nutzsignal darf er nichts wegnehmen.
Er laeuft nur mit, wenn die Platine etwas tut, und blendet weich ein. CLEAN mit NOISE 0 bleibt Bit fuer Bit gleich.
`hoodsound.h` nicht aendern. Vorlage: `LowCut` in `hay-hat/Source/Processor.h` und `Processor.cpp`, dazu der Test "kommt kein Bass raus".
Plugins, die die Platine noch bekommen, bauen ihn gleich mit ein.

Offen: moo-wer, mouh-saic

## CPU pruefen, dann vielleicht SKIM, WHOLE, CREAM

Einmalig je Plugin, ein Durchgang, soll nicht lange dauern. **Zuerst: Geht derselbe Klang mit weniger CPU?** Messen, das Groesste
schlanker machen, gegen die alte Fassung abziehen. Dann pruefen, ob die hohe Qualitaet ueberhaupt hoerbar etwas bringt.
Erst danach, und nur wenn es sich lohnt, ein Schalter fuer die Qualitaet: SKIM spart, WHOLE ist der Klang von heute, CREAM das Feinste.
Die Namen immer erklaeren: QUALITY davor, beim Umschalten kurz die Bedeutung im Display, dazu der Hinweis beim Drueberfahren.
Ein kleines Wort im Display, im Code gezeichnet, **nichts neu rendern**. Vor dem Einbau Tim ein Bild zeigen.
Ein paar Vergleichsklaenge gehoeren hier dazu, aber nicht alle Presets. Zahlen in die README des Plugins, dann hier austragen,
auch wenn nichts zu tun war. Kit-Datei `QUALITAET.md`.

Offen: mouh-saic

## Preset-Pfeile direkt nebeneinander

**Regel von Tim, 30.12.2026:** Die Pfeile `<` und `>` zum Durchschalten der Presets stehen direkt nebeneinander an einer festen Stelle,
der Name kommt danach. Nie einen der beiden hinter den Namen setzen, sonst springt er bei laengeren Namen hin und her.
UNDO und REDO gehoeren nicht zwischen `>` und den Namen, vier Pfeile in einer Reihe fand Tim schlecht. Dafuer ist kein Mockup noetig. Gilt auch fuer jedes neue Plugin.
Vorlage: `header` und `headAt` in `tri-moo/Source/CowUi.h`. Kit-Datei `BEDIENUNG.md`.
Bei rumi-nate und mouh-saic springt der Pfeil wirklich, die zuerst. Bei den anderen steht er fest,
aber der Name steht dazwischen.

Offen: moo-wer, mouh-saic

## Rueckgaengig und Wiederholen

Zwei kleine gebogene Pfeile im Display, im Code gezeichnet. Ein Preset oder ein Wurf mit RANDOM ist ein Schritt. Fertiger Baustein
`history.h` aus `herd-again/Source`, nicht selbst nachbauen. Jedes Plugin ueberlegt, was bei ihm dazugehoert: Sequenzen, Kurven und
Patchkabel muessen mit zurueck. Gibt es schon ein UNDO, nur pruefen, ob es alles abdeckt. Vor dem Einbau Tim ein Bild zeigen.
**Stelle: siehe naechster Abschnitt, ganz rechts oben.**
Kit-Datei `BEDIENUNG.md`. Vorlage: HERD-AGAIN 1.11.1.
pitch-fork behaelt sein UNDO und REDO, wie es ist: "reicht mir hier so" (Tim, 30.12.2026). Es nimmt nur die Kurve zurueck.

Offen: mouh-saic

## UNDO und REDO ganz rechts, weg von den Presets

**Regel von Tim, 30.12.2026, ausgesucht bei DUB-BULL 1.1.0. Loest "gleich hinter dem Preset-Namen" ab. Gilt auch fuer jedes neue Plugin.**
UNDO und REDO stehen da, wo sie am besten sitzen, moeglichst weit weg von den Presets: gespiegelt dazu, also links oben `<` `>` Name und
rechts oben am Rand die zwei gebogenen Pfeile, fest auf derselben Hoehe. Beim Drueberfahren steht links daneben UNDO oder REDO.
Steht dort schon etwas, wird Platz gemacht, wenn es sinnvoll ist: Bei DUB-BULL sind Reglerwerte und Zustand nach unten in die Mitte
gewandert, unter den Bullen. Nur wenn es gar nicht passt, sucht sich das Plugin eine andere Stelle, aber nicht neben dem Preset-Namen.
Vorlage: `turnBox`, `turnAt`, `turnBack` und `paintMain` in `dub-bull/Source/Editor.cpp`. Kit-Datei `BEDIENUNG.md`.

In der Liste stehen nur die Plugins, die UNDO schon haben. Alle anderen setzen es beim Einbau gleich richtig.

Offen: moo-wer

## UNDO und REDO groesser und im Kaestchen

**Regel von Tim, 30.12.2026, ausgesucht bei DEJA-MOO 1.5.0. Gilt auch fuer jedes neue Plugin.** Die kleinen Pfeile allein hat man kaum erkannt.
Jeder Pfeil sitzt in einem eigenen Kaestchen, 36 x 24 bei 100 %, 4 Abstand dazwischen, 18 zum Text daneben, und ist kraeftiger gezeichnet.
Beide sind immer zu sehen: hell heisst, es geht etwas, blass heisst, es gibt gerade nichts. Unter der Maus wird das Kaestchen hell.
Die Stelle aendert sich nicht, siehe Abschnitt darueber. Nur Code, nichts neu rendern, kein Mockup noetig.
Vorlage: `turnBox`, `turnAt` und `turnBack` in `deja-moo/Source/Editor.cpp`. Kit-Datei `BEDIENUNG.md`.

In der Liste stehen nur die Plugins, die UNDO schon haben. Alle anderen setzen es beim Einbau gleich richtig.

Offen: herd-again, moo-wer, mouhve-over, pump-house

## Pfeiltasten

Regler anklicken, dann Pfeil hoch und runter, mit Shift feiner. Baustein `arrowkeys.h`, Kit-Datei `BEDIENUNG.md`.
Der gewaehlte Regler leuchtet rot. Von Tim am 30.12.2026 freigegeben. Vorlage: HERD-AGAIN 1.11.1.

Offen: mouh-saic

## Gleicher Pegel und Luft nach oben

**Regel von Tim, 31.12.2026. Gilt auch fuer jedes neue Instrument.** Alle Instrumente kommen aehnlich laut heraus: Drums, Beats und Lines
mit Spitzen um -6 dB, mehrstimmige Synths mit einem vollen Akkord um -6 dB (eine Note etwa -12 bis -9). Kein Preset ueber -3 dB, gemessen bei
Anschlag 100 und LEVEL oder MASTER auf Standard. Das sind Richtwerte, 1 dB daneben ist egal. Wer alles aufdreht, darf darueber.

- **Leiser nur ganz am Ausgang**, hinter Drive, Saettigung, Begrenzer und Platine. Nie davor, sonst aendert sich der Klang.
- Als fester Faktor im Code, nicht ueber den Regler: LEVEL und MASTER zeigen weiter dieselben Werte. Die Pegelanzeige misst dahinter.
- Alles ist Beta, alte Projekte muessen nicht geschuetzt werden. Im Changelog steht trotzdem, dass es leiser geworden ist.
- Effekte bleiben so laut, wie der Ton hineingeht. MIDI-Plugins betrifft es nicht.
- **RANDOM haelt sich an dieselben Grenzen** (Tim, 31.12.2026), auch RANDOM in der Schublade MILK-SHAKE. Reicht der feste Faktor am Ausgang nicht,
  misst sich ein Wurf nach dem Wuerfeln kurz selbst, unhoerbar, und wird nur wenn noetig leiser. Vorlagen: `level` in `buck-it/Source/Processor.cpp`,
  `even` in `rump-shot/Source/Processor.cpp`. LEVEL und MASTER stellt RANDOM nicht um. Gemessen mit je 80 Wuerfen:
  - reicht mit dem Faktor aus der Tabelle: buck-it, rump-shot, hay-hat, cowa-bongo, moochla. Schon gut: lactic-acid
  - erledigt: electric-cowbell 2.7.2, Presets und RANDOM. Die erste Messung war dort zu knapp: Mit den lautesten Presets als Start und allen TYPE lagen bis zu 17 % ueber -3 dB.
    Bitte auch so messen. Vorlage: `tame` in `electric-cowbell/Source/PluginProcessor.cpp`
  - braucht die Selbstmessung: milky-way (18 von 80 Akkorden ueber -3 dB), tri-moo (5 von 80, einer an 0 dB). tri-moo ist mit 2.4.0 erledigt, Vorlage: `loudest` und `even` in `tri-moo/Source/Processor.cpp`
  - nose-ring: noch nicht gemessen, bitte mit pruefen. RANDOM setzt dort den Ausgleich `trim` auf 0
- Keine Klangtests noetig, nur einmal nachmessen, Presets und etwa 80 Wuerfe. Messprogramm: `werkzeug/pegel/mess.h`.

Gemessen am 31.12.2026 (Linux, alle Presets), das ist je Plugin zu tun:

| Plugin | Ueblich | Lautestes | Zu tun |
|---|---|---|---|
| nose-ring | Akkord -1,1 | +4,1 | Als Synth 6 dB leiser, als Effekt nichts. Danach messen und einzeln absenken, was noch ueber -3 dB liegt |
| moochla | Akkord -1,2 | -0,5 | 5 dB leiser, hinter der Saettigung |
| cowa-bongo | Beat -5,5 | -3,5 | Erledigt mit 1.3.1, auch RANDOM. Mit den neuen Presets in 1.4.0 nachgemessen |

tri-moo ist erledigt (2.3.4, jetzt hoechstens -3,2 in SPLIT). rump-shot ist erledigt (1.0.3, hoechstens -4,1, auch mit RANDOM). hay-hat ist erledigt (1.4.1, hoechstens -4,2, mit RANDOM -4,1). milky-way ist erledigt (1.7.1, Presets hoechstens -3,1, RANDOM misst sich mit `chordPeak` selbst). lactic-acid passt schon (Line -5,9, lautestes -2,8).

Offen: nose-ring, moochla

## Eigene Presets speichern und teilen: SAVE, FOLDER, USER

**Von Tim am 31.12.2026 freigegeben. Gilt auch fuer jedes neue Plugin mit Presets.** Freunde sollen Presets bauen und weitergeben koennen.
Mockup, bedienbar, Artifact "Copycow Presets teilen Mockup": https://claude.ai/artifact/E3DdffeMLbmh2Y55v86ZaV
Das Mockup zeigt noch SHARE und die alte Reihenfolge. Es gilt, was hier und in `userpresets.h` ab Fassung 4 steht.

**Der Baustein ist fertig: `tri-moo/Source/userpresets.h`** (seit TRI-MOO 2.4.0). Unveraendert kopieren, nicht je Plugin aendern. Fehler dort fuer alle
beheben. Kein weiteres Mockup noetig, solange es ins Display passt.

So einbauen, die acht Schritte stehen genauer oben in der Datei:
1. Prozessor: `copycow::UserPresets user;` als Member nach den Parametern. Im Konstruktor `user.attach (...)`: Name des Plugins, die Parameter, die ein
   Preset nicht anfasst (LEVEL oder MASTER am Ausgang, ON, HQ), dazu schreiben und lesen fuer alles ausser Parametern (Sequenz, Kurve, Kabel, `trim`).
   Vorlage: Konstruktor in `tri-moo/Source/Processor.cpp`.
2. `user.leave()` in loadPreset und RANDOM. `user.save` und `user.load` im Projektstand. `user.take()` und `user.give` in der Liste von `history.h`. `<` und `>` ueber `user.step`.
   In Plugins mit `CowCore.h` stehen diese Zeilen schon fertig in `tri-moo/Source/CowCore.h`, nach `user` suchen.
3. Editor: zusaetzlich von `copycow::PresetDrop` erben, `UserPresetsUi` genau ueber das Display legen, `dropTo` setzen, dann `list`, `barRight`, `isDirty`, `openUser`,
   `changed` einstellen. Vorlage: `CowEditor::setScreen` in `tri-moo/Source/CowUi.cpp`.
4. Preset-Liste: Gruppe USER ganz oben, `userUi->show (offen, USER gewaehlt)` bei jedem Klick und im Timer. Die Namen unter USER, Formular, DROP IT und Meldungen zeichnet
   der Baustein. Rechts oben SAVE, FOLDER mit Pfeil, DELETE (ab Fassung 4, Tims Wunsch vom 31.12.2026). SHARE gibt es nicht mehr, FOLDER zeigt dieselbe Datei. DELETE fragt vorher. Steht dort schon PAGE, nach links ruecken. Vorlage: `paintBrowser` und `mouseDown` in `tri-moo/Source/CowUi.h`.
5. Was von Fremden im `<X>` kommt, selbst pruefen: Laenge, Bereich, NaN. Die Parameter prueft der Baustein.
6. Tests: Block "Eigene Presets" in `tri-moo/Tests/Tests.cpp` uebernehmen. `folder`, `nameFile` und `spare` immer in einen Wegwerf-Ordner umbiegen, `reveal = false`.

FOLDER oeffnet den Ordner direkt, denn die Bibliothek ist auf dem Mac versteckt. DELETE laesst den Klang stehen.

- **Preset-Liste:** Gruppe USER ganz oben. Rechts oben fest an ihrer Stelle, von links: SAVE, FOLDER mit Pfeil, DELETE, mit Abstand CLOSE. DELETE ist blass, solange kein eigenes Preset gewaehlt ist. DELETE fragt erst, ob wirklich.
- **SAVE** fragt NAME und MADE BY. MADE BY bleibt fuer alle COPYCOW-Plugins gemerkt. Gibt es den Namen schon, heisst der Knopf REPLACE. In der Liste steht hinter dem Namen, von wem es ist.
- **FOLDER** oeffnet den Preset-Ordner im Finder oder Explorer, das gewaehlte eigene Preset ist markiert. Von dort verschicken oder fremde hineinlegen.
- **Bekommen:** Datei aufs Plugin ziehen. Im Display steht DROP IT mit Name und Urheber, sie spielt sofort und liegt unter USER. Mehrere auf einmal gehen auch.
  Gibt es den Namen schon mit anderem Inhalt, bekommt der neue eine Zahl, nichts wird ueberschrieben.
- **Falsches Plugin:** nichts laden, im Display steht zum Beispiel THIS ONE IS FOR MOOCHLA.
- `<` und `>` laufen auch durch USER. DELETE und Laden gehen mit UNDO zurueck.
- Tasten beim Tippen nicht an die DAW durchlassen, danach den Fokus wieder abgeben.

**Datei `.moo`**, ueberall gleich: Text, XML, UTF-8. Sie heisst `NAME - PLUGIN.moo`, zum Beispiel `FAT UDDER - TRI-MOO.moo` (ab Fassung 5, Tims Wunsch vom 31.12.2026). Wurzel `COPYCOWPRESET` mit `format="1"`, `plugin="TRI-MOO"`, `version`, `name`, `by`.
Darin je Regler `<P id="..." v="..."/>` mit der Parameter-ID und dem echten Wert, dazu `<X>` fuer alles, was ein Preset sonst noch braucht (Sequenz, Kurve, Kabel, MILK-SHAKE).
- Nicht hinein: LEVEL und MASTER, Fenstergroesse, Look, Platine, alles, was ein Preset auch heute nicht anfasst.
- Dateien kommen von Fremden: hoechstens 2 MB, Werte auf ihren Bereich begrenzen, NaN und Unbekanntes ueberspringen, Fehlendes auf Standard, Name auf 22 Zeichen und ohne Sonderzeichen fuer den Dateinamen. Nie abstuerzen.
- Eigene Presets liegen als dieselben `.moo`-Dateien im Ordner: Mac `~/Library/Application Support/COPYCOW/Presets/<NAME>`, Windows `%APPDATA%\COPYCOW\Presets\<NAME>`.
  Nicht `~/Library/Audio/Presets`: Dort durfte TRI-MOO 2.4.0 auf Tims Mac nicht schreiben (31.12.2026). `userpresets.h` ab Fassung 2 macht das richtig und
  weicht aus, wenn ein Ordner gesperrt ist. electric-cowbell und mouh-saic speichern noch am alten Ort, beim Umstellen deren alte Presets weiter lesen.
- Projekte speichern weiter alles selbst und klingen auch ohne die Datei gleich.

Test: speichern, die Datei aus dem Ordner in einem zweiten Exemplar laden, Regler gleich. Dazu eine kaputte, eine zu grosse und eine fremde Datei.

electric-cowbell, filter-farm, mouh-saic, mouhve-over, pump-house, pitch-fork und nose-ring haben schon ein eigenes SAVE: vorhandene Presets behalten, FOLDER,
`.moo` und das Hineinziehen ergaenzen. nose-ring ist ohne JUCE gebaut und kann nur das Dateiformat uebernehmen, nicht den Baustein.

Ab Fassung 7 passt der Baustein auch in schmale Displays: `list` unter 540 Pixeln rueckt alles enger, `dropArea` und `noteArea` sagen, in welchem Display DROP IT und Meldungen stehen. Vorlage: `rump-shot/Source/Editor.cpp`.

Offen: nose-ring, moochla, hay-hat, electric-cowbell, milky-way, lactic-acid, dub-bull, deja-moo, herd-again, rumi-nate, moo-bius, fat-cow, mad-cow, moo-wer, cow-rus, cow-lapse, pan-cow, mouh-saic, filter-farm, mouhve-over, pump-house, pitch-fork, graze, mooseq, hay-wire

## Lampen und Leuchttaster sauber

Beim Umfaerben sind Taster und Laempchen flach und fleckig geworden, Tim mag das nicht (31.12.2026). `werkzeug/umfaerben.py` macht sie jetzt richtig, mit der echten Spiegelung aus dem alten Bild.
Beim naechsten Update die Bilder mit demselben Befehl noch einmal erzeugen (steht in der README des Plugins) und jeden Taster gross ansehen, an und aus.
Der Lichtschein im Code darf den Chromring nicht einfaerben. Regel und Vorlage: README, "Neuer Look".
- hay-hat: GO und RANDOM haben ausgeschaltet braune Stufen
- cowa-bongo: grauer, fleckiger Hof um MUTE
- buck-it: der Schein faerbt den Chromring
- rump-shot: Kappen flach

Offen: hay-hat, cowa-bongo, buck-it, rump-shot

## Pfeiltasten in der Preset-Liste

Wunsch von Tim, 31.12.2026. Gilt auch fuer jedes neue Plugin mit Presets. Erst pruefen, ob es noetig ist: Hat ein Plugin keine Preset-Liste
oder kann sie das schon, nur aus der Liste unten austragen.

Ist die Preset-Liste offen, gehen die Pfeiltasten: links und rechts ein Preset, hoch und runter eine Zeile. Am Rand geht es in die naechste Gruppe,
USER gehoert dazu und wird uebersprungen, solange es leer ist. Mit Shift gleich eine ganze Gruppe. Enter und Esc schliessen die Liste.
Ist eine Gruppe nur angeklickt, nimmt der erste Pfeil deren erstes Preset. Bei mehreren Seiten blaettert die Liste mit.

- Vorlage: `go`, `turnUser` und `focus` in `buck-it/Source/CowUi.h`, `CowEditor::keyPressed`, `setScreen` und `timerCallback` in `buck-it/Source/CowUi.cpp`.
  `arrowkeys.h` und `userpresets.h` bleiben dabei unveraendert.
- Ein gewaehlter Regler geht vor. Beim Tippen im Formular und bei der Frage vor DELETE tun die Pfeile nichts. Ist die Liste zu, gehoeren alle Tasten der DAW.
- Kleiner Hinweis im Kopf der Liste, wenn Platz ist: ARROW KEYS BROWSE.
- Test: Block "Pfeiltasten in der offenen Liste" in `buck-it/Tests/Tests.cpp`.

Offen: nose-ring, moochla, milky-way, lactic-acid, dub-bull, deja-moo, herd-again, rumi-nate, moo-bius, fat-cow, mad-cow, moo-wer, cow-rus, cow-lapse, pan-cow, mouh-saic, filter-farm, mouhve-over, pump-house, pitch-fork, graze, mooseq, hay-wire, tri-moo

## Pitchbend, Modwheel und Sustain-Pedal

31.12.2026. Synths, die man mit den Tasten spielt, reagieren auf alle drei. Pitchbend zwei Halbtoene hoch und runter. Modwheel auf etwas, das man sofort hoert,
in Ruhe aendert es nichts. Das Pedal haelt losgelassene Toene, bis es hochgeht, auch bei All Notes Off und beim Stoppen darf nichts haengen bleiben.
Vorlage: `milky-way/Source/Processor.cpp`. Kurz in Anleitung und Changelog nennen.
tri-moo fehlt alles, nose-ring Modwheel und Pedal, moochla das Pedal.

Offen: nose-ring, moochla

## Ausgeschaltet genau im Takt bleiben

31.12.2026, im Code gefunden, in der DAW noch nicht getestet. Diese Plugins melden der DAW eine Verzoegerung, verzoegern den Ton im ausgeschalteten Zustand aber nicht.
Dann kann die Spur beim Ausschalten um diese Zeit verrutschen. Erst pruefen, ob es wirklich so ist, dann `processBlockBypassed` mit derselben Verzoegerung bauen.
Stimmt alles schon, einfach austragen.

Offen: fat-cow, herd-again, mad-cow, rumi-nate, deja-moo, dub-bull, moo-bius, cow-rus, cow-lapse, mouh-saic

## Audio Unit fehlt oder wird nicht streng geprueft

Jedes Plugin gibt es immer als VST3 und AU, siehe README. Vorbild: `pump-house`.

Offen: nichts
