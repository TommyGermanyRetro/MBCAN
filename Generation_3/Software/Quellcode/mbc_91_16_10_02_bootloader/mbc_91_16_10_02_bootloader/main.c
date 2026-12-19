//*******************************************************************************
//* Bootloaderprogramm fuer das MBCAN-System									*
//*******************************************************************************
//* Hauptprogramm																*
//*******************************************************************************
//* Version:			V1.00													*
//* Hardware:			ab 01.01.2015											*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			main.c											        *
//* Erstelldatum:		30.07.2017				  								*
//* Aenderungen:		28.01.2018  -  LED-Anzeige optimiert					*
//*						24.02.2020  -  Angepasst auf mbc_80_17_02_01			*
//*******************************************************************************
//* Basiert auf dem Bootloader von https://www.mikrocontroller.net				*
//*******************************************************************************

#include <string.h>
#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/boot.h>
#include <util/delay.h>
#include <stdio.h>
#include "mbc_defs.h"

//*******************************************************************************
//* Starte BOOT-Loader aus dem Hauptprogramm heraus                             *
//* Achtung Falle: Hier Word-Adresse                                            *
//* Folgende Bits sind in der FUSE-Einstellung zu aendern                       *
//*                                                                             * 
//* BOOTSZ1  BOOTSZ0  Boot-Size  Boot-Reset                                     *
//*    1		1	  512 words     0x7E00                                      *
//*    1        0     1024 words    0x7C00                                      *
//*    0        1     2048 words    0x7800	-> aktueller Bootloader             *
//*    0        0     4096 words    0x7000                                      *
//*                                                                             * 
//* Der Aufruf des Bootloaders erfolgt entweder ueber einen Hardreset           *
//* oder ueber einen Funktionsaufruf:                                           *
//*                                                                             *
//* void (*bootloader)( void ) =  0x7800;                                       *
//* bootloader();                                                               *
//*                                                                             *
//*******************************************************************************
//* Fuer den Bootloader sind dann folgende Einstellungen vorzunehmen:           *
//* Als erstes öffnen wir die Projekteinstellungen (Menü                        *
//* Project/Configuration Options) und tragen die richtige Taktfrequenz ein     *
//* Danach gehen wir zum Reiter Custom Options. Dort klicken wir auf Linker     *
//* Options Miscellaneous und geben dann im Textfeld daneben Ttext=             *
//* 0xf000 ein. Hier ist die Byte-Adresse gemeint, also Boot-Reset x 2          *
//* Der Ruecksprung auf den die Startadresse kann nicht durch einen             *
//* Hardreset sondern nur durch einen Softwaresprung erfolgen:				    *
//*                                                                             *
//* void (*start)( void ) = 0x0000;											    *
//* start();                                                                    *
//*                                                                             *
//*******************************************************************************
//* Beim erstmaligen Programmieren ueber die ISP muessen der Bootloader         *
//* und die Ur-Firmware manuell gelinkt werden.                                 *
//* Hierzu eines der beiden HEX-Files mit dem Texteditor oeffnen und die        *
//* letzte Zeile loeschen:													    *
//* :00000001FF																    *
//* Dann das zweite HEX-File komplett einfuegen. Fertig. Jetzt kann der		    *
//* ATMEL programmiert werden.												    *
//*******************************************************************************

//-------------------------------------------------------------------------------

//===========================================================================
//= CPU-Takt																=
//===========================================================================

#ifndef F_CPU
	#define F_CPU  16000000UL
#endif

//===========================================================================
//= Hilfsfunktionen fuer Datenrichtungen der Ports 							=
//===========================================================================

// Jeweils zwei Preprozessordurchlaeufe notwendig, da x in der Regel ein
// Argumentepaar Port,Pin ist, was aber erst beim zweiten Durchlauf erkannt
// wird. Dadurch wird sowohl der Port als auch dessen Pin je nach
// Prozessortyp einfach anpassbar
// Beispiel:  LED ist definert als B,1  ->  x = B,1   ->   PORTB und Pin 1

#define	SET_OUTPUT(x)				SET_OUTPUT2(x)
#define	SET_OUTPUT2(x,y)			DDR(x) |= (1<<y)
#define	SET_INPUT(x)				SET_INPUT2(x)
#define	SET_INPUT2(x,y)				DDR(x) &= ~(1<<y)
#define	DDR(x)						_ddr2(x)
#define	_ddr2(x)					DDR ## x

