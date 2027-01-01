
![MBCAN](https://github.com/TommyGermanyRetro/MBCAN/blob/main/Bilder/mbc_header_960.png)

# MBCAN

Herzlich willkommen auf meinen GitHub-Seiten zum Projekt „MBCAN“. Seit 2007 entwickle ich Module, die eine Märklin-Modelleisenbahn über den CAN-Bus steuern, schalten und überwachen. Bis Ende 2025 gab es dazu eine eigene Website. Die Pflege war mehr als aufwändig, deshalb habe ich sie geschlossen. Eigentlich wollte ich das Projekt damit abschließen.

Es kam anders: Moderne Prozessoren wie ESP32 und RP2040 und die Arbeit mit der KI Claude haben mir neue Motivation gegeben. Heute findet ihr hier alles zu MBCAN an einem Ort:

- **[Anschlusskonzepte](Anschlusskonzepte/README.md) und [Grundlagen](Grundlagen/README.md):** wie die Module angeschlossen werden und wie sie funktionieren, der beste Einstieg
- **[Generation 4](Generation_4):** elf Module für die Arduino IDE, mit Schaltplänen, Platinenlayouts und Bedienungsanleitungen. Alle laufen auf dem ATmega644P, für das mbc-80 gibt es auch Platinen mit ESP32-C3 und RP2040 Zero.
- **[Parametriercenter](Generation_4/Software/Tools):** Einstellen der Module und Firmwareupdate über den CAN-Bus
- **[Android-Apps](Generation_4/Software/Android):** mbc89-APP und mbcNEO-APP zum Fahren und Schalten mit Tablet oder Smartphone
- **[Generation 3](Generation_3):** der letzte Stand der ehemaligen Website mit Hardware, Firmware, Quellcodes und Anleitungen
- **[Generation 2](Generation_2/README.md):** vier frühe Module mit ATmega8 aus den Jahren 2010 bis 2012
- **[mfxdiscover](mfxdiscover):** Vorschau auf ein neues Projekt, das zeigen soll, welche mfx-Lok in welchem Gleisabschnitt steht
- **[Historie](Historie/README.md):** wie aus einer eigenen Digitalzentrale die heutigen Module wurden, mit den früheren Bedeutungen der Modulnummern

Fertige Bausätze und Warenkörbe biete ich nicht an. Ihr seid aber herzlich eingeladen, alles nachzubauen, zu verändern und weiterzuentwickeln. Was dabei erlaubt ist, steht unter [Lizenz](#5--lizenz).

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

Wie Zentralen, Booster, Weichen, Signale und Gleise angeschlossen werden, zeigt die Seite [Anschlusskonzepte](Anschlusskonzepte/README.md). Wie Bus, Rückmeldung, Gleissignal und Firmwareupdate funktionieren, erklären die [Grundlagen](Grundlagen/README.md). Einen Überblick über das ganze Projekt gibt der [Flyer](Grundlagen/mbc_verstehen_flyer.pdf) (PDF, 88 Seiten).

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

## 6.  Quellen

Auf diesen Unterlagen und Fundstellen baut MBCAN auf. Sie sind nur als Text genannt, mit dem Stand, der bei der Arbeit vorlag.

**Märklin: Protokolle, Anleitungen und Zeitschriften**

- Märklin: „Kommunikationsprotokoll CAN transportierbar über Ethernet“ (CS2-CAN-Protokoll), Version 1.0 und Version 2.0 vom 07.02.2012
- Märklin: „Einstieg in Märklin Digital“, Märklin-Sachbuch 0308, 1994
- Märklin: Bedienungsanleitungen zur Central Station 2 und zur Mobile Station 60653
- Märklin: „Central Station 3 – Kurzanleitung ab Softwareversion 2.5“ und CS3-Hilfe „Erweiterte Funktionalitäten der Ereignisse“, 2018
- Märklin: Anleitung zu den Lichtsignalen 76471 bis 76494
- Märklin: Produktangaben zu 60122, 60125 und 60145
- Märklin Magazin: Beiträge zur Central Station 3 und zu Signalen aus den Jahren 2017 bis 2019, darunter „CS3 praktisch einsetzen“ und „Lust auf Signale“

**Gleissignal (Motorola-Format), Adressen und I²C-Bus**

- Froitzheim: „Digitale Modellbahnsteuerung mit einem PC“, Abschnitt Signalerzeugung, veröffentlicht auf den Internetseiten von M. Grafe
- Märklin: „Einstieg in Märklin Digital“, siehe oben
- „Märklin Digital – Einführung“ und „Adressen und Daten“, CMs Digital-Homepage, Stand 1999
- Walter Fiedler: „Datenübertragung auf dem I2C-Bus“, veröffentlicht auf Dr. Königs Märklin-Digital-Page
- Viessmann: Gebrauchsanleitung zum Multiplexer 5229 für Lichtsignale

**mfx**

- Stefan Krauß: „Beschreibung des mfx-Schienenformats“, Version 1.0 von 2009 (mit Rainer Müller, Mike F. Schwarzer, Knut Schwichtenberg und Erwin Stegmaier) und Version 2.3 von 2017
- Stefan Krauß: „Gleisbox als Zentrale“, 2016
- Rainer Müller: mfx-Rückmeldeempfänger, 2022
- Daniel Sigg: Beiträge zur mfx-RDS-Rückmeldung, 2026
- persmodelrailroad.net: Schaltungsprinzip der mfx-Rückmeldung am Booster (mbc-82 und mbc-98)
- Stummiforum: Themen „Besetzt-Melder anhand mfx“ und „mfx-Rückmeldung, wie wird die erzeugt“

**CAN-Bus, Mikrocontroller und Bauteile**

- Atmel: Datenblatt „ATmega644P – 8-bit AVR“, 2008
- Microchip: Datenblatt „MCP2515 – Stand-Alone CAN Controller With SPI Interface“, 2003 und spätere Ausgabe DS20001801J
- Dallas Semiconductor: Datenblatt DS1820
- Microchip: Datenblätter 24LC1024 und 25LC1024; Winbond: Datenblatt W25Q64
- kreatives-chaos.com: Artikel zum CAN-Bus
- mikrocontroller.net: Artikel und Forum
- Christian Laguigner: Programmieren der MBCAN-Module über den Arduino

**Zentralen, Loklisten und Steuerungsprogramme**

- modellbahn.mahrer.net: Beiträge zum Märklin-CAN
- GBert: Projekt „railroad“ mit „can2udp“ auf GitHub
- Mittelleiter-Magazin: „Loklisten oder wie speichern Modellbahnzentralen die Triebfahrzeuginformationen?“
- stayathome.ch: Seiten zur Central Station 2 und Mobile Station 2
- Dokumentationen zu Rocrail und RailControl

**Bücher und Programmierung**

- Schmitt: „Mikrocomputertechnik mit Controllern der Atmel AVR-RISC-Familie“, 2008
- Luis: „C/C++ – Das komplette Programmierwissen für Studium und Job“, 2004
- Wolff: „HTML5 und CSS3 – Das umfassende Handbuch“, 2016
- SelfHTML: Anleitung zur Bildergalerie, 2018
- techtutorialsx.com und arduino.cc: Beispiele zum ESP8266

**Fremde Programmteile, Bibliotheken und Werkzeuge**

- Bootloader der 3. Generation: beruht auf einem Bootloader von mikrocontroller.net
- Ansteuerung des Sensors AS5600: Christian Laguigner, 2022
- 8x8-Zeichensatztabelle des SSD1306-Treibers: aus fremder Quelle
- Arduino-Umgebung mit MightyCore (MCUdude), arduino-pico, arduino-esp32, dem ESP8266-Kern und der Bibliothek ESP32Servo
- Android-Apps: Kotlin, AndroidX und Jetpack Compose
- Werkzeuge: Eagle (CadSoft), Atmel Studio, Microsoft Visual Studio, Claude (Anthropic)

**Bilder und Schriften**

- Schrift „Digit“: paldave, veröffentlicht auf dafont.com
- märklin-Schriftzug: Wikimedia Commons
- „Lokbilder für die Central Station 2“: stayathome.ch, nur in Bildschirmfotos zu sehen
- Lokbilder, Gleisbild- und Funktionssymbole einer Märklin Central Station 3, nur in Bildschirmfotos zu sehen

**Hinweis zu fremden Inhalten:** Für die genannten Quellen und für alle Internetseiten, auf die dieses Repository an anderer Stelle verweist, sind allein deren Autoren und Anbieter verantwortlich. Auf Inhalt, Richtigkeit, Verfügbarkeit und spätere Änderungen hat der Autor von MBCAN keinen Einfluss. Er macht sich diese Inhalte nicht zu eigen und übernimmt dafür, soweit gesetzlich zulässig, keine Gewähr und keine Haftung. Quellen und Verweise werden nicht laufend überprüft; Fundstellen können sich geändert haben oder nicht mehr bestehen. Die Rechte an den Quellen liegen bei ihren Urhebern, genannte Marken gehören ihren Inhabern. Die Nennung bedeutet keine Zusammenarbeit mit den Genannten und keine Empfehlung durch sie. Die Liste erhebt keinen Anspruch auf Vollständigkeit; Hinweise auf fehlende Quellen werden gern ergänzt. Im Übrigen gilt der Haftungsausschluss in Abschnitt 5.

# Tagebuch

## 01.01.2027

- Neu: [Anschlusskonzepte](Anschlusskonzepte/README.md) mit Anschlussbildern zu den Modulen, nach Aufgaben geordnet
- Neu: [Grundlagen](Grundlagen/README.md) zu Stecker und Bus, mehreren mbc-80, Gleissignal, Rocrail und Firmwareupdate
- Neu: [Historie](Historie/README.md) mit den Generationen 1 und 2 und den Modulnummern im Wandel
- Neu: [Generation 2](Generation_2/README.md) mit Schaltplänen, Platinen, Quellcodes und HEX-Dateien zu mbc-80, mbc-83, mbc-84 und mbc-88
- [Flyer](Grundlagen/mbc_verstehen_flyer.pdf) korrigiert: Anschluss mehrerer mbc-80 an CS2/CS3 und MS2, Anzahl der Rückmeldekontakte, Internetadresse
- [mbc-90 ac](Generation_4/Hardware/mbc_90_ATMEGA644P_23_11_25_ac) und [mbc-90 dc](Generation_4/Hardware/mbc_90_ATMEGA644P_23_11_25_dc): Platine korrigiert, der automatische Busabschluss war nicht mit Masse verbunden
- [Mbc89Lib](Generation_4/Software/Module/Mbc89Lib) 1.1.2: Magnetartikel 317 bis 320 (Decoder 80) werden vom Gleis richtig übersetzt
- mbc-89, Generation 3, Firmware 2.17: dieselbe Korrektur im [Quellcode](Generation_3/Software/Quellcode/mbc_89_22_03_01_2_17) und in den HEX-Dateien ([ISP](Generation_3/Software/mbc_89_22_03_01_isp.zip), [Upgrade](Generation_3/Software/mbc_89_22_03_01_upgrade.zip))
- Neuer Abschnitt: Quellen
- Bedienungsanleitungen, Flyer und Parametriercenter 3.1.0.0: Nutzungshinweise an die Lizenzen dieses Repositorys angepasst, Installationspaket neu erstellt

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
