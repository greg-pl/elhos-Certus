#include "string.h"
#include "stdlib.h"

#include "pio.h"
#include "aic.h"
#include "noinit.h"
#include "main.h"
#include "ErrorsDef.h"
#include "uart.h"


//--------------------------------------------------------------------
// TQuee
//--------------------------------------------------------------------
void TQuee::Init(dword size)
{
  Tail=0;
  Head=0;
  FSize = size;
  FBuf = (char*)malloc_nm(size,"TQuee");
  memset(FBuf,0,size);
}

void TQuee::Clear()
{
  Tail=0;
  Head=0;
}

void TQuee::SetBuf(int n)
{
  Tail=0;
  Head=n;
}


bool TQuee::write(const void *ptr,int size)
{
  int free,cnt1;
  int _Tail,_Head;


  _Tail = Tail;
  _Head = Head;
  const byte *p = (const byte*)ptr;

  free=_Tail-_Head-1;
  if (free<0) free+=FSize;
  if (free<size) return(false);

  if (_Tail>_Head)  //jeden kawa³ek
  {
    memcpy(&FBuf[_Head],p,size);
    _Head += size;
  }
  else
  {
    cnt1=FSize-_Head;
    if (size<cnt1) cnt1=size;
    memcpy(&FBuf[_Head],p,cnt1);
    size-=cnt1;
    _Head += cnt1;
    if (_Head>=FSize) _Head -= FSize;
    if (size!=0)
    {
      p+=cnt1;
      memcpy(&FBuf[_Head],p,size);
      _Head += size;
    }
  }
  Head = _Head;
  return(true);
}

#define INC_PTR(w,size)  if(++(w)==size) w=0


bool TQuee::write(char a)
{
  int n;

  n=Head;
  INC_PTR(n,FSize);
  if (n==Tail) return(false);
  FBuf[Head]=a;
  Head=n;
  return(true);
}

bool TQuee::empty()
{
  return(Head==Tail);
}

bool TQuee::get(char *dt)
{
  if (Head==Tail) return(false);
  *dt = FBuf[Tail];
  INC_PTR(Tail,FSize);
  return(true);
};

void TQuee::Beck()
{
  int n;

  n=Tail;
  if (n==0)  n=FSize;
  n--;
  if (n!=Head) Tail=n;
}

int TQuee::getfree()
{
  int free;

  free=Tail-Head-1;
  if (free<0) free+=FSize;
  return(free);
}

int  TQuee::getdatacnt()
{
  int cnt;

  cnt=Head-Tail;
  if (cnt<0) cnt+=FSize;
  return(cnt);
}


int TQuee::readln(char *buf, int max)
{
  int wsk,wsk1,n;

  wsk=Tail;
  while(1)
  {
    if (wsk==Head) return(-1);
    if (FBuf[wsk]==0x0D) break;
    INC_PTR(wsk,FSize);
  }

  wsk1=Tail;
  n=0;
  while(wsk1!=wsk)
  {
    if (n<max-1)
    {
      *buf++ = FBuf[wsk1];
      n++;
    }
    INC_PTR(wsk1,FSize);
  }
  INC_PTR(wsk1,FSize);
  Tail=wsk1;
  *buf=0;
  return(n);
}

int TQuee::read(char *dst, int cnt)
{
  int datacnt;
  int cnt1,cnt2;

  datacnt=getdatacnt();
  if (datacnt==0) return(0);

  if (datacnt<cnt) cnt=datacnt;
  cnt2=cnt;

  if (Tail+cnt<FSize)
  {
    memcpy(dst,&FBuf[Tail],cnt);
    Tail += cnt;
  }
  else
  {
    cnt1=FSize-Tail;
    memcpy(dst,&FBuf[Tail],cnt1);
    cnt-=cnt1;
    dst += cnt1;
    Tail=0;
    if (cnt!=0)
    {
      memcpy(dst,&FBuf[Tail],cnt);
      Tail += cnt;
    }
  }
  return(cnt2);
}