//===========================================================================
//= Hilfsfunktionen zum Setzen/Ruecksetzen/Lesen von Pins					=
//===========================================================================

// Jeweils zwei Preprozessordurchlaeufe notwendig, da x in der Regel ein
// Argumentepaar Port,Pin ist, was aber erst beim zweiten Durchlauf erkannt
// wird. Dadurch wird sowohl der Port als auch dessen Pin je nach
// Prozessortyp einfach anpassbar.
// Beispiel:  LED ist definiert als B,1  ->  x = B,1   ->   PORTB und Pin 1

#define	RESET(x)					RESET2(x)
#define	RESET2(x,y)					PORT(x) &= ~(1<<y)
#define	SET(x)						SET2(x)
#define	SET2(x,y)					PORT(x) |= (1<<y)
#define GET(x)						GET2(x)
#define GET2(x,y)					( ( PIN(x) & (1<<y) ) >> y )
#define PIN(x)						_pin2(x)
#define _pin2(x)					PIN ## x
#define PORT(x)						_port2(x)
#define	_port2(x)					PORT ## x

//===========================================================================
//= Deklaration von Keywords und Makros zu LEDS								=
//===========================================================================

#define LEDGRN			LEDPORT,LEDPINGRN
#define LEDROT			LEDPORT,LEDPINROT

#define LEDPINS         ((1<<LEDPINGRN)|(1<<LEDPINROT))
#define NON_LEDPINS     ~LEDPINS

#define AUS				0x00
#define LA              AUS
#define EIN				(1<<LEDPINGRN)
#define GRUEN  			EIN
#define LG				GRUEN
#define ROT    			(1<<LEDPINROT)
#define LR              ROT
#define ORANGE 			((1<<LEDPINGRN)|(1<<LEDPINROT))
#define LO				ORANGE

#define LED(x)			(LEDPORTHOST = (LEDPORTHOST & NON_LEDPINS) | x)

//===============================================================================
//= BOOT-Loader-Variablen initialisieren									    =
//===============================================================================

// Hex-Datei Zeilenstartzeichen

#define START_SIGN				':'		

// Zustände des Bootloader-Programms

#define BOOT_STATE_EXIT	        0
#define BOOT_STATE_PARSER       1

// Zustände des Hex-File-Parsers

#define PARSER_STATE_START      0
#define PARSER_STATE_SIZE       1
#define PARSER_STATE_ADDRESS    2
#define PARSER_STATE_TYPE       3
#define PARSER_STATE_DATA       4
#define PARSER_STATE_CHECKSUM   5
#define PARSER_STATE_ERROR      6

// BOOT-Array-PAGE-Size		Groesse der EEPROM-PAGE

#define MBC_BOOT_PGSZ       256
#define MCP_BOOT_WREN		0x06
#define MCP_BOOT_WRDI		0x04
#define MCP_BOOT_RDSR		0x05
#define MCP_BOOT_WRSR		0x01
#define MCP_BOOT_READ		0x03
#define MCP_BOOT_WRITE		0x02

//-------------------------------------------------------------------------------

//*******************************************************************************
//* EEPROM-Speicher des ATMEGA programmieren								    *
//* page: PAGE die geschrieben werden soll										*
//* *buf: PAGE-Inhalt der geschrieben werden soll								*
//*******************************************************************************

void program_page (uint32_t page, uint8_t *buf)
{
	uint16_t i;
	uint8_t sreg;

	// Sichere Register
	
	sreg = SREG;

	// Disable interrupts
	
	cli();

	eeprom_busy_wait ();

	boot_page_erase (page);

	// Wait until the memory is erased.

	boot_spm_busy_wait ();      

	for (i=0; i<SPM_PAGESIZE; i+=2)
	{
		// Set up little-endian word.

		uint16_t w = *buf++;
		w += (*buf++) << 8;
		
		boot_page_fill (page + i, w);
	}

	// Store buffer in flash page.

	boot_page_write (page);     

	// Wait until the memory is written.

	boot_spm_busy_wait();      

	// Reenable RWW-section again. We need this if we want to jump back
	// to the application after bootloading.

	boot_rww_enable ();

	// Re-enable interrupts (if they were ever enabled).

	SREG = sreg;
}

