#include "stdio.h"
#include "stdlib.h"
#include "string.h"

#include "gtypes.h"
#include "board.h"
#include "pio.h"
#include "pio_it_us.h"
#include "ErrorsDef.h"

#include "MRF24J40.h"
#include "MCHP_MAC.h"

#include "ZigBee.h"
#include "main.h"

#define MY_PAN_ID                       0x0a0a

/************************ VARIABLES ********************************/
// permanent address definition
byte myLongAddress[MY_ADDRESS_LENGTH] = {
	0x05,
	0x05,
	0x05,
	0x05,
	0x05,
	0x05,
	0x05,
	0x05 };

//CONNECTION_ENTRY    ConnectionTable[CONNECTION_SIZE];        // The peer device records for P2P connections

byte ConnMode = 0;
byte P2PCapacityInfo;
byte LatestConnection;
// that would like to share with the peer on the
// other side of P2P connection. This information
// is applicaiton specific.

#ifdef ENABLE_SLEEP
MIWI_TICK DataRequestTimer;
#endif

//ProtocolInit
// aChannel = [11..26]

bool TZigBee::Init(bool bNetworkFreezer, byte aChannel, byte StacNumer, byte aDumping) {
	InitVar.networkFreezer = bNetworkFreezer;
	InitVar.channel = aChannel;
	InitVar.stacNumer = StacNumer;
	InitVar.dumping = aDumping;
	return Init();
}

bool TZigBee::Init() {
	memset((void*) &P2PStatus, 0, sizeof(P2PStatus));

	myPANID = MY_PAN_ID;
	myLongAddress[0] = InitVar.stacNumer;
	MACINIT_PARAM initValue;
	initValue.PAddress = myLongAddress;
	initValue.actionFlags.bits.CCAEnable = 1;
	initValue.actionFlags.bits.PAddrLength = MY_ADDRESS_LENGTH;
	initValue.actionFlags.bits.NetworkFreezer = InitVar.networkFreezer;
	initValue.actionFlags.bits.RepeaterMode = 0;
	initValue.Dumping = InitVar.dumping;
	initValue.Channel = InitVar.channel;


	bool st = HdInit(&initValue);
	if (st) {

		if (flIEEE_802_15_4) {
			word tmp = 0xFFFF;
			HdSetAltAddress(tmp, myPANID);
		}

		P2PCapacityInfo = 0;
		if (flENABLE_SLEEP) {
			P2PCapacityInfo |= 0x01;
		}
		P2PCapacityInfo |= (ConnMode << 4);
	}
	return st;
}

/************************************************************************************
 * Function:
 *      byte    MiApp_TransceiverPowerState(byte Mode)
 *
 * Summary:
 *      This function put the RF transceiver into different power state. i.e. Put the
 *      RF transceiver into sleep or wake it up.
 *
 * Description:
 *      This is the primary user interface functions for the application layer to
 *      put RF transceiver into sleep or wake it up. This function is only available
 *      to those wireless nodes that may have to disable the transceiver to save
 *      battery power.
 *
 * PreCondition:
 *      Protocol initialization has been done.
 *
 * Parameters:
 *      byte Mode - The mode of power state for the RF transceiver to be set. The possible
 *                  power states are following
 *                  * POWER_STATE_SLEEP     The deep sleep mode for RF transceiver
 *                  * POWER_STATE_WAKEUP    Wake up state, or operating state for RF transceiver
 *                  * POWER_STATE_WAKEUP_DR Put device into wakeup mode and then transmit a
 *                                          data request to the device's associated device
 *
 * Returns:
 *      The status of the operation. The following are the possible status
 *      * SUCCESS           Operation successful
 *      * ERR_TRX_FAIL      Transceiver fails to go to sleep or wake up
 *      * ERR_TX_FAIL       Transmission of Data Request command failed. Only available if the
 *                            mode is POWER_STATE_WAKEUP_DR.
 *      * ERR_RX_FAIL       Failed to receive any response to Data Request command. Only available
 *                          if   mode is POWER_STATE_WAKEUP_DR.
 *      * ERR_INVLAID_  Invalid   mode.
 *
 * Example:
 *      <code>
 *      // put RF transceiver into sleep
 *      MiApp_TransceiverPowerState(POWER_STATE_SLEEP;
 *
 *      // Put the MCU into sleep
 *      Sleep();
 *
 *      // wakes up the MCU by WDT, external interrupt or any other means
 *
 *      // make sure that RF transceiver to wake up and send out Data Request
 *      MiApp_TransceiverPowerState(POWER_STATE_WAKEUP_DR);
 *      </code>
 *
 * Remarks:
 *      None
 *
 *****************************************************************************************/
