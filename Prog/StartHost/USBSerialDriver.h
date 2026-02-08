#ifndef __USB_SERIAL_DRIVER__
#define __USB_SERIAL_DRIVER__

#include "gtypes.h"
#include "UsbDriver.h"


typedef struct {

    unsigned int dwDTERate;
    char bCharFormat;
    char bParityType;
    char bDataBits;

} __attribute__ ((packed)) CDCLineCoding; // GCC


class TLineCoding{
  public:
    enum {  ONESTOPBIT  = 0,
            ONE5STOPBIT = 1,
            TWOSTOPBITS = 2};

    enum {  NOPARITY    = 0,   // CDCLineCoding_NOPARITY - No parity checking.      
            ODDPARITY   = 1,   // CDCLineCoding_ODDPARITY - Odd parity checking.    
            EVENPARITY  = 2,   // CDCLineCoding_EVENPARITY - Even parity checking.  
            MARKPARITY  = 3,   // CDCLineCoding_MARKPARITY - Mark parity checking.  
            SPACEPARITY = 4};  // CDCLineCoding_SPACEPARITY - Space parity checking.
  
    CDCLineCoding R;
    void Initialize(dword bitrate,byte stopbits,byte parity,byte databits);
};  

enum{CDCDSerialDriverDescriptors_DATAOUT=1,
     CDCDSerialDriverDescriptors_DATAIN=2,                    
     CDCDSerialDriverDescriptors_NOTIFICATION=3};             


class TUSBSerialDriver : public TEndPointOwner {

  private:
    enum { tgcpLNC=1,
           tgcpRD,
           tgcpWR,
           tgURD,
           tgUWR };
    
    enum { SETLINECODING = 0x20,          // CDCGenericRequest_SETLINECODING - SetLineCoding request code.
           GETLINECODING = 0x21,          // CDCGenericRequest_GETLINECODING - GetLineCoding request code.
           SETCONTROLLINESTATE = 0x22 };  // CDCGenericRequest_SETCONTROLLINESTATE - SetControlLineState request code.
         
    TLineCoding lineCoding;             // lineCoding - Current line coding (baudrate, parity, stop bits).
    bool FRTS;                  
    bool FDTR;                  
    word FserialState;
    bool IsDtePresent(TUSBRequest *request);
    bool ActivateCarrier(TUSBRequest *request);
    TEndPoint *OutEndPoint;
    TEndPoint *InEndPoint;
    TEndPoint *NotifyEndPoint;
  protected: 
    TUSBDriver *FUSBDriver;
  protected: //override from  TEndPointOwner 
    virtual void OnDataRecived(TEndPoint *ept, Transfer *trn);
    virtual void OnDataSended(TEndPoint *ept, Transfer *trn);
    virtual bool OnRequestReceived(TUSBRequest *R);
    virtual void OnCtrlPipeTransf(Transfer *trn);
  protected: //powo³ane w tej klasie
    virtual void OnRecived(Transfer *trn) {};
    virtual void OnSended(Transfer *trn) {};
    virtual void OnCtrlLineChg() { };
  public:
    enum { STATE_RXDRIVER   = (1 << 0),    /// Indicates the receiver carrier signal is present.
           STATE_TXCARRIER  = (1 << 1),    /// Indicates the transmission carrier signal is present.
           STATE_BREAK      = (1 << 2),    /// Indicates a break has been detected.
           STATE_RINGSIGNAL = (1 << 3),    /// Indicates a ring signal has been detected.
           STATE_FRAMING    = (1 << 4),    /// Indicates a framing error has occured.
           STATE_PARITY     = (1 << 5),    /// Indicates a parity error has occured.
           STATE_OVERRUN    = (1 << 6)};   /// Indicates a data overrun error has occured.
               
    enum {  CDCLineCoding_ONESTOPBIT  = 0,      // The transmission protocol uses one stop bit.
            CDCLineCoding_ONE5STOPBIT = 1,      // The transmission protocol uses 1.5 stop bit.
            CDCLineCoding_TWOSTOPBITS = 2 };    // The transmissin protocol uses two stop bits.

    enum { CDCLineCoding_NOPARITY    = 0,   // No parity checking.    
           CDCLineCoding_ODDPARITY   = 1,   // Odd parity checking.   
           CDCLineCoding_EVENPARITY  = 2,   // Even parity checking.  
           CDCLineCoding_MARKPARITY  = 3,   // Mark parity checking.  
           CDCLineCoding_SPACEPARITY = 4};  // Space parity checking. 
                                            
    TUSBSerialDriver(TUSBDriver *aUSBDriver);
    word GetSerialState() { return(FserialState); };
    void SetSerialState(word serialState);
    bool RTS() { return(FRTS); };
    bool DTR() { return(FDTR); };
    
    int  Read(void *data, dword size);
    bool IsReading();
    int  Write(const void *data,dword size);
    int  WriteStr(const char *data);
    bool IsWriting();
};





#endif
