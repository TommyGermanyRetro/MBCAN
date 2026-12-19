//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktionen zum Umgang mit der AVR-internen SPI								*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_spi.c											*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_utils_spi.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ SPI-Funktionen																+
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

	// Aktiviere den Pin fuer das /CS-Signal zum CAN-Baustein 0 und setze ihn auf HIGH-Potential

	SET(MCP_CS_CH0);
	SET_OUTPUT(MCP_CS_CH0);

	// Aktiviere den Pin fuer das /CS-Signal zum CAN-Baustein 1 und setze ihn auf HIGH-Potential wenn vorhanden

	#ifdef MCP_CS_CH1

		SET_OUTPUT(MCP_CS_CH1);
		SET(MCP_CS_CH1);

	#endif

	// SPI-Register auf Master, SPI Enabled und Frequenz auf 8 MHz einstellen
	
	SPCR = (1<<SPE) | (1<<MSTR);
	SPSR = (1<<SPI2X);
		
	// Lese den Status um eventuell anstehende Flags zu loeschen
		
	uint8_t status = SPSR;
	
	return (status);
	
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE SPI-Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------