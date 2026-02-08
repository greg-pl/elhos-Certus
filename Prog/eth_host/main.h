#ifndef __MAIN_BOARD1__

#define __MAIN_BOARD1__

#include "_ansi.h"

_BEGIN_STD_C

#include "pio.h"
#include "gtypes.h"
#include "SysCall.h"
#include "CanCallBoot.h"
#include "ModbusMaster.h"

#define MAX_CTRL 0x10

extern void wait(dword dt);

#ifdef __cplusplus

#include "CanBootClass.h"
extern TCanMsgClass *CanStdMsg;
extern TCanMsgClass *CanIrqMsg;
extern TModbusMaster *ModbusMaster;
extern word Start2Sign;
extern word Loop2Sign;
extern word Irq1Sign;
extern word Irq2Sign;
extern word Irq3Sign;

#endif

int GlProceedMsg(TCanUsrMsg *Rpl, TCanUsrMsg *Msg);
void SendDeviceState(void);
void ZeroDeviceState(void);
byte GetDevInfoSpecData(byte nr);
byte GetRandomizeByte(void);
int SendStreamMsg(TCanUsrMsg *UMsg);
void StartPomiarFunc(bool MotocyklMode);
void PinUp(byte pinNr);
void PinDn(byte pinNr);
void AwariaOff(byte Reason);
void ResetTm(int tm);
void waitAndTickSys(dword dt);

enum {
	awPILOT = 1,    // awaryjne wy³aczenie po przytrzymaniu pilota
	awROLKI,      // awaryjne wy³aczenie po zjechaniu z rolek
	awPCOUT,      // awaryjne wy³aczenie po braku komunikacji z PC
	awROLKI_INFO, // awaryjne wy³aczenie po zaniku informacji z rolek
	awMODBUS_NOWORK,
// awaryjne wy³aczenie zasilania falowników po braku odpowiedzi na Modbusie
};

enum {
	strAMORTYZ_LEWY = 0,
	strAMORTYZ_PRAWY = 1,
	strFALOWNIKI = 2,
	strHAMLEWY_PRZOD = 2,  	// silnik napêdzaj¹cy rolkê Lew¹, kierunek do przodu
	strHAMLEWY_TYL = 3,		// silnik napêdzaj¹cy rolkê Lew¹, kierunek do ty³u
	strHAMPRAWY_PRZOD = 4,
	strHAMPRAWY_TYL = 5,
	strHAMLEWY_PREDKOSC = 6,
	strHAMPRAWY_PREDKOSC = 7
};

enum {
	fal_LEFT = 1,  // numer falownika lewego na magistrali MODBUS
	fal_RIGHT = 2
// numer falownika prawego na magistrali MODBUS
};

namespace std {
extern signed int printf(const char *pFormat, ...);
}

_END_STD_C


#endif
