#ifndef interrupt_utils_
#define interrupt_utils_

#include "gtypes.h"
#include "_ansi.h"

_BEGIN_STD_C

dword disableIRQ(void);
dword enableIRQ(void);
dword restoreIRQ(dword oldCPSR);
dword disableFIQ(void);
dword enableFIQ(void);
dword restoreFIQ(dword oldCPSR);

_END_STD_C

#endif

