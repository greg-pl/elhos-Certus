#ifndef __USB_HDDRIVER__
#define __USB_HDDRIVER__

#include "board.h"
#include "gtypes.h"
#include "USBGenericRequest.h"
#include "aic.h"
#include "pio_it.h"


typedef struct {
    char *data;
    int buffered;
    int transferred;
    int remaining;
    const void *Sender;
    int Tag;
    int Status;
} Transfer;


enum {
        epDISABLED = 0,     // epDISABLED - Endpoint is disabled.                        
        epHALTED   = 1,     // epHALTED - Endpoint is halted (i.e. STALLs every request).
        epIDLE     = 2,     // epIDLE - Endpoint is idle (i.e. ready for transmission).  
        epSENDING  = 3,     // epSENDING - Endpoint is sending data.                     
        epRECEIVING= 4 };   // epRECEIVING - Endpoint is receiving data.                 

class TEndPoint;

class TEndPointOwner {
friend class TEndPoint;
friend class TUSBDriver;
protected:
  virtual void OnDataRecived(TEndPoint *ept, Transfer *trn) { };
  virtual void OnDataSended(TEndPoint *ept, Transfer *trn) { };
  virtual bool OnRequestReceived(TUSBRequest *R) {return(false); };
  virtual void OnCtrlPipeTransf(Transfer *trn) { };
  virtual ~TEndPointOwner() { };
};

class TUSBHdDriver;


class TEndPoint{
  private:
    TEndPointOwner *FOwner;
    byte Feptnum;                // EndPoint number 
    TUSBHdDriver *FDriver;
    byte Fstate;                 // state - Current endpoint state.
    byte Fbank;                  // bank - Current reception bank (0 or 1).
    word FMaxPackedSize;                  // size - Maximum packet size for the endpoint.
    Transfer Ftransfer;
    void ReadRequest(TUSBRequest *request);
  public:
    void ResetEndpoint();
    void DisableEndpoint();
    void EndOfTransfer(char status);
    void ClearRxFlag();
    void WritePayload();
    void ReadPayload(int size);
    bool IsTransferFinished();
    void HdIrqHandler();
  public:  
    TEndPoint(TEndPointOwner *aOwner,TUSBHdDriver *aDriver, byte eptnum);
    void HdConfigureEndpoint(byte type, bool direction, word size);
    int  HdRead(const void *Sender, int Tag, void *data, dword size);
    int  HdWrite(const void *Sender, int Tag, const void *data,dword size);
    int  HdStall();
    void HdHalt();
    void HdUnhalt();
    bool HdIsHalted();
    bool IsWorking();
    byte eptnum() { return(Feptnum); };
};

class TUSBHdDriver : public TEndPointOwner{
  friend class TEndPoint;
  private:
    enum {  USBD_LEDPOWER=0,
            USBD_LEDUSB=1,
            USBD_LEDOTHER=2 };
            
 
            
    byte deviceState;
    byte previousDeviceState;
    TEndPoint *endpoints[BOARD_USB_NUMENDPOINTS];

    bool  FStartedFlag;
    int   FDebugLev;
    
    void EnablePeripheralClock();
    void DisablePeripheralClock();
    void EnableUsbClock();
    void DisableUsbClock();
    void EnableTransceiver();
    void DisableTransceiver();
  private:    
    void DisableEndpoints();
    void ResetEndpoints();
  protected:  
    enum {  STATE_SUSPENDED  = 0,  // USBD_STATE_SUSPENDED - The device is currently suspended.            
            STATE_ATTACHED   = 1,  // USBD_STATE_ATTACHED - USB cable is plugged into the device.          
            STATE_POWERED    = 2,  // USBD_STATE_POWERED - Host is providing +5V through the USB cable.    
            STATE_DEFAULT    = 3,  // USBD_STATE_DEFAULT - Device has been reset.                          
            STATE_ADDRESS    = 4,  // USBD_STATE_ADDRESS - The device has been given an address on the bus.
            STATE_CONFIGURED = 5}; // USBD_STATE_CONFIGURED - A valid configuration has been selected.     
            
    virtual void RequestReceived(TUSBRequest *R);
  protected:  
    void HdSetAddress(byte address);
  public:  
    void HdInterruptHandler();
    void VBusInterruptHandler();
  public:
    TUSBHdDriver();
    virtual ~TUSBHdDriver();

    TEndPoint *getEndPoint(byte eptnum);
    void AddEndPoint(TEndPoint *ept);    
    void HdInit();
    void tick();
    bool IsStarted() { return(FStartedFlag); };
    bool IsConfigured() { return(HdGetState()==STATE_CONFIGURED); };
    bool IsConnected() { return(HdGetState()>=STATE_CONFIGURED); };
    void HdConfigureEndpoint(TUSBDescr *descriptor);
    void HdRemoteWakeUp();
    void HdSetConfiguration(byte cfgnum);
    void HdDisconnect();
    void HdConnect();
    bool HdIsHighSpeed(void) { return (0); };
    byte HdGetState();
    void SetDebugLevel(int Lev) { FDebugLev=Lev; };
    void SetHdConnectState(bool Connect);
};  


#endif
