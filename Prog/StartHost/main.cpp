#include "_ansi.h"
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#include "board.h"
#include "ErrorsDef.h"
#include "pit.h"
#include "pio.h"
#include "pio_it.h"
#include "aic.h"
#include "modbus.h"
#include "modbustools.h"
#include "main.h"
#include "noinit.h"
#include "SysCallBoot.h"
#include "CanCallBoot.h"
#include "DataStrmCallBoot.h"
#include "dbgu.h"
#include "CrcFunc.h"

#include "can.h"
#include "CanMemHost.h"
#include "CanMsg.h"
#include "SysCfg.h"

#include "USBDriver.h"
#include "SysDataStream.h"
#include "iicdev.h"
#include "leds.h"
#include "hal_host.h"

#include "USBTxtPort.h"


#define HOST_ID      1

#define JUMP_TO(v)    (((fp)(&v))())

const Pin pinsDbgu[] = {
		PINS_DBGU };
const Pin PrgBlkPin[] = {
		PIN_PRG_BLK };

//HDW5, HDW6
const Pin pins5Leds[] = {
		PIN5_LEDS
};
const Pin pins5Uart0IO[] = {
		PIN5_USART0_IO
};

//HDW2
const Pin pins2Leds[] = {
		PIN2_LEDS
};
const Pin pins2Uart0IO[] = {
		PIN2_USART0_IO
};

volatile byte TabSysCtrl[MAX_CTRL];

typedef struct {
	dword BurnSign;
	dword DestinationAddress;
	dword DataSize;
	dword ErrorCode;       // wynik wykonania procedury programowania
	dword LockPages;       // strony zablokowane
	dword tmp1;
	dword tmp2;
	dword tmp3;
	dword tmp4;
	word DataCRC;
	word HeaderCrc;
} TBurnBlock;

#define TAB_VEC_SIGN        0x12456789
#define BURN_SIGN           0xAA176655

enum {
	prsOK = 0,
	prsHEADER_CRC_ERROR,
	prsHEADER_SIGN_ERROR,
	prsDATA_TOO_BIG,
	prsHEADER_DATA_ERROR,
	prsPROG_ERR,
	prsLOCK_ERR,
	prsUNPROTECT_ERROR,
	prsDEST_ADR_ERROR,
	prsDEST_SIZE_ERROR
};

TBurnBlock BurnDataRec;
bool RestartAfterProgFlash;
TModbus *Modbus;

TVecTable VecTable = {
	TAB_VEC_SIGN,
	1,
	NULL, // &ProgBuffer,
	0,    // sizeof(ProgBuffer),
	&BurnDataRec };

extern "C" void LoadDevInfo(byte *buf) {
	dword VecStart;

	VecStart = (dword) &VecTable;
	memset(buf, 0, 12);
	if (!NIR.UserProgExist)
		memcpy(buf, "START", 5);
	else
		memcpy(buf, "MAIN", 4);
	buf[8] = VecStart >> 24;
	buf[9] = VecStart >> 16;
	buf[10] = VecStart >> 8;
	buf[11] = VecStart;
}

//-----------------------------------------------------------------------------
// programowanie flash'a
//-----------------------------------------------------------------------------
#define __RAM_FUNC  __attribute__ ((section (".ramfunc")))
#define AT91C_IFLASH_PAGE_SIZE_4   (AT91C_IFLASH_PAGE_SIZE/4)

#define RESET  AT91C_BASE_RSTC->RSTC_RCR = (0xA5 << 24) | AT91C_RSTC_PROCRST;

int FCR_Command(dword val) __RAM_FUNC;
int SetFCRReg(dword val) __RAM_FUNC;
int FlashProgExecPage(dword *dst, dword *src, int len) __RAM_FUNC;
int FlashProgExec(dword *dst, dword *src, int len) __RAM_FUNC;

