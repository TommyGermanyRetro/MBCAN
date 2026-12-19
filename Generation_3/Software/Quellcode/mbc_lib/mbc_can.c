//*******************************************************************************
//* MCP2515-CAN-Funktionen														*
//* fuer CAN-Interface beim ATMega644-Controller fuer MBCAN			       		*
//* Extended Frame und Maerklin-CAN-Header implementiert						*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_can.c												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-				  										*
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
//* N.C. = Not care																*
//* EXTIDE = Kenner fuer den MCP, dass ein 29-Bit-Header verwendet wird         *
//*																				*
//* CAN-Header des MCP2515 (29-Bit Extended Frame, in vier Bytes)				*
//* SID10...SID0 + N.C. + EXTIDE + N.C. + EID17...EID0	=  32 Bit				*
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
//* N.C.:							 	 0b			  0							*
//* EXTIDE:								 0b			   1						*
//* N.C.:							 	 0b			    0						*
//* EID17...EID16:						 0b              10						*
//* EID15...EID8:						 0b                00000011				*
//* EID7...EID0:						 0b						   00000000    	*
//*																				*
//* MCP-Header:																	*
//* Byte1 = ID 1			 0x00      = 0b00000000								*
//* Byte2 = ID 2			 0xaa	   = 0b		   10101010						*
//* Byte3 = ID 3			 0x03      = 0b                00000011				*
//* Byte4 = ID 4			 0x00	   = 0b                        00000000     *
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_can.h"

#ifdef _mbc_80_
  #include "mbc_pc.h"
#endif

//---------------------------------------------------------------------------
	
//===========================================================================
//= Deklaration Struct zum MCP2515											=
//===========================================================================
	
typedef struct
{
	uint8_t f_can_init;
	uint8_t both_RX[8];

} can_t;

can_t can;

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Definitionsbereich des MCP2515 entsprechend des Datenblatts					+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Timingwerte des MCP2515-Bausteine											=
//===============================================================================

// 250 kBit/s bei 16 MHz

#define CAN_CNF1VALUE			0x81
#define CAN_CNF2VALUE			0xac
#define CAN_CNF3VALUE			0x03

//===============================================================================
//= Buffer-Full-Interrupt des MCP2515-Bausteine									=
//===============================================================================

#define CAN_CANINTEVALUE        ((1<<CAN_RX1IE)|(1<<CAN_RX0IE))

//===============================================================================
//= SPI-Funktionen des MCP2515													=
//===============================================================================

#define CAN_RESET				0xC0
#define	CAN_READ				0x03
#define	CAN_READ_RX_0			0x90
#define	CAN_READ_RX_1			0x94
#define	CAN_WRITE				0x02
#define	CAN_WRITE_TX_0			0x40
#define	CAN_WRITE_TX_1			0x42
#define	CAN_WRITE_TX_2			0x44
#define	CAN_RTS_0				0x81
#define	CAN_RTS_1				0x82
#define	CAN_RTS_2				0x84
#define CAN_READ_STATUS			0xA0
#define	CAN_RX_STATUS			0xB0
#define CAN_OPMOD_NORMAL		0xE0

//===============================================================================
//= SPI-Dummy bei lesendem Zugriff auf den MCP2515								=
//===============================================================================

#define CAN_SPI_DUMMY			0xFF

//===============================================================================
//= Adressen der Register des MCP2515											=
//===============================================================================

#define CAN_BFPCTRL				0x0C
#define CAN_TXRTSCTRL			0x0D
#define CAN_CANSTAT				0x0E
#define CAN_CANCTRL				0x0F
#define CAN_CNF3				0x28
#define CAN_CNF2				0x29
#define CAN_CNF1				0x2A
#define CAN_CANINTE				0x2B
#define CAN_CANINTF				0x2C
#define CAN_RXB0CTRL			0x60
#define CAN_RXB1CTRL			0x70

// MASK und FILTER RX0

