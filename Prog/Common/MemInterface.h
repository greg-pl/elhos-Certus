#ifndef __MEM_INTERFACE__
#define __MEM_INTERFACE__

#include "ErrorsDef.h"

class TMemInterface 
{
public:
  virtual int RdDevInfo(bool *DoneFlag, byte DevID, void *Name, void *Vec)            { return(stOK); }
  virtual int RdMem(bool *DoneFlag, byte DevID, void *Buffer, int Adr, byte Cnt)       { return(stOK); }
  virtual int WrMem(bool *DoneFlag, byte DevID, const void *Buffer, int Adr, byte Cnt) { return(stOK); }
  virtual int RdCtrl(bool *DoneFlag, byte DevID, byte Nr, byte *val)                   { return(stOK); }
  virtual int WrCtrl(bool *DoneFlag, byte DevID, byte Nr, byte val)                    { return(stOK); }
  virtual void CancelWorking() { };
  virtual int GetLastStatus()  {return(stOK); };
  virtual ~TMemInterface() { };
};


#endif
