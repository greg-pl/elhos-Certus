#ifndef _PHY_H
#define _PHY_H

#include <pio.h>
#include "gtypes.h"
#include "emac.h"
#include "pio_it_us.h"

class TPHY{
  private:
    enum {
            PHY_RETRY_MAX = 100000,
            NEGOTIATION_RETRY_TIME = 500,
            NEGOTIATION_CHECK_TIME = 10000, //2000,
         };
    dword retryMax;         // The retry & timeout settings
    TEmac *FEmac;

    bool  GetIrqStatus(word *dt);
    dword FIrqCnt;
  private: // Autonegotiation
    dword FphyAnar;
    bool  FConnected;
    bool  FAutoNegotiateStarted;
    dword FAutoNegCheckTimer;
    dword FAutoNegReTryTimer;
    bool  FManualStart;
    dword FLastCheckedTick;
    bool  FRmiiMode;
  public:
    byte  FindValidPhy();
    TPHY();
    bool  ResetPhy();
    void  HwResetPhy();
    void  HwSetResetPhy(bool state);
    void  IrqHandler();

    int  Init(TEmac *aEmac, dword mck, bool aRmiiMode);
    void StartAutoNegotiate();
    bool CheckAutoNegotiate();
    bool GetLinkSpeed(bool applySettings);  //PHY_GetLinkSpeed
    void DumpRegisters();
    bool Connected() { return(FConnected); };
    void StartNegotiation() { FManualStart=true;};
    void ShowStatics();
    void TestLeds();
    void TestIrq();
    void SetLoopBack(bool loop);

    void tick();
};


#endif

