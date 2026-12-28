# mbcNEO – Anleitung

mbcNEO ist ein Bediengerät für Märklin-Anlagen am CAN-Bus auf einem Android-Tablet oder Smartphone: Loks fahren, Magnetartikel schalten, das Gleisbild der Zentrale bedienen und Fahrstraßen speichern. Gegenüber der Zentrale tritt die App als Connect6021 auf, gegenüber dem ParaCenter als MBCAN-Modul mit der Artikelnummer 8970.

## 1. Voraussetzungen

- Eine mbc80 mit ESP32 als WLAN-Bridge zum CAN-Bus.
- Als Zentrale eine CS3 oder CS3+ oder eine MS2 mit Gleisbox. Eine CS2 wird nicht unterstützt.
- Tablet oder Smartphone im selben WLAN wie die mbc80.
- Die App läuft im Querformat.
- Für das ParaCenter: Version 3.1.0.0 oder neuer.

## 2. Erster Start und Verbindung

1. App starten. Nach dem Startbild erscheint der Hauptbildschirm.
2. Rechts oben **⚙** tippen und bei **Bridge** die IP-Adresse der mbc80 und den Port (Standard 15731) eintragen.
3. **Verbinden** tippen. Beim ersten Mal fragt Android nach der Erlaubnis für Benachrichtigungen – bitte erlauben, die Verbindung läuft als Dienst mit sichtbarer Benachrichtigung.
4. Mit CS3: bei **CS3/CS3+** http oder https, die IP-Adresse der CS3 und den Port eintragen. Darüber holt die App Gleisbild, Artikelsymbole und Lokbilder.

![Einstellungen mit den Adressen von mbc80 und CS3](bilder/einstellungen.png)

Die Adressen werden gespeichert. Danach genügt der Schalter **Verbindung** in der Kopfzeile.

**Statusanzeige neben dem Schalter:**

- Grün „Verbunden“ – alles in Ordnung.
- Gelb blinkend „Verbinde mit …“ – Verbindungsaufbau läuft.
- Orange blinkend „Verbindung verloren – neuer Versuch …“ – die App versucht es alle 5 s erneut, bis die Verbindung wieder steht oder getrennt wird.
- Rot „Nicht erreichbar“ – falsche Adresse oder mbc80 aus.
- Grau „Getrennt“.

Ein Tipp auf die Statusanzeige öffnet die Einstellungen. Ohne Verbindung ist die Bedienung gesperrt und blass dargestellt. Befehle, die wegen eines Abbruchs nicht gesendet wurden, werden nicht nachgeholt, sondern unter Meldungen genannt.

Nach dem Verbinden sucht die App die Zentrale („Zentrale wird gesucht“). Die CS3 erkennt die App als Connect6021. Im ParaCenter kann sie wie ein MBCAN-Modul angemeldet werden und erscheint mit dem Namen „0x…“ (Seriennummer des Geräts).

## 3. Bildschirmaufbau

**Tablet:**

![Hauptbildschirm auf dem Tablet mit zwei Fahrpulten, Stellpult und Lokliste](bilder/uebersicht.png)

- **Kopfzeile:** STOP-Taste, die Reiter, Schalter Verbindung mit Status und **⚙** für die Einstellungen.
- **Links und rechts** je ein Fahrpult. Mit ◀ und ▶ lässt sich jedes Fahrpult schmal zusammenklappen.
- **In der Mitte** der gewählte Reiter: Gleisbild bzw. Gleisraster, Stellpult oder Fahrstraßen.
- **Reiter Lokpult:** füllt den ganzen Bildschirm mit den Fahrpulten aller aktiven Loks.
- **Fußzeile:** alle Loks der Lokliste. Ein Tipp legt die Lok auf das zuletzt benutzte Fahrpult.

**Smartphone:** Unten liegen die Reiter Fahrpult, Gleisbild, Stellpult, Fahrstraßen und Lokpult. Im Fahrpult wechselt Wischen nach links oder rechts zwischen den beiden Fahrpulten, die Punkte in der Kopfzeile zeigen, welches angezeigt wird.

![Fahrpult auf dem Smartphone](bilder/smartphone.png)

**STOP:** Die Taste links oben schaltet die ganze Anlage aus. Danach ist der Bildschirm rot umrahmt und die Taste heißt **GO** – ein Tipp schaltet die Anlage wieder ein. Solange die Anlage steht, sendet die App nur GO.

## 4. Fahrpult und Lokauswahl

