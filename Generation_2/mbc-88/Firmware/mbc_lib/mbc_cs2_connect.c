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

//*******************************************************************************
//* Deklaration von internen Variablen										    *
//*******************************************************************************

// Datenstruktur fuer CAN-Message zur Anmeldung an die CS2

can_t unit_msg;
can_t unit_status_msg;
can_t unit_index_msg;
can_t unit_finish_msg;

unsigned char index_bytes[6][40] =

	{	{ 0x02,0x03,0x00,0x00,0x00,0x00,0x00,0x00,
		  0x4d,0x42,0x43,0x00,0x00,0x00,0x00,0x20,
		  0x4d,0x42,0x43,0x41,0x4e,0x20,0x6d,0x62,
		  0x63,0x2d,0x00,0x00,0x00,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00  },
        { 0x01,0xfd,0xc0,0x0c,0x30,0xc0,0x00,0x00,
		  0x00,0xc2,0x00,0xfc,0x02,0x1f,0x02,0x93,
		  0x56,0x4f,0x4c,0x54,0x00,0x31,0x30,0x2e,
		  0x30,0x30,0x00,0x32,0x37,0x2e,0x30,0x30,
		  0x00,0x56,0x00,0x00,0x00,0x00,0x00,0x00  },
	    { 0x02,0x00,0x0c,0x08,0xf0,0xc0,0x00,0x00,
		  0x00,0x79,0x00,0x91,0x00,0xa9,0x00,0xaa,
		  0x54,0x45,0x4d,0x50,0x00,0x30,0x2e,0x30,
		  0x00,0x38,0x35,0x2e,0x30,0x00,0x43,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00  },
		{ 0x01,0x01,0x01,0x00,0x00,0x00,0x00,0x00,
		  0x42,0x61,0x73,0x65,0x41,0x64,0x64,0x72,
		  0x23,0x3a,0x00,0x30,0x78,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00  },
		{ 0x02,0x01,0x01,0x00,0x00,0x00,0x00,0x00,
		  0x53,0x4e,0x52,0x23,0x3a,0x00,0x30,0x78,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00  },
		{ 0x03,0x01,0x01,0x00,0x00,0x00,0x00,0x00,
		  0x73,0x38,0x38,0x42,0x75,0x73,0x4e,0x72,
		  0x23,0x3a,0x00,0x30,0x78,0x00,0x00,0x2d,
		  0x00,0x2d,0x4c,0x4f,0x57,0x00,0x00,0x00,
		  0x00,0x00,0x00,0x00,0x00,0x00,0x00,0x00  }  };

unsigned char sys_com_ok = 0;			// Anmeldefreigabe Decoder -> CS2
unsigned char UiD2, UiD1;				// UiD-Werte fuer CAN-Nachricht
unsigned int  *cs2_vspg;				// Pointer auf VSpg-Variable
unsigned int  *cs2_temp;				// Pointer auf Temp-Variable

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

