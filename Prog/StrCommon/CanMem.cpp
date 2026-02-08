#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "ErrorsDef.h"
#include "can.h"
#include "CanMem.h"
#include "noinit.h"
#include "main.h"


//------------------------------------------------------------------------------
// TCanMem
//------------------------------------------------------------------------------


TCanMem::TCanMem(byte MyID, THdCan *HdCan)
{
  SET_OWN_NAME("TCanMem");
  FHdCan = HdCan;
  FMyID  = MyID;
  RecBox = new TMailBox(this,FHdCan,4,RD_MAILBOX);
  SndBox = new TMailBox(this,FHdCan,4,WR_MAILBOX);
  RecBuf = (byte*)malloc_nm(BUF_SIZE,"Can_RecBuf");
  SndBuf = (byte*)malloc_nm(BUF_SIZE,"Can_SndBuf");
  FHdCan->AddMailBoxObj(RecBox);
  FHdCan->AddMailBoxObj(SndBox);

  FSndDtPtr=0;
  FDtCnt=0;
}


// wykorzystanie pÛl Arg1 i Arg2
// zapytanie
//   FUN_RD_MEM   Arg1=Cnt  Arg2=?
//   FUN_WR_MEM   Arg1=Cnt  Arg2=?
//   FUN_RD_CTRL  Arg1=NrCtrl Arg2=?
//   FUN_WR_CTRL  Arg1=NrCtrl Arg2=Val
// odpowiedü
//   FUN_RD_MEM   Arg1=Cnt  Arg2=?
//   FUN_WR_MEM   Arg1=Cnt  Arg2=?
//   FUN_RD_CTRL  Arg1=NrCtrl Arg2=Val
//   FUN_WR_CTRL  Arg1=NrCtrl Arg2=Val
// odpowiedü z b≥edem
//   Arg1=ErrCode Arg2=?

dword  TCanMem::BuildFunDWord(byte FrameCnt, byte Fun, byte Arg1, byte Arg2)
{
  dword w;

  w = FrameCnt | (Fun<<8) | (Arg1<<16) | (Arg2 << 24);
  return(w);
}

byte TCanMem::GetFunc(dword Dt)
{
  return((Dt>>8) & 0xff);
}

byte TCanMem::GetFrameCnt(dword Dt)
{
  return(Dt & 0xff);
}

byte TCanMem::GetArg1(dword Dt)
{
  return((Dt>>16) & 0xff);
}

byte TCanMem::GetArg2(dword Dt)
{
  return((Dt>>24) & 0xff);
}




dword  TCanMem::RdDword(const byte *ptr)
{
  dword w;

  w = *ptr++;
  w |= (*ptr++) << 8;
  w |= (*ptr++) << 16;
  w |= (*ptr++) << 24;

  return(w);
}

void   TCanMem::WrDword(byte *ptr, dword d)
{
  *ptr++ = d;
  *ptr++ = d>>8;
  *ptr++ = d>>16;
  *ptr++ = d>>24;
}


dword TCanMem::BildRecMask(dword Nr)
{
  dword m,w;
  if (Nr>32) Nr=32;

  m=0x01;
  w=0;
  while(Nr)
  {
    w |= m;
    m<<=1;
    Nr--;
  }
  return(w);
}

int TCanMem::GetFrameCnt(int size)
{
  return((size + 7)/8);
}


void   TCanMem::PrepareSendDataBuf(byte DestID, int DtCnt)
{
  FDstID = DestID;
  FSndDtPtr=0;
  FDtCnt=DtCnt;
}


void TCanMem::SendDataBuf()
{
  TCanMsg CanMsg;
  byte FrNr;
  int  L;

  while (FSndDtPtr<FDtCnt && SndBox->AnyFree())
  {
    FrNr = FSndDtPtr / 8;
    L = FDtCnt-FSndDtPtr;
    if (L>8) L=8;
    CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,FDstID,FMyID,1+FrNr);
    CanMsg.DL  = RdDword(&SndBuf[FSndDtPtr+0]);
    CanMsg.DH  = RdDword(&SndBuf[FSndDtPtr+4]);
    CanMsg.LEN = L;
    FSndDtPtr  += L;

    SndBox->Push(&CanMsg);
  }
}

void TCanMem::OnSendMsg()
{
  // Uzupe≥nianie kolejki do wysy≥ania
  //printf("OnSendMsg ");
  SendDataBuf();
}





