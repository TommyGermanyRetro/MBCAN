# Mbc91Lib

Arduino-Bibliothek für **mbc-91**: ein Magnetartikeldecoder für 4 Doppelspulenantriebe mit
Stellpult.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 8 Ausgänge für 4 Weichen oder Signale. Die Impulsdauer ist je Antrieb einstellbar, eine
  Zwangsabschaltung schützt Antriebe ohne Endabschaltung.
- 8 Eingänge für ein Stellpult direkt am Modul.
- 8 LEDs zeigen die Stellung an.
- Die Betriebsart (Impuls oder Wechselschalter) richtet sich nach der Bestückung des Moduls.
- Kann seine Stellung auf Anforderung zurückmelden.

## Sketche

| Sketch | Board | Relais und Stellpult | Stellungsanzeige |
|---|---|---|---|
| `Mbc91_ATmega644P_HW240401` | ATmega644P (MightyCore) | direkt | MCP23S17 |
| `Mbc91_ATmega644P_HW161002` | ATmega644P (MightyCore), ältere Hardwareversion | direkt, ohne Stellpult | direkt |
| `Mbc91_RP2040_Pico` | Raspberry Pi Pico | direkt | MCP23S17 |
| `Mbc91_RP2040_Zero` | Waveshare RP2040-Zero | MCP23S17 | zweiter MCP23S17 |
| `Mbc91_ESP32C3` | ESP32-C3 | MCP23S17 | zweiter MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc91Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc91Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_schalten_bd_mbc_91.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.04.01](../../../Hardware/mbc_91_ATMEGA644P_24_04_01)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
