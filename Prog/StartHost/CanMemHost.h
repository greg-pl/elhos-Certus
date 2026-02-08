#ifndef __CAN_MEM_HOST_MODULE__
#define __CAN_MEM_HOST_MODULE__

#include "CanMem.h"


class TCanMemHost  : public TCanMem, public TMemInterface
{
private:  
  enum {
          TIME_OUT = 2000,
       };
      
      
  bool FWorking;
  bool *FDoneFlag;
  int  FErrCode;
  dword FStartTime;

  
  int StartKonwers1(bool *DoneFlag,TCanMsg *CanMsg);
  int StartKonwers(bool *DoneFlag,TCanMsg *CanMsg);
  int SendFirstFrame();

private:  // informacje o aktualnym zapytaniu
  byte  FConsumerID;
  byte  FWorkFun;
  void  *FDataPtr;  // wskaünik do buforu uøytkownika
  void  *FVecPtr;   // wskaünik do buforu uøytkownika dla polecenia RdDevInfo  
  int   FRdDtCnt;
protected:
  virtual void OnReciveMsg();
public:
  TCanMemHost(byte MyID, THdCan *HdCan);
  virtual int RdDevInfo(bool *DoneFlag, byte DevID, void *Name, void *Vec);
  virtual int RdMem(bool *DoneFlag, byte DevID, void *Buffer, int Adr, byte Cnt);
  virtual int WrMem(bool *DoneFlag, byte DevID, const void *Buffer, int Adr, byte Cnt);
  virtual int RdCtrl(bool *DoneFlag, byte DevID, byte Nr, byte *val);
  virtual int WrCtrl(bool *DoneFlag, byte DevID, byte Nr, byte val);
  virtual int GetLastStatus();
  virtual void CancelWorking();
  bool Working() { return(FWorking); };  
  int ErrCode()  { return(FErrCode); };
  void Tick();
};




#endif
