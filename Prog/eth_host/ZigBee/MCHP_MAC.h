#ifndef __MCHP_MAC_H
#define __MCHP_MAC_H

#include "gtypes.h"

#define CHANNEL_ASSESSMENT_CARRIER_SENSE    0x00
#define CHANNEL_ASSESSMENT_ENERGY_DETECT    0x01

#define POWER_STATE_DEEP_SLEEP              0x00
#define POWER_STATE_OPERATE                 0xFF


#define PACKET_TYPE_MASK        0x03
#define BROADCAST_MASK          0x04
#define SECURITY_MASK           0x08
#define REPEAT_MASK             0x10
#define ACK_MASK                0x20
#define DSTPRSNT_MASK           0x40
#define SRCPRSNT_MASK           0x80

#define PACKET_TYPE_DATA        0x00
#define PACKET_TYPE_COMMAND     0x01
#define PACKET_TYPE_ACK         0x02
#define PACKET_TYPE_RESERVE     0x03

#define FAILURE_COUNTER	100

/***************************************************************************
* Parameters to Transmit a Packet
*  
*      This structure contains configurations to transmit a packet
**************************************************************************/
typedef struct
{
  union
  {
    byte    Val[7];   
    struct
    {
      byte        packetType      ;        // type of packet. Possible types are
                                              // * PACKET_TYPE_DATA - Data type
                                              // * PACKET_TYPE_COMMAND -  Command type
                                              // * PACKET_TYPE_ACK -  Acknowledgement type
                                              // * PACKET_TYPE_RESERVE - Reserved type
      byte        broadcast       ;        // 1: broadcast, 0: unicast
      byte        secEn           ;        // 1: secure the MAC payload, 0: send plain text
      byte        repeat          ;        // 1: allow repeaters to forward the message, 0: send message directly
      byte        ackReq          ;        // 1: acknowledgement required, 0: no acknowldgement
      byte        destPrsnt       ;        // 1: destination address in the packet, 0: destination address not in the packet
      byte        sourcePrsnt     ;        // 1: source address in the packet, 0: source address not in the packet
    } bits;
  } flags;
  
  byte  *DestAddress;       // destination address
  bool	altDestAddr;        //IEEE_802.15.4 use the alternative network address as destination in the packet
  bool	altSrcAddr;         //IEEE_802.15.4 use the alternative network address as source in the packet
  word  DestPANID;          //IEEE_802.15.4 PAN identifier of the destination
} MAC_TRANS_PARAM;
    
    
/***************************************************************************
 * Content of the Received Message
 *  
 *      This structure contains all information of the received message
 **************************************************************************/
typedef struct
{
  union
  {
    byte        Val[7];  
    struct
    {
      byte    packetType      ;             // type of packet. Possible types are
                                            // * PACKET_TYPE_DATA - Data type
                                            // * PACKET_TYPE_COMMAND -  Command type
                                            // * PACKET_TYPE_ACK -  Acknowledgement type
                                            // * PACKET_TYPE_RESERVE - Reserved type
      byte    broadcast       ;             // 1: broadcast, 0: unicast
      byte    secEn           ;             // 1: secure the MAC payload, 0: send plain text
      byte    repeat          ;             // 1: allow repeaters to forward the message, 0: send message directly
      byte    ackReq          ;             // 1: acknowledgement required, 0: no acknowldgement
      byte    destPrsnt       ;             // 1: destination address in the packet, 0: destination address not in the packet
      byte    sourcePrsnt     ;             // 1: source address in the packet, 0: source address not in the packet
    } bits;
  } flags;
      
  byte *SourceAddress;                      // Address of the Sender
  byte *Payload;                            // Pointer to the payload
  byte  PayloadLen;                         // Payload size
  byte  RSSIValue;                          // RSSI value for the received packet
  byte  LQIValue;                           // LQI value for the received packet
  bool  altSourceAddress;                   // IEEE_802.15.4: Source address is the alternative network address
  word  SourcePANID;                        // IEEE_802.15.4: PAN ID of the sender
} MAC_RECEIVED_PACKET;
        
/***************************************************************************
 * Initialization Parameters for MAC
 *  
 *      This structure contains parameters in the initialization
 **************************************************************************/
typedef struct
{
  union
  {
    byte Val[4];
    struct
    {
      byte    RepeaterMode    ;             // 1: Allow to act as repeater, 0: disable repeater function
      byte    CCAEnable       ;             // 1: Enable Clear Channel Assessment, 0: Disable CCA
      byte    NetworkFreezer  ;
      byte    PAddrLength     ;             // Length of the permanent address, range from 1 to 8.
    } bits;   
  } actionFlags;
  byte *PAddress;                                 // Permenet transceiver address
  byte Dumping;
  byte Channel;
} MACINIT_PARAM;
    
extern MAC_RECEIVED_PACKET  MACRxPacket;
    
    
#define MY_ADDRESS_LENGTH       8 

#endif

