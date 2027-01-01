# Historie

MBCAN gibt es seit 2007. Aus einer selbst gebauten Digitalzentrale wurde eine Familie von Modulen am CAN-Bus. Diese Seite zeigt den Weg dorthin und hilft, ältere Unterlagen einzuordnen.

| Generation | Zeit | Technik | Ergebnis |
| :---: | :---: | --- | --- |
| 1 | 2007–2010 | Beck IPC (DK50/DK51, SC12/SC13), CAN-Controller SJA1000 | eigene Digitalzentrale |
| [2](../Generation_2/README.md) | 2010–2012 | ATmega8, CAN-Controller MCP2515 | einzelne Module auf der Hutschiene |
| [3](../Generation_3) | ab 2012, veröffentlicht ab 2018 | ATmega644P, MCP2515 | Modulfamilie mbc-80 bis mbc-98 mit Parametriercenter |
| [4](../Generation_4) | ab 2026 | ATmega644P, ESP32-C3, RP2040 | Firmware für die Arduino IDE, Apps für Android |

## 1. Generation: die eigene Zentrale (2007–2010)

Am Anfang stand keine Modulfamilie, sondern eine Zentrale auf einem Beck IPC, einem kleinen Industrie-PC mit Webserver.

- März 2007: erste Programme, darunter ein Webserver mit Anmeldeseite
- Dezember 2007: CAN-Treiber für den SJA1000
- Februar 2008: Die Zentrale erzeugt das Gleissignal selbst, für bis zu 80 Loks und 80 Magnetartikeldecoder
- 2008 und 2009: Entwürfe für Booster, s88-N-Rückmeldung und CAN-Hub

![Beck IPC mit Zusatzplatine und LCD-Anzeige](Bilder/img_gen1_beck_ipc.jpg)

*Der Beck IPC mit Zusatzplatine, hier 2018 als Anzeige für CAN-Nachrichten*

## 2. Generation: Module statt Zentrale (2010–2012)

Märklin veröffentlichte die Beschreibung des CAN-Protokolls der Central Station 2. Eine eigene Zentrale war damit nicht mehr nötig. Jedes Modul übernahm nun eine Aufgabe, verbunden über den CAN-Bus und Netzwerkkabel. Dieses Prinzip gilt bis heute.

- 2010: Interface, Rückmelder, Weichen- und Schaltdecoder mit ATmega8
- Januar 2012: Internetauftritt unter dem Namen gwCAN
- 2012: Rückmeldung an die Central Station 2 über den CAN-Bus
- 2010 bis 2012: erste Versuche für einen automatischen Busabschluss

![Interface der 2. Generation](Bilder/img_gen2_interface.jpg)

*Das Interface von 2010, Vorläufer des mbc-80*

| mbc-83 | mbc-84 | mbc-88 |
| :---: | :---: | :---: |
| ![mbc-83 der 2. Generation](Bilder/img_gen2_mbc_83.jpg) | ![mbc-84 der 2. Generation](Bilder/img_gen2_mbc_84.jpg) | ![mbc-88 der 2. Generation](Bilder/img_gen2_mbc_88.jpg) |
| Decoder für Doppelspulenantriebe | Decoder für Dauerkontakte | Rückmelder, 8-fach |

Schaltpläne, Platinen und Firmware dieser Module liegen im Ordner [Generation 2](../Generation_2/README.md).

### Vom Controller zum einfachen Kontakt

Ein CAN-Bus braucht an beiden Enden einen Abschlusswiderstand. Das letzte Modul soll ihn selbst einschalten, ohne Stecker und ohne Schalter.

- **Damals:** Ein eigener kleiner Controller (ATtiny13A) prüfte mit einem Testsignal, ob auf beiden Seiten ein Modul angeschlossen ist.
- **Heute:** Das nächste Modul verbindet einen Pin im Stecker mit Masse, und ein Optokoppler schaltet den Widerstand ab. Testsignal und Programm entfallen.

Wie das funktioniert, steht in den [Grundlagen](../Grundlagen/01_Stecker_und_Bus.md#automatischer-busabschluss).

## 3. und 4. Generation: von 2012 bis heute

- 2012: Umstieg auf den ATmega644P
- 2018: Anleitungen, Platinen und Firmware erscheinen zum Nachbau, dazu das erste Parametriercenter
- 2020: Anpassung an die Central Station 3, mbc-98 ergänzt die mfx-Rückmeldung am Booster 6017
- 2021: Parametriercenter 2.0 mit TCP-Verbindung
- 2022 bis 2024: Drehscheibe, Schiebebühne, Booster mbc-93 und Hub mbc-95
- 2024 und 2025: TWCAN, ein Versuch mit WLAN statt CAN-Bus, wird nicht weitergeführt
- Oktober 2024: letzter Stand der 3. Generation
- seit August 2026: 4. Generation auf GitHub, weiter im [Tagebuch](../README.md#tagebuch)

![Testaufbau mit Central Station 2, Beck IPC und zwei Modulen](Bilder/img_gen3_testaufbau.jpg)

*Testaufbau im Januar 2018: Central Station 2, Beck IPC, mbc-80 und mbc-83*

## Modulnummern im Wandel

Einige Nummern wurden im Lauf der Zeit neu vergeben. Bei älteren Unterlagen und Platinen deshalb immer auf das Datum achten.

| Nummer | Früher | Heute |
| :---: | --- | --- |
| mbc-83 | 2012: Decoder für Doppelspulenantriebe<br>bis Februar 2018: das heutige mbc-91 | Decoder für Spulen und Wechselkontakte mit StartUp-Funktion |
| mbc-84 | 2012: Decoder für Dauerkontakte<br>Anfang 2018: Decoder für Spulen, Wechselkontakte und Servos | Servodecoder |
| mbc-85 | 2012: Kombination aus mbc-83 und mbc-84<br>2018: Lichtdecoder (geplant) | Drehscheibe 7186 |
| mbc-86 | 2012 und 2018: Signaldecoder mit Blockstrecke (geplant) | Schiebebühne 7294/72941 |
| mbc-87 | 2012: Servodecoder | Kran 7051 |
| mbc-89 | 2012: Keyboard mit 16 Schalterpaaren, heute mbc-81<br>2018: MM2-Sniffer mit s88-Schnittstelle | MM2-Sniffer und Ersatz für das Connect 6021 |
| mbc-92 | 2019: AC-Adapter für mbc-83 und mbc-91 | eigenständiger AC-Decoder |
| mbc-93 | 2020: AC-Zusatz für mbc-91 | Booster mit mfx-Rückmeldung |
| mbc-95 | 2022: I²C-Sniffer | Hub für CAN-Bus und Booster |
| mbc-97 | 2018: WLAN-Erweiterung | Meldemodul für [mfxdiscover](../mfxdiscover) (Vorschau) |

Märklin, Central Station, Connect 6021 und mfx sind Marken oder Produktnamen der jeweiligen Inhaber.