byte TZigBee::TransceiverPowerState(byte Mode) {
	switch (Mode) {
	case POWER_STATE_SLEEP: {
		if (HdPowerState(POWER_STATE_DEEP_SLEEP)) {
			P2PStatus.bits.Sleeping = 1;
			return (stOK);
		}
		return stZigBee_TRX_FAIL;
	}
	case POWER_STATE_WAKEUP: {
		if (HdPowerState(POWER_STATE_OPERATE)) {
			P2PStatus.bits.Sleeping = 0;
			return (stOK);
		}
		return stZigBee_TRX_FAIL;
	}

	case POWER_STATE_WAKEUP_DR: {
		if (HdPowerState(POWER_STATE_OPERATE) == false) {
			return (stZigBee_TRX_FAIL);
		}
		P2PStatus.bits.Sleeping = 0;
		/*
		 if( CheckForData() == false )
		 {
		 return(stZigBee_TX_FAIL);
		 }
		 */
		while (P2PStatus.bits.DataRequesting) {
			TickHd();
		}
		return stOK;
	}
	default:
		break;
	}
	return stZigBee_INVALID_INPUT;
}

#define MIN_TIME_BEETWEN_FRAMES 40

bool TZigBee::SendPacket(MAC_TRANS_PARAM *tParam, byte *TxBuffer, int Cnt) {
	// wysy³anie pakietów nie szybciej ni¿ co MIN_TIME_BEETWEN_FRAMES[ms]
	if (mDebug>=2) {
		dword tt = gettickcount();
		if (tt - lastSendPacketTick < MIN_TIME_BEETWEN_FRAMES) {
			printf("ZigBeeDelay: insert delay=%u\r\n",
					MIN_TIME_BEETWEN_FRAMES - (tt - lastSendPacketTick));
		}
	}

	while (gettickcount() - lastSendPacketTick < MIN_TIME_BEETWEN_FRAMES) {

	}
	lastSendPacketTick = gettickcount();

	return HdSendPacket(tParam, TxBuffer, Cnt);
}

void TZigBee::BuidHeader(MAC_TRANS_PARAM *tParam, bool Broadcast, byte *DestinationAddress, bool isCommand, bool SecurityEnabled) {
	BuidHeader(tParam, Broadcast, 0xffff, DestinationAddress, isCommand, SecurityEnabled);
}

void TZigBee::BuidHeader(MAC_TRANS_PARAM *tParam, word DestinationPANID, byte *DestinationAddress, bool isCommand) {
	BuidHeader(tParam, false, DestinationPANID, DestinationAddress, isCommand, false);
}

void TZigBee::BuidDataHeader(MAC_TRANS_PARAM *tParam, word DestinationPANID, byte *DestinationAddress) {
	BuidHeader(tParam, false, DestinationPANID, DestinationAddress, false, false);
}

void TZigBee::BuidDataHeader(MAC_TRANS_PARAM *tParam, byte *DestinationAddress) {
	BuidHeader(tParam, false, 0xffff, DestinationAddress, false, false);
}