int FCR_Command(dword val) {
	int a;

	AT91C_BASE_MC->MC_FCR = val;
	while (1) {
		a = AT91C_BASE_MC->MC_FSR;
		if ((a & AT91C_MC_FRDY) == 1)
			break;
	}
	a &= (AT91C_MC_LOCKE | AT91C_MC_PROGE);
	return (a);
}

int SetFCRReg(dword val) {
	int a;
	dword M;

	M = AT91C_BASE_AIC->AIC_DCR;
	AT91C_BASE_AIC->AIC_DCR = M | AT91C_AIC_DCR_GMSK;  // zablokowanie wszystkich przerwañ
	a = FCR_Command(val);
	AT91C_BASE_AIC->AIC_DCR = M;  // odblokowanie wszystkich przerwañ

	return (a);
}

// len iloœæ w dword (4bytes)
int FlashProgExecPage(dword *dst, dword *src, int len) {
	int i;
	int PageNr;

	PageNr = ((dword) dst - AT91C_IFLASH) / AT91C_IFLASH_PAGE_SIZE;

	i = 0;
	while (i < len) {
		*dst++ = *src++;
		i++;
	}

	while (i < AT91C_IFLASH_PAGE_SIZE_4) {
		*dst++ = 0xFFFFFFFF;
		i++;
	}
	return (FCR_Command((0x5A << 24) | (PageNr << 8) | AT91C_MC_FCMD_START_PROG));
}

int FlashProgExec(dword *dst, dword *src, int len) {
	dword M;
	int len1;
	int st;

	dst = (dword*) ((dword) dst & 0xffffff00);
	len = (len + 3) >> 2;

	M = AT91C_BASE_AIC->AIC_DCR;
	AT91C_BASE_AIC->AIC_DCR = M | AT91C_AIC_DCR_GMSK;  // zablokowanie wszystkich przerwañ

	st = 0;
	while (len) {
		WDT_RESTART;
		len1 = len;
		if (len1 > AT91C_IFLASH_PAGE_SIZE_4)
			len1 = AT91C_IFLASH_PAGE_SIZE_4;
		st = FlashProgExecPage(dst, src, len1);
		if (st != 0)
			break;
		len -= len1;
		src += len1;
		dst += len1;
	}
	if (RestartAfterProgFlash) {
		RESET;
	}
	AT91C_BASE_AIC->AIC_DCR = M;  // odblokowanie wszystkich przerwañ
	return (st);
}

// Round a number to the nearest integral value (number must have been
// multiplied by 10, e.g. to round 10.3 enter 103).
#define ROUND_DIV10(n)    ((((n) % 10) >= 5) ? (((n) / 10) + 1) : ((n) / 10))

#define FMCN_NVM (ROUND_DIV10((dword)(1.0*(BOARD_MCK/100000))))
#define FMCN_PRG (ROUND_DIV10((dword)(1.5*(BOARD_MCK/100000))))

static void FlashProgPrepare() {
	AT91C_BASE_MC->MC_FMR = (FMCN_PRG << 16) | AT91C_MC_FWS_1FWS | 0x00;
}

static bool UnprotectFlash(dword Adr, dword Size) {
	int Pg, PgEnd;

	Pg = (Adr - AT91C_IFLASH) / AT91C_IFLASH_LOCK_REGION_SIZE;
	PgEnd = (Adr + Size - AT91C_IFLASH - 1) / AT91C_IFLASH_LOCK_REGION_SIZE;
	return (true);
}

