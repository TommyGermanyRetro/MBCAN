
![MBCAN](https://github.com/TommyGermanyRetro/MBCAN/blob/main/Bilder/mbc_header_960.png)

# MBCAN

Herzlich willkommen auf meinen GITHUB-Seiten zum Projekt "MBCAN". Bis Ende 2025 hatte ich noch eine Website mit allen Infos rund um das Projekt. Die Pflege war aber mehr als aufwändig, und so habe ich sie geschlossen. Außerdem war das Projekt zu diesem Zeitpunkt bereits 18 Jahre alt. Also Zeit, es abzuschließen und Neues auszuprobieren.

Damit der letzte Stand der Unterlagen nicht verloren geht, habe ich ein eigenes Git erstellt, auf dem die Downloads der ehemaligen Website und die Quellcodes der Firmware abgelegt sind (<a href="https://github.com/TommyGermanyRetro/MBCAN/tree/main/Generation_3">Generation_3 hier im Git</a>, Quellcodes unter [Generation_3/Software/Quellcode](Generation_3/Software/Quellcode)).

Durch die Beschäftigung mit moderneren Prozessoren wie ESP32 und RP2040 habe ich neue Motivation für das Projekt gefunden und portiere gerade die 3. Generation Arduino IDE tauglich auf die Prozessoren ATMEGA644P (wie bei der 3. Generation), den ESP32-C3, den Waveshare RP2040 Zero und den RP RP2040 Pi Pico. Diese Versionen bezeichne ich als 4. Generation.

Passend gibt es ein erweitertes Parametriercenter, welches auch das Firmwareupdate der neuen Prozessoren über den CAN-Bus ermöglicht. Dazu wird die OTA-Funktionalität genutzt. Für den mbc80 gibt es neben der ATMEGA644P-Version die Eagle-Daten für den ESP32-C3 und den RP2040 Zero unter [Generation_4/Hardware](Generation_4/Hardware). Nur die Bedienungsanleitungen und Warenkörbe, die ich früher mal geschrieben habe, wird es nicht mehr geben.

Solltet ihr Spaß an der Weiterentwicklung auf Basis dieser Sketche haben seid ihr gerne eingeladen, den Sourcecode fleißig zu nutzen und zu experimentieren.

Bleibt gesund,<br>
Thomas

## 1.  Systemarchitekur

Im folgenden Bild ist die Systemarchitektur von MBCAN abgebildet. Der CAN-Bus erfordert eine strikte Linienstruktur. Für Verzweigungen ist ein Hub notwendig zur Sicherstellung der Terminierung des Busses zur Vermeidung von ungewolltem Verhalten.

![MBCAN](https://github.com/TommyGermanyRetro/MBCAN/blob/main/Bilder/img_mbc_systemarchitektur.png)

## 2.  Portierungshistorie

In der nachfolgenden Tabelle sind die bereits portierten (Generation_4/Module) UND getesteten Hardwareversionen und Sketches gelistet. D.h. die für die anderen Prozessoren erstellten Sketches sind Vorschläge ohne echte Überprüfung an einer Hardware. Die verlinkten Hardwareversionen führen zu Schaltplan, Platinenlayout (Eagle) und Bildern des Moduls. Bei mbc-88 und mbc-90 steht ac für Wechselstrom und dc für Gleichstrom. Die Spalte Android nennt Module, die als App auf einem Android-Tablet oder -Smartphone nachgebildet sind (Generation_4/Software/Android).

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
	
## 4.  Lizenz

Soweit nicht ausdrücklich anders angegeben, gelten für dieses Repository folgende Lizenzen (Einzelheiten in [LICENSE.txt](LICENSE.txt)):

| Inhalt | Lizenz |
| --- | --- |
| Software: Sketches, Bibliotheken, Firmware, HEX-Dateien, Parametriercenter, CANMON | [MIT](LICENSE.txt) |
| Hardware: Schaltpläne und Layouts (Eagle), Gerber- und Bohrdaten, Stücklisten, 3D-Druck-Dateien | [CERN-OHL-S-2.0](LICENSE-CERN-OHL-S-2.0.txt) |
| Dokumentation und Bilder: READMEs, Bedienungsanleitungen, Übersichten, Flyer, Fotos | [CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/legalcode.de) |

Fremdbestandteile (MightyCore-Dateien, die 8x8-Zeichensatztabelle des SSD1306-Treibers, Arduino-Kerne in den HEX-Dateien) behalten ihre eigenen Lizenzen. Märklin, Central Station, Connect 6021 und Mobile Station sind Marken ihrer Inhaber; MBCAN ist kein Produkt dieser Firmen.

**Haftungsausschluss:** Alle Inhalte dieses Repositorys werden ohne Mängelgewähr ("wie besehen") und ohne jede Gewährleistung bereitgestellt. Nachbau, Anschluss und Nutzung der Hardware und Software erfolgen auf eigene Gefahr. Soweit gesetzlich zulässig, übernimmt der Autor keine Haftung für Schäden an Modellbahnanlagen, Zentralen, Decodern, Fahrzeugen, Rechnern, sonstigen Geräten oder Daten sowie für sonstige Verluste, die aus der Nutzung entstehen. Die Haftungsausschlüsse in [LICENSE.txt](LICENSE.txt) und [LICENSE-CERN-OHL-S-2.0.txt](LICENSE-CERN-OHL-S-2.0.txt) gelten uneingeschränkt.

# Tagebuch

## 23.12.2026

Neu: **Hardware des mbc-80 RP2040 Zero** (Eagle-Schaltplan, Platinenlayout und Bilder) unter [Generation_4/Hardware/mbc_80_RP2040ZERO_26_08_05](Generation_4/Hardware/mbc_80_RP2040ZERO_26_08_05). Jeder Hardwareordner unter Generation_4/Hardware hat jetzt ein README mit den Bildern von Modul und Platine; die Hardwareversionen in der Tabelle verlinken dorthin.

**mbc-80 RP2040 Zero (HW:26-08-05)** hardwaregetestet und in der Tabelle ergänzt: Anmeldung an der CSx, MBCAN-Bus mit einem mbc-92 und Parametriercenter über das ESP8266-WLAN-Modul. Auf dieser Platine hat nur der MCP2515 des MBCAN-Busses einen Quarz; sein CLKOUT-Pin taktet den MCP2515 des CS2-Busses. Der Sketch heißt jetzt Mbc80_RP2040_Zero_HW260805 (Firmware V1.0.3).

**MBCANLib 1.2.2:** Neu `MbcCan::setClkOut()` schaltet den CLKOUT-Pin des MCP2515 ein (Takt 1:1), damit ein zweiter MCP2515 ohne eigenen Quarz getaktet werden kann. Standard ist aus; eingeschaltet ist CLKOUT nur im mbc-80-Sketch RP2040 Zero, alle anderen Module arbeiten unverändert wie mit 1.2.1.

Neu: **ESP8266-Firmware 1.06** für das WLAN-Modul des mbc-80 (ATmega644P, RP2040 Pico/Zero) unter [Generation_4/Software/Module/Mbc80ESP8266](Generation_4/Software/Module/Mbc80ESP8266/mbc_80_esp8266_1_06). Sie hat jetzt den Funktionsumfang des mbc-80 ESP32-C3: bis zu 3 TCP-Clients gleichzeitig, nicht blockierendes Senden mit Sendepuffer je Client, Webportal auch bei bestehender Verbindung. Behoben ist ein Absturz im Webportal, wenn im EEPROM keine gültigen Zugangsdaten standen; mit 1.05 gespeicherte Zugangsdaten bleiben erhalten. Hardwaregetestet mit dem mbc-80 RP2040 Zero.

Die **mbcNEO-APP** arbeitet auch mit dem mbc-80 RP2040 Zero und dem ESP8266-WLAN-Modul, hardwaregetestet an einer CS3 plus und an einer MS2 mit Gleisbox.

**3. Generation neu übersetzt:** Alle HEX-Dateien unter Generation_3/Software sind aus den Quellen unter Generation_3/Software/Quellcode neu übersetzt (Atmel-Toolchain 3.6.2, Konfiguration Debug). Ein Build der Projekte ergibt sie jetzt Byte für Byte; bisher stammten einige HEX-Dateien aus älteren Ständen der mbc_lib. Alle ISP-Dateien enthalten denselben MBCAN-Bootloader aus mbc_bootloader, auch beim mbc-91; der eigene Bootloader des mbc-91 ist entfallen. Der Bootloader wird mit avr-gcc 4.9.2 übersetzt, Hinweise im README des Quellcode-Ordners. Nur kompiliert, nicht hardwaregetestet.

## 20.12.2026

Neu: **Quellcodes der 3. Generation** unter Generation_3/Software/Quellcode. Zu jeder HEX-Datei unter Generation_3/Software liegt die Atmel-Studio-Projektmappe des Moduls, dazu die gemeinsame Bibliothek mbc_lib und die beiden CAN-Bootloader. Die Zuordnung der Projekte zu den HEX-Dateien und die Hinweise zum Übersetzen stehen im README des Ordners.

## 10.12.2026

Neu: **mbcNEO-APP** für Android (Version 1.0.1) unter Generation_4/Software/Android/mbcNEO_APP mit Quellcode, fertiger APK und Anleitung. Ein Bediengerät für Tablet oder Smartphone mit einer Oberfläche im Stil von CS3 und MS2: zwei Fahrpulte und ein Lokpult, Stellpult (MM und mit CS3 auch DCC), Gleisbild und Gleisraster der CS3 mit allen Bedienfunktionen, Fahrstraßen mit s88-Automatik. Die App verbindet sich per WLAN über einen mbc-80 (ESP32-C3) mit dem CAN-Bus und arbeitet an einer CS3/CS3 plus oder an einer MS2 mit Gleisbox. Symbole für Artikel und Lokfunktionen liest sie von der CS3, ohne CS3 nutzt sie einen eigenen Zeichensatz. Version 1.0.1 lädt beim ersten Verbinden die Daten der Zentrale selbst und zeigt die Dialoge auf dem Smartphone vollständig. Hardwaregetestet an einer CS3 plus mit Tablet und Smartphone.

**Parametriercenter 3.1.0.0:** Unterstützt die mbcNEO-APP (Artikelnummer 897x); dort sind nur die Softwareversion und Mapping / Mapping & Direkt einstellbar, die übrigen Felder sind inaktiv. Die Bedienungsanleitung nennt als Kontakt info@mbcan.net und verweist für den Download auf dieses Repository. Neu als fertiges Installationspaket unter Generation_4/Software/Tools. Hardwaregetestet.

**MBCANLib/Mbc80Lib 1.2.1:** Der MCP2515 kann jetzt beide Empfangspuffer nutzen (Rollover, zuschaltbar mit `MbcCan::setRxRollover()`); ohne Rollover hat er faktisch nur einen Empfangsplatz, und bei dichter Folge gehen Nachrichten verloren. Eingeschaltet ist der Rollover nur in den mbc-80-Sketchen ESP32-C3 und RP2040; alle anderen Module arbeiten unverändert wie mit 1.2.0. Neu `MbcCan::rxOverflow()`, die mbc-80-Sketche ESP32-C3 und RP2040 melden einen Empfangsüberlauf über die serielle Schnittstelle. Folgenachrichten einer Anfrage 0x40 aus dem WLAN (z. B. der Lokname bei `lokinfo` der MS2) gehen sofort auf den CS2-Bus; die MS2-Lokliste kommt damit in rund 7 s statt 55–70 s. Hardwaregetestet mit dem mbc-80 ESP32-C3 an MS2 und CS3 plus.

## 13.11.2026

**mbc89-APP 1.0.3** für Android: Wird die App aus der Liste der zuletzt benutzten Apps weggewischt, trennt sie die Verbindung zur mbc-80 und beendet sich; bisher lief die Verbindung im Hintergrund weiter. Hardwaregetestet.

MBCANLib/Mbc80Lib 1.2.0: Der mbc-80 ESP32-C3 liest nach einer Anfrage 0x40 aus dem WLAN die Antwort und den kompletten Datenstrom der CS3/MS2 am Stück und reicht ihn über einen Sendepuffer je WLAN-Client weiter; andere Nachrichten werden solange zurückgestellt und danach in Reihenfolge bearbeitet. Vorher gingen bei großen Datenströmen der CS3 Pakete verloren. Stopp/Go/Halt gehen auch während eines Datenstroms sofort durch. Firmware mbc-80: ESP32-C3 V1.0.3, ATmega644P V2.0.1, RP2040 Pico/Zero V1.0.1. Hardwaregetestet mit dem mbc-80 ESP32-C3 an CS3 plus und MS2. Der RP2040 (Pico/Zero) liest die CAN-Busse jetzt auf seinem zweiten Kern in Warteschlangen, damit der Datenstrom trotz der langsameren UART zum ESP8266 vollständig ankommt (nur kompiliert). **Das mbc-80 mit ATmega644P ist keine Lösung mehr:** Seine UART zum ESP8266 ist langsamer als der Datenstrom der CS3, und mit 4 KB RAM lässt er sich nicht zwischenspeichern. Für Apps und PC-Programme über WLAN ist mindestens das mbc-80 auf ESP32-C3-Basis nötig.

**mbc89-APP 1.0.2** für Android: An einer MS2 mit Gleisbox ohne CS3 folgt die App jetzt auch dem Einschalten der Anlage an der MS2. Die MS2 sendet dabei kein „Go“, das die App erreicht; die App wertet stattdessen die Quittung „Stopp/Go an alle“ der Gleisbox aus. Zusammen mit 1.0.1 sind ohne CS3 Anmeldung, Fahren, Zubehör, Stopp/Go und s88 mit Memory-Automatik hardwaregetestet.

**mbc89-APP 1.0.1** für Android: Fahrbefehle anderer Geräte (CS3, MS2, andere Apps) erscheinen in der Anzeige der App, auch für Loks, die die CS3 der Connect6021 zugeordnet hat. Mit „Mapping & Direkt“ steuert die App MM-Loks direkt über die Adresse, auch an einer MS2 mit Gleisbox ohne CS3. Entfernt oder ändert die CS3 eine Lokzuordnung, gilt der frei gewordene Platz sofort wieder als MM-Adresse, ohne Neustart. Die Anleitung erklärt „Mapping“ und „Mapping & Direkt“ in einer Tabelle. Hardwaregetestet an einer CS3 plus und an einer MS2 mit Gleisbox.

## 07.11.2026

Neu: **mbc89-APP** für Android (Version 1.0.0) unter Generation_4/Software/Android/mbc89_APP mit Quellcode, fertiger APK und Anleitung. Die App bildet das mbc-89 mit Control Unit 6021, Control 80f, Keyboard 6040 und Memory 6043 auf Tablet oder Smartphone nach und verbindet sich per WLAN über einen mbc-80 (ESP32-C3) mit dem CAN-Bus. Hardwaregetestet an einer CS3, auch mit zwei Geräten gleichzeitig.

MBCANLib 1.1.2 / Mbc89Lib 1.1.1: CAN-Hash nach CS2-Protokoll 2.0 (bisher bekamen Module derselben Art mit Modulnummer #0/#1 denselben Hash). `MbcWifiBridge` sendet nicht mehr blockierend und trennt einen Client, der nichts mehr annimmt, statt durch den Watchdog neu zu starten. Hardwaregetestet mit dem mbc-80 ESP32-C3.

## 04.11.2026

MBCANLib/Mbc80Lib 1.1.1, mbc-80 ESP32-C3 V1.0.2: Nicht blockierender TWAI-Versand (`MbcCan`-Parameter `nonBlockingTx`, nur beim mbc-80 gesetzt). Damit meldet sich ein Android-Tablet-Modul über die CAN-TCP-Bridge des mbc-80 auch ohne MBCAN-Teilnehmer an der CS3 mit allen 76 Konfigkanälen an; vorher bremste der blockierende Versand die Bridge. Hardwaregetestet.

## 03.11.2026

MBCANLib/Mbc80Lib 1.1.0, mbc-80 ESP32-C3 V1.0.1: `MbcWifiBridge` nimmt bis zu 3 TCP-Clients gleichzeitig an, z. B. Parametriercenter und Android-Tablet am selben mbc-80. WLAN-Setup-Webportal zentriert. Hardwaregetestet.

## 02.11.2026

Haftungsausschluss im Abschnitt Lizenz ergänzt.

## 22.09.2026

mbc-80 ESP32-C3 (HW:26-08-05) hardwaregetestet und in der Tabelle ergänzt. Außerdem funktioniert das Firmwareupdate per OTA für den ESP32-C3 zuverlässig.

## 31.08.2026

Module mbc82, mbc89 und mbc93 ergänzt. BugFixes und RAM-Optimierung bei den anderen Modulen vorgenommen. 

## 23.08.2026

Unterstützte Hardwareversionen, Bedienungsanleitungen, Informations-MD und portierte Software unter Generation_4 hochgeladen

## 16.08.2026

Erste Bedienungsanleitungen zum neuen Parametriercenter und der portierten Module hochgeladen unter Generation_4/Dokumente

## 13.08.2026

Systemarchitekur ergänzt, Parametriercenter-ZIP unter 3. Generation ergänzt

## 09.08.2026

Neuanlage des Gits zum MBCAN-Projekt
