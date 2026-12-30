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

Offen: mouh-saic, rumi-nate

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

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, lactic-acid, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, nose-ring, pitch-fork, rumi-nate

## COW-Schalter ohne geoeffnetes Fenster (Fehler, gefunden bei DEJA-MOO 1.3.0)

Wird ein Projekt gesichert, bevor das Fenster des Plugins je offen war, steht `cows` auf -1 und landet als "aus" im Projekt.
Nach dem Laden fehlt dann die Kuh. Loesung: `cows` nur sichern, wenn es 0 oder 1 ist, und beim Laden ohne Eintrag -1 lassen.
Vorlage: `getStateInformation` und `setStateInformation` in `deja-moo/Source/CowCore.h`.

Offen:

## Platine unter der Plakette

Maus auf die COPYCOW-Plakette: Darunter liegt eine kleine Platine mit Version, Schalter CLEAN / ANALOG / BARN FIND und
Knopf NOISE. Fertige Dateien `hood.h`, `hoodsound.h` und `updatelamp.h` (ab Fassung 3) aus `herd-again/Source` uebernehmen,
nichts nachbauen und nicht je Plugin aendern. Standard ist CLEAN mit NOISE 0, alte Projekte klingen wie vorher.
Kein Mockup noetig, sie sieht ueberall gleich aus. Reine MIDI-Plugins brauchen sie nicht.
Einbau, auch wo das Leiern hingehoert: Kit-Datei `PLATINE.md`. Vorlage: HERD-AGAIN 1.10.0.

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, hay-wire, lactic-acid, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, nose-ring, pan-cow, pitch-fork, rumi-nate

## Sanfter Tiefschnitt hinter der Platine

ANALOG, BARN FIND und NOISE machen leises Rumpeln bis 20 Hz, das vorher nicht da war (bei HAY-HAT etwa 25 dB unter dem Rest).
Deshalb ganz am Ende, hinter `finish`, ein sanfter Tiefschnitt mit 12 dB je Oktave. Nicht steiler, sonst klingt es duenn.
**Die Frequenz richtet sich nach dem Plugin**, sie liegt dort, wo dessen Klang unten von selbst aufhoert: Hats 1000 Hz, Clap und
Snare tiefer, Kick, Bass und Effekte auf dem ganzen Song hoechstens 20 bis 30 Hz. Dem Nutzsignal darf er nichts wegnehmen.
Er laeuft nur mit, wenn die Platine etwas tut, und blendet weich ein. CLEAN mit NOISE 0 bleibt Bit fuer Bit gleich.
`hoodsound.h` nicht aendern. Vorlage: `LowCut` in `hay-hat/Source/Processor.h` und `Processor.cpp`, dazu der Test "kommt kein Bass raus".
Plugins, die die Platine noch bekommen, bauen ihn gleich mit ein.

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, hay-wire, lactic-acid, mad-cow, milky-way, moo-bius, moo-wer, mooseq, mouh-saic, nose-ring, pan-cow, pitch-fork, rumi-nate, rump-shot

## CPU pruefen, dann vielleicht SKIM, WHOLE, CREAM

Einmalig je Plugin, ein Durchgang, soll nicht lange dauern. **Zuerst: Geht derselbe Klang mit weniger CPU?** Messen, das Groesste
schlanker machen, gegen die alte Fassung abziehen. Dann pruefen, ob die hohe Qualitaet ueberhaupt hoerbar etwas bringt.
Erst danach, und nur wenn es sich lohnt, ein Schalter fuer die Qualitaet: SKIM spart, WHOLE ist der Klang von heute, CREAM das Feinste.
Die Namen immer erklaeren: QUALITY davor, beim Umschalten kurz die Bedeutung im Display, dazu der Hinweis beim Drueberfahren.
Ein kleines Wort im Display, im Code gezeichnet, **nichts neu rendern**. Vor dem Einbau Tim ein Bild zeigen.
Ein paar Vergleichsklaenge gehoeren hier dazu, aber nicht alle Presets. Zahlen in die README des Plugins, dann hier austragen,
auch wenn nichts zu tun war. Kit-Datei `QUALITAET.md`.

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, hay-hat, hay-wire, lactic-acid, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, nose-ring, pan-cow, pitch-fork, rumi-nate

## Preset-Pfeile direkt nebeneinander

**Regel von Tim, 30.12.2026:** Die Pfeile `<` und `>` zum Durchschalten der Presets stehen direkt nebeneinander an einer festen Stelle,
der Name kommt danach. Nie einen der beiden hinter den Namen setzen, sonst springt er bei laengeren Namen hin und her.
UNDO und REDO gehoeren nicht zwischen `>` und den Namen, vier Pfeile in einer Reihe fand Tim schlecht. Dafuer ist kein Mockup noetig. Gilt auch fuer jedes neue Plugin.
Vorlage: `header` und `headAt` in `tri-moo/Source/CowUi.h`. Kit-Datei `BEDIENUNG.md`.
Bei rumi-nate und mouh-saic springt der Pfeil wirklich, die zuerst. Bei den anderen steht er fest,
aber der Name steht dazwischen.

