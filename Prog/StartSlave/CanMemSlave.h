#ifndef __CAN_MEM_SLAVE_MODULE__
#define __CAN_MEM_SLAVE_MODULE__

#include "CanMem.h"

class TCanMemSlave  : public TCanMem {
private:  
protected:
  virtual void OnReciveMsg();
public:
  TCanMemSlave(byte MyID, THdCan *HdCan);
  void Start();
};


#endif
