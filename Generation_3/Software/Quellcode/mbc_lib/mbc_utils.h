//*******************************************************************************
//* HEADER																		*
//* Hardware-Funktionen												   			*
//* Funktion zum Umgang mit den AVR-internen Hardwarekomponenten				*
//* sowie des externen SPI-EEPROMS												*
//*******************************************************************************
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_utils.h												*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		-/-														*
//*******************************************************************************

#ifndef _mbc_utils_h_

	#define _mbc_utils_h_   1

	#include "mbc_utils_makros.h"
	#include "mbc_utils_adc.h"
	#include "mbc_utils_ds1812.h"
	#include "mbc_utils_status.h"
	#include "mbc_utils_spi.h"
	#include "mbc_utils_eeprom.h"
	
	//---------------------------------------------------------------------------

	//===========================================================================
	//= Systemarray mit Parametern zum Zustand									=
	//===========================================================================

	// MBC_ARRAY_START			Start des belegten Systemarrays
	
	#define MBC_ARRAY_START     1										

	// MBC_ALLG_START			Start des Allgemeinblocks

	#define MBC_ALLG_START		MBC_ARRAY_START							

	// MBC_INFO_START			Start des Neuanmeldeblocks

	#define MBC_INFO_START		MBC_ARRAY_START	
	
	// MBC_L_SNR				Laenge der Seriennummer
	// MBC_S_SNR				Index Start Seriennummer
	// MBC_SNR					Seriennummer						

	#define MBC_L_SNR			8									
	#define MBC_S_SNR			MBC_ARRAY_START						
	#define MBC_SNR				modul.sys_array[MBC_S_SNR]	
	
	// MBC_L_ART				Laenge der Artikelnummer
	// MBC_S_ART				Index Start Artikelnummer
	// MBC_ART_1				Artikelnummer Byte 4
	// MBC_ART_2				Artikelnummer Byte 3
	// MBC_ART_3				Artikelnummer Byte 2
	// MBC_ART_4				Artikelnummer Byte 1			

	#define MBC_L_ART			4							
	#define MBC_S_ART			(MBC_L_SNR + MBC_S_SNR)		
	#define MBC_ART_1			modul.sys_array[MBC_S_ART]		
	#define MBC_ART_2			modul.sys_array[MBC_S_ART + 1]	
	#define MBC_ART_3			modul.sys_array[MBC_S_ART + 2]
	#define MBC_ART_4			modul.sys_array[MBC_S_ART + 3]	

	// MBC_L_SW					Laenge Softwareversion
	// MBC_S_SW					Index Start Softwareversion
	// MBC_SW_1					Softwareversion Byte 3
	// MBC_SW_2					Softwareversion Byte 2
	// MBC_SW_3					Softwareversion Byte 1

	#define MBC_L_SW			3						
	#define MBC_S_SW			(MBC_L_ART + MBC_S_ART)		
	#define MBC_SW_1			modul.sys_array[MBC_S_SW]			
	#define MBC_SW_2			modul.sys_array[MBC_S_SW + 1]		
	#define MBC_SW_3			modul.sys_array[MBC_S_SW + 2]		

	// MBC_L_HW					Laenge Hardwareversion
	// MBC_S_HW					Index Start Hardwareversion
	// MBC_HW_1					Hardwareversion Byte 6
	// MBC_HW_2					Hardwareversion Byte 5
	// MBC_HW_3					Hardwareversion Byte 4
	// MBC_HW_4					Hardwareversion Byte 3
	// MBC_HW_5					Hardwareversion Byte 2
	// MBC_HW_6					Hardwareversion Byte 1

	#define MBC_L_HW			6						
	#define MBC_S_HW			(MBC_L_SW + MBC_S_SW)	
	#define MBC_HW_1			modul.sys_array[MBC_S_HW]		
	#define MBC_HW_2			modul.sys_array[MBC_S_HW + 1]	
	#define MBC_HW_3			modul.sys_array[MBC_S_HW + 2]	
	#define MBC_HW_4			modul.sys_array[MBC_S_HW + 3]	
	#define MBC_HW_5			modul.sys_array[MBC_S_HW + 4]	
	#define MBC_HW_6			modul.sys_array[MBC_S_HW + 5]	

	// MBC_L_NAMEBLOCK			Laenge des Modulnamens
	// MBC_S_NAMEBLOCK			Index Start Modulname
	// MBC_NAME					Name des Moduls

	#define MBC_L_NAMEBLOCK		20										
	#define MBC_S_NAMEBLOCK		(MBC_L_HW + MBC_S_HW)					
	#define MBC_NAME			modul.sys_array[MBC_S_NAMEBLOCK]				

	// MBC_INFO_ENDE			Ende des Neuanmeldeblocks

	#define MBC_INFO_ENDE		(MBC_L_NAMEBLOCK + MBC_S_NAMEBLOCK - 1)		

	// MBC_L_GUID				Laenge der GuiD
	// MBC_S_GUID				Index Start GUiD
	// MBC_UiD_1				GUiD Byte 4
	// MBC_UiD_2				GUiD Byte 3
	// MBC_UiD_3				GUiD Byte 2
	// MBC_UiD_4				GUiD Byte 1

	#define MBC_L_GUID			4										
	#define MBC_S_GUID			(MBC_L_NAMEBLOCK + MBC_S_NAMEBLOCK)	
	#define MBC_UiD_1			modul.sys_array[MBC_S_GUID]				
	#define MBC_UiD_2			modul.sys_array[MBC_S_GUID + 1]			
	#define MBC_UiD_3			modul.sys_array[MBC_S_GUID + 2]			
	#define MBC_UiD_4			modul.sys_array[MBC_S_GUID + 3]		

	// MBC_L_DB					Laenge der Datenbankversion
	// MBC_S_DB					Index Start Datenbankversion
	// MBC_DB					Datenbanknummer des PC

	#define MBC_L_DB			12								
	#define MBC_S_DB			(MBC_L_GUID + MBC_S_GUID)	
	#define MBC_DB				modul.sys_array[MBC_S_DB]			

	// MBC_L_KN					Laenge CS2-Geraetekennung
	// MBC_S_KN					Index Start CS2-Geraetekennung
	// MBC_KN_H					CS2-Geraetekennung HIGH
	// MBC_KN_L					CS2-Geraetekennung LOW
	// MBC_AK_H					CS2-Autokennung HIGH
	// MBC_AK_L					CS2-Autokennung LOW
	// MBC_CS2_GER				CS2-Geraetegruppe

	#define MBC_L_KN			5						
	#define MBC_S_KN			(MBC_L_DB + MBC_S_DB)	
	#define MBC_KN_H			modul.sys_array[MBC_S_KN]		
	#define MBC_KN_L			modul.sys_array[MBC_S_KN + 1]	
	#define MBC_AK_H			modul.sys_array[MBC_S_KN + 2]	
	#define MBC_AK_L			modul.sys_array[MBC_S_KN + 3]	
	#define MBC_CS2_GER			modul.sys_array[MBC_S_KN + 4]	

	// MBC_L_PARA				Laenge Parametersatz
	// MBC_S_PARA				Index Start Parametersatz
	// MBC_PLUGGED				Steckernetzteil gesteckt
	// MBC_SPG_1				Spannung 10er Digit
	// MBC_SPG_2				Spannung 1er Digit
	// MBC_SPG_3				Spannung 0.1er Digit
	// MBC_TMP_1				Temperatur 10er Digit
	// MBC_TMP_2				Temperatur 1er Digit
	// MBC_TMP_3				Temperatur 0.1er Digit

	#define MBC_L_PARA			7							
	#define MBC_S_PARA			(MBC_L_KN + MBC_S_KN)		
	#define MBC_PLUGGED			modul.sys_array[MBC_S_PARA]		
	#define MBC_SPG_1			modul.sys_array[MBC_S_PARA + 1]	
	#define MBC_SPG_2			modul.sys_array[MBC_S_PARA + 2]	
	#define MBC_SPG_3			modul.sys_array[MBC_S_PARA + 3]	
	#define MBC_TMP_1			modul.sys_array[MBC_S_PARA + 4]	
	#define MBC_TMP_2			modul.sys_array[MBC_S_PARA + 5]	
	#define MBC_TMP_3			modul.sys_array[MBC_S_PARA + 6]	

	// MBC_ALLG_ENDE			Ende des Allgemeinblocks

	#define MBC_ALLG_ENDE		(MBC_L_PARA + MBC_S_PARA - 1)
	
	// MBC_BOOT_START			Anfang des BOOT-Bereiches
	
	#define MBC_BOOT_START      (MBC_L_PARA + MBC_S_PARA)
	
	// BOOT-Array-PAGE-Size		Groesse der EEPROM-PAGE

	#define MBC_BOOT_PGSZ       256

	// Anzahl der Pakete fuer die BOOT-Array-Uebertragung
	
	#define MBC_BOOT_PGMAX      (MBC_BOOT_PGSZ / 4)
	
	// MBC_L_BOOT				Laenge BOOT-Array
	// MBC_S_PARA				Index Start BOOT-Array
	// MBC_BOOT					BOOT-Array
	
	#define MBC_L_BOOT			(2 + MBC_BOOT_PGSZ)
	#define MBC_S_BOOT			MBC_BOOT_START
	#define MBC_BOOT_ARRAY		modul.sys_array[MBC_BOOT_START]
	
	// MBC_BOOT_ENDE			Ende des BOOT-Bereiches
	
	#define MBC_BOOT_ENDE      (MBC_L_BOOT + MBC_S_BOOT - 1)

	// Je nach Modultyp ist das sys_array unterschiedlich lang. Alle Module
	// haben einen gemeinsamen Teil mit einer Laenge von 69 Bytes. Bei den 
	// anderen Modulen kommt noch ein General-Purpose-Array mit einer Laenge 
	// von 2048 Bytes hinzu.

	// MBC_L_GENPURP			Laenge des General Purpose Arrays
	// MBC_S_GENPURP			Index Start des General-Purpose-Arrays
	// MBC_ARRAY_MAX			Laenge des Systemarrays

	#ifdef _mbc_80_
		#define MBC_L_GENPURP	20								
		#define MBC_S_GENPURP	(MBC_BOOT_ENDE + 1)		
		#define MBC_ARRAY_MAX	(MBC_L_GENPURP + MBC_S_GENPURP)	
    #else
		#define MBC_L_GENPURP	1536							
		#define MBC_S_GENPURP	(MBC_BOOT_ENDE + 1)		
		#define MBC_ARRAY_MAX	(MBC_L_GENPURP + MBC_S_GENPURP)	
	#endif

	// MBC_ARRAY_ENDE			Ende des Systemarrays

	#define MBC_ARRAY_ENDE		(MBC_ARRAY_MAX - 1)	
	
	//===========================================================================
	//= Struct zum Modul initialisieren											=
	//===========================================================================
		
	typedef struct
	{
		event_t events;
		led_t led;
		adc_t adc;
		owi_t owi;
		uint8_t sys_array[MBC_ARRAY_MAX];
	} modul_t;

	extern modul_t modul;
	
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE Allgemein															+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//---------------------------------------------------------------------------

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ Interne Hardware und Events verwalten									+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++

	//===========================================================================
	//= Deklaration von externen Funktionen										=
	//===========================================================================

	//***************************************************************************
	//*  Internen Hardware initialisieren										*
	//***************************************************************************

	void mbc_hw_init  ( void );
	
	//***************************************************************************
	//*  Warte bis alle Zustandsregister einmal beschrieben sind				*
	//***************************************************************************

	void mbc_hw_filled	( void );

	//***************************************************************************
	//*  Hole Stati der internen Hardware										*
	//*  10 Events, alle 10 s wiederholend, sind moeglich                       *
	//*  Ausfuehrung erfolgt im Polling-Betrieb									*
	//***************************************************************************

	void mbc_hw_check ( void );

	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	//+ ENDE Interne Hardware													+
	//+++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++++
	
	//---------------------------------------------------------------------------

#endif /* _mbc_utils_h_ */
