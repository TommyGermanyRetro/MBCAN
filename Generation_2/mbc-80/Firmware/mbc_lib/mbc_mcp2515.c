//*******************************************************************************
//* MCP2515-CAN- und RS232-Funktionen											*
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
//* die Uebertragung von Befehlen und zur Unterscheidung von Prioritaeten   	*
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
//* 3 Stellen nach links:	0x00b01800 = 0b00000000101   100000001100000000	    *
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
void rs232_add(can_t *msg);

//*******************************************************************************
//* Statusflags																    *
//*******************************************************************************

flag_t f_rs232;

//*******************************************************************************
//*  CAN-Kanal																    *
//*******************************************************************************

//*******************************************************************************
//*  interne Funktionen															*
//*******************************************************************************

//*******************************************************************************
//*  Initialisiere das SPI-Interface des ATMega     							*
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
	msg->prio     = ( id_1 & 0xf8)  >> 3;
	msg->command  = ( id_2 & 0x02 ) >> 1;
	msg->command |= (( id_2 & 0xe0 ) >> 4);
	msg->command |= (( id_1 & 0x07 ) << 4);	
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
{	
	bool error;
	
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
	
		write_register( RXM0SIDH, 0 ); 	    // Softwarebefehlsbereich maskieren	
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
		// Filter 1 wird nicht benutzt

		write_register( RXF1SIDH, 0 ); 		
    	write_register( RXF1SIDL, 0 );	   
    	write_register( RXF1EID8, 0 );
    	write_register( RXF1EID0, 0 );

		// Maske RX-Buffer 1
		// Eine 1 zeigt an, dass diese Bitposition ausgewertet werden soll
	
		write_register( RXM1SIDH, 0x01 ); 	// Softwarebefehlsbereich maskieren	
    	write_register( RXM1SIDL, 0xe8 );	// Softwarebefehlsbereich maskieren
    	write_register( RXM1EID8, 0 );
    	write_register( RXM1EID0, 0 );

		// Filter 1 zu RX-Buffer 1
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF2SIDH, 0x01 ); 	// Softwarebefehl 0x1d = Statusdaten	
    	write_register( RXF2SIDL, 0xca );	// Softwarebefehl 0x1d = Statusdaten
    	write_register( RXF2EID8, 0 );
    	write_register( RXF2EID0, 0 );

		// Filter 2 zu RX-Buffer 1
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF3SIDH, 0x01 ); 	// Softwarebefehl 0x18 = Softwareping
    	write_register( RXF3SIDL, 0x88 );	// Softwarebefehl 0x18 = Softwareping
    	write_register( RXF3EID8, 0 );
    	write_register( RXF3EID0, 0 );

		// Filter 3 zu RX-Buffer 1
		// Vorgabe der zu filternden ID. Auswertebereich durch Maske vorgegeben 

		write_register( RXF4SIDH, 0x01 ); 	// Softwarebefehl 0x1b = Interner GFP	
    	write_register( RXF4SIDL, 0xaa );	// Softwarebefehl 0x1b = Interner GFP
    	write_register( RXF4EID8, 0 );
    	write_register( RXF4EID0, 0 );

		// Filter 4 zu RX-Buffer 1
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
							  unsigned char response, unsigned int hash, unsigned char dlc)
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

	for (i=0;i<8;i++) 
	{	msg->data[i] = 0;
	}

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

	if (f_rs232.init) rs232_add(msg);
	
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
	
	mbc_led_traffic();
	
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

	_delay_us(500);

    if (f_rs232.init) rs232_add(msg);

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


//-------------------------------------------------------------------------------

//*******************************************************************************
//*  RS232-Kanal																*
//*******************************************************************************

//*******************************************************************************
//*  RS232-Variablen															*
//*******************************************************************************

#ifdef _RS232_

	volatile char txd[21][42];
	volatile char f_txd       = 0;
	volatile unsigned char txd_interrupt = 0;
	unsigned char txd_index   = 0;
	unsigned char txd_actual  = 0;
	volatile char rxd[5][42];
	volatile char f_rxd       = 0;
	volatile unsigned char rxd_interrupt = 0;
	unsigned char rxd_index   = 0;
	unsigned char rxd_actual  = 0;

#endif

//*******************************************************************************
//* Wandle 4-Bit-HEX-Wert in ASCII um       								    *
//*******************************************************************************

unsigned char convert(unsigned char digit)
{
	if (digit < 10)
	{	
		return(0x30 + digit);
	}
	else
	{	
		return(0x37 + digit); 
	}
}

//*******************************************************************************
//* Wandle ASCII in 4-Bit-HEX-Wert um       								    *
//*******************************************************************************