**Lok wählen:** Im Fahrpult **⋯** tippen. Es erscheint die Lokliste der Zentrale mit Bild, Name, Adresse und Protokoll. Eine Lok antippen. **Fahrpult leeren** nimmt die Lok wieder heraus. mbcNEO legt keine Loks an und löscht keine – die Lokliste kommt immer von der Zentrale.

![Lokauswahl für ein Fahrpult](bilder/lokauswahl.png)

Welche Loks wählbar sind, hängt von der Zentrale und von der Einstellung Mapping ab:

| Zentrale und Einstellung | wählbare Loks |
|---|---|
| CS3, Mapping | nur die Loks, die die CS3 der Connect6021 zugeordnet hat |
| CS3, Mapping & Direkt | alle Loks der Lokliste |
| MS2 mit Gleisbox | alle Loks der Lokliste der MS2 |

Nicht wählbare Loks sind blass und tragen den Zusatz „nicht gemappt“.

**Mapping oder Mapping & Direkt** wird an der CS3 in den Einstellungen von mbcNEO oder im ParaCenter gewählt. Eine Umstellung an der CS3 wirkt sofort.

**Fahren:**

- **Fahrstufe (Tablet):** Den Balken neben den Funktionstasten ziehen oder antippen. MM-Loks fahren mit 15 Stufen, DCC- und mfx-Loks fein in km/h (wenn die Lok eine Höchstgeschwindigkeit hat) oder in Prozent.
- **Richtung (Tablet):** ◀ oder ▶ unter dem Balken.
- **Fahrstufe und Richtung (Smartphone):** Den Drehregler ziehen oder auf den Ring tippen. Ein Tipp in die Mitte wechselt die Richtung.
- **Funktionen:** Die Tasten zeigen das Symbol der Funktion, eine eingeschaltete Funktion ist gelb. Ein Tipp schaltet um. Tasten mit ⌁ wirken nur, solange sie gedrückt werden. Bei mehr Funktionen als Platz blättern die Punkte unter den Tasten weiter.

Fahrstufe, Richtung und Funktionen, die an anderen Geräten (CS3, MS2, andere Apps) für eine Lok eingestellt werden, übernimmt die App in ihre Anzeige.

**Lokbild:** In der Lokauswahl (**⋯**) öffnet **Bild …** unter jeder Lok die Bildauswahl; dasselbe geht mit langem Druck auf das Bild einer Lok im Fahrpult, im Lokpult oder in der Fußzeile. Ohne eigene Wahl zeigt die App das Bild von der CS3 oder ein passendes Bild aus dem Lokbilder-Ordner (Abschnitt 9). **Automatisch** stellt das wieder her.

## 5. Lokpult

Der Reiter **Lokpult** zeigt alle aktiven Loks nebeneinander, auf dem Tablet vier, auf dem Smartphone eine je Seite. Geblättert wird mit ◀ ▶ oder durch Wischen. Jedes Pult wird wie ein Fahrpult bedient.

![Lokpult mit vier Loks](bilder/lokpult.png)

## 6. Stellpult

Das Stellpult zeigt je Seite ein Keyboard mit 16 Adressen.

![Stellpult mit Namen und Typen aus einem Rocrail-Plan](bilder/stellpult.png)

- **Seiten:** ◀ ▶ blättern, **Adresse …** springt zum Keyboard mit einer bestimmten Adresse.
- **MM | DCC:** zeigt, ob die Adressen als Märklin-Motorola oder als DCC geschaltet werden. MM n und DCC n sind getrennte Artikel.
- **MM | DCC mit CS3:** Hier wählst du das Protokoll selbst. Es gibt 20 Seiten MM (1–320) und 128 Seiten DCC (1–2048).
- **MM | DCC mit MS2:** Die Einstellung der MS2 gibt das Protokoll für alle Magnetartikel vor, MM oder DCC. Die App zeigt es nur an, es gibt 20 Seiten (1–320). Siehe Abschnitt 10.
- **Kachel:** Symbol des Artikels in seiner aktuellen Stellung, darunter Adresse und Name. Typ und Name kommen aus der Artikelliste der Zentrale.
- **Schalten:** rote und grüne Taste. Dieselbe Taste schaltet immer dieselbe Richtung, die zuletzt geschaltete leuchtet.
- **Entkupplungsgleise:** eine Taste in der Farbe ihres Ausgangs, aktiv nur solange sie gedrückt wird.
- **Signale mit mehreren Signalbildern** belegen zwei Adressen: Die erste Kachel schaltet Hp0 und Hp1, die zweite Sh1 und Hp2.
- **Unbekannte Stellung** (nach dem Start, noch nichts empfangen): Symbol grau, keine Taste leuchtet.
- **Rückmeldung:** Ein umlaufender Rand zeigt, dass der Befehl unterwegs ist, bis die Zentrale ihn bestätigt. Auf Wunsch vibriert das Gerät (Abschnitt 9).

