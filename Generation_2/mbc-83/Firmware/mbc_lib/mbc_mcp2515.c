//*******************************************************************************
//* MCP2515-CAN-Funktionen														*
//* fuer CAN-Interface beim ATMega8-Controller fuer MBCAN			       		*
//* Extended Frame und Maerklin-CAN-Header implementiert						*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_mcp2515.c											*
//* Erstelldatum:		07.10.2009												*
//* Aenderungen:		---								  						*
//*******************************************************************************
//* CAN-Protokoll der CS2 von Maerklin											*
//*******************************************************************************
//* Maerklin benutzt eine eigene Interpretation des CAN-Headers fuer			*
//* die Uerbertragung von Befehlen und zur Unterscheidung von Prioritaeten   	*
//* und Units.                                              					*
//* 																			*
//* CAN-Header Maerklin (29-Bit Extended Frame)									*
//* 2+2 Bit    	8 Bit     1 Bit 	16 Bit										*
//* Prio		Kommando  Response	Hash										*
//* 																			*
//* Der Hashwert weisst auf den Bitpositionen 8 und 9 immer einen 1-Wert auf, 	*
//* und in der Bitposition 7 immer einen 0-Wert, um eine Unterscheidung zum     *
//* Protokoll der CS1 herbeifuehren zu koennen.									*
//*																				*
//* Der extended Header, den der MCP2515 benutzt, muss aus dem Maerklin-Header	*
//* abgeleitet werden. Grundsaetzlich sind dabei die Prio-Bits immer 0 und  	*
//* sollen laut Maerklin nicht ausgewertet werden. Der Hashwert wird            *
//* defaultmaessig immer auf 0x0300 gesetzt.									*
//*																				*
//* Da die CAN-ID nur 29 Bit hat, muss diese zunaechst um drei Stellen nach     *
//* links verschoben werden, um die Stellen für SID0 bis SID 10 zu erhalten.	*
//* Danach werden die restlichen Bits aus dem Maerklinheader auf den MCP-Header *
//* gemappt.																	*
//*																				*
//* CAN-Header des MCP2515 (29-Bit Extended Frame, in vier Bytes)				*
//* SID10...SID0 NC  EXTIDE  NC  EID17...EID0	=  32 Bit						*
//*																				*
//* Beispiel:																	*
//*																				*
//* Prio:  					0x0		   = 0b0000									*
//* Kommando Schalten:		0x0b	   = 0b00001011								*
//* Response:               0x0		   = 0b0									*
//* Hash:					0x0300	   = 0b0000001100000000						*
//* 																			*
//* Zusammengesetzt:		0x00160300 = 0b0000 00001011 0 0000001100000000		*
//*																				*
//* Der Maerklin-Header wird jetzt in den 32-Bit-MCP2515-Header uebersetzt.		*
//*																				*
//*										   SID(11 Bit)		  EID(18 Bit)		*
//* Maerklin-Header:   		0x00160300 = 0bxxx00000000   101100000001100000000	*
//* 3 Stellen nach links:	0x00b01800 = 0b00000000101   100000001100000000000	*
//* SID10...SID3:						 0b00000000								*
//* SID2...SID0:						 0b        101							*
//* NC:								 	 0b			  0							*
//* EXTIDE:								 0b			   1						*
//* NC:								 	 0b			    0						*
//* EID17...EID16:						 0b              10						*
//* EID15...EID8:						 0b                00000011				*
//* EID7...EID0:						 0b						   00000000    	*
//*																				*
//* MCP-Header:																	*
//* Byte1:					 0x00      = 0b00000000								*
//* Byte2:					 0xaa	   = 0b		   10101010						*
//* Byte3:					 0x03      = 0b                00000011				*
//* Byte4:					 0x00	   = 0b                        00000000     *
//*******************************************************************************
//*  Statischen Filter fuer Maerklin einstellen									*
//*******************************************************************************
//* Maske auf xxffxxxx und Filter auf 00160000 setzen 							*
//* Der CAN-Controller reagiert damit nur auf Nachrichten, die Schaltkommandos	*
//* entsprechend des CAN-Protokolls von Maerklin darstellen (Kommando 0x0B),	*
//* keine Quittierung sondern einem Befehl entsprechen und einen				*
//* Extended Frame aufweisen. Alle anderen Bits in der ID werden nicht 			*
//* ausgewertet.																*
//*																				*
//* Beispiel:																	*
//* Maske:  	xxxxxxxx x11xxxxx xxxxxxxx xxxxxxxx								*
//* Filter: 	xxxxxxxx x10xxxxx xxxxxxxx xxxxxxxx								*
//* ID1:	   	01001000 01000111 10100011 11110000	   -> 	gueltig				*
//* ID2:		01000100 00110100 10101101 00111010	   ->	ungueltig			*
//*******************************************************************************

