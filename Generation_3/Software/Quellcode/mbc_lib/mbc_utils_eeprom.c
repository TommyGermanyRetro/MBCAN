//*******************************************************************************
//* Hardware-Funktionen												   			*
//* Funktionen zum Umgang mit dem internen & externen EEPROM					*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils_eeprom.c										*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#include "mbc_lib.h"
#include "mbc_utils_eeprom.h"

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ EEPROM-Funktionen															+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von Variablen													=
//===============================================================================

static uint8_t    EEPROM ee_m_name[MBC_L_NAMEBLOCK];		// Name des Moduls
static uint8_t    EEPROM ee_guid[MBC_L_GUID];				// GUiD
static uint8_t    EEPROM ee_kennung[MBC_L_KN];				// Geraetekennung
static uint8_t    EEPROM ee_db[MBC_L_DB];					// Datenbank

//===============================================================================
//= Definition von externen Funktionen											=
//===============================================================================

//*******************************************************************************
//* Daten aus dem EEPROM auslesen											    *
//*******************************************************************************

void mbc_eeprom_read ( void )
{
	uint16_t index;
	uint8_t *ptr;
		
	// Modulname
	
	ptr = &MBC_NAME;
	
	for ( index = 0; index < MBC_L_NAMEBLOCK; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_m_name[index] );
	}
	
	// GUiD
		
	ptr = &MBC_UiD_1;
		
	for ( index = 0; index < MBC_L_GUID; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_guid[index] );
	}	
	
	// Geraetekennung
	// Wenn noch kein Kenner vergeben wurde dann
	// setze den Kenner auf 0xaaaa und Geraetegruppe auf 0x6d
	
	ptr = &MBC_KN_H;
	
	for ( index = 0; index < MBC_L_KN; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_kennung[index] );
	}
	
	if (*( ptr) == 0xff)  *( ptr) = 0xaa;
	if (*( ptr+1) == 0xff)  *( ptr+1) = 0xaa;
	if (*( ptr+4) == 0xff)  *( ptr+4) = 0x6d;
	
	// Datenbank
	// Wenn noch keine Datenbankanmeldung vorgenommen wurde dann
	// setze die Datenbanknummer auf 0.00
	
	ptr = &MBC_DB;

	for ( index = 0; index < MBC_L_DB; index++ )
	{
		while (!eeprom_is_ready());
		*( ptr + index ) = (uint8_t) eeprom_read_byte ( &ee_db[index] );
		if ( *( ptr + index) == 0xff ) *( ptr + index) = 0x30;
	}
	
}

//*******************************************************************************
//* Daten in das EEPROM schreiben											    *
//*******************************************************************************

void mbc_eeprom_write ( uint8_t block )
{
	uint16_t index;
	uint8_t *ptr;
	
	switch(block)
	{
		case EE_NAME:
		
			// Name des Moduls
			
			ptr = &MBC_NAME;
			
			for ( index = 0; index < MBC_L_NAMEBLOCK; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_m_name[index],*( ptr + index ));
			}
			
		break;
		
		case EE_GUID:

			// GUiD
				
			ptr = &MBC_UiD_1;
				
			for ( index = 0; index < MBC_L_GUID; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_guid[index],*( ptr + index ));
			}
				
		break;

		case EE_KENNUNG:
				
			// Geraetekennung
				
			ptr = &MBC_KN_H;
			
			for ( index = 0; index < MBC_L_KN; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_kennung[index],*( ptr + index ));
			}
			
		break;
		
		case EE_DB:
		
			// Datenbank
		
			ptr = &MBC_DB;
		
			for ( index = 0; index < MBC_L_DB; index++ )
			{
				while (!eeprom_is_ready());
				eeprom_write_byte (&ee_db[index],*( ptr + index ));
			}
		
		break;
		
	}		
}

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ ENDE EEPROM-Funktionen														+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//-------------------------------------------------------------------------------

//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
//+ START BOOT-EEPROM-Funktionen												+
//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

//===============================================================================
//= Definition von internen Funktionen											=
//===============================================================================

static void mcp_boot_cs_high();
static void mcp_boot_cs_low();
static uint8_t mcp_boot_spi_io(uint8_t data);

//*******************************************************************************
//* Sende Byte ueber das SPI-Interface											*
//* data:   	zu uebertragendes Byte											*
//* Return:		empfangenes Byte												*
//*******************************************************************************

static uint8_t mcp_boot_spi_io(uint8_t data)
{	
	SPDR = data;
	while( !( SPSR & (1<<SPIF) ) );
	
	return (SPDR);
}

//*******************************************************************************
//* Setze /CS-Pin auf HIGH entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

static void mcp_boot_cs_high()
{	
	SET(MCP_CS_BOOT);
}

//*******************************************************************************
//* Setze /CS-Pin auf LOW entsprechend des ausgewaehlten Kanals/Bausteins		*
//*******************************************************************************

static void mcp_boot_cs_low()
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