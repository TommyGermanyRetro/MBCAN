//*******************************************************************************
//* Include-Dateien															    *
//* Modelleisenbahnsteuerung mit Atmel-Controller					 		    *
//*******************************************************************************
//* Version:			V1.0					  								*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_lib.h			  									*
//* Erstelldatum:		03.02.2008				  								*
//* Aenderungen:		---						  								*
//*******************************************************************************

#ifndef _mbc_lib_h_

#define _mbc_lib_h_   1

#include <avr/io.h>
#include <avr/interrupt.h>
#include <avr/eeprom.h>
#include <util/delay.h>
#include <stdio.h>
#include <string.h>

#include "mbc_defs.h"
#include "mbc_hw_intern.h"
#include "mbc_i2c_port.h"
#include "mbc_mcp2515.h"
#include "mbc_cs2_connect.h"

//*******************************************************************************
//* Befehlsadressen im CAN-Protokoll von Maerklin								*
//*******************************************************************************
//*-----------------------------------------------------------------------------*
//* A: 0x1800  DATA: 0x00000000													*
//*-----------------------------------------------------------------------------* 
//* s88-Reset-Signal -> Modul sendet s88-Daten auf den CAN-Bus 					*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1800  DATA: 0x00aaaabb													* 
//*-----------------------------------------------------------------------------*
//* aaaa -> s88-Modulhalbnummer								 					*
//* bb   -> s88-Inputwert 8 Bit													*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1810  DATA: 0xffffffff													* 
//*-----------------------------------------------------------------------------*
//* Neuanmeldung der Module an der mbc-Zentrale initiieren						*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1810  DATA: 0x00000000													* 
//*-----------------------------------------------------------------------------*
//* Erstanmeldung der Module an der mbc-Zentrale initiieren						*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1810  DATA: 0x00aabbbb													* 
//*-----------------------------------------------------------------------------*
//* Antwort der mbc-Zentrale mit Anmeldestep aa und Seriennummerteil bbbb		*
//*																				*
//* aa = 0x00		bbbb = Byte6 + Byte5 der Seriennummer						*
//* aa = 0x01		bbbb = Byte4 + Byte3 der Seriennummer						*
//* aa = 0x02		bbbb = Byte2 + Byte1 der Seriennummer						*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1811  DATA: 0x00aabbbb													* 
//*-----------------------------------------------------------------------------*
//* Antwort des Moduls mit Anmeldestep aa und Seriennummerteil bbbb			    *
//*																				*
//* aa = 0x00		bbbb = Byte6 + Byte5 der Seriennummer						*
//* aa = 0x01		bbbb = Byte4 + Byte3 der Seriennummer						*
//* aa = 0x02		bbbb = Byte2 + Byte1 der Seriennummer						*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1812  DATA: 0x0000aaaa													* 
//*-----------------------------------------------------------------------------*
//* Anforderung zur Uebertragung der Moduldaten an externen Abfrager			*
//*																				*
//* aaaa = mbc-Modulnummer, zugewiesen von der Zentrale							*
//*																				*
//*-----------------------------------------------------------------------------*
//* A: 0x1813  DATA: 0xaabbccdd													* 
//*-----------------------------------------------------------------------------*
//* Rueckmeldung des mbc-Moduls an den externen Anforderer						*
//* Moduldatenstep aa und Modulinformationen bbccdd								*
//*																				*
//* aa = 0x01		bb = MODTYP  cc = s88-Modulhalbnummer  dd = s88-Wert 8-Bit	*
//* aa = 0x02		bbccdd = Byte6 + Byte5 + Byte4 der Seriennummer			    *
//* aa = 0x03		bbccdd = Byte3 + Byte2 + Byte1 der Seriennummer			    *
//* aa = 0x04		bb = 0  ccdd = Versorgungsspannung							*
//* aa = 0x05		bb = 0  ccdd = Temperatur									*
//* aa = 0x06		bb = 0  ccdd = Decoderbasisadresse							*
//*																				*
//*******************************************************************************


#endif