#include "mbc_lib.h"

//*******************************************************************************
//* Deklaration interne Funktionen											    *
//*******************************************************************************

void spi_init(void);
void write_register( unsigned char addr, unsigned char data );
void bit_modify(unsigned char addr, unsigned char mask, unsigned char data);
unsigned char spi_putc(unsigned char data);
unsigned char read_register(unsigned char addr);
unsigned char read_status(unsigned char type);
void header_rebuild(can_t *msg, unsigned char id_1, unsigned char id_2, unsigned char id_3, unsigned char id_4);


//*******************************************************************************
//*  interne Funktionen															*
//*******************************************************************************

//*******************************************************************************
//*  Initialisiere das SPI-Interface des ATMega 8								*
//*******************************************************************************

void spi_init(void)
{	SPCR = (1<<SPE) | (1<<MSTR) | (1<<SPR0);
	SPSR = (1<<SPI2X);
}

//*******************************************************************************
//*  Sende Byte ueber das SPI-Interface											*
//* 																			*
//*  data:   	zu uebertragendes Byte											*
//*  Rueckgabe:	empfangenes Byte												*
//*******************************************************************************

unsigned char spi_putc(unsigned char data)
{	SPDR = data;
	while( !( SPSR & (1<<SPIF) ) );
	return (SPDR);
}

//*******************************************************************************
//*  Beschreibe Register im MCP2515												*
//* 																			*
//*  addr:   	Registeradresse													*
//*  data:     	zu uebertragendes Byte											*
//*******************************************************************************

void write_register( unsigned char addr, unsigned char data )
{	
	RESET(MCP2515_CS);
		spi_putc(SPI_WRITE);
		spi_putc(addr);
		spi_putc(data);
	SET(MCP2515_CS);
}

//*******************************************************************************
//*  Lese Register vom MCP2515													*
//* 																			*
//*  addr: Registeradresse														*
//*  data: Registerinhalt														*
//*******************************************************************************

unsigned char read_register(unsigned char addr)
{	unsigned char data;

	RESET(MCP2515_CS);
		spi_putc(SPI_READ);
		spi_putc(addr);
		data = spi_putc(0xff);	
	SET(MCP2515_CS);

	return (data);
}

//*******************************************************************************
//*  Bitmanipulation im MCP2515													*
//*  Diese Funktionen laesst sich nur auf die Register BFPCTRL,					*
//*  TXRTSCTRL, CANCTRL, CNF1, CNF2, CNF3, CANINTE, CANINTF, EFLG,				*
//*  TXB0CTRL, TXB1CTRL, TXB2CTRL, RXB0CTRL und RXB1CTRL anwenden.				*
//* 																			*
//*  addr:	Register															*
//*  mask:  Bitmaske															*
//*  data:  Bitwert																*
//*******************************************************************************

void bit_modify(unsigned char addr, unsigned char mask, unsigned char data)
{
	RESET(MCP2515_CS);
		spi_putc(SPI_BIT_MODIFY);
		spi_putc(addr);
		spi_putc(mask);
		spi_putc(data);
	SET(MCP2515_CS);
}

//*******************************************************************************
//*  Lese Status vom MCP2515													*
//* 																			*
//*  type: 	Statustyp															*
//*  data: 	Status																*
//*******************************************************************************

unsigned char read_status(unsigned char type)
{	unsigned char data;
	
	RESET(MCP2515_CS);
		spi_putc(type);
		data = spi_putc(0xff);
	SET(MCP2515_CS);
	
	return (data);
}

