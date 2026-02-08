#ifndef __UART_MODULE__
#define __UART_MODULE__

#include "gtypes.h"
#include "board.h"
#include "aic.h"


class TQuee {
  private:
    int FSize;
    char *FBuf;
    volatile int Tail;
    volatile int Head;
  public:
    void Init(dword size);
    void Clear();
    int  Size() { return(FSize); };
    bool empty();             // czy jest jakiœ bajt w kolejce
    int  getdatacnt();        // iloœc danych w kolejce
    int  getfree();           // iloœc wolnego miejsca w kolejce
    void Beck();

    bool get(char *dt);
    int  readln(char *buf, int max);
    int  read(char *dst, int cnt);
    bool write(const void *ptr,int size);
    bool write(char a);
    char *Buf() {return(FBuf);};
    bool WaitForData(int N,  dword TmPerByte, dword MaxTm);
    void SetBuf(int n);
};

class TUart {
  private:
    enum { MIN_SPACE=4 };
    AT91S_USART *usart;
    dword       HdwNr;
    FUN_HANDL   handler;
    void Configure(dword mode,dword baudrate);
    void SendFirst();
    void ReleaseRTS();
  protected:
    TQuee  RxQuee;
    TQuee  TxQuee;
    bool   FBeckOnCTS;
    bool   FHdwCtrl;
    void   SendTxBuf(int n);
    virtual void EvReciveChar() { };
    virtual void EvSendChar() { };
    virtual void EvEndTransmit() { };
  public:
    TUart(byte PortNr, dword TxBufSize, dword RxBufSize);
    virtual  ~TUart() {};
    void Init(dword BaudRate, bool Rs485Mode);
    void ISR(void);
    void SetRTS(bool state);
    void DisableIRQ(void);
    void EnableIRQ(void);

    bool writechar(char ch);
    bool writebuf(const char *str, int len);
    bool writestr(const char *str);
    bool get(char *a);
    int  readln(char *buf, int max);
    int  read(char *buf, int cnt);
    bool isDataOut();
    int  inDataCnt();
    int  inDataSize();
    int  outDataCnt();
    bool WaitForInData(int N, dword TmPerByte, dword MaxTm);

};


#endif
