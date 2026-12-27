//*************************************************************************************************
//* ASCII-Hex-Rahmenprotokoll ueber UART zu einem WLAN-Bruecken-Modul (MBCANLib)                  *
//*************************************************************************************************
//* Datei: MbcWlanBridge.cpp                                                                      *
//*************************************************************************************************
//* MBCAN (c) 2007-2026 by Dr.-Ing. Thomas Wiesner                                                *
//*************************************************************************************************
//* Aenderungen:                                                                                  *
//* V1.0.0 - 05.08.2026 - Nullversion                                                             *
//* V1.2.3 - 27.12.2026 - Konstruktor mit Sendewarteschlange, send() wartet damit nicht auf die   *
//*                       UART                                                                    *
//*************************************************************************************************

//###### Start Quellcode MbcWlanBridge.cpp ########################################################

#include "MbcWlanBridge.h"
#include "MbcUtils.h"

//------ Start Klasse MbcWlanBridge ---------------------------------------------------------------

    //*********************************************************************************************
    //* Konstruktor zur Deklaration von Objektvariablen                                           *
    //*********************************************************************************************
    //* serial: bereits initialisierte Stream-Schnittstelle (z.B. Serial1, nach einem vorherigen  *
    //* Serial1.begin(125000) im Sketch)                                                          *
    //*********************************************************************************************

    MbcWlanBridge::MbcWlanBridge(Stream &serial)
        : _serial(&serial), _rxIndex(0), _txQueue(nullptr), _txDepth(0), _txHead(0), _txCount(0)
    {
    }

    //*********************************************************************************************
    //* Konstruktor mit Sendewarteschlange                                                        *
    //*********************************************************************************************
    //* serial:  bereits initialisierte Stream-Schnittstelle                                      *
    //* txQueue: Puffer mit txDepth * MBC_CAN_MSG_LEN Byte, gehoert dem Sketch                    *
    //* txDepth: Anzahl Nachrichten (1...255)                                                     *
    //*********************************************************************************************

    MbcWlanBridge::MbcWlanBridge(Stream &serial, uint8_t *txQueue, uint8_t txDepth)
        : _serial(&serial), _rxIndex(0), _txQueue(txQueue), _txDepth(txDepth), _txHead(0), _txCount(0)
    {
    }

    //*********************************************************************************************
    //* Nachricht senden: ohne Warteschlange direkt, sonst nicht-blockierend ueber die            *
    //* Warteschlange                                                                             *
    //*********************************************************************************************
    //* msg: MBC_CAN_MSG_LEN Byte (siehe MbcCan MBC_CAN_*-Indexkonstanten)                        *
    //*********************************************************************************************

    void MbcWlanBridge::send(const uint8_t msg[MBC_CAN_MSG_LEN])
    {
        if (_txQueue == nullptr)
        {
            writeFrame(msg);
            return;
        }

        pumpTxQueue();

        if ((_txCount == 0) && (_serial->availableForWrite() >= FRAME_LEN))
        {
            writeFrame(msg);
            return;
        }

        if (_txCount >= _txDepth) return;   // Warteschlange voll: Nachricht verworfen

        uint16_t slot = (uint16_t) _txHead + _txCount;

        if (slot >= _txDepth) slot -= _txDepth;

        memcpy(&_txQueue[slot * MBC_CAN_MSG_LEN], msg, MBC_CAN_MSG_LEN);
        _txCount++;
    }

    //*********************************************************************************************
    //* Wartende Nachrichten ausgeben, solange der UART-Sendepuffer einen ganzen Rahmen aufnimmt  *
    //*********************************************************************************************

    void MbcWlanBridge::pumpTxQueue()
    {
        while ((_txCount > 0) && (_serial->availableForWrite() >= FRAME_LEN))
        {
            writeFrame(&_txQueue[(uint16_t) _txHead * MBC_CAN_MSG_LEN]);

            _txHead++;
            if (_txHead >= _txDepth) _txHead = 0;

            _txCount--;
        }
    }

    //*********************************************************************************************
    //* Nachricht als ASCII-Hex-Rahmen kodieren und senden                                        *
    //*********************************************************************************************
    //* msg: MBC_CAN_MSG_LEN Byte (siehe MbcCan MBC_CAN_*-Indexkonstanten)                        *
    //*********************************************************************************************

    void MbcWlanBridge::writeFrame(const uint8_t msg[MBC_CAN_MSG_LEN])
    {
        uint8_t frame[FRAME_LEN];

        for (uint8_t index = 0; index < MBC_CAN_MSG_LEN; index++)
        {
            frame[2 * index]     = MbcUtils::hex2ascii((uint8_t) ((msg[index] & 0xf0) >> 4));
            frame[2 * index + 1] = MbcUtils::hex2ascii((uint8_t) (msg[index] & 0x0f));
        }

        frame[FRAME_LEN - 2] = 0x0d;   // \r
        frame[FRAME_LEN - 1] = 0x0a;   // \n

        _serial->write(frame, FRAME_LEN);
    }

    //*********************************************************************************************
    //* Eingehende Bytes nicht-blockierend einlesen und bei vollstaendigem Rahmen dekodieren      *
    //*********************************************************************************************
    //* msg: MBC_CAN_MSG_LEN Byte, bei Return true mit der dekodierten Nachricht gefuellt         *
    //*********************************************************************************************
    //* Return: true, wenn ein vollstaendiger Rahmen dekodiert wurde                              *
    //*********************************************************************************************

    bool MbcWlanBridge::check(uint8_t msg[MBC_CAN_MSG_LEN])
    {
        pumpTxQueue();

        while (_serial->available() > 0)
        {
            uint8_t incoming = (uint8_t) _serial->read();

            _rxFrame[_rxIndex] = incoming;
            _rxIndex++;

            if (incoming == 0x0a)   // \n: Rahmenende
            {
                bool complete = (_rxIndex == FRAME_LEN);

                _rxIndex = 0;

                if (!complete) continue;   // unvollstaendiger/fehlerhafter Rahmen verworfen

                for (uint8_t index = 0; index < MBC_CAN_MSG_LEN; index++)
                {
                    msg[index] = (uint8_t) ((MbcUtils::ascii2hex(_rxFrame[2 * index]) << 4)
                                            | MbcUtils::ascii2hex(_rxFrame[2 * index + 1]));
                }

                return true;
            }
            else if (_rxIndex >= FRAME_LEN)
            {
                _rxIndex = 0;   // Ueberlaufschutz: Rahmen ohne LineFeed verworfen
            }
        }

        return false;
    }

//------ Ende Klasse MbcWlanBridge ----------------------------------------------------------------

//###### Ende Quellcode MbcWlanBridge.cpp #########################################################