//*******************************************************************************
//*  Reinitialisiere CAN-Telegramm gemaess Maerklin-Protokoll					*
//* 																			*
//*  msg:   Datenstruktur mit der CAN-Nachricht									*
//*  id_1:  SID10...SID2														*
//*  id_2:	SID1...SID0 nc ExtID nc EID17...EID16								*
//*  id_3:	EID15...EID8														*
//*  id_4:	EID7...EID0															*
//*******************************************************************************

void header_rebuild(can_t *msg, unsigned char id_1, unsigned char id_2,	unsigned char id_3, unsigned char id_4)
{
	msg->prio     = ( id_1 & 0xf0)  >> 4;
	msg->command  = ( id_2 & 0x02 ) >> 1;
	msg->command |= (( id_2 & 0xe0 ) >> 4);
	msg->command |= (( id_1 & 0x0f ) << 4);	
	msg->response = ( id_2 & 0x01 );
	msg->hash     = (((unsigned int) id_3) << 8) | (unsigned int) id_4;
	msg->id_1  = id_1;
	msg->id_2  = id_2;
	msg->id_3  = id_3;
	msg->id_4  = id_4;
}

//*******************************************************************************
//*  externe Funktionen															*
//*******************************************************************************

//*******************************************************************************
//*  Initialisiere MCP2515														*
//*																				*
//*  filter:    0 = keine Filterung, 1 = mit Filterung 							*
//*  Rueckgabe:	TRUE, falls erfolgreich											*
//*******************************************************************************

unsigned char mbc_mcp2515_init(unsigned char filter)
{	bool error;
	
	// MCP2515-CS-Signal initialisieren

	SET(MCP2515_CS);
	SET_OUTPUT(MCP2515_CS);
	
	// Aktivieren der Pins fuer das SPI Interface

	RESET(P_SCK);
	RESET(P_MOSI);
	RESET(P_MISO);
	SET_OUTPUT(P_SCK);
	SET_OUTPUT(P_MOSI);
	SET_INPUT(P_MISO);
	
	// SPI Einstellung setzen

	spi_init();
	
	// MCP2515 per Software Reset zuruecksetzten,
	// danach ist er automatisch im Konfigurations Modus

	RESET(MCP2515_CS);

	spi_putc(SPI_RESET);
	_delay_ms(1);

	SET(MCP2515_CS);
	
	_delay_ms(10);

	// SPI auf Schreiben stellen

	RESET(MCP2515_CS);

	spi_putc(SPI_WRITE);

	// Register des MCP auswaehlen

	spi_putc(CNF3);

	// Timingwerte auf 250 kBit/s einstellen

    spi_putc(0x03);
    spi_putc(0xac);
    spi_putc(0x81);

	// aktivieren der Interrupts fuer RX-Buffer 0 und 1

	spi_putc((1<<RX1IE)|(1<<RX0IE));

	SET(MCP2515_CS);

	// TXnRTS Bits als Inputs schalten
	// RXn Bits ausschalten
	
	write_register(TXRTSCTRL, 0);
    write_register(BFPCTRL, 0);

	// Testen ob das auf die beschreibenen Register zugegriffen werden kann
	// (=> ist der Chip ueberhaupt ansprechbar?)

	error = false;
	
	if (read_register(CNF2) != 0xac)
   	{	error = true;
	}
	
	// Buffer 0 : 	Empfangen von Extended Messages die die Filterkriterien treffen
	//				Rollover von Buffer 1 auf 0 zulassen
    
	write_register( RXB0CTRL, (1<<RXM1) | (1<<BUKT) );
    
    // Buffer 1 : 	Empfangen von Extended Messages die die Filterkriterien treffen

    write_register( RXB1CTRL, (1<<RXM1) );

	if (filter)
    {
		// Statischen Filter einstellen

		// Maske RX-Buffer 0
		// Eine 1 zeigt an, dass diese Bitposition ausgewertet werden soll
	
		write_register( RXM0SIDH, 0 ); 	// Softwarebefehlsbereich maskieren	
    	write_register( RXM0SIDL, 0xaa );	// CAN-ID-Bereich maskieren
    	write_register( RXM0EID8, 0 );
    	write_register( RXM0EID0, 0 );

		// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF0SIDH, 0 ); 		
    	write_register( RXF0SIDL, 0xaa );	// Nur Schaltbefehle 0x0b aber keine Antworten
    	write_register( RXF0EID8, 0 );
    	write_register( RXF0EID0, 0 );

		// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF1SIDH, 0 ); 		
    	write_register( RXF1SIDL, 0 );	// Nur Schaltbefehle 0x0b aber keine Antworten
    	write_register( RXF1EID8, 0 );
    	write_register( RXF1EID0, 0 );

		// Maske RX-Buffer 0
		// Eine 1 zeigt an, dass diese Bitposition ausgewertet werden soll
	
		write_register( RXM1SIDH, 0x01 ); 	// Softwarebefehlsbereich maskieren	
    	write_register( RXM1SIDL, 0xe8 );	// Softwarebefehlsbereich maskieren
    	write_register( RXM1EID8, 0 );
    	write_register( RXM1EID0, 0 );

		// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF2SIDH, 0x01 ); 	// Softwarebefehl 0x1d = Statusdaten	
    	write_register( RXF2SIDL, 0xca );	// Softwarebefehl 0x1d = Statusdaten
    	write_register( RXF2EID8, 0 );
    	write_register( RXF2EID0, 0 );

				// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF3SIDH, 0x01 ); 	// Softwarebefehl 0x18 = Softwareping
    	write_register( RXF3SIDL, 0x88 );	// Softwarebefehl 0x18 = Softwareping
    	write_register( RXF3EID8, 0 );
    	write_register( RXF3EID0, 0 );

				// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF4SIDH, 0x01 ); 	// Softwarebefehl 0x1b = Interner GFP	
    	write_register( RXF4SIDL, 0xaa );	// Softwarebefehl 0x1b = Interner GFP
    	write_register( RXF4EID8, 0 );
    	write_register( RXF4EID0, 0 );

				// Filter 1 zu RX-Buffer 0
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF5SIDH, 0 ); 		
    	write_register( RXF5SIDL, 0x08 );	// Nur Schaltbefehle 0x0b aber keine Antworten
    	write_register( RXF5EID8, 0 );
    	write_register( RXF5EID0, 0 );

    }

	// Device zurueck in den normalen Modus versetzten
	// und aktivieren/deaktivieren des Clkout-Pins
   
	write_register(CANCTRL, 0);
	
	if (error)
   	{	
		LED(ROT);

		while(1);
		
		return false;
	}
	else
	{	while ((read_register(CANSTAT) & 0xe0) != 0);
      		
		return true;
	}
}