static void ProgFlash(void) {
	word CrcData, CrcHeader;
	int a;

	CrcHeader = TCrc::Bild((byte*) &BurnDataRec, sizeof(BurnDataRec));
	if (CrcHeader != 0) {
		BurnDataRec.ErrorCode = prsHEADER_CRC_ERROR;
		return;
	}

	if (BurnDataRec.BurnSign != BURN_SIGN) {
		BurnDataRec.ErrorCode = prsHEADER_SIGN_ERROR;
		return;
	}

	if (BurnDataRec.DataSize > VecTable.ProgBufSize) {
		BurnDataRec.ErrorCode = prsDATA_TOO_BIG;
		return;
	}

	CrcData = TCrc::Bild((byte*) VecTable.ProgBufAddr, BurnDataRec.DataSize);
	if (BurnDataRec.DataCRC != CrcData) {
		BurnDataRec.ErrorCode = prsHEADER_DATA_ERROR;
		return;
	}
	if (BurnDataRec.DestinationAddress < AT91C_IFLASH || BurnDataRec.DestinationAddress > AT91C_IFLASH + AT91C_IFLASH_SIZE) {
		BurnDataRec.ErrorCode = prsDEST_ADR_ERROR;
		return;
	}
	if (BurnDataRec.DestinationAddress + BurnDataRec.DataSize > AT91C_IFLASH + AT91C_IFLASH_SIZE) {
		BurnDataRec.ErrorCode = prsDEST_SIZE_ERROR;
		return;
	}

	if (!UnprotectFlash(BurnDataRec.DestinationAddress, BurnDataRec.DataSize)) {
		BurnDataRec.ErrorCode = prsUNPROTECT_ERROR;
		return;
	}

	FlashProgPrepare();

	RestartAfterProgFlash = (BurnDataRec.DestinationAddress < SYS_CONT - 0x400); //miejsce na konfiguracje

	a = FlashProgExec((dword*) BurnDataRec.DestinationAddress, VecTable.ProgBufAddr, BurnDataRec.DataSize);

	BurnDataRec.ErrorCode = prsOK;
	if (a & AT91C_MC_PROGE)
		BurnDataRec.ErrorCode = prsPROG_ERR;
	if (a & AT91C_MC_LOCKE)
		BurnDataRec.ErrorCode = prsLOCK_ERR;
}

static void ExecFlashCommand(byte kod) {
	int NvmBitNr;
	int ATErr;

	ATErr = 0;
	switch (kod) {
	case 1:     // ustawienia startu z FLASH
		NvmBitNr = 2;
		AT91C_BASE_MC->MC_FMR = (FMCN_NVM << 16) | AT91C_MC_FWS_1FWS | 0x00;
		ATErr = SetFCRReg((0x5A << 24) | (NvmBitNr << 8) | AT91C_MC_FCMD_SET_GP_NVM);
		break;
	case 2:     // ustawienia startu z ROM (SAM-BA)
		NvmBitNr = 2;
		AT91C_BASE_MC->MC_FMR = (FMCN_NVM << 16) | AT91C_MC_FWS_1FWS | 0x00;
		ATErr = SetFCRReg((0x5A << 24) | (NvmBitNr << 8) | AT91C_MC_FCMD_CLR_GP_NVM);  //GPNVM2
		break;
	case 3:     // uruchomienie procedury zapisu do flash
		ProgFlash();
		break;
	}
}

int ExtProgFlash(dword *dst, dword *src, int len) {
	if ((dword) dst < AT91C_IFLASH || (dword) dst > AT91C_IFLASH + AT91C_IFLASH_SIZE) {
		return prsDEST_ADR_ERROR;
	}
	if (!UnprotectFlash((dword) dst, len)) {
		return prsUNPROTECT_ERROR;
	}
	FlashProgPrepare();

	return (FlashProgExec(dst, src, len));
}

//-----------------------------------------------------------------------------
// przerwanie czasowe
//-----------------------------------------------------------------------------
static handler_func User_Timer_Proc = NULL;
static handler_func User_Sys_Proc = NULL;
int DoResetTimer = 0;

void Reset(int tm) {
	DoResetTimer = tm;
}

