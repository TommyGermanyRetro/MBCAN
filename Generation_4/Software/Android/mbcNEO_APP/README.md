# mbcNEO-APP – Bediengerät für Android

Android-App zum Fahren und Stellen an Märklin-Anlagen am CAN-Bus, mit einer Touch-Oberfläche im
Stil von CS3 und MS2. Sie läuft auf Tablet oder Smartphone: Loks fahren, Magnetartikel schalten,
Gleisbild und Gleisraster der CS3 bedienen und Fahrstraßen mit s88-Automatik speichern. Die App
verbindet sich per WLAN mit einer **mbc-80** (ESP32-C3, oder RP2040 Zero bzw. ATmega644P mit
ESP8266-WLAN-Modul).
Gegenüber der Zentrale tritt sie als Connect6021 auf, gegenüber dem Parametriercenter als
MBCAN-Modul mit der Artikelnummer 8970.

## Funktionen

- Zwei Fahrpulte und ein Lokpult mit allen aktiven Loks; Lokliste, Lokbilder und Funktionssymbole
  kommen von der Zentrale (CS3 oder MS2).
- „Mapping“ und „Mapping & Direkt“: An der CS3 sind entweder nur die der Connect6021 zugeordneten
  Loks wählbar oder alle Loks der Lokliste; an der MS2 mit Gleisbox alle.
- Stellpult mit 16 Artikeln je Seite. Mit CS3 MM 1–320 und DCC 1–2048, umschaltbar in der App; Typ,
  Name und Stellung kommen von der CS3. Mit MS2 Adressen 1–320 in dem Protokoll (MM oder DCC), das an
  der MS2 für Magnetartikel eingestellt ist.
- **Stellpult an der MS2 mit Namen und Symbolen:** aus einem gespeicherten CS3-Stand, aus einem
  Rocrail-Plan oder selbst gewählt. Langes Drücken auf eine Kachel öffnet die Auswahl von Artikeltyp
  und Name, auch für Dreiwegweichen und mehrbegriffige Signale mit mehreren Adressen.
- Gleisbild und Gleisraster der CS3 mit allen Bedienfunktionen: schalten, mehrbegriffige Artikel,
  Verweise auf andere Seiten, s88-Belegtmelder. Ohne CS3 aus einem Gleisplan-Ordner (gespeicherte
  CS3-Stände oder Rocrail-Pläne).
- **Import von Rocrail-Gleisplänen:** Die Plandatei von Rocrail (`plan.xml`, der Name ist beliebig,
  die Endung muss `.xml` sein) in den Gleisplan-Ordner kopieren und im Gleisbild über **Stand: … ▾**
  auswählen. Jede Ebene des Plans wird eine Seite im Gleisraster. Übernommen werden Gleise, Bögen,
  Prellböcke, Weichen, Kreuzungen und Doppelkreuzungsweichen, Lichtsignale und Bahnübergänge mit
  Adresse, Protokoll (MM oder DCC) und Rocrail-Kennung; die Artikel lassen sich direkt schalten.
  Wählbar ist der Plan an einer MS2 oder wenn die CS3 nicht über das Netz erreichbar ist.
- Fahrstraßen: vier Gruppen mit je 24 Fahrstraßen und bis zu 20 Schritten, Verriegelung kreuzender
  Fahrstraßen und s88-Automatik. Sie liegen in der App, nicht in der Zentrale.
- Anmeldung an der CS3 (Konfigurationskanäle) und am Parametriercenter (Systemarray). Einstellbar sind
  nur Softwareversion und Mapping. Als Messwerte meldet die App Akkuspannung, Akkutemperatur und
  „Netzteil gesteckt“.
- Automatische Wiederverbindung, Meldungsliste, helle und dunkle Darstellung, eingebaute deutsche
  Anleitung.
- Mehrere Geräte gleichzeitig an derselben mbc-80, jedes als eigenes Modul.

Die Symbole für Artikel und Lokfunktionen liest die App zur Laufzeit von der CS3. Ohne CS3 nutzt sie
einen eigenen Zeichensatz. Märklin-Grafiken sind weder im Quellcode noch in der APK enthalten.

## Ansichten

### Mit CS3

Bei diesen Aufnahmen war eine CS3 plus angeschlossen. Die Symbole der Artikel und Lokfunktionen,
das Gleisbild und die Lokbilder hat die App von dieser CS3 importiert; sie sind nicht Teil der App.

**Stellpult auf dem Tablet.** Das Herzstück für den Stellwerker: 16 Magnetartikel je Seite, jeder
mit Symbol, Namen aus der CS3 und je einer roten und grünen Taste. Links und rechts liegen zwei
Fahrpulte mit Lokbild, Fahrregler und allen Funktionstasten, unten die komplette Lokliste der CS3.
Fahren und Stellen gehen so gleichzeitig, ohne den Bildschirm zu wechseln.

![Stellpult](Bilder/01_stellpult.png)

**Gleisbild.** Der Gleisplan, wie er auf der CS3 gezeichnet ist, mit jeder Weiche und jedem Signal
in seiner aktuellen Stellung. Ein Tipp stellt um, mit zwei Fingern wird gezoomt. Was an der CS3
oder an einem anderen Gerät geschaltet wird, erscheint hier sofort.

![Gleisbild](Bilder/02_gleisbild.png)

**Fahrstraßen.** Vier Gruppen mit je 24 Fahrstraßen, wie beim Memory 6043. Eine Fahrstraße wird
einfach durch Schalten aufgenommen und später mit einem Tipp gestellt; A1 ist hier gerade gestellt
(✓). Verriegelung und s88-Automatik lassen sich pro Gruppe einschalten.

![Fahrstraßen](Bilder/03_fahrstrassen.png)

**Lokpult.** Alle aktiven Loks nebeneinander, jede mit eigenem Fahrregler und eigenen
Funktionstasten. Praktisch, wenn mehrere Züge gleichzeitig unterwegs sind.

![Lokpult](Bilder/04_lokpult.png)

**Fahrpult auf dem Smartphone.** Auch auf dem kleinen Bildschirm im Querformat bleibt das Fahren
übersichtlich: ein großer Drehregler, Tipp in die Mitte wechselt die Richtung, links und rechts die
Funktionen. Mit einem Wisch geht es zum zweiten Fahrpult.

![Smartphone Fahrpult](Bilder/05_smartphone_fahrpult.png)

**Stellpult auf dem Smartphone.** Dieselben 16 Artikel, platzsparend in vier Reihen; die Tasten
liegen links und rechts neben dem Symbol und sind gut mit dem Daumen zu treffen.

![Smartphone Stellpult](Bilder/06_smartphone_stellpult.png)

### Ohne CS3 (MS2 mit Gleisbox)

Auch ohne CS3 ist mbcNEO voll einsatzfähig. Diese Aufnahmen entstanden an einer MS2 mit Gleisbox.
Alle Symbole stammen aus dem eigenen Zeichensatz der App, die Lokliste kommt von der Master-MS2.

**Stellpult.** Die MS2 kennt keine Artikelliste, deshalb sind alle Adressen schaltbar. Ohne Gleisplan
und eigene Auswahl erscheinen sie ohne Namen. Die Stellung zeigt die App als rote oder grüne Lampe, sobald ein Artikel geschaltet wurde,
egal ob an der MS2 oder in der App. Ob MM oder DCC geschaltet wird, gibt die Einstellung der MS2 vor;
die App erkennt sie am ersten Artikel, der nach dem Umstellen an der MS2 geschaltet wird.

![Stellpult ohne CS3](Bilder/11_ms2_stellpult.png)

**Stellpult mit Rocrail-Plan.** Name und Typ der Artikel kommen aus der Plandatei. Dieses und die
drei folgenden Bilder zeigen die App-Oberfläche mit Beispieldaten.

![Stellpult mit Rocrail-Plan](Bilder/17_ms2_stellpult_rocrail.png)

