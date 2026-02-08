#ifndef __RFM12B_TXTPORT__
#define __RFM12B_TXTPORT__

#include "gtypes.h"
#include "pio.h"

enum {
       mdRECIVER=0,
       mdSENDER=1,
       rfDATA_LEN=6,
     };

typedef struct {
  byte Sign;
  byte data[6];
  byte Suma;
}TRfRec;

class TRfm12b
{
private:
  enum {
         MSG_LEN=8,
         MSG_LEN_HD=MSG_LEN+7,
         FRAME_SIGN=0x37,
         SUMA_SHIFT=0x22,
         MAX_FRAME_TIME=60, // maksymalny czas trwania ramki w [ms]
         MAX_NO_DATA_TIME=10000, // czas po którym nastêpuje odœwie¿enie rejestrów w rfm12B
         RE_INIT_AFTER_ENG=500,
       };


  const Pin *Fpins;
  bool  FWorkMode; //0-odbiornik, 1-nadajnik
  word  FChannelNr; // numer kana³u
  dword FTimerLed;

  void setSCK(bool state);
  void setSEL(bool state);
  void setSDI(bool state);
  bool rdSDO();
  word WrtCmd(word aCmd);
  void ReInit(bool InsWait);
private: // diagnostyka przerwania
  dword FLastIrqTick;  // czas ostatniego przerwania
  int   FIrqCnt;       // iloœc przerwañ w ci¹gu 1[ms]
  bool  FRadioError;   // zbyt du¿ iloœc przerwañ
  dword FRefreshRegTimer; // odœwie¿anie rejestrów rfm12B
  dword FReInitTimer;     // reinicjacja rejestrów po w³aczeniu silników
private: //odbiornik
  void IrqReciver();
  int  FRecivePtr;
  byte FRecBuf[MSG_LEN+8];
  dword FReciveTm;
  bool FRecFlag;
private: //nadajnik
  void IrqSender();
  bool FNoDataFlag;
  int  FSendPtr;
  byte FSendBuf[MSG_LEN_HD+8];
  volatile bool FSending;
private:
  void Send(byte aByte);
  void SendEx(byte aByte);

  byte Recive(word *stat);
  word RdStatus();
  void Reset();
  bool rdIRQ();
  void FIFOReset();

  void SetBateryClockDiv(byte freq, byte battery);
  void SetDuty(bool Enable, byte duty);
  void SetWakeUpTimer(bool Enable, word time);
  void SetPll(byte CLK, bool ddy, bool ddit, bool bw0);
  void SetTxCfg(bool mp, byte freq_dev, byte power);
  void SetAFC(byte mode, byte limit, bool st, bool fi, bool oe, bool en);
  void SetSyncPattern(byte pattern);
  void SetFifoResetMode(byte irqLevel,bool synPat, bool StrCond, bool FifoEnab, bool DisResMode);
  void SetDataFilter(bool AutoLock, bool ClockRecovery, bool FilterType, byte DQD);
  void SetReciveCtrl(bool P16, byte BandBendw, byte VDI_Time, byte LNA_Gain, byte DRSSI);
  void SetDataRate(bool cs, byte dr);
  void SetPowerMgr(bool rec, bool ebb, bool trans, bool synth, bool osc, bool batery, bool wake_up, bool clkOut);
  void SetCfg(bool enabTX, bool RXfifo, byte Band, byte Load);

  void SetPowerMgr_As_Sender();
  void SetPowerMgr_As_Reciver();
  void SetPowerMgr_As_Off();
  void DisableIrq();
  void EnableIrq();

public:
  byte RecData[6];
  TRfm12b();
  void Irq();
  void Init(bool WorkMode,word ChannelNr);
  void tick();
  void SendMsg(const byte *data);
  bool RecFlag() {return(FRecFlag); };
  void ClrRecFlag() {FRecFlag=false; };
  void SetFrequency(byte ChannelNr);
  void SetAsSender();
  void SetAsReciver();
  bool Sending() { return(FSending); };
  void DoAfterEngines();
  bool CheckNoDataFlag();
};







#endif
