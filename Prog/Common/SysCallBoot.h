//
//  FUGK
//

#ifndef __SYS_CALL_BOOT_MODULE__
#define __SYS_CALL_BOOT_MODULE__

#include "gtypes.h"
#include "noinit.h"

#define phBEFORE    0
#define phAFTER     1
#define phTWICE     2

typedef int   (*modbus_func) (const byte *RecBuf,int RecLen, byte *SndBuf);
typedef dword (*pio_handler_func) (int Phase, dword id,dword status);
typedef void  (*handler_func) (void);

// sta³e dla funkcji setdebuglevel: pole module
#define mdALL             0x00
#define mdUSB             0x02

// przydzielanie pamiêci

typedef struct {
	dword start;
	dword end;
	dword cnt;
	dword ptr;
} THeapInfo;

#define NAME_LEN 12
typedef struct {
	dword size;
	char name[NAME_LEN];
} THeapHeader;

#define SET_OWN_NAME(nm) \
		{ \
			char *_bf_ = ((THeapHeader*)((dword)this-sizeof(THeapHeader)))->name; \
			strncpy(_bf_,nm,NAME_LEN-1); \
			_bf_[NAME_LEN-1]=0; \
		}
#define GET_OWN_NAME()  (((THeapHeader*)((dword)this-sizeof(THeapHeader)))->name)


typedef void (*_tick) (void);
typedef void (*_reset) (int tm);
typedef void (*_setmodbusproc) (modbus_func a_modbus_func);
typedef void (*_setdebuglevel) (int module, int level);
typedef void (*_registrpiohandler)(pio_handler_func piohandlerfunc);
typedef void (*_registerhndler)(handler_func handlerfunc);
typedef word (*_buildcrc)(const byte *p, int cnt);
typedef int  (*_extprogflash)(dword *dst, dword *src, int len);
typedef void* (*_malloc)(word size);
typedef void  (*_setheapend)(dword h_end);
typedef bool  (*_term_getkey)(char *key);
typedef void  (*_term_wrtbuf)(const char *buf, int size);
typedef void  (*_term_registerbuf)(char *buf, int size);
typedef void* (*_malloc_nm)(word size, const char *name);
typedef const THeapInfo* (*_getheapinfo)(void);



typedef struct{
    int                     vec_cnt;
    int                     ver;
    _tick                   __tick;
    _reset                  __reset;
    _setmodbusproc          __setmodbusproc;
    _setdebuglevel          __setdebuglevel;
    _registrpiohandler      __registrpiohandler;
    _registerhndler         __registertimerhandler;
    _registerhndler         __registersyshandler;
    _buildcrc               __buildcrc;
    _extprogflash           __extprogflash;
    _malloc                 __malloc;
    _setheapend             __setheapend;
    _term_getkey            __term_getkey;
    _term_wrtbuf            __term_wrtbuf;
    _term_registerbuf       __term_registerbuf;
    _malloc_nm              __malloc_nm;
	_getheapinfo 			__getheapinfo;

  } TSysCallFuncTab;



#endif