**Artikeltyp wählen.** Langes Drücken auf eine Kachel öffnet die Auswahl. Der Dialog zeigt, welche
Adressen der Artikel belegt und was bei jeder Stellung geschaltet wird.

![Artikeltyp wählen](Bilder/18_ms2_artikeltyp.png)

**Gleisraster aus Rocrail.** Der importierte Plan mit den Stellungen aller Weichen und Signale. Der im
Stellpult gewählte Typ gilt auch hier.

![Gleisraster aus Rocrail](Bilder/19_ms2_gleisraster_rocrail.png)

**Mehrbegriffiges Signal.** Ein Tipp auf das Signal im Plan öffnet die Auswahl der Signalbilder.

![Signalbild wählen](Bilder/20_ms2_stellung.png)

**Gleisbild.** Hier kommt der Plan aus dem Gleisplan-Ordner: Die App legt jedes Gleisbild der CS3
dort selbst ab, und so steht der Plan auch dann zur Verfügung, wenn nur eine MS2 läuft. Gezeichnet
wird er mit den eigenen Symbolen der App.

![Gleisbild ohne CS3](Bilder/12_ms2_gleisbild.png)

**Fahrstraßen.** Sie liegen in der App und arbeiten mit der MS2 genauso wie mit der CS3.

![Fahrstraßen ohne CS3](Bilder/13_ms2_fahrstrassen.png)

