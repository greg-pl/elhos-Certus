#ifndef __MAIN_BOARD__
#define __MAIN_BOARD__

#include "_ansi.h"

_BEGIN_STD_C

#include "pio.h"
#include "gtypes.h"
#include "SysCallBoot.h"
#include "CanCallBoot.h"
#include "UsbCallBoot.h"
#include "DataStrmCallBoot.h"

typedef struct {
    dword Sign;              //
    dword Ver;
    dword *ProgBufAddr;
    dword ProgBufSize;
    void *BurnDataVec;
} TVecTable;

#define MAX_CTRL 0x10
extern volatile byte TabSysCtrl[MAX_CTRL];


extern const Pin *pinsTest;
extern const Pin pinsSPI[];

extern const Pin USBPin[];


extern TVecTable VecTable;
extern const TSysCallFuncTab SysCallFuncTab;
extern const TCanCallFuncTab CanCallFuncTab;
extern const TUsbCallFuncTab UsbCallFuncTab;
extern const TDataStrmCallFuncTab DataStrmCallFuncTab;

/*
#define PIN1_DN   PIO_Clear(&pinsSPI[0])
#define PIN1_UP   PIO_Set(&pinsSPI[0])
#define PIN1_CPL  PIO_Cpl(&pinsSPI[0])
#define PIN2_DN   PIO_Clear(&pinsSPI[3])
#define PIN2_UP   PIO_Set(&pinsSPI[3])
#define PIN2_CPL  PIO_Cpl(&pinsSPI[3])
#define PIN1_DN   PIO_Clear(&pinsTest[0])
#define PIN1_UP   PIO_Set(&pinsTest[0])
#define PIN1_CPL  PIO_Cpl(&pinsTest[0])
#define PIN2_DN   PIO_Clear(&pinsTest[1])
#define PIN2_UP   PIO_Set(&pinsTest[1])
#define PIN2_CPL  PIO_Cpl(&pinsTest[1])
*/



extern void LoadDevInfo(byte *buf);
extern void wait(dword dt);
extern bool iskey(void);
extern byte getkey(void);
extern byte inkey(void);
extern void SendStdMessage(byte DstID, byte Len, byte MsgID, dword DL,dword DH);
extern int ExtProgFlash(dword *dst, dword *src, int len);
extern void SetLed(byte LedNr, byte State);




extern byte HdwVer;

_END_STD_C

#endif
