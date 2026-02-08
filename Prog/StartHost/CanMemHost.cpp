#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "ErrorsDef.h"
#include "can.h"
#include "noinit.h"
#include "main.h"
#include "CanMem.h"
#include "CanMemHost.h"


//------------------------------------------------------------------------------
// TCanMemHost
//------------------------------------------------------------------------------


TCanMemHost::TCanMemHost(byte MyID, THdCan *HdCan) : TCanMem::TCanMem(MyID,HdCan) {
	SET_OWN_NAME("TCanMemHost");
	FWorking=false;
}

void TCanMemHost::OnReciveMsg()
{
  static dword RecMask;

  TCanMsg CanMsg;
  byte FrmNr;
  byte RecFrmCnt;
  byte fun;

  //printf("CANH_R TT=%u ",gettickcount());
  if (RecBox->Pop(&CanMsg))
  {
    //ShowMsg("Msg",&CanMsg);
    //printf("P=%u ID=%u ",GET_PRODUCER_ID(CanMsg.ID),FConsumerID);
    if (GET_PRODUCER_ID(CanMsg.ID)==FConsumerID)  // czy ramka z obs³ugiwanego NOD'a
    {
      FrmNr = GET_MSG_ID(CanMsg.ID);
      //printf("FrmNr=%u ",FrmNr);
      if (FrmNr==0)
      {
        RecFrmCnt = GetFrameCnt(CanMsg.DL);
        fun = GetFunc(CanMsg.DL);
        if ((fun & 0x7f) == (FWorkFun & 0x7f))  // w bicie 0x80 przesy³ana jest informacja o b³edzie
        {
          if ((fun & 0x80)==0)
          {
            FErrCode = stOK;
            if (FWorkFun==FUN_RD_CTRL)
            {
              *((byte*)FDataPtr) = GetArg2(CanMsg.DL);
            }
          }
          else
          {
            FErrCode = stCAN_Base - GetArg1(CanMsg.DL);
          }
        }
        else
        {
          RecFrmCnt=0;
          FErrCode = stCAN_BadRplFun;
        }
        RecMask = BildRecMask(RecFrmCnt);
        //printf("RecFrmCnt=%u RecMask=%08X ",RecFrmCnt,RecMask);
      }
      else
      {
        FrmNr--;
        RecMask &= ~(1<<FrmNr);
        FrmNr &= 0x1f;
        WrDword(&RecBuf[FrmNr*8+0],CanMsg.DL);
        WrDword(&RecBuf[FrmNr*8+4],CanMsg.DH);
      }
      //printf("RecMask=%08X ",RecMask);
      if (RecMask==0)
      {
        switch(FWorkFun){
          case FUN_RD_MEM:
            memcpy(FDataPtr,RecBuf,FRdDtCnt);
            break;
          case FUN_DEV_INFO:
            memcpy(FDataPtr,RecBuf,8);
            memcpy(FVecPtr,&RecBuf[8],4);
            break;
        }
        FWorking=false;
        *FDoneFlag=true;
      }
    }
  }
  //printf("\r\n");

}



int TCanMemHost::StartKonwers1(bool *DoneFlag,TCanMsg *CanMsg)
{
  if (!FWorking)
  {
    CanMsg->ID = SET_ACK_BIT(CanMsg->ID);
    SndBox->Clear();
    RecBox->Clear();
    SndBox->Push(CanMsg);
    //ShowMsg("StartKonwers",CanMsg);
    FDoneFlag = DoneFlag;
    *FDoneFlag=false;
    FWorking=true;
    FConsumerID = GET_CONSUMER_ID(CanMsg->ID);
    FWorkFun    = GetFunc(CanMsg->DL);

    return(stOK);
  }
  else
    return(stBusy);
}

int TCanMemHost::SendFirstFrame()
{
  FStartTime = gettickcount();
  SndBox->SendFirstFrame();
  RecBox->StartListen(BUILD_MASK(CAN_SRV_MEMORY,FMyID),CAN_MAM_VALUE);
  //printf("TT=%u ",gettickcount());
  return(stOK);
}

int TCanMemHost::StartKonwers(bool *DoneFlag,TCanMsg *CanMsg)
{
  int st;

  st =  StartKonwers1(DoneFlag,CanMsg);
  if (st==stOK)
  {
    SendFirstFrame();
  }
  return(st);
}



int TCanMemHost::RdMem(bool *DoneFlag, byte DevID, void *Buffer, int Adr, byte Cnt)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,DevID,FMyID,0);
  CanMsg.DL  = BuildFunDWord(0,FUN_RD_MEM,Cnt,0);
  CanMsg.DH  = Adr;
  CanMsg.LEN = 8;
  FDataPtr   = Buffer;
  FRdDtCnt   = Cnt;

  return(StartKonwers(DoneFlag,&CanMsg));
}


int TCanMemHost::WrMem(bool *DoneFlag, byte DevID, const void *Buffer, int Adr, byte Cnt)
{
  TCanMsg CanMsg;
  int st;

  memcpy(SndBuf,Buffer,Cnt);
  PrepareSendDataBuf(DevID,Cnt);

  CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,DevID,FMyID,0);
  CanMsg.DL  = BuildFunDWord(GetFrameCnt(Cnt),FUN_WR_MEM,Cnt,0);
  CanMsg.DH  = Adr;
  CanMsg.LEN = 8;

  st=StartKonwers1(DoneFlag,&CanMsg);
  if (st==stOK)
  {
    SendDataBuf();
    SendFirstFrame();
  }
  return(st);
}

int TCanMemHost::RdCtrl(bool *DoneFlag, byte DevID, byte Nr, byte *val)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,DevID,FMyID,0);
  CanMsg.DL  = BuildFunDWord(0,FUN_RD_CTRL,Nr,0);
  CanMsg.LEN = 3;
  FDataPtr = val;
  return(StartKonwers(DoneFlag,&CanMsg));
}

int TCanMemHost::WrCtrl(bool *DoneFlag, byte DevID, byte Nr, byte val)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,DevID,FMyID,0);
  CanMsg.DL  = BuildFunDWord(0,FUN_WR_CTRL,Nr,val);
  CanMsg.LEN = 4;
  return(StartKonwers(DoneFlag,&CanMsg));
}

int TCanMemHost::RdDevInfo(bool *DoneFlag, byte DevID, void *Name, void *Vec)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,DevID,FMyID,0);
  CanMsg.DL  = BuildFunDWord(0,FUN_DEV_INFO,0,0);
  CanMsg.LEN = 2;
  FDataPtr = Name;
  FVecPtr  = Vec;
  return(StartKonwers(DoneFlag,&CanMsg));
}

void TCanMemHost::CancelWorking()
{
  FWorking=false;
  FConsumerID = 0;
  FWorkFun    = 0;
}



int TCanMemHost::GetLastStatus()
{
  return(FErrCode);
}

void TCanMemHost::Tick()
{
  if (FWorking)
  {
    if (gettickcount()-FStartTime>TIME_OUT)
    {
      FWorking=false;
      *FDoneFlag=true;
      FErrCode=stCAN_TimeOut;
    }
  }
}

