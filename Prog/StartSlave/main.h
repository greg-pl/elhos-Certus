#ifndef __MAIN_BOARD__
#define __MAIN_BOARD__

#include "_ansi.h"

_BEGIN_STD_C

#include "pio.h"
#include "gtypes.h"
#include "SysCallBoot.h"
#include "CanCallBoot.h"

typedef struct {
    dword Sign;              // 
    dword Ver; 
    dword *ProgBufAddr;
    dword ProgBufSize;
    void *BurnDataVec;
} TVecTable;

#define MAX_CTRL 0x10
extern volatile byte TabSysCtrl[MAX_CTRL];

extern const Pin pinsLeds[];
extern const Pin pinsTest[];
extern const Pin USBPin[];


extern TVecTable VecTable; 
extern const TSysCallFuncTab SysCallFuncTab;
extern const TCanCallFuncTab CanCallFuncTab;


#define PIN1_DN   PIO_Clear(&pinsTest[0])
#define PIN1_UP   PIO_Set(&pinsTest[0])
#define PIN1_CPL  PIO_Cpl(&pinsTest[0])
#define PIN2_DN   PIO_Clear(&pinsTest[1])
#define PIN2_UP   PIO_Set(&pinsTest[1])
#define PIN2_CPL  PIO_Cpl(&pinsTest[1])


#define LED1_ON   PIO_Clear(&pinsLeds[0])
#define LED1_OFF  PIO_Set(&pinsLeds[0])
#define LED1_CPL  PIO_Cpl(&pinsLeds[0])

#define LED2_ON   PIO_Clear(&pinsLeds[1])
#define LED2_OFF  PIO_Set(&pinsLeds[1])
#define LED2_CPL  PIO_Cpl(&pinsLeds[1])

#define LED3_ON   PIO_Clear(&pinsLeds[2])
#define LED3_OFF  PIO_Set(&pinsLeds[2])
#define LED3_CPL  PIO_Cpl(&pinsLeds[2])

#define LED4_ON   PIO_Clear(&pinsLeds[3])
#define LED4_OFF  PIO_Set(&pinsLeds[3])
#define LED4_CPL  PIO_Cpl(&pinsLeds[3])

extern void LoadDevInfo(byte *buf);
extern void wait(dword dt);
extern bool iskey(void);
extern byte getkey(void);
extern byte inkey(void);
extern void SendStdMessage(byte DstID, byte Len, byte MsgID, dword DL,dword DH);
extern int ExtProgFlash(dword *dst, dword *src, int len);

_END_STD_C

#endif
