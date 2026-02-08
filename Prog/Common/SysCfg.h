#ifndef __PRODUCER_MODULE__
#define __PRODUCER_MODULE__

#include "gtypes.h"
#include "_ansi.h"

_BEGIN_STD_C

#define PRODUC1_SEC  __attribute__ ((section (".producer")))

#define HISTORY_DEEP  32
typedef struct{
  word Data;
  word PilotNr;
  } THistInfo;

typedef union {
  struct {
    byte DevTyp;
    byte DevTypVer;
    byte CanID;
    byte DebugCons;
    byte Free[12];
    char Name[16];
    char NS[8];
    char MAC[6]; //MAC adress dla ethernetu
    char Free2[2];
    dword KalibrTime;   // czas kalibracji
    word PilotNr;       // numer pilota
    char Free3[10];
    THistInfo HistInfo[HISTORY_DEEP];
  } R;
  struct {
    byte  buf[0x100-4];
    word  Space;
    word  CRC;
  }R2;
}TSysCfg; // 256 bytes;


extern TSysCfg SysCfg;

extern bool InitSysCfgData(void);
extern bool WriteSysCfgData(TSysCfg *Dt);
extern bool WritePcSysCfgData(void);
extern bool SaveKalibInfo(dword packTm, word PilotNr);
extern void ShowSysCfg(void);




_END_STD_C

#endif
