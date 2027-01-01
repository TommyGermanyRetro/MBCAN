//*******************************************************************************
//* CS2-Connect-Funktionen												   		*
//* zum Anmelden von MBCAN-Decodern an die CS2									*
//*******************************************************************************																								      */
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_cs2_connect.c										*
//* Erstelldatum:		04.03.2010												*
//* Aenderungen:		---														*
//*******************************************************************************

#include "mbc_lib.h"
#include <avr/wdt.h>
#include <util/delay.h>

//*******************************************************************************
//*  Definition Parameterarray Decoder											*
//*  sys_array																    *
//*   0 = aktueller HIGH-Wert MM-Adresse										*
//*   1 = aktueller LOW-Wert  MM-Adresse										*
//*   2 = aktueller HIGH-Wert s88-Modulnummer									*
//*   3 = aktueller LOW-Wert  s88-Modulnummer									* 
//*   4 = s88-Teilmodul - / LOW / HIGH											*
//*   5 = SNR Byte 6															*
//*   6 = SNR Byte 5															*
//*   7 = SNR Byte 4															*
//*   8 = SNR Byte 3															*
//*   9 = SNR Byte 2															*
//*  10 = SNR Byte 1															*
//*  11 = aktueller HIGH-Wert Versorgungsspannung								*
//*  12 = aktueller LOW-Wert Versorgungsspannung								*
//*  13 = aktueller HIGH-Wert Stromaufnahme/Gleisstrom							*
//*  14 = aktueller LOW-Wert Stromaufnahme/Gleisstrom							*
//*  15 = aktueller HIGH-Wert Modultemperatur       							*
//*  16 = aktueller LOW-Wert Modultemperatur        							* 
//*******************************************************************************

//*******************************************************************************
//* Statusflags																    *
//*******************************************************************************

flag_t f_cs2;						

//*******************************************************************************
//* Deklaration der Index-Inhalte fuer die CS2-Kommunikation				    *
//*******************************************************************************