#define CAN_RXM0SIDH			0x20
#define CAN_RXM0SIDL			0x21
#define CAN_RXM0EID8			0x22
#define CAN_RXM0EID0			0x23
#define CAN_RXF0SIDH			0x00
#define CAN_RXF0SIDL			0x01
#define CAN_RXF0EID8			0x02
#define CAN_RXF0EID0			0x03
#define CAN_RXF1SIDH			0x04
#define CAN_RXF1SIDL			0x05
#define CAN_RXF1EID8			0x06
#define CAN_RXF1EID0			0x07

// MASK und FILTER RX1

#define CAN_RXM1SIDH			0x24
#define CAN_RXM1SIDL			0x25
#define CAN_RXM1EID8			0x26
#define CAN_RXM1EID0			0x27
#define CAN_RXF2SIDH			0x08
#define CAN_RXF2SIDL			0x09
#define CAN_RXF2EID8			0x0A
#define CAN_RXF2EID0			0x0B
#define CAN_RXF3SIDH			0x10
#define CAN_RXF3SIDL			0x11
#define CAN_RXF3EID8			0x12
#define CAN_RXF3EID0			0x13
#define CAN_RXF4SIDH			0x14
#define CAN_RXF4SIDL			0x15
#define CAN_RXF4EID8			0x16
#define CAN_RXF4EID0			0x17
#define CAN_RXF5SIDH			0x18
#define CAN_RXF5SIDL			0x19
#define CAN_RXF5EID8			0x1A
#define CAN_RXF5EID0			0x1B


//===============================================================================
//= Bitdefinitionen der Register des MCP2515									=
//===============================================================================

// CAN_CANINTE

#define CAN_RX1IE				1
#define CAN_RX0IE				0

// CAN_CANINTF

#define CAN_RX1IF				1
#define CAN_RX0IF				0


// CAN_RXB0CTRL

#define CAN_RXM1				6
#define CAN_RXM0				5
#define CAN_BUKT				2

// CAN_RX_STATUS

#define CAN_RXB1				7
#define CAN_RXB0				6

// Extended Identifier definieren fuer 29-Bit-Header gemaess Maerklin-Vorgaben

#define NC_IDE_NC               0x0008

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ Ende - Definitionsbereich CAN-Nachrichten									+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//===============================================================================
//= Deklaration von internen Funktionen											=
//===============================================================================

static uint8_t mbc_can_spi_io(uint8_t data);
static void mbc_can_cs_high(uint8_t channel);
static void mbc_can_cs_low(uint8_t channel);
static void mbc_can_wr_reg( uint8_t addr, uint8_t data,uint8_t channel );
static uint8_t mbc_can_rd_reg(uint8_t addr,uint8_t channel);
static uint8_t mbc_can_status(uint8_t type,uint8_t channel);

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Sende Byte ueber das SPI-Interface											*
//* data:   	zu uebertragendes Byte											*
//* Return:		empfangenes Byte												*
//*******************************************************************************

static uint8_t mbc_can_spi_io(uint8_t data)
{	
	SPDR = data;
	while( !( SPSR & (1<<SPIF) ) );
	
	return (SPDR);
}

//*******************************************************************************
//* Setze /CS-Pin auf HIGH entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

static void mbc_can_cs_high(uint8_t channel)
{	
	switch (channel)
	{
		case 0:	SET(MCP_CS_CH0);
		break;

		
		#ifdef MCP_CS_CH1

			case 1: SET(MCP_CS_CH1);
			break;
				
		#endif
	}
}

//*******************************************************************************
//* Setze /CS-Pin auf LOW entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

static void mbc_can_cs_low(uint8_t channel)
{	
	switch (channel)
	{
		case 0:	RESET(MCP_CS_CH0);
		break;
		
		#ifdef MCP_CS_CH1

			case 1: RESET(MCP_CS_CH1);
			break;
		
		#endif
	}
}

//*******************************************************************************
//* Beschreibe Register im MCP2515												*
//* addr:   	Registeradresse													*
//* data:     	zu uebertragendes Byte											*
//* channel:	CAN-Kanal														*
//*******************************************************************************

