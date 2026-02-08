
#ifndef USBCONFIGURATIONDESCRIPTOR_H
#define USBCONFIGURATIONDESCRIPTOR_H

#include "gtypes.h"



//---------------------------------------------------------------------------------------------
// USBGenericDescriptor
//---------------------------------------------------------------------------------------------
typedef struct {
    byte bLength;
    byte bDescriptorType;
} __attribute__ ((packed)) USBGenericDescriptor; // GCC


//---------------------------------------------------------------------------------------------
// USBEndpointDescriptor
//---------------------------------------------------------------------------------------------

#define USBEndpointDescriptor_CONTROL       0
#define USBEndpointDescriptor_ISOCHRONOUS   1
#define USBEndpointDescriptor_BULK          2
#define USBEndpointDescriptor_INTERRUPT     3

typedef struct {
   byte bLength;         
   byte bDescriptorType; 
   byte bEndpointAddress;                   
   byte bmAttributes;    
   word wMaxPacketSize;                      
   byte bInterval;       
} __attribute__ ((packed)) USBEndpointDescriptor; // GCC


/*
    Macro: USBEndpointDescriptor_ADDRESS
        Calculates the address of an endpoint given its number and direction
        (see <Directions>).
*/

#define USBEndpointDescriptor_ADDRESS(direction, number) \
    (((direction & 0x01) << 7) | (number & 0xF))


//---------------------------------------------------------------------------------------------
// USBInterfaceDescriptor
//---------------------------------------------------------------------------------------------
#define CDCCommunicationInterfaceDescriptor_CLASS                   0x02
#define CDCCommunicationInterfaceDescriptor_ABSTRACTCONTROLMODEL    0x02
#define CDCCommunicationInterfaceDescriptor_NOPROTOCOL              0x00

/*
    Constants: Data interface values
        CDCDataInterfaceDescriptor_CLASS - Interface class code for a data class interface.
        CDCDataInterfaceDescriptor_SUBCLASS - Interface subclass code for a data class interface.
        CDCDataInterfaceDescriptor_NOPROTOCOL - Protocol code for a data class
            interface which does not implement any particular protocol.
*/
#define CDCDataInterfaceDescriptor_CLASS        0x0A
#define CDCDataInterfaceDescriptor_SUBCLASS     0x00
#define CDCDataInterfaceDescriptor_NOPROTOCOL   0x00

typedef struct {
   byte bLength;           
   byte bDescriptorType;   
   byte bInterfaceNumber;  
   byte bAlternateSetting; 
   byte bNumEndpoints;     
   byte bInterfaceClass;   
   byte bInterfaceSubClass;
   byte bInterfaceProtocol;
   byte iInterface;        
} __attribute__ ((packed)) USBInterfaceDescriptor; // GCC

//---------------------------------------------------------------------------------------------
// USBDeviceDescriptor
//---------------------------------------------------------------------------------------------

#define USBDeviceDescriptor_USB2_00         0x0200


typedef struct {
   byte bLength;           
   byte bDescriptorType;   
   word bcdUSB;            
   byte bDeviceClass;      
   byte bDeviceSubClass;   
   byte bDeviceProtocol;   
   byte bMaxPacketSize0;   
   word idVendor;          
   word idProduct;         
   word bcdDevice;         
   byte iManufacturer;     
   byte iProduct;          
   byte iSerialNumber;     
   byte bNumConfigurations;
} __attribute__ ((packed)) USBDeviceDescriptor; // GCC


//---------------------------------------------------------------------------------------------
// USBDeviceQualifierDescriptor
//---------------------------------------------------------------------------------------------
typedef struct {

   byte bLength;           
   byte bDescriptorType;   
   word bcdUSB;            
   byte bDeviceClass;      
   byte bDeviceSubClass;   
   byte bDeviceProtocol;   
   byte bMaxPacketSize0;   
   byte bNumConfigurations;
   byte bReserved;         

} __attribute__ ((packed)) USBDeviceQualifierDescriptor; // GCC