unsigned char index_bytes[8][32] = 
	{  
		// INDEX 0 - Allgemeine Angaben zum angeschlossenen Geraet
		
		{
		  	0x03,			// Anzahl allgemeiner Daten
			0x04,			// Anzahl Info-Auswahl
			0x00,			// Frei
			0x00,			// Frei
			0x00,			// Seriennummer 4 (Prog-abhaengig)
			0x00,			// Seriennummer 3 (Prog-abhaengig)
			0x00,			// Seriennummer 2 (Prog-abhaengig)
			0x00,    		// Seriennummer 1 (Prog-abhaengig)
			0x4d,			// "M"
			0x42,			// "B"
			0x43,			// "C"
			0x30+ArtNum4,	// festgelegt durch Definition s.o.
			0x30+ArtNum3,	// festgelegt durch Definition s.o.
			0x30+ArtNum2, 	// festgelegt durch Definition s.o.
			0x30+ArtNum1, 	// festgelegt durch Definition s.o.
			0x20,       	// " "
			0x4d,			// "M"
			0x42,			// "B"
			0x43,			// "C"
			0x41,			// "A"
			0x4e,			// "N"
			0x20,			// " "
			0x6d,			// "m"
			0x62,			// "b"
			0x63,			// "c"
			0x2d,			// "-"
			0x30+ArtNum4,	// festgelegt durch Definition s.o.
			0x30+ArtNum3,	// festgelegt durch Definition s.o.
			0x00,			// Stringabschluss   
			0x00,			// reserviert
			0x00			// reserviert
		},
		
		// INDEX_ALLG 1.1 - Erster Messwert - Spannungsangabe
		
		{
			0x01,			// Index-Nummer 1
			0x00,			// Potenz des Messwertes
			0xc0,			// Farbe Bereich 1
			0x0c,			// Farbe Bereich 2
			0x30,			// Farbe Bereich 3
			0xc0,			// Farbe Bereich 4
			0x00,			// Nullpunkt High
			0x00,			// Nullpunkt Low
			0x00,			// Bereich 1 High
			0xc2,			// Bereich 1 Low
			0x00,			// Bereich 2 High
			0xfc,			// Bereich 2 Low
			0x02,			// Bereich 3 High
			0x1f,			// Bereich 3 Low
			0x02,			// Bereich 4 High
			0x93,           // Bereich 4 Low
			0x56,			// Messwertbezeichnung "V"
			0x4f,			// Messwertbezeichnung "O"
			0x4c,			// Messwertbezeichnung "L"
			0x54,			// Messwertbezeichnung "T"
			0x00,			// Stringabschluss 
			0x39,			// Bezeichnung Start   "9"
			0x2e,			// Bezeichnung Start   "."
			0x30,			// Bezeichnung Start   "9"
			0x00,			// Stringabschluss    
			0x32,			// Bezeichnung Ende    "2"
			0x37,			// Bezeichnung Ende    "7"
			0x2e,			// Bezeichnung Ende    "."
			0x30,			// Bezeichnung Ende    "0"
			0x00,			// Stringabschluss   
			0x56,			// Einheit             "V"
			0x00			// Stringabschluss
		},
		
		// INDEX_ALLG 1.2 - Zweiter Messwert - Stromangabe
		
		{
			0x02,			// Index-Nummer 2
			0x00,			// Potenz des Messwertes
			0x30,			// Farbe Bereich 1
			0x30,			// Farbe Bereich 2
			0x30,			// Farbe Bereich 3
			0x30,			// Farbe Bereich 4
			0x00,			// Nullpunkt High
			0x00,			// Nullpunkt Low
			0x00,			// Bereich 1 High
			0x00,			// Bereich 1 Low
			0x00,			// Bereich 2 High
			0x00,			// Bereich 2 Low
			0x00,			// Bereich 3 High
			0x00,			// Bereich 3 Low
			0x03,			// Bereich 4 High
			0xff,          	// Bereich 4 Low
			0x53,			// Messwertbezeichnung "S"
			0x74,			// Messwertbezeichnung "t"
			0x72,			// Messwertbezeichnung "r"
			0x6f,			// Messwertbezeichnung "o"
			0x6d,			// Messwertbezeichnung "m"
			0x00,			// Stringabschluss     
			0x30,			// Bezeichnung Start   "0"
			0x2e,			// Bezeichnung Start   "."
			0x30,			// Bezeichnung Start   "0"
			0x00,			// Stringabschluss
			0x35,			// Bezeichnung Start   "5"
			0x2e,			// Bezeichnung Ende    "."
			0x30,			// Bezeichnung Ende    "0"
			0x00,			// Stringabschluss
			0x41,			// Bezeichnung Ende    "A"
			0x00			// Stringabschluss
		},
		
		// INDEX_ALLG 1.3 - Dritter Messwert - Temperaturangabe		
		
		{
			0x03,			// Index-Nummer 3
			0x00,			// Potenz des Messwertes
			0x0c,			// Farbe Bereich 1
			0x08,			// Farbe Bereich 2
			0xf0,           // Farbe Bereich 3
			0xc0,			// Farbe Bereich 4
			0x00,			// Nullpunkt High
			0x00,			// Nullpunkt Low
			0x00,			// Bereich 1 High
			0x79,			// Bereich 1 Low
			0x00,			// Bereich 2 High
			0x91,			// Bereich 2 Low
			0x00,			// Bereich 3 High
			0xa9,			// Bereich 3 Low
			0x00,			// Bereich 4 High
			0xaa,           // Bereich 4 Low
			0x54,			// Messwertbezeichnung "T"
			0x45,			// Messwertbezeichnung "E"
			0x4d,			// Messwertbezeichnung "M"
			0x50,    		// Messwertbezeichnung "P"
			0x00,			// Stringabschluss     
			0x30,			// Bezeichnung Start   "0"
			0x2e,			// Bezeichnung Start   "."
			0x30,			// Bezeichnung Start   "0"
			0x00,			// Stringabschluss
			0x38,			// Bezeichnung Ende    "8"
			0x35,			// Bezeichnung Ende    "5"    
			0x2e,			// Bezeichnung Ende    "."
			0x30,			// Bezeichnung Ende    "0"
			0x00,			// Stringabschluss
			0x43,			// Bezeichnung Ende    "C"
			0x00			// Stringabschluss 
		},

		// INDEX_CTRL 2.1 - Parameterwert MM-Decoderadresse

		{
			0x01,   		// Konfigkanalnummer 1
			MBCMMADDR,   	// Kenner Auswahlliste (je nach mbc)
			0x00,			// Startwert High
			0x00,          	// Startwert Low
			0x01,           // Endwert High
			0x00,		    // Endwert Low
			0x00,			// aktuell High
			0x00,			// aktuell Low
			0x4d,			// Auswahlbezeichnung "M"
			0x4d,			// Auswahlbezeichnung "M"
			0x41,			// Auswahlbezeichnung "A"
			0x64,  			// Auswahlbezeichnung "d"
			0x64,  			// Auswahlbezeichnung "d"
			0x72,			// Auswahlbezeichnung "r"
			0x23,			// Auswahlbezeichnung "#"
			0x3a,           // Auswahlbezeichnung ":"
			0x00,           // Stringabschluss
			0x2d,           // Bezeichnung Start  "-"
			0x00,           // Stringabschluss
			0x32,           // Bezeichnung Ende   "2"
			0x35,           // Bezeichnung Ende   "5"
			0x36,           // Bezeichnung Ende   "6"
			0x00,           // Stringabschluss
			0x20,           // Einheit            " "
			0x00,           // Stringabschluss
			0x00,           // Stringabschluss
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00			// reserviert
		},
		
		// INDEX_CTRL 2.2 - Parameterwert s88-Modul-Nummer

		{
			0x02,			// Konfigkanalnummer 2
			MBCS88MOD,		// Kenner Auswahlliste (je nach mbc)
			0x00,			// Startwert High
			0x00,          	// Startwert Low
			0x01,           // Endwert High
			0x00,			// Endwert Low
			0x00,    		// aktuell High
			0x00,    		// aktuell Low
			0x73,			// Auswahlbezeichnung "s"
			0x38,			// Auswahlbezeichnung "8"
			0x38,			// Auswahlbezeichnung "8"
			0x4d,  			// Auswahlbezeichnung "M"
			0x6f,			// Auswahlbezeichnung "o"
			0x64,			// Auswahlbezeichnung "d"
			0x23,			// Auswahlbezeichnung "#"
			0x3a,           // Auswahlbezeichnung ":"
			0x00,           // Stringabschluss
			0x2d,           // Bezeichnung Start  "-"
			0x00,           // Stringabschluss
			0x32,           // Bezeichnung Ende   "2"
			0x35,           // Bezeichnung Ende   "5"
			0x36,           // Bezeichnung Ende   "6"
			0x00,           // Stringabschluss
			0x20,           // Einheit            " "
			0x00,           // Stringabschluss
			0x00,           // reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00			// reserviert	
		},

		// INDEX_CTRL 2.3 - Parameterwert s88-Modulteil High/Low

		{
			0x03,			// Konfigkanalnummer 3
			0x01,			// Kenner Auswahlliste = diskret
			MBCS88DIV,		// Anzahl der Auswahlpunkte
			0x00,          	// default = Wert 1
			0x00,           // reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x73,			// Auswahlbezeichnung "s"
			0x38,			// Auswahlbezeichnung "8"
			0x38,			// Auswahlbezeichnung "8"
			0x44,  			// Auswahlbezeichnung "D"
			0x69,  			// Auswahlbezeichnung "i"
			0x76,			// Auswahlbezeichnung "v"
			0x23,			// Auswahlbezeichnung "#"
			0x3a,           // Auswahlbezeichnung ":"
			0x00,           // Stringabschluss
			0x2d,           // Auswahl 1          "-"
			0x00,           // Stringabschluss
			0x4c,           // Auswahl 2          "L"
			0x4f,           // Auswahl 2          "O"
			0x57,           // Auswahl 2          "W"
			0x00,           // Stringabschluss
			0x48,           // Auswahl 3          "H"
			0x49,           // Auswahl 3          "I"
			0x47,			// Auswahl 3          "G"
			0x48,			// Auswahl 3          "H"
			0x00,			// Stringabschluss
			0x00,			// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x00			// reserviert
		},

		// INDEX_CTRL 2.4 - Seriennummer aus dem Dallas-Chip

		{
			0x04,			// Konfigkanalnummer 4
			0x01,			// Kenner Auswahlliste = diskret
			0x01,			// Anzahl der Auswahlpunkte
			0x00,          	// default = Wert 1
			0x00,           // reserviert
			0x00,   		// reserviert
			0x00,			// reserviert
			0x00,			// reserviert
			0x6d,			// Auswahlbezeichnung "m"
			0x62,			// Auswahlbezeichnung "b"
			0x63,   		// Auswahlbezeichnung "c"
			0x53,  			// Auswahlbezeichnung "S"
			0x4e,  			// Auswahlbezeichnung "N"
			0x52,			// Auswahlbezeichnung "R"
			0x23,			// Auswahlbezeichnung "#"
			0x3a,           // Auswahlbezeichnung ":"
			0x00,           // Stringabschluss
			0x30,           // Bezeichnung Ende   "0"
			0x78,           // Bezeichnung Ende   "x"
			0x00,           // Prog-Eintrag
			0x00,           // Prog-Eintrag
			0x00,           // Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00,    		// Prog-Eintrag
			0x00,           // Prog-Eintrag
			0x00,   		// Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00,			// Prog-Eintrag
			0x00			// Stringabschluss
		}
	};

