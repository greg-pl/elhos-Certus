#ifndef NOTRACE
#define NOTRACE
#endif


#include <board.h>
#include <trace.h>
#include <string.h>
#include "USBDriver.h"
#include "USBGenericRequest.h"
#include "makros.h"
#include "main.h"


TUSBDriver::TUSBDriver() : TUSBHdDriver::TUSBHdDriver()
{
	SET_OWN_NAME("TUSBDriver");
  FCtrlEndPoint = new TEndPoint(this,this,pipeCTRL);
  AddEndPoint(FCtrlEndPoint);
  for (int i=0;i<BOARD_USB_NUMENDPOINTS;i++)
  {
    UserTab[i]=NULL;
  }
}

void TUSBDriver::SetConfiguration(byte cfgnum)
{
  TUSBDescr pEndpoints[BOARD_USB_NUMENDPOINTS+1];
  TUSBDescr descr;
  int i;

  // Use different descriptor depending on device speed
  if (HdIsHighSpeed())
  {
    descr.R = FDriverDescriptors->pHsConfiguration;
  }
  else
  {
    descr.R = FDriverDescriptors->pFsConfiguration;
  }

  HdSetConfiguration(cfgnum);  // Set & save the desired configuration
  Fcfgnum = cfgnum;

  // If the configuration is not 0, configure endpoints
  if (Fcfgnum != 0)
  {
    // Parse configuration to get endpoint descriptors
    descr.Parse(NULL, pEndpoints, NULL);

    i=0;
    while (pEndpoints[i].R != 0)
    {
      HdConfigureEndpoint(&pEndpoints[i]);
      i++;
    }
  }
  // Acknowledge the request
  FCtrlEndPoint->HdWrite(this,tgCONFIG_CHANGED,0,0);
}

void TUSBDriver::GetConfiguration()
{
  FCtrlEndPoint->HdWrite(this,0,&Fcfgnum, 1);
}

void TUSBDriver::GetDeviceStatus()
{
  word data;
  TUSBDescr descr;

  if (HdIsHighSpeed())
    descr.Set_CF(FDriverDescriptors->pHsConfiguration);
  else
    descr.Set_CF(FDriverDescriptors->pFsConfiguration);

  data = 0;
  // Check current configuration for power mode (if device is configured)
  if (Fcfgnum != 0)
  {
    if (descr.IsSelfPowered())
    {
      data |= 1;
    }
  }

  // Check if remote wake-up is enabled
  if (isRemoteWakeUpEnabled)
  {
    data |= 2;
  }

  // Send the device status
  FCtrlEndPoint->HdWrite(this,0,&data, 2);
}

void TUSBDriver::GetEndpointStatus(byte eptnum)
{
  word data;

  if (eptnum > BOARD_USB_NUMENDPOINTS)
  {
    FCtrlEndPoint->HdStall();
  }
  else
  {
    data = 0;
    if (getEndPoint(eptnum)->HdIsHalted())
    {
      data = 1;
    }
    // Send the endpoint status
    FCtrlEndPoint->HdWrite(this,0,&data, 2);
  }
}

void TUSBDriver::GetDescriptor(TGenericTyp type,byte index,dword length)
{
  TUSBDescr pDevice;
  TUSBDescr pConfiguration;
  TUSBDescr pQualifier;
  TUSBDescr pOtherSpeed;
  const USBGenericDescriptor **pStrings;
  byte  numStrings;
  TUSBDescr pString;

  pStrings = (const USBGenericDescriptor **) FDriverDescriptors->pStrings;
  numStrings = FDriverDescriptors->numStrings;

  // Use different set of descriptors depending on device speed
  if (HdIsHighSpeed())
  {
    trace_LOG(trace_DEBUG, "HS ");
    pDevice.Set_DD(FDriverDescriptors->pHsDevice);
    pConfiguration.Set_CF(FDriverDescriptors->pHsConfiguration);
    pQualifier.Set_DQ(FDriverDescriptors->pHsQualifier);
    pOtherSpeed.Set_CF(FDriverDescriptors->pHsOtherSpeed);
  }
  else
  {
    trace_LOG(trace_DEBUG, "FS ");
    pDevice.Set_DD(FDriverDescriptors->pFsDevice);
    pConfiguration.Set_CF(FDriverDescriptors->pFsConfiguration);
    pQualifier.Set_DQ(FDriverDescriptors->pFsQualifier);
    pOtherSpeed.Set_CF(FDriverDescriptors->pFsOtherSpeed);
  }

  // Check the descriptor type
  switch (type)
  {
    case USBGenericDescriptor_DEVICE:
      trace_LOG(trace_INFO, "Dev ");
      length = MAX(length,pDevice.GetLength()); // Adjust length and send descriptor
      FCtrlEndPoint->HdWrite(this,0,pDevice.R, length);
      break;
    case USBGenericDescriptor_CONFIGURATION:
      trace_LOG(trace_INFO, "Cfg ");
      length = MAX(length,pConfiguration.GetLength());  // Adjust length and send descriptor
      FCtrlEndPoint->HdWrite(this,0,pConfiguration.R, length);
      break;
    case USBGenericDescriptor_DEVICEQUALIFIER:
      trace_LOG(trace_INFO, "Qua ");
      if (!pQualifier.R)  // Check if descriptor exists
      {
        FCtrlEndPoint->HdStall();
      }
      else
      {
        length = MAX(length,pQualifier.GetLength());
        FCtrlEndPoint->HdWrite(this,0,pQualifier.R, length);
      }
      break;
    case USBGenericDescriptor_OTHERSPEEDCONFIGURATION:
      trace_LOG(trace_INFO, "OSC ");
      if (!pOtherSpeed.R) // Check if descriptor exists
      {
        FCtrlEndPoint->HdStall();
      }
      else
      {
        length = MAX(length,pOtherSpeed.GetLength());
        FCtrlEndPoint->HdWrite(this,0,pOtherSpeed.R, length);
      }
      break;
    case USBGenericDescriptor_STRING:
      trace_LOG(trace_INFO, "Str%d ", index);
      if (index > numStrings)  // Check if descriptor exists
      {
        FCtrlEndPoint->HdStall();
      }
      else
      {
        pString.Set_GN(pStrings[index]);
        length = MAX(length,pString.GetLength());
        trace_LOG(trace_INFO, "L=%d ", length);
        FCtrlEndPoint->HdWrite(this,0,pString.R, length);
      }
      break;
    default:
      trace_LOG(trace_WARNING,"USBDDriver_GetDescriptor: Unknown descriptor type (%d)\n\r",type);
      FCtrlEndPoint->HdStall();
      break;
  }
}

