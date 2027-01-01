//*************************************************************************************************
//* mbc-80 WLAN-Bruecke - ESP8266 (ESP-01)                                                        *
//*************************************************************************************************
//* Externes WLAN-Modul fuer den mbc-80 (ATmega644P, RP Pi Pico, RP2040 Zero). Gegenstelle im     *
//* mbc-80 ist MbcWlanBridge (MBCANLib): je CAN-Nachricht ein Rahmen aus 26 ASCII-Hex-Zeichen     *
//* (13 Byte, zuerst High-, dann Low-Nibble) plus \r\n ueber die UART mit 125000 Baud (8N1). Ins  *
//* WLAN gehen die 13 Rohbytes je Nachricht per TCP auf Port 15731.                               *
//*                                                                                               *
//* Funktionsumfang wie MbcWifiBridge des mbc-80 ESP32-C3:                                        *
//* - Bis zu MBC_WIFI_MAX_CLIENTS (3) TCP-Clients gleichzeitig (z. B. Parametriercenter und       *
//*   weitere Tools). Jede Nachricht vom mbc-80 geht an alle Clients; die Nachricht eines Clients *
//*   geht an den mbc-80 und zusaetzlich an die uebrigen Clients. Ist die Zahl erreicht, ersetzt  *
//*   ein neuer Client den am laengsten verbundenen.                                              *
//* - Nicht blockierendes Senden ueber einen Sendepuffer je Client (MBC_WIFI_TX_BUFFER). Nimmt    *
//*   ein Client laenger als 2 s keine Daten an (z. B. Smartphone mit ausgeschaltetem Display),   *
//*   wird er getrennt, statt die UART aufzuhalten. Ist sein Puffer voll, werden Nachrichten fuer *
//*   diesen Client verworfen.                                                                    *
//* - Setup-Webportal unter "/" in beiden Betriebsarten. Ohne hinterlegte Zugangsdaten, oder wenn *
//*   die Verbindung zum gespeicherten Netz nach 30 s nicht steht, spannt das Modul den           *
//*   Access-Point "MBCAN Setup Portal" (Passwort "1234567890") auf; unter http://192.168.4.1/    *
//*   werden SSID, Passwort, feste IP, Gateway und DNS eingetragen (Subnetz 255.255.255.0). Im    *
//*   Access-Point-Betrieb laeuft kein TCP-Server.                                                *
//* - WLAN-Modem-Sleep aus (sonst verzoegern sich eingehende Frames bis zum naechsten Beacon).    *
//*                                                                                               *
//* Die Zugangsdaten liegen wie bei FW 1.05 im EEPROM (gleiches Layout), vorhandene Einstellungen *
//* bleiben bei einem Update erhalten. Der Platzhalter "MBCAN universal" der Erstinstallation von *
//* FW 1.05 gilt als "keine Zugangsdaten".                                                        *
//*                                                                                               *
//* Die UART ist vollstaendig durch die Bruecke belegt - es gibt deshalb keine Diagnoseausgaben   *
//* auf Serial (anders als beim ESP32-C3). Verbindungs-LED an GPIO2, LOW-aktiv: an, solange       *
//* mindestens ein TCP-Client verbunden ist.                                                      *
//*                                                                                               *
//* Die UART-Geschwindigkeit (125000 Baud, rund 2,2 ms je Rahmen) begrenzt den Durchsatz. Ein     *
//* CS3-Datenstrom (rund 1,7 ms je Rahmen) wird im mbc-80 zwischengespeichert (RP2040), nicht     *
//* hier.                                                                                         *
//*                                                                                               *
//* Board: "Generic ESP8266 Module" (esp8266-Boardpaket ab 3.0.0, wegen WiFiServer::accept()).    *
//*************************************************************************************************
//* Datei: mbc_80_esp8266_1_06.ino                                                                *
//*************************************************************************************************
//* MBCAN (c) 2007-2026 by Dr.-Ing. Thomas Wiesner                                                *
//*************************************************************************************************
//* Aenderungen:                                                                                  *
//* V1.0.0 - Basisversion                                                                         *
//* V1.0.1 - StaticIP ergaenzt                                                                    *
//* V1.0.5 - 28.07.2024 - WLAN-IP per Webserver konfigurierbar                                    *
//* V1.0.6 - 23.12.2026 - Funktionsumfang wie MbcWifiBridge (ESP32-C3): bis zu 3 TCP-Clients,     *
//*                       nicht blockierendes Senden mit Sendepuffer je Client, saeumige Clients  *
//*                       nach 2 s getrennt, Webportal auch bei bestehender TCP-Verbindung,       *
//*                       Modem-Sleep aus, Debugausgabe auf der Bruecken-UART entfernt,           *
//*                       Zugangsdaten als reine Bytes aus dem EEPROM (Absturz durch roh gelesene *
//*                       IPAddress-Objekte behoben)                                              *
//*************************************************************************************************
//* Quellen:                                                                                      *
//* https://techtutorialsx.com                                                                    *
//* https://arduino.cc                                                                            *
//*************************************************************************************************

