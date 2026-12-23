# Mbc80Lib

Modulspezifische Erweiterung von [MBCANLib](../MBCANLib) für **mbc-80**, ein reines
Gateway-Modul: es hat keine eigenen Schalt-/Rückmelde-I/Os, sondern hängt an drei
Kommunikationswegen und leitet CAN-Nachrichten zwischen ihnen weiter.

## Was mbc-80 tut

- **Modulinterner MBCAN-Bus** — eigener CAN-Kanal (MCP2515; beim ESP32-C3 die interne TWAI), das
  interne CAN-Netz der übrigen MBCAN-Zubehörmodule.
- **Echter Märklin-CS2-Bus** — zweiter CAN-Kanal (beim ESP32-C3 der externe MCP2515), gleichzeitig auch der Kanal, über den die normale
  `MbcCom`-Modulidentitäts-/Parametrierkommunikation läuft.
- **Austauschbare Nachrichten-Brücke** (`MbcMsgBridge`-Interface) — `MbcWlanBridge` für ein externes
  WLAN-Modul per UART, oder `MbcWifiBridge` für natives WLAN auf dem ESP32; welche Implementierung
  verwendet wird, entscheidet allein der Sketch. Beim ESP32-C3 (`MbcWifiBridge`) können bis zu 3 TCP-Clients
  gleichzeitig verbunden sein (z. B. Parametriercenter und weitere Tools); Nachrichten gehen an alle Clients.

Dabei simuliert das Modul ein Märklin-L88-Gerät (feste CS2-Kennung `0x0040`) inklusive
S88-Automatik-Kenner-Anfrage/-Verwaltung.

## Installation

1. [MBCANLib](../MBCANLib) installieren (Abhängigkeit, siehe `depends=MBCANLib` in
   `library.properties`).
2. Diesen Ordner (`Mbc80Lib`) nach `<Arduino-Sketchbook>/libraries/Mbc80Lib` kopieren.
3. Arduino-IDE neu starten — die vier Beispiel-Sketches erscheinen unter
   *Datei → Beispiele → Mbc80Lib*.

## Beispiel-Sketches

Ein vollständiger, direkt flashbarer Sketch je Zielboard — jeder mit eigener Pin-Tabelle und den
board-spezifischen Annahmen im Kopfkommentar:

| Sketch | Board | Besonderheit |
|---|---|---|
| `Mbc80_ATmega644P_HW211001` | ATmega644P (MightyCore) | feste Pinbelegung (reale Hardware, keine freie Pinwahl) |
| `Mbc80_RP2040_Pico` | Raspberry Pi Pico | freie Pinwahl, alles nativ (genug GPIOs) |
| `Mbc80_RP2040_Zero_HW260805` | Waveshare RP2040-Zero | freie Pinwahl, alles nativ (genug GPIOs) |
| `Mbc80_ESP32C3_HW260805` | ESP32-C3 | MBCAN-Bus über die interne TWAI, CS2-Bus weiterhin über externen MCP2515; LED/Plug ebenfalls über MCP23S17 |

Alle vier nutzen `MbcWlanBridge` (UART zu einem externen WLAN-Modul) außer dem ESP32-C3-Sketch, der
stattdessen `MbcWifiBridge` (natives WLAN/TCP inkl. Setup-Webportal) einsetzt. Dieser Sketch
akzeptiert bis zu 3 gleichzeitige TCP-Clients (ab Mbc80Lib 1.1.0 / MBCANLib 1.1.0); alle Nachrichten
gehen an alle Clients.

Ab Mbc80Lib 1.1.1 / MBCANLib 1.1.1 legt der ESP32-C3-Sketch die TWAI-Instanz `canMbcan` mit
`MbcCan(PIN_TWAI_TX, PIN_TWAI_RX, utils, true)` an (`nonBlockingTx`). Der Versand auf diesen Bus
wartet damit nicht mehr bis zu 10 ms je Frame, solange kein Busteilnehmer quittiert; sonst wäre der
CS3-Konfigwalk zu langsam und würde abbrechen. Ein volles Sendefach verwirft das Frame. Dafür ist
MBCANLib 1.1.1 nötig, sonst kompiliert der Sketch nicht.

