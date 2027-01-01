# mbc-90 dc (ATmega644P, HW 23.11.25)

S88-Rückmeldedecoder mit 16 Kontakten und Stellungsanzeige. Prozessor ATmega644P, Hardwareversion 23.11.25, Variante dc: Rückmeldung über Stromsensor, für alle Systeme.

| Datei | Inhalt |
| --- | --- |
| [mbc_90_23_11_25_dc.sch](mbc_90_23_11_25_dc.sch) | Schaltplan (Eagle) |
| [mbc_90_23_11_25_dc_blatt_1.pdf](mbc_90_23_11_25_dc_blatt_1.pdf) | Schaltplan Blatt 1 (PDF) |
| [mbc_90_23_11_25_dc_blatt_2.pdf](mbc_90_23_11_25_dc_blatt_2.pdf) | Schaltplan Blatt 2 (PDF) |
| [mbc_90_23_11_25_dc_blatt_3.pdf](mbc_90_23_11_25_dc_blatt_3.pdf) | Schaltplan Blatt 3 (PDF) |
| [mbc_90_23_11_25_dc.brd](mbc_90_23_11_25_dc.brd) | Platinenlayout (Eagle) |

Firmware: [Mbc90Lib](../../Software/Module/Mbc90Lib)

## Modul

![mbc-90 dc Modul](img_mbc_90_dc_modul.jpg)

## Platine

![mbc-90 dc Platine](img_mbc_90_dc_platine.jpg)

> **Hinweis für Platinen, die vor dem 01.01.2027 gefertigt wurden:** Pin 2 des Optokopplers OK101 ist dort nicht mit Masse verbunden. Der automatische Busabschluss bleibt deshalb ausgeschaltet, wenn das Modul am Ende des Busses sitzt. Abhilfe schafft eine Drahtbrücke auf der Lötseite von Pin 2 des OK101 zur Masse. Die Eagle-Dateien in diesem Ordner sind bereits korrigiert.

## Schaltplan

[![mbc-90 dc Schaltplan Blatt 1](img_mbc_90_dc_schaltplan_blatt_1.png)](mbc_90_23_11_25_dc_blatt_1.pdf)

[![mbc-90 dc Schaltplan Blatt 2](img_mbc_90_dc_schaltplan_blatt_2.png)](mbc_90_23_11_25_dc_blatt_2.pdf)

[![mbc-90 dc Schaltplan Blatt 3](img_mbc_90_dc_schaltplan_blatt_3.png)](mbc_90_23_11_25_dc_blatt_3.pdf)