//*******************************************************************************
//* Deklaration von internen Variablen										    *
//*******************************************************************************

// Datenstruktur fuer CAN-Message zur Meldung an die CS2

can_t unit_alive_msg;		// Unit-Ping-Message fuer Anmeldung an CS2
can_t unit_index_msg;		// Unit-Index-Messages fuer Anmeldung an CS2 
can_t unit_index_fs_msg;    // Unit-Index-Ready-Meldung fuer Anmeldung an CS2
can_t unit_index_mw_msg;	// Unit-Index-Messwert-Message an CS2
can_t unit_index_ok_msg;	// Unit-Index-Message fuer Quittierung an CS2

// Hilfsvariablen

unsigned char UiD1, UiD2, UiD3, UiD4;   // UiD-Werte fuer CAN-Nachricht
unsigned char *sys_array;				// Decoderparameter

//*******************************************************************************
//* Deklaration interne Funktionen											    *
//*******************************************************************************

//*******************************************************************************
//* Wandle 4-Bit-HEX-Wert in ASCII um       								    *
//*******************************************************************************

unsigned char mbc_convert(unsigned char digit)
{
	if(digit<10)
	{	
		return(0x30 + digit);
	}
	else
	{	
		return(0x37 + digit); 
	}
}

//*******************************************************************************
//* Kommunikation an die CS2 initialisieren									    *
//*******************************************************************************
//*  Anders als in der Beschreibung zum CAN-Protokoll V1.0 beschrieben          *
//*  wird der HASH aus der UiD gebildet:									    *
//*  Zunaechst werden die oberen und die unteren 16 Bit über XOR verknuepft.    *
//*  Danach werden die beiden Bytes des Ergebnisses in der Reihenfolge          *
//*  getauscht und mit dem Wert 0x0300 ODER-verknuepft.						    *
//*******************************************************************************