Mit CS3 sind Adressen ohne Artikel gesperrt. An der MS2 sind alle Adressen schaltbar. Namen, Typen und Symbole kommen dort aus dem gezeigten Gleisplan (Abschnitt 7), aber nur für Artikel mit dem gerade eingestellten Protokoll: Steht die MS2 auf DCC, erscheinen MM-Artikel nicht.

**Artikeltyp selbst wählen (nur mit MS2):** Eine Kachel lange drücken, den Typ antippen, einen Namen eingeben und **Speichern**.

![Auswahl des Artikeltyps](bilder/artikeltyp.png)

- Zur Auswahl stehen Weichen, Lichtsignale, Formsignale, Entkuppler, Licht und Sonstiges. Die Liste zeigt die Symbole der CS3, wenn sie schon einmal geladen wurden, sonst die eigenen der App.
- **Mehrere Adressen:** Dreiwegweichen, Doppelkreuzungsweichen mit zwei Antrieben und mehrbegriffige Signale belegen auch die folgenden Adressen. Der Dialog zeigt, welche Adresse bei welcher Stellung geschaltet wird. Der Decoder muss dazu passend eingestellt sein.
- **Gehört eine dieser Adressen schon zu einem anderen Artikel,** steht das vor dem Speichern in roter Schrift da.
- **Zurücksetzen** löscht die eigene Wahl.
- **Vorrang:** Ein CS3-Stand (.gbs) liefert Name und Typ selbst, diese Artikel sind nicht änderbar. Ein Rocrail-Plan (.xml) gibt nur Name und einfachen Typ vor, die eigene Wahl geht vor.
- Die Wahl gilt je Protokoll und Adresse. Sie bleibt auf dem Gerät gespeichert, auch wenn der Plan ausgetauscht wird.

Stellungen, die an der Zentrale, an einer MS2 oder in einer Fahrstraße geschaltet werden, erscheinen sofort.

## 7. Gleisbild und Gleisraster

Der Reiter zeigt den Gleisplan der Zentrale. **Gleisbild** ist der frei gezeichnete Plan der CS3, **Gleisraster** sind die Stellpulte der CS3. Hat die CS3 beides, schaltet **Gleisbild | Gleisraster** um. Mehrere Seiten stehen als Namen oben in der Zeile.

![Gleisraster aus einem Rocrail-Plan](bilder/gleisraster.png)

- **Ansicht:** mit zwei Fingern zoomen und verschieben, doppelt tippen passt den Plan wieder ein.
- **Schalten:** Weichen, Signale und andere Artikel mit zwei Stellungen schalten mit einem Tipp um.
- **Mehrere Stellungen:** Dreiwegweichen, Doppelkreuzungsweichen und mehrbegriffige Signale öffnen eine Auswahl mit allen Stellungen.
- **Entkupplungsgleise und Taster** wirken, solange sie gedrückt werden.
- **Lange drücken** zeigt Adresse und Protokoll eines Artikels.
- **Verweise** auf andere Seiten springen beim Antippen dorthin.
- **Belegtmelder** (s88) zeigen die Belegung an.

![Auswahl der Stellung bei einem Signal mit drei Signalbildern](bilder/stellung.png)

Ändert sich das Gleisbild an der CS3, lädt die App es von selbst neu.

**Ohne CS3 im Netz (MS2 oder CS3 nicht erreichbar):** Die App zeigt einen Stand aus dem Gleisplan-Ordner (Abschnitt 9). **Stand: … ▾** öffnet die Liste der Dateien. Ohne eigene Wahl wird der neueste Stand gezeigt. Neben den Ständen der CS3 (.gbs) kann der Ordner auch Gleispläne aus Rocrail enthalten (.xml). Fehlt dort bei einem Artikel die zweite Adresse oder stimmt der Typ nicht, wähle ihn im Stellpult (Abschnitt 6), er gilt dann auch im Gleisraster.

![Auswahl des Stands im Gleisplan-Ordner](bilder/stand.png)