//*******************************************************************************
//* Wandle Hex in Dezimalnummer um       										*
//* *ascii:		Buffer mit ASCII-Werten											*
//* Return:		Umgewandelter Wert auf Dezimalbasis								*
//*******************************************************************************

uint16_t mbc_hex2num (const uint8_t *ascii, uint8_t num)
{
	uint8_t  i;
	uint16_t val = 0;

	for (i=0; i<num; i++)
	{
		uint8_t c = ascii[i];
		
		/* Hex-Ziffer auf ihren Wert abbilden */

		if (c >= '0' && c <= '9')            c -= '0';
		else if (c >= 'A' && c <= 'F')       c -= 'A' - 10;
		else if (c >= 'a' && c <= 'f')       c -= 'a' - 10;
		
		val = 16 * val + c;
	}
	
	return val;
}	


//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE - Hilfsfunktionen    													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//*******************************************************************************
//* Initialisiere SPI-Softwareinterface											*
//* Abhaengig von der Anzahl der SPI-Bausteine werden die /CS-Leitungen			*
//* konfiguriert																*
//*******************************************************************************

uint8_t mbc_spi_init(void)
{
	// Aktivieren der Pins fuer das SPI Interface
	// In der Grundanwendung ist der einzige Baustein MCP_CS_CH0
	
	RESET(SPI_SCK);
	RESET(SPI_MOSI);
	RESET(SPI_MISO);
	
	SET_OUTPUT(SPI_SCK);
	SET_OUTPUT(SPI_MOSI);
	SET_INPUT(SPI_MISO);
	
	// Aktiviere den Pin fuer das /CS-Signal zum BOOT-EEPROM und setze ihn auf HIGH-Potential
	
	SET_OUTPUT(MCP_CS_BOOT);
	SET(MCP_CS_BOOT);
	
	// Aktiviere den Pin fuer das /CS-Signal zum CAN-Controller MBCAN-Bus und setze ihn auf HIGH-Potential
		
	SET_OUTPUT(MCP_CS_CH0);
	SET(MCP_CS_CH0);
	
	// SPI-Register auf Master, SPI Enabled und Frequenz auf 8 MHz einstellen
	
	SPCR = (1<<SPE) | (1<<MSTR);
	SPSR = (1<<SPI2X);
		
	// Lese den Status um eventuell anstehende Flags zu loeschen
		
	uint8_t status = SPSR;
	
	return (status);
	
}

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START BOOT-EEPROM-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

void mcp_boot_cs_high();
void mcp_boot_cs_low();
uint8_t mcp_boot_spi_io(uint8_t data);
void mbc_boot_read(uint8_t *buffer, uint16_t page);
void mbc_boot_write(uint8_t *buffer, uint16_t page);

//*******************************************************************************
//* Sende Byte ueber das SPI-Interface											*
//* data:   	zu uebertragendes Byte											*
//* Return:		empfangenes Byte												*
//*******************************************************************************

uint8_t mcp_boot_spi_io(uint8_t data)
{	
	SPDR = data;
	while( !( SPSR & (1<<SPIF) ) );
	
	return (SPDR);
}

//*******************************************************************************
//* Setze /CS-Pin auf HIGH entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

void mcp_boot_cs_high()
{	
	SET(MCP_CS_BOOT);
}

//*******************************************************************************
//* Setze /CS-Pin auf LOW entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

void mcp_boot_cs_low()
{	
	RESET(MCP_CS_BOOT);
}

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Lese Buffer in der Groesse der jeweiligen PAGE aus dem EEPROM				*
//* buffer[]: Datenbuffer														*
//* page: Speicherseite															*
//*******************************************************************************

