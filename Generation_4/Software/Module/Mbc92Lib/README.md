# Mbc92Lib

Arduino-Bibliothek für **mbc-92**: ein Magnetartikeldecoder für 4 Doppelspulenantriebe mit Stellpult
und wählbarer Ausgangsart.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 8 Ausgänge für 4 Weichen oder Signale. Die Impulsdauer ist je Antrieb einstellbar, eine
  Zwangsabschaltung schützt Antriebe ohne Endabschaltung.
- Die Ausgangsart ist je Antrieb wählbar: Impulsausgang oder Wechselschalter, bei dem die zuletzt
  geschaltete Seite eingeschaltet bleibt.
- 8 Eingänge für ein Stellpult direkt am Modul.
- 4 LEDs zeigen die Stellung an, eine je Antrieb.
- Kann seine Stellung auf Anforderung zurückmelden.

## Sketche

| Sketch | Board | Relais und Stellpult | Stellungsanzeige |
|---|---|---|---|
| `Mbc92_ATmega644P_HW240720` | ATmega644P (MightyCore) | direkt | direkt |
| `Mbc92_RP2040_Pico` | Raspberry Pi Pico | direkt | MCP23S17 |
| `Mbc92_RP2040_Zero` | Waveshare RP2040-Zero | MCP23S17 | zweiter MCP23S17 |
| `Mbc92_ESP32C3` | ESP32-C3 | MCP23S17 | zweiter MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

**Bei der Inbetriebnahme prüfen:** ob die Stellungsanzeige richtig herum leuchtet (LED-Polarität).

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc92Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc92Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_schalten_bd_mbc_92.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.07.20](../../../Hardware/mbc_92_ATMEGA644P_24_07_20)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
