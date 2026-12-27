//*************************************************************************************************
//* HEADER - CAN-Anbindung, Maerklin-CS2-29-Bit-Header (MBCANLib)                                 *
//*************************************************************************************************
//* Ein Objekt = ein physischer CAN-Anschluss dieses Moduls. Zwei Backends stehen zur Wahl: ein   *
//* externer MCP2515 an SPI, oder (nur ESP32-C3) der INTERNE CAN-Controller (TWAI,                *
//* ESP-IDF-Treiber driver/twai.h) - dafuer bietet diese Klasse einen zweiten Konstruktor an, der *
//* auf ESP32 den externen MCP2515 ueberfluessig macht. Welches Backend ein Objekt nutzt, wird    *
//* ueber den verwendeten Konstruktor entschieden: - MbcCan(pinCs, utils, spi) -> MCP2515 an SPI  *
//* (ATmega644P, RP2040, auch ESP32 moeglich) - MbcCan(pinTx, pinRx, utils) -> interner           *
//* TWAI-Controller (NUR ESP32/ESP32-C3) Beide Backends bilden nach aussen dieselbe               *
//* MBC_CAN_MSG_LEN-Byte-Nachrichtenstruktur und das Maerklin-29-Bit-Header-Mapping ab (siehe     *
//* ausfuehrliche Herleitung in MbcCan.cpp) - fuer MbcCom und darueber liegenden Code ist das     *
//* Backend transparent. Jedes Objekt = eine Instanz (mehrere CAN-Kanaele werden durch mehrere    *
//* Instanzen abgebildet). Das MCP2515-Backend nutzt die gemeinsame Arduino-SPIClass. Fuer die    *
//* Traffic-LED-Anzeige haelt die Klasse eine Referenz auf MbcUtils.                              *
//*************************************************************************************************
//* Datei: MbcCan.h                                                                               *
//*************************************************************************************************
//* MBCAN (c) 2007-2026 by Dr.-Ing. Thomas Wiesner                                                *
//*************************************************************************************************
//* Aenderungen:                                                                                  *
//* V1.0.0 - 02.08.2026 - Nullversion                                                             *
//* V1.1.1 - 04.11.2026 - TWAI: optionaler Parameter nonBlockingTx (Versand ohne Warten,          *
//*                       Sendewarteschlange 32)                                                  *
//* V1.2.0 - 13.11.2026 - RP2040: Empfangswarteschlange, MCP2515 auf Kern 1 auslesen              *
//* V1.2.1 - 17.11.2026 - MCP2515: Rollover RXB0 -> RXB1 (BUKT), zuschaltbar mit                  *
//*                       setRxRollover() (Default aus); rxOverflow()                             *
//* V1.2.2 - 23.12.2026 - MCP2515: CLKOUT-Pin zuschaltbar mit setClkOut() (Default aus),          *
//*                       Takt 1:1 fuer einen zweiten MCP2515 ohne Quarz                          *
//* V1.2.3 - 27.12.2026 - MCP2515: setTxFastFail() (Default aus), kurzes Warten beim Senden ohne  *
//*                       Gegenstelle                                                             *
//*************************************************************************************************

#pragma once

//###### Start Quellcode MbcCan.h #################################################################

#ifndef _MBCCAN_H_
#define _MBCCAN_H_     "V1.2.3 - 27.12.2026"

//------ Einbindung Bibliotheken ------------------------------------------------------------------

#include <Arduino.h>
#include <SPI.h>
#include "MbcUtils.h"
#include "MbcSpiDevice.h"

#if defined(ESP32)
    #include "freertos/FreeRTOS.h"
    #include "driver/twai.h"
#endif

#if defined(ARDUINO_ARCH_RP2040)
    #include "pico/util/queue.h"
#endif

//------ Start globale Deklarationen --------------------------------------------------------------

    // Layout einer CAN-Nachricht als flaches Byte-Array (13 Byte) - wird unveraendert an
    // MbcCom weitergereicht.

    #define MBC_CAN_MSG_LEN   13

    #define MBC_CAN_PRIO      0
    #define MBC_CAN_ID        1
    #define MBC_CAN_HASH_H    2
    #define MBC_CAN_HASH_L    3
    #define MBC_CAN_DLC       4
    #define MBC_CAN_D0        5
    #define MBC_CAN_D1        6
    #define MBC_CAN_D2        7
    #define MBC_CAN_D3        8
    #define MBC_CAN_D4        9
    #define MBC_CAN_D5        10
    #define MBC_CAN_D6        11
    #define MBC_CAN_D7        12

    // Maximale Wartezeit in begin() auf den Normalmodus des MCP2515, bevor mit Fehler
    // abgebrochen wird (verhindert einen endlosen Blockiervorgang bei fehlender Antwort).

    #define MBC_CAN_INIT_TIMEOUT_MS   500

