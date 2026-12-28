# Mbc82Lib

Arduino-Bibliothek für **mbc-82**: ein Überwachungs- und Steuermodul für einen externen mfx-fähigen
Booster.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- Schaltet den Booster ein und aus und signalisiert einen Kurzschluss.
- Erkennt Kurzschlüsse mit einstellbarer Latenzzeit, damit die mfx-Rückmeldung nicht als Kurzschluss
  gewertet wird.
- Löst bei einem Kurzschluss System-Stopp für die gesamte Anlage aus und reagiert selbst auf Stopp
  und Go der Zentrale.
- Zeigt der Zentrale die Messwerte „ON Track“ und „Kurzschluss“ an.
- Meldet der Zentrale eine einstellbare Booster-Softwareversion (Vorgabe 3.81), damit sie kein
  Update anfordert.

## Einstellungen an der CS2/CS3

| Einstellung | Bereich | Bedeutung |
|---|---|---|
| SW Major / SW Minor | 1...255 | gemeldete Booster-Softwareversion |
| KS x 50 ms | 1...20 | Latenzzeit der Kurzschlusserkennung, 48 ms je Schritt |

## Sketche

| Sketch | Board | Anschluss der LEDs und der Netzteilerkennung |
|---|---|---|
| `Mbc82_ATmega644P_HW210301` | ATmega644P (MightyCore) | direkt am Prozessor |
| `Mbc82_RP2040_Pico` | Raspberry Pi Pico | direkt am Prozessor |
| `Mbc82_RP2040_Zero` | Waveshare RP2040-Zero | über MCP23017 |
| `Mbc82_ESP32C3` | ESP32-C3 | über MCP23S17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc82Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc82Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_beobachten_bd_mbc_82.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 21.03.01](../../../Hardware/mbc_82_ATMEGA644P_21_03_01)
- Schaltungsprinzip der mfx-Rückmeldung: [persmodelrailroad.net](http://www.persmodelrailroad.net/mfx_boost.html)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
