#include "ZigBee.h"
#include "gtypes.h"
#include "strutils.h"
#include "CanCallBoot.h"

#define ZIGBEE_DEV_NAME_SIZE 32
#define ADR_LEN   8

#define STATUS_LOWBAT	      0x01
#define STATUS_POWER_SET	  0x02
#define STATUS_CHRG		      0x04

typedef struct {

	byte Adr[ADR_LEN];
	struct {
		byte DevType;
		byte DevVer;
		TVer Ver;
		TKalibrDt KalibrDt;
		TKalibrPt KalibrVBat;
		TKalibrPt KalibrV12;
		char Name[ZIGBEE_DEV_NAME_SIZE];
		byte DevStatus;
		float BatteryVol;
		byte Dumping;
		word StartCnt;
		struct {
			word PowerOn;
			word External;
			word BrownOut;
			word WatchDog;
			word Jtag;
		} RstCnt;
		word DBG1;
		word DBG2;
	} ZD;
	byte DataSeqNr;
	dword DataRecTick;
	byte DataErrCnt;
	int DataCnt;
	bool Measuring;
	dword MeasureTick;
	dword StatusTick;
	int SendErrMsgCnt;

	TWspLin wsp;
	byte RSSI_Val;
	byte LQI_Val;
	int FrameCnt;
} TZigBeeDev;

#define  ZIGBEE_MAX_DEV  20
class TZigBeeDevice: public TZigBee {
private:
	enum {
		cmW_OFF = 0, cmW_CONT = 1, cmW_ON = 2,

		TIME_INTERVAL = 10, // czas pomiêdzy kolejnymi pomiarami w [ms]
		MEAS_IN_FRAME = 8, // by³o 20 ilosc danych w ramce
		TIME_MESURE_CONT = 8 * 1000, // czas wysy³ania komunikatów do urz¹dzeñ, aby nie zatrzyma³ sie pomiar
		TIME_NODATA = 2 * 1000, // czas w przerwy dla danych otrzymywanych przez ZigBee
		MAX_ERR_MSG = 10, // iloœc raportów do PC o nie otrzymanych danych ZigBee
	};

	byte FAktivDev;
	byte FDeviceCnt;
	dword FZigBeeZeroTick;
	struct {
		dword StartTick;
		byte DevNr;
		byte PkNr;
	} FCANKalibr;
	int FindDev(byte *adr);
	dword FScanTick;
	int FScanCnt;
	dword FReInitTick;
	void ProceedMessage();
	bool FRdStatus(byte DevNr);
	bool FStartMeasure(byte DevNr, byte TimeInterval);
	bool FContMeasure(byte DevNr);
	bool FStopMeasure(byte DevNr);
	void SendDataToHost(byte DevNr, byte *Data);
	void SendStatusToHost(byte DevNr, byte *Data);
	void SendInfoToHost(byte DevNr);
	void SendInfoToHostDumping(byte DevNr);
	void SendKalibrToHost(byte DevNr, byte *Data);
	int FSetDumping(byte DevNr, byte Dumping);
	void MyBuidDataHeader(MAC_TRANS_PARAM *tParam, byte *DestinationAddress);
	bool doScan_1();


public:
	TZigBeeDevice();
	void NextDev();
	void PrevDev();
	byte AktivDev() {
		return FAktivDev;
	}
	void Tick();
	bool doSynchTime();
	bool doScan();

	bool Shell(char Key);
	int CanSendParams(TCanUsrMsg *Rpl, TCanUsrMsg *Msg);
	void DoAfterEngines();
public:
	TZigBeeDev DevTab[ZIGBEE_MAX_DEV];
	bool doStartKalibr(byte DevNr, byte Nr, float Val, bool FromCAN);
	int doOnOffDeviceType(byte DevNr, byte OnOff, byte TimeInterval);
	bool GetSoftVer(byte DevNr, TVer *Ver);
	int doRdStatus(byte DevNr);
	int doSetDevDumping(byte DevNr, byte aDumping);

};

