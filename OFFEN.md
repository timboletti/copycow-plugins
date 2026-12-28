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

Offen: cow-lapse, cow-rus, deja-moo, electric-cowbell, fat-cow, filter-farm, mad-cow, milky-way, mooseq, mouh-saic, mouhve-over, nose-ring, pitch-fork, pump-house

## Hinweise beim Drueberfahren

Jedes Bedienelement erklaert beim Hover kurz und auf Englisch, was man hoert. Am Code pruefen, nicht aus dem Namen raten.
Vorhandene Hinweise mit pruefen. Tim muss die Texte nicht vorher sehen, nur melden, wenn ein Regler etwas anderes tut,
als Name oder Anleitung versprechen. Kit-Abschnitt: "Hinweise beim Drueberfahren".

Offen: cow-lapse, cow-rus, deja-moo, electric-cowbell, fat-cow, filter-farm, mad-cow, milky-way, moo-bius, mooseq, mouh-saic, mouhve-over, nose-ring, pitch-fork, pump-house

## Zwei Schrauben je Platte, Schilder auf den Platten

Je Platte nur noch zwei Schrauben: unten links und oben rechts. Jede Platte bekommt oben links ein kleines schwarzes
Schild, das sagt, wozu sie da ist, und mehr Luft zwischen Schild, Regler und Schrift. Dafuer muss das Gehaeuse neu
gerendert werden. Vorlage: MOO-BIUS 1.2.1, Schild in `CowEditor::tag` (`moo-bius/Source/CowUi.cpp`).
Aendert sich dabei die Aufteilung, erst Tim ein Mockup zeigen. Kit-Abschnitt: "Schilder auf den Platten".

Offen: buck-it, cow-lapse, cow-rus, deja-moo, electric-cowbell, fat-cow, filter-farm, graze, hay-wire, herd-again, lactic-acid, mad-cow, milky-way, mooseq, mouh-saic, mouhve-over, nose-ring, pitch-fork, pump-house, rumi-nate, tri-moo