//---------------------------------------------------------------------------------------------
// USBConfigurationDescriptor
//---------------------------------------------------------------------------------------------
/*
    Constants: Attributes
        USBConfigurationDescriptor_BUSPOWERED_NORWAKEUP - Device is bus-powered
            and not support remote wake-up.
        USBConfigurationDescriptor_SELFPOWERED_NORWAKEUP - Device is self-powered
            and not support remote wake-up.
        USBConfigurationDescriptor_BUSPOWERED_RWAKEUP - Device is bus-powered
            and supports remote wake-up.
        USBConfigurationDescriptor_SELFPOWERED_RWAKEUP - Device is self-powered
            and supports remote wake-up.
*/
#define USBConfigurationDescriptor_BUSPOWERED_NORWAKEUP  0x80
#define USBConfigurationDescriptor_SELFPOWERED_NORWAKEUP 0xC0
#define USBConfigurationDescriptor_BUSPOWERED_RWAKEUP    0xA0
#define USBConfigurationDescriptor_SELFPOWERED_RWAKEUP   0xE0

/*
    Macros:
        USBConfigurationDescriptor_POWER - Calculates the value of the power
                                           consumption field given the value in mA.
*/


#define USBConfigurationDescriptor_POWER(power)     (power / 2)


typedef struct {
   byte bLength;             
   byte bDescriptorType;     
   word wTotalLength;            
   byte bNumInterfaces;      
   byte bConfigurationValue; 
   byte iConfiguration;       
   byte bmAttributes;         
   byte bMaxPower;           
} __attribute__ ((packed)) USBConfigurationDescriptor; // GCC


//---------------------------------------------------------------------------------------------
// TUSBDescr
//---------------------------------------------------------------------------------------------
  enum TGenericTyp {
          USBGenericDescriptor_DEVICE                   =  1,      // USBGenericDescriptor_DEVICE - Device descriptor type.                                    
          USBGenericDescriptor_CONFIGURATION            =  2,      // USBGenericDescriptor_CONFIGURATION - Configuration descriptor type.                      
          USBGenericDescriptor_STRING                   =  3,      // USBGenericDescriptor_STRING - String descriptor type.                                    
          USBGenericDescriptor_INTERFACE                =  4,      // USBGenericDescriptor_INTERFACE - Interface descriptor type.                              
          USBGenericDescriptor_ENDPOINT                 =  5,      // USBGenericDescriptor_ENDPOINT - Endpoint descriptor type.                                
          USBGenericDescriptor_DEVICEQUALIFIER          =  6,      // USBGenericDescriptor_DEVICEQUALIFIER - Device qualifier descriptor type.                 
          USBGenericDescriptor_OTHERSPEEDCONFIGURATION  =  7,      // USBGenericDescriptor_OTHERSPEEDCONFIGURATION - Other speed configuration descriptor type.
          USBGenericDescriptor_INTERFACEPOWER           =  8 };    // USBGenericDescriptor_INTERFACEPOWER - Interface power descriptor type.                   

  enum { USBEndpointDescriptor_OUT = 0,
         USBEndpointDescriptor_IN =1};

  enum {  USBEndpointDescriptor_MAXCTRLSIZE_FS        =  64,      // Maximum size for a full-speed control endpoint.
          USBEndpointDescriptor_MAXCTRLSIZE_HS        =  64,      // Maximum size for a high-speed control endpoint.
          USBEndpointDescriptor_MAXBULKSIZE_FS        =  64,      // Maximum size for a full-speed bulk endpoint.
          USBEndpointDescriptor_MAXBULKSIZE_HS        =  512,     // Maximum size for a high-speed bulk endpoint.
          USBEndpointDescriptor_MAXINTERRUPTSIZE_FS   =  64,      // Maximum size for a full-speed interrupt endpoint.
          USBEndpointDescriptor_MAXINTERRUPTSIZE_HS   =  1024,    // Maximum size for a high-speed interrupt endpoint.
          USBEndpointDescriptor_MAXISOCHRONOUSSIZE_FS =  1023,    // Maximum size for a full-speed isochronous endpoint.
          USBEndpointDescriptor_MAXISOCHRONOUSSIZE_HS =  1024};   // Maximum size for a high-speed isochronous endpoint.

