#ifndef USBGENERICREQUEST_H
#define USBGENERICREQUEST_H

#include "gtypes.h"
#include "USBConfigurationDescriptor.h"

typedef struct {
    byte bmRequestType:8;   // Type of request (see <Recipients>, <Types> and <Direction>).
    byte bRequest:8;        // Request code (see <Codes>).
    word wValue:16;         // wValue - Request-specific value parameter.             
    word wIndex:16;         // wIndex - Request-specific index parameter.             
    word wLength:16;        // wLength - Expected length (in bytes) of the data phase.
} USBGenericRequest;


enum TGenericRequest
     {  grGETSTATUS        = 0,   // USBGenericRequest_GETSTATUS - GET_STATUS request code.              
        grCLEARFEATURE     = 1,   // USBGenericRequest_CLEARFEATURE - CLEAR_FEATURE request code.        
        grSETFEATURE       = 3,   // USBGenericRequest_SETFEATURE - SET_FEATURE request code.            
        grSETADDRESS       = 5,   // USBGenericRequest_SETADDRESS - SET_ADDRESS request code.            
        grGETDESCRIPTOR    = 6,   // USBGenericRequest_GETDESCRIPTOR - GET_DESCRIPTOR request code.      
        grSETDESCRIPTOR    = 7,   // USBGenericRequest_SETDESCRIPTOR - SET_DESCRIPTOR request code.      
        grGETCONFIGURATION = 8,   // USBGenericRequest_GETCONFIGURATION - GET_CONFIGURATION request code.
        grSETCONFIGURATION = 9,   // USBGenericRequest_SETCONFIGURATION - SET_CONFIGURATION request code.
        grGETINTERFACE     = 10,  // USBGenericRequest_GETINTERFACE - GET_INTERFACE request code.        
        grSETINTERFACE     = 11,  // USBGenericRequest_SETINTERFACE - SET_INTERFACE request code.        
        grSYNCHFRAME       = 12}; // USBGenericRequest_SYNCHFRAME - SYNCH_FRAME request code.            

enum TFeatureSelector
     {  fsENDPOINTHALT       = 0,   // USBFeatureRequest_ENDPOINTHALT - Halt feature of an endpoint.               
        fsDEVICEREMOTEWAKEUP = 1,   // USBFeatureRequest_DEVICEREMOTEWAKEUP - Remote wake-up feature of the device.
        fsTESTMODE           = 2};  // USBFeatureRequest_TESTMODE - Test mode of the device.                       
        

enum TTestSelector
     {  TESTJ           = 1,      // USBFeatureRequest_TESTJ - Tests the high-output drive level on the D+ line.
        TESTK           = 2,      // USBFeatureRequest_TESTK - Tests the high-output drive level on the D- line.
        TESTSE0NAK      = 3,      // USBFeatureRequest_TESTSE0NAK - Tests the output impedance, low-level       
                                  //                                output voltage and loading characteristics. 
        TESTPACKET      = 4,      // USBFeatureRequest_TESTPACKET - Tests rise and fall times, eye patterns     
                                  //                                and jitter.                                 
        TESTFORCEENABLE = 5,      // USBFeatureRequest_TESTFORCEENABLE - Tests the hub disconnect detection.    
        TESTSENDZLP     = 6 };    // USBFeatureRequest_TESTSENDZLP - Send a ZLP in Test Mode.                   
        
    enum { USBGenericRequest_OUT = 0,
           USBGenericRequest_IN =1};
        

class TUSBRequest{
  public:

    enum {  DEVICE     = 0,  // USBGenericRequest_DEVICE - Recipient is the whole device.
            INTERFACE  = 1,  // USBGenericRequest_INTERFACE - Recipient is an interface. 
            ENDPOINT   = 2,  // USBGenericRequest_ENDPOINT - Recipient is an endpoint.   
            OTHER      = 3}; // USBGenericRequest_OTHER - Recipient is another entity.   
  

    enum {  STANDARD = 0,    // STANDARD - Request is standard.           
            CLASS    = 1,    // CLASS - Request is class-specific.        
            VENDOR   = 2};     // VENDOR - Request is vendor-specific.      
  
  
    USBGenericRequest R;
    byte GetType();
    TGenericRequest GetRequest();
    word GetValue();
    word GetIndex();
    word GetLength();
    byte GetEndpointNumber();
    byte GetRecipient();
    bool GetDirection();
    byte GetInterface();       
    byte GetAlternateSetting();
    TFeatureSelector GetFeatureSelector();
    TTestSelector GetTestSelector();
    byte GetConfiguration();
    TGenericTyp GetDescriptorType();
    byte GetDescriptorIndex();
    byte GetAddress();
};  
  
#endif 