void mbc_boot_read(uint8_t *buffer, uint16_t page)
{
	// Bestimme Startadresse
	
	uint32_t adresse = MBC_BOOT_PGSZ * page;
	
	// Setze /CS auf LOW

	mcp_boot_cs_low();

	// Sage dem EEPROM, dass eine READ-Operation folgt

	mcp_boot_spi_io(MCP_BOOT_READ);		
	
	// Uebertrage Adresse			

	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x00ff0000 ) >> 16 ) );	//send MSByte address first
	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x0000ff00 ) >> 8 ) );
	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x000000ff ) ) );			//send LSByte address last

	// Lese Daten aus der angegebenen Page aus

	for (uint16_t index = 0; index < MBC_BOOT_PGSZ; index++)
	{
		*( buffer + index ) = mcp_boot_spi_io(0xff);
	}

	// Setze /CS wieder auf HIGH

	mcp_boot_cs_high(); 

	_delay_ms(50);

}

//*******************************************************************************
//* Schreibe Buffer in der Groesse der jeweiligen PAGE in das EEPROM			*
//* buffer[]: Datenbuffer														*
//* page: Speicherseite															*
//*******************************************************************************

void mbc_boot_write(uint8_t *buffer, uint16_t page)
{
	// Bestimme Startadresse
	
	uint32_t adresse = MBC_BOOT_PGSZ * page;

	// Setze /CS auf LOW
	
	mcp_boot_cs_low();

	// Sage dem EEPROM, dass eine WRITE-Operation folgen soll

	mcp_boot_spi_io(MCP_BOOT_WREN); //write enable

	// Setze /CS auf HIGH

	mcp_boot_cs_high();

	// Warte 10ms

	_delay_ms(10);

	// Setze /CS auf LOW

	mcp_boot_cs_low();

	// Sage dem EEPROM, dass eine WRITE-Operation folgt

	mcp_boot_spi_io(MCP_BOOT_WRITE); //write instruction

	// Uebertrage Adresse

	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x00ff0000 ) >> 16 ) );	//send MSByte address first
	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x0000ff00 ) >> 8 ) );		
	mcp_boot_spi_io( (uint8_t) ( ( adresse & 0x000000ff ) ) );			//send LSByte address last
	
	// Schreibe den gesamten Block 

	for (uint16_t index = 0; index < MBC_BOOT_PGSZ ; index++)
	{
		mcp_boot_spi_io(* ( buffer + index )); 
	}

	// Setze /CS auf HIGH

	mcp_boot_cs_high();

	_delay_ms(50);

}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE BOOT-EEPROM-Funktionen													+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++



//-------------------------------------------------------------------------------

//*******************************************************************************
//*  Hauptprogramm																*
//*******************************************************************************