static void ISR_Pit(void) {
	static int div10 = 0;
	dword status;

	status = PIT_GetStatus() & AT91C_PITC_PITS; // Read the PIT status register
	if (status != 0) {
		// Read the PIVR to acknowledge interrupt and get number of ticks
		NIR.timestamp += (PIT_GetPIVR() >> 20);
		Modbus->Tick();

		if (DoResetTimer) {
			DoResetTimer--;
			if (!DoResetTimer) {
				RESET;
			}
		}

		if (++div10 == 10) {
			div10 = 0;
			if (TabSysCtrl[0])  //reset
			{
				TabSysCtrl[0] = 0;
				NIR.RestartKind = START_NORMAL;
				Reset(200);
			}
			if (TabSysCtrl[1])  // w³aczenie Monitora (blokada programu u¿ytkownika)
			{
				TabSysCtrl[1] = 0;
				NIR.RestartKind = START_MONITOR;
				Reset(500);
			}
			if (TabSysCtrl[2])  //reset uk³adów zewnêtrznych
			{
				AT91C_BASE_RSTC->RSTC_RCR = (0xA5 << 24) | AT91C_RSTC_EXTRST;
				TabSysCtrl[0] = 0;
			}

			if (TabSysCtrl[3])  // programowanie pamiêci FLASH
			{
				ExecFlashCommand(TabSysCtrl[3]);
				TabSysCtrl[3] = 0;
			}
		}
		if (User_Timer_Proc != NULL) {
			User_Timer_Proc();
		}
	}
}

static void SYS_Irq(void) {

	ISR_Pit();
	Modbus->ISR();
	if (User_Sys_Proc != NULL) {
		User_Sys_Proc();
	}
}

//-----------------------------------------------------------------------------
// inicjalizacja przerwnia czasowego
//-----------------------------------------------------------------------------
#define PIT_PERIOD          1000
static void ConfigurePit(void) {
	// Initialize the PIT to the desired frequency
	PIT_Init(PIT_PERIOD, BOARD_MCK / 1000000);
	AIC_DisableIT(AT91C_ID_SYS);
	//AIC_ConfigureIT(AT91C_ID_SYS, AT91C_AIC_PRIOR_LOWEST, SYS_Irq);
	AIC_ConfigureIT(AT91C_ID_SYS, 3, SYS_Irq);
	AIC_EnableIT(AT91C_ID_SYS);
	PIT_EnableIT();
	PIT_Enable();
}

extern "C" void PinUp(byte pinNr) {
	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6 || NIR.HdwVer == HDW9)
		PIO_Set(&pins5Uart0IO[pinNr]);
	else
		PIO_Set(&pins2Uart0IO[pinNr]);
}
extern "C" void PinDn(byte pinNr) {
	if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6 || NIR.HdwVer == HDW9)
		PIO_Clear(&pins5Uart0IO[pinNr]);
	else
		PIO_Clear(&pins2Uart0IO[pinNr]);
}

int SysTickFlag;

extern "C" void InitResetHdw(void) {
	AT91C_BASE_RSTC->RSTC_RMR = (0xA5 << 24) | AT91C_RSTC_URSTEN | (5 << 8);
}

extern dword _snoinit;
extern dword _enoinit;

static void InitVar(void) {
	int i, ss;
	int start_adr, stop_adr;

	// sekcja NoInit
	ss = AT91C_BASE_RSTC->RSTC_RSR & 0x0700;
	NIR.HotStart = (ss != AT91C_RSTC_RSTTYP_POWERUP);
	if (!NIR.HotStart) {
		start_adr = (dword) &(_snoinit);
		stop_adr = (dword) &(_enoinit);
		for (i = start_adr; i < stop_adr; i++) {
			*(byte*) i = 0;
		}
	}
	NIR.ResetSrc = ss;
	NIR.timestamp = 0;
	NIR.StartCnt++;

	// pozosta³e zmienne
	NIR.UserProgExist = false;
	for (i = 0; i < (int) sizeof(TabSysCtrl); i++)
		TabSysCtrl[i] = 0;

}