flag_t mbc_cs2_init(unsigned char sys_initial[])
{
	unsigned int  sys_hash;
	unsigned int  UiDL, UiDH, UiDHashG, UiDHashH, UiDHashL, UiDHash;
	unsigned char index_1, index_2;

	// Wenn bereits initialisiert dann Austieg
	
	if (f_cs2.init) return(f_cs2);
	
	f_cs2.init  = 0;
	f_cs2.busy  = 0;
	f_cs2.ready = 1;
	f_cs2.count = 0;
	
	// Decoderparameter uebernehmen

    sys_array = sys_initial;

	// UiD und Hash zuweisen
	// Die UiD wird aus einer dreistelligen Kennung - hier mxx - 
	// und einer laufenden Nummer gebildet.
    // Beispiel: m84 Nr. 0x01
	// UiD4: "m"
	// UiD3: "8"
	// UiD2: "4"
	// UiD1:  1
	
	UiD1 = sys_array[17];
	UiD2 = 0x30 + ArtNum3;
	UiD3 = 0x30 + ArtNum4;
	UiD4 = 0x6d;
	
	UiDH = ((unsigned int) ( UiD4 << 8)) | (unsigned int) UiD3;
	UiDL = ((unsigned int) ( UiD2 << 8)) | (unsigned int) UiD1;
	UiDHashG = (UiDH ^ UiDL);
	UiDHashH = ((UiDHashG >> 8) & 0x00ff);
	UiDHashL = ((UiDHashG & 0x00ff) << 8);
	UiDHash  = ((UiDHashL | UiDHashH) | 0x0300);

	sys_hash = UiDHash;

	// Initialisiere Unit-Message fuer Anmeldung an CS2 bei CAN-Connect 

	mbc_mcp2515_header_build(&unit_alive_msg,0x00,0x18,0x01,sys_hash,8);

	unit_alive_msg.data[0] = UiD4;				// Geraete-UiD
	unit_alive_msg.data[1] = UiD3;  			// Geraete-UiD
	unit_alive_msg.data[2] = UiD2;   			// Geraete-UiD
	unit_alive_msg.data[3] = UiD1;				// Geraete-UiD
	unit_alive_msg.data[4] = 0x00;				// HIGH-Byte Versionsnummer	
	unit_alive_msg.data[5] = 0x00;				// LOW-Byte Versionsnummer
	unit_alive_msg.data[6] = 0x00;				// HIGH-Byte Kenner
	unit_alive_msg.data[7] = 0x00;				// LOW-Byte Kenner

	// Initialisiere Unit-Index-Messages fuer Anmeldung an CS2

	mbc_mcp2515_header_build(&unit_index_msg,0x00,0x1D,0x01,0x0301,8);

	unit_index_msg.data[0] = UiD4;				// Geraete-UiD
	unit_index_msg.data[1] = UiD3;				// Geraete-UiD
	unit_index_msg.data[2] = UiD2;				// Geraete-UiD
	unit_index_msg.data[3] = UiD1;				// Geraete-UiD
	unit_index_msg.data[4] = 0x0b;				// Befehlsnummer
	unit_index_msg.data[5] = 0x00;				// Indexnummer
	unit_index_msg.data[6] = 0x00;				// True/False
	unit_index_msg.data[7] = 0x00;				// n.c.

	// Initialisiere Unit-Index-Ready-Meldung fuer Anmeldung an CS2 bei CAN-Connect
	
	mbc_mcp2515_header_build(&unit_index_fs_msg,0x00,0x1D,0x01,sys_hash,5);

	unit_index_fs_msg.data[0] = UiD4;			// Geraete-UiD
	unit_index_fs_msg.data[1] = UiD3;			// Geraete-UiD
	unit_index_fs_msg.data[2] = UiD2;			// Geraete-UiD
	unit_index_fs_msg.data[3] = UiD1;			// Geraete-UiD
	unit_index_fs_msg.data[4] = 0x00;			// Indexnummer			
	unit_index_fs_msg.data[5] = 0x00;			// n.c.
	unit_index_fs_msg.data[6] = 0x00;			// n.c.
	unit_index_fs_msg.data[7] = 0x00;			// n.c.

	// Initialisiere Unit-Index-Messwert-Message an CS2 

	mbc_mcp2515_header_build(&unit_index_mw_msg,0x00,0x00,0x01,sys_hash,8);

	unit_index_mw_msg.data[0] = UiD4;			// Geraete-UiD
	unit_index_mw_msg.data[1] = UiD3;			// Geraete-UiD
	unit_index_mw_msg.data[2] = UiD2;			// Geraete-UiD
	unit_index_mw_msg.data[3] = UiD1;			// Geraete-UiD
	unit_index_mw_msg.data[4] = 0x0b;			// Befehlsnummer	
	unit_index_mw_msg.data[5] = 0x00;			// Indexnummer	
	unit_index_mw_msg.data[6] = 0x00;			// HIGH-Byte Messwert	
	unit_index_mw_msg.data[7] = 0x00;			// LOW-Byte Messwert

	// Initialisiere Unit-Index-Message fuer Quittierung an CS2 bei Parametrierung 

	mbc_mcp2515_header_build(&unit_index_ok_msg,0x00,0x00,0x01,sys_hash,7);

	unit_index_ok_msg.data[0] = UiD4;			// Geraete-UiD
	unit_index_ok_msg.data[1] = UiD3;			// Geraete-UiD
	unit_index_ok_msg.data[2] = UiD2;			// Geraete-UiD
	unit_index_ok_msg.data[3] = UiD1;			// Geraete-UiD
	unit_index_ok_msg.data[4] = 0x0b;			// Befehlsnummer
	unit_index_ok_msg.data[5] = 0x00;			// Indexnummer
	unit_index_ok_msg.data[6] = 0x01;			// True/False
	unit_index_ok_msg.data[7] = 0x00;			// n.c.

	// Sichere decoderabhaengige Daten in den Melde-Indices der CS2

	index_bytes[4][6] = sys_array[0];
	index_bytes[4][7] = sys_array[1];

	index_bytes[5][6] = sys_array[2];
	index_bytes[5][7] = sys_array[3];

	index_bytes[6][3] = sys_array[4];

	// INDEX 0 - Allgemeine Angaben zum angeschlossenen Geraet
	
	index_bytes[0][7] = sys_array[17];

	// INDEX_CTRL 2.1 - Parameterwert MM-Decoderadresse
	
	if ( MBCMMADDR == MMADDR_AUS )
	{
		index_bytes [4][2]  = 0x01;
	}	

	// INDEX_CTRL 2.2 - Parameterwert s88-Modulnummer
	
	if ( MBCS88MOD == S88MOD_AUS ) 
	{
		index_bytes [5][2]  = 0x01;
	}
	
	// INDEX_CTRL 2.4 - Seriennummer aus dem Dallas-Chip
	
	index_2 = 19;
	
	for(index_1=5;index_1<11;index_1++)
	{
		index_bytes[7][index_2] = mbc_convert((sys_array[index_1]&0xf0)>>4);
		index_bytes[7][index_2+1] = mbc_convert((sys_array[index_1]&0x0f));
		index_2+=2;
	}
	
	return(f_cs2);
}

