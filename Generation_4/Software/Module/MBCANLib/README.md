# MBCANLib

Klassenbasierte Arduino-Bibliothek für MBCAN-Zubehörmodule (Märklin-CS2-kompatibles CAN-Bus-System
für Modellbahn-Zubehör). Bildet die gemeinsame Basis, auf der modulspezifische Bibliotheken wie
[Mbc80Lib](../Mbc80Lib), [Mbc81Lib](../Mbc81Lib), [Mbc88Lib](../Mbc88Lib), [Mbc90Lib](../Mbc90Lib),
[Mbc91Lib](../Mbc91Lib) und [Mbc92Lib](../Mbc92Lib) aufbauen — sie selbst enthält keine
fertigen Beispiel-Sketches, sondern nur die Bausteine.

## Unterstützte Zielprozessoren

- **ATmega644P** über einen Arduino-kompatiblen AVR-Core (z. B. MightyCore)
- **RP2040** (Raspberry Pi Pico, Waveshare RP2040-Zero, ...)
- **ESP32-C3**

Ein und dieselbe Klasse funktioniert unverändert auf allen drei Plattformen; plattformspezifische
Details (Reset, EEPROM-Emulation, ADC-Auflösung, CAN-Backend) sind in `MbcPlatform` bzw. hinter
bedingter Kompilierung (`#if defined(__AVR__)` / `#if defined(ESP32)`) gekapselt.

## Installation

1. Diesen Ordner (`MBCANLib`) nach `<Arduino-Sketchbook>/libraries/MBCANLib` kopieren.
   **Bei jeder Änderung an der Bibliothek erneut kopieren:** Die Arduino-IDE baut immer aus dem
   `libraries`-Ordner, nicht aus diesem Quellordner. Ohne erneutes Kopieren läuft die alte Version.
2. Arduino-IDE neu starten.
3. Für ein konkretes Modul zusätzlich die passende Modulbibliothek installieren (z. B. `Mbc80Lib`
   oder `Mbc91Lib`) — diese hängen per `depends=MBCANLib` in `library.properties` von dieser
   Bibliothek ab.

## Architektur eines MBCAN-Moduls

Ein typisches Modul verdrahtet folgende Objekte im Sketch (siehe die Beispiel-Sketches in
`Mbc80Lib`/`Mbc91Lib` für vollständige, lauffähige Vorlagen je Zielboard):

```cpp
static uint8_t sysArray[MBC_SYSARRAY_SIZE(genPurpSize)];   // vom Sketch angelegter Puffer

MbcUtils      utils(sysArray, genPurpSize, pinAdcVspg, pinAdcPlug, pinLedGruen, pinLedRot,
                     pinOneWire);
MbcCan        can(pinCsMbcan, utils);           // oder: MbcCan(pinTx, pinRx, utils[, nonBlockingTx]) auf ESP32
MbcBootStorage bootStorage(pinCsBootStorage);   // Backend waehlbar, siehe MbcBootStorage-Kopfkommentar
MeinModulCom  com(utils, can, bootStorage, ...);  // Unterklasse von MbcCom, siehe unten

void setup() {
    SPI.begin();
    utils.begin(artikelnummer, swVersion, hwVersion);
    can.begin();
    bootStorage.begin();
    com.begin();
}

void loop() {
    utils.update();
    utils.check();
    // CAN-Nachricht abrufen, an com weiterreichen (modulabhaengig)
}
```

`MbcUtils` hält das Systemarray (Modulidentität, EEPROM-Spiegel, Ereignis-/LED-Zeitsteuerung, ADC,
1-Wire), `MbcCan` die CAN-Anbindung, `MbcCom` den PC-/CS2-Protokoll-Zustandsautomaten. Ein eigenes
Modul leitet **nicht** direkt von `MbcCan`/`MbcUtils` ab, sondern schreibt eine Unterklasse von
`MbcCom`, die die `protected virtual` Erweiterungspunkte überschreibt, die es tatsächlich braucht:

| Hook | Zweck |
|---|---|
| `swInitExtern()` | Softwareversion für die CS2-Ping-Antwort überschreiben |
| `hashInitExtern()` | Zusätzliche `can_msg[]`/`cs2_index[]`-Einträge nach HASH-Neuberechnung nachziehen |
| `kennerFixedExtern()` | Feste CS2-Gerätekennung liefern (statt der von der CS2 vergebenen) |
| `cs2IndexParameterExtern()` / `cs2IndexMesswerteExtern()` | Modulspezifische CS2-GUI-Parameter/Messwerte |
| `eepromWriteParaExtern()` | Zusätzliches EEPROM-Schreiben für modulspezifische Blöcke (≥ 0x0A) |
| `sendMessageExtern()` | Zusätzlicher Versandweg für ausgehende Nachrichten (z. B. eine WLAN-Brücke) |