unsigned int mbc_cs2_init(unsigned char ModNum_2, unsigned char ModNum_1, unsigned char ArtNum_4, unsigned char ArtNum_3, unsigned char ArtNum_2, unsigned char ArtNum_1, unsigned char sys_sernum[], unsigned int dec_base_addr, unsigned char s88_bus_nr, unsigned char s88_mod_nr, unsigned char s88_hl, unsigned int *vspg, unsigned int *temp)
{
	unsigned int  sys_hash;
	unsigned int  UiDL, UiDHashG, UiDHashH, UiDHashL, UiDHash;
	unsigned char index_1,index_2;

	// Adressen fuer Versorgungsspannung und Temperatur zuweisen

	cs2_vspg = vspg;
	cs2_temp = temp;
	
	// UiD und Hash zuweisen
	
	UiD2 = ModNum_2;
	UiD1 = ModNum_1;
	UiDL = (((unsigned int) UiD2) << 8) | ((unsigned int) UiD1);
	UiDHashG = (0xff00 ^ UiDL);
	UiDHashH = ((UiDHashG >> 8) & 0x00ff);
	UiDHashL = ((UiDHashG & 0x00ff) << 8);
	UiDHash  = ((UiDHashL | UiDHashH) | 0x0300);

	sys_hash = UiDHash;

	// Initialisiere Unit-Message fuer Anmeldung an CS2 bei CAN-Connect 

	mbc_mcp2515_header_build(&unit_msg,0x00,0x18,0x01,sys_hash,8,0,0);

	unit_msg.data[0] = 0xff;				// Geraete-UiD
	unit_msg.data[1] = 0x00;				// Geraete-UiD
	unit_msg.data[2] = UiD2;				// Geraete-UiD
	unit_msg.data[3] = UiD1;				// Geraete-UiD
	unit_msg.data[4] = 0x00;	
	unit_msg.data[5] = 0x00;	
	unit_msg.data[6] = 0x00;	
	unit_msg.data[7] = 0x00;

	// Initialisiere Unit-Status-Message fuer Anmeldung an CS2 bei CAN-Connect 

	mbc_mcp2515_header_build(&unit_status_msg,0x00,0x00,0x01,sys_hash,8,0,0);

	unit_status_msg.data[0] = 0xff;			// Geraete-UiD
	unit_status_msg.data[1] = 0x00;			// Geraete-UiD
	unit_status_msg.data[2] = UiD2;			// Geraete-UiD
	unit_status_msg.data[3] = UiD1;			// Geraete-UiD
	unit_status_msg.data[4] = 0x0b;	
	unit_status_msg.data[5] = 0x00;	
	unit_status_msg.data[6] = 0x00;	
	unit_status_msg.data[7] = 0x00;

	// Initialisiere Unit-Messages fuer Anmeldung an CS2 bei CAN-Connect

	mbc_mcp2515_header_build(&unit_index_msg,0x00,0x1D,0x01,0x0301,8,0,0);

	// Initialisiere Unit-Index-Ready-Meldung fuer Anmeldung an CS2 bei CAN-Connect
	
	mbc_mcp2515_header_build(&unit_finish_msg,0x00,0x1D,0x01,sys_hash,5,0,0);

	unit_finish_msg.data[0] = 0xff;			// Geraete-UiD
	unit_finish_msg.data[1] = 0x00;			// Geraete-UiD
	unit_finish_msg.data[2] = UiD2;			// Geraete-UiD
	unit_finish_msg.data[3] = UiD1;			// Geraete-UiD
	unit_finish_msg.data[4] = 0x00;			
	unit_finish_msg.data[5] = 0x00;

	// Sichere decoderabhaengige Daten in Index 0,3 und 4

	// mbc-Seriennummer

	index_bytes[0][6]  = ModNum_2;			// mbc-Seriennummer
	index_bytes[0][7]  = ModNum_1;			// mbc-Seriennummer

	// mbc-Artikelnummer

	index_bytes[0][11] = ArtNum_4;			// mbc-Artikelnummer
	index_bytes[0][12] = ArtNum_3;			// mbc-Artikelnummer
	index_bytes[0][13] = ArtNum_2;			// mbc-Artikelnummer
	index_bytes[0][14] = ArtNum_1;			// mbc-Artikelnummer
	
	// mbc-Modultypnummer
	
	index_bytes[0][26] = ArtNum_4;			// mbc-Artikelnummer			
	index_bytes[0][27] = ArtNum_3;			// mbc-Artikelnummer

	// mbc-Decoderbasisadresse
	
	index_bytes[3][21] = mbc_convert((dec_base_addr&0xf000)>>12);
	index_bytes[3][22] = mbc_convert((dec_base_addr&0x0f00)>>8);
	index_bytes[3][23] = mbc_convert((dec_base_addr&0x00f0)>>4);			
	index_bytes[3][24] = mbc_convert(dec_base_addr&0x000f);
	
	// mbc-Modulseriennummer

	index_2 = 26;
	
	for(index_1=1;index_1<7;index_1++)
	{
		index_bytes[4][index_2] = mbc_convert((sys_sernum[index_1]&0xf0)>>4);
		index_bytes[4][index_2+1] = mbc_convert((sys_sernum[index_1]&0x0f));
		index_2 -= 2;
	}

	// mbc-s88-BusNr und mbc-s88-ModNr

	index_bytes[5][24]=s88_bus_nr;

	if (s88_hl!=1)
	{
		index_bytes[5][26]=0x48;
		index_bytes[5][27]=0x49;
		index_bytes[5][28]=0x47;
		index_bytes[5][29]=0x48;
	}

	index_bytes[5][21] = mbc_convert((s88_mod_nr&0xf0)>>4);
	index_bytes[5][22] = mbc_convert((s88_mod_nr&0x0f));
	
	return(1);
}

//*******************************************************************************
//* Teste, ob die CS2 eine Anfrage geschickt hat sich bei ihr zu melden			*
//* msg:	Datenstruktur mit CAN-Meldung										*
//* ee:		Datenstruktur mit Decoderparameter									*
//*******************************************************************************