//###### Start Quellcode mbc_80_esp8266_1_06.ino ##################################################

#include <ESP8266WiFi.h>
#include <ESP8266WebServer.h>
#include <EEPROM.h>

//------ Start Konstanten -------------------------------------------------------------------------

    // Maximale Anzahl gleichzeitiger TCP-Clients

    #define MBC_WIFI_MAX_CLIENTS   3

    // Sendepuffer je TCP-Client in Byte (ESP-01: 3 x 4 KByte, damit genug Heap fuer WLAN-Stack,
    // TCP-Verbindungen und Webportal bleibt; 4 KByte = rund 0,7 s UART-Datenstrom)

    #define MBC_WIFI_TX_BUFFER     4096

    // Laenge einer CAN-Nachricht (Rohbytes im TCP-Strom) und eines UART-Rahmens
    // (26 ASCII-Hex-Zeichen + \r\n)

    #define MSG_LEN                13
    #define FRAME_LEN              (2 * MSG_LEN + 2)

    // Anzeige fuer bestehende TCP-Verbindung ueber GPIO2 (LOW-aktiv)

    #define LED                    2

    // Kommunikationsport, ggf. durch Firewall freizugeben

    #define PORT                   15731

    static const char *AP_SSID     = "MBCAN Setup Portal";
    static const char *AP_PASSWORD = "1234567890";
    static const char *SSID_UNSET  = "MBCAN universal";

    // Wartezeit auf die Verbindung zum gespeicherten Netz, bevor auf den Setup-Access-Point
    // zurueckgefallen wird

    static const unsigned long CONNECT_TIMEOUT_MS = 30000;

    // Ein Client, dessen Sendepuffer so lange ununterbrochen voll ist, wird getrennt

    static const unsigned long CLIENT_STALL_MS = 2000;

//------ Ende Konstanten --------------------------------------------------------------------------

//------ Start Webseiten --------------------------------------------------------------------------

// Webpage fuer die Eingabe der neuen WLAN/IP-Einstellungen

