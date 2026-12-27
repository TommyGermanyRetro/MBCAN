# Mbc89Lib

Eigenständige Arduino-Bibliothek für **mbc-89**, ein Interface für das
Märklin-6021-System (Connect6021). [MBCANLib](../MBCANLib) wird nicht benötigt.

## Funktionen

- Bindet Control Unit 6021, Control 80f, Keyboard 6040/6041 und Memory 6043 an die CS2/CS3/MS2 an.
- Meldet sich an der Zentrale als Connect6021 an und verwaltet bis zu 80 zugeordnete Loks.
- Verbindet STOP und GO der Control Unit mit Stopp und Go der Zentrale, in beide Richtungen.
- Liest das Motorola-Gleissignal einer alten Zentrale direkt am Gleis mit und gibt Fahr- und
  Schaltbefehle weiter.
- Keyboards funktionieren auch ohne Control Unit.

## Einstellungen an der CS2/CS3

| Einstellung | Bedeutung |
|---|---|
| SW Major / SW Minor | gemeldete Softwareversion des Connect6021 |
| Mapping / Mapping & Direkt | Loks nur über die Zuordnung oder auch direkt über die Adresse steuern |
| Keyboard-Basisadresse | Adressblock der Keyboards (1...4) |
| I2C-Takt | Takt des 6021-Busses (40...100 kHz) |
| KeyBx GroupY | Protokoll MM oder DCC je Keyboard und Tastengruppe |

## Sketche

| Sketch | Board | Hinweis |
|---|---|---|
| `Mbc89_ATmega644P_HW220301` | ATmega644P (MightyCore) | feste Anschlüsse für 6021-Bus und Gleissignal |
| `Mbc89_ESP32C3` | ESP32-C3 SuperMini | LEDs, Netzteilerkennung und STOP/GO/EXT über MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

Der RP2040 wird nicht unterstützt.

**Bei der Inbetriebnahme:** Zuerst nur den 6021-Bus anschließen, danach das Gleissignal. Die
Impulslängen der Gleissignal-Erkennung lassen sich bei Bedarf in `Mbc89Com.cpp` (`MAGNET_*`, `LOK_*`)
nachjustieren. Beim ESP32-C3 meldet der serielle Monitor beim Start, ob der MCP23S17 gefunden wurde.

## Installation

1. Den Ordner `Mbc89Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
2. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc89Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Die Aufteilung des Flash-Speichers für Firmware-Updates übernimmt die Arduino-IDE
automatisch aus der Datei `partitions.csv` im Sketch-Ordner.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_beobachten_bd_mbc_89.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 22.03.01](../../../Hardware/mbc_89_ATMEGA644P_22_03_01)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
