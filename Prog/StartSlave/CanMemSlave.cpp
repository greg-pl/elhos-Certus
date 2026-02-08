#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "ErrorsDef.h"
#include "can.h"
#include "noinit.h"
#include "main.h"
#include "CanMem.h"
#include "CanMemSlave.h"

//------------------------------------------------------------------------------
// TCanMemSlave
//------------------------------------------------------------------------------

TCanMemSlave::TCanMemSlave(byte MyID, THdCan *HdCan) : TCanMem::TCanMem(MyID,HdCan)
{
  
}

int SlaveRecMsgCnt;

void TCanMemSlave::OnReciveMsg()
{
  static dword RecMask;
  static bool Working=false;
  static TCanMsg CanMsg0;

  bool DoSnd;
  byte fun;
  byte FrmNr;
  TCanMsg CanMsg;
  byte Nr,Val,ErrCode;
  byte CntToSnd;
  
//  printf("CANS_R ");
  SlaveRecMsgCnt++;
  
  if (RecBox->Pop(&CanMsg))
  {
    //ShowMsg("Msg",&CanMsg);
    FrmNr = GET_MSG_ID(CanMsg.ID);
//    printf("FrmNr=%u ",FrmNr);
    if (FrmNr==0)
    {
      CanMsg0 = CanMsg;
      RecMask = BildRecMask(GetFrameCnt(CanMsg0.DL));
      Working=true;
      switch(GetFunc(CanMsg0.DL)){
        case FUN_RD_MEM:
          memcpy(SndBuf,(void*)CanMsg.DH,GetArg1(CanMsg.DL));
          break;
        case FUN_DEV_INFO:
          LoadDevInfo(SndBuf);
          break;  
      }
//      printf("RecMask=%X ",RecMask);
    }
    else
    {
      if (GET_PRODUCER_ID(CanMsg0.ID) == GET_PRODUCER_ID(CanMsg.ID))
      {
        FrmNr--;
        FrmNr &= 0x1f;  // ograniczenie do zakresu [0..31]
        
        WrDword(&RecBuf[8*FrmNr+0],CanMsg.DL);
        WrDword(&RecBuf[8*FrmNr+4],CanMsg.DH);
        RecMask &= ~(1 <<FrmNr);
      }
    }
    
    if (Working && RecMask==0)
    {
      Working=false;
      DoSnd=true;
      fun = GetFunc(CanMsg0.DL);
//      printf("fun=%c ",fun);
      CntToSnd = 0;
      switch(fun){
        case FUN_DEV_INFO:
          CntToSnd = 12;                  // iloœæ danych do odczytania
          PrepareSendDataBuf(GET_PRODUCER_ID(CanMsg0.ID),CntToSnd);
          CanMsg.DL = BuildFunDWord(GetFrameCnt(CntToSnd),FUN_DEV_INFO,CntToSnd,0);
          CanMsg.LEN = 3;
          break;
        case FUN_RD_MEM:
          CntToSnd = GetArg1(CanMsg0.DL);  // iloœæ danych do odczytania
          PrepareSendDataBuf(GET_PRODUCER_ID(CanMsg0.ID),CntToSnd);
          CanMsg.DL = BuildFunDWord(GetFrameCnt(CntToSnd),FUN_RD_MEM,CntToSnd,0);
          CanMsg.LEN = 3;
          break;
        case FUN_WR_MEM:
          memcpy((void*)CanMsg0.DH,RecBuf,GetArg1(CanMsg0.DL));
          CanMsg.DL = BuildFunDWord(0,FUN_WR_MEM,GetArg1(CanMsg0.DL),0);
          CanMsg.LEN = 3;
          break;
        case FUN_RD_CTRL:
          Nr = GetArg1(CanMsg0.DL);
          if (Nr<MAX_CTRL)
          {
            Val = TabSysCtrl[Nr];
            CanMsg.DL = BuildFunDWord(0,FUN_RD_CTRL,Nr,Val);
          }
          else
          {
            ErrCode  = stCAN_Base - stCAN_BadCtrlNr;
            CanMsg.DL = BuildFunDWord(0,FUN_WR_CTRL | 0x80,ErrCode,0);
          }
          CanMsg.LEN = 4;
          break;
        case FUN_WR_CTRL:
          Nr = GetArg1(CanMsg0.DL);
          if (Nr<MAX_CTRL)
          {
            Val = GetArg2(CanMsg0.DL);
            TabSysCtrl[Nr]=Val;
            CanMsg.DL = BuildFunDWord(0,FUN_WR_CTRL,Nr,Val);
          }
          else
          {
            ErrCode  = stCAN_Base - stCAN_BadCtrlNr;
            CanMsg.DL = BuildFunDWord(0,FUN_WR_CTRL | 0x80,ErrCode,0);
          }
          CanMsg.LEN = 4;
          break;
        default:
          DoSnd=false;  
      }          
      if (DoSnd)
      {
        CanMsg.ID  = BUILD_ID(CAN_SRV_MEMORY,GET_PRODUCER_ID(CanMsg0.ID),FMyID,0);
        //ShowMsg("Push0",&CanMsg);
        SndBox->Push(&CanMsg);
        if (CntToSnd!=0)
        {
          SendDataBuf();
        }
        SndBox->SendFirstFrame();
      }        
    }
  }
  //printf("\r\n");
}

  dword GID;

void TCanMemSlave::Start()
{
  dword ID;
  
  ID = BUILD_MASK(CAN_SRV_MEMORY,FMyID);
  GID=ID;
  RecBox->StartListen(ID,CAN_MAM_VALUE);
}
