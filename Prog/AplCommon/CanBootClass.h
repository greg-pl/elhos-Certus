#ifndef __CAN_BOOTCLASS_MODULE__
#define __CAN_BOOTCLASS_MODULE__

#include "gtypes.h"
#include "canCallBoot.h"
#include "meminterface.h"
#include "_ansi.h"

class TCanMsgClass{
  private:
    bool FIrqCannel;
    bool Flag;
  public:
    TCanMsgClass(bool IrqCannel );  //true=kana³_IRQ   false_kana³_STD
    void RegSignal(bool *Flag);
    void SendMsg(TCanUsrMsg *Msg);
    bool PopMsg(TCanUsrMsg *Msg);
    void Init();
    bool RdMsg(TCanUsrMsg *Msg);
    
};    


_BEGIN_STD_C

void ShowUMsg(const char *Caption, TCanUsrMsg *Msg);

_END_STD_C

#endif
