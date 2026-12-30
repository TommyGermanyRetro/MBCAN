# Mbc88Lib

Arduino-Bibliothek für **mbc-88**: ein S88-Rückmeldemodul mit 8 Kontakten.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 8 Kontakteingänge, gegen Masse geschaltet, mit einstellbarer Integrationszeit je Kontakt gegen
  Prellen und kurze Unterbrechungen.
- 8 LEDs zeigen den Zustand der Kontakte an.
- Belegt wahlweise die Kontakte 1-8 oder 9-16 einer S88-Moduladresse („Halbmodul“).
- Meldet Kontaktwechsel sofort an die Zentrale und beantwortet deren Abfragen.

## Sketche

| Sketch | Board | Anschluss der Kontakte und LEDs |
|---|---|---|
| `Mbc88_ATmega644P_HW240106` | ATmega644P (MightyCore) | direkt am Prozessor |
| `Mbc88_ATmega644P_HW180329` | ATmega644P (MightyCore) | wie HW240106, ältere Hardwareversion |
| `Mbc88_RP2040_Pico` | Raspberry Pi Pico | direkt am Prozessor |
| `Mbc88_RP2040_Zero` | Waveshare RP2040-Zero | über MCP23S17 |
| `Mbc88_ESP32C3` | ESP32-C3 | über MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc88Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc88Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_melden_bd_mbc_88.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.01.06, ac (Massekontakt)](../../../Hardware/mbc_88_ATMEGA644P_24_01_06_ac)
- [Hardware ATmega644P, HW 24.01.06, dc (Stromsensor)](../../../Hardware/mbc_88_ATMEGA644P_24_01_06_dc)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