Ist ein Gleisplan-Ordner gewählt, legt die App jedes geänderte Gleisbild der CS3 selbst dort ab, als neue Datei mit Datum und Uhrzeit. Ältere Stände werden nie überschrieben.

## 8. Fahrstraßen

Die Fahrstraßen sind in vier Gruppen mit je 24 Fahrstraßen (A1–C8) und bis zu 20 Schritten je Fahrstraße gespeichert. Sie liegen in mbcNEO, nicht in der Zentrale.

![Fahrstraßen einer Gruppe, A1 ist gestellt](bilder/fahrstrassen.png)

**Kacheln:** Ein Tipp stellt die Fahrstraße. Gestellte Fahrstraßen sind grün umrahmt und tragen ✓. Lange drücken oder **ⓘ** zeigt den Inhalt. Dort kann die Fahrstraße benannt, aufgelöst, erweitert oder gelöscht werden.

### 8.1 Fahrstraße aufnehmen

1. **● Aufnehmen** tippen und die Fahrstraße antippen.
2. Am Stellpult unten (oder, mit CS3, im Gleisbild) die Artikel in der gewünschten Reihenfolge schalten. Schaltbefehle von der Zentrale, einer MS2 oder einem anderen Gerät werden ebenfalls aufgenommen.
3. **■ Ende** tippen.

![Aufnahme einer Fahrstraße](bilder/aufnahme.png)

- **Schaltdauer verlängern:** Dieselbe Taste mehrmals tippen – jeder weitere Druck verlängert den Impuls um etwa 0,3 s. Das geht nur am Stellpult oder im Gleisbild der App.
- **Richtung falsch:** die andere Taste desselben Artikels tippen, der neue Befehl ersetzt den alten.
- **Letzten Schritt entfernen** löscht den jeweils letzten Schritt.
- **Folgefahrstraße:** Während der Aufnahme unter „Folgefahrstraße“ eine andere Fahrstraße derselben Gruppe tippen. Sie wird als Schritt gespeichert und beim Stellen mitgestellt – so lassen sich auch mehr als 20 Befehle verketten.
- **Erweitern:** Lange drücken oder ⓘ, dann **Erweitern**. Neue Schritte werden hinten angehängt.

### 8.2 Kreuzende Fahrstraßen und Verriegelung

Schaltet eine Fahrstraße einen Artikel in die andere Richtung als eine gestellte Fahrstraße, erlischt die gestellte. Dasselbe gilt, wenn der Artikel von Hand oder an einem anderen Gerät umgeschaltet wird.

Mit **Verriegelung** wird eine kreuzende Fahrstraße derselben Gruppe nicht gestellt. Beide Fahrstraßen blinken orange, nichts wird geschaltet. Ein zweiter Tipp auf die blinkende Fahrstraße stellt sie trotzdem.

**Auflösen** (unter ⓘ) gibt eine gestellte Fahrstraße frei, ihr Inhalt bleibt erhalten.

### 8.3 Automatik mit s88-Rückmeldern

Mit **Automatik (extern)** stellen Rückmeldekontakte die Fahrstraßen.

- **Anschluss:** Je Gruppe drei s88-Module, eines je Reihe A, B und C. Auf „s88 Reihe A“ tippen und die Moduladresse für Reihe A eintragen, B und C liegen auf den beiden folgenden Modulen.
- **Anforderung:** Kontakte 1–8 eines Moduls fordern die Fahrstraßen 1–8 seiner Reihe an.
- **Freigabe:** Kontakte 9–16 sind die Freigabe-Eingänge dieser Fahrstraßen.
- **Ohne Verriegelung** stellt jeder belegte Anforderungskontakt seine Fahrstraße sofort.
- **Mit Verriegelung** wartet eine kreuzende Anforderung (🕓), bis der Weg frei ist. Ein belegter Freigabe-Eingang gibt seine Fahrstraße frei. Solange er belegt ist (🔒), wird sie weder gestellt noch angefordert.

Bei Anlagenstopp werden neue Anforderungen nicht gestellt.

### 8.4 Gruppe leeren

**Gruppe leeren …** löscht nach einer Rückfrage alle Fahrstraßen der gewählten Gruppe.

Fahrstraßen, gestellte Fahrstraßen und die Betriebsart bleiben nach einem Neustart erhalten. Wartende Automatik-Anforderungen verfallen, beim Start wird nichts geschaltet.

## 9. Einstellungen und Service

**⚙** öffnet die Einstellungen:

