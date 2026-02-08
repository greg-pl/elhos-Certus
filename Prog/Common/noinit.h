#ifndef __NOINIT_BOARD__
#define __NOINIT_BOARD__

#include "_ansi.h"
#include "gtypes.h"

#ifndef __ASSEMBLY__

#define __NO_INIT  __attribute__ ((section (".noinit")))

//nie inicjowane dla czêci MAIN
#define __NO_INIT2 __attribute__ ((section (".noinit2")))

//zmienne FLAGS
#define __FLAGS    __attribute__ ((section (".flags")))


#define __CFG_CPY  __attribute__ ((section (".cfgcpy")))
#define __NO_INITB  __attribute__ ((section (".noinitb")))



_BEGIN_STD_C

typedef struct {
  dword StartCnt;
  dword CallPhase;
  dword UserProgExist;
  dword ResetSrc;
  byte  HotStart;   //0x10
  byte  HdwVer;	   //0x11
  byte  HdwVerOk;	//0x12
  byte  free;	//0x13
  dword RestartKind;	//0x14
  volatile dword timestamp; //0x18
  int   syserror;   // niezgodnosc systemu wykryta przez main
  dword flag1;
  dword SysAbortRegPC; //+40
  dword SysAbortSign;  //+44
  dword free2; //+48
  dword free3; //+52
} TNoInitRec;


extern __NO_INIT  volatile TNoInitRec NIR;

// wersje hardware przechwywane w zmiennej NIR.HdwVer
enum {
       HDW2=2,
       HDW5=5,
       HDW6=6,
       HDW9=9,
      };


// RestartKind
#define START_MONITOR  0x22334401
#define START_NORMAL   0x00000000

volatile dword gettickcount(void);
volatile dword getusertickcount(void);
void zeromilisek(void);
void InitSFLAGS(void);
void *malloc_nm(word size, const char *name);



extern byte _sproduc2;

#define BIOS_END ((dword)&_sproduc2)
#define SYS_CONT (AT91C_IFLASH+3*AT91C_IFLASH_LOCK_REGION_SIZE)


#define SYSCALL_TAB_VEC   0x100020
#define CANCALL_TAB_VEC   0x100024
#define USBCALL_TAB_VEC   0x100028
#define DATASTRMCALL_TAB_VEC   0x10002C


#define SFLAGS_START      0x22775522
#define SFLAGS_SIGN       0xEEFF1122

typedef struct {
    dword CurrTime;   // Czas bie¿¹cy
    dword PilotNr;     // numer pilota serwisowego
    dword WrSysCfg;
    dword WrCfg;
    dword Sign;
  }TSysFlags;

extern __FLAGS  volatile TSysFlags SFLAGS;
extern __CFG_CPY  dword CfgPcBuf[] ;

typedef void (*fp) (void);

typedef struct {
  fp   VecProgStart;
  fp   Vec1;
  fp   Vec2;
  fp   Vec3;
  fp   Vec4;
  fp   Vec5;
  fp   Vec6;
  fp   Vec7;
  char Sign[16];
  dword Size;
  word CRC;
  char Free[10];
  char DataTxt[16];
  char TimeTxt[16];
  char VerTxt[8];
  char RevTxt[8];
} TProgHeader;

#define PROG_HEADER  ((TProgHeader*)SYS_CONT)

#endif // __ASSEMBLY__

#define PROG_SIGN 0,1,2,3,4,5,6,7,0xAA,0x55,0xCC,0x33,0x11,0x22,0xAA,0x44

_END_STD_C


#endif