const char* wifisetup_1 = R"=====(
<!doctype html>
<html lang='de'>
  <head>
    <meta charset='utf-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <title>
      Wifi Setup
    </title>
    <style>
      *,::after,::before{box-sizing:border-box;}
	    body{margin:0;font-family:'Segoe UI',Roboto,'Helvetica Neue',Arial,'Noto Sans','Liberation Sans';font-size:1rem;font-weight:400;line-height:1.5;color:#212529;background-color:#f5f5f5;}
	    .form-control{display:block;width:100%;height:calc(1.5em + .75rem + 2px);border:1px solid #ced4da;}
	    button{cursor: pointer;border:1px solid transparent;color:#fff;background-color:#007bff;border-color:#007bff;padding:.5rem 1rem;font-size:1.25rem;line-height:1.5;border-radius:.3rem;width:100%}
	    .form-signin{width:100%;max-width:400px;padding:15px;margin:auto;}
	    h1{text-align: center}
	    input:invalid { background: hsl(5,30%,80%) }
    </style>
  </head>
  <body>
   <main class='form-signin'>
      <form action='/' method='post'>
	      <h1 class=''>
          Wifi-Setup zum MBCAN mbc-80
        </h1>
        <div class='form-floating'>
          <br/>
          <label>
            SSID aktuell
          </label>
          <br/>
          <i>
)=====";

const char* wifisetup_2 = R"=====(
          </i>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            IPv4 aktuell
          </label>
          <br/>
          <i>
)=====";

const char* wifisetup_3 = R"=====(
          </i>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            SSID neu
          </label>
          <br/>
          <input type='text' class='form-control' name='ssid' maxlength='29' required>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            Passwort neu
          </label>
          <br/>
          <input type='password' class='form-control' name='password' maxlength='29' required>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            IPv4 neu
          </label>
          <br/>
          <input type="text" class='form-control' name='ipv4' pattern="((^|\.)((25[0-5])|(2[0-4]\d)|(1\d\d)|([1-9]?\d))){4}$" required>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            Gateway neu
          </label>
          <br/>
          <input type="text" class='form-control' name='gwv4' pattern="((^|\.)((25[0-5])|(2[0-4]\d)|(1\d\d)|([1-9]?\d))){4}$" required>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            DNS neu
          </label>
          <br/>
          <input type="text" class='form-control' name='dnsv4' pattern="((^|\.)((25[0-5])|(2[0-4]\d)|(1\d\d)|([1-9]?\d))){4}$" required>
        </div>
	      <div class='form-floating'>
          <br/>
          <p style='text-align: center'>
            Subnet wird automatisch gesetzt auf:
            <br/>
            <i>
              255.255.255.0
            </i>
          </p>
          <br/>
        </div>
        <br/>
        <button type='submit'>
          Sichern
        </button>
        <p style='text-align: center'>
	  <i>
	  Weitere Informationen unter
	  </i>
          <a href='https://github.com/TommyGermanyRetro/MBCAN' style='color: #32C5FF'>
            github.com/TommyGermanyRetro/MBCAN
          </a>
        </p>
      </form>
    </main>
  </body>
</html>
)=====";

// Webpage fuer die Bestaetigung der neuen WLAN/IP-Einstellungen

const char* wifiok_1 = R"=====(
<!doctype html>
<html lang='de'>
  <head>
    <meta charset='utf-8'>
    <meta name='viewport' content='width=device-width, initial-scale=1'>
    <title>
      Wifi Setup
    </title>
    <style>
      *,::after,::before{box-sizing:border-box;}
      body{margin:0;font-family:'Segoe UI',Roboto,'Helvetica Neue',Arial,'Noto Sans','Liberation Sans';font-size:1rem;font-weight:400;line-height:1.5;color:#212529;background-color:#f5f5f5;}
      .form-control{display:block;width:100%;height:calc(1.5em + .75rem + 2px);border:1px solid #ced4da;}
      button{border:1px solid transparent;color:#fff;background-color:#007bff;border-color:#007bff;padding:.5rem 1rem;font-size:1.25rem;line-height:1.5;border-radius:.3rem;width:100%}
      .form-signin{width:100%;max-width:400px;padding:15px;margin:auto;}
      h1,p{text-align: center}
    </style>
    </head>
  <body>
    <main class='form-signin'>
      <h1>
       Wifi-Setup zum MBCAN mbc-80
      </h1>
      <div class='form-floating'>
        <br/>
        <label>
          SSID aktuell
        </label>
        <br/>
        <i>
)=====";

const char* wifiok_2 = R"=====(
        </i>
        </div>
        <div class='form-floating'>
          <br/>
          <label>
            IPv4 aktuell
          </label>
          <br/>
          <i>
)=====";

const char* wifiok_3 = R"=====(
          </i>
        </div>
      <br/>
      <p>
        Ihre Einstellungen wurden erfolgreich gespeichert.
        <br/>
        <br/>
        Die Kommunikation mit dem mbc-80 wird neu gestartet.
        <br/>
        <br/>
        Sie können dieses Fenster jetzt schließen!
      </p>
    </main>
  </body>
</html>
)=====";

