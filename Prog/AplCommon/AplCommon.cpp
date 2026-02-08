#include "stdio.h"
#include "AplCommon.h"

#include "pio.h"
#include "board.h"
#include "StrUtils.h"
#include "SysCfg.h"
#include "noinit.h"
#include "main.h"
#include "Config.h"



void Welcome(const char *Name)
{
  TVer Ver;
  char buf[40];

  printf("\r\n\n** %s **\r\n",Name);
  printf("Name=[%s], Typ=%u,%u CanID=%u\r\n",
    SysCfg.R.Name,
    SysCfg.R.DevTyp,
    SysCfg.R.DevTypVer,
    SysCfg.R.CanID);
  if (GetMainSoftVer(&Ver))
  {
    DtTmToStr(buf,&Ver.Tm);
    printf("Ver. %u.%03u, %s HDW=%u\r\n",Ver.Ver,Ver.Rev,buf,NIR.HdwVer);
  }
}  

void ExecSysFlags()
{
  SFLAGS.Sign=SFLAGS_SIGN;
  if (SFLAGS.WrSysCfg!=0)
  {
    if (SFLAGS.WrSysCfg==SFLAGS_START)
    {
      SFLAGS.WrSysCfg=0;      
      SaveKalibInfo(SFLAGS.CurrTime,SFLAGS.PilotNr);
      WritePcSysCfgData();
      wait(500);
      SysReset();
    }
    SFLAGS.WrSysCfg=0;
  }    
  if (SFLAGS.WrCfg!=0)
  {
    if (SFLAGS.WrCfg==SFLAGS_START)
    {
      SFLAGS.WrCfg=0;
      SaveKalibInfo(SFLAGS.CurrTime,SFLAGS.PilotNr);
      WritePcDevCfgData();
      wait(500);
      SysReset();
    }
    SFLAGS.WrCfg=0;
  }    
}
