#ifndef __IIC_DEV_MODULE__
#define __IIC_DEV_MODULE__

#include "board.h"
#include "gtypes.h"

enum TWP_Possible {wpOFF,wpPOSS};

class TIIcBus{
  private:
    enum{WR_ACK_LOOP_CNT=50};
    AT91S_TWI *pTwi;
    void SDA_UP();
    void SDA_DN();
    void ST_SDA(bool Ack);
    bool LD_SDA();
    
    void NOP(void);
    void SCL_UP();
    void SCL_DN();
    void Start();
    void Stop();
    byte Rd(bool Ack);
    bool Wr(byte dt);
    
#ifdef HOST     
    int  WriteAck(byte AKodI2C);
    int  OpenDev(byte AKodI2C, bool ALongAdr, word Adr);
    int  _IicRead(byte AKodI2C,bool ALongAdr, word Adr, void *buf, word cnt);
    int  BilWriteAckErr(int n, TWP_Possible WP_Possible);
#endif
  public:
    TIIcBus(AT91S_TWI *aTwi);
    void Init();
    int  IicCheck(byte AKodI2C);
#ifdef HOST     
    int  IicRead(byte AKodI2C, bool ALongAdr, word Adr, void *buf, word cnt);
    int  IicWrite(byte AKodI2C, bool ALongAdr, word Adr, const void *buf, word cnt, TWP_Possible WP_Possible);
    int  IicReadDirect(byte AKodI2C, byte *data);
    int  IicWriteDirect(byte AKodI2C, byte data);
    
#endif
};

#ifdef HOST 

class TIIcDev{
  protected:
    TIIcBus *FIIcBus;
    bool FLongAdr;
    byte FDevAdr;
    TWP_Possible FWP_Possible;
  public:
    int  Read(dword iaddress, byte *pData, dword num);
    int  Read(dword iaddress, byte *pData);
    int  Write(dword iaddress, byte *pData, dword num);
    int  Write(dword iaddress, byte Data);
    int  CheckDev();
    void SetAdr(byte adr) {FDevAdr = adr; }; 
};  

class TIIcEeprom : public TIIcDev
{
  public:
    TIIcEeprom(TIIcBus *aIIcBus,bool ALongAdr,TWP_Possible WP_Possible , byte DevAdr);
};  


class TLM75Dev : private TIIcDev
{
private:
  enum { 
         TEMP_HISTER = 2,            // histereza w stopniach
         TEMP_CHECK_PERIOD = 10*1000  //czas w milisekundach 10 [sek]
       };
  int Get2ByteReg(byte Adr,float *Temp);
  int Set2ByteReg(byte Adr,float Temp);
  byte GetTempRange();
public:
  TLM75Dev(TIIcBus *aIIcBus,byte DevAdr);
  int Init();
  float Temper;
  int  TemperSt;
  int  GetTemp(float *Temp);
  int  GetTos(float *Temp);
  int  GetHyst(float *Temp);
  int  SetTos(float Temp);
  int  SetHyst(float Temp);
  void ReadTemp();
};



class TRtcDev : public TIIcDev
{
private:
  enum {
    RTCCTRL1 = 0,
    RTCCTRL2 = 1,
    RTCSEC = 2,
    RTCMIN = 3,
    RTCHOUR = 4,
    RTCDAY = 5,
    RTCWEEKDAY = 6,
    RTCMONTH = 7,
    RTCYEAR = 8,
    RTCMIN_ALRM = 9,
    RTCHOUR_ALRM = 0x0A,
    RTCDAY_ALRM = 0x0B,
    RTCWEEKDAY_ALRM = 0x0C,
    RTCCLKOUTCTRL = 0x0D,
    RTCTIMERCTRL = 0x0E,
    RTCTIMER = 0x0F
  };
  byte Bin2Bcd(byte b);
  byte Bcd2Bin(byte b);
public:
  TRtcDev(TIIcBus *aIIcBus,byte DevAdr);
  int Init();
  int GetTmDt(TDATE *dt);
  int SetTmDt(TDATE *dt);
};



class TPcf8574 : public TIIcDev
{
public:
  TPcf8574(TIIcBus *aIIcBus,byte DevAdr);
  int Init(word IoDir);
  int SetOutputs(byte State);
  int ReadInputs(byte *State);
};


#endif


#endif
