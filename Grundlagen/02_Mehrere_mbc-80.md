# 2. Mehr als 100 Module

[Zurück zur Übersicht](README.md)

Die CAN-Bausteine der Module erlauben rund 100 Teilnehmer an einem Bus. Für größere Anlagen wird ein weiteres mbc-80 an die Zentrale angeschlossen. Es eröffnet einen eigenen, galvanisch getrennten MBCAN-Bus.

![Zwei mbc-80 an einer Zentrale](Bilder/img_mehrere_mbc80.svg)

## Anschluss an die Zentrale

| Verteiler (Märklin) | Kabel zum mbc-80 | Zentrale |
| --- | --- | --- |
| Terminal 60145 oder Vorgänger 60125 | 7-polig auf 6-polig | CS2, CS3 |
| MS II-Hub 60122 | 10-polig auf 6-polig | MS2 mit Gleisbox |

Die Anschlussbilder dazu stehen in den [Anschlusskonzepten](../Anschlusskonzepte/README.md#mehrere-mbc-80-an-einer-zentrale).

- Die Befehle der Zentrale erreichen alle Busse. Weichen und Signale dürfen an jedem Bus hängen.
- Die Module der verschiedenen Busse tauschen ihre Nachrichten über den CAN-Bus der Zentrale aus.
- Jedes mbc-80 hat sein eigenes WLAN und damit eine eigene IP-Adresse.

## Rückmelder und LinkS88-Kennung

Gegenüber CS2 und CS3 tritt jedes mbc-80 als LinkS88 auf und hat eine eigene Kennung.

- Fragen der Zentrale nach Rückmeldekontakten gibt das mbc-80 nur dann an seinen Bus weiter, wenn sie seine Kennung tragen.
- In die Meldungen seiner Module mbc-88 und mbc-90 trägt es diese Kennung ein. So ordnet die Zentrale jeden Kontakt dem richtigen Bus zu.
- Im Kontaktfenster der CS3 wird zuerst das mbc-80 gewählt, danach Bus, Modul und Kontakt.
- Modulnummern müssen nur innerhalb eines MBCAN-Busses eindeutig sein. Am zweiten mbc-80 beginnen sie wieder bei 1.

## Anzahl der Kontakte

Die Zählweise folgt dem LinkS88 mit drei Bussen zu je 31 Modulen:

| Modulnummer | Bus in der Zentrale | Modul in der Zentrale |
| :---: | :---: | :---: |
| 1 … 31 | 1 | Modulnummer |
| 32 … 62 | 2 | Modulnummer − 31 |
| 63 … 93 | 3 | Modulnummer − 62 |
| 0 | Direkt | 16 Kontakte am mbc-90 |

- Je mbc-80 sind das 93 Module zu 16 Kontakten, also bis zu **1488 Kontakte**.
- Dazu kommen die 16 direkten Kontakte (Modulnummer 0) und eine Tastenmatrix mit 64 Tasten aus zwei mbc-81.
- Ein mbc-90 belegt eine ganze Modulnummer. Zwei mbc-88 mit je 8 Kontakten teilen sich eine.