unsigned char reconvert(unsigned char digit)
{
	if (digit < 0x3a)
	{	
		return(digit - 0x30);
	}
	else
	{	
		return(digit - 0x37); 
	}
}

//*******************************************************************************
//*  Formatiere RS232-Nachricht und fuege sie in Queue ein   					*
//*******************************************************************************

void rs232_add(can_t *msg)
{
	
  #ifdef _RS232_
	
	txd[txd_index][0]  = convert(((msg->prio & 0xf0) >> 4));
	txd[txd_index][1]  = convert(((msg->prio & 0x0f)));
	txd[txd_index][2]  = 0x20;
	txd[txd_index][3]  = convert(((msg->command & 0xf0) >> 4));
	txd[txd_index][4]  = convert(((msg->command & 0x0f)));
	txd[txd_index][5]  = 0x20; 
    txd[txd_index][6]  = convert(((msg->response & 0x0f)));
	txd[txd_index][7]  = 0x20;
	txd[txd_index][8]  = convert(((msg->hash & 0xf000) >> 12));
	txd[txd_index][9]  = convert(((msg->hash & 0x0f00) >> 8 ));
	txd[txd_index][10] = convert(((msg->hash & 0x00f0) >> 4 )); 
    txd[txd_index][11] = convert(((msg->hash & 0x000f)      ));
	txd[txd_index][12] = 0x20; 
    txd[txd_index][13] = convert(((msg->length & 0x0f)));
	txd[txd_index][14] = 0x20;
	txd[txd_index][15] = convert(((msg->data[0] & 0xf0) >> 4));
	txd[txd_index][16] = convert(((msg->data[0] & 0x0f)));
	txd[txd_index][17] = 0x20;
	txd[txd_index][18] = convert(((msg->data[1] & 0xf0) >> 4));
	txd[txd_index][19] = convert(((msg->data[1] & 0x0f)));
	txd[txd_index][20] = 0x20;
	txd[txd_index][21] = convert(((msg->data[2] & 0xf0) >> 4));
	txd[txd_index][22] = convert(((msg->data[2] & 0x0f)));
	txd[txd_index][23] = 0x20;
	txd[txd_index][24] = convert(((msg->data[3] & 0xf0) >> 4));
	txd[txd_index][25] = convert(((msg->data[3] & 0x0f)));
	txd[txd_index][26] = 0x20;
	txd[txd_index][27] = convert(((msg->data[4] & 0xf0) >> 4));
	txd[txd_index][28] = convert(((msg->data[4] & 0x0f)));
	txd[txd_index][29] = 0x20;
	txd[txd_index][30] = convert(((msg->data[5] & 0xf0) >> 4));
	txd[txd_index][31] = convert(((msg->data[5] & 0x0f)));
	txd[txd_index][32] = 0x20;
	txd[txd_index][33] = convert(((msg->data[6] & 0xf0) >> 4));
	txd[txd_index][34] = convert(((msg->data[6] & 0x0f)));
	txd[txd_index][35] = 0x20;
	txd[txd_index][36] = convert(((msg->data[7] & 0xf0) >> 4));
	txd[txd_index][37] = convert(((msg->data[7] & 0x0f)));
    txd[txd_index][38] = 0x0d;
	txd[txd_index][39] = 0x0a;

	// Schreib-Ringspeicher von 20 Nachrichten verwalten
	
	if (txd_index < 20) 
	{
		txd_index++;
	}
		else
	{
	    txd_index = 0;
	}

	mbc_led_traffic();

  #endif
}

#ifdef _RS232_

//*******************************************************************************
//*  Interruptroutinen RS232-Kanal												*
//*******************************************************************************

SIGNAL(SIG_USART1_RECV)
{  	
	static unsigned char index_max = 0;

	rxd[rxd_interrupt][index_max] = UDR1;
	
	index_max++;

	if (rxd[rxd_interrupt][index_max-1] == 0x0a)
	{
		// Wenn LineFeed uebertragen wurden
   		// dann setze FLAG fuer neue Nachricht
		
		index_max = 0;

		rxd_interrupt++;

		if (rxd_interrupt == 4)
		{
			rxd_interrupt = 0;
		}

		f_rxd = 1;
	}
	
	// Wenn 40 Zeichen erreicht ohne LineFeed
	// dann setze automatisch den Zeichenzaehler 
	// zrueck

	if ( index_max == 40 )
	{
		index_max = 0;
	}
   
}


SIGNAL(SIG_USART1_TRANS)
{  	
   static unsigned char index_max = 1;
   
   // Wenn der Zaehler < 40 ist dann gebe neues Zeichen aus
   
   if ( index_max < 40 )
   {
   		UDR1 = (unsigned char) txd[txd_interrupt][index_max];
   }

   // Erhoehe Zeichenzaehler

   index_max++;

   // Wenn 40 Zeichen erfolgreich uebertragen wurden
   // dann setze FLAG fuer neue Zeichenkette
   
   if ( index_max == 41 )
   {
   	 f_txd = 0;

   	 index_max = 1;
   }
}