int main()
{
	//===========================================================================
	//= BOOT-EEPROM-Variablen initialisieren									=
	//===========================================================================

	uint16_t boot_step = 0;				 // Schrittindex in der PAGE
	uint16_t boot_page = 0;				 // PAGE-Zaehler
	uint8_t	boot_buffer [MBC_BOOT_PGSZ]; // PAGE-Speicher
	uint8_t boot_status = 0;			 // Schleifenindex

	//===========================================================================
	//= BOOT-Loaderautomaten initialisieren										=
	//===========================================================================

	uint16_t c;							 // Empfangenes Zeichen + Statuscode
	uint16_t hex_addr;					 // Intel-HEX Zieladresse
	uint16_t flash_page;				 // Zu schreibende Flash-Page
	uint16_t hex_check;					 // Intel-HEX Checksumme zum Überprüfen des Daten
	uint16_t flash_cnt;					 // Positions zum Schreiben in der Datenpuffer
	uint8_t temp;						 // temporäre Variable
	uint8_t boot_state;					 // Flag zum steuern des Programmiermodus
	uint8_t parser_state;				 // Empfangszustandssteuerung
	uint8_t flash_page_flag;			 // Flag zum ermitteln einer neuen Flash-Page
	uint8_t flash_data[SPM_PAGESIZE];	 // Datenpuffer für die Hexdaten
	uint8_t hex_cnt;					 // Position zum Schreiben in den HEX-Puffer
	uint8_t hex_buffer[5];				 // Puffer für die Umwandlung der ASCII in Binaerdaten
	uint8_t hex_size;					 // Intel-HEX Datenlaenge
	uint8_t hex_data_cnt;				 // Zaehler für die empfangenen HEX-Daten einer Zeile
	uint8_t hex_type;					 // Intel-HEX Recordtype
	uint8_t hex_checksum;				 // empfangene HEX-Checksumme
	
	void (*start)( void ) = 0x0000;		 // Funktionspointer auf 0x0000
	
	// Fuellen der Puffer mit definierten Werten

	memset(hex_buffer, 0x00, sizeof(hex_buffer));
	memset(flash_data, 0xFF, sizeof(flash_data));

	// Interruptfreigaben Timer zuruecknehmen
	// Ist wichtig, wenn der Bootloader aus der Firmware aufgerufen wird

	TIMSK0 = 0;
	TIMSK1 = 0;
	TIMSK2 = 0;

	// Interrupt Vektoren verbiegen 
	temp = MCUCR;
	MCUCR = temp | (1<<IVCE);
	MCUCR = temp | (1<<IVSEL);

	// Initialisiere SPI-Schnittstelle

	mbc_spi_init();

	// LED initialisieren
		
	SET_OUTPUT(LEDGRN);
	RESET(LEDGRN);
	SET_OUTPUT(LEDROT);
	RESET(LEDROT);
	
	// Aktivieren der Interrupts

	sei();

    // Hole BOOT-EEPROM-Page 0 und schaue nach, ob eine Firmware zur Verfuegung steht

	mbc_boot_read(&boot_buffer[0],0);
		 
	// Wenn nein, dann mache mit der aktuellen Applikation an Adresse 0x000000 weiter 

	if ( (boot_buffer[0] != 0xaa) ) 
	{
		// LED-Anzeige, dass das bestehende Programm ausgefuehrt wird
		// Wird signalisiert durch 1-maliges orangenes Blinken
							
		LED(AUS);
		_delay_ms(500);
		LED(ORANGE);
		_delay_ms(500);
		LED(AUS);
		_delay_ms(1000);

		// Interrupts sperren
		
		cli();

		// Interrupt Vektoren wieder gerade biegen
	
		temp = MCUCR;
		MCUCR = temp | (1<<IVCE);
		MCUCR = temp & ~(1<<IVSEL);

		// Softreset durchfuehren. Das Programm wird dann an der Adresse 0x0000 gestartet

		start();
	}

	// Es liegt also eine neue Firmware vor. Die Programmierung wird als Automat
	// ausgefuehrt. Pruefe zunaechst, ob die Firmware eine gueltiges Format hat (Checksumme).
	// Wenn nein, dann starte das vorhandene Programm, welches sich im Modul-PROM befindet.
	// Wenn ja, dann durchlaufe die Schleife noch einmal und schreibe die Firmware.
	// Danach starte das aktualisierte Programm.

	// LED-Anzeige, dass das ein Firmware-Upgrade-Probelauf ausgefuehrt wird
	// Wird signalisiert durch 2-maliges orangenes Blinken

	LED(AUS);
	_delay_ms(500);
	LED(ORANGE);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(500);
	LED(ORANGE);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(1000);

	do 
	{
		// Setze Automaten zurueck

		c = 0;
		hex_addr = 0;
		flash_page = 0;
		hex_check = 0;
		flash_cnt = 0;
		boot_state = BOOT_STATE_PARSER;
		parser_state = PARSER_STATE_START;
		flash_page_flag = 1;
		hex_cnt = 0;
		hex_size = 0;
		hex_data_cnt = 0;
		hex_type = 0;
		hex_checksum=0;
		boot_page = 1;
	
		do 
		{
			// Setze Schrittzaehler des BOOT-EEPROMS zurueck

			boot_step = 0;

			// Hole BOOT-EEPROM-Page

			mbc_boot_read(boot_buffer,boot_page);

			_delay_ms(10);

			do
			{
				// Hole Daten aus dem BOOT-EEPROM-Buffer
			
				c = boot_buffer[boot_step];

				LED(GRUEN);
				_delay_ms(1);
				LED(AUS);

				// Programmzustand: Parser 

				switch(parser_state)
				{
					// Warte auf Zeilen-Startzeichen 

					case PARSER_STATE_START:

						if((uint8_t)c == START_SIGN)
						{
							parser_state = PARSER_STATE_SIZE;
							hex_cnt = 0;
							hex_check = 0;
						}

					break;

					// Parse Datengröße 

					case PARSER_STATE_SIZE:

						hex_buffer[hex_cnt++] = (uint8_t)c;

						if(hex_cnt == 2)
						{
							parser_state = PARSER_STATE_ADDRESS;
							hex_cnt = 0;
							hex_size = (uint8_t)mbc_hex2num(hex_buffer, 2);
							hex_check += hex_size;
						}
				
					break;

					// Parse Zieladresse 

					case PARSER_STATE_ADDRESS:

						hex_buffer[hex_cnt++] = (uint8_t)c;

						if(hex_cnt == 4)
						{
							parser_state = PARSER_STATE_TYPE;
							hex_cnt = 0;
							hex_addr = mbc_hex2num(hex_buffer, 4);
							hex_check += (uint8_t) hex_addr;
							hex_check += (uint8_t) (hex_addr >> 8);

							if(flash_page_flag)
							{
								flash_page = hex_addr - hex_addr % SPM_PAGESIZE;
								flash_page_flag = 0;
							}
						}
						
					break;

					// Parse Zeilentyp 

					case PARSER_STATE_TYPE:

						hex_buffer[hex_cnt++] = (uint8_t)c;

						if(hex_cnt == 2)
						{
							hex_cnt = 0;
							hex_data_cnt = 0;
							hex_type = (uint8_t)mbc_hex2num(hex_buffer, 2);
							hex_check += hex_type;

							switch(hex_type)
							{
								case 0: parser_state = PARSER_STATE_DATA; break;
								case 1: parser_state = PARSER_STATE_CHECKSUM; break;
								default: parser_state = PARSER_STATE_DATA; break;
							}
						}
					
					break;
						
					// Parse Flash-Daten 

					case PARSER_STATE_DATA:

						hex_buffer[hex_cnt++] = (uint8_t)c;

						if(hex_cnt == 2)
						{
							hex_cnt = 0;
							flash_data[flash_cnt] = (uint8_t)mbc_hex2num(hex_buffer, 2);
							hex_check += flash_data[flash_cnt];
							flash_cnt++;
							hex_data_cnt++;

							if(hex_data_cnt == hex_size)
							{
								parser_state = PARSER_STATE_CHECKSUM;
								hex_data_cnt=0;
								hex_cnt = 0;
							}

							// Puffer voll -> schreibe Page 

							if(flash_cnt == SPM_PAGESIZE)
							{
								_delay_ms(100);

								// Schreibe nur, wenn es sich nicht um den Prueflauf handelt

								if (boot_status == 1) program_page((uint16_t)flash_page, flash_data);

								memset(flash_data, 0xFF, sizeof(flash_data));
								flash_cnt = 0;
								flash_page_flag = 1;
							}
						}
					
					break;

					// Parse Checksumme 

					case PARSER_STATE_CHECKSUM:

						hex_buffer[hex_cnt++] = (uint8_t)c;

						if(hex_cnt == 2)
						{
							hex_checksum = (uint8_t)mbc_hex2num(hex_buffer, 2);
							hex_check += hex_checksum;
							hex_check &= 0x00FF;

							// Dateiende -> schreibe Restdaten 

							if(hex_type == 1)
							{
								_delay_ms(100);

								// Schreibe nur, wenn es sich nicht um den Prueflauf handelt

								if (boot_status == 1) program_page((uint16_t)flash_page, flash_data);

								boot_state = BOOT_STATE_EXIT;
							}

							// Überprüfe Checksumme -> muss '0' sein 

							if(hex_check == 0)
							{
								parser_state = PARSER_STATE_START;
							}
							else 
							{
								parser_state = PARSER_STATE_ERROR;
							}
						}
					
					break;

					// Parserfehler (falsche Checksumme)
					// Die Programmierung wird abgebrochen, wenn die Pruefung eine fehlerhafte
					// HEX-Sequenz enthaelt und das bestehende Programm wird ausgefuehrt.
					// Sollte bei der Programmierung ein Fehler aufgetreten, dann wird das Modul gestoppt
					// und mit einer roten Dauer-LED der Zustand angezeigt. Das Modul muss dann
					// ueber die ISP-Schnittstelle neu aufgesetzt werden.

					case PARSER_STATE_ERROR:

						if (boot_status == 0)
						{
						    // Setze BOOT-EEPROM PAGE 0 zurueck, so dass kein erneutes Flashen
						    // beim naechsten Start des Moduls ausgeloest wird

						    for ( boot_step = 0; boot_step < MBC_BOOT_PGSZ; boot_step++)
						    {
							   	boot_buffer[boot_step] = 0xbb;
						    }

							mbc_boot_write(boot_buffer,0);
							
							// LED-Anzeige, dass das bestehende Programm ausgefuehrt wird, da
							// das HEX-File im EEPROM einen Fehler hat
							// Wird signalisiert durch 5-maliges rotes Blinken
						     
							LED(AUS);
							_delay_ms(500);
							LED(ROT);
							_delay_ms(500);
							LED(AUS);
							_delay_ms(500);
							LED(ROT);
							_delay_ms(500);
							LED(AUS);
							_delay_ms(500);
							LED(ROT);
							_delay_ms(500);
							LED(AUS);
							_delay_ms(500);
							LED(ROT);
							_delay_ms(500);
							LED(AUS);
							_delay_ms(500);
							LED(ROT);
							_delay_ms(500);
							LED(AUS);
							_delay_ms(1000);

						     // Interrupts sperren
						     
						     cli();

							  // Interrupt Vektoren wieder gerade biegen

						     temp = MCUCR;
						     MCUCR = temp | (1<<IVCE);
						     MCUCR = temp & ~(1<<IVSEL);

						     // Softreset durchfuehren. Das Programm wird dann an der Adresse 0x0000 gestartet

						     start();
						}
						else
						{
							// LED-Anzeige, dass das Programm hat einen schwerwiegenden Fehler oder der Speicher ist defekt
							// Wird signalisiert durch konstantes rotes Blinken
							
							// Setze BOOT-EEPROM PAGE 0 zurueck, so dass kein erneutes Flashen
							// beim naechsten Start des Moduls ausgeloest wird
							
							while(1)
							{
								LED(AUS);
								_delay_ms(500);
								LED(ROT);
								_delay_ms(500);
							}
							
						}
	
					break;

					default:
					break;
				}

				// Erhoehe Schritt in der aktuelle PAGE
			
				boot_step++;
			}
			while( ( boot_step < MBC_BOOT_PGSZ ) & ( boot_state!=BOOT_STATE_EXIT ) );

			// Erhoehe PAGE

			boot_page++;

		} 
		while (boot_state!=BOOT_STATE_EXIT);

		boot_status ++;

		// Nach dem erfolgreichen Probelauf die LED-Anzeige aendern
		// in scharfes Schreiben in das EEPROM

		if (boot_status == 1)
		{
			LED(AUS);
			_delay_ms(500);
			LED(ORANGE);
			_delay_ms(500);
			LED(AUS);
			_delay_ms(500);
			LED(ORANGE);
			_delay_ms(500);
			LED(AUS);
			_delay_ms(500);
			LED(ORANGE);
			_delay_ms(500);
			LED(AUS);
			_delay_ms(1000);
		}

	} while (boot_status!=2);
	
	// Setze BOOT-EEPROM PAGE 0 zurueck, so dass kein erneutes Flashen
	// beim naechsten Start des Moduls ausgeloest wird

	for ( boot_step = 0; boot_step < MBC_BOOT_PGSZ; boot_step++)
	{
		boot_buffer[boot_step] = 0xbb;
	}

	mbc_boot_write(boot_buffer,0);

	// LED-Anzeige, dass das neue Programm ausgefuehrt wird
	// Wird signalisiert durch 5-maliges gruenes Blinken

	LED(AUS);
	_delay_ms(500);
	LED(GRUEN);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(500);
	LED(GRUEN);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(500);
	LED(GRUEN);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(500);
	LED(GRUEN);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(500);
	LED(GRUEN);
	_delay_ms(500);
	LED(AUS);
	_delay_ms(1000);

	// Interrupts sperren

	cli();
	
	// Interrupt Vektoren wieder gerade biegen

	temp = MCUCR;
	MCUCR = temp | (1<<IVCE);
	MCUCR = temp & ~(1<<IVSEL);
	
	// Softreset durchfuehren. Das Programm wird dann an der Adresse 0x0000 gestartet

	start();

	return 0;
}

//-------------------------------------------------------------------------------