void TUSBDriver::OnDataRecived(TEndPoint *ept, Transfer *trn)
{
  if (trn->Sender==this)
  {

  }
  else
  {
    int n;

    for (n=0;n<BOARD_USB_NUMENDPOINTS;n++)
    {
      if (UserTab[n]==trn->Sender)
      {
        UserTab[n]->OnCtrlPipeTransf(trn);
        break;
      }
    }
  }
}

void TUSBDriver::OnDataSended(TEndPoint *ept, Transfer *trn)
{
  if (trn->Sender==this)
  {
    switch (trn->Tag){
      case tgCONFIG_CHANGED:
        trace_LOG(trace_INFO, "ConfigurationChanged ");
        break;
      case tgSET_ADDRES:
        HdSetAddress(My_address);
        break;
      default:
        trace_LOG(trace_INFO, "Tag=%u ",trn->Tag);
     }
  }
  else
  {
    int n;

    for (n=0;n<BOARD_USB_NUMENDPOINTS;n++)
    {
      if (UserTab[n]==trn->Sender)
      {
        UserTab[n]->OnCtrlPipeTransf(trn);
        break;
      }
    }
  }
}

bool TUSBDriver::OnRequestReceived(TUSBRequest *R)
{
  return(false);
}

void TUSBDriver::OnCtrlPipeTransf(Transfer *trn)
{

}


void TUSBDriver::SetInterface(byte infnum,byte setting)
{
  FCtrlEndPoint->HdStall();
}

void TUSBDriver::GetInterface(byte infnum)
{
  FCtrlEndPoint->HdStall();
}