Ab Mbc80Lib 1.2.0 / MBCANLib 1.2.0 (nur ESP32-C3): Nach einer Anfrage 0x40 aus dem WLAN liest die
mbc-80 die Antwort (0x41) und den Datenstrom (0x42) der CS2/CS3/MS2 am Stück vom CS2-Bus und hängt
alles hinten an den Sendepuffer der WLAN-Clients, bis der Strom vollständig ist (Abbruch nach 3 s
ohne Stromkopf, 0,5 s Pause im Strom oder 4,5 s Gesamtdauer). Die übrigen Nachrichten vom CS2-Bus,
vom MBCAN-Bus (TWAI) und aus dem WLAN werden solange zurückgestellt (bis 128) und danach in
Eingangsreihenfolge bearbeitet. Bisher schrieb der ESP32-C3 jedes Paket einzeln per TCP (1,4–2,8 ms),
während die CS3 alle ~1,7 ms ein Paket sendet; dabei gingen Pakete verloren.

Ab Mbc80Lib 1.2.0 auf allen vier Boards: System Stopp/Go/Halt (0x00, DLC 5, Sub 0/1/2) gehen auch
während eines Datenstroms sofort weiter. Während eines Stroms ruhen `utils.update()`/`utils.check()`
wie im Original (`main.c`: `mbc_hw_check()` nur ohne Stream); dafür gibt es `Mbc80Com::streaming()`.
Ab Mbc80Lib 1.2.0 auf RP2040 (Pico und Zero): Dual Core. Kern 1 liest beide MCP2515 ununterbrochen in
Empfangswarteschlangen (CS2-Bus 2048, MBCAN-Bus 256 Nachrichten), Kern 0 bedient wie bisher die
Weiterleitung und holt die Nachrichten in Eingangsreihenfolge ab. Die WLAN-UART (125000 Baud, rund
2,2 ms je Rahmen) ist langsamer als ein CS3-Datenstrom (rund 1,7 ms je Rahmen); der Strom kommt so
trotzdem vollständig an, nur später. Nur kompiliert, nicht auf Hardware getestet.

**ATmega644P:** keine Lösung mehr für Apps und PC-Programme über WLAN. Über die UART zum ESP8266 ist
er langsamer als der CS3-Datenstrom, und mit 4 KB RAM lässt sich der Strom nicht zwischenspeichern;
große Konfigurationsdaten kommen nicht vollständig an. Der Sketch ist kompiliert (RAM 37 %), aber
nicht auf Hardware getestet.
Ab Mbc80Lib 1.2.1 / MBCANLib 1.2.1: Folgenachrichten einer Anfrage 0x40 aus dem WLAN (z. B. der
Lokname bei `lokinfo` der MS2) gehen sofort auf den CS2-Bus statt in die Rückstellung; die
Gegenstelle antwortet erst auf die vollständige Anfrage. Das Fenster beginnt mit jeder
Folgenachricht neu, Wartezeit auf den Stromkopf 5 s, Höchstdauer 6,5 s (die MS2 antwortet bis zu
3,5 s nach der letzten Folgenachricht). Die MS2-Lokliste kommt damit in rund 7 s statt 55–70 s. Die
Sketche ESP32-C3 und RP2040 schalten mit `setRxRollover(true)` den Rollover ihrer MCP2515 ein
(MBCANLib 1.2.1), damit beide Empfangspuffer genutzt werden, und melden einmal je Sekunde über
`Serial`, wenn ein MCP2515-Empfangspuffer übergelaufen ist. Der ATmega644P-Sketch bleibt ohne
Rollover. Hardwaregetestet mit dem mbc-80 ESP32-C3.
Firmware-Versionen der Sketche damit: ESP32-C3 V1.0.4, ATmega644P V2.0.1, RP2040 Pico/Zero V1.0.2.
Ab MBCANLib 1.2.2 (nur RP2040 Zero, Hardware 26.08.05): Auf dieser Platine hat nur der
MBCAN-MCP2515 (GPIO10) einen Quarz (16 MHz); sein CLKOUT-Pin taktet den CS2-MCP2515 (GPIO11). Der
Sketch schaltet CLKOUT mit `setClkOut(true)` ein und initialisiert den MBCAN-MCP2515 vor dem
CS2-MCP2515. Ohne MBCANLib 1.2.2 kompiliert der Sketch nicht. Hardwaregetestet mit dem mbc-80
RP2040 Zero (HW 26.08.05): CSx, MBCAN-Bus mit mbc92 und ParaCenter über ESP8266 1.06.
Firmware-Version RP2040 Zero damit V1.0.3.