bool TQuee::WaitForData(int N, dword TmPerByte, dword MaxTm)
{
  dword TT,TT1,TT2;
	int   mem;

	TT1 = TT2 = gettickcount();
	mem = Head;
	while(1)
	{
	  TT = gettickcount();
	  if (MaxTm!=0)
	  {
  	  if (TT-TT1>MaxTm) return(false);
    }
	  if (TmPerByte!=0)
	  {
  	  if (TT-TT2>TmPerByte) return(false);
    }
    if (mem!=Head)
    {
      TT2=TT;
			if (getdatacnt()>=N)
			{
				return(true);
			}
    }
  }
}


//--------------------------------------------------------------------
// TUart
//--------------------------------------------------------------------
TUart *Uart0Vec;
TUart *Uart1Vec;

void Uart0IrqProc()
{
  Uart0Vec->ISR();
}

void Uart1IrqProc()
{
  Uart1Vec->ISR();
}

static const Pin pins_uart1[] = {PIN_USART1};
static const Pin pins_uart0[] = {PIN_USART0};

TUart::TUart(byte PortNr, dword TxBufSize, dword RxBufSize)
{
	SET_OWN_NAME("TUart");

  switch(PortNr){
    case 0:
      usart = AT91C_BASE_US0;
      HdwNr = AT91C_ID_US0;
      handler = Uart0IrqProc;
      Uart0Vec = this;
      PIO_Configure(pins_uart0, PIO_LISTSIZE(pins_uart0));
      break;
    case 1:
      usart = AT91C_BASE_US1;
      HdwNr = AT91C_ID_US1;
      handler = Uart1IrqProc;
      Uart1Vec = this;
      PIO_Configure(pins_uart1, PIO_LISTSIZE(pins_uart1));
      break;
  }
  FBeckOnCTS = false;
  FHdwCtrl = false;
  RxQuee.Init(RxBufSize);
  TxQuee.Init(TxBufSize);
}


void TUart::Configure(dword mode,dword baudrate)
{
  // Reset and disable receiver & transmitter
  usart->US_CR = AT91C_US_RSTRX | AT91C_US_RSTTX | AT91C_US_RXDIS | AT91C_US_TXDIS;

  // Configure mode
  usart->US_MR = mode;

  // Configure baudrate
  // Asynchronous, no oversampling
  if (((mode & AT91C_US_SYNC) == 0) && ((mode & AT91C_US_OVER) == 0))
  {
    usart->US_BRGR = (BOARD_MCK / baudrate) / 16;
  }
}

void TUart::Init(dword BaudRate, bool Rs485Mode)
{
  dword mode =  AT91C_US_USMODE_NORMAL  //AT91C_US_USMODE_HWHSH
              | AT91C_US_CLKS_CLOCK
              | AT91C_US_CHRL_8_BITS
              | AT91C_US_PAR_NONE
              | AT91C_US_NBSTOP_1_BIT
              | AT91C_US_CHMODE_NORMAL;

  if (Rs485Mode)
    mode |= AT91C_US_USMODE_RS485;

  AT91C_BASE_PMC->PMC_PCER = 1 << HdwNr;  // Enable peryphial
  Configure(mode, BaudRate);
  AIC_ConfigureIT(HdwNr, 2, handler);
  EnableIRQ();

  // Enable receiver & transmitter
  usart->US_CR = AT91C_US_TXEN | AT91C_US_RXEN;
  usart->US_IDR = 0xFFFFFFFF;
  usart->US_RTOR = 100;  // Recive TimeOut Register
  usart->US_IER = AT91C_US_RXRDY | AT91C_US_TIMEOUT | AT91C_US_CTSIC;
  if (FHdwCtrl)
  {
    SetRTS(true);
  }
}