Ohne Überschreibung verhält sich `MbcCom` wie ein generisches Zubehörmodul. `Mbc80Com` (Gateway,
kein Hook außer den kommunikationsbezogenen) und `Mbc91Com` (Schaltdecoder, keiner der Hooks
gebraucht) zeigen beide Enden dieses Spektrums.

## Klassenübersicht

**Kern / System**
- `MbcUtils` — Systemarray, Modulidentität, internes EEPROM, Ereignis-/Status-LED-Zeitsteuerung, ADC
  (Busspannung/Steckernetzteil-Erkennung), 1-Wire-Temperatursensor (DS18S20/DS18B20)
- `MbcPlatform` — Plattformabstraktion (Reset, EEPROM-Emulation, ADC-Konfiguration je Zielprozessor)

**CAN**
- `MbcCan` — CAN-Anbindung, wahlweise MCP2515 (SPI) oder ESP32-interne TWAI, mit dem
  Märklin-CS2-29-Bit-Header-Mapping; das TWAI-Backend sendet auf Wunsch nicht-blockierend
  (Konstruktor-Parameter `nonBlockingTx`, ab V1.1.1; nur der MBC80 setzt ihn). Der Default
  ist unverändert: bis zu 10 ms Wartezeit je Frame, solange kein Busteilnehmer quittiert.
  Mit `nonBlockingTx = true` hat die Sendewarteschlange 32 Frames, und ein volles Fach verwirft
  das Frame, statt die Bridge-Schleife zu bremsen (z. B. den CS3-Konfigwalk).
- `MbcCom` — PC-/CS2-Protokoll-Zustandsautomat (Anmeldung, Datentransfer, Parametrierung),
  Basisklasse für modulspezifische Unterklassen

**Persistenz**
- `MbcBootStorage` — externer SPI-Boot-Speicherchip (Firmware-Update-Staging), zwei austauschbare
  Backends: 24LC1024-EEPROM (ATmega644P) oder W25Q64-Flash (RP2040/ESP32-C3, per Konstruktor-Parameter)
- `MbcOta` — OTA-Firmware-Update aus dem Boot-Speicherchip heraus (RP2040/ESP32); benötigt eine
  reservierte zweite Flash-Partition (ESP32: `partitions.csv` im Sketch-Ordner, Partition Scheme
  "Custom"; RP2040: keine CSV, sondern Tools → Flash Size mit einer "OTA"-Variante), siehe
  `MbcOta.h`-Kopfkommentar

**Nachrichten-Brücken** (austauschbar über das `MbcMsgBridge`-Interface)
- `MbcWlanBridge` — ASCII-Hex-Rahmenprotokoll über UART zu einem externen WLAN-Modul
- `MbcWifiBridge` — natives WLAN/TCP auf ESP32 inkl. Setup-Webportal mit Access-Point-Fallback; ab V1.1.0 bis zu 3 gleichzeitige TCP-Clients (`MBC_WIFI_MAX_CLIENTS`, Default 3, per `#define` vor dem Include änderbar). Jede Nachricht geht an alle Clients, eine empfangene Nachricht wird zusätzlich an alle anderen Clients weitergereicht; ist die Maximalzahl erreicht, ersetzt ein neuer Client den am längsten verbundenen. Die Verbindungs-LED leuchtet, sobald mindestens ein Client verbunden ist. Ab V1.1.1 ist das WLAN-Modem-Sleep abgeschaltet (`WiFi.setSleep(false)`). Ab V1.2.0 hängt `send()` die Nachricht nur an einen Sendepuffer je Client an (`MBC_WIFI_TX_BUFFER`, Default 32768 Byte); `check()` schreibt die Puffer ins WLAN.

**Digitale Ein-/Ausgänge**
- `MbcDigitalOut` / `MbcDigitalIn` — ein einzelner digitaler Aus-/Eingang, wahlweise natives GPIO
  oder ein einzelnes Bit eines `MbcMcp23x17`-Expanders (Backend wird über den Konstruktor gewählt).
  Damit können z. B. `MbcUtils::setLedDrivers()`/`setPlugDetector()` oder die
  `MbcWifiBridge`-Verbindungs-LED auf einen Expander umgeleitet werden, ohne dass die jeweilige
  Klasse selbst etwas davon wissen muss.

**SPI**
- `MbcSpiDevice` — gemeinsamer SPI-Geräte-Wrapper (CS-Pin-Handling, Transaktionen)

**I2C und Peripherie**
- `MbcI2cBus` — dünner I2C-Wrapper
- `MbcMcp23x17` — MCP23017 (I2C) und MCP23S17 (SPI) in einer Klasse vereint (Backend über
  Konstruktor gewählt)
