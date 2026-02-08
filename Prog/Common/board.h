#ifndef __DEF_BOARD__
#define __DEF_BOARD__

#include "AT91SAM7XC256.h"

#define BOARD_MAINOSC           16000000  // [Hz]
#define BOARD_MCK               48000000  // [Hz]

//WatchDog, kasowanie
#define WDT_RSTT	0xA5000001
#define WDT_RESTART	(AT91C_BASE_WDTC->WDTC_WDCR = WDT_RSTT)


#ifdef BOARD_HOST_V5

#include "board_host_v5.h"

#endif

#ifdef BOARD_HOST_V2

#include "board_host_v2.h"

#endif

#ifdef BOARD_HOST

#include "board_host.h"

#endif

#ifdef BOARD_AN8DG8

#include "board_An8Dg8.h"

#endif

#ifdef BOARD_AN8DG8_V2

#include "board_An8Dg8_v2.h"

#endif

#ifdef BOARD_CANBUS

#include "board_CanBus.h"

#endif

#ifdef BOARD_EL0050

#include "board_EL0050.h"

#endif

#endif