- **Bridge:** IP-Adresse und Port der mbc80, **Verbinden** und **Trennen**.
- **CS3/CS3+:** http oder https, IP-Adresse und Port der CS3.
- **Gleisplan-Ordner:** Ordner auf dem Gerät für die Gleispläne (Abschnitt 7). Die Zahl nennt die gefundenen Gleispläne.
- **Lokbilder-Ordner:** eigener Ordner mit Lokbildern als PNG, benannt wie das Lokbild der Zentrale oder wie die Lok. Die App bringt keine Bilder mit.
- **Status:** Verbindung, GUiD, ParaCenter-Anmeldung, erkannte Zentrale, Anlagenzustand und Zahl der empfangenen CAN-Nachrichten.
- **Meldungen:** Verbindungsereignisse und Fehler dieser Sitzung mit Uhrzeit. Die Zahl nennt ungelesene Meldungen.
- **Systemarray:** die Werte, die ParaCenter und CS3 in die App schreiben, nur zur Kontrolle.
- **Daten neu laden:** holt Gleisbild, Artikel und Lokliste neu von der Zentrale.
- **Darstellung:** System, Hell oder Dunkel.
- **Vibration:** an oder aus.
- **Anleitung:** diese Seite.

**Konfiguration an CS3 und ParaCenter:** Einstellbar sind nur die Softwareversion und Mapping / Mapping & Direkt. Als Messwerte meldet die App die Akkuspannung und die Akkutemperatur des Geräts. „Netzteil gesteckt“ zeigt, ob das Gerät gerade lädt. Die CS3 übernimmt eine geänderte Skala der Messwerte erst nach ihrem Neustart.

Solange die App verbunden ist, hält sie das Gerät auch bei ausgeschaltetem Display wach. Das kostet etwas Akku, nach **Trennen** ist das wieder aus.

## 10. Betrieb ohne CS3

An einer MS2 mit Gleisbox arbeitet mbcNEO ohne CS3:

- Die Lokliste kommt von der Master-MS2, alle Loks sind wählbar.
- Das Stellpult schaltet die Adressen 1–320, alle Adressen sind schaltbar. Typ und Name lassen sich selbst wählen (Abschnitt 6).
- **MM oder DCC** für Magnetartikel wird an der MS2 eingestellt und gilt dort für alle Artikel. Die App kann diese Einstellung nicht abfragen, sie erkennt sie an den Schaltbefehlen der MS2: Nach dem Umstellen einmal einen Artikel **an der MS2** schalten, dann wechselt das Stellpult mit. Bis zum ersten Schaltbefehl gilt MM, danach das zuletzt erkannte Protokoll, auch nach einem Neustart der App.
- Im Gleisbild und Gleisraster gilt das Protokoll, das für den Artikel in der Plandatei steht.
- Das Gleisbild kommt aus dem Gleisplan-Ordner (Abschnitt 7).
- Fahrstraßen und Automatik arbeiten wie mit CS3.
- Die MS2 ordnet keine Loks zu, nur „Mapping & Direkt“ ist sinnvoll. Nach dem Umstellen im ParaCenter alle Geräte (mbc80, Gleisbox, MS2, App) kalt neu starten.

## 11. Mehrere Geräte

Mehrere Tablets oder Smartphones können gleichzeitig an derselben mbc80 arbeiten. Jedes Gerät ist ein eigenes Connect6021-Modul mit eigener Seriennummer und eigener Lok-Zuordnung in der CS3.

## 12. Hilfe bei Problemen

- **„Nicht erreichbar“:** IP-Adresse und Port unter ⚙ prüfen. Ist die mbc80 eingeschaltet und im selben WLAN?
- **„Zentrale wird gesucht“ bleibt stehen:** Ist die CS3 oder die MS2 mit Gleisbox eingeschaltet und am Bus?
- **Lokliste leer:** unter ⚙ **Daten neu laden** tippen.
- **Lok nicht wählbar („nicht gemappt“):** Lok in der CS3 der Connect6021 zuordnen oder auf Mapping & Direkt umstellen.
- **Kein Gleisbild:** Adresse der CS3 unter ⚙ prüfen. Ohne CS3 einen Gleisplan-Ordner wählen und einen Stand auswählen.
- **Memory-Automatik reagiert nicht:** Automatik eingeschaltet? s88-Moduladresse Reihe A eingetragen? Anlage auf GO?
- **Fehler und Abbrüche:** unter ⚙ die Meldungen ansehen.
