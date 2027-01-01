# Generation 2 (2010–2012)

Die ersten MBCAN-Module mit ATmega8 und CAN-Controller MCP2515. Dieser Ordner enthält zu vier Modulen Schaltplan, Platinenlayout, Quellcode und HEX-Datei.

Für einen Neubau sind die Module der [Generation 4](../Generation_4) die bessere Wahl. Die 2. Generation ist als Anschauungsmaterial gedacht und für alle, die noch Platinen aus dieser Zeit haben. Mehr zur Entstehung steht in der [Historie](../Historie/README.md).

| Modul | Aufgabe | Controller | Hardware | Firmware |
| :---: | --- | --- | --- | --- |
| mbc-80 | Interface: CAN-Bus, s88-Bus und Gleissignal, Anmeldung der Module | ATmega8 | [Plan und Platine](mbc-80/Hardware) | [mbc_s88can](mbc-80/Firmware) |
| mbc-83 | Decoder für 4 Doppelspulenantriebe mit Rückmeldung | 2 × ATmega8 | [Plan und Platine](mbc-83/Hardware) | [mbc83v0_2](mbc-83/Firmware) und [mbc_i2c_avr_xd](mbc-83/Firmware_IO) |
| mbc-84 | Decoder für 4 Dauerkontakte mit Rückmeldung | ATmega8 | [Plan und Platine](mbc-84/Hardware) | [mbc84v0_6](mbc-84/Firmware) |
| mbc-88 | Rückmelder, 8-fach | ATmega8 | [Plan und Platine](mbc-88/Hardware) | [mbc88v0_1](mbc-88/Firmware) |

Die Nummern mbc-83 und mbc-84 haben heute eine andere Bedeutung, siehe [Modulnummern im Wandel](../Historie/README.md#modulnummern-im-wandel).

## Hinweise zu den Modulen

**mbc-80**
- Der Schalter S101 wählt den s88-Strang A bis D, beide Schalter aus bedeutet Strang A.
- Die Firmware wurde 2027 korrigiert: Der Schalter S101 wird ausgewertet, und alle 31 s88-Module mit je 16 Kontakten werden richtig zugeordnet.

**mbc-83**
- Der zweite ATmega8 (IC202) schaltet die Relais und liest ihre Stellung. Er bekommt das Programm aus dem Ordner `Firmware_IO`.
- IC202 läuft mit dem internen Takt von 8 MHz, IC103 mit dem externen Oszillator von 16 MHz.
- Die Steckbrücke JP102 legt fest, welcher Controller programmiert wird: 1-2 für IC202, 2-3 für IC103. Im Betrieb verbindet sie 3-4.

**mbc-83, mbc-84 und mbc-88**
- Die Messung der Versorgungsspannung wurde 2027 korrigiert: Sie nutzt jetzt die Referenz AREF (+5 V), wie im Schaltplan vorgesehen.

## Firmware selbst übersetzen

Jeder Firmware-Ordner enthält ein Makefile für den Compiler avr-gcc. Der Aufruf `make` erzeugt die HEX-Datei neu. Alle Schaltpläne und Platinen sind im Format von Eagle gespeichert, die Schaltpläne zusätzlich als PDF.
