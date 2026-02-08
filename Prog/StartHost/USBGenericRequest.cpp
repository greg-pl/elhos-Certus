#include "USBGenericRequest.h"
#include "gtypes.h"


void  trace_LOG(int lev, ...)
{
  
}  

//---------------------------------------------------------------------------------------------
// TUSBRequest
//---------------------------------------------------------------------------------------------

byte TUSBRequest::GetType()
{
  return ((R.bmRequestType >> 5) & 0x3);
}
  
TGenericRequest TUSBRequest::GetRequest()
{
  return ((TGenericRequest)R.bRequest);
}
word TUSBRequest::GetValue()
{
  return (R.wValue);
}
word TUSBRequest::GetIndex()                      // USBGenericRequest_GetIndex
{
  return(R.wIndex);
}
word TUSBRequest::GetLength()                     // USBGenericRequest_GetLength
{
  return(R.wLength);
}
byte TUSBRequest::GetEndpointNumber()
{
  return(GetIndex() & 0xF);
}
byte TUSBRequest::GetRecipient()
{
  // Recipient is in bits [0..4] of the bmRequestType field
  return(R.bmRequestType & 0xF);
}
bool TUSBRequest::GetDirection()
{
  // Transfer direction is located in bit D7 of the bmRequestType field
  if ((R.bmRequestType & 0x80) != 0)
    return(USBEndpointDescriptor_IN);
  else
    return(USBEndpointDescriptor_OUT);
}
  
byte TUSBRequest::GetInterface()         //USBInterfaceRequest_GetInterface
{
  return (GetIndex() & 0xFF);
}

byte TUSBRequest::GetAlternateSetting()   //USBInterfaceRequest_GetAlternateSetting
   
{
  return (GetValue() & 0xFF);
}
  

TFeatureSelector TUSBRequest::GetFeatureSelector()   //USBFeatureRequest_GetFeatureSelector
{
  return((TFeatureSelector)GetValue());
}

TTestSelector TUSBRequest::GetTestSelector()         //USBFeatureRequest_GetTestSelector
{
  return((TTestSelector)((GetIndex() >> 8) & 0xFF));
}

byte TUSBRequest::GetConfiguration()                //USBSetConfigurationRequest_GetConfiguration
{
  return (GetValue());
}

TGenericTyp TUSBRequest::GetDescriptorType()               //USBGetDescriptorRequest_GetDescriptorType
{
  return ((TGenericTyp)((GetValue() >> 8) & 0xFF));
}

byte TUSBRequest::GetDescriptorIndex()              //USBGetDescriptorRequest_GetDescriptorIndex 
{
  return(GetValue() & 0xFF);
}

byte TUSBRequest::GetAddress()                      //USBSetAddressRequest_GetAddress
{
  return(GetValue() & 0x7F);
}