class TUSBDescr{
  public:
    const void *R;
  public:

    const USBGenericDescriptor *GN()  {return((USBGenericDescriptor*)R);};
    dword GetLength();                              //USBGenericDescriptor_GetLength
    TGenericTyp  GetType();                         //USBGenericDescriptor_GetType 
    USBGenericDescriptor *GetNextDescriptor();      //USBGenericDescriptor_GetNextDescriptor
    void  Set_GN(const USBGenericDescriptor *c) {R = c; };

  public:  // USBEndpointDescriptor

    enum {  CONTROL     =  0,   // USBEndpointDescriptor_CONTROL - Control endpoint type.        
            ISOCHRONOUS =  1,   // USBEndpointDescriptor_ISOCHRONOUS - Isochronous endpoint type.
            BULK        =  2,   // USBEndpointDescriptor_BULK - Bulk endpoint type.              
            INTERRUPT   =  3};  // USBEndpointDescriptor_INTERRUPT - Interrupt endpoint type.    

           
    const USBEndpointDescriptor *ED() {return((USBEndpointDescriptor*)R);};
    void  Set_ED(const USBEndpointDescriptor *c) {R = c; };
    byte GetNumber();
    bool GetDirection();
    byte GetEndpType();
    word GetMaxPacketSize();
  public:  // USBInterfaceDescriptor
    const USBInterfaceDescriptor *IF() {return((USBInterfaceDescriptor*)R);};
    void  Set_IF(const USBInterfaceDescriptor *c) {R = c; };
    
  public:  // USBConfigurationDescriptor
    const USBConfigurationDescriptor *CF() {return((USBConfigurationDescriptor*)R);};
    void  Set_CF(const USBConfigurationDescriptor *c) {R = c; };
    dword GetTotalLength();
    byte  GetNumInterfaces();
    bool  IsSelfPowered();
    void  Parse(TUSBDescr *interfaces,TUSBDescr *endpoints,TUSBDescr *others);
  public: // USBDeviceDescriptor  
    void  Set_DD(const USBDeviceDescriptor *c) {R = c; };
  public: // USBDeviceQualifierDescriptor
    void  Set_DQ(const USBDeviceQualifierDescriptor *c) {R = c; };
};


//---------------------------------------------------------------------------------------------
// USBDDriverDescriptors
//---------------------------------------------------------------------------------------------

typedef struct {
    const USBDeviceDescriptor           *pFsDevice;             /// Pointer to the full-speed device descriptor.
    const USBConfigurationDescriptor    *pFsConfiguration;      /// Pointer to the full-speed configuration descriptor.
    const USBDeviceQualifierDescriptor  *pFsQualifier;          /// Pointer to the full-speed qualifier descriptor.
    const USBConfigurationDescriptor    *pFsOtherSpeed;         /// Pointer to the full-speed other speed configuration descriptor.
    const USBDeviceDescriptor           *pHsDevice;             /// Pointer to the high-speed device descriptor.
    const USBConfigurationDescriptor    *pHsConfiguration;      /// Pointer to the high-speed configuration descriptor.
    const USBDeviceQualifierDescriptor  *pHsQualifier;          /// Pointer to the high-speed qualifier descriptor.
    const USBConfigurationDescriptor    *pHsOtherSpeed;         /// Pointer to the high-speed other speed configuration descriptor.
    const unsigned char                 **pStrings;             /// Pointer to the list of string descriptors.
    unsigned char numStrings;                                   /// Number of string descriptors in list.
} USBDDriverDescriptors;


#endif 