#endif

//*******************************************************************************
//* Initiiere die Sendung von RS232-Nachrichten				       				*
//*******************************************************************************

unsigned char mbc_rs232_check()
{
	#ifdef _RS232_
	
	can_t msg;
	
	// Wenn TX-FLAG = 0 und 
	// Index-Zeiger "aktuell" ungleich
	// Index-Zeiger "neu" dann neue Uebertragung
	// initialisieren
	
	if (!f_txd & (txd_index != txd_actual) )
	{
		// Setze FLAG fuer die RS232-Uebertragung
			
		f_txd = 1;

		// Setze Index-Zeiger der Interruptroutine auf den
		// auszugebende Index-Zeiger "aktuell"

		txd_interrupt = txd_actual;
		
		// Gebe erstes Zeichen aus
		// Ab jetzt agiert der Interrupt

		UDR1 = (unsigned char) (txd[txd_actual][0]);

		// Wenn der Index-Zeiger "aktuell" kleiner 20 ist dann
		// erhoehe um eins, ansonsten setze Zeiger auf 0

		if (txd_actual < 20) 
		{
			txd_actual++;
		}
		else
		{
		    txd_actual = 0;
		}
	}

	// Wenn RX-FLAG = 1 dann  
	// ueber RS232 empfangene Nachricht
	// auf CAN-Bus ausgeben
	
	if (f_rxd | (rxd_interrupt != rxd_actual) )
	{
			
		// Lese-Ringspeicher von 4 Nachrichten verwalten
		
		msg.command = ( reconvert(rxd[rxd_actual][3]) << 4 ) + reconvert(rxd[rxd_actual][4]);

		msg.prio = ( reconvert(rxd[rxd_actual][0]) << 4 ) + reconvert(rxd[rxd_actual][1]);
		
		msg.response = reconvert(rxd[rxd_actual][6]);

		msg.hash =  (((unsigned int) reconvert(rxd[rxd_actual][8])) << 12 ) + ((unsigned int) reconvert(rxd[rxd_actual][9]) << 8 ) 
				 + (((unsigned int) reconvert(rxd[rxd_actual][10])) << 4 ) + ((unsigned int) reconvert(rxd[rxd_actual][11]));

		msg.length = reconvert(rxd[rxd_actual][13]);

		mbc_mcp2515_header_build(&msg,msg.prio,msg.command,msg.response,msg.hash,msg.length);

		msg.data[0] = ( reconvert(rxd[rxd_actual][15]) << 4 ) + reconvert(rxd[rxd_actual][16]);				
		msg.data[1] = ( reconvert(rxd[rxd_actual][18]) << 4 ) + reconvert(rxd[rxd_actual][19]);  			
		msg.data[2] = ( reconvert(rxd[rxd_actual][21]) << 4 ) + reconvert(rxd[rxd_actual][22]);
		msg.data[3] = ( reconvert(rxd[rxd_actual][24]) << 4 ) + reconvert(rxd[rxd_actual][25]);
		msg.data[4] = ( reconvert(rxd[rxd_actual][27]) << 4 ) + reconvert(rxd[rxd_actual][28]);	
		msg.data[5] = ( reconvert(rxd[rxd_actual][30]) << 4 ) + reconvert(rxd[rxd_actual][31]);
		msg.data[6] = ( reconvert(rxd[rxd_actual][33]) << 4 ) + reconvert(rxd[rxd_actual][34]);				
		msg.data[7] = ( reconvert(rxd[rxd_actual][36]) << 4 ) + reconvert(rxd[rxd_actual][37]);		
		
		mbc_mcp2515_send_message(&msg);
		
		if (rxd_actual < 4) 
		{
			rxd_actual++;
		}
		else
		{
		    rxd_actual = 0;
		}

		f_rxd = 0;
	}

	#endif

	return(1);
}

//*******************************************************************************
//* Initialisiere CAN-to-PC-Schnittstelle   				       				*
//*******************************************************************************

unsigned char mbc_rs232_init()
{
	#ifdef _RS232_
	
	UCSR1A |= (1<<U2X1);
	UCSR1B |= (1<<TXCIE1)|(1<<TXEN1)|(1<<RXEN1)|(1<<RXCIE1);   	// USART TX+RX und Interrupt TX+RX einschalten
    UCSR1C |= (1 << UCSZ01) | (1 << UCSZ11);					// Asynchron 8N1 
 
 	UBRR1 = 103;

	f_rs232.init = 1;

	#endif

	return(1);
}