- `MbcPcf8574`, `MbcSsd1306`, `MbcAs5600`, `MbcPcf8583`, `MbcI2cLcd` — weitere I2C-Peripherie

## Abhängigkeiten

Nur Arduino-Core-Bibliotheken: `SPI`, `Wire`, `EEPROM`. Auf dem ESP32 zusätzlich die im Core
enthaltenen Bibliotheken `WiFi`, `WebServer` und `Preferences` (für `MbcWifiBridge`).

## Änderungen

**V1.2.2**
- `MbcCan` (MCP2515): neues `setClkOut(true)` vor `begin()` schaltet den CLKOUT-Pin ein
  (`CANCTRL.CLKEN`, Takt 1:1). Damit taktet ein MCP2515 mit Quarz einen zweiten MCP2515 ohne
  eigenen Quarz; dieser wird danach mit `begin()` initialisiert. Standard ist aus: Module, die
  `setClkOut()` nicht aufrufen, arbeiten unverändert wie mit V1.2.1. Eingeschaltet wird CLKOUT nur
  im mbc-80-Sketch RP2040 Zero (Hardware 26.08.05).
- Hardwaregetestet mit dem mbc-80 RP2040 Zero (HW 26.08.05): CSx, MBCAN-Bus mit mbc92 und
  ParaCenter über ESP8266 1.06. ESP32-C3 und ATmega644P nur kompiliert.

**V1.2.1**
- `MbcCan` (MCP2515): neues `setRxRollover(true)` vor `begin()` schaltet den Rollover ein
  (`RXB0CTRL.BUKT`). Ist der Empfangspuffer RXB0 noch belegt, landet die nächste Nachricht in RXB1;
  ohne Rollover nutzt der MCP2515 faktisch nur einen Empfangsplatz, und Nachrichten gehen bei
  dichter Folge verloren (Datenblatt DS20001801K, Abschnitt 4.2.1, Bild 4-2). Standard ist aus:
  Module, die `setRxRollover()` nicht aufrufen, empfangen unverändert wie mit V1.2.0. Eingeschaltet
  wird der Rollover nur in den mbc-80-Sketchen ESP32-C3 und RP2040 Pico/Zero.
- `MbcCan`: neues `rxOverflow()` liefert die Überlauf-Flags RX1OVR/RX0OVR seit der letzten Abfrage
  und setzt sie zurück (TWAI liefert immer 0).
- Hardwaregetestet mit dem mbc-80 ESP32-C3 an MS2 und CS3 plus.

**V1.2.0**
- `MbcWifiBridge`: `send()` hängt jede Nachricht nur hinten an einen Sendepuffer je Client an
  (`MBC_WIFI_TX_BUFFER`, Default 32768 Byte, per `#define` vor dem Include änderbar); ist er voll,
  wird die Nachricht verworfen. `check()` schreibt die Puffer ins WLAN, soweit der Socket Platz hat;
  ein Client, der länger als 2 s nichts annimmt, wird getrennt. `TCP_NODELAY` ist wieder entfernt.
- `MbcMsgBridge`/`MbcWifiBridge`: neues `receivePending(msg)` holt nur eine eingegangene Nachricht
  ab (ohne Senden und Webportal); Standard in `MbcMsgBridge`: keine Nachricht.
- `MbcCan` (nur RP2040, MCP2515): optionale Empfangswarteschlange. `startRxQueue(depth)` in
  `setup()`, danach liest `serviceRxQueue()` aus `loop1()` auf Kern 1 den MCP2515 aus, und
  `receive()` holt die Nachrichten in Eingangsreihenfolge aus der Warteschlange.
- `MbcSpiDevice` (nur RP2040): alle SPI-Transaktionen sind über beide Kerne gegeneinander gesperrt.
- Nötig für Mbc80Lib 1.2.0 (vollständige CS2-Datenströme an die WLAN-Clients). Andere Module nutzen
  die Brücken und die Warteschlange nicht; ohne `startRxQueue()` arbeitet `MbcCan` wie bisher.
- `MbcMsgBridge`, `MbcWifiBridge` und `library.properties` sind zusammen zu kopieren; vor dem
  Neukompilieren den Kompilier-Cache der Arduino-IDE löschen.

**V1.1.2**
- `MbcCom`: CAN-Hash nach Märklin-CS2-Protokoll 2.0, Abschnitt 1.2.4: UID-High XOR UID-Low,
  danach Bit 8 und 9 gesetzt und Bit 7 gelöscht. Bisher (wie Original `mbc_com.c`) wurden die
  Bytes des XOR-Werts getauscht und nur 0x0300 gesetzt; dadurch fielen Bit 0/1 des unteren Bytes
  auf die festen Bits 8/9, und GUiDs, die sich nur darin unterscheiden (z. B. Modulnummer #0/#1
  derselben Modulart), bekamen denselben Hash. Alle Module mit MBCANLib ändern damit ihren Hash.
