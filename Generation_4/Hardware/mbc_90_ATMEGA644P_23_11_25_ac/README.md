# mbc-90 ac (ATmega644P, HW 23.11.25)

S88-Rückmeldedecoder mit 16 Kontakten und Stellungsanzeige. Prozessor ATmega644P, Hardwareversion 23.11.25, Variante ac: Rückmeldung über Massekontakt, vor allem für Märklin-3-Leiter.

| Datei | Inhalt |
| --- | --- |
| [mbc_90_23_11_25_ac.sch](mbc_90_23_11_25_ac.sch) | Schaltplan (Eagle) |
| [mbc_90_23_11_25_ac_blatt_1.pdf](mbc_90_23_11_25_ac_blatt_1.pdf) | Schaltplan Blatt 1 (PDF) |
| [mbc_90_23_11_25_ac_blatt_2.pdf](mbc_90_23_11_25_ac_blatt_2.pdf) | Schaltplan Blatt 2 (PDF) |
| [mbc_90_23_11_25_ac.brd](mbc_90_23_11_25_ac.brd) | Platinenlayout (Eagle) |

Firmware: [Mbc90Lib](../../Software/Module/Mbc90Lib)

## Modul

![mbc-90 ac Modul](img_mbc_90_ac_modul.jpg)

## Platine

![mbc-90 ac Platine](img_mbc_90_ac_platine.jpg)

> **Hinweis für Platinen, die vor dem 01.01.2027 gefertigt wurden:** Pin 2 des Optokopplers OK101 ist dort nicht mit Masse verbunden. Der automatische Busabschluss bleibt deshalb ausgeschaltet, wenn das Modul am Ende des Busses sitzt. Abhilfe schafft eine Drahtbrücke auf der Lötseite von Pin 2 des OK101 zur Masse. Die Eagle-Dateien in diesem Ordner sind bereits korrigiert.

## Schaltplan

[![mbc-90 ac Schaltplan Blatt 1](img_mbc_90_ac_schaltplan_blatt_1.png)](mbc_90_23_11_25_ac_blatt_1.pdf)

[![mbc-90 ac Schaltplan Blatt 2](img_mbc_90_ac_schaltplan_blatt_2.png)](mbc_90_23_11_25_ac_blatt_2.pdf)