Offen: electric-cowbell, filter-farm, graze, moo-wer, mouh-saic, nose-ring, pitch-fork, rumi-nate

## Rueckgaengig und Wiederholen

Zwei kleine gebogene Pfeile im Display, im Code gezeichnet. Ein Preset oder ein Wurf mit RANDOM ist ein Schritt. Fertiger Baustein
`history.h` aus `herd-again/Source`, nicht selbst nachbauen. Jedes Plugin ueberlegt, was bei ihm dazugehoert: Sequenzen, Kurven und
Patchkabel muessen mit zurueck. Gibt es schon ein UNDO, nur pruefen, ob es alles abdeckt. Vor dem Einbau Tim ein Bild zeigen.
**Stelle: siehe naechster Abschnitt, ganz rechts oben.**
Kit-Datei `BEDIENUNG.md`. Vorlage: HERD-AGAIN 1.11.1.

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, hay-wire, lactic-acid, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, nose-ring, pan-cow, pitch-fork, rumi-nate

## UNDO und REDO ganz rechts, weg von den Presets

**Regel von Tim, 30.12.2026, ausgesucht bei DUB-BULL 1.1.0. Loest "gleich hinter dem Preset-Namen" ab. Gilt auch fuer jedes neue Plugin.**
UNDO und REDO stehen da, wo sie am besten sitzen, moeglichst weit weg von den Presets: gespiegelt dazu, also links oben `<` `>` Name und
rechts oben am Rand die zwei gebogenen Pfeile, fest auf derselben Hoehe. Beim Drueberfahren steht links daneben UNDO oder REDO.
Steht dort schon etwas, wird Platz gemacht, wenn es sinnvoll ist: Bei DUB-BULL sind Reglerwerte und Zustand nach unten in die Mitte
gewandert, unter den Bullen. Nur wenn es gar nicht passt, sucht sich das Plugin eine andere Stelle, aber nicht neben dem Preset-Namen.
Vorlage: `turnX`, `turnAt`, `turnBack` und `paintMain` in `dub-bull/Source/Editor.cpp`. Kit-Datei `BEDIENUNG.md`.

In der Liste stehen nur die Plugins, die UNDO schon haben. Alle anderen setzen es beim Einbau gleich richtig.

Offen: hay-hat, moo-wer, moochla, rump-shot, tri-moo

## UNDO und REDO groesser und im Kaestchen

**Regel von Tim, 30.12.2026, ausgesucht bei DEJA-MOO 1.5.0. Gilt auch fuer jedes neue Plugin.** Die kleinen Pfeile allein hat man kaum erkannt.
Jeder Pfeil sitzt in einem eigenen Kaestchen, 36 x 24 bei 100 %, 4 Abstand dazwischen, 18 zum Text daneben, und ist kraeftiger gezeichnet.
Beide sind immer zu sehen: hell heisst, es geht etwas, blass heisst, es gibt gerade nichts. Unter der Maus wird das Kaestchen hell.
Die Stelle aendert sich nicht, siehe Abschnitt darueber. Nur Code, nichts neu rendern, kein Mockup noetig.
Vorlage: `turnBox`, `turnAt` und `turnBack` in `deja-moo/Source/Editor.cpp`. Kit-Datei `BEDIENUNG.md`.

In der Liste stehen nur die Plugins, die UNDO schon haben. Alle anderen setzen es beim Einbau gleich richtig.

Offen: buck-it, cow-lapse, cow-rus, cowa-bongo, dub-bull, electric-cowbell, filter-farm, hay-hat, herd-again, moo-wer, moochla, mooseq, mouh-saic, mouhve-over, pitch-fork, pump-house, rump-shot, tri-moo

## Pfeiltasten

Regler anklicken, dann Pfeil hoch und runter, mit Shift feiner. Baustein `arrowkeys.h`, Kit-Datei `BEDIENUNG.md`.
Der gewaehlte Regler leuchtet rot. Von Tim am 30.12.2026 freigegeben. Vorlage: HERD-AGAIN 1.11.1.

Offen: cowa-bongo, electric-cowbell, fat-cow, filter-farm, graze, hay-hat, hay-wire, lactic-acid, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, nose-ring, pan-cow, pitch-fork, rumi-nate

## Audio Unit fehlt oder wird nicht streng geprueft

Jedes Plugin gibt es immer als VST3 und AU, siehe README. NOSE-RING hat noch gar keine AU und ist ohne JUCE gebaut, dort zuerst
Tim sagen, welcher Weg geht. Vorbild: `pump-house`.

Offen: nose-ring
