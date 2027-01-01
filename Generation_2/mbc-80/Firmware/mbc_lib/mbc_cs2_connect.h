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
	
	#define _mbc_cs2_connect_h_   1

	#define S88MOD_EIN            0x02
	#define S88MOD_AUS            0x01

	#define S88DIV_EIN            0x03
	#define S88DIV_AUS            0x01

	#define MMADDR_EIN            0x02
	#define MMADDR_AUS            0x01

	//*******************************************************************************
	//*  Definition der externen Funktionen											*
	//*******************************************************************************

	flag_t mbc_cs2_init(unsigned char sys_initial[]);
	flag_t mbc_cs2_check(can_t *msg);

#endif
