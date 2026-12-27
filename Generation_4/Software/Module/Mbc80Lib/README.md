# Mbc80Lib

Arduino-Bibliothek für **mbc-80**: ein Gateway zwischen MBCAN-Bus, Märklin-CS2-Bus und WLAN. Das
Modul hat keine eigenen Schalt- oder Meldeanschlüsse.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- Verbindet den MBCAN-Bus der Zubehörmodule mit dem CAN-Bus der CS2/CS3/MS2.
- Überträgt alle Nachrichten per WLAN an bis zu 3 gleichzeitig verbundene Programme oder Apps, z. B.
  Parametriercenter und mbcNEO-APP.
- Gibt Datenströme der Zentrale (z. B. die Lokliste) vollständig an das WLAN weiter. Stopp, Go und
  Halt haben auch währenddessen Vorrang.
- Meldet sich an der Zentrale als Märklin L88 an.

## Sketche

| Sketch | Board | Firmware | WLAN | benötigt |
|---|---|---|---|---|
| `Mbc80_ATmega644P_HW211001` | ATmega644P (MightyCore) | V2.0.2 | externes ESP8266-Modul | MBCANLib 1.2.3, ESP8266-Firmware 1.06 |
| `Mbc80_RP2040_Pico` | Raspberry Pi Pico | V1.0.2 | externes ESP8266-Modul | MBCANLib ab 1.2.1, ESP8266-Firmware 1.06 |
| `Mbc80_RP2040_Zero_HW260805` | Waveshare RP2040-Zero | V1.0.3 | externes ESP8266-Modul | MBCANLib ab 1.2.2, ESP8266-Firmware 1.06 |
| `Mbc80_ESP32C3_HW260805` | ESP32-C3 | V1.0.4 | im Prozessor, mit Setup-Webportal | MBCANLib ab 1.2.1 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

Die ESP8266-Firmware liegt unter [Mbc80ESP8266](../Mbc80ESP8266/mbc_80_esp8266_1_06).

**ATmega644P:** Das Modul puffert wegen seines kleinen RAM nur rund 3 KB Datenstrom am Stück. Bei
größeren Konfigurationsdaten können Nachrichten verloren gehen. Für große Datenmengen sind ESP32-C3
oder RP2040 besser geeignet.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc80Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc80Lib* öffnen.

**ATmega644P:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644P/644PA** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_beobachten_bd_mbc_80.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 21.10.01](../../../Hardware/mbc_80_ATMEGA644P_21_10_01)
- [Hardware ESP32-C3, HW 26.08.05](../../../Hardware/mbc_80_ESP32C3_26_08_05)
- [Hardware RP2040 Zero, HW 26.08.05](../../../Hardware/mbc_80_RP2040ZERO_26_08_05)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