unsigned char mbc_cs2_check(can_t *msg)
{
	unsigned int version1, version2;
	unsigned char uid = 0;
	unsigned char i,j;
	unsigned char id_nr;

	// UID der Empfangsnachricht bestimmen und mit Decoder-UiD vergleichen
	
	if ( msg->data[0] == 0xff )
	{
		if ( msg->data[1] == 0x00 )
		{
			if ( msg->data[2] == UiD2 )
			{
				if ( msg->data[3] == UiD1 )
				{
					uid = 1;
				}
			}
		}
	}

	// Versionsnummer bestimmen
	
	version2 = ( ((unsigned int) msg->data[4]) << 8) | ( (unsigned int) msg->data[5] );
	
	// PING-Kommando von der CS2 erhalten
	// Wenn die CS2 die angeschlossenen Teilnehmer abfragt dann melde
	// mit festgelegter UiD des Decoders zurueck falls die
	// Kommunikation des Decoders mit der CS2 freigegeben ist

	if ( msg->command == 0x18 )
	{
		if ( msg->response == 0x0 )
		{
			if (sys_com_ok) 
			{
				while(!mbc_mcp2515_send_message(&unit_msg));
			}
		}
	}

	// Antwort auf PING-Kommando von einem GFP oder anderem synchronisiertem
	// Decoder des MBCAN-Systems erhalten
	// Wenn der Decoder die interne GFP-Abfrage verpasst hat dann gibt es noch die
	// Moeglichkeit, die Kommunikation mit der CS2 mit einer gueltigen Versionsnummer
	// freizuschalten. Hierzu wird auf die Rueckmeldung eines synchronisierten Teilnehmer  
	// gewartet und dann die Versionsnummer uebernommen. Dann wird die Kommunikation mit 
	// der CS2 zugelassen.

	if ( msg->command == 0x18 )
	{
		if ( msg->response == 0x1 )
		{
			// Pruefe, ob sich die bislang verwendete Version von der unterscheidet, die der 
			// meldende Teilnehmer (GFP oder anderes MBCAN-Modul) verwendet. 
			// Es wird immer auf die hoechste Versionsnummer aktualisiert
	
			if ( msg->data[0] != 0xff )
			{
				version1 = ( ((unsigned int) unit_msg.data[4]) << 8) | ( (unsigned int) unit_msg.data[5] );
			 
				if ( version2 > version1 )
				{
					// Sichere die Versionsnummer in der Rueckmeldenachricht des Decoders an die CS2

					unit_msg.data[4] = msg->data[4];	
					unit_msg.data[5] = msg->data[5];

				}

				// Gebe Kommunikation mit der CS2 frei falls noch nicht geschehen

				sys_com_ok = 1;
			}
		}
	}

	// INDEX-Kommando von der CS2 erhalten
	// Wenn die CS2 den Status der angeschlossenen
	// UiD abfragt antworte mit Indexarray
	// Zwischen den Uebertragungen sollte mindestens 1 ms
	// vergehen, da ansonsten Infos verloren gehen koennten

	if ( msg->command == 0x1d )
	{
		if ( msg->response == 0x0 )
		{
			if ( sys_com_ok & uid ) 
			{		
				id_nr = msg->data[4];

				for (j=0;j<5;j++)
				{
					for (i=0;i<8;i++)
					{
						unit_index_msg.data[i] = index_bytes[id_nr][i + (j*8)];
					}
				
					unit_index_msg.id_3 = 0x03;
					unit_index_msg.id_4 = j+1;
					unit_index_msg.hash = 0x0300 + (j+1);
									
					while(!mbc_mcp2515_send_message(&unit_index_msg));
				
					_delay_ms(1);
				}

				unit_finish_msg.data[4] = id_nr;

				while(!mbc_mcp2515_send_message(&unit_finish_msg));

				_delay_ms(1);
			}
		}
	}

	// INDEX-Kommando von der CS2 erhalten
	// Wenn die CS2 den Status der angeschlossenen
	// UiD abfragt antworte mit Statusarrays je nach Index
	
	if ( msg->command == 0x0 )
	{
		if ( msg->response == 0x0 )
		{
			if ( msg->data[4] == 0x0b )
			{
				if ( sys_com_ok & uid )
				{
					if ( msg->data[5]>0 )
					{
						switch(msg->data[5])
						{
							case 1:
									unit_status_msg.data[6] = (unsigned char) ((*cs2_vspg & 0xff00) >> 8);
									unit_status_msg.data[7] = (unsigned char) (*cs2_vspg & 0xff);

									break;

							case 2:
									unit_status_msg.data[6] = 0x00;
									unit_status_msg.data[7] = (unsigned char) (*cs2_temp & 0xff);

									break;
		
						}
					
						unit_status_msg.data[5] = msg->data[5];		

						while(!mbc_mcp2515_send_message(&unit_status_msg));
					}
				}
			}
		}
	}

	return(sys_com_ok);
}


