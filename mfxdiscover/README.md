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
5. Die App zeigt die Lok im Gleisbild an und verfolgt sie bis zur nächsten Messstelle.

## Was schon gemessen ist

Mit einzelnen Loks auf dem Rollenprüfstand:

| Frage | Ergebnis |
| --- | --- |
| Lassen sich Loks gezielt abfragen? | ja, an CS3 und Gleisbox, rund 4,5 bis 5 Abfragen je Sekunde |
| Stört das die fahrende Lok? | nein, sie lief ruckfrei weiter |
| Ist die Antwort im Gleisstrom zu erkennen? | ja, bei zwei Loks an der CS3, im Stand und in Fahrt |

## Was nicht geht

Loks mit MM oder DCC antworten nicht auf die mfx-Abfrage. Man ordnet sie in der App von Hand zu, danach werden sie mitverfolgt.

## Wie es weitergeht

- Das Meldemodul mbc-97 für vier Abschnitte ist in Entwicklung.
- Danach folgen Messungen mit mehreren Zügen, beleuchteten Wagen und weiteren Dekodern.
- Schaltplan und Firmware gibt es hier, sobald das Modul fertig ist.

Fragen und Hinweise gern im [Stummiforum](https://www.stummiforum.de/t248526f7-Ein-MBCAN-Projekt-mfx-Loks-im-Gleisabschnitt-erkennen-Projektvorstellung-und-Fragen.html).

Grundlage ist die [Beschreibung des mfx-Schienenformats](https://www.skrauss.de/modellbahn/Schienenformat.pdf) von Stefan Krauß.
