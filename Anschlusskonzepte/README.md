# Anschlusskonzepte

Wie werden Zentrale, Booster, Weichen, Signale und Gleise mit den MBCAN-Modulen verbunden? Diese Seite zeigt die Möglichkeiten nach Aufgaben geordnet. Alle Einzelheiten zu einem Modul stehen in der jeweils verlinkten Bedienungsanleitung.

| Aufgabe | Module |
| --- | --- |
| [1. Zentrale und PC anbinden](#1-zentrale-und-pc-anbinden) | mbc-80 |
| [2. Ältere Digitalgeräte weiter nutzen](#2-ältere-digitalgeräte-weiter-nutzen) | mbc-89 |
| [3. Fahrstrom und Booster](#3-fahrstrom-und-booster) | mbc-82, mbc-93, mbc-95, mbc-98 |
| [4. Weichen, Signale und Beleuchtung schalten](#4-weichen-signale-und-beleuchtung-schalten) | mbc-83, mbc-84, mbc-91, mbc-92 |
| [5. Stellpult und Schaltkontakte anschließen](#5-stellpult-und-schaltkontakte-anschließen) | mbc-81, mbc-83, mbc-84, mbc-91, mbc-92 |
| [6. Gleise überwachen](#6-gleise-überwachen) | mbc-88, mbc-90 |
| [7. Drehscheibe, Schiebebühne und Kran](#7-drehscheibe-schiebebühne-und-kran) | mbc-85, mbc-86, mbc-87, mbc-92 |

**In den Bildern**

- Blaue Leitung: MBCAN-Bus (Netzwerkkabel), jeweils von OUT nach IN
- Rote und braune Leitung: Gleissignal
- Rotes Dreieck am Gleis: Trennstelle
- Steckernetzteil am Modul: Versorgung mit 18 V DC

Die Regeln für den Bus stehen in der [Systemarchitektur](../README.md#1--systemarchitektur).

## 1. Zentrale und PC anbinden

Das mbc-80 verbindet den MBCAN-Bus mit der Zentrale. Der PC erreicht die Module über das WLAN des mbc-80 oder, bei CS2 und CS3, über das LAN der Zentrale.

**CS2 oder CS3, PC über WLAN**

![mbc-80 an einer CS2 oder CS3, PC über WLAN](Bilder/img_mbc_80_cs_wlan.png)

**CS2 oder CS3, PC über LAN**

![mbc-80 an einer CS2 oder CS3, PC über LAN](Bilder/img_mbc_80_cs_lan.png)

**MS2 mit Gleisbox, PC über WLAN**

![mbc-80 an einer MS2 mit Gleisbox, PC über WLAN](Bilder/img_mbc_80_ms2_wlan.png)

### Mehrere mbc-80 an einer Zentrale

An einem mbc-80 sind rund 100 Module möglich. Für größere Anlagen werden mehrere mbc-80 über einen Verteiler von Märklin angeschlossen. Jedes bildet einen eigenen MBCAN-Bus und hat eine eigene IP-Adresse.

**CS2 oder CS3: Terminal 60145 oder Vorgänger 60125**

![Zwei mbc-80 über ein Terminal an einer CS2 oder CS3](Bilder/img_mbc_80_mehrere_cs.png)

- Das Terminal wird mit seinem festen 9-poligen Kabel an die Zentrale angeschlossen und hat vier 7-polige Buchsen.
- Ein weiteres Terminal kann an der 9-poligen Buchse angesteckt werden.

**MS2 mit Gleisbox: MS II-Hub 60122**

![Zwei mbc-80 über einen MS II-Hub an einer Gleisbox mit MS2](Bilder/img_mbc_80_mehrere_ms2.png)

- Der Hub wird an eine der beiden Buchsen der Gleisbox angeschlossen und hat fünf Ausgänge. Die MS2 steckt an der anderen Buchse.
- An CS2 und CS3 darf der Hub nicht angeschlossen werden.

Hintergrund: [Mehr als 100 Module](../Grundlagen/02_Mehrere_mbc-80.md)

Anleitung: [mbc-80](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_80.pdf)

## 2. Ältere Digitalgeräte weiter nutzen

Das mbc-89 übersetzt Fahr- und Schaltbefehle älterer Märklin-Digitalgeräte in CAN-Nachrichten. Die Anschlussarten lassen sich beliebig kombinieren.

**Alle Möglichkeiten auf einen Blick**

![mbc-89 mit allen Anschlussmöglichkeiten](Bilder/img_mbc_89_uebersicht.png)

### Mit CS2, CS3 oder MS2

**Infrarot-Fernbedienung aus einer Startpackung:** Das Signal der zugehörigen Gleisbox geht an den TRACK-Eingang. An diesem Gleis fährt keine Lok.

![mbc-89 mit Infrarot-Fernbedienung](Bilder/img_mbc_89_748.png)

**Control Unit 6021:** Sie wird über den I2C-Bus angeschlossen und steuert Loks der neuen Zentrale.

![mbc-89 mit Control Unit 6021](Bilder/img_mbc_89_6021.png)

**Keyboard 6040 und Memory 6043:** Sie schalten Magnetartikel und zeigen auch Schaltungen der Zentrale an. Eine Control Unit ist dafür nicht nötig.

![mbc-89 mit Keyboard 6040 und Memory 6043](Bilder/img_mbc_89_6040_6043.png)

### Ohne CS2, CS3 oder MS2

**Beliebige MM2-Zentrale:** Das Gleissignal geht an den TRACK-Eingang. Die Befehle laufen nur in eine Richtung, von der Zentrale zu MBCAN.

![mbc-89 am Gleisausgang einer MM2-Zentrale](Bilder/img_mbc_89_mm_zentrale.png)

**Control Unit 6021 als Zentrale:** Über den I2C-Bus laufen die Befehle in beide Richtungen. Das mbc-89 ersetzt dabei das Interface 6051. Dessen s88-Anschluss übernehmen mbc-88 und mbc-90. PC-Programme verbinden sich über das mbc-80 und müssen das CAN-Protokoll von Märklin beherrschen.

![mbc-89 als Ersatz für das Interface 6051](Bilder/img_mbc_89_6051_ersatz.png)

Anleitung: [mbc-89](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_89.pdf)

## 3. Fahrstrom und Booster

> **Achtung:** Der Gleisausgang der Zentrale darf keinen eigenen Boosterkreis bilden. Die Ringleitung versorgt nur weitere Booster-Module und speist niemals direkt ein Gleis. Trennstellen zwischen den Boosterkreisen sind nach den Vorgaben von Märklin auszuführen.

### Booster mbc-93

Der mbc-93 ist ein Booster mit mfx-Rückmeldung und braucht einen eigenen Trafo.

**An einer CS3**

![mbc-93 an einer CS3](Bilder/img_mbc_93_cs3.png)

**An einer CS2**

![mbc-93 an einer CS2](Bilder/img_mbc_93_cs2.png)

**An einer MS2 mit Gleisbox**

![mbc-93 an einer MS2 mit Gleisbox](Bilder/img_mbc_93_ms2.png)

Anleitung: [mbc-93](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_93.pdf)

### Mehrere Booster mit dem Hub mbc-95

Der Hub teilt den MBCAN-Bus in vier Stränge auf und gibt das Gleissignal über das Netzwerkkabel an die mbc-93 weiter. Andere Module lassen sich an den Strängen ebenfalls betreiben, geben das Gleissignal aber nicht weiter.

**An einer CS3**

![mbc-95 mit mehreren Boostern an einer CS3](Bilder/img_mbc_95_cs3.png)

**An einer MS2 mit Gleisbox**

![mbc-95 mit mehreren Boostern an einer MS2 mit Gleisbox](Bilder/img_mbc_95_ms2.png)

Anleitung: [mbc-95](../Generation_3/Dokumente/mbc_beobachten_bd_mbc_95.pdf)

### Märklin-Booster 6017 nachrüsten

mbc-82 und mbc-98 ergänzen den Booster 6017 um die mfx-Rückmeldung.

| Aufbau | Not-Aus und Kurzschlussanzeige |
| --- | --- |
| Jeder Booster mit eigenem mbc-82 | je Booster |
| Erster Booster mit mbc-82, weitere mit mbc-98 am Boosterbus | gemeinsam für alle |

**Jeder Booster mit eigenem mbc-82 an einer CS3:** An einer CS2 geht das auch, solange deren interner Boosterbus nicht verwendet wird.

![Booster 6017 mit je einem mbc-82 an einer CS3](Bilder/img_mbc_82_einzeln_cs3.png)

**mbc-82 und mbc-98 am Boosterbus an einer CS3**

![Booster 6017 mit mbc-82 und mbc-98 an einer CS3](Bilder/img_mbc_82_boosterbus_cs3.png)

**mbc-82 und mbc-98 am Boosterbus an einer MS2 mit Gleisbox**

![Booster 6017 mit mbc-82 und mbc-98 an einer MS2 mit Gleisbox](Bilder/img_mbc_82_boosterbus_ms2.png)

**Nur mbc-98 am Boosterbus einer CS2**

![Booster 6017 mit mbc-98 an einer CS2](Bilder/img_mbc_98_cs2.png)

Anleitungen: [mbc-82](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_82.pdf), [mbc-98](../Generation_3/Dokumente/mbc_beobachten_bd_mbc_98.pdf)

## 4. Weichen, Signale und Beleuchtung schalten

| Was soll geschaltet werden? | Modul |
| --- | --- |
| Spulenantriebe, Beleuchtung, StartUp-Signale | mbc-83 |
| Servos | mbc-84 |
| Spulenantriebe, Wechselkontakte | mbc-91 |
| Antriebe, die Wechselstrom benötigen | mbc-92 |

**Antriebe, Beleuchtung und Signale am mbc-83**

![Weichenantriebe, Beleuchtung und Signale am mbc-83](Bilder/img_mbc_83_antriebe.png)

**Schattenbahnhof mit vier mbc-91:** Die Ausgänge werden je nach Aufgabe mit Relais oder Brücken bestückt. So schalten dieselben Module die Weichen und den Fahrstrom der Haltegleise.

![Schattenbahnhof mit vier mbc-91](Bilder/img_mbc_91_schattenbahnhof.png)

Anleitungen: [mbc-83](../Generation_4/Dokumente/mbc_schalten_bd_mbc_83.pdf), [mbc-84](../Generation_4/Dokumente/mbc_schalten_bd_mbc_84.pdf), [mbc-91](../Generation_4/Dokumente/mbc_schalten_bd_mbc_91.pdf), [mbc-92](../Generation_4/Dokumente/mbc_schalten_bd_mbc_92.pdf)

## 5. Stellpult und Schaltkontakte anschließen

Vorhandene Stellpulte, Reed-Kontakte und Schaltgleise lassen sich direkt am Decoder anschließen. Eine analoge Anlage wird so digital steuerbar, und das Stellpult bleibt in Betrieb. Die Zentrale erhält die Schaltbefehle ebenfalls.

**Stellpult am mbc-83**

![Stellpult am mbc-83](Bilder/img_mbc_83_stellpult.png)

**Reed-Kontakt oder Schaltgleis am mbc-83**

![Reed-Kontakt am mbc-83](Bilder/img_mbc_83_reed.png)

Beim mbc-91 und mbc-92 werden Stellpult und Kontakte genauso angeschlossen.

**Stellpult am Servodecoder mbc-84**

![Stellpult am mbc-84](Bilder/img_mbc_84_stellpult.png)

**Reed-Kontakt oder Schaltgleis am Servodecoder mbc-84**

![Reed-Kontakt am mbc-84](Bilder/img_mbc_84_reed.png)

**Gleisbildstellpult am mbc-81:** Das mbc-81 nimmt Taster und LEDs eines ganzen Stellpults auf. Die LEDs zeigen die Stellung der Artikel an.

![Taster und LEDs am mbc-81](Bilder/img_mbc_81_stellpult.png)

Anleitung: [mbc-81](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_81.pdf)

## 6. Gleise überwachen

Die Rückmelder gibt es in zwei Ausführungen. Das mbc-88 hat 8 Eingänge, das mbc-90 hat 16.

| Ausführung | Erkennung | Geeignet für |
| --- | --- | --- |
| ac | Massekontakt | 3-Leiter |
| dc | Stromsensor | 2-Leiter und 3-Leiter |

**mbc-88 ac mit Massekontakt**

![mbc-88 mit Massekontakt](Bilder/img_mbc_88_massekontakt.png)

**mbc-88 dc mit Stromsensor**

![mbc-88 mit Stromsensor](Bilder/img_mbc_88_stromsensor.png)

**mbc-90 ac mit Massekontakt**

![mbc-90 mit Massekontakt](Bilder/img_mbc_90_massekontakt.png)

**mbc-90 dc mit Stromsensor**

![mbc-90 mit Stromsensor](Bilder/img_mbc_90_stromsensor.png)

Anleitungen: [mbc-88](../Generation_4/Dokumente/mbc_melden_bd_mbc_88.pdf), [mbc-90](../Generation_4/Dokumente/mbc_melden_bd_mbc_90.pdf)

## 7. Drehscheibe, Schiebebühne und Kran

### Drehscheibe 7186

**Mit mbc-85:** Das Modul fährt Gleise gezielt an und meldet belegte Gleise. Die Drehscheibe wird dafür mit Motor-Umbausatz, Lokdecoder und Hall-Sensor ausgerüstet. An allen angeschlossenen Gleisen wird die Mittelleiterlasche zur Drehscheibe isoliert. Das Bedienteil mbc-94 ist optional.

![Drehscheibe 7186 am mbc-85](Bilder/img_mbc_85_drehscheibe.png)

**Mit mbc-92:** Einfache Steuerung über zwei Ausgänge. Ausgang 1 startet die Drehung, Ausgang 2 arbeitet als Wechselschalter.

![Drehscheibe 7186 am mbc-92](Bilder/img_mbc_92_drehscheibe.png)

Anleitungen: [mbc-85](../Generation_3/Dokumente/mbc_schalten_bd_mbc_85.pdf), [mbc-94](../Generation_3/Dokumente/mbc_schalten_bd_mbc_94.pdf), [mbc-92](../Generation_4/Dokumente/mbc_schalten_bd_mbc_92.pdf)

### Schiebebühne 7294 und 72941

**Anschluss über B1:** Die Rückmeldeleitungen liegen auf der Bühnenseite, die Mittelleiter sind zum Gleis hin getrennt. Die Abstellgleise brauchen deshalb eine eigene Einspeisung.

![Schiebebühne am mbc-86 über den Anschluss B1](Bilder/img_mbc_86_b1.png)

**Anschluss über B2:** Die Rückmeldeleitungen werden an den Steckern für die Oberleitung angeschlossen.

![Schiebebühne am mbc-86 über den Anschluss B2](Bilder/img_mbc_86_b2.png)

Anleitung: [mbc-86](../Generation_3/Dokumente/mbc_schalten_bd_mbc_86.pdf)

### Kran 7051

**Mit Stellpult:** Der Kran wird nicht umgebaut und behält seinen Lichttrafo. Das Stellpult ist optional, die Zentrale kann den Kran ebenfalls steuern.

![Kran 7051 am mbc-87 mit Stellpult](Bilder/img_mbc_87_kran.png)

**Zusätzlich mit Infrarot-Fernbedienung über das mbc-89**

![Kran 7051 am mbc-87 mit Infrarot-Fernbedienung](Bilder/img_mbc_87_kran_ir.png)

Anleitung: [mbc-87](../Generation_3/Dokumente/mbc_schalten_bd_mbc_87.pdf)
