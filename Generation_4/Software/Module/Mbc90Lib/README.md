# Mbc90Lib

Arduino-Bibliothek für **mbc-90**: ein S88-Rückmeldemodul mit 16 Kontakten.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 16 Kontakteingänge, gegen Masse geschaltet, mit einstellbarer Integrationszeit je Kontakt gegen
  Prellen und kurze Unterbrechungen.
- 16 LEDs zeigen den Zustand der Kontakte an.
- Belegt eine vollständige S88-Moduladresse.
- Meldet Kontaktwechsel sofort an die Zentrale und beantwortet deren Abfragen.

## Einstellungen an der CS2/CS3

| Einstellung | Bedeutung |
|---|---|
| S88-Modulnummer | Adresse des Moduls am S88-Bus |
| K1...K16 | Integrationszeit je Kontakt |

## Sketche

| Sketch | Board | Kontakte | Anzeige |
|---|---|---|---|
| `Mbc90_ATmega644P_HW231125` | ATmega644P (MightyCore) | direkt | 2 × PCF8574 |
| `Mbc90_ATmega644P_HW180304` | ATmega644P (MightyCore), ältere Hardwareversion | direkt | 2 × PCF8574 |
| `Mbc90_RP2040_Pico` | Raspberry Pi Pico | direkt | MCP23S17 |
| `Mbc90_RP2040_Zero` | Waveshare RP2040-Zero | MCP23S17 | MCP23S17 |
| `Mbc90_ESP32C3` | ESP32-C3 | MCP23S17 | MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc90Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc90Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_melden_bd_mbc_90.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 23.11.25, ac (Massekontakt)](../../../Hardware/mbc_90_ATMEGA644P_23_11_25_ac)
- [Hardware ATmega644P, HW 23.11.25, dc (Stromsensor)](../../../Hardware/mbc_90_ATMEGA644P_23_11_25_dc)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
