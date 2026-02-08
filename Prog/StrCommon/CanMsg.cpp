#include "stdlib.h"
#include "stdio.h"
#include "string.h"

#include "main.h"
#include "Can.h"
#include "CanMsg.h"
#include "CanCallBoot.h"

TCanMessage::TCanMessage(byte aMyID, byte Category, THdCan *HdCan,int RecBoxCnt, int SndBoxCnt)
{
	SET_OWN_NAME("TCanMessage");
  FHdCan = HdCan;
  FMyID  = aMyID;
  FCategory = Category;
  RecBox = new TMailBox(this,FHdCan,RecBoxCnt,RD_MAILBOX);
  SndBox = new TMailBox(this,FHdCan,SndBoxCnt,WR_MAILBOX);
  FHdCan->AddMailBoxObj(RecBox);
  FHdCan->AddMailBoxObj(SndBox);

  BrodcastBox = NULL;
  FNewMsg= false;
  FUserSignal=NULL;
}

TCanMessage::~TCanMessage()
{
  delete  RecBox;
  delete  SndBox;
  if (BrodcastBox != NULL)
  {
    delete BrodcastBox;
  }
}


void TCanMessage::AddBrodcastRec()
{
  if (BrodcastBox == NULL)
  {
    BrodcastBox = new TMailBox(this,FHdCan,40,RD_MAILBOX);
    FHdCan->AddMailBoxObj(BrodcastBox);
  }
}



void TCanMessage::OnReciveMsg()
{
  //printf("OnReciveMsg\r\n");
  FNewMsg = true;
  if (FUserSignal!=NULL)
    *FUserSignal=true;
}

void TCanMessage::OnSendMsg()
{



}

void TCanMessage::Send(byte DstID, byte Len, byte MsgID, dword DL,dword DH)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(FCategory,DstID,FMyID,MsgID);
  CanMsg.LEN = Len;
  CanMsg.DL = DL;
  CanMsg.DH = DH;
  SndBox->Push(&CanMsg);
  SndBox->SendFirstFrame();
}

void TCanMessage::Send(TCanUsrMsg *Msg)
{
  TCanMsg CanMsg;

  CanMsg.ID  = BUILD_ID(FCategory,Msg->DevID,FMyID,Msg->MsgID);
  CanMsg.ID  = SET_SUB_MSG_ID(CanMsg.ID,Msg->SubMsg);
  if (Msg->Ack) CanMsg.ID = SET_ACK_BIT(CanMsg.ID);
  if (Msg->AckReq) CanMsg.ID = SET_ACK_REQ_BIT(CanMsg.ID);
  CanMsg.LEN = Msg->Len;
  CanMsg.DL = Msg->Dt.DC[0];
  CanMsg.DH = Msg->Dt.DC[1];

  SndBox->Push(&CanMsg);
  SndBox->SendFirstFrame();
  //ShowMsg("Send",&CanMsg);
}

void TCanMessage::SendMsg(TCanUsrMsg *Msg){
	Send(Msg); //ToDo Usun¹æ
}


void TCanMessage::SetUserFlag(bool *Flag)
{
  FUserSignal=Flag;
  if (FUserSignal!=NULL)
  {
    StartListen();
  }
  else
    StopListen();
}

void TCanMessage::StartListen()
{
  //printf("TCanMessage::StartListen: %u, %u\r\n",FCategory,FMyID);
  RecBox->StartListen(BUILD_MASK(FCategory,FMyID),CAN_MAM_VALUE);
  if (BrodcastBox != NULL)
  {
    //printf("TCanMessage::StartListen: %u, %u\r\n",FCategory,0);
    BrodcastBox->StartListen(BUILD_MASK(FCategory,0),CAN_MAM_VALUE);
  }
}

void TCanMessage::StopListen()
{
  RecBox->StopListen();
  if (BrodcastBox != NULL)
  {
    BrodcastBox->StopListen();
  }
}

void TCanMessage::CopyMsg(TCanUsrMsg *dst, TCanMsg *src, bool Brodcast)
{
  dst->Brodcast = Brodcast;
  dst->DevID = GET_PRODUCER_ID(src->ID);
  dst->MsgID = GET_MSG_ID(src->ID);
  dst->SubMsg= GET_SUB_MSG_ID(src->ID);
  dst->Ack   = GET_ACK(src->ID);
  dst->AckReq= GET_ACK_REQ(src->ID);
  dst->Len   = src->LEN;
  dst->Dt.DC[0]  = src->DL;
  dst->Dt.DC[1]  = src->DH;
}

bool TCanMessage::PopMsg(TCanUsrMsg *Msg)
{
  TCanMsg CanMsg;

  if (RecBox->Pop(&CanMsg))
  {
    CopyMsg(Msg,&CanMsg,false);
    return(true);
  }
  if (BrodcastBox != NULL)
  {
    if (BrodcastBox->Pop(&CanMsg))
    {
      CopyMsg(Msg,&CanMsg,true);
      return(true);
    }
  }
  return(false);
}


