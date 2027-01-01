# 3. Vom Gleissignal zum CAN-Befehl

[Zurück zur Übersicht](README.md)

Ältere Digitalzentralen kennen keinen CAN-Bus. Das [mbc-89](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_89.pdf) liest deshalb ihr Gleissignal mit und übersetzt die Befehle im Motorola-Format (MM) in CAN-Nachrichten.

## Die Impulse

Das Motorola-Format beruht auf dem Codierbaustein MC145026. Er kennt je Stelle drei Werte: 0, 1 und offen. Eine solche Stelle heißt Trit und besteht aus zwei Bits. Ob ein Bit 0 oder 1 ist, bestimmt die Dauer des Impulses:

![Impulsformen der drei Trit-Werte](Bilder/img_trit_impulse.svg)

| | Schaltbefehl | Lokbefehl |
| --- | :---: | :---: |
| kurzer Impuls | 13 µs | 26 µs |
| langer Impuls | 91 µs | 182 µs |
| ein Bit | 104 µs | 208 µs |
| ein Befehl (18 Bit) | 1,87 ms | 3,74 ms |

Schaltbefehle werden doppelt so schnell gesendet wie Lokbefehle. Daran lassen sich beide unterscheiden.

## Der Schaltbefehl

![Aufbau eines Schaltbefehls](Bilder/img_schaltbefehl_aufbau.svg)

- **Trit 1 bis 4:** Adresse des Decoders, 1 bis 80
- **Trit 5:** bei Schaltbefehlen immer 0
- **Trit 6 bis 8:** Ausgang. Ein Trit wählt die Lage (rot oder grün), zwei Trits wählen einen von vier Artikeln.
- **Trit 9:** Strom ein oder aus

Jeder Befehl wird zweimal direkt hintereinander gesendet. Nur wenn beide gleich sind, gilt er.

## Auswertung im mbc-89

Jede Flanke des Gleissignals löst einen Interrupt aus. Ein Zähler misst dabei die Zeit seit der letzten Flanke.

![Ablauf der Auswertung](Bilder/img_gleissignal_ablauf.svg)

Impulse von DCC, mfx oder Lokbefehlen passen nicht in das Zeitraster und setzen die Auswertung zurück. Für Lokbefehle läuft eine zweite Auswertung mit den doppelten Zeiten.

Aus dem Befehl wird die CAN-Nachricht „Zubehör schalten“ (Befehl 0x0B):

```
Loc-ID   = 0x3000 + (Decoderadresse − 1) × 4 + Nummer des Artikels (0 … 3)
Stellung = 0 (rot) oder 1 (grün)
Strom    = 0 (aus) oder 1 (ein)
```

Beispiel: Decoder 5, zweiter Artikel, ergibt 0x3000 + 16 + 1 = 0x3011. Das ist die Weiche 18.

## Variante für eigene Projekte: serielle Schnittstelle

Schaltbefehle lassen sich auch ohne Zeitmessung lesen. Invertiert sieht jedes Bit wie ein Zeichen einer seriellen Schnittstelle aus:

![Auswertung mit einer seriellen Schnittstelle](Bilder/img_gleissignal_uart.svg)

- Empfangen wird für ein Bit „1“ der Wert 0, für ein Bit „0“ der Wert 63. Alles andere ist kein Schaltbefehl.
- Nach 18 gültigen Zeichen innerhalb von 1,87 ms ist ein Befehl vollständig.
- Die Firmware des mbc-89 nutzt die Zeitmessung, weil sie damit auch Lokbefehle lesen kann.

## Adressen bis 1024

Über das Gleis sind im Motorola-Format 80 Decoder mit je 4 Artikeln möglich, also 320. Auf dem CAN-Bus gilt diese Grenze nicht. Dort hat jeder Artikel eine eigene Loc-ID:

| Protokoll | Loc-ID | Adressen |
| --- | :---: | :---: |
| MM | 0x3000 … 0x33FF | 1 … 1024 |
| DCC | 0x3800 … 0x3BFF | 1 … 1024 |

- Die Decoder mbc-83, mbc-84, mbc-91 und mbc-92 lassen sich auf alle 1024 MM-Adressen einstellen, jeweils in Vierergruppen.
- CS2, CS3 und MS2 bieten in der Bedienung nur die MM-Adressen 1 bis 320 an.
- Die höheren Adressen erreicht das Keyboard mbc-81. Es belegt 16 Adressen und ist auf jeden der 64 Blöcke einstellbar.
- Auch das mbc-89 mit angeschlossenen Keyboards 6040 erreicht sie. Mit der Einstellung **Basis** deckt ein mbc-89 16 Keyboards ab:

| Basis | Keyboards | Adressen |
| :---: | :---: | :---: |
| 1 | 1 … 16 | 1 … 256 |
| 2 | 17 … 32 | 257 … 512 |
| 3 | 33 … 48 | 513 … 768 |
| 4 | 49 … 64 | 769 … 1024 |