//------ Ende Webseiten ---------------------------------------------------------------------------

//------ Start globale Variablen ------------------------------------------------------------------

    // WLAN-Zugangsdaten im EEPROM, Layout wie FW 1.05. Dort standen hier IPAddress-Objekte (je
    // 4 Byte Zeiger auf die Funktionstabelle + 4 Byte Adresse). Ein Objekt mit Funktionstabelle
    // darf nicht roh aus dem EEPROM gelesen werden (Absturz beim naechsten virtuellen Aufruf),
    // daher hier nur reine Bytes: die Zeigerplaetze sind ungenutzte Fuellfelder, die Adressen
    // werden erst bei Bedarf in IPAddress umgewandelt.

    struct settings
    {
        char     ssid[30];
        char     password[30];
        uint32_t ipPad;
        uint32_t ip;
        uint32_t dnsPad;
        uint32_t dns;
        uint32_t gatewayPad;
        uint32_t gateway;
        uint32_t subnetPad;
        uint32_t subnet;
    } user_wifi = {};

    static_assert(sizeof(struct settings) == 92, "EEPROM-Layout muss FW 1.05 entsprechen");

    // Ein TCP-Client mit Empfangsrahmen und Sendepuffer (Ringpuffer)

    struct ClientSlot
    {
        WiFiClient    client;
        bool          wasConnected;
        uint8_t       rxFrame[MSG_LEN];
        uint8_t       rxIndex;
        unsigned long connectedAt;
        unsigned long stalledSince;
        uint8_t       txBuf[MBC_WIFI_TX_BUFFER];
        size_t        txHead;
        size_t        txLen;
    };

    ClientSlot slots[MBC_WIFI_MAX_CLIENTS];

    // true: mit dem gespeicherten Netz verbunden, TCP-Server aktiv; false: Setup-Access-Point

    bool WifiIsClient = false;

    ESP8266WebServer WEBserver(80);
    WiFiServer       TCPserver(PORT);

    // UART-Empfangsrahmen vom mbc-80

    uint8_t uart[FRAME_LEN];
    uint8_t byte_uart = 0;

//------ Ende globale Variablen -------------------------------------------------------------------

//*************************************************************************************************
//* Standard-Setup-Routine                                                                        *
//*************************************************************************************************

void setup()
{
    // Verbindungsanzeige aus (LOW-aktiv)

    pinMode(LED, OUTPUT);
    digitalWrite(LED, HIGH);

    // UART zum mbc-80: 125000 Baud, 8N1; grosser Empfangspuffer, damit waehrend eines
    // WLAN-Schreibvorgangs keine Rahmen verloren gehen

    Serial.setRxBufferSize(2048);
    Serial.begin(125000);

    // Zeitverzoegerung, um den internen Prozessen den Start zu ermoeglichen

    delay(1000);

    // WLAN/IP-Einstellungen aus dem EEPROM lesen

    EEPROM.begin(sizeof(struct settings));
    EEPROM.get(0, user_wifi);

    user_wifi.ssid[sizeof(user_wifi.ssid) - 1]         = '\0';
    user_wifi.password[sizeof(user_wifi.password) - 1] = '\0';

    bool hasCredentials = ((uint8_t) user_wifi.ssid[0] != 0xff) && (user_wifi.ssid[0] != '\0')
                          && (strcmp(user_wifi.ssid, SSID_UNSET) != 0);

    if (!hasCredentials)
    {
        user_wifi = {};
    }

    // Zugangsdaten nicht bei jedem WiFi.begin() erneut ins SDK-Flash schreiben

    WiFi.persistent(false);

    WifiIsClient = false;

    if (hasCredentials)
    {
        // Anmeldung am gespeicherten Router, feste IP nur wenn hinterlegt

        WiFi.mode(WIFI_STA);

        // Modem-Sleep verzoegert eingehende Frames bis zum naechsten Beacon (~100 ms)

        WiFi.setSleepMode(WIFI_NONE_SLEEP);

        if (user_wifi.ip != 0)
        {
            WiFi.config(IPAddress(user_wifi.ip), IPAddress(user_wifi.gateway), IPAddress(255, 255, 255, 0),
                        IPAddress(user_wifi.dns));
        }

        WiFi.begin(user_wifi.ssid, user_wifi.password);

        unsigned long start = millis();

        while ((WiFi.status() != WL_CONNECTED) && ((unsigned long) (millis() - start) < CONNECT_TIMEOUT_MS))
        {
            delay(20);
        }

        WifiIsClient = (WiFi.status() == WL_CONNECTED);
    }

    // Ohne (funktionierende) Zugangsdaten: Setup-Access-Point fuer die Neuparametrierung

    if (WifiIsClient)
    {
        TCPserver.begin();
    }
    else
    {
        WiFi.mode(WIFI_AP);
        WiFi.softAP(AP_SSID, AP_PASSWORD);
    }

    // Webportal in beiden Betriebsarten

    WEBserver.on("/", handlePortal);
    WEBserver.begin();

} // SETUP-Ende

