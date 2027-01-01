# 1. Stecker, Abschluss und Versorgung

[Zurück zur Übersicht](README.md)

Die Module werden mit handelsüblichen, 1:1 belegten Netzwerkkabeln (RJ45) verbunden, immer von OUT nach IN. Das Kabel führt die Daten, die Versorgung und bei den Boostern auch das Gleissignal.

## Pinbelegung

![Belegung der Buchsen IN und OUT](Bilder/img_stecker_belegung.svg)

| Pin | IN | OUT | Aufgabe |
| :---: | --- | --- | --- |
| 1 | TRACK BRAUN | TRACK BRAUN | Gleissignal, nur am Booster mbc-93 und am Hub mbc-95 genutzt |
| 2 | TRACK ROT | TRACK ROT | Gleissignal, nur am Booster mbc-93 und am Hub mbc-95 genutzt |
| 3 | GND | Terminierung | Erkennt, ob ein weiteres Modul folgt |
| 4, 5 | GND | GND | Masse |
| 6 | 18 V DC | 18 V DC | Versorgung der Module |
| 7 | CAN-L | CAN-L | Daten |
| 8 | CAN-H | CAN-H | Daten |

- Das mbc-80 hat nur eine Buchse, denn es bildet den Anfang des Busses. Die Pins 1 bis 3 sind dort nicht belegt.
- Bei den übrigen Modulen der aktuellen Hardware sind die Pins 1 und 2 nicht angeschlossen. Sie reichen das Gleissignal also nicht weiter. Booster mbc-93 werden deshalb direkt hintereinander am Hub mbc-95 angeschlossen.

> **Achtung:** Die Belegung ist an ESU angelehnt, aber nicht dafür gedacht, Geräte anderer Hersteller anzuschließen. Besonders mit Gleissignal auf dem Kabel besteht Kurzschlussgefahr. Auch Netzwerkgeräte wie Router oder Switches gehören nicht an diese Buchsen.

## Automatischer Busabschluss

Ein CAN-Bus ist eine Linie und braucht an beiden Enden einen Widerstand von 120 Ω. Am Anfang ist er im mbc-80 fest eingebaut. Am Ende schaltet ihn das letzte Modul selbst ein:

![Automatischer Abschluss am letzten Modul](Bilder/img_terminierung.svg)

- **OUT belegt:** Pin 3 wird im nächsten Modul mit Masse verbunden. Der Optokoppler sperrt, der Widerstand ist abgeschaltet.
- **OUT frei:** Der Optokoppler leitet und legt den Widerstand zwischen CAN-H und CAN-L.

Ein Abschlussstecker oder Schalter ist nicht nötig. Nur IN und OUT dürfen nicht vertauscht werden, sonst fehlt die Masse an Pin 3 und der Widerstand bleibt auch mitten im Bus eingeschaltet.

## Versorgung

- Das Netzteil am mbc-80 versorgt über Pin 6 auch die übrigen Module. Üblich sind 18 V DC, mehr als 24 V sind nicht zulässig.
- Jede Leitung und jede Steckverbindung kostet etwas Spannung. An langen Linien oder bei vielen Verbrauchern wird deshalb an weiteren Modulen ein Netzteil angesteckt.
- Die Einspeisung ist über eine Diode entkoppelt. Mehrere Netzteile am selben Bus stören sich nicht.
- Auf jedem Modul erzeugt ein Schaltregler daraus die 5 V für die Elektronik.
- Das Modul misst die Spannung am Bus und zeigt sie im Parametriercenter an. Ist sie zu niedrig, blinkt die Status-LED rot: bei Firmware der Generation 3 unter etwa 16 V, bei Generation 4 unter 11 V. Dann fehlt eine Einspeisung in der Nähe.
