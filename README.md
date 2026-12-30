
![MBCAN](https://github.com/TommyGermanyRetro/MBCAN/blob/main/Bilder/mbc_header_960.png)

# MBCAN

Herzlich willkommen auf meinen GITHUB-Seiten zum Projekt "MBCAN". Bis Ende 2025 hatte ich noch eine Website mit allen Infos rund um das Projekt. Die Pflege war aber mehr als aufwändig, und so habe ich sie geschlossen. Außerdem war das Projekt zu diesem Zeitpunkt bereits 18 Jahre alt. Also Zeit, es abzuschließen und Neues auszuprobieren.

Damit der letzte Stand der Unterlagen nicht verloren geht, habe ich ein eigenes Git erstellt, auf dem die Downloads der ehemaligen Website und die Quellcodes der Firmware abgelegt sind (<a href="https://github.com/TommyGermanyRetro/MBCAN/tree/main/Generation_3">Generation_3 hier im Git</a>, Quellcodes unter [Generation_3/Software/Quellcode](Generation_3/Software/Quellcode)).

Durch die Beschäftigung mit moderneren Prozessoren wie ESP32 und RP2040 habe ich neue Motivation für das Projekt gefunden und portiere gerade die 3. Generation Arduino IDE tauglich auf die Prozessoren ATMEGA644P (wie bei der 3. Generation), den ESP32-C3, den Waveshare RP2040 Zero und den RP RP2040 Pi Pico. Diese Versionen bezeichne ich als 4. Generation.

Passend gibt es ein erweitertes Parametriercenter, welches auch das Firmwareupdate der neuen Prozessoren über den CAN-Bus ermöglicht. Dazu wird die OTA-Funktionalität genutzt. Für den mbc80 gibt es neben der ATMEGA644P-Version die Eagle-Daten für den ESP32-C3 und den RP2040 Zero unter [Generation_4/Hardware](Generation_4/Hardware). Nur die Bedienungsanleitungen und Warenkörbe, die ich früher mal geschrieben habe, wird es nicht mehr geben.

Solltet ihr Spaß an der Weiterentwicklung auf Basis dieser Sketche haben seid ihr gerne eingeladen, den Sourcecode fleißig zu nutzen und zu experimentieren.

Bleibt gesund,<br>
Thomas

## 1.  Systemarchitektur

MBCAN verbindet Schalt-, Melde- und Boostermodule über einen eigenen CAN-Bus mit einer Märklin CS2, CS3 oder MS2. Das mbc-80 ist die Schnittstelle: Es koppelt den MBCAN-Bus galvanisch getrennt an den CAN-Bus der Zentrale und bindet PC und Android-Geräte über WLAN ein. Das Parametriercenter auf dem PC erreicht die Module wahlweise über das mbc-80 oder über die CS2/CS3.

![Systemarchitektur MBCAN](Bilder/img_mbc_systemarchitektur.svg)

| &nbsp;&nbsp;Modul&nbsp;&nbsp; | &nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;Abbildung&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;&nbsp; | Aufgabe | Beschreibung | Generation |
| :---: | :---: | --- | --- | :---: |
| mbc-80 | <img src="Bilder/img_mbc_80_label.png" alt="mbc-80 Label" width="160"> | Verbinden | Schnittstelle von der Zentrale zum MBCAN | 3 und 4 |
| mbc-81 | <img src="Bilder/img_mbc_81_label.png" alt="mbc-81 Label" width="160"> | Bedienen | Keyboard mit 16 Schalterpaaren inkl. Stellungsmeldung | 3 und 4 |
| mbc-82 | <img src="Bilder/img_mbc_82_label.png" alt="mbc-82 Label" width="160"> | Fahrstrom | Boosteradapter mit mfx-Ergänzung für die Märklin-Booster 6017<br>Schaltungsprinzip der mfx-Rückmeldung: [persmodelrailroad.net](http://www.persmodelrailroad.net/mfx_boost.html) | 3 und 4 |
| mbc-83 | <img src="Bilder/img_mbc_83_label.png" alt="mbc-83 Label" width="160"> | Schalten | 4-fach-Decoder für Spulenantriebe/Wechselkontakte/StartUp mit Rückmeldung | 3 und 4 |
| mbc-84 | <img src="Bilder/img_mbc_84_label.png" alt="mbc-84 Label" width="160"> | Schalten | 4-fach-Decoder für Servos mit Rückmeldung | 3 und 4 |
| mbc-85 | <img src="Bilder/img_mbc_85_label.png" alt="mbc-85 Label" width="160"> | Bewegen | Drehscheibendecoder für die Märklin-Drehscheibe 7186 | 3 |
| mbc-86 | <img src="Bilder/img_mbc_86_label.png" alt="mbc-86 Label" width="160"> | Bewegen | Schiebebühnendecoder für die Märklin-Schiebebühne 7294/72941 | 3 |
| mbc-87 | <img src="Bilder/img_mbc_87_label.png" alt="mbc-87 Label" width="160"> | Bewegen | Krandecoder für den Märklin-Kran 7051 | 3 |
| mbc-88 | <img src="Bilder/img_mbc_88_label.png" alt="mbc-88 Label" width="160"> | Melden | 8-fach-Rückmeldeeinheit für Massekontakt inkl. Diodentrick oder Stromsensorik | 3 und 4 |
| mbc-89 | <img src="Bilder/img_mbc_89_label.png" alt="mbc-89 Label" width="160"> | Bedienen | MM2-Sniffer und Märklin-Connect-6021-Derivat | 3 und 4 |
| mbc-90 | <img src="Bilder/img_mbc_90_label.png" alt="mbc-90 Label" width="160"> | Melden | 16-fach-Rückmeldeeinheit für Massekontakt inkl. Diodentrick oder Stromsensorik | 3 und 4 |
| mbc-91 | <img src="Bilder/img_mbc_91_label.png" alt="mbc-91 Label" width="160"> | Schalten | 4-fach-Decoder für Spulenantriebe/Wechselkontakte mit Rückmeldung | 3 und 4 |
| mbc-92 | <img src="Bilder/img_mbc_92_label.png" alt="mbc-92 Label" width="160"> | Schalten | 4-fach-Decoder für Spulenantriebe/Wechselkontakte mit Rückmeldung für AC-Anwendungen | 3 und 4 |
| mbc-93 | <img src="Bilder/img_mbc_93_label.png" alt="mbc-93 Label" width="160"> | Fahrstrom | Booster mit integrierter mfx-Rückmeldung | 3 und 4 |
| mbc-94 | <img src="Bilder/img_mbc_94_platine.png" alt="mbc-94 Platine" width="110"> | Bedienen | Keyboard mit 8 Tasten und LCD zur Vor-Ort-Steuerung der Drehscheibe, Anschluss per I2C am mbc-85 (ohne Prozessor) | unabhängig |
| mbc-95 | <img src="Bilder/img_mbc_95_label.png" alt="mbc-95 Label" width="160"> | Verbinden | Booster-/CAN-Hub (ohne Prozessor) | unabhängig |
| mbc-98 | <img src="Bilder/img_mbc_98_platine.png" alt="mbc-98 Platine" width="110"> | Fahrstrom | mfx-Sniffer für Märklin-Booster 6017 (ohne Prozessor)<br>Schaltungsprinzip der mfx-Rückmeldung: [persmodelrailroad.net](http://www.persmodelrailroad.net/mfx_boost.html) | unabhängig |

**Regeln für den Bus**

- Die Module werden in einer Linie verbunden, jeweils von OUT nach IN. Das mbc-80 bildet den Anfang.
- Stern- und Stichleitungen sind nicht zulässig. Verzweigt wird nur über den Hub mbc-95.
- Am letzten Modul bleibt OUT frei, der Abschlusswiderstand ist dann automatisch aktiv.
- Das Buskabel führt neben den Daten auch die 18-V-Versorgung. Die meisten Module haben zusätzlich eine Buchse für ein eigenes Netzteil.
- Der Booster mbc-93 braucht einen eigenen Trafo.
- Das Gleissignal (TRACK) der Zentrale wird am Hub mbc-95 eingespeist und über das Buskabel an die Booster mbc-93 weitergegeben. Alternativ wird es direkt am mbc-93 eingespeist.

## 2.  Portierungshistorie

In der nachfolgenden Tabelle sind die bereits portierten (Generation_4/Module) Hardwareversionen und Sketches gelistet. Die für die anderen Prozessoren erstellten Sketches sind Vorschläge. Die verlinkten Hardwareversionen führen zu Schaltplan, Platinenlayout (Eagle) und Bildern des Moduls. Bei mbc-88 und mbc-90 steht ac für Massekontakt (vor allem Märklin-3-Leiter) und dc für Stromsensor (alle Systeme). Die Spalte Android nennt Module, die als App auf einem Android-Tablet oder -Smartphone nachgebildet sind (Generation_4/Software/Android).

| Modultyp            | ATMEGA644P          | ESP32C3             | RP2040 Zero         | Android             |
| :-----------------: | :-----------------: | :-----------------: | :-----------------: | :-----------------: |
| mbc-80              | [HW:21-10-01](Generation_4/Hardware/mbc_80_ATMEGA644P_21_10_01) | [HW:26-08-05](Generation_4/Hardware/mbc_80_ESP32C3_26_08_05) | [HW:26-08-05](Generation_4/Hardware/mbc_80_RP2040ZERO_26_08_05) |                     |
| mbc-81              | HW:18-02-12<br>[HW:24-01-06](Generation_4/Hardware/mbc_81_ATMEGA644P_24_01_06)         |    |                     |                     |
| mbc-82              | [HW:21-03-01](Generation_4/Hardware/mbc_82_ATMEGA644P_21_03_01)         |                     |                     |                     |
| mbc-83              | HW:18-02-10<br>[HW:24-03-23](Generation_4/Hardware/mbc_83_ATMEGA644P_24_03_23)         |     |                     |                     |
| mbc-84              | HW:18-02-03<br>[HW:24-01-06](Generation_4/Hardware/mbc_84_ATMEGA644P_24_01_06)         |      |                     |                     |
| mbc-88              | HW:18-03-29<br>HW:24-01-06 [ac](Generation_4/Hardware/mbc_88_ATMEGA644P_24_01_06_ac) [dc](Generation_4/Hardware/mbc_88_ATMEGA644P_24_01_06_dc)         |       |                     |                     |
| mbc-89              | [HW:22-03-01](Generation_4/Hardware/mbc_89_ATMEGA644P_22_03_01)         |                     |                     | [mbc89-APP](Generation_4/Software/Android/mbc89_APP)<br>[mbcNEO-APP](Generation_4/Software/Android/mbcNEO_APP) |
| mbc-90              | HW:18-03-04<br>HW:23-11-25 [ac](Generation_4/Hardware/mbc_90_ATMEGA644P_23_11_25_ac) [dc](Generation_4/Hardware/mbc_90_ATMEGA644P_23_11_25_dc)         |                     |                     |                     |
| mbc-91              | HW:16-10-02<br>[HW:24-04-01](Generation_4/Hardware/mbc_91_ATMEGA644P_24_04_01)         |                     |                     |                     |
| mbc-92              | [HW:24-07-20](Generation_4/Hardware/mbc_92_ATMEGA644P_24_07_20)         |                     |                     |                     |
| mbc-93              | [HW:24-05-01](Generation_4/Hardware/mbc_93_ATMEGA644P_24_05_01)         |                     |                     |                     |

Daneben gibt es mit der [mbcNEO-APP](Generation_4/Software/Android/mbcNEO_APP) ein Bediengerät für Android, das den Kern des mbc-89 mit einer eigenen Oberfläche verbindet: Fahren, Stellpult, Gleisbild der CS3 und Fahrstraßen mit einer Oberfläche im Stil von CS3 und MS2. Es meldet sich als MBCAN-Modul mit der Artikelnummer 8970.

## 3.  Parametrierungscenter und Tools

Die Module müssen grundsätzlich durch das <b>Parametriercenter</b> basisparametriert werden. Dies bezieht sich auf die GUiD und den Kenner (Abweichungen sind in den Libs beschrieben). Danach ist eine Parametrierung über eine CSx möglich.

Als weiteres Tool steht ein TCP/CAN-Monitor zum Mitlesen auf dem CAN-Bus zur Verfügung.

Beide Tools liegen als Projektmappen in Generation_4/Software/Tools zum Download bereit. Das Parametriercenter gibt es dort zusätzlich als fertiges Installationspaket ([mbcan_parametriercenter_3_1_0_0.zip](Generation_4/Software/Tools/mbcan_parametriercenter_3_1_0_0.zip)); die Bedienungsanleitung liegt unter [Generation_4/Dokumente](Generation_4/Dokumente/mbc_verwalten_bd_parametriercenter.pdf).
	
## 4.  Meine neue "Programmiersprache"

Seit 1983 programmiere ich, und die Werkzeuge haben sich dabei immer wieder geändert:

| Jahr | Werkzeug |
| :---: | --- |
| 1983 | Z80-Assembler |
| 1984 | MSX BASIC auf einem SVI 728 |
| 1988 | Turbo Pascal auf dem Apple IIe |
| ab 1996 | Umstieg auf PCs, gestartet mit einem 486 DX4/100: WATCOM C++ unter Windows 95 |
| ab 1998 | Visual Basic, später VB .NET |
| seit 2007 | ATMEL C |
| seit 2021 | Arduino IDE |
| seit 2026 | Konzepte und ToDo-Listen in Markdown, umgesetzt mit Claude Code |

Mit der KI Claude von Anthropic habe ich sozusagen eine neue Programmiersprache entdeckt. Statt Quellcode schreibe ich Konzepte und ToDo-Listen in normalem Deutsch, und daraus entsteht das Programm. Die Zielsprache spielt dabei kaum noch eine Rolle: C++ für die Module, VB .NET für das Parametriercenter oder eine App für Android.

Programmierkenntnisse und Konzeption ersetzt das nicht. Was ein Modul können soll, wie Hardware und Protokoll zusammenspielen und ob das Ergebnis an der echten Hardware stimmt, muss weiterhin ich wissen und entscheiden. Einfacher und kürzer wird der Weg zum lauffähigen Programm, egal in welcher Sprache und Entwicklungsumgebung.

Außerdem bin ich dadurch endlich dazu gekommen, meine gesamten Werke zu MBCAN aufzuräumen, die sich seit 2007 angesammelt haben.

Kurz gesagt: Das Know-how kommt von mir, die Programmierdienstleistung von Claude.

## 5.  Lizenz

Soweit nicht ausdrücklich anders angegeben, gelten für dieses Repository folgende Lizenzen (Einzelheiten in [LICENSE.txt](LICENSE.txt)):

| Inhalt | Lizenz |
| --- | --- |
| Software: Sketches, Bibliotheken, Firmware, HEX-Dateien, Parametriercenter, CANMON | [MIT](LICENSE.txt) |
| Hardware: Schaltpläne und Layouts (Eagle), Gerber- und Bohrdaten, Stücklisten, 3D-Druck-Dateien | [CERN-OHL-S-2.0](LICENSE-CERN-OHL-S-2.0.txt) |
| Dokumentation und Bilder: READMEs, Bedienungsanleitungen, Übersichten, Flyer, Fotos | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/legalcode.de) |

Fremdbestandteile (MightyCore-Dateien, die 8x8-Zeichensatztabelle des SSD1306-Treibers, Arduino-Kerne in den HEX-Dateien) behalten ihre eigenen Lizenzen. Märklin, Central Station, Connect 6021 und Mobile Station sind Marken ihrer Inhaber; MBCAN ist kein Produkt dieser Firmen.

**Haftungsausschluss:** Alle Inhalte dieses Repositorys werden ohne Mängelgewähr ("wie besehen") und ohne jede Gewährleistung bereitgestellt. Nachbau, Anschluss und Nutzung der Hardware und Software erfolgen auf eigene Gefahr. Soweit gesetzlich zulässig, übernimmt der Autor keine Haftung für Schäden an Modellbahnanlagen, Zentralen, Decodern, Fahrzeugen, Rechnern, sonstigen Geräten oder Daten sowie für sonstige Verluste, die aus der Nutzung entstehen. Die Haftungsausschlüsse in [LICENSE.txt](LICENSE.txt) und [LICENSE-CERN-OHL-S-2.0.txt](LICENSE-CERN-OHL-S-2.0.txt) gelten uneingeschränkt.

# Tagebuch

## 30.12.2026

- Vorschau: [mfxdiscover](mfxdiscover) soll zeigen, welche mfx-Lok in welchem Gleisabschnitt steht, ohne Umbau der Loks

## 28.12.2026

- [mbcNEO-APP 1.0.2](Generation_4/Software/Android/mbcNEO_APP): Stellpult an der MS2 mit Namen und Symbolen aus CS3-Stand oder Rocrail-Plan, Artikeltyp selbst wählbar, Anleitung mit Bildern
- Systemarchitektur überarbeitet: Diagramm, Übersicht aller Module mit Abbildungen, Regeln für den Bus
- [Hardware der 4. Generation](Generation_4/Hardware): Schaltpläne aller Module als PDF und Vorschaubilder ergänzt
- Neuer Abschnitt: Meine neue "Programmiersprache"
- Parametriercenter 3.1.0.0: Installationspaket mit aktualisierten Modulbildern und Bedienungsanleitung neu erstellt, Funktion unverändert
- Parametriercenter 2.2.7.0 und 3.0.0.0 entfernt, aktuell ist die Version 3.1.0.0
- Nicht mehr gültige E-Mail-Adressen aus Dokumenten und Bildern entfernt

## 27.12.2026

- mbc-80 mit ATmega644P: Firmware V2.0.2, zusammen mit der ESP8266-Firmware 1.06 für Apps und PC-Programme über WLAN geeignet
- MBCANLib 1.2.3
- mbcNEO-APP: Beschreibung um den Import von Rocrail-Gleisplänen ergänzt

## 23.12.2026

- Neu: [Hardware des mbc-80 RP2040 Zero](Generation_4/Hardware/mbc_80_RP2040ZERO_26_08_05) (Schaltplan, Platinenlayout, Bilder) mit Firmware V1.0.3
- Neu: [ESP8266-Firmware 1.06](Generation_4/Software/Module/Mbc80ESP8266/mbc_80_esp8266_1_06) für das WLAN-Modul des mbc-80 mit bis zu 3 gleichzeitigen Verbindungen
- MBCANLib 1.2.2
- Bilder zu allen Hardwareversionen der 4. Generation ergänzt
- 3. Generation: alle HEX-Dateien neu übersetzt

## 20.12.2026

- Neu: [Quellcodes der 3. Generation](Generation_3/Software/Quellcode)

## 10.12.2026

- Neu: [mbcNEO-APP 1.0.1](Generation_4/Software/Android/mbcNEO_APP), ein Bediengerät für Android-Tablets und -Smartphones mit Fahrpulten, Stellpult, Gleisbild und Fahrstraßen
- Parametriercenter 3.1.0.0 mit Unterstützung der mbcNEO-APP
- MBCANLib und Mbc80Lib 1.2.1: Lokliste der MS2 wird deutlich schneller geladen

## 13.11.2026

- mbc89-APP 1.0.3: Betrieb an einer MS2 mit Gleisbox ohne CS3, Anzeige der Fahrbefehle anderer Geräte
- MBCANLib und Mbc80Lib 1.2.0: vollständige Übertragung großer Datenmengen der CS3 über WLAN

## 07.11.2026

- Neu: [mbc89-APP 1.0.0](Generation_4/Software/Android/mbc89_APP), das mbc-89 mit Control Unit 6021, Control 80f, Keyboard 6040 und Memory 6043 als Android-App
- MBCANLib 1.1.2 und Mbc89Lib 1.1.1: Fehlerbehebungen

## 04.11.2026

- MBCANLib und Mbc80Lib 1.1.1: schnellere Anmeldung an der CS3 über WLAN

## 03.11.2026

- MBCANLib und Mbc80Lib 1.1.0: bis zu 3 gleichzeitige WLAN-Verbindungen am mbc-80 mit ESP32-C3

## 02.11.2026

- Haftungsausschluss ergänzt

## 22.09.2026

- Neu: mbc-80 mit ESP32-C3 (HW:26-08-05), Firmwareupdate per OTA

## 31.08.2026

Module mbc82, mbc89 und mbc93 ergänzt. BugFixes und RAM-Optimierung bei den anderen Modulen vorgenommen. 

## 23.08.2026

Unterstützte Hardwareversionen, Bedienungsanleitungen, Informations-MD und portierte Software unter Generation_4 hochgeladen

## 16.08.2026

Erste Bedienungsanleitungen zum neuen Parametriercenter und der portierten Module hochgeladen unter Generation_4/Dokumente

## 13.08.2026

Systemarchitektur ergänzt, Parametriercenter-ZIP unter 3. Generation ergänzt

## 09.08.2026

Neuanlage des Gits zum MBCAN-Projekt
