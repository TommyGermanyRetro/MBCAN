# Mbc81Lib

Arduino-Bibliothek für **mbc-81**: ein Stellpult mit 32 Tastern (16 Adressen Rot/Grün) und 16
Stellungs-LEDs.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

Die Betriebsart wird im Parametriercenter über „Nutzung“ gewählt:

- **Switchboard:** Ein Tastendruck schaltet den zugehörigen Magnetartikel (Motorola) und die eigene
  LED. Das Modul belegt 16 aufeinanderfolgende Adressen ab der eingestellten Basisadresse.
- **Bus 0 Matrix 1...32 / 33...64:** Ein Tastendruck wird als S88-Kontakt gemeldet und schaltet
  nicht. Die LEDs zeigen die Stellung der Artikel im eingestellten Adressbereich an.

## Einstellungen an der CS2/CS3

| Einstellung | Bereich | Bedeutung |
|---|---|---|
| KeyB | 0...63 | Modulnummer, legt die 16 Adressen fest |

Die Betriebsart ist nur im Parametriercenter einstellbar.

## Sketche

| Sketch | Board | Anschluss der Taster und LEDs |
|---|---|---|
| `Mbc81_ATmega644P_HW240106` | ATmega644P (MightyCore) | Taster über 4 × PCF8574, LEDs direkt |
| `Mbc81_ATmega644P_HW180212` | ATmega644P (MightyCore) | wie HW240106, ältere Hardwareversion |
| `Mbc81_RP2040_Pico` | Raspberry Pi Pico | Taster über 4 × PCF8574, LEDs direkt |
| `Mbc81_RP2040_Zero` | Waveshare RP2040-Zero | Taster über 4 × PCF8574, LEDs über 2 × MCP23017 |
| `Mbc81_ESP32C3` | ESP32-C3 | Taster über 4 × PCF8574, LEDs über 2 × MCP23017 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc81Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc81Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_beobachten_bd_mbc_81.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.01.06](../../../Hardware/mbc_81_ATMEGA644P_24_01_06)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