//*************************************************************************************************
//* Standard-Main-Loop-Routine                                                                    *
//*************************************************************************************************

void loop()
{
    WEBserver.handleClient();

    if (!WifiIsClient) return;

    acceptClients();
    readUart();
    readClients();
    flushClients();
    updateLed();

} // LOOP-Ende

//*************************************************************************************************
//* Wartende TCP-Verbindungen annehmen: freien Slot nutzen, sonst den am laengsten verbundenen    *
//* Client ersetzen                                                                               *
//*************************************************************************************************

void acceptClients()
{
    while (TCPserver.hasClient())
    {
        WiFiClient incoming = TCPserver.accept();

        if (!incoming) break;

        int8_t target = -1;

        for (int8_t i = 0; i < MBC_WIFI_MAX_CLIENTS; i++)
        {
            if (!slots[i].client.connected()) { target = i; break; }
        }

        if (target < 0)
        {
            target = 0;

            for (int8_t i = 1; i < MBC_WIFI_MAX_CLIENTS; i++)
            {
                if ((long) (slots[target].connectedAt - slots[i].connectedAt) < 0) continue;
                target = i;
            }

            slots[target].client.stop();
        }

        slots[target].client       = incoming;
        slots[target].rxIndex      = 0;
        slots[target].connectedAt  = millis();
        slots[target].stalledSince = 0;
        slots[target].txHead       = 0;
        slots[target].txLen        = 0;
    }
}

//*************************************************************************************************
//* UART-Rahmen vom mbc-80 einlesen; jeder vollstaendige Rahmen (26 Hex-Zeichen + \r\n) wird als  *
//* 13-Byte-Nachricht an alle Clients gegeben                                                     *
//*************************************************************************************************

void readUart()
{
    uint8_t msg[MSG_LEN];

    while (Serial.available() > 0)
    {
        uint8_t incoming = (uint8_t) Serial.read();

        uart[byte_uart] = incoming;
        byte_uart++;

        if (incoming == '\n')
        {
            bool complete = (byte_uart == FRAME_LEN);

            byte_uart = 0;

            if (!complete) continue;   // unvollstaendiger/fehlerhafter Rahmen verworfen

            for (uint8_t index = 0; index < MSG_LEN; index++)
            {
                msg[index] = (uint8_t) ((ascii2hex(uart[2 * index]) << 4) + ascii2hex(uart[2 * index + 1]));
            }

            sendToAll(msg, -1);
        }
        else if (byte_uart >= FRAME_LEN)
        {
            byte_uart = 0;   // Rahmen ohne LineFeed verworfen
        }
    }
}

//*************************************************************************************************
//* Eingehende Bytes aller Clients lesen; jede vollstaendige 13-Byte-Nachricht geht als           *
//* UART-Rahmen an den mbc-80 und an die uebrigen Clients                                         *
//*************************************************************************************************

