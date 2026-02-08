#ifndef __ZIGBEE_MODULE__
#define __ZIGBEE_MODULE__

//#include "ConfigP2P.h"
//#include "SymbolTime.h"
#include "MCHP_MAC.h"
#include "MRF24J40.h"

#define PAYLOAD_START                           0

#define STATUS_SUCCESS                          0x00
#define STATUS_EXISTS                           0x01
#define STATUS_ACTIVE_SCAN                      0x02
#define STATUS_ENTRY_NOT_EXIST                  0xF0
#define STATUS_NOT_ENOUGH_SPACE                 0xF1
#define STATUS_NOT_SAME_PAN                     0xF2
#define STATUS_NOT_PERMITTED                    0xF3

#define CMD_P2P_CONNECTION_REQUEST              0x81
#define CMD_P2P_CONNECTION_REMOVAL_REQUEST      0x82
#define CMD_DATA_REQUEST                        0x83
#define CMD_CHANNEL_HOPPING                     0x84
#define CMD_TIME_SYNCHRONIZATION_REQUEST        0x85
#define CMD_TIME_SYNCHRONIZATION_NOTIFICATION   0x86

#define CMD_TIME_SYNC_DATA_PACKET               0x8A
#define CMD_TIME_SYNC_COMMAND_PACKET            0x8B

#define CMD_P2P_CONNECTION_RESPONSE             0x91
#define CMD_P2P_CONNECTION_REMOVAL_RESPONSE     0x92

#define CMD_MAC_DATA_REQUEST                    0x04

#if defined(ENABLE_ED_SCAN) && defined(ENABLE_FREQUENCY_AGILITY)
#define FREQUENCY_AGILITY_STARTER
#endif

#define MICRO_SECOND_PER_COUNTER_TICK   (1000000ul / ( COUNTER_CRYSTAL_FREQ / 8 ))

#define CONNECTION_SIZE             10

typedef union {
	byte Val[7];                            // the value of the P2P capacitity
	struct _P2P_CAPACITY_BITS {
		byte RXOnWhileIdel;    // if device turns on radio when idle
		byte DataRequestNeeded;    // if data request is required when device turns off radio when
								   // idle. It is used to decide if an indirect message is necessary
								   // to be stored.
		byte TimeSynchronization;    // reserved bit for future development
		byte SecurityCapacity;    // if the device is capable of handling encrypted information
		byte ConnectionMode;
		byte filler;
		byte isValid;    // use this bit to indicate that this entry is a valid entry
	} bits;
} P2P_CAPACITY;

typedef struct {
	dword TickStart;                          // start time of the indirect message. Used for checking
											  // indirect message time out
	word DestPANID;                               // the PAN identifier for the destination node
	union {
		byte DestLongAddress[MY_ADDRESS_LENGTH];    // unicast destination long address
		byte DestIndex[CONNECTION_SIZE];            // broadcast index of the P2P Connection Entries
													// for destination RFD devices
	} DestAddress;                                // destination address for the indirect message. Can either for unicast or broadcast
	union {
		byte Val[4];                        // value for the flags
		struct {
			byte isValid;    // if this indirect message is valid
			byte isBroadcast;    // if this indirect message is for broadcasting
			byte isCommand;    // if this indirect message a command
			byte isSecured;    // if this indirect message requires encryption
		} bits;                          // bit map of the flags
	} flags;                             // flags for indirect message
	byte PayLoadSize;                    // the indirect message pay load size
	byte PayLoad[110];
} INDIRECT_MESSAGE;

typedef union {
	byte Val[7];
	struct {
		byte Sleeping;     // indicate if the device in sleeping state
		byte SaveConnection;     // indicate if it is time for Network Freezer module to
								 // save valid connections. Important because there may be
								 // more than one response coming back and NVM operation is
								 // blocking
		byte DataRequesting;     // indicate that device is in the process of data request
								 // from its parent. Only effective if device enables sleeping
		byte RxHasUserData;     // indicate if the received frame needs processing from
								// the application layer
		byte SearchConnection;     // indicate if the stack is currently in the process of
								   // looking for new connection
		byte Resync;     // indicate if the stack is currently in the process of
						 // resynchronizing connection with the peer device
		byte Enhanced_DR_SecEn;
	} bits;
} P2P_STATUS;

typedef struct {
	union {
		byte Val[7];
		struct {
			byte broadcast;      // 1: broadcast message
			byte ackReq;      // 1: sender request acknowledgement in MAC.
			byte secEn;      // 1: application payload has been secured
			byte repeat;      // 1: message received through a repeater
			byte command;      // 1: message is a command frame
			byte srcPrsnt;      // 1: source address present in the packet
			byte altSrcAddr;      // 1: source address is alternative network address
		} bits;
	} flags;
	word SourcePANID;                // PAN Identifier of the sender
	byte *SourceAddress;             // pointer to the source address
	byte *Payload;                   // pointer to the application payload
	byte PayloadSize;                // application payload length
	byte PacketRSSI;                 // RSSI value of the receive message
	byte PacketLQI;                  // LQI value of the received message

} RECEIVED_MESSAGE;

enum {
	POWER_STATE_SLEEP = 0x00,
	POWER_STATE_WAKEUP,
	POWER_STATE_WAKEUP_DR,
};

class TZigBee: public TMrf24 {
private:
	volatile P2P_STATUS P2PStatus;
	word myPANID;                    // the PAN Identifier for the device
	void TickHd(void);
	struct{
		bool networkFreezer;
		byte channel;
		byte stacNumer;
		byte dumping;
	} InitVar;

	bool flIEEE_802_15_4;
	bool flENABLE_SLEEP;
	bool ftINFER_DEST_ADDRESS;
	bool flSOURCE_ADDRESS_ABSENT;
	dword lastSendPacketTick;

	void BuidHeader(MAC_TRANS_PARAM *tParam, bool Broadcast, word DestinationPANID, byte *DestinationAddress, bool isCommand, bool SecurityEnabled);
	void BuidHeader(MAC_TRANS_PARAM *tParam, bool Broadcast, byte *DestinationAddress, bool isCommand, bool SecurityEnabled);
	void BuidHeader(MAC_TRANS_PARAM *tParam, word DestinationPANID, byte *DestinationAddress, bool isCommand);
protected:
	RECEIVED_MESSAGE rxMessage;
	byte mDebug;
	void BuidDataHeader(MAC_TRANS_PARAM *tParam, word DestinationPANID, byte *DestinationAddress);
	void BuidDataHeader(MAC_TRANS_PARAM *tParam, byte *DestinationAddress);
	bool MessageAvailable(void);
	bool SendPacket(MAC_TRANS_PARAM *tParam, byte *TxBuffer, int Cnt);
	bool BroadcastPacket(byte *TxBuf, int TxLen, bool SecEn);
	byte TransceiverPowerState(byte Mode);
	static bool isSameAddress(byte *Address1, byte *Address2);
	void DiscardMessage(void);
	bool SetChannel(byte channel);
public:
	bool Init(bool bNetworkFreezer, byte aChannel, byte StacNumer, byte aDumping);
	bool Init();
};

#endif

