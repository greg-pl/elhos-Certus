#ifndef __USB_DRIVER__
#define __USB_DRIVER__


#include "gtypes.h"
#include "USBConfigurationDescriptor.h"
#include "USBHdDriver.h"

enum { pipeCTRL=0,
       tgCONFIG_CHANGED = 1,
       tgSET_ADDRES = 2,
     };

class TUSBDriver : public  TUSBHdDriver{
  private:
    bool  isRemoteWakeUpEnabled;
    byte  Fcfgnum;
    word  My_address;
    const USBDDriverDescriptors *FDriverDescriptors;
    TEndPoint *FCtrlEndPoint;
    TEndPointOwner *UserTab[BOARD_USB_NUMENDPOINTS];
    void GetConfiguration();
    void SetInterface(byte infnum,byte setting);
    void GetInterface(byte infnum);
    void SetConfiguration(byte cfgnum);
    void GetDeviceStatus();
    void GetEndpointStatus(byte eptnum);
    void GetDescriptor(TGenericTyp type,byte index,dword length);

  protected: //override from  TEndPointOwner 
    virtual void OnDataRecived(TEndPoint *ept, Transfer *trn);
    virtual void OnDataSended(TEndPoint *ept, Transfer *trn);
    virtual bool OnRequestReceived(TUSBRequest *R);
    virtual void OnCtrlPipeTransf(Transfer *trn);
    
  protected:  
    virtual void RequestReceived(TUSBRequest *R);
  public:
    virtual ~TUSBDriver() { };
    TUSBDriver();
    bool IsRemoteWakeUpEnabled();
    void Init(const USBDDriverDescriptors *pDescriptors);
    void RegisterUser(TEndPointOwner *User);
    void ReadCtrlPipe(void *Sender,int Tag,void *Data, int Size);
    void WriteCtrlPipe(void *Sender,int Tag,void *Data, int Size);
    
};  
  



  
  
#endif  