- `MbcWifiBridge`: Schreiben an die TCP-Clients blockiert nicht mehr. Vor jedem Schreiben wird
  ohne Wartezeit geprüft, ob der Socket Platz hat; sonst wird die Nachricht für diesen Client
  verworfen, und ein Client, der länger als 2 s nichts annimmt, wird getrennt. Bisher wartete
  `WiFiClient::write()` (ESP32-Core 3.3.12) je Nachricht bis zu 10 × 1 s, wenn ein Client nicht
  mehr las (z. B. Smartphone mit ausgeschaltetem Display); `loop()` hing dann über die 8 s des
  Task-Watchdogs hinaus, und die mbc-80 startete neu.
- `MbcCom`, `MbcWifiBridge` und `library.properties` sind zusammen zu kopieren; vor dem
  Neukompilieren den Kompilier-Cache der Arduino-IDE löschen.

**V1.1.1**
- `MbcCan` (ESP32/TWAI): neuer optionaler Konstruktor-Parameter `nonBlockingTx`
  (`MbcCan(pinTx, pinRx, utils, nonBlockingTx = false)`). Mit `true` wartet `send()` nicht auf
  einen freien Sendepuffer (Warteschlange 32 statt 5 Frames, ein volles Fach verwirft das Frame).
  Hintergrund: Ohne quittierenden Busteilnehmer blieb der TX-Puffer voll, und jedes Frame
  blockierte bis zu 10 ms. Das bremste die gesamte Bridge-Schleife und damit den CS3-Konfigwalk.
  Der Default `false` lässt das bisherige Verhalten unverändert. Nur der MBC80 setzt `true`.
- `MbcWifiBridge`: WLAN-Modem-Sleep abgeschaltet (`WiFi.setSleep(false)`) und `TCP_NODELAY` für
  jeden TCP-Client, damit Frames nicht auf Beacon oder Nagle warten.
- `MbcCan`, `MbcWifiBridge`, `library.properties` und Mbc80-Sketch sind zusammen zu kopieren und neu
  zu flashen, sonst läuft die alte Version.

**V1.1.0**
- `MbcWifiBridge`: bis zu 3 gleichzeitige TCP-Clients (`MBC_WIFI_MAX_CLIENTS`, Default 3). Jede Nachricht
  geht an alle Clients, eine empfangene Nachricht wird zusätzlich an alle anderen Clients
  weitergereicht; ist die Maximalzahl erreicht, ersetzt ein neuer Client den am längsten verbundenen.

## Verwandte Bibliotheken

- [Mbc80Lib](../Mbc80Lib) — Gateway-Modul mbc-80 (MBCAN-Bus ↔ CS2-Bus ↔ WLAN)
- [Mbc81Lib](../Mbc81Lib) — Stellpult mbc-81 (32 Taster, 16 Stellungs-LEDs, Switchboard/Bus-0-S88-
  Doppelmodus)
- [Mbc88Lib](../Mbc88Lib) — S88-Rückmeldedecoder mbc-88 (8 Kontakte, Halbmodul-Konzept)
- [Mbc90Lib](../Mbc90Lib) — S88-Rückmeldedecoder mbc-90, Vollmodul (16 Kontakte)
- [Mbc91Lib](../Mbc91Lib) — Magnetartikel-Schaltdecoder mbc-91 (4 Doppelspulenantriebe, Stellpult)
- [Mbc92Lib](../Mbc92Lib) — Magnetartikel-Schaltdecoder mbc-92 (4 Doppelspulenantriebe, Stellpult,
  konfigurierbare Ausgangsart)
- [Mbc93Lib](../Mbc93Lib) — Booster-Monitor mbc-93 (mfx-Booster auf Basis Märklin 6017: Ein/Aus,
  Kurzschlusserkennung, Lüfter)
- [Mbc82Lib](../Mbc82Lib) — Booster-Monitor mbc-82 (mfx-Boosterlink: Ein/Aus,
  Kurzschlusserkennung, baugleiche Basis wie mbc-93, aber ohne Lüfter)
- [Mbc89Lib](../Mbc89Lib) — Connect6021-Interface mbc-89 (CU 6021/Keyboard/Memory-Bus-Bridge samt
  Gleis-Signaldecoder; rohe AVR-Register, nur ATmega644P). **Einzige Ausnahme ohne
  `depends=MBCANLib`** - eigenständig mit umbenannten Kopien der Kernklassen, da mbc-89 die
  TWI-Hardware exklusiv braucht und sonst mit der durch `MbcI2cBus` unvermeidlich mitgezogenen
  `Wire`-Bibliothek kollidiert (siehe Mbc89Lib-README).

## Copyright

MBCAN (c) 2007–2026 by Dr.-Ing. Thomas Wiesner
