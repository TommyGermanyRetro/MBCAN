# Mbc83Lib

Arduino-Bibliothek für **mbc-83**: ein 4-fach Relais- und Magnetartikeldecoder mit Dimmerausgang und
Stellpult.

Sie baut auf [MBCANLib](../MBCANLib) auf.

## Funktionen

- 4 Doppelausgänge (Rot/Grün) mit Impulsbetrieb. Die Impulsdauer ist je Ausgang einstellbar und wird
  durch die Abschaltzeit „Auto-Aus“ begrenzt.
- 4 Rückmeldeeingänge erfassen die tatsächliche Stellung der Relais, auch nach dem Einschalten.
- 8 Eingänge für ein Stellpult direkt am Modul.
- 1 Dimmerausgang (PWM).
- Wird über Motorola-Zubehöradressen geschaltet und kann seine Stellung auf Anforderung zurückmelden.
- Ausgänge lassen sich im Parametriercenter als reine Meldung ohne Relaisimpuls einrichten.

## Einstellungen an der CS2/CS3

| Einstellung | Bereich | Bedeutung |
|---|---|---|
| MM-Addr | 0...255 | Basisadresse |
| Auto-Aus x10ms | 1...254 | längste Einschaltdauer der Ausgänge |
| Meldezyklus | aus/ein | Rückmeldung der Stellung auf Anforderung |
| Dimmer | 0...200 | Helligkeit |

Impulsdauer und Art der Ausgänge sind im Parametriercenter einstellbar.

## Sketche

| Sketch | Board | Anschluss von Relais, Rückmeldung und Stellpult |
|---|---|---|
| `Mbc83_ATmega644_HW240323` | ATmega644 (MightyCore) | direkt am Prozessor |
| `Mbc83_ATmega644_HW180210` | ATmega644 (MightyCore) | wie HW240323, ältere Hardwareversion |
| `Mbc83_RP2040_Pico` | Raspberry Pi Pico | Rückmeldung über einen Portexpander MCP23x17, Rest direkt |
| `Mbc83_RP2040_Zero` | Waveshare RP2040-Zero | über 2 Portexpander MCP23x17 |
| `Mbc83_ESP32C3` | ESP32-C3 | über 2 Portexpander MCP23x17 |

Die Pinbelegung steht im Kopfkommentar des jeweiligen Sketches.

**Bei der Inbetriebnahme prüfen:** Polarität der Relais und Eignung des Dimmer-Pins, siehe Kopfkommentar
des Sketches.

## Installation

1. [MBCANLib](../MBCANLib) installieren.
2. Den Ordner `Mbc83Lib` nach `<Arduino-Sketchbook>/libraries` kopieren.
3. Arduino-IDE neu starten und den Sketch unter *Datei → Beispiele → Mbc83Lib* öffnen.

**ATmega644:** Vor dem ersten Einsatz den MBCAN-Bootloader einmalig per ISP aufspielen und als Variante
**644/644A** wählen. Die Anleitung liegt im Sketch-Ordner unter `Bootloaderinfos_MightyCore`.

**ESP32-C3:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Partition Scheme* den
Eintrag *Custom* wählen. Die Datei `partitions.csv` liegt im Sketch-Ordner.

**RP2040:** Für Firmware-Updates über das Parametriercenter unter *Werkzeuge → Flash Size* eine Variante
mit „OTA“ wählen.

## Weitere Unterlagen

- [Bedienungsanleitung](../../../Dokumente/mbc_schalten_bd_mbc_83.pdf)
- [Einstellungen über die CS2/CS3 im Detail](../../../Dokumente/CAN_Konfigurationsuebersicht.md)
- [Hardware ATmega644P, HW 24.03.23](../../../Hardware/mbc_83_ATMEGA644P_24_03_23)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