void SetLed(byte LedNr, byte State) {
	const Pin *pin;

	if (LedNr < 4) {
		if (NIR.HdwVer == HDW5 || NIR.HdwVer == HDW6 || NIR.HdwVer == HDW9)
			pin = &pins5Leds[LedNr];
		else
			pin = &pins2Leds[LedNr];

		switch (State) {
		case 0:
			PIO_Set(pin);
			break;
		case 1:
		default:
			PIO_Clear(pin);
			break;
		case 2:
			PIO_Cpl(pin);
			break;
		}
	}
}

void wait(dword dt) {
	dword TT;

	TT = gettickcount();
	while (gettickcount() - TT < dt)
		;
}

const char ProgSign[16] = {
	PROG_SIGN
};

static bool CheckProgSign(char *wz) {
	dword i;

	for (i = 0; i < sizeof(ProgSign); i++) {
		if (wz[i] != ProgSign[i])
			return (0);
	}
	return (1);
}

static bool CheckProgCRC(void) {
	byte a;
	word crc;
	int i, Len;
	byte *p, *p1;

	p = (byte*) PROG_HEADER;
	p1 = (byte*) (&PROG_HEADER->CRC);
	Len = PROG_HEADER->Size;
	crc = 0xffff;
	for (i = 0; i < Len; i++) {
		a = *p;
		if (p == p1 || p == &p1[1]) {
			a = 0;
		}
		crc = TCrc::Proceed(crc, a);
		p++;
	}
	return (crc == PROG_HEADER->CRC);
}

static void InitCPPclass() {
	static int initialized;
	if (!initialized) {
		typedef void (*pfunc)();
		extern pfunc __ctors[];
		extern pfunc __ctors_end[];
		pfunc *p;

		initialized = 1;
		for (p = __ctors_end; p > __ctors;) {
			(*--p)();
		}
	}
}

extern "C" void InitHardware() {
	PIO_Configure(pinsDbgu, PIO_LISTSIZE(pinsDbgu));
	PIO_Configure(PrgBlkPin, PIO_LISTSIZE(PrgBlkPin));
}

byte MyID;

THdCan *HdCan;
TCanMemHost *CanMemHost;

TCanMessage *StdCanMsg;
TCanMessage *IrqCanMsg;

TUSBDriver *USBDriver;
TSysDataStream  *SysDataStream;

TUSBTxtPort *USBTxtPort;
TIIcBus *IIcBus;

extern const USBDDriverDescriptors cdcdSerialDriverDescriptors;

extern THeapInfo heap;

void tick(void);

void getHdwVer() {
	IIcBus->Init();
	if (IIcBus->IicCheck(LM75_HDW2_ADR) == stOK) {
		NIR.HdwVer = HDW2;
		NIR.HdwVerOk = true;
	} else if (IIcBus->IicCheck(LM75_HDW5_ADR) == stOK) {
		NIR.HdwVer = HDW5;
		NIR.HdwVerOk = true;
	} else if (IIcBus->IicCheck(LM75_HDW6_ADR) == stOK) {
		NIR.HdwVer = HDW6;
		NIR.HdwVerOk = true;
	} else if (IIcBus->IicCheck(LM75_HDW9_ADR) == stOK) {
		NIR.HdwVer = HDW9;
		NIR.HdwVerOk = true;
	} else {
		NIR.HdwVer = HDW2;
		NIR.HdwVerOk = false;
	}
}

#define SERVICE_TERM_SIZE 512

