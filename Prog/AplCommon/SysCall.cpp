#include "SysCall.h"
#include "SysCallBoot.h"
#include "SysExec.h"
#include "makros.h"
#include "makros.h"


bool CheckBootInterf()
{
  if ((SYSCALL(vec_cnt)!=sizeof(TSysCallFuncTab)/sizeof(int))) return(false);
  return(true);
}


word TCrc::Bild(const byte *p, int cnt)
{
  return(SYSCALL(__buildcrc)(p,cnt));
}

void TCrc::Set(byte *p, int cnt)
{
  word crc;

  crc=Bild(p,cnt);
  p+=cnt;
  *p++  = LO(crc);
  *p    = HI(crc);
}

bool TCrc::Check(const byte *p, int cnt)
{
  return(Bild(p,cnt)==0);
}



//----
void SysResetTm(int tm)
{
  SYSCALL(__reset)(tm);
}

void SysReset()
{
	SysResetTm(200);
}


void SysTick()
{
  SYSCALL(__tick)();
}

void SysRegModbusProc(modbus_func a_modbus_func)
{
  SYSCALL(__setmodbusproc)(a_modbus_func);
}

void SysSetDebugLevel(int module, int level)
{
  SYSCALL(__setdebuglevel)(module,level);
}

void SysRegPioHandle(pio_handler_func piohandlerfunc)
{
  SYSCALL(__registrpiohandler)(piohandlerfunc);
}

void SysRegSysHandler(handler_func handlerfunc)
{
  SYSCALL(__registersyshandler)(handlerfunc);
}

void SysRegTimerHandler(handler_func handlerfunc)
{
  SYSCALL(__registertimerhandler)(handlerfunc);
}

int ExtProgFlash(dword *dst, dword *src, int len)
{
  return (SYSCALL(__extprogflash)(dst,src,len));
}

void *SysMalloc(word size)
{
  return(SYSCALL(__malloc)(size));
}

void *malloc_nm(word size, const char *name)
{
  return(SYSCALL(__malloc_nm)(size,name));
}

void SysSetHeapEnd(dword h_end)
{
  SYSCALL(__setheapend)(h_end);
}

bool SysTermGetKey(char *Key)
{
  return(SYSCALL(__term_getkey)(Key));
}

void SysTermRegisterBuf(char *buf, int size)
{
  SYSCALL(__term_registerbuf)(buf,size);
}

void SysTermWriteBuf(const char *buf, int size)
{
  SYSCALL(__term_wrtbuf)(buf,size);
}

const THeapInfo *SysGetHeapInfo(void) {
	return SYSCALL(__getheapinfo)();
}


