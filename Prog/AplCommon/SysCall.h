#ifndef __SYS_CALL_MODULE__
#define __SYS_CALL_MODULE__

#include "_ansi.h"
#include "gtypes.h"
#include "SysCallBoot.h"

#ifdef __cplusplus

#include "CrcFunc.h"

#endif

_BEGIN_STD_C

void SysReset(void);
void SysResetTm(int tm);
void SysTick(void);
void SysRegModbusProc(modbus_func a_modbus_func);
void SysSetDebugLevel(int module, int level);
void SysRegPioHandle(pio_handler_func piohandlerfunc);
void SysRegSysHandler(handler_func handlerfunc);
void SysRegTimerHandler(handler_func handlerfunc);
int  ExtProgFlash(dword *dst, dword *src, int len);
void *SysMalloc(word size);
void SysSetHeapEnd(dword h_end);
bool SysTermGetKey(char *Key);
void SysTermRegisterBuf(char *buf, int size);
void SysTermWriteBuf(const char *buf, int size);
bool CheckBootInterf(void);
const THeapInfo *SysGetHeapInfo(void);
//void *malloc_nm(word size, const char *name);



_END_STD_C


#endif
