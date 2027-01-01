# Grundlagen

Wie funktioniert MBCAN im Inneren? Diese Seiten erklären die Technik hinter den Modulen. Wie die Module angeschlossen werden, zeigen die [Anschlusskonzepte](../Anschlusskonzepte/README.md).

| Thema | Inhalt |
| --- | --- |
| [1. Stecker, Abschluss und Versorgung](01_Stecker_und_Bus.md) | Pinbelegung der Buchsen IN und OUT, automatischer Busabschluss, Versorgung über das Buskabel |
| [2. Mehr als 100 Module](02_Mehrere_mbc-80.md) | Mehrere mbc-80 an einer Zentrale, LinkS88-Kennung, Anzahl der Rückmeldekontakte |
| [3. Vom Gleissignal zum CAN-Befehl](03_Gleissignal_und_Adressen.md) | Aufbau des MM-Schaltbefehls, Auswertung im mbc-89, Adressen bis 1024 |
| [4. MBCAN mit Rocrail verbinden](04_Rocrail.md) | Zentrale einrichten, Signale und Weichen zuordnen |
| [5. Firmwareupdate über CAN](05_Firmwareupdate.md) | Zwischenspeicher, Ablauf im Bootloader, Anzeige der Status-LED |

## Zum Nachschlagen

MBCAN ergänzt das CAN-Protokoll von Märklin um eigene Befehle, mit denen die Module verwaltet und eingestellt werden.

- [CAN-Befehlssatz MBCAN](../Generation_4/Dokumente/CAN_Befehlssatz_MBCAN.md): alle Befehle, Stand Generation 4

Märklin, CS2, CS3, MS2, LinkS88, mfx, ESU und Rocrail sind Marken oder Produktnamen der jeweiligen Inhaber.
