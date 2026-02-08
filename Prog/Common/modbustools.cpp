#include "gtypes.h"
#include "string.h"
#include "makros.h"
#include "noinit.h"
#include "main.h"
#include "CrcFunc.h"

#include "modbustools.h"


modbus_func F_modbus_func=NULL;


void setmodbusproc(modbus_func a_modbus_func)
{
  F_modbus_func=a_modbus_func;
}  

//-----------------------------------------------------------------------------
// Terminal
//-----------------------------------------------------------------------------
char FTermKey;
byte FTermKeyFlag;
char *TermBuffer;
int  TermBufferSize;
int  TermBufferHead;
int  TermBufferTail;

//-----------------------------------------------------------------------------
// TModbusFrames
//-----------------------------------------------------------------------------

byte *TModbusFrames::LoadPtr(const byte *RecBuf)
{
  dword adr;
  
  adr  = RecBuf[4]<<24;
  adr |= RecBuf[5]<<16;
  adr |= RecBuf[6]<<8;
  adr |= RecBuf[7];
  return((byte*)adr);
}


/*
  40.- odczyt nazwy i wektora do tablicy wskaznikow
     +---+---+---+---+
     | A | 40|CrL|CrH|
     +---+---+---+---+
     Odpowiedz
     +---+---+---+---+---+---+---+---+---+---+-----+----+----+----+---+---+
     | A | 40| N1| N2| N3| N4| N5| N6| N6| N8| XHt | XLt| Ht | Lt |CrL|CrH|
     +---+---+---+---+---+---+---+---+---+---+-----+----+----+----+---+---+
*/


int TModbusFrames::ReplyFunc40(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  LoadDevInfo(&RplBuf[2]);
  return(14);
}


/*
  41. - odczyt pamieci procesora
     +---+---+---+---+----+----+---+---+---+---+
     | A | 41| C | E |    Adress       |  CRC  |
     +---+---+---+---+----+----+---+---+---+---+
     Odpowiedz jak zapytanie 42.
*/
int TModbusFrames::ReplyFunc41(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  byte Len;
  byte *Ptr,*Mem;

  Mem = LoadPtr(RecBuf);
  Ptr = &RplBuf[8];
  Len = RecBuf[2];  
  
  memcpy(Ptr,Mem,Len);
  memcpy(RplBuf,RecBuf,8);
  return(8+Len);
}

/*
  42.- zapis pamieci procesora
     +---+---+---+---+----+----+---+---+--- ......... ---+---+---+
     | A | 42| C | E |    Adress       |     dane        |  CRC  |
     +---+---+---+---+----+----+---+---+--- ......... ---+---+---+
     Odpowiedz jak zapytanie 41
*/
int TModbusFrames::ReplyFunc42(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  byte  Len;
  const byte *Ptr;
  byte *Mem;
  
  Mem = LoadPtr(RecBuf);
  Ptr = &RecBuf[8];
  Len = RecBuf[2];  
  memcpy(Mem,Ptr,Len);
  memcpy(RplBuf,RecBuf,8);
  return(8);
}

/*
  43.- odczyt bajtu sterujacego (dawniej semafor)
     +---+---+---+----+---+
     | A | 43| Sn| CrL|CrH|
     +---+---+---+----+---+
     Odpowiedz jak zapytanie 44
*/


int TModbusFrames::ReplyFunc43(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  byte n;

  n=RecBuf[2];
  if (n<MAX_CTRL)
  {
    RplBuf[2]=n;
    RplBuf[3]=TabSysCtrl[n];
    return(4);
  }
  else
    return(-2);
}

/*
  44.- zapis bajtu sterujacego
     +---+---+---+---+----+---+
     | A | 44| Sn| D | CrL|CrH|
     +---+---+---+---+----+---+
     Odpowiedz jak zapytanie 43
*/


int TModbusFrames::ReplyFunc44(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  byte n;

  n=RecBuf[2];
  if (n<MAX_CTRL)
  {
    RplBuf[2]=n;
    TabSysCtrl[n] = RecBuf[3];
    return(3);
  }
  else
    return(-2);
}


//Terminal : sendKey
int TModbusFrames::ReplyFunc45(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  FTermKey=RecBuf[2];
  FTermKeyFlag=0x71;  //SIGN
  return(2);
}

