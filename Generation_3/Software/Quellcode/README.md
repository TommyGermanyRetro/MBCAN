# Quellcode der 3. Generation

Dieser Ordner enthält die Quellcodes der Firmware, die als HEX-Dateien unter [Generation_3/Software](..) liegen. Alle Module der 3. Generation arbeiten mit dem ATmega644P bei 16 MHz und sind in C geschrieben.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `mbc_lib` | Gemeinsame Bibliothek aller Module (CAN über MCP2515, Kommunikation, EEPROM, ADC, 1-Wire DS18x20, I2C, Statusanzeige) |
| `mbc_XX_<HW>_<FW>` | Atmel-Studio-Projektmappe je Modul, Hardwareversion und Firmwareversion |
| `mbc_bootloader` | CAN-Bootloader aller Module |

Der Name eines Projekts setzt sich aus Modultyp, Hardwareversion (JJ_MM_TT) und Firmwareversion zusammen: `mbc_83_24_03_23_1_01` ist der mbc-83 für die Hardware 24.03.23 mit der Firmware 1.01.

Die Projekte binden die Bibliothek über den relativen Pfad `..\..\mbc_lib` ein. Die Ordnerstruktur muss deshalb erhalten bleiben.

Den Sketch für das ESP8266-01 des mbc-80 gibt es als Arduino-Sketch unter [mbc_80_esp8266_1_05](../mbc_80_esp8266_1_05).

## Übersetzen

- Entwicklungsumgebung: Atmel Studio 7 (heute Microchip Studio) mit AVR-GCC
- Controller: ATmega644P, `F_CPU=16000000UL`
- Die HEX-Dateien wurden mit der Konfiguration `Debug` erzeugt.
- Bootloader: Linkeroption `-Ttext=0xf000` (Byteadresse). Fuses: BOOTSZ1 = 0, BOOTSZ0 = 1 (2048 Worte, Boot-Reset 0x7800), BOOTRST programmiert.

Die Firmware gibt es in zwei Formen:

- `*_upgrade.hex`: nur die Firmware, zum Update über den CAN-Bus mit dem Parametriercenter
- `*_isp.hex`: Firmware und Bootloader in einer Datei, zur Erstprogrammierung über ISP

Für eine eigene ISP-Datei werden das HEX der Firmware und das HEX des Bootloaders zusammengefügt: In der Firmware-Datei die letzte Zeile `:00000001FF` löschen und die Bootloader-Datei vollständig anhängen.

## Zuordnung zu den HEX-Dateien

Alle HEX-Dateien unter Generation_3/Software wurden am 23.12.2026 aus den Quellen in diesem Ordner neu übersetzt (Atmel-Toolchain 3.6.2, Konfiguration `Debug`). Die Dateien zum mbc-89 stammen vom 01.01.2027. Ein Build des jeweiligen Projekts ergibt die Firmware Byte für Byte.

| HEX-Datei | Projekt |
| --- | --- |
| mbc_80_18_02_03_2_16 | mbc_80_18_02_03_2_16 |
| mbc_80_18_02_03_3_17 | mbc_80_18_02_03_3_17 |
| mbc_80_21_10_01_1_17 | mbc_80_21_10_01_1_17 |
| mbc_81_18_02_12_2_16 | mbc_81_18_02_12_2_16 |
| mbc_81_24_01_06_1_00 | mbc_81_24_01_06_1_00 |
| mbc_82_21_03_01_2_16 | mbc_82_21_03_01_2_16 |
| mbc_83_18_02_10_2_17 | mbc_83_18_02_10_2_17 |
| mbc_83_24_03_23_1_01 | mbc_83_24_03_23_1_01 |
| mbc_84_18_02_03_2_16 | mbc_84_18_02_03_2_16 |
| mbc_84_24_01_06_1_00 | mbc_84_24_01_06_1_00 |
| mbc_85_22_07_31_1_00 | mbc_85_22_07_31_1_00 |
| mbc_86_24_02_20_1_00 | mbc_86_24_02_20_1_00 |
| mbc_87_19_11_17_3_00 | mbc_87_19_11_17_3_00 |
| mbc_88_18_03_29_2_16 | mbc_88_18_03_29_2_16 |
| mbc_88_24_01_06_1_00 | mbc_88_24_01_06_1_00 |
| mbc_89_22_03_01_2_17 | mbc_89_22_03_01_2_17 |
| mbc_90_18_03_04_2_16 | mbc_90_18_03_04_2_16 |
| mbc_90_23_11_25_1_00 | mbc_90_23_11_25_1_00 |
| mbc_91_24_04_01_1_01 | mbc_91_24_04_01_1_01 |
| mbc_92_24_07_20_1_00 | mbc_92_24_07_20_1_00 |
| mbc_93_24_05_01_1_01 | mbc_93_24_05_01_1_01 |

Alle `*_isp.hex` enthalten denselben MBCAN-Bootloader aus `mbc_bootloader`.

Der Bootloader wurde mit avr-gcc 4.9.2 (Atmel-Toolchain 3.5.4), Optimierung `-O1` und ATmega_DFP 1.1.130 übersetzt. Mit diesen Werkzeugen ergibt `mbc_bootloader` den Bootloader Byte für Byte, mit dem aktuellen avr-gcc 5.4.0 nicht.

## Lizenz und Fremdbestandteile

Es gilt die MIT-Lizenz des Repositorys ([LICENSE.txt](../../../LICENSE.txt)). Davon abweichend:

- Der Abschnitt „AS5600-Sensor“ in `mbc_lib/mbc_i2c_port.c` stammt von Christian Laguigner (© 2022).
- Die Bootloader beruhen auf einem Bootloader von [mikrocontroller.net](https://www.mikrocontroller.net).
