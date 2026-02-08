#ifndef __STD_MSG_MODULE__
#define __STD_MSG_MODULE__

#include "gtypes.h"
#include "_ansi.h"
#include "CanBootClass.h"
#include "CanCallBoot.h"

_BEGIN_STD_C

#define MAX_REPL_CNT 10  // maksymalna ilosc ramek odpowiedzi

#define HOST_ID                   1
#define IS_CAN_ID_RANGE(id)      (id>=8 && id<24)


#define DD(w1,w2)  (((w1 & 0xffff)<<16) | (w2 & 0xffff))


//Definicja typów urz¹dzeñ
enum { DEV_TYP_HOST = 1,
       DEV_TYP_HAMULCE = 2,
       DEV_TYP_AMORTYZATORY = 3,
       DEV_TYP_ZBIEZNOSC = 4,
       DEV_TYP_AN8DG8 = 5,
       DEV_TYP_TESTER = 6,
     };

//Definicja typów us³ug
enum { srvNODEF=0,
       srvROLL_RIGHT,
       srvROLL_LEFT,
       srvDAMPER_RIGHT,
       srvDAMPER_LEFT,
       srvCONVERGRNCE,
       srvHOST,
       srvSCALE_LEFT,
       srvSCALE_RIGHT
     };


//Definicja statusów urz¹dzenia
enum { errOk=0,
       errNoSysCfg=1,
       errNoDevCfg=2,
       errZigBee=3,
     };


//Definicja komend
enum {
#include  "MessageID.h"
    };

enum {
#include  "ErrNotifyID.h"
    };

extern dword KalibWindowTick;

int ReplyStdMsg(TCanUsrMsg *Rpl,TCanUsrMsg *Msg);
void InitMsg(TCanUsrMsg *Msg, byte DevID, byte MsgID);
void InitMsgAck(TCanUsrMsg *Msg, byte DevID, byte MsgID);
void InitAnsw(TCanUsrMsg *Rpl,TCanUsrMsg *Que);


void SendErrNotifyMsg(word ErrCode, word var1, int var2);
void SendErrNotifyMsg1(word ErrCode, word var1);
void SendInfoMsg(word infoNr, word var1, word var2, word var3);


_END_STD_C

#endif