int main(void) {
	dword TT;
	bool UserExist;
	bool MainProgOk;
	int RecBoxCnt;
	int i;

	InitCPPclass();
	InitResetHdw();
	InitVar();

	IIcBus = new TIIcBus(AT91C_BASE_TWI);

	for (i = 0; i < 10; i++) {
		getHdwVer();
		if (NIR.HdwVerOk)
			break;
	}

	InitHAL();

	PIO_InitializeInterrupts(0);
	Modbus = new TModbus();

	ConfigurePit();

	InitSysCfgData();
	MyID = SysCfg.R.CanID;

	Modbus->Init(AT91C_US_PAR_NONE, 115200, BOARD_MCK);

	// sprawdzenie czy uruchamiaæ czêœæ MAIN
	NIR.UserProgExist = false;
	UserExist = false;
	MainProgOk = false;
	NIR.CallPhase = 0;
	if (CheckProgSign(PROG_HEADER->Sign)) {
		NIR.CallPhase = 1;
		if (CheckProgCRC()) {
			NIR.CallPhase = 2;
			MainProgOk = true;
			if (NIR.RestartKind != START_MONITOR) {
				NIR.CallPhase = 3;
				if (PIO_Get(&PrgBlkPin[0]) != 0)               // sprawdzenie czy za³o¿ona zwora
						{
					NIR.CallPhase = 5;
					UserExist = true;
				}
			}
		}
	}
	NIR.RestartKind = START_NORMAL;
	// jeœli UserExist=false to oszczêdzamy pamiêæ
	// bo jest potrzebna na du¿y bufor do update oprogramowania

	HdCan = new THdCan();
	HdCan->Init(250);  //250- prêdkoœæ
	//HdCan.SetBoxMode(0,false,2);
	CanMemHost = new TCanMemHost(MyID, HdCan);
	IrqCanMsg = new TCanMessage(MyID, CAN_SRV_IRQ, HdCan, 40, 40);  // RecBoxCnt=40, SndBoxCnt=40

	if (UserExist) {
		RecBoxCnt = 100;
	} else {
		RecBoxCnt = 40;
		term_registerbuf((char*) malloc_nm(SERVICE_TERM_SIZE,"TermBuf"), SERVICE_TERM_SIZE);
	}

	StdCanMsg = new TCanMessage(MyID, CAN_SRV_STD, HdCan, RecBoxCnt, 40);  //
	StdCanMsg->AddBrodcastRec();

	USBDriver = new TUSBDriver();
	USBTxtPort = new TUSBTxtPort(USBDriver);
	USBDriver->Init(&cdcdSerialDriverDescriptors);
	SysDataStream = new TSysDataStream(USBTxtPort);
	SysDataStream->SetMemInterface(CanMemHost);


	// od teraz nie wolno pobieraæ pamiêci
	VecTable.ProgBufAddr = (dword*) heap.end;
	VecTable.ProgBufSize = (heap.ptr - heap.end) & 0xff00;
	malloc_nm(10,"_____E_____");

	if (UserExist) {

		NIR.UserProgExist = true;
		NIR.CallPhase = 6;
		JUMP_TO(PROG_HEADER->VecProgStart);
		NIR.CallPhase = 7;
		NIR.UserProgExist = false;
	}

	TT = gettickcount();
	LED1_ON;
	printf("Loop - Boot mode\r\n");

	while (1) {
		if (gettickcount() - TT > 250) {
			TT = gettickcount();
			LED2_CPL;
		}
		tick();
	}
}

//-----------------------------------------------------------------------------
// SystemCallBeck
//-----------------------------------------------------------------------------

void tick() {
	WDT_RESTART;
	SysTickFlag = 0x200;
	USBDriver->tick();
	SysTickFlag = 0x201;
	SysDataStream->tick();
	USBTxtPort->tick();
	SysTickFlag = 0x202;
	CanMemHost->Tick();
	SysTickFlag = 0x206;
}

void registertimerhandler(handler_func fun) {
	User_Timer_Proc = fun;
}

void registersyshandler(handler_func fun) {
	User_Sys_Proc = fun;
}

void setdebuglevel(int module, int level) {
	switch (module) {
	case mdALL:
		break;
	case mdUSB:
		break;
	};
}

extern "C" const THeapInfo *get_heap_info();
extern "C" void sys_setheapend(dword h_end);

word buildcrc(const byte *p, int cnt) {
	return (TCrc::Bild(p, cnt));
}