//*******************************************************************************
//*  Initialisiere CAN-Telegramm gemaess Maerklin-Protokoll						*
//* 																			*
//*  msg:   	Datenstruktur mit der CAN-Nachricht								*
//*  prio:   	Prioritaet 														*
//*  command:	Kommando 														*
//*  response:	Anforderungen oder Antwort										*
//*  hash:		Hashwert														*
//*  dlc:		Anzahl der Datenbytes											*
//*  addr_h:    MSB der Adresse	im Maerklin-Adressenraum						*
//*  addr_l:    LSB der Adresse	im Maerklin-Adressenraum						*
//*******************************************************************************

unsigned char mbc_mcp2515_header_build(can_t *msg, unsigned char prio, unsigned char command, 
							  unsigned char response, unsigned int hash, unsigned char dlc, 
							  unsigned char addr_h, unsigned char addr_l)
{
	unsigned char sys_index;
	
	msg->id_1  = prio << 4;
	msg->id_1 |= ( ( command & 0xf0 ) >> 4 );
	msg->id_2  = ( ( command & 0x0e ) << 4 );
	msg->id_2 |= ( ( command & 0x01 ) << 1 );
	msg->id_2 |= 0x08;
	msg->id_2 |= response;
	msg->id_3  = (unsigned char) (( hash & 0xff00 ) >> 8 );
	msg->id_4  = (unsigned char) ( hash & 0x00ff ); 
	msg->prio = prio;
	msg->command = command;
	msg->response = response;
	msg->hash = hash;

	for(sys_index=0;sys_index<8;sys_index++)
	{
		msg->data[sys_index]    = 0;
	}

	msg->data[2]    = addr_h;
	msg->data[3]    = addr_l;

	msg->length     = dlc;

	return (1);
}

