# 4. MBCAN mit Rocrail verbinden

[Zurück zur Übersicht](README.md)

[Rocrail](https://wiki.rocrail.net) ist eine Steuerungssoftware für Modellbahnen. Über die Schnittstelle **MBUS** spricht sie das CAN-Protokoll von Märklin und damit auch das mbc-80.

**Voraussetzungen**

- Das mbc-80 ist im WLAN angemeldet, siehe [Bedienungsanleitung mbc-80](../Generation_4/Dokumente/mbc_beobachten_bd_mbc_80.pdf).
- PC und mbc-80 sind im selben Netzwerk.

Je nach Version von Rocrail können die Fenster etwas anders aussehen.

## Zentrale einrichten

1. Die **Rocrail-Eigenschaften** öffnen und die Registerkarte **Zentrale** wählen.
2. Unter **Neu** den Eintrag **mbus** wählen und hinzufügen. Die vorhandene Zentrale **virtual** löschen.
3. Die neue Zentrale auswählen und **Eigenschaften** öffnen.
4. Auf der Registerkarte **Schnittstelle** eintragen:

| Feld | Wert |
| --- | --- |
| Schnittstellenkennung | mbc-80 |
| Typ | TCP |
| Hostname | IP-Adresse des eigenen mbc-80 |
| Port | 15731 |
| Protokoll | DCC, MFX und MM2 |

![Schnittstelle in Rocrail](Bilder/img_rocrail_schnittstelle.png)

5. Auf der Registerkarte **Optionen** nur **Automatische Schaltverzögerung** einschalten. Ohne **Master** ordnet sich Rocrail der Zentrale unter.

![Optionen der Schnittstelle in Rocrail](Bilder/img_rocrail_optionen.png)

## Stellungen in beide Richtungen anzeigen

Damit Rocrail auch Signale nachführt, die an der Zentrale gestellt werden, auf der Registerkarte **Automatik** der Rocrail-Eigenschaften einschalten:

- Bereich **Ereignis**: **Signal-Ereignisse**
- Bereich **Signal**: **Signal-Ereignisse verarbeiten**

Weichen brauchen keine weitere Einstellung.

## Signale und Weichen zuordnen

Auf der Registerkarte **Schnittstelle** des Artikels bleibt **Adresse** auf 0. In **Port** steht die Nummer, unter der der Artikel auch an der Zentrale geschaltet wird. Ein zweibegriffiges Signal bekommt für ROT und GRÜN denselben Port, einmal mit dem Ausgang rot und einmal mit dem Ausgang grün.

**Signal mit der Nummer 5**

![Signal in Rocrail](Bilder/img_rocrail_signal.png)

**Weiche mit der Nummer 1**

![Weiche in Rocrail](Bilder/img_rocrail_weiche.png)
