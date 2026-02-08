#ifndef __APL_COMMON_MODULE__
#define __APL_COMMON_MODULE__

#include "pio.h"
#include "_ansi.h"
#include "gtypes.h"

_BEGIN_STD_C


extern const Pin *pinsTest;
extern const Pin USBPin[];

extern void Welcome(const char *Name);


extern bool GetLed(byte LedNr);
extern void ExecSysFlags(void);



_END_STD_C

#endif