//*******************************************************************************
//*  Hole CAN-Nachricht vom MCP2515 ab											*
//* 																			*
//*  msg:   	Datenstruktur mit der CAN-Nachricht								*
//*  Rueckgabe:	TRUE, falls Nachricht auslesbar war								*
//*******************************************************************************

unsigned char mbc_mcp2515_get_message(can_t *msg)
{
	unsigned char addr;
	unsigned char length;
	unsigned char i;
	unsigned char id_1,id_2,id_3,id_4;
	unsigned char msg_buf = 0;
	
	unsigned char status = read_status(SPI_RX_STATUS);
		
	if (_bit_is_set(status,6)) 
	{	addr = SPI_READ_RX;
	    msg_buf = 0;
	}
	else if (_bit_is_set(status,7)) 
	{	addr = SPI_READ_RX | 0x04;
		msg_buf = 1;
	}
	else if ( _bit_is_set(status,6) & _bit_is_set(status,7) )
	{	addr = SPI_READ_RX;
		msg_buf = 2;
	}
	else
	{	return 0;
	}

	RESET(MCP2515_CS);
		
	// Adresse des zu lesenden Buffers senden
		
	spi_putc(addr);
	
	// ID auslesen
	
	id_1 = spi_putc(0xff);
   	id_2 = spi_putc(0xff);
   	id_3 = spi_putc(0xff);
   	id_4 = spi_putc(0xff);

	// CAN-Header gemaess Maerklin-Definition zerlegen

	header_rebuild(msg,id_1,id_2,id_3,id_4);
	
	// Laenge

	length = spi_putc(0xff);
	length &= 0x0f;
	msg->length = length;
	
	// Daten 

	for (i=0;i<length;i++) 
	{	msg->data[i] = spi_putc(0xff);
	}

	SET(MCP2515_CS);
	
	// Interrupt-Bit loeschen

	switch (msg_buf)
	{
		case 0: 
				bit_modify(CANINTF, (1<<RX0IF), 0);
				break;
		case 1: 
				bit_modify(CANINTF, (1<<RX1IF), 0);
				break;
		case 2: 
				bit_modify(CANINTF, (1<<RX0IF), 0);
				break;
	}
	
	return (1);

}

//*******************************************************************************
//*  Sende CAN-Nachricht ueber den MCP2515										*
//* 																			*
//*  msg:   	Datenstruktur mit der CAN-Nachricht								*
//*******************************************************************************

unsigned char mbc_mcp2515_send_message(can_t *msg)
{
	unsigned char addr;
	unsigned char length;
	unsigned char i;

	unsigned char status = read_status(SPI_READ_STATUS);

	// Suche freien TX-Buffer
	
	if (_bit_is_clear(status, 2)) 
	{	addr = 0x00;
	}
	else if (_bit_is_clear(status, 4)) 
	{	addr = 0x02;
	} 
	else if (_bit_is_clear(status, 6)) 
	{	addr = 0x04;
	}
	else 
	{	return 0;
	}
	
	RESET(MCP2515_CS);
	
	// Daten an einen freien TX-Buffer uebergeben
	
	spi_putc(SPI_WRITE_TX | addr);

	// ID fuer Schaltkommando 0x0b, Response nach Vorgabe, 
	// Extended Frame und CS2-Kompatibilitaet  
	
	spi_putc(msg->id_1);
	spi_putc(msg->id_2);
	spi_putc(msg->id_3);
	spi_putc(msg->id_4);

	// Laenge

	length = msg->length & 0x0f;
	spi_putc(length);
		
	// Daten
	
	for (i=0;i<length;i++) 
	{	spi_putc(msg->data[i]);
	}
	
	SET(MCP2515_CS);
	
	// Warten, bis MCP2515 sich stabilisiert hat

	_delay_us(1);
	
	// CAN Nachricht verschicken
	
	RESET(MCP2515_CS);

	addr = (addr == 0) ? 1 : addr;
	spi_putc(SPI_RTS | addr);

	SET(MCP2515_CS);
	
	return (1);
}

//*******************************************************************************
//*  Pruefen, ob CAN-Nachricht vorliegt											*
//*  Rueckgabe:	TRUE, falls Nachricht vorliegt									*
//*******************************************************************************

unsigned char mbc_mcp2515_check_message(void)
{
	return ((read_status(SPI_RX_STATUS) & 0xC0) ? true : false);
}