// odczyt dancyh z terminala
int TModbusFrames::ReplyFunc46(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  int n;
  int n1;
  int Head;
  

  if (TermBuffer==NULL) return(2); //nie zadeklarowany bufor->funkcja nieczynna
  Head=TermBufferHead;
  if (Head==TermBufferTail) return(2); //nic nie zosta³o dodane
  n = Head-TermBufferTail;
  if (n<0) n+=TermBufferSize;
  
  if (n>MAX_TERM_CHAR_IN_BUFFFER) n = MAX_TERM_CHAR_IN_BUFFFER;
  if (Head>TermBufferTail)
  {
    memcpy(&RplBuf[2],&TermBuffer[TermBufferTail],n);
    TermBufferTail+=n;
  }
  else
  { 
    n1 = TermBufferSize-TermBufferTail;
    if (n1>n) n1=n;
    memcpy(&RplBuf[2],&TermBuffer[TermBufferTail],n1);
    TermBufferTail += n1;
    n -= n1;
    if (n!=0)
    {
      memcpy(&RplBuf[2+n1],TermBuffer,n);
      TermBufferTail = n;
    }      
    n += n1;
  }
  return(2+n);
}

int TModbusFrames::Proceed(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  switch(RecBuf[1]){
  case  40: return(ReplyFunc40(RecBuf,RecCnt,RplBuf));    
  case  41: return(ReplyFunc41(RecBuf,RecCnt,RplBuf));    
  case  42: return(ReplyFunc42(RecBuf,RecCnt,RplBuf));    
  case  43: return(ReplyFunc43(RecBuf,RecCnt,RplBuf));     
  case  44: return(ReplyFunc44(RecBuf,RecCnt,RplBuf));     
  case  45: return(ReplyFunc45(RecBuf,RecCnt,RplBuf));     // Terminal : sendKey
  case  46: return(ReplyFunc46(RecBuf,RecCnt,RplBuf));     // odczyt danych z terminala
  default:  
    if (F_modbus_func!=NULL)
      return(F_modbus_func(RecBuf,RecCnt,RplBuf));
    else
      return(-1);
  }
}  

// zwraca d³ugoœæ odpowiedzi
int TModbusFrames::BuildReplay(const byte *RecBuf,int RecCnt, byte *RplBuf)
{
  word crc;
  word len;
  int  st;
  
  crc=TCrc::Bild(RecBuf,RecCnt);
  if (!crc)
  {
    st = Proceed(RecBuf,RecCnt,RplBuf);
    if (st>0)
    {
      RplBuf[1]=RecBuf[1];
      len=st;
    }
    else
    {
      RplBuf[1]=RecBuf[1] | 0x80;
      RplBuf[2]=(byte)(-st);
      len = 3;
    }     
    RplBuf[0]=RecBuf[0];   // pole NETNR
    TCrc::Set(RplBuf,len);
    return(len+2);
           
  }
  return(0);
}  

// ----------------------------------------------
// OBS£UGA TERMINALA
// ----------------------------------------------

bool term_getkey(char *Key)
{
  bool q;
  
  q = (FTermKeyFlag==0x71);
  FTermKeyFlag=0;
  if(q)
    *Key=FTermKey;
  else
    *Key=0;
  return(q);
}

void term_registerbuf(char *buf, int size)
{
  TermBuffer = buf;
  TermBufferSize=size;
  TermBufferHead=0;
  TermBufferTail=0;
}


void term_wrtbuf(const char *buf, int size)
{
  int n;
  int Head;
  
  if (TermBuffer==NULL) return;
  
  Head = TermBufferHead;
  
  if (size>TermBufferSize-1) 
  {
    buf = &buf[size-(TermBufferSize-1)];
    size=TermBufferSize-1;
  }
  
  n = size;
  if (TermBufferSize-Head<n) n = TermBufferSize-Head;
  memcpy(&TermBuffer[Head],buf,n);
  Head+=n;
  if (Head>=TermBufferSize) Head=0;
  size-=n;
  buf += n;
  if(size!=0)
  {
    memcpy(TermBuffer,buf,size);
    Head=size;
  }
  TermBufferHead = Head;
}


void term_writestr(const char *buf)
{
   term_wrtbuf(buf,strlen(buf));  
}