**Wichtig:** Die exakten Pin-Zuordnungen und alle ANNAHME-Vermerke stehen im Kopfkommentar jedes
Sketches — vor dem Verdrahten/Flashen dort nachsehen, nicht hier.

**Wichtig (Bootloader, nur ATmega644P):** Vor dem ersten Einsatz muss der MBCAN-Bootloader einmalig
per ISP auf den ATmega644P aufgespielt werden (reserviert 2048 Byte Flash für spätere
Firmware-Updates über das Parametriercenter). Board-Definition (`boards.txt`), Bootloader-Hex und
die komplette Schritt-für-Schritt-Anleitung liegen im Ordner `Bootloaderinfos_MightyCore/` neben
diesem Sketch (`README.txt`) — dieselbe Anleitung steht auch im Kopfkommentar des Sketches.

**Wichtig (OTA, nur RP2040/ESP32-C3):** Beide Cores benötigen eine reservierte zweite Flash-
Partition für Firmware-Updates (siehe `MbcOta.h`-Kopfkommentar). Beim ESP32-C3 über die
mitgelieferte `partitions.csv` im jeweiligen Sketch-Ordner (*Tools/Werkzeuge → Partition Scheme →
Custom*); beim RP2040 dagegen **ohne** CSV-Datei ausschließlich über *Tools/Werkzeuge → Flash
Size* (eine Variante mit „OTA" im Namen wählen) — ohne diese Einstellung findet ein OTA-Update
keine Zielpartition und schlägt fehl.

## Verwendung

```cpp
#include <SPI.h>
#include <Mbc80Com.h>

MbcUtils      utils(0, pinAdcVspg, pinAdcPlug, pinLedGruen, pinLedRot, pinOneWire);
MbcCan        canCs2(pinCsCs2, utils);
MbcCan        canMbcan(pinCsMbcan, utils);
// backend-Default = EEPROM_24LC1024 (ATmega644P); RP2040/ESP32-C3 uebergeben explizit
// MbcBootStorageBackend::FLASH_W25Q64 als zweiten Parameter (siehe Sketch)
MbcBootStorage bootStorage(pinCsBootStorage);
MbcWlanBridge wlan(Serial1);                 // oder MbcWifiBridge auf ESP32
Mbc80Com      com(utils, canCs2, canMbcan, bootStorage, wlan /*, pinReset auf AVR */);

void setup() {
    SPI.begin();
    utils.begin(artikelnummer, swVersion, hwVersion);
    canCs2.begin();
    canMbcan.begin();
    bootStorage.begin();
    com.begin();
    com.beginModule();
    utils.waitFilled();   // blinkt ca. 10 s ORANGE, bis Vspg/Plug/Temperatur einmal ermittelt sind
}

void loop() {
    if (!com.streaming()) {
        utils.update();
        utils.check();
    }
    com.bridge();   // uebernimmt die komplette MBCAN<->CS2<->WLAN-Weiterleitung
}
```

`Mbc80Com::bridge()` kapselt die gesamte Weiterleitungslogik (alle drei Kommunikationswege
abfragen, S88-Automatik-Kenner verwalten, zyklische Basisadress-Rückmeldung) — der Sketch muss sie
nur einmal je `loop()`-Durchlauf aufrufen.

## Abhängigkeiten

- [MBCANLib](../MBCANLib)

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