static void mbc_can_wr_reg( uint8_t addr, uint8_t data , uint8_t channel)
{	
	mbc_can_cs_low(channel);
	mbc_can_spi_io(CAN_WRITE);
	mbc_can_spi_io(addr);
	mbc_can_spi_io(data);
	mbc_can_cs_high(channel);
}

//*******************************************************************************
//* Lese Register vom MCP2515													*
//* addr:		Registeradresse													*
//* channel:	CAN-Kanal														*
//* Return:		Registerinhalt													*
//*******************************************************************************

static uint8_t mbc_can_rd_reg(uint8_t addr, uint8_t channel)
{	
	uint8_t data;

	mbc_can_cs_low(channel);
	mbc_can_spi_io(CAN_READ);
	mbc_can_spi_io(addr);
	data = mbc_can_spi_io(CAN_SPI_DUMMY);	
	mbc_can_cs_high(channel);

	return (data);
}

//*******************************************************************************
//* Lese Status vom MCP2515														*
//* type: 			Statustyp													*
//* channel:		CAN-Kanal													*
//* Return:			Status														*
//*******************************************************************************

static uint8_t mbc_can_status(uint8_t type, uint8_t channel)
{	
	uint8_t data;
	
	mbc_can_cs_low(channel);
	mbc_can_spi_io(type);
	data = mbc_can_spi_io(CAN_SPI_DUMMY);
	mbc_can_cs_high(channel);
	
	return (data);
}

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Initialisiere MCP2515														*
//* channel:		CAN-Kanal													*
//* Return:			1 = erfolgreich												*
//*	Falls nicht erfolgreich zeigt das Board dies ueber die Status-LED an		*
//*******************************************************************************

void mbc_can_init(uint8_t channel)
{	
	// MCP2515 per Software Reset zuruecksetzten,
	// danach ist er automatisch im Konfigurationsmodus
	// Danach werden die folgenden Register beschrieben
	//		 CNF1, CNF2, CNF3
	//		 TXRTSCTRL, PIN-Funktionen
	//		 Filter Registers
	//		 Mask Registers
	
	// Aktivieren der /CS-Pins fuer den betroffenen CAN-Baustein

	mbc_can_cs_low(channel);

    // Baustein zuruecksetzen

	mbc_can_spi_io(CAN_RESET);
	
	// Deaktivieren der /CS-Pins fuer den betroffenen CAN-Baustein

	mbc_can_cs_high(channel);
	
	// Warten bis Baustein sich im RESET-Modus befindet
	
	_delay_ms(200);
		
	// Timingwerte einstellen
			
	mbc_can_wr_reg(CAN_CNF1, CAN_CNF1VALUE,channel);
	mbc_can_wr_reg(CAN_CNF2, CAN_CNF2VALUE,channel);
	mbc_can_wr_reg(CAN_CNF3, CAN_CNF3VALUE,channel);
	
	// Aktivieren der Interrupts fuer RX-Buffer 0 und 1
	
	mbc_can_wr_reg(CAN_CANINTE, CAN_CANINTEVALUE,channel);
	
	// Der MCP2515 ist nun vorbereitet. Nun sind noch die Ein-/Ausgaenge
	// zu setzen sowie die Filter zu programmieren

	// TXnRTS Bits als Inputs schalten
	
	mbc_can_wr_reg(CAN_TXRTSCTRL, 0,channel);
	
	// PIN-Funktionen ausschalten
	
    mbc_can_wr_reg(CAN_BFPCTRL, 0,channel);
	
	//mbc_can_wr_reg(CAN_RXF2EID8, 0,channel);
	//mbc_can_wr_reg(CAN_RXF2EID0, 0,channel);
	
	//mbc_can_wr_reg(CAN_RXM1EID8, 0xff,channel);
	//mbc_can_wr_reg(CAN_RXM1EID0, 0xff,channel);

	// Buffer 0,1 :	Alle Nachrichten empfangen, kein Rollover
		
	mbc_can_wr_reg( CAN_RXB0CTRL, (1<<CAN_RXM1) | (1<<CAN_RXM0) , channel); 
	mbc_can_wr_reg( CAN_RXB1CTRL, (1<<CAN_RXM1) | (1<<CAN_RXM0) , channel);
	
	// Testen ob auf die Register zugegriffen wurde
	// => ist der Chip ueberhaupt ansprechbar?
	// Wenn nein, dann gehe in die Endlosschleife
	// und signalisiere dies ueber die Status-LED 

	if (mbc_can_rd_reg(CAN_CNF1,channel) != CAN_CNF1VALUE)
	{
		LED(AUS);
		_delay_ms(500);
		LED(ROT);
		_delay_ms(500);
		LED(AUS);
		_delay_ms(500);
		LED(GRUEN);
		_delay_ms(1000);
	}
	
	// Device zurueck in den normalen Modus versetzten,
	// deaktivieren des Clkout-Pins des MCP2515 und
	// Abbruch aller anstehenden Transaktionen
   
	mbc_can_wr_reg(CAN_CANCTRL, 0,channel);

	// Warte bis der MCP2515 sich im Normalmodus befindet
	
	while ((mbc_can_rd_reg(CAN_CANSTAT,channel) & CAN_OPMOD_NORMAL) != 0);
	
	// Initialisiere CAN-Struktur
	
	for (uint8_t index = 0;index<8;index++)
	{
		can.both_RX[index] = 0;
	}
	
	can.f_can_init = 1;
	
}