**Lokpult.** Die Loks der MS2 mit ihren Funktionstasten. Die Lokbilder stammen aus einem eigenen
Lokbilder-Ordner, hier gefüllt mit der Sammlung „Lokbilder für die Central Station 2“ von
stayathome.ch (<https://www.stayathome.ch/lokbilder.htm>, 666 Bilder, für private Zwecke kostenlos).
Passt ein Dateiname nicht genau zum Loknamen, wird das Bild einmal in der Lokauswahl über „Bild …“
zugeordnet.

![Lokpult ohne CS3](Bilder/14_ms2_lokpult.png)

**Fahrpult auf dem Smartphone.** Bei MM-Loks zeigt der Regler die Fahrstufe statt km/h.

![Smartphone Fahrpult ohne CS3](Bilder/15_ms2_smartphone_fahrpult.png)

**Stellpult auf dem Smartphone.** Die an der MS2 geschalteten Stellungen erscheinen auch hier.

![Smartphone Stellpult ohne CS3](Bilder/16_ms2_smartphone_stellpult.png)

## Voraussetzungen

- mbc-80 mit ESP32-C3 als WLAN-Bridge, Firmware mit **MBCANLib/Mbc80Lib 1.2.1** (siehe
  [MBCANLib](../../Module/MBCANLib) und [Mbc80Lib](../../Module/Mbc80Lib)), oder mbc-80 mit RP2040 Zero
  (HW 26.08.05) und ESP8266-WLAN-Modul, Firmware mit **MBCANLib 1.2.2** und ESP8266-Firmware **1.06**
  (siehe [Mbc80ESP8266](../../Module/Mbc80ESP8266)), oder mbc-80 mit ATmega644P (HW 21.10.01) ab
  Firmware **V2.0.2** mit **MBCANLib 1.2.3** und ESP8266-Firmware **1.06**.
- Zentrale: CS3 oder CS3 plus oder MS2 mit Gleisbox. Eine CS2 wird nicht unterstützt.
- Android 8.0 oder neuer, Tablet oder Smartphone, Querformat.
- Für das Parametriercenter: Version 3.1.0.0 oder neuer (siehe [Tools](../../Tools)).

## Fertige App installieren

1. [Release/mbcNEO-APP-1.0.2.apk](Release/mbcNEO-APP-1.0.2.apk) auf das Gerät laden. Eine
   installierte ältere Fassung wird dabei aktualisiert, Einstellungen und Seriennummer bleiben erhalten.
2. Die Installation aus dieser Quelle erlauben (Android fragt beim Öffnen der Datei nach).
3. App starten, über **⚙** bei **Bridge** die IP-Adresse der mbc-80 und den Port 15731 eintragen und
   **Verbinden** tippen. Mit CS3 dort auch deren Adresse eintragen, darüber holt die App Gleisbild,
   Artikelsymbole und Lokbilder.

Die Bedienung beschreibt die [Anleitung](app/src/main/assets/anleitung.md), die auch in der App unter
**⚙ → Anleitung** steht.

## App selbst bauen

Benötigt werden **JDK 17** und das **Android SDK** (Plattform 35). Am einfachsten geht es mit
Android Studio: den Ordner `mbcNEO_APP` öffnen und **Run** wählen.

Ohne Android Studio, im Ordner `mbcNEO_APP`:

```
gradlew assembleDebug
```

Unter Linux und macOS heißt der Aufruf `./gradlew assembleDebug` (falls nötig vorher
`chmod +x gradlew`). Die APK liegt danach in `app/build/outputs/apk/debug/app-debug.apk`. Die
Unit-Tests laufen mit `gradlew testDebugUnitTest`.

Für eine eigene signierte Release-Fassung einen Schlüssel anlegen und daneben eine Datei
`keystore.properties` ablegen (beide werden nicht eingecheckt):

```
storeFile=mein-schluessel.jks
storePassword=...
keyAlias=...
keyPassword=...
```

Danach erzeugt `gradlew assembleRelease` die signierte APK in `app/build/outputs/apk/release/`.

**Hinweis zur Seriennummer:** Die App bildet ihre Seriennummer aus der Android-ID des Geräts. Diese
hängt vom Signaturschlüssel ab. Eine selbst gebaute oder anders signierte Fassung meldet sich daher
an CS3 und Parametriercenter als neues Modul.

## Aufbau des Projekts

| Pfad | Inhalt |
| --- | --- |
| `app/src/main/java/de/mbcneo/android/core` | Protokoll-Core ohne Android-Abhängigkeit: Connect6021, Parametriercenter, CS2-Konfiguration, Lokdatenbank, Fahrstraßen, s88 |
| `app/src/main/java/de/mbcneo/android/transport` | TCP-Verbindung zur mbc-80, 13-Byte-CAN-Pakete |
| `app/src/main/java/de/mbcneo/android/storage` | Speicherung der Identität |
| `app/src/main/java/de/mbcneo/android` | Dienst, Oberfläche (Compose), Gleisbild, Stellpult, Symbole |
| `app/src/main/assets/anleitung.md` | Bedienungsanleitung |
| `app/src/test` | Unit-Tests mit Testdaten einer CS3 plus und einer MS2 |
| `Release` | Fertige, signierte APK |
| `Bilder` | Bildschirmansichten für dieses README |

## Version

**1.0.2** (28.12.2026)

- Stellpult an der MS2: Namen, Typen und Symbole aus dem CS3-Stand oder dem Rocrail-Plan.
- Artikeltyp und Name an der MS2 selbst wählbar, auch für Artikel mit mehreren Adressen.
- Gleisplan-Ordner: Meldet Android den Ordner vorübergehend als leer, bleibt der Plan stehen.
- Anleitung mit Bildern, Vorgabe von MM oder DCC durch die MS2 beschrieben.

**1.0.1** (10.12.2026)

- Artikelliste und Lokliste werden beim ersten Verbinden automatisch geladen.
- Darstellung der Dialoge auf Smartphones verbessert.
- Lokauswahl: Knopf „Bild …“ zum Zuordnen eines Lokbildes.

**1.0.0** (10.12.2026) – erste veröffentlichte Fassung.

## Lizenz

Quellcode unter [MIT](../../../../LICENSE.txt), Anleitung und README unter
[CC BY-SA 4.0](https://creativecommons.org/licenses/by-sa/4.0/legalcode.de), wie im
[Haupt-README](../../../../README.md) beschrieben. Märklin, Central Station, Mobile Station und
Connect 6021 sind Marken ihrer Inhaber; die App ist kein Produkt dieser Firmen.
