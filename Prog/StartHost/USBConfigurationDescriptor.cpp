#ifndef NOTRACE
#define NOTRACE
#endif

#include "gtypes.h"
#include "USBConfigurationDescriptor.h"

//---------------------------------------------------------------------------------------------
// USBGenericDescriptor
//---------------------------------------------------------------------------------------------

dword TUSBDescr::GetLength()                              //USBGenericDescriptor_GetLength
{
  return(GN()->bLength);
}

TGenericTyp TUSBDescr::GetType()                                //USBGenericDescriptor_GetType 
{
  return((TGenericTyp)(GN()->bDescriptorType));
}

USBGenericDescriptor *TUSBDescr::GetNextDescriptor()      //USBGenericDescriptor_GetNextDescriptor
{
  char *p;
  
  p = (char*)R;
  p +=GetLength();
  return ((USBGenericDescriptor *)p);
}

//---------------------------------------------------------------------------------------------
// USBEndpointDescriptor
//---------------------------------------------------------------------------------------------

byte TUSBDescr::GetNumber()
{
  return(ED()->bEndpointAddress & 0xF);
}
  
bool TUSBDescr::GetDirection()
{
  if ((ED()->bEndpointAddress & 0x80) != 0) 
    return(USBEndpointDescriptor_IN);
  else  
    return(USBEndpointDescriptor_OUT);
}

byte TUSBDescr::GetEndpType()
{
  return(ED()->bmAttributes & 0x3);
}

word TUSBDescr::GetMaxPacketSize()
{
  return(ED()->wMaxPacketSize);
}


//---------------------------------------------------------------------------------------------
// TUSBConfigDscr
//---------------------------------------------------------------------------------------------

dword TUSBDescr::GetTotalLength()   //USBConfigurationDescriptor_GetTotalLength
{
  return (CF()->wTotalLength);
}  
    
byte TUSBDescr::GetNumInterfaces()  //USBConfigurationDescriptor_GetNumInterfaces
{
  return (CF()->bNumInterfaces);
}  

bool TUSBDescr::IsSelfPowered()    //USBConfigurationDescriptor_IsSelfPowered
{
  if ((CF()->bmAttributes & (1 << 6)) != 0) 
    return(true);
  else  
    return(false);
}  


//USBConfigurationDescriptor_Parse
void TUSBDescr::Parse(TUSBDescr *interfaces,TUSBDescr *endpoints,TUSBDescr *others)
{
  int         size;
  TUSBDescr   dscr;

  size = GetTotalLength();
  size -= sizeof(USBConfigurationDescriptor);

  dscr.R = R;
  while (size > 0) 
  {
    dscr.R = dscr.GetNextDescriptor();
    size -= dscr.GetLength();

    switch (dscr.GetType()){
      case USBGenericDescriptor_INTERFACE :  
        if (interfaces) 
        {
          interfaces->R = dscr.R;
          interfaces++;
        }          
        break;
      case USBGenericDescriptor_ENDPOINT  :  
        if (endpoints)
        {
          endpoints->R = dscr.R;
          endpoints++;
        }           
        break;
      default :  
        if (others)
        {
          others->R = dscr.R;
          others++;
        }           
        break;
    }      
  }

  // Null-terminate arrays
  if (interfaces)   interfaces->R = 0;
  if (endpoints)    endpoints->R = 0;
  if (others)       others->R  = 0;
}

