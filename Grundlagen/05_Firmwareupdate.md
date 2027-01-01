# 5. Firmwareupdate über CAN

[Zurück zur Übersicht](README.md)

Jedes Modul mit Prozessor kann seine Firmware über den Bus erhalten. Es bleibt dazu an seinem Platz in der Anlage. Die Bedienung beschreibt die [Anleitung zum Parametriercenter](../Generation_4/Dokumente/mbc_verwalten_bd_parametriercenter.pdf).

## Das Prinzip

Der Prozessor kann sein eigenes Programm nicht überschreiben, während es läuft und Daten empfängt. Deshalb wird die neue Firmware zuerst in einem zweiten Speicher abgelegt und erst nach vollständiger Übertragung eingespielt.

![Ablauf des Firmwareupdates](Bilder/img_firmwareupdate.svg)

1. Das Parametriercenter teilt die HEX-Datei in Seiten zu 256 Byte und sendet sie mit je 4 Byte pro CAN-Nachricht.
2. Das Modul bestätigt die Daten und schreibt sie in das externe EEPROM. Die bisherige Firmware arbeitet dabei weiter.
3. Nach der letzten Seite fragt das Parametriercenter, ob das Update ausgeführt werden soll. Ein Abbruch ist bis hierher ohne Folgen.
4. Das Modul startet neu. Der Bootloader übernimmt.

## Der Bootloader im ATmega644P

Der Bootloader läuft bei jedem Start vor der Firmware:

1. Er liest die erste Seite im EEPROM. Eine Kennung zeigt an, ob eine neue Firmware bereitliegt. Wenn nicht, startet er die vorhandene.
2. Er liest die neue Firmware einmal vollständig und prüft die Checksumme jeder Zeile. Geschrieben wird dabei nichts.
3. Erst nach fehlerfreier Prüfung programmiert er den Prozessor.
4. Er löscht die Kennung und startet die neue Firmware.

Die Status-LED zeigt, was geschieht:

| Status-LED | Bedeutung |
| --- | --- |
| 1-mal orange | Keine neue Firmware, das vorhandene Programm startet |
| 2-mal orange | Neue Firmware gefunden, Prüfung beginnt |
| 3-mal orange | Prüfung bestanden, Programmierung beginnt |
| 5-mal grün | Programmierung fertig, die neue Firmware startet |
| 5-mal rot | Datei fehlerhaft, das vorhandene Programm startet |
| dauerhaft rot blinkend | Fehler beim Programmieren. Aus- und Einschalten startet einen neuen Versuch, hilft das nicht, muss das Modul über ISP neu bespielt werden |

> **Achtung:** Während der Programmierung sollte die Versorgung nicht ausfallen. Passiert es doch, beginnt der Bootloader beim nächsten Einschalten von vorn, denn die Kennung wird erst nach erfolgreicher Programmierung gelöscht. Nur wenn auch das nicht gelingt, muss das Modul über die ISP-Schnittstelle neu bespielt werden.

## Voraussetzungen am Modul

- **Externes EEPROM 25LC1024** (128 KByte, SPI-Anschluss). Es ist auf allen aktuellen Platinen mit ATmega644P vorgesehen.
- **Bootloader** im Prozessor. Er wird bei der Erstprogrammierung über ISP mit der Datei `*_isp.hex` aufgespielt.
- **Fuses** für den Bootbereich: BOOTSZ1 = 0, BOOTSZ0 = 1, BOOTRST programmiert.

Quellcode und weitere Angaben stehen unter [Generation_3/Software/Quellcode](../Generation_3/Software/Quellcode/README.md).

## ESP32-C3 und RP2040

Die Übertragung über den Bus ist gleich. Als Zwischenspeicher dient ein externer Flash-Baustein W25Q64. Statt des eigenen Bootloaders spielt die OTA-Funktion des Prozessors die Firmware ein. Sie schreibt in einen zweiten, dafür reservierten Speicherbereich. Näheres steht in der [MBCANLib](../Generation_4/Software/Module/MBCANLib/README.md).