void TZigBee::BuidHeader(MAC_TRANS_PARAM *tParam, bool Broadcast, word DestinationPANID, byte *DestinationAddress, bool isCommand, bool SecurityEnabled) {
	memset(tParam, 0, sizeof(MAC_TRANS_PARAM));
	tParam->flags.bits.packetType = (isCommand) ? PACKET_TYPE_COMMAND : PACKET_TYPE_DATA;
	tParam->flags.bits.ackReq = (Broadcast) ? 0 : 1;
	tParam->flags.bits.broadcast = Broadcast;
	tParam->flags.bits.secEn = SecurityEnabled;
	if (flIEEE_802_15_4) {
		tParam->altSrcAddr = 0;
		tParam->altDestAddr = (Broadcast) ? true : false;
	}

	if (ftINFER_DEST_ADDRESS)
		tParam->flags.bits.destPrsnt = 0;
	else
		tParam->flags.bits.destPrsnt = (Broadcast) ? 0 : 1;

	if (flSOURCE_ADDRESS_ABSENT) {
		if (tParam->flags.bits.packetType == PACKET_TYPE_COMMAND) {
			tParam->flags.bits.sourcePrsnt = 1;
		} else {
			tParam->flags.bits.sourcePrsnt = 0;
		}
	} else {
		tParam->flags.bits.sourcePrsnt = 1;
	}

	tParam->DestAddress = DestinationAddress;

	if (flIEEE_802_15_4) {
		tParam->DestPANID = DestinationPANID;
	}
}

bool TZigBee::BroadcastPacket(byte *TxBuf, int TxLen, bool SecEn) {
	MAC_TRANS_PARAM tParam;

	BuidHeader(&tParam, true, myPANID, NULL, false, SecEn);
	return SendPacket(&tParam, TxBuf, TxLen);
}

bool TZigBee::isSameAddress(byte *Address1, byte *Address2) {
	byte i;

	for (i = 0; i < MY_ADDRESS_LENGTH; i++) {
		if (Address1[i] != Address2[i]) {
			return (false);
		}
	}
	return (true);
}

void TZigBee::DiscardMessage(void) {
	P2PStatus.bits.RxHasUserData = 0;
	HdDiscardPacket();
}

bool TZigBee::SetChannel(byte channel) {
	return (HdSetChannel(channel, 0));
}

void TZigBee::TickHd(void) {
	// Check if transceiver receive any message.
	Mrf24Tick();
	if (HdReceivedPacket()) {
		rxMessage.flags.Val[0] = 0;
		rxMessage.flags.bits.broadcast = MACRxPacket.flags.bits.broadcast;
		rxMessage.flags.bits.secEn = MACRxPacket.flags.bits.secEn;
		rxMessage.flags.bits.command = (MACRxPacket.flags.bits.packetType == PACKET_TYPE_COMMAND) ? 1 : 0;
		rxMessage.flags.bits.srcPrsnt = MACRxPacket.flags.bits.sourcePrsnt;
		if (MACRxPacket.flags.bits.sourcePrsnt) {
			rxMessage.SourceAddress = MACRxPacket.SourceAddress;
		}
		rxMessage.SourcePANID = MACRxPacket.SourcePANID; // nie potrzebne gdy brak flIEEE_802_15_4

		rxMessage.PayloadSize = MACRxPacket.PayloadLen;
		rxMessage.Payload = MACRxPacket.Payload;
		rxMessage.PacketLQI = MACRxPacket.LQIValue;
		rxMessage.PacketRSSI = MACRxPacket.RSSIValue;

		if (rxMessage.flags.bits.command) {
			// if comes here, we know it is a command frame
			switch (rxMessage.Payload[0]) {
			default:
				// let upper application layer to handle undefined command frame
				P2PStatus.bits.RxHasUserData = 1;
				break;
			}
		} else {
			P2PStatus.bits.RxHasUserData = 1;
		}

		if (rxMessage.PayloadSize == 0) {
			P2PStatus.bits.RxHasUserData = 0;
			HdDiscardPacket();
		}
	}
}

bool TZigBee::MessageAvailable(void) {
	TickHd();
	return P2PStatus.bits.RxHasUserData;
}