void TUart::ISR(void)
{
  dword status;
  char a;
  bool Cts;

  status = usart->US_CSR;
  if ((status & AT91C_US_RXRDY)!=0)
  {
    RxQuee.write(usart->US_RHR);
    if (FHdwCtrl)
    {
      if (RxQuee.getfree()<MIN_SPACE)
      {
        SetRTS(false);
      }
    }
    EvReciveChar();
  }
  if ((status & AT91C_US_TIMEOUT)!=0)
  {
    usart->US_CR = AT91C_US_STTTO;  // potwierdzenie przerwania
  }

  if ((status & AT91C_US_CTSIC)!=0)
  {
    Cts = ((usart->US_CSR & AT91C_US_CTS)!=0);
    if (!Cts)  // deaktywacja CTS
    {
      if (FHdwCtrl)
      {
        if (usart->US_CSR & AT91C_US_TXRDY)
        {
          if (TxQuee.get(&a))
          {
            usart->US_THR = a;
            usart->US_IER = AT91C_US_TXRDY;   // wy³¹czenie przerwañ od nadajnika
            EvSendChar();
          }
        }
      }
    }
  }
/*
  // przerwanie od koñca nadawania
  if ((status & AT91C_US_ENDTX)!=0)
  {
      usart->US_IDR = AT91C_US_TXRDY;   // wy³¹czenie przerwañ od koñca nadawania
	  EvEndTransmit();

  }
*/

  if ((status & AT91C_US_TXRDY)!=0)
  {
    if (FHdwCtrl)
    {
      if ((usart->US_CSR & AT91C_US_CTS)==0)
      {
        if (TxQuee.get(&a))
          usart->US_THR = a;
        else
          usart->US_IDR = AT91C_US_TXRDY;   // wy³¹czenie przerwañ od nadajnika
      }
      else
      {
        if (FBeckOnCTS)
        {
          TxQuee.Beck();
        }
        usart->US_IDR = AT91C_US_TXRDY;   // wy³¹czenie przerwañ od nadajnika
      }
    }
    else
    {
      if (TxQuee.get(&a))
        usart->US_THR = a;
      else {
        usart->US_IDR = AT91C_US_TXRDY;// | AT91C_US_ENDTX;   // wy³¹czenie przerwañ od nadajnika, za³¹czenie przerwania od koñca nadawania
      }
    }
  }
}

void TUart::SendFirst()
{
  char a;
  dword M;

  M = usart->US_IMR;
  if ((M & AT91C_US_TXRDY) ==0)
  {
    if (TxQuee.get(&a))
    {
      usart->US_THR = a;
      usart->US_IER = AT91C_US_TXRDY;   // wy³¹czenie przerwañ od nadajnika
    }
  }
}

void TUart::SetRTS(bool state)
{
  if (state)
    usart->US_CR = AT91C_US_RTSEN;
  else
    usart->US_CR = AT91C_US_RTSDIS;
}

void TUart::EnableIRQ(void)
{
  AIC_EnableIT(HdwNr);
}

void TUart::DisableIRQ(void)
{
  AIC_DisableIT(HdwNr);
}

void TUart::SendTxBuf(int n)
{
  TxQuee.SetBuf(n);
  SendFirst();
}


bool TUart::writebuf(const char *str, int len)
{
  bool q;

  q=TxQuee.write(str,len);
  SendFirst();
  return(q);
}

bool TUart::writechar(char ch)
{
  return(writebuf(&ch,1));
}

bool TUart::writestr(const char *str)
{
  return(writebuf(str,strlen(str)));
}

void TUart::ReleaseRTS()
{
  if (FHdwCtrl)
  {
    if (RxQuee.getfree()>=MIN_SPACE)
    {
      SetRTS(true);
    }
  }
}

bool TUart::get(char *a)
{
  bool q;

  q = RxQuee.get(a);
  ReleaseRTS();
  return(q);
}

bool TUart::isDataOut()
{
  return(!RxQuee.empty());
}

int  TUart::inDataCnt()
{
  return(RxQuee.getdatacnt());
}

int  TUart::inDataSize()
{
  return(RxQuee.Size());
}

int  TUart::outDataCnt()
{
  return(TxQuee.Size());
}


bool TUart::WaitForInData(int N, dword TmPerByte, dword MaxTm)
{
  return(RxQuee.WaitForData(N,TmPerByte,MaxTm));
}


int TUart::readln(char *buf, int max)
{
  int n;

  n = RxQuee.readln(buf,max);
  if (n>0) ReleaseRTS();
  return(n);
}

int TUart::read(char *buf, int cnt)
{
  int n;

  n = RxQuee.read(buf,cnt);
  if (cnt>0) ReleaseRTS();
  return(n);
}