//------ Ende globale Deklarationen ---------------------------------------------------------------

//------ Start Klassendefinition MbcCan -----------------------------------------------------------

    //* Klasse fuer <MbcCan>
    //* Ein Objekt = ein physischer CAN-Anschluss dieses Moduls - entweder ein externer MCP2515
    //* an SPI oder (nur ESP32-C3) der interne TWAI-Controller. Implementiert das Maerklin-CS2-
    //* 29-Bit-Extended-Frame-Header-Mapping im Polling-Betrieb (kein Interrupt-Pin genutzt).

    class MbcCan
    {
        public:

            //*************************************************************************************
            //* Konstruktor fuer das MCP2515-Backend (externer Baustein an SPI)                   *
            //*************************************************************************************
            //* pinCs:      /CS-Pin dieses MCP2515                                                *
            //* utils:      MbcUtils-Instanz fuer die Traffic-LED-Anzeige                         *
            //* spi:        zu nutzende SPI-Schnittstelle (Standard: SPI)                         *
            //* spiClockHz: SPI-Takt in Hz (Standard: 8 MHz)                                      *
            //*************************************************************************************

            MbcCan(uint8_t pinCs, MbcUtils &utils, SPIClass &spi = SPI, uint32_t spiClockHz = 8000000);

            #if defined(ESP32)

                //*********************************************************************************
                //* Konstruktor fuer den INTERNEN TWAI-Controller (NUR ESP32/ESP32-C3) - hierfuer *
                //* wird kein externer MCP2515 benoetigt.                                         *
                //*********************************************************************************
                //* pinTx: TX-Pin zum externen CAN-Transceiver (z.B. SN65HVD230)                  *
                //* pinRx: RX-Pin vom externen CAN-Transceiver                                    *
                //* utils: MbcUtils-Instanz fuer die Traffic-LED-Anzeige                          *
                //* nonBlockingTx: true -> sendTwai() wartet nicht auf freien Sendepuffer         *
                //*                (Warteschlange 32 Frames, volles Fach verwirft das Frame);    *
                //*                false (Default) -> bis zu 10 ms warten, Warteschlange 5       *
                //*********************************************************************************

                MbcCan(uint8_t pinTx, uint8_t pinRx, MbcUtils &utils, bool nonBlockingTx = false);

            #endif

            //*************************************************************************************
            //* CAN-Controller initialisieren (250 kBit/s; Empfangsfilter aus). Beim              *
            //* MCP2515-Backend zusaetzlich: Software-Reset, Registerpruefung, bei Nichtantworten *
            //* Anzeige ueber MBC_LED_MCP_ERROR an der Status-LED. Das Warten auf den Normalmodus *
            //* ist auf MBC_CAN_INIT_TIMEOUT_MS begrenzt, damit ein nicht antwortender MCP2515    *
            //* begin() nicht endlos blockiert.                                                   *
            //*************************************************************************************
            //* Return: false bei Initialisierungsfehler (auch bei Timeout)                       *
            //*************************************************************************************

            bool begin();

            //*************************************************************************************
            //* CAN-Nachricht senden (beim MCP2515-Backend wird nur TX-Puffer 0 genutzt)          *
            //*************************************************************************************
            //* msg: MBC_CAN_MSG_LEN Byte, siehe MBC_CAN_*-Indexkonstanten                        *
            //*************************************************************************************
            //* Return: false bei Sendefehler                                                     *
            //*************************************************************************************

            bool send(const uint8_t msg[MBC_CAN_MSG_LEN]);

            //*************************************************************************************
            //* CAN-Nachricht abholen (Polling-Betrieb)                                           *
            //*************************************************************************************
            //* msg: MBC_CAN_MSG_LEN Byte, siehe MBC_CAN_*-Indexkonstanten                        *
            //*************************************************************************************
            //* Return: false, wenn keine Nachricht vorliegt                                      *
            //*************************************************************************************

            bool receive(uint8_t msg[MBC_CAN_MSG_LEN]);

            //*************************************************************************************
            //* Ueberlauf der Empfangspuffer abfragen und zuruecksetzen (MCP2515-Backend; TWAI    *
            //* liefert immer 0). Ein Ueberlauf bedeutet mindestens eine verlorene Nachricht.     *
            //*************************************************************************************
            //* Return: RX1OVR/RX0OVR (Bit 7/6) seit der letzten Abfrage, 0 = kein Ueberlauf      *
            //*************************************************************************************

            uint8_t rxOverflow();

            //*************************************************************************************
            //* Rollover RXB0 -> RXB1 einschalten (nur MCP2515-Backend, Aufruf vor begin()). Ist  *
            //* RXB0 noch belegt, landet die naechste Nachricht in RXB1 statt verloren zu gehen.  *
            //* Default aus: Empfang wie bis V1.2.0.                                              *
            //*************************************************************************************
            //* on: true -> Rollover ein                                                          *
            //*************************************************************************************

            void setRxRollover(bool on);

            //*************************************************************************************
            //* CLKOUT-Pin einschalten (nur MCP2515-Backend, Aufruf vor begin()). Der MCP2515     *
            //* gibt dann seinen Oszillatortakt ungeteilt (CLKPRE = 1:1) an CLKOUT aus, z. B. als *
            //* Takt fuer einen zweiten MCP2515 ohne eigenen Quarz. Dieser zweite MCP2515 darf    *
            //* erst danach mit begin() initialisiert werden. Default aus: CLKOUT abgeschaltet    *
            //* wie bisher.                                                                       *
            //*************************************************************************************
            //* on: true -> CLKOUT ein                                                            *
            //*************************************************************************************

            void setClkOut(bool on);

            //*************************************************************************************
            //* Kurzes Warten beim Senden ohne Gegenstelle einschalten (nur MCP2515-Backend).     *
            //* Laeuft send() in den Timeout und ist der MCP2515 dabei fehlerpassiv oder Bus-Off  *
            //* (niemand quittiert), fragen weitere Aufrufe den TX-Puffer nur noch einmal ab, bis *
            //* er wieder frei ist. Bei einem nur ausgelasteten Bus bleibt es beim normalen       *
            //* Warten. Default aus: jeder Aufruf wartet bis zum Timeout.                         *
            //*************************************************************************************
            //* on: true -> kurzes Warten ein                                                     *
            //*************************************************************************************

            void setTxFastFail(bool on);

            #if defined(ARDUINO_ARCH_RP2040)

                //*********************************************************************************
                //* Empfangswarteschlange einrichten (nur RP2040, MCP2515-Backend). Danach liest  *
                //* serviceRxQueue() auf Kern 1 den MCP2515 aus, und receive() holt die           *
                //* Nachrichten in Eingangsreihenfolge aus der Warteschlange. Aufruf in setup()   *
                //* nach begin().                                                                 *
                //*********************************************************************************
                //* depth: Anzahl Nachrichten (je MBC_CAN_MSG_LEN Byte RAM)                       *
                //*********************************************************************************

                void startRxQueue(uint16_t depth);

                //*********************************************************************************
                //* MCP2515 auslesen und in die Empfangswarteschlange legen (Aufruf aus loop1()   *
                //* auf Kern 1). Ist die Warteschlange voll, wird die Nachricht verworfen.        *
                //*********************************************************************************
                //* Return: true, wenn mindestens eine Nachricht gelesen wurde                    *
                //*********************************************************************************

                bool serviceRxQueue();

            #endif

        private:

            enum MbcCanBackend { MBC_CAN_BACKEND_MCP2515 = 0, MBC_CAN_BACKEND_TWAI = 1 };

            MbcCanBackend _backend;
            MbcUtils     *_utils;
            bool          _initialized;
            bool          _nonBlockingTx;

            //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
            //+ MCP2515-Backend (SPI)                                                             +
            //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

                MbcSpiDevice _spiDevice;
                bool         _bothRx;    // Quasi-FIFO-Umschaltung zwischen RX-Puffer 0 und 1
                bool         _rxRollover;
                bool         _clkOut;
                bool         _txFastFail;
                bool         _txBlocked;    // letzter Sendeversuch: Timeout ohne Gegenstelle

                bool    beginMcp2515();
                bool    sendMcp2515(const uint8_t msg[MBC_CAN_MSG_LEN]);
                bool    receiveMcp2515(uint8_t msg[MBC_CAN_MSG_LEN]);

                void    writeReg(uint8_t addr, uint8_t data);
                uint8_t readReg(uint8_t addr);
                uint8_t readStatus(uint8_t type);

            #if defined(ARDUINO_ARCH_RP2040)
                queue_t       _rxQueue;
                volatile bool _rxQueueActive = false;
            #endif

            #if defined(ESP32)

                //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
                //+ TWAI-Backend (interner Controller, nur ESP32/ESP32-C3)                        +
                //+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

                    uint8_t _pinTx;
                    uint8_t _pinRx;

                    bool beginTwai();
                    bool sendTwai(const uint8_t msg[MBC_CAN_MSG_LEN]);
                    bool receiveTwai(uint8_t msg[MBC_CAN_MSG_LEN]);

            #endif
    };

//------ Ende Klassendefinition MbcCan ------------------------------------------------------------

#endif  /* _MBCCAN_H_ */

//###### Ende Quellcode MbcCan.h ##################################################################
