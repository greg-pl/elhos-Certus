#include "string.h"
#include "stdio.h"

#include "SysCfg.h"
#include "ErrorsDef.h"
#include "CrcFunc.h"
#include "main.h"
#include "StrUtils.h"
#include "noinit.h"

TSysCfg SysCfg PRODUC1_SEC;



bool InitSysCfgData()
{
  TSysCfg Tmp;

  if (TCrc::Check((byte*)(&SysCfg), sizeof(SysCfg))==false)
  {
    memset(&Tmp,0,sizeof(Tmp));
    Tmp.R.CanID = 30;
    strcpy(Tmp.R.Name,"????");
    strcpy(Tmp.R.NS,"???");
    WriteSysCfgData(&Tmp);
    return(false);
  }
  return(true);
}


bool WriteSysCfgData(TSysCfg *Dt)
{
  TCrc::Set((byte*)Dt,sizeof(SysCfg)-2);
  return(ExtProgFlash((dword*)&SysCfg,(dword*) Dt,sizeof(SysCfg))==stOK);
}



bool WritePcSysCfgData()
{
  return(ExtProgFlash((dword*)&SysCfg,(dword*)CfgPcBuf,sizeof(SysCfg))==stOK);
}


bool SaveKalibInfo(dword packTm, word PilotNr)
{
  TSysCfg Cp;
  int i;
  TDATE Tm;
  word pDT;

  Cp = SysCfg;

  UnPackTime(Cp.R.KalibrTime,&Tm);
  pDT = PackDate(&Tm);

  if (pDT!=Cp.R.HistInfo[0].Data)
  {
    for(i=HISTORY_DEEP-2;i>=0;i--)
    {
      Cp.R.HistInfo[i+1]=Cp.R.HistInfo[i];
    }
    Cp.R.HistInfo[0].Data=pDT;
    Cp.R.HistInfo[0].PilotNr=Cp.R.PilotNr;
  }
  Cp.R.PilotNr = PilotNr;
  Cp.R.KalibrTime=packTm;
  return(WriteSysCfgData(&Cp));
}


void ShowSysCfg()
{
  char buf[30];
  TDATE Tm;
  int   i;

  printf("DevType,Ver = %u,%u\r\n",SysCfg.R.DevTyp,SysCfg.R.DevTypVer);
  printf("CanID       = %u\r\n",SysCfg.R.CanID);
  printf("DebugCons   = %u\r\n",SysCfg.R.DebugCons);
  printf("Name        = %s\r\n",SysCfg.R.Name);
  printf("NS          = %s\r\n",SysCfg.R.NS);

  UnPackTime(SysCfg.R.KalibrTime,&Tm);
  DtTmToStr(buf,&Tm);

  printf("KalibrTime  = %s\r\n",buf);
  printf("PilotNr     = %u\r\n",SysCfg.R.PilotNr);
  wait(250);
  for(i=0;i<HISTORY_DEEP;i++)
  {
    if (SysCfg.R.HistInfo[i].Data!=0)
    {
      UnPackDate(SysCfg.R.HistInfo[i].Data,&Tm);
      DateToStr(buf,&Tm);
      printf("%u.PilotNr=%u Data=%s\r\n",i+1,SysCfg.R.HistInfo[i].PilotNr,buf);
    }
    else
    {
      printf("%u.EMPTY\r\n",i+1);
    }
  }
}




