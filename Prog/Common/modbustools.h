#ifndef __MODBUSTOOL_BOARD__
#define __MODBUSTOOL_BOARD__

#include "_ansi.h"
#include "gtypes.h"
#include "SysCallBoot.h"


_BEGIN_STD_C

void setmodbusproc(modbus_func a_modbus_func);
bool term_getkey(char *Key);
void term_wrtbuf(const char *buf, int size);
void term_writestr(const char *buf);
void term_registerbuf(char *buf, int size);


_END_STD_C



class TModbusFrames{
  private:  
    enum { MAX_TERM_CHAR_IN_BUFFFER=240,
         };
    static byte *LoadPtr(const byte *RecBuf);
    static int ReplyFunc40(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc41(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc42(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc43(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc44(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc45(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int ReplyFunc46(const byte *RecBuf,int RecCnt, byte *RplBuf);
    static int Proceed(const byte *RecBuf,int RecCnt, byte *RplBuf);
  public:
    static int BuildReplay(const byte *RecBuf,int RecCnt, byte *RplBuf);
};    



#endif

