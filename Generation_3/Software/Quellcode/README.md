# Quellcode der 3. Generation

Dieser Ordner enthält die Quellcodes der Firmware, die als HEX-Dateien unter [Generation_3/Software](..) liegen. Alle Module der 3. Generation arbeiten mit dem ATmega644P bei 16 MHz und sind in C geschrieben.

## Aufbau

| Ordner | Inhalt |
| --- | --- |
| `mbc_lib` | Gemeinsame Bibliothek aller Module (CAN über MCP2515, Kommunikation, EEPROM, ADC, 1-Wire DS18x20, I2C, Statusanzeige) |
| `mbc_XX_<HW>_<FW>` | Atmel-Studio-Projektmappe je Modul, Hardwareversion und Firmwareversion |
| `mbc_bootloader` | CAN-Bootloader aller Module außer mbc-91 |
| `mbc_91_16_10_02_bootloader` | CAN-Bootloader des mbc-91 |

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

Jede HEX-Datei unter Generation_3/Software wurde mit dem Build des zugehörigen Projekts verglichen. „Identisch“ heißt, dass der Build Byte für Byte der veröffentlichten HEX-Datei entspricht.

| HEX-Datei | Projekt | Abgleich |
| --- | --- | --- |
| mbc_80_18_02_03_2_16 | mbc_80_18_02_03_2_16 | identisch |
| mbc_80_18_02_03_3_17 | mbc_80_18_02_03_3_17 | identisch |
| mbc_80_21_10_01_1_17 | mbc_80_21_10_01_1_17 | identisch |
| mbc_81_18_02_12_2_16 | mbc_81_18_02_12_2_16 | identisch |
| mbc_81_24_01_06_1_00 | mbc_81_24_01_06_1_00 | identisch |
| mbc_82_21_03_01_2_16 | mbc_82_21_03_01_2_16 | Modulquellen im Stand der Veröffentlichung; `mbc_lib` wurde danach weiterentwickelt, ein neuer Build ergibt deshalb kein byte-gleiches HEX |
| mbc_83_18_02_10_2_17 | mbc_83_18_02_10_2_17 | identisch |
| mbc_83_24_03_23_1_01 | mbc_83_24_03_23_1_01 | identisch |
| mbc_84_18_02_03_2_16 | mbc_84_18_02_03_2_16 | identisch |
| mbc_84_24_01_06_1_00 | mbc_84_24_01_06_1_00 | identisch |
| mbc_85_22_07_31_1_00 | mbc_85_22_07_31_1_00 | identisch |
| mbc_86_24_02_20_1_00 | mbc_86_24_02_20_1_00 | identisch |
| mbc_87_19_11_17_3_00 | mbc_87_19_11_17_3_00 | identisch |
| mbc_88_18_03_29_2_16 | mbc_88_18_03_29_2_16 | identisch |
| mbc_88_24_01_06_1_00 | mbc_88_24_01_06_1_00 | identisch |
| mbc_89_22_03_01_2_16 | mbc_89_22_03_01_2_16 | identisch |
| mbc_90_18_03_04_2_16 | mbc_90_18_03_04_2_16 | identisch |
| mbc_90_23_11_25_1_00 | mbc_90_23_11_25_1_00 | identisch |
| mbc_91_24_04_01_1_01 | mbc_91_24_04_01_1_01 | identisch |
| mbc_92_24_07_20_1_00 | mbc_92_24_07_20_1_00 | identisch |
| mbc_93_24_05_01_1_01 | mbc_93_24_05_01_1_01 | identisch |

Der Bootloader in den `*_isp.hex` entspricht bei allen Modulen dem Build von `mbc_bootloader`, beim mbc-91 dem Build von `mbc_91_16_10_02_bootloader`.

## Lizenz und Fremdbestandteile

Es gilt die MIT-Lizenz des Repositorys ([LICENSE.txt](../../../LICENSE.txt)). Davon abweichend:

- Der Abschnitt „AS5600-Sensor“ in `mbc_lib/mbc_i2c_port.c` stammt von Christian Laguigner (© 2022).
- Die Bootloader beruhen auf einem Bootloader von [mikrocontroller.net](https://www.mikrocontroller.net).
