# Mbc84Lib

Arduino-Bibliothek für **mbc-84**: ein 4-fach Servo- und Weichendecoder mit Stellpult.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 4 Servoausgänge mit einstellbaren Endlagen für Rot und Grün.
- Langsame, weiche Bewegungen mit einstellbarer Geschwindigkeit und frei programmierbarem Servoweg.
- 8 Eingänge für ein Stellpult direkt am Modul.
- 8 LEDs zeigen die Stellung an.
- Wird über Motorola-Zubehöradressen geschaltet und kann seine Stellung auf Anforderung zurückmelden.

## Einstellungen an der CS2/CS3

| Einstellung | Bereich | Bedeutung |
|---|---|---|
| MM-Addr | 0...255 | Modulnummer, legt die 4 Adressen fest |

Endlagen, Geschwindigkeit und Servowege sind im Parametriercenter einstellbar.

## Sketche

| Sketch | Board |
|---|---|
| `Mbc84_ATmega644P_HW240106` | ATmega644P (MightyCore) |
| `Mbc84_ATmega644P_HW180203` | ATmega644P (MightyCore), ältere Hardwareversion |
| `Mbc84_RP2040_Pico` | Raspberry Pi Pico |
| `Mbc84_RP2040_Zero` | Waveshare RP2040-Zero |
| `Mbc84_ESP32C3` | ESP32-C3 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

**ESP32-C3:** Zusätzlich wird die Bibliothek `ESP32Servo` benötigt.

## Beispiel-Servowege

Die Dateien im Ordner `Servos` werden im Parametriercenter über *Servoweg laden...* geladen.

| Datei | Bewegung | VZ | Endlagen (RT-max/GN-max) |
|---|---|---|---|
| `linear.txt` | gleichmäßig, Standard | beliebig | beliebig |
| `schranke.txt` | Bahnschranke mit leichtem Nachfedern | 4 | 30 |
| `schranke_links.txt`, `schranke_rechts.txt` | zwei Schrankenbäume, die unterschiedlich nachfedern | 4 | 30 |
| `schuppentor.txt` | Lokschuppentor, langsames Anfahren und Abbremsen | 3...5 | 30 |
| `fluegelsignal.txt` | Flügelsignal mit kurzem Nachschwingen | 1 | ca. 15 |
| `weichenantrieb.txt` | Weiche, schnell und ohne Nachfedern | 0 | ca. 7...10 |

Eigene Servowege bestehen aus 120 Zeilen `Index;Wert` in Hexadezimalschreibweise (Index 00...77, Wert
00...3C).

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc84Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc84Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_schalten_bd_mbc_84.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.01.06](../../../Hardware/mbc_84_ATMEGA644P_24_01_06)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
