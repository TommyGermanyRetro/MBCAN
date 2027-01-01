//*******************************************************************************
//* CS2-Connect-Funktionen												   		*
//* zum Anmelden von MBCAN-Decodern an die CS2									*
//*******************************************************************************
//* Version:			V1.0													*
//* Autor:				Dr.-Ing. Thomas Wiesner									*
//* Dateiname:			mbc_cs2_connect.h										*
//* Erstelldatum:		07.10.2009												*
//* Aenderungen:		---								  						*
//*******************************************************************************

#ifndef _mbc_cs2_connect_h_
#define _mbc_cs2_connect_h_

//*******************************************************************************
//*  Definition der externen Funktionen											*
//*******************************************************************************

unsigned int mbc_cs2_init(unsigned char ModNum_2, unsigned char ModNum_1, unsigned char ArtNum_4, unsigned char ArtNum_3, unsigned char ArtNum_2, unsigned char ArtNum_1, unsigned char sys_sernum[], unsigned int dec_base_addr, unsigned char s88_bus_nr, unsigned char s88_mod_nr, unsigned char s88_hl, unsigned int *vspg, unsigned int *temp);

unsigned char mbc_cs2_check(can_t *msg);

#endif