void readClients()
{
    for (int8_t i = 0; i < MBC_WIFI_MAX_CLIENTS; i++)
    {
        ClientSlot &s = slots[i];

        if (!s.client.connected()) continue;

        while (s.client.available() > 0)
        {
            s.rxFrame[s.rxIndex] = (uint8_t) s.client.read();
            s.rxIndex++;

            if (s.rxIndex == MSG_LEN)
            {
                s.rxIndex = 0;
                sendUart(s.rxFrame);
                sendToAll(s.rxFrame, i);
            }
        }
    }
}

//*************************************************************************************************
//* Nachricht als ASCII-Hex-Rahmen an den mbc-80 senden                                           *
//*************************************************************************************************
//* msg: 13 Byte                                                                                  *
//*************************************************************************************************

void sendUart(const uint8_t msg[MSG_LEN])
{
    uint8_t frame[FRAME_LEN];

    for (uint8_t index = 0; index < MSG_LEN; index++)
    {
        frame[2 * index]     = mbc_hex2ascii((msg[index] & 0xf0) >> 4);
        frame[2 * index + 1] = mbc_hex2ascii(msg[index] & 0x0f);
    }

    frame[FRAME_LEN - 2] = '\r';
    frame[FRAME_LEN - 1] = '\n';

    Serial.write(frame, FRAME_LEN);
}

//*************************************************************************************************
//* Nachricht hinten an den Sendepuffer aller verbundenen Clients ausser einem haengen; ins WLAN  *
//* schreibt flushClients(). Ist ein Puffer voll, wird die Nachricht fuer diesen Client verworfen *
//*************************************************************************************************
//* msg:        13 Byte                                                                           *
//* exceptSlot: Slot, der uebersprungen wird (Absender); -1: keiner                               *
//*************************************************************************************************

void sendToAll(const uint8_t msg[MSG_LEN], int8_t exceptSlot)
{
    for (int8_t i = 0; i < MBC_WIFI_MAX_CLIENTS; i++)
    {
        ClientSlot &s = slots[i];

        if ((i == exceptSlot) || !s.client.connected()) continue;

        if (s.txLen + MSG_LEN > MBC_WIFI_TX_BUFFER) continue;

        for (uint8_t b = 0; b < MSG_LEN; b++)
        {
            s.txBuf[(s.txHead + s.txLen + b) % MBC_WIFI_TX_BUFFER] = msg[b];
        }

        s.txLen += MSG_LEN;
    }
}

//*************************************************************************************************
//* Sendepuffer aller Clients ins WLAN schreiben, soweit der TCP-Sendepuffer sofort Platz hat     *
//* (availableForWrite(), damit write() nicht wartet). Nimmt ein Client CLIENT_STALL_MS lang      *
//* nichts an, wird er getrennt.                                                                  *
//*************************************************************************************************

void flushClients()
{
    for (int8_t i = 0; i < MBC_WIFI_MAX_CLIENTS; i++)
    {
        ClientSlot &s = slots[i];

        if (!s.client.connected())
        {
            s.txHead = 0;
            s.txLen  = 0;
            continue;
        }

        while (s.txLen > 0)
        {
            size_t room = s.client.availableForWrite();

            if (room == 0) break;

            size_t chunk = MBC_WIFI_TX_BUFFER - s.txHead;

            if (chunk > s.txLen) chunk = s.txLen;
            if (chunk > room)    chunk = room;

            size_t written = s.client.write(&s.txBuf[s.txHead], chunk);

            if (written == 0) break;

            s.txHead = (s.txHead + written) % MBC_WIFI_TX_BUFFER;
            s.txLen -= written;
            s.stalledSince = 0;
        }

        if (s.txLen == 0)
        {
            s.stalledSince = 0;
        }
        else if (s.stalledSince == 0)
        {
            s.stalledSince = millis() | 1UL;
        }
        else if (millis() - s.stalledSince > CLIENT_STALL_MS)
        {
            s.client.stop();
            s.stalledSince = 0;
            s.txHead = 0;
            s.txLen  = 0;
        }
    }
}

//*************************************************************************************************
//* Verbindungs-LED: an (LOW), solange mindestens ein TCP-Client verbunden ist                    *
//*************************************************************************************************

