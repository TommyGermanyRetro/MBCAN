# Vorschau: Welche mfx-Lok steht wo?

Ein Rückmelder sagt, *dass* ein Gleisabschnitt belegt ist. Dieses Projekt soll zeigen, *welche* mfx-Lok dort steht oder fährt.

- ohne Umbau der Loks
- mit der CS3 und mit der MS2 mit Gleisbox
- im Stand und in Fahrt
- Anzeige in einer App, auf dem Gleisbild

## Die Idee

Eine mfx-Lok antwortet, wenn die Zentrale sie anspricht. Die Antwort ist ein kurzes Stromsignal. Es fließt nur durch die Einspeisung des Abschnitts, in dem die Lok steht. Wer dort misst, weiß, wo sie ist.

![Die Zentrale fragt nach Lok B. Nur in Abschnitt 2 wird eine Antwort gemessen.](grundidee.svg)

## Ein Zug fährt ein

1. Der Rückmelder meldet den Abschnitt belegt.
2. Die Zentrale spricht nacheinander die Loks an, die infrage kommen.
3. Das neue Meldemodul mbc-97 misst, bei welcher Lok aus diesem Abschnitt eine Antwort kommt.
4. Nach einer zweiten Antwort gilt die Lok als erkannt. Bei drei Loks auf dem Gleis dauert das rechnerisch rund eine Sekunde.
5. Die App zeigt die Lok im Gleisbild an.

## Nicht jedes Gleis braucht eine Messung

So ist es geplant: Gemessen wird nur an ausgewählten Messstellen. Dazwischen genügen gewöhnliche s88-Rückmelder. Das Modul mbc-80, die Verbindung zur Zentrale, verfolgt die Lok von Abschnitt zu Abschnitt.

- Verfolgung und Speicherung laufen auch ohne App
- Nach dem Einschalten sind die zuletzt gespeicherten Loks als Vorschlag wieder da
- Auf großen Anlagen übergibt ein mbc-80 die Lok an den nächsten
- Eine Lok, die stromlos vor einem roten Signal steht, bleibt gespeichert

## Beispiele für Gleispläne

Blau ist eine Messstelle, Grau ein gewöhnlicher s88-Abschnitt, Rot ein Haltebereich vor einem Signal. „Gleise“ sind Standardgleise von rund 18 cm Länge.

**Abzweig:** Die Lok ist bekannt, bevor die Weiche gestellt wird.

![Abzweig mit einer Messstelle vor der Weiche](abzweig.svg)

**Oval:** Eine Messstelle vor dem Bahnhof reicht.

![Oval mit zwei Bahnhofsgleisen und einer Messstelle vor der Einfahrt](oval.svg)

**Strecke mit Blöcken:** Die Züge können sich nicht überholen, deshalb genügt eine Messstelle für mehrere Blöcke.

![Strecke mit drei Blöcken und einer Messstelle](block.svg)

**Kopfbahnhof:** Gemessen wird in der Zufahrt und dort, wo Loks halten, umsetzen oder gewechselt werden.

![Kopfbahnhof mit drei Gleisen und vier Messstellen](kopfbahnhof.svg)

**Schattenbahnhof:** Eine Messstelle vor der Einfahrt genügt, der mbc-80 merkt sich die Lok je Gleis.

![Schattenbahnhof mit vier Gleisen und einer Messstelle](schattenbahnhof.svg)

**Bahnbetriebswerk:** Die Lok wird auch über die Drehscheibe verfolgt. Eine Messstelle gehört an das Gleis, auf dem Loks aufgegleist oder weggenommen werden.

![Bahnbetriebswerk mit Drehscheibe in drei Varianten](bw.svg)

**Große Anlage mit zwei mbc-80:** An der Grenze liegt auf jeder Seite eine Messstelle.

![Grenze zwischen den Bereichen zweier mbc-80](zwei_mbc80.svg)

## Was schon gemessen ist

Mit einzelnen Loks auf dem Rollenprüfstand:

| Frage | Ergebnis |
| --- | --- |
| Lassen sich Loks gezielt abfragen? | ja, an CS3 und Gleisbox, rund 4,5 bis 5 Abfragen je Sekunde |
| Stört das die fahrende Lok? | nein, sie lief ruckfrei weiter |
| Ist die Antwort im Gleisstrom zu erkennen? | ja, bei zwei Loks an der CS3, im Stand und in Fahrt |

## Was nicht geht

Loks mit MM oder DCC antworten nicht auf die mfx-Abfrage. Man ordnet sie in der App einmal von Hand zu, danach verfolgt sie der mbc-80.

## Wie es weitergeht

- Das Meldemodul mbc-97 für vier Abschnitte ist in Entwicklung.
- Danach folgen Messungen mit mehreren Zügen, beleuchteten Wagen und weiteren Dekodern.
- Schaltplan und Firmware gibt es hier, sobald das Modul fertig ist.

Fragen und Hinweise gern im [Stummiforum](https://www.stummiforum.de/t248526f7-Ein-MBCAN-Projekt-mfx-Loks-im-Gleisabschnitt-erkennen-Projektvorstellung-und-Fragen.html).

Grundlage ist die [Beschreibung des mfx-Schienenformats](https://www.skrauss.de/modellbahn/Schienenformat.pdf) von Stefan Krauß.