//*******************************************************************************
//* Hole CAN-Nachricht vom MCP2515 ab											*
//* msg:   			Datenstruktur mit der CAN-Nachricht							*
//* channel:		CAN-Kanal													*
//* status:         RX-Interrupt-Flags                                          *
//* Return:			0 = fehlgeschlagen											*
//*					1 = erfolgreich												*
//*******************************************************************************

uint8_t mbc_can_get_message(uint8_t *msg, uint8_t channel)
{
	uint8_t addr = 0;
	uint8_t index;
	uint8_t ID1, ID2;
	uint8_t status;
	
	// Nicht initialisiert? Dann gehe zurueck
	
	if (can.f_can_init != 1) return 0;
	
	status = mbc_can_status(CAN_RX_STATUS,channel) & 0xc0;
	
	if ( status == 0x00 )	return 0;
	
		// Bestimme den RX-Buffer, der gueltige Daten enthaelt
		// Daten werden im Polling-Betrieb abgeholt
		// Es wird ein Quasi-FiFo gebildet, welches durch both_RX gesteuert wird
		
		if ( can.both_RX[channel] == 1 )
		{
			addr = CAN_READ_RX_1;
			can.both_RX[channel] = 0;
		}
		else
		{
			if  ( status == 0xc0 ) 
			{
				addr = CAN_READ_RX_0;
				can.both_RX[channel] = 1;
			}
	
			if ( status == 0x80 )
			{
				addr = CAN_READ_RX_1;
			}
	
			if ( status == 0x40 )
			{
				addr = CAN_READ_RX_0;
			}
		}
				
		// Signalisiere Traffic auf dem CAN-Bus
	
		mbc_event_led_traffic ();
	
		// Daten holen starten, dazu MCP ueber /CS aktivieren

		mbc_can_cs_low(channel);
			
		// Adresse des zu lesenden Buffers senden
		
		mbc_can_spi_io(addr);
	
		// ID auslesen
	
		ID1 = mbc_can_spi_io(CAN_SPI_DUMMY);
   		ID2 = mbc_can_spi_io(CAN_SPI_DUMMY);
		msg[HASH_H] = mbc_can_spi_io(CAN_SPI_DUMMY);
   		msg[HASH_L] = mbc_can_spi_io(CAN_SPI_DUMMY);
	   
		// Laenge der Nachricht auslesen

		msg[DLC] = mbc_can_spi_io(CAN_SPI_DUMMY);

		// Daten auslesen
	
		for (index = 0; index < 8; index++)
		{
			if (index<msg[DLC])
			{
				msg[D0+index] = mbc_can_spi_io(CAN_SPI_DUMMY);
			}
			else
			{
				msg[D0+index] = 0;
			}
		}
	
		// Daten holen beenden, dazu MCP ueber /CS deaktivieren
		// Das korrespondierende RX-INT-Flag wird automatisch zurueckgesetzt

		mbc_can_cs_high(channel);
	
		// CAN-Header gemaess Maerklin-Definition zerlegen
	
		msg[PRIO]      = ID1 >> 3;
		msg[CAN_ID]    = ((( ID1 & 0x07) << 5 ) | ( ( ID2 & 0xe0 ) >> 3 ) | ( ID2 & 0x03 ) );
	
	return (1);
}