void updateLed()
{
    bool anyConnected = false;

    for (int8_t i = 0; i < MBC_WIFI_MAX_CLIENTS; i++)
    {
        bool connected = slots[i].client.connected();

        if (slots[i].wasConnected && !connected)
        {
            slots[i].client.stop();
        }

        slots[i].wasConnected = connected;
        anyConnected = anyConnected || connected;
    }

    digitalWrite(LED, anyConnected ? LOW : HIGH);
}

//*************************************************************************************************
//* Behandle Webserver-Anfragen: Eingabemaske ausliefern (GET) bzw. neue Zugangsdaten im EEPROM   *
//* sichern und neu starten (POST)                                                                *
//*************************************************************************************************

void handlePortal()
{
    if (WEBserver.method() == HTTP_POST)
    {
        strncpy(user_wifi.ssid,     WEBserver.arg("ssid").c_str(),     sizeof(user_wifi.ssid) - 1);
        strncpy(user_wifi.password, WEBserver.arg("password").c_str(), sizeof(user_wifi.password) - 1);
        user_wifi.ssid[sizeof(user_wifi.ssid) - 1]         = '\0';
        user_wifi.password[sizeof(user_wifi.password) - 1] = '\0';
        user_wifi.ipPad      = 0;
        user_wifi.ip         = parseIp(WEBserver.arg("ipv4"));
        user_wifi.dnsPad     = 0;
        user_wifi.dns        = parseIp(WEBserver.arg("dnsv4"));
        user_wifi.gatewayPad = 0;
        user_wifi.gateway    = parseIp(WEBserver.arg("gwv4"));
        user_wifi.subnetPad  = 0;
        user_wifi.subnet     = (uint32_t) IPAddress(255, 255, 255, 0);
        EEPROM.put(0, user_wifi);
        EEPROM.commit();

        // Bestaetigung an die aufrufende Webseite, nach 5 s Neustart

        WEBserver.send(200, "text/html", wifiok_1 + String(user_wifi.ssid) + wifiok_2
                                         + IPAddress(user_wifi.ip).toString() + wifiok_3);

        delay(5000);
        ESP.restart();
    }
    else
    {
        WEBserver.send(200, "text/html", wifisetup_1 + String(user_wifi.ssid) + wifisetup_2
                                         + ((user_wifi.ip != 0) ? IPAddress(user_wifi.ip).toString() : String(""))
                                         + wifisetup_3);
    }
}

//*************************************************************************************************
//* IPv4-Adresse aus Text umwandeln                                                               *
//*************************************************************************************************
//* text: Adresse als Text, z. B. "192.168.4.2"                                                   *
//*************************************************************************************************
//* Return: Adresse wie in IPAddress abgelegt, 0 bei ungueltigem Text                             *
//*************************************************************************************************

uint32_t parseIp(const String &text)
{
    IPAddress address;

    if (!address.fromString(text)) return 0;

    return (uint32_t) address;
}

//*************************************************************************************************
//* Wandle ASCII in 4-Bit-HEX-Wert um                                                             *
//*************************************************************************************************
//* digit: ASCII (0...9 und A...F)                                                                *
//*************************************************************************************************
//* Return: Umgewandelter Wert auf HEX-Basis 0x0...0xf                                            *
//*************************************************************************************************

int ascii2hex(int digit)
{
    if (digit < 0x3a)
    {
        return (digit - 0x30);
    }
    else
    {
        return (digit - 0x37);
    }
}

//*************************************************************************************************
//* Wandle 4-Bit-HEX-Wert in ASCII um                                                             *
//*************************************************************************************************
//* digit: 4-Bit-Wert auf HEX-Basis 0x0...0xf                                                     *
//*************************************************************************************************
//* Return: Umgewandelter Wert als ASCII (0...9 und A...F)                                        *
//*************************************************************************************************

uint8_t mbc_hex2ascii(uint8_t digit)
{
    if (digit < 10)
    {
        return (0x30 + digit);
    }
    else
    {
        return (0x37 + digit);
    }
}

//###### Ende Quellcode mbc_80_esp8266_1_06.ino ###################################################
