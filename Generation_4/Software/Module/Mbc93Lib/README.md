# Mbc93Lib

Arduino-Bibliothek für **mbc-93**: ein Überwachungs- und Steuermodul für einen externen mfx-fähigen
Booster auf Basis des Märklin 6017, mit Lüftersteuerung.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- Schaltet den Booster ein und aus und signalisiert einen Kurzschluss.
- Erkennt Kurzschlüsse mit einstellbarer Latenzzeit, damit die mfx-Rückmeldung nicht als Kurzschluss
  gewertet wird.
- Löst bei einem Kurzschluss System-Stopp für die gesamte Anlage aus und reagiert selbst auf Stopp
  und Go der Zentrale.
- Regelt einen Lüfter nach der Temperatur, zwischen 20 und 60 °C stufenlos.
- Zeigt der Zentrale die Messwerte „ON Track“ und „Kurzschluss“ an.
- Meldet der Zentrale eine einstellbare Booster-Softwareversion (Vorgabe 3.85), damit sie kein
  Update anfordert.

## Einstellungen an der CS2/CS3

| Einstellung | Bereich | Bedeutung |
|---|---|---|
| SW Major / SW Minor | 1...255 | gemeldete Booster-Softwareversion |
| KS x 50 ms | 1...20 | Latenzzeit der Kurzschlusserkennung, 48 ms je Schritt |

## Sketche

| Sketch | Board | Anschluss der LEDs und der Netzteilerkennung |
|---|---|---|
| `Mbc93_ATmega644_HW240501` | ATmega644 (MightyCore) | direkt am Prozessor |
| `Mbc93_RP2040_Pico` | Raspberry Pi Pico | direkt am Prozessor |
| `Mbc93_RP2040_Zero` | Waveshare RP2040-Zero | über MCP23017 |
| `Mbc93_ESP32C3` | ESP32-C3 | über MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc93Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc93Lib* öffnen.

**ATmega644:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644/644A** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_beobachten_bd_mbc_93.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.05.01](../../../Hardware/mbc_93_ATMEGA644P_24_05_01)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