//*******************************************************************************
//* Teste, ob die CS2 eine Anfrage geschickt hat sich bei ihr zu melden			*
//* msg:	Datenstruktur mit CAN-Meldung										*
//* ee:		Datenstruktur mit Decoderparameter									*
//*******************************************************************************

flag_t mbc_cs2_check(can_t *msg)
{
	unsigned int version1, version2;
	unsigned char UiD = 0;
	unsigned char i,j;
	unsigned char id_nr;

	// UiD der Empfangsnachricht bestimmen und mit Decoder-UiD vergleichen
	
	if ( msg->data[0] == UiD4 )
	{
		if ( msg->data[1] == UiD3 )
		{
			if ( msg->data[2] == UiD2 )
			{
				if ( msg->data[3] == UiD1 )
				{
					UiD = 1;
				}
			}
		}
	}
	
	// PING-Kommando von der CS2 erhalten

	if ( msg->command == 0x18 )
	{
		switch ( msg->response)
		{
			case 0:
		
				// Wenn die CS2 die angeschlossenen Teilnehmer abfragt dann melde
				// mit festgelegter UiD des Decoders zurueck falls die
				// Kommunikation des Decoders mit der CS2 freigegeben ist
				
				if (f_cs2.init) 
				{
					while(!mbc_mcp2515_send_message(&unit_alive_msg));
				}
				
			break;
			
			case 1:
				
				// Antwort auf PING-Kommando der CS2 von einem GFP-Teilnehmer (0x43)
				// Auswerten, um die aktuelle Versionsnummer abzufragen.
				// Sollte ein Update im Betrieb ausgefuehrt worden sein
				// dann wird diese automatisch in den mbc-Modulen uebernommen.
				// Es wird immer auf die hoechste Versionsnummer aktualisiert
	
				if (msg->data[0] == 0x43)
				{
					version1 = ( ((unsigned int) unit_alive_msg.data[4]) << 8) | ( (unsigned int) unit_alive_msg.data[5] );
			 		version2 = ( ((unsigned int) msg->data[4]) << 8) | ( (unsigned int) msg->data[5] );

					if ( version2 > version1 )
					{
						// Sichere die Versionsnummer in der Rueckmeldenachricht des Decoders an die CS2

						unit_alive_msg.data[4] = msg->data[4];	
						unit_alive_msg.data[5] = msg->data[5];

					}

					// Gebe Kommunikation mit der CS2 frei falls noch nicht geschehen

					if (!f_cs2.init & f_cs2.ready)
					{ 
						f_cs2.init  = 1;
						f_cs2.ready = 0;

						while(!mbc_mcp2515_send_message(&unit_alive_msg));
					}
			
				}

			break;
		}
	}

	// INDEX-Kommando von der CS2 erhalten
	// Wenn die CS2 den Status der angeschlossenen
	// UiD abfragt antworte mit Indexarray

	if ( msg->command == 0x1d )
	{
		if ( msg->response == 0x0 )
		{
			if ( f_cs2.init & UiD ) 
			{		
				id_nr = msg->data[4];

				for (j=0;j<4;j++)
				{
					for (i=0;i<8;i++)
					{
						unit_index_msg.data[i] = index_bytes[id_nr][i + (j*8)];
					}
				
					unit_index_msg.id_3 = 0x03;
					unit_index_msg.id_4 = j+1;
					unit_index_msg.hash = 0x0300 + (j+1);
									
					while(!mbc_mcp2515_send_message(&unit_index_msg));

				}

				unit_index_fs_msg.data[4] = id_nr;

				while(!mbc_mcp2515_send_message(&unit_index_fs_msg));

			}
		}
	}

	// INDEX-Kommando von der CS2 erhalten
	// Wenn die CS2 den Status der angeschlossenen
	// UiD abfragt antworte mit Statusarrays je nach Index
	// oder uebernehme die Einstellungen aus der CS2
	
	if ( msg->command == 0x00 )
	{
		if ( msg->response == 0x00 )
		{
			if ( msg->data[4] == 0x0b )
			{
				if ( f_cs2.init & UiD )
				{
					// Neuer Parameterwert von CS2 empfangen
					// Werte uebernehmen und ggue. der CS2
					// bestaetigen
					// Setze das BUSY-Flag um neue Daten anzuzeigen
					
					if ( msg->length == 8 )
					{
						unit_index_ok_msg.data[5] = msg->data[5];

						switch ( msg->data[5] )
						{
							case 1:
								index_bytes[4][6] = msg->data[6];
								index_bytes[4][7] = msg->data[7];
								sys_array[0]    = msg->data[6];
								sys_array[1]    = msg->data[7];

								break;
							
							case 2:
								index_bytes[5][6] = msg->data[6];
								index_bytes[5][7] = msg->data[7];
								sys_array[2]    = msg->data[6];
								sys_array[3]    = msg->data[7];

								break;

							case 3:
								index_bytes[6][3] = msg->data[7];
								sys_array[4]    = msg->data[7];

								break;

							case 4:
								index_bytes[7][3] = msg->data[7];
								sys_array[5]    = msg->data[7];

								break;
						}

						f_cs2.change = 1;

						while(!mbc_mcp2515_send_message(&unit_index_ok_msg));
					}
					
					// Abfrage der Messwerte von der CS2 empfangen

					if ( msg->length == 6 )
					{
						// Wenn der dritte Index abgefragt wird dann alle Werte melden
						// Ansonsten kommt es zu einem Performanceproblem
						
						if ( msg->data[5] == 3 )
						{
							unit_index_mw_msg.data[6] = sys_array[11];
							unit_index_mw_msg.data[7] = sys_array[12];

							unit_index_mw_msg.data[5] = 1;		

							while(!mbc_mcp2515_send_message(&unit_index_mw_msg));

							unit_index_mw_msg.data[6] = sys_array[13];
							unit_index_mw_msg.data[7] = sys_array[14];

							unit_index_mw_msg.data[5] = 2;		

							while(!mbc_mcp2515_send_message(&unit_index_mw_msg));

							unit_index_mw_msg.data[6] = sys_array[15];
							unit_index_mw_msg.data[7] = sys_array[16];

							unit_index_mw_msg.data[5] = 3;		

							while(!mbc_mcp2515_send_message(&unit_index_mw_msg));
						}
					}
				}
			}
		}
	}

	return(f_cs2);
}