void *sys_malloc(word size) {
	return (malloc_nm(size, "SysMalloc"));
}

const TSysCallFuncTab SysCallFuncTab = {
	sizeof(TSysCallFuncTab) / sizeof(int),
	2,
	&tick,
	&Reset,
	&setmodbusproc,
	&setdebuglevel,
	&registrpiohandler,
	&registertimerhandler,
	&registersyshandler,
	&buildcrc,
	&ExtProgFlash,
	&sys_malloc,
	&sys_setheapend,
	&term_getkey,
	&term_wrtbuf,
	&term_registerbuf,
	&malloc_nm,
	&get_heap_info, };

//-----------------------------------------------------------------------------
// CanCallBeck
//-----------------------------------------------------------------------------

void SendIrqdMessage(TCanUsrMsg *Msg) {
	IrqCanMsg->Send(Msg);
}

bool PopIrqMessage(TCanUsrMsg *Msg) {
	return (IrqCanMsg->PopMsg(Msg));
}

void RegIrqMessageSignalFlag(bool *Flag) {
	IrqCanMsg->SetUserFlag(Flag);
}

void RegStdMessageSignalFlag(bool *Flag) {
	StdCanMsg->SetUserFlag(Flag);
}

void SendStdMessage(TCanUsrMsg *Msg) {
	StdCanMsg->Send(Msg);
}

bool PopStdMessage(TCanUsrMsg *Msg) {
	return (StdCanMsg->PopMsg(Msg));
}

const TCanCallFuncTab CanCallFuncTab = {
	sizeof(TSysCallFuncTab) / sizeof(int),
	1,
	&SendIrqdMessage,
	&PopIrqMessage,
	&RegIrqMessageSignalFlag,

	&SendStdMessage,
	&PopStdMessage,
	&RegStdMessageSignalFlag, };

//-----------------------------------------------------------------------------
// UsbCallBeck
//-----------------------------------------------------------------------------
bool UsbRdyToWrite() {
	return (USBTxtPort->RdyToWrite());
}

bool UsbIsConnected() {
	return (USBTxtPort->Connected());
}

void SetUsbHdConnectState(bool Connect) {
	USBDriver->SetHdConnectState(Connect);
}

const TUsbCallFuncTab UsbCallFuncTab = {
	sizeof(TUsbCallFuncTab) / sizeof(int),
	USB_INTERF_DEF_VER,                 // wersja 2 wprowadza  SetHdConnectState
	&UsbIsConnected,
	&UsbRdyToWrite,
	&SetUsbHdConnectState  // dodane w wersji 2 interfacu
};

//-----------------------------------------------------------------------------
// DataStrmCallBeck
//-----------------------------------------------------------------------------
bool DSIsPlaceForSend(int len){
	return SysDataStream->isPlaceForSend(len);
}


int DSWriteBuf(const FrameInfo *frInfo) {
	return SysDataStream->WriteToOutBuf(frInfo);
}

void DSRegFrameFunc(TOtherFrameVec aOtherFrameVec) {
	SysDataStream->SetOtherFrameVec(aOtherFrameVec);
}

void DSRegEthInterface(const TEthInterface *aEthInterface) {
	SysDataStream->SetEthInterface(aEthInterface);
}

bool DSPutFromEthMessage(const FrameInfo *frameInfo){
	return SysDataStream->execEthFrame(frameInfo);
}

void DSSetHdConnect(bool Connect){
	SysDataStream->SetHdConnect(Connect);
}

CmmChannel  DSGetCmmchannel(){
	return SysDataStream->getChannel();
}

const TDataStrmCallFuncTab DataStrmCallFuncTab= {
	sizeof(TDataStrmCallFuncTab),
	1,
	&DSGetCmmchannel,
	&DSRegFrameFunc,
	&DSRegEthInterface,
	&DSIsPlaceForSend,
	&DSWriteBuf,
	&DSPutFromEthMessage,
	&DSSetHdConnect,
};

