# mbc-80 (Waveshare RP2040 Zero, HW 26.08.05)

Gateway zwischen MBCAN-Bus, CS2-Bus und WLAN. Prozessor Waveshare RP2040 Zero, Hardwareversion 26.08.05.

Das WLAN läuft über ein ESP8266-Modul ([Mbc80ESP8266](../../Software/Module/Mbc80ESP8266)). Nur der MCP2515 des MBCAN-Busses hat einen Quarz, sein CLKOUT-Pin taktet den MCP2515 des CS2-Busses.

| Datei | Inhalt |
| --- | --- |
| [mbc_80_26_08_05_RP2040ZERO.sch](mbc_80_26_08_05_RP2040ZERO.sch) | Schaltplan (Eagle) |
| [mbc_80_26_08_05_RP2040ZERO_blatt_1.pdf](mbc_80_26_08_05_RP2040ZERO_blatt_1.pdf) | Schaltplan Blatt 1 (PDF) |
| [mbc_80_26_08_05_RP2040ZERO_blatt_2.pdf](mbc_80_26_08_05_RP2040ZERO_blatt_2.pdf) | Schaltplan Blatt 2 (PDF) |
| [mbc_80_26_08_05_RP2040ZERO.brd](mbc_80_26_08_05_RP2040ZERO.brd) | Platinenlayout (Eagle) |

Firmware: [Mbc80Lib](../../Software/Module/Mbc80Lib)

## Modul

![mbc-80 Modul](img_mbc_80_modul.jpg)

## Platine

![mbc-80 Platine](img_mbc_80_platine.jpg)

## Schaltplan

[![mbc-80 Schaltplan Blatt 1](img_mbc_80_schaltplan_blatt_1.png)](mbc_80_26_08_05_RP2040ZERO_blatt_1.pdf)

[![mbc-80 Schaltplan Blatt 2](img_mbc_80_schaltplan_blatt_2.png)](mbc_80_26_08_05_RP2040ZERO_blatt_2.pdf)
