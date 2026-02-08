#ifndef __CAN_MEM_MODULE__
#define __CAN_MEM_MODULE__

#include "can.h"
#include "ErrorsDef.h"
#include "MemInterface.h"



class TCanMem  : public TMailBoxOwner{
private:  

protected:
  virtual void OnSendMsg();
protected:
  enum {
         BUF_SIZE = 256,
         FUN_RD_MEM = 'R',
         FUN_WR_MEM = 'W',
         FUN_RD_CTRL = 'T',
         FUN_WR_CTRL = 'L',
         FUN_DEV_INFO = 'V',
       };   
  THdCan *FHdCan;
  byte   FMyID;
  TMailBox *RecBox;
  TMailBox *SndBox;
  byte     *RecBuf;
  byte     *SndBuf;
  dword  BuildFunDWord(byte FrameCnt, byte Fun, byte Arg1, byte Arg2);
  byte   GetFunc(dword Dt);
  byte   GetFrameCnt(dword Dt);
  byte   GetArg1(dword Dt);
  byte   GetArg2(dword Dt);
  dword  BildRecMask(dword Nr);
  int    GetFrameCnt(int size);
  
  dword  RdDword(const byte *ptr);
  void   WrDword(byte *ptr, dword d);
private:
  byte   FDstID;
  int    FSndDtPtr;
  int    FDtCnt;     // iloœc danych
protected:
  void   SendDataBuf();
  void   PrepareSendDataBuf(byte DestID, int DtCnt);
public:
  TCanMem(byte MyID, THdCan *HdCan);

  
};



                                            



#endif
