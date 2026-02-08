#ifndef __CAN_CALL_BOOT_MODULE__
#define __CAN_CALL_BOOT_MODULE__

#include "gtypes.h"
#include "noinit.h"


typedef struct {
  bool Brodcast;   // Message jest Brodcastem
  bool Ack;        // Message jest odpowiedzi¹
  bool AckReq;     // Message ¿ada odpowiedzi
  byte DevID;      // ID odbiorcy
  byte MsgID;      // MessageID
  byte SubMsg;     //4 bits - SubCode dla Message
  byte Len;        //3 bits - d³ugoœc pola danych
  union {
    float DF[2];
    dword DC[2];
    word  DW[4];
    byte  DB[8];
  }Dt;
}TCanUsrMsg;



typedef void (*_SendCanMessage)(TCanUsrMsg *Msg);
typedef bool (*_PopCanMessage)(TCanUsrMsg *Msg);
typedef void (*_RegMessageSignalFlag)(bool *Flag);


typedef struct{
    int                     vec_cnt;
    int                     ver;
    _SendCanMessage         __SendIrqCanMessage;
    _PopCanMessage          __PopIrqCanMessage;
    _RegMessageSignalFlag   __RegIrqMessageSignalFlag;

    _SendCanMessage         __SendStdCanMessage;
    _PopCanMessage          __PopStdCanMessage;
    _RegMessageSignalFlag   __RegStdMessageSignalFlag;
  } TCanCallFuncTab;





#endif

