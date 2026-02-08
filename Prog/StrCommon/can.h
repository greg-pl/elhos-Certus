#ifndef _CAN_H
#define _CAN_H

#include "gtypes.h"

//------------------------------------------------------------------------------
//   Identyfikator
//------------------------------------------------------------------------------
/*
  
 +-----------+-----------------+-----------+-----------+---------|---|---+
 | 2 2 2 2 2 | 2 2 2 2 1 1 1 1 | 1 1 1 1 1 | 1 0 0 0 0 | 0 0 0 0 | 0 | 0 |
 | 8 7 6 5 4 | 3 2 1 0 9 8 7 6 | 5 4 3 2 1 | 0 9 8 7 6 | 5 4 3 2 | 1 | 0 |
 +-----------+-----------------+-----------+-----------+---------|---+---+
 | Service   |MsgID            |ConsumerID |ProducerID | SubMsg  | R | A |
 +-----------+-----------------+-----------+-----------+---------+---+---+

  29 bitów kodu ramki
  ------------------------
    
  5 bits  - Service    - identyfikator us³ugi
  8 bitów - MsgID      - numer ramki w ramach us³ugi
  5 bitów - ConsumerID - numer urz¹dzenia odbiorcy (32 nody)
  5 bitów - ProducerID - numer urz¹dzenia nadawcy
  4 bity  - SubMsg     - Numer pdramki w ramach danej Msg
  1 bit   - R          - ¿¹danie wys³ania potwierdzenia(odpowiedzi)
  1 bit   - A          - ramka potwierdzenia (odpowiedzi)
  
*/

#define CAN_SRV_IRQ     0
#define CAN_SRV_STD     2
#define CAN_SRV_MEMORY  7



#define BUILD_ID(Srv, ConsumerID, ProducerID, MsgID)  \
  (((Srv       & 0x1f)<<24) | \
  ((MsgID      & 0xff)<<16) | \
  ((ConsumerID & 0x1f)<<11) | \
  ((ProducerID & 0x1f)<<6))
  
#define SET_SUB_MSG_ID(ID,SubMsgID)    (ID | ((SubMsgID & 0x0f)<<2))
#define SET_ACK_REQ_BIT(ID)            (ID | (0x01 << 1))
#define SET_ACK_BIT(ID)                (ID | 0x01)

                                       
#define BUILD_MASK(Srv, DevID)         (((Srv   & 0x1f)<<24) | ((DevID & 0x1f)<<11))
#define CAN_MAM_VALUE                  ((0x1f << 24) | (0x1f << 11)) 
                                       

#define GET_SERVICE_ID(ID)   ((ID >> 24) & 0x1f)
#define GET_MSG_ID(ID)       ((ID >> 16) & 0xff)
#define GET_CONSUMER_ID(ID)  ((ID >> 11) & 0x1f)
#define GET_PRODUCER_ID(ID)  ((ID >> 6)  & 0x1f)
#define GET_SUB_MSG_ID(ID)   ((ID >> 2)  & 0x0f)
#define GET_ACK_REQ(ID)      ((ID >> 1)  & 0x01)
#define GET_ACK(ID)          (ID & 0x01)



//------------------------------------------------------------------------------
//         Types
//------------------------------------------------------------------------------

typedef struct {
    int ErrorActiveMode;
    int ErrorPasiveMode;
    int BuffOffMode;
    int CrcError;
    int StuffError;
    int BitError;
    int FormError;
    int AckError;
}TErrCnt;    


typedef struct {
  byte  LEN;
  dword ID;
  dword DL;
  dword DH;
}TCanMsg;


class TMailBoxOwner {
friend class TMailBox;
protected:
  virtual void OnReciveMsg() { };
  virtual void OnSendMsg()   { };
public:  
  TMailBoxOwner() { };
  virtual ~TMailBoxOwner() { };
};

class THdCan;

#define RD_MAILBOX   true
#define WR_MAILBOX   false

class TMailBox {
friend class THdCan;
private:
  TCanMsg *MsgBuf;
  int FMsgCnt;
  int FHeadPtr;
  int FTailPtr;
  THdCan *FHdCan;
  byte FboxNr;
private:
  byte Priority;
  bool VerB;
  byte FState;
  bool FDirMode;   // 1-MailBox do odbioru   0-MailBox do wysy³ania
  TMailBoxOwner *FMailBoxOwner;
public:
  TMailBox(TMailBoxOwner *aMailBoxOwner, THdCan *aHdCan, int MsgCnt, bool DirMode);
  void Push(TCanMsg *Item);
  bool Pop(TCanMsg *Item);
  bool PopNoNotify(TCanMsg *Item);
  bool Empty();
  bool AnyFree();
  void Clear();
  byte StartListen(dword ID, dword MAM);
  void StopListen();
  void SetBoxMode(bool verB, byte aPriority);
  void SendFirstFrame();
  byte BoxNr() {return(FboxNr);};
};


class THdCan {
private:  
  enum {
          NUM_MAILBOX_MAX = 8,
       };
        
  TMailBox *mBox[NUM_MAILBOX_MAX];
  
  volatile bool FSynchFlag;
  
  bool BaudRateCalculate(dword baudrate );
  bool Synchronisation( void );
  void ErrorHandling( dword status);
public:
  THdCan();
  bool Init( dword baudrate);
  void Handler();
  
  void Disable( void );
  void ResetAllMailbox( void );
  
  bool Write(byte boxNr, TCanMsg *Msg);
  
  byte StartListen(byte boxNr, dword ID, dword MAM);
  void StopListen(byte boxNr);
  void AddMailBoxObj(TMailBox *MailBox);
};  


extern "C" char *IDStr(dword ID);
extern "C" void ShowMsg(const char *txt,TCanMsg *Msg);
extern TErrCnt ErrCnt;

#endif