//*******************************************************************************
//* Sende CAN-Nachricht ueber den MCP2515										*
//* msg:   			Datenstruktur mit der CAN-Nachricht							*
//* channel:		CAN-Kanal													*
//* Return:			0 = fehlgeschlagen											*
//*					1 = erfolgreich												*
//*******************************************************************************

uint8_t mbc_can_send_message(uint8_t *msg, uint8_t channel)
{
	uint8_t addr = 0;
	uint8_t rts = 0;
	uint8_t index;
	uint8_t status = 0xff;
	uint16_t overflow = 0;
	
	// Nicht initialisiert? Dann gehe zurueck
		
	if (can.f_can_init != 1) return (0);
	
	// Warte bis TX0-Buffer frei ist 
	// Es wird nur der TX0-Buffer genutzt
	// Wenn es keinen weiteren Teilnehmer am Bus gibt stoppe
	// Datenübertragung

	while ( !BitIsClear(status, 2) && ( overflow < 300 ) ) 
	{
		status = mbc_can_status(CAN_READ_STATUS,channel);
		overflow++;
	}
	
	if ( overflow == 300 ) return (0);
		
	addr = CAN_WRITE_TX_0;
	rts = CAN_RTS_0;

	// CAN-Header gemaess Maerklin-Definition zusammensetzen
	
	uint16_t ID = (uint16_t) msg[PRIO] << 11;
	ID |= (((uint16_t) msg[CAN_ID]) & 0x00fc) << 3;
	ID |= NC_IDE_NC;
	ID |= (((uint16_t) msg[CAN_ID]) & 0x0003);
	uint8_t ID1 = (uint8_t) ((ID & 0xff00) >> 8);
	uint8_t ID2 = (uint8_t) (ID & 0x00ff);
	uint8_t ID3 = msg[HASH_H];
	uint8_t ID4 = msg[HASH_L];

	// Signalisiere Traffic auf dem CAN-Bus
	
	mbc_event_led_traffic ();
	
	// Daten senden starten, dazu MCP ueber /CS aktivieren
		
	mbc_can_cs_low(channel);
	
	// Daten an einen freien TX-Buffer uebergeben
	
	mbc_can_spi_io(addr);
	
	// Identifier uebertragen

	mbc_can_spi_io(ID1);
	mbc_can_spi_io(ID2);
	mbc_can_spi_io(ID3);
	mbc_can_spi_io(ID4);

	// Laenge uebertragen

	mbc_can_spi_io(msg[DLC]);
		
	// Daten uebertragen
	
	for ( index = 0; index < msg[DLC]; index++ ) 
	{	
		mbc_can_spi_io( msg[D0+index] );
	}
	
	// Daten senden beenden, dazu MCP ueber /CS deaktivieren
	
	mbc_can_cs_high(channel);
	
	// Warten, bis MCP2515 Infos verarbeitet hat

	_delay_us(1);
	
	// CAN Nachricht verschicken	
	// Starte Uebergabe mit /CS
	
	mbc_can_cs_low(channel);
	
	// Gebe Sendebefehl

	mbc_can_spi_io( rts );
	
	// Nehme /CS zurueck

	mbc_can_cs_high(channel);
	
    return (1);
}

//-------------------------------------------------------------------------------