void TUSBDriver::RequestReceived(TUSBRequest *R)
{
  byte cfgnum;
  byte infnum;
  byte eptnum;
  byte setting;
  byte index;
  word length;
  TGenericTyp type;
  TGenericRequest Req;
  bool Done;
  byte n;

  // Check request code
  Req = R->GetRequest();
  trace_LOG(trace_INFO, "Std(%u) ",Req);
  switch (Req) {
    case grGETDESCRIPTOR:
      // Send the requested descriptor
      type = R->GetDescriptorType();
      index = R->GetDescriptorIndex();
      length = R->GetLength();
      trace_LOG(trace_INFO, "gDesc(T=%u,I=%u,L=%u) ",type, index, length);
      GetDescriptor(type, index, length);
      break;
    case grSETADDRESS:
      // Sends a zero-length packet and then set the device address
      trace_LOG(trace_INFO, "sAddr ");
      My_address = R->GetAddress();
      if(HdIsHighSpeed())
      {
        HdSetAddress( My_address );
      }
      else
      {
        FCtrlEndPoint->HdWrite(this,tgSET_ADDRES, NULL, 0); // cbSET_ADDRES, (void *) address);//!!!
      }
      break;
    case grSETCONFIGURATION:
      // Set the requested configuration
      trace_LOG(trace_INFO, "sCfg ");
      cfgnum = R->GetConfiguration();
      SetConfiguration(cfgnum);
      break;
    case grGETCONFIGURATION:
      // Send the current configuration number
      trace_LOG(trace_INFO, "gCfg ");
      GetConfiguration();
      break;
    case grGETSTATUS:
      // Check who is the recipient
      trace_LOG(trace_INFO, "gSta ");
      switch (R->GetRecipient()) {
        case TUSBRequest::DEVICE:
          // Send the device status
          trace_LOG(trace_INFO, "Dev ");
          GetDeviceStatus();
          break;
        case TUSBRequest::ENDPOINT:
          // Send the endpoint status
          trace_LOG(trace_INFO, "Ept ");
          eptnum = R->GetEndpointNumber();
          GetEndpointStatus(eptnum);
          break;
        default:
          trace_LOG(trace_WARNING,"W: USBDDriver_RequestHandler: Unknown recipient (%d)\n\r",R->GetRecipient());
          FCtrlEndPoint->HdStall();
      }
      break;
    case grCLEARFEATURE:
      // Check which is the requested feature
      trace_LOG(trace_INFO, "cFeat ");
      switch (R->GetFeatureSelector()) {
        case fsENDPOINTHALT:
          // Unhalt endpoint and send a zero-length packet
          trace_LOG(trace_INFO, "Hlt ");
          getEndPoint(R->GetEndpointNumber())->HdUnhalt();
          FCtrlEndPoint->HdWrite(this,0, 0, 0);
          break;
        case fsDEVICEREMOTEWAKEUP:
          trace_LOG(trace_INFO, "RmWU ");
          // Disable remote wake-up and send a zero-length packet
          isRemoteWakeUpEnabled = 0;
          FCtrlEndPoint->HdWrite(this, 0, 0, 0);
          break;
        default:
          trace_LOG(trace_WARNING,"USBDDriver_RequestHandler: Unknown feature selector (%d)\n\r",R->GetFeatureSelector());
          FCtrlEndPoint->HdStall();
      }
      break;
    case grSETFEATURE:
      // Check which is the selected feature
      trace_LOG(trace_INFO, "sFeat ");
      switch (R->GetFeatureSelector()) {
        case fsDEVICEREMOTEWAKEUP:
          trace_LOG(trace_INFO, "RmWU ");                         // Enable remote wake-up and send a ZLP
          isRemoteWakeUpEnabled = 1;
          FCtrlEndPoint->HdWrite(this, 0, 0, 0);
          break;
        case fsENDPOINTHALT:
          trace_LOG(trace_INFO, "Ept ");
          getEndPoint(R->GetEndpointNumber())->HdHalt();// Halt endpoint
          FCtrlEndPoint->HdWrite(this, 0, 0, 0);
          break;

#if defined(BOARD_USB_UDPHS)
        case fsTESTMODE:
          // 7.1.20 Test Mode Support
          if ((R.GetType() == TUSBRequest::DEVICE) && ((R.GetIndex() & 0x000F) == 0))
          {
            // Handle test request
            USBDDriver_Test(R.GetTestSelector());
          }
          else
          {
            FCtrlEndPoint->HdStall();
          }
          break;
#endif

    default:
      trace_LOG(trace_WARNING,"USBDDriver_RequestHandler: Unknown feature selector (%d)\n\r",R->GetFeatureSelector());
      FCtrlEndPoint->HdStall();
    }
    break;
  case grSETINTERFACE:
    trace_LOG(trace_INFO, "sInterface ");
    infnum = R->GetInterface();
    setting = R->GetAlternateSetting();
    SetInterface(infnum, setting);
    break;

  case grGETINTERFACE:
    trace_LOG(trace_INFO, "gInterface ");
    infnum = R->GetInterface();
    GetInterface(infnum);
    break;
  default:
    Done = false;
    for (n=0;n<BOARD_USB_NUMENDPOINTS;n++)
    {
      if (UserTab[n]==NULL) break;
      Done = UserTab[n]->OnRequestReceived(R);
      if (Done) break;
    }
    if (!Done)
    {
      trace_LOG(trace_WARNING,"USBDDriver_RequestHandler: Unknown request code (%d)\n\r",R->GetRequest());
      FCtrlEndPoint->HdStall();
    }
  }
}

void TUSBDriver::ReadCtrlPipe(void *Sender,int Tag,void *Data, int Size)
{
  FCtrlEndPoint->HdRead(Sender,Tag,Data,Size);
}

void TUSBDriver::WriteCtrlPipe(void *Sender,int Tag,void *Data, int Size)
{
  FCtrlEndPoint->HdWrite(Sender,Tag,Data,Size);
}




void TUSBDriver::Init(const USBDDriverDescriptors *pDescriptors)
{
#if (BOARD_USB_BMATTRIBUTES == USBConfigurationDescriptor_SELFPOWERED_RWAKEUP) \
  || (BOARD_USB_BMATTRIBUTES == USBConfigurationDescriptor_BUSPOWERED_RWAKEUP)
  isRemoteWakeUpEnabled = 1;
#else
  isRemoteWakeUpEnabled = 0;
#endif

  Fcfgnum = 0;
  FDriverDescriptors = pDescriptors;
  TUSBHdDriver::HdInit();
}


bool TUSBDriver::IsRemoteWakeUpEnabled()
{
  return (isRemoteWakeUpEnabled);
}


void TUSBDriver::RegisterUser(TEndPointOwner *User)
{
  byte n;

  for (n=0;n<BOARD_USB_NUMENDPOINTS;n++)
  {
    if (UserTab[n]==NULL)
    {
      UserTab[n]=User;
      break;
    }
  }
}

