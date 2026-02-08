#include "stdio.h"
#include "string.h"

#include "DP83848.h"
#include "DP83848_define.h"
#include <pio.h>
#include <emac.h>
#include <trace.h>
#include <ErrorsDef.h>
#include "main.h"

extern const Pin *pinPHY;

#ifdef NOTRACE
#undef NOTRACE
#endif

TPHY *PhyVector;

bool PhyISR(int Phase, const Pin *, void *Arg) {
	PhyVector->IrqHandler();
	return (true);
}

TPHY::TPHY() {
	SET_OWN_NAME("TPHY");
	PhyVector = this;
}

const int TabRegAdr[] = {
	0,
	1,
	2,
	3,
	4,
	5,
	6,
	7,
	16,
	17,
	18,
	20,
	21,
	22,
	23,
	24,
	25,
	26,
	27,
	29 };

const char *TabRegName[] = {
	"BMCR",
	"BMSR",
	"PHYID1",
	"PHYID2",
	"ANAR",
	"ANLPAR", //5
	"ANER",   //6
	"ANNPTR", //7
	"PHYSTS", //16
	"MICR",   //17
	"MISR",   //18
	"FCSCR",  //20
	"RECR",   //21
	"PCSR",   //22
	"RBR",    //23
	"LEDCR",  //24
	"PHYCR",  //25
	"10BTSCR",  //26
	"CDCTRL1",  //27
	"EDCR", }; //29

dword PhyMemTab[sizeof(TabRegAdr)];

void TPHY::DumpRegisters() {
	dword value;
	dword i;

	FEmac->EnableMdio();
	printf("PHY (%d) Registers:\n\r", FEmac->getPhyAddress());
	for (i = 0; i < sizeof(TabRegAdr) / sizeof(int); i++) {
		FEmac->ReadPhy(TabRegAdr[i], &value);
		printf("%2u. %8s :0x%04X", TabRegAdr[i], TabRegName[i], value);
		if (value != PhyMemTab[i])
			printf("-0x%04X", PhyMemTab[i]);
		PhyMemTab[i] = value;
		printf("\n\r");
	}
	FEmac->DisableMdio();
}

byte TPHY::FindValidPhy() {
	dword value;
	byte rc;
	byte phadr;
	byte cnt;

	FEmac->EnableMdio();

	phadr = 0x00;
	rc = 0xFF;
	for (cnt = 0; cnt < 32; cnt++) {
		if (FEmac->ReadPhy(phadr, PHY_PHYID1, &value)) {
			if (value == PHY_OUI_MSB) {
				rc = phadr;
				break;
			}
		} else {
			printf("Phy PROBLEM\n\r");
			break;
		}
		phadr = (phadr + 1) & 0x1F;
	}
	FEmac->DisableMdio();
	if (rc != 0xFF) {
		printf("** Valid PHY Found: Adr=%d\n\r", rc);
	}
	return (rc);
}

void TPHY::HwSetResetPhy(bool state) {
	PIO_Out(&pinPHY[PHY_RST_PIN], state);
}

void TPHY::HwResetPhy() {
	FConnected = false;
	FAutoNegotiateStarted = false;

	HwSetResetPhy(false);
	wait(2);
	HwSetResetPhy(true);
	wait(200);

}

bool TPHY::ResetPhy() {
	dword bmcr;
	int timeout;
	bool ret;

	FEmac->EnableMdio();
	FEmac->WritePhy(PHY_BMCR, PHY_RESET);
	timeout = 10;
	ret = false;
	while (timeout) {
		FEmac->ReadPhy(PHY_BMCR, &bmcr);
		if ((bmcr & PHY_RESET) == 0) {
			ret = true;
			break;
		}
		timeout--;
	};
	FEmac->DisableMdio();
	return (ret);
}

bool GRmiiMode;

int TPHY::Init(TEmac *aEmac, dword mck, bool aRmiiMode) {
	byte rc;
	byte phy;
//  dword Val;

//  PIO_Configure(PhyPins, PIO_LISTSIZE(PhyPins));
	Start2Sign = 0x5001;

	FEmac = aEmac;
	GRmiiMode = FRmiiMode = aRmiiMode;
	FIrqCnt = 0;

	FAutoNegReTryTimer = gettickcount() - NEGOTIATION_RETRY_TIME;
	FAutoNegotiateStarted = false;
	FConnected = false;

	Start2Sign = 0x5002;
	HwResetPhy();
	Start2Sign = 0x5003;

	rc = FEmac->SetMdcClock(mck);
	if (!rc) {
		printf("E: No Valid MDC clock\n\r");
		return (stPhyNoValidMCK);
	}
	Start2Sign = 0x5004;

	phy = FindValidPhy();
	Start2Sign = 0x5005;
	if (phy == 0xFF) {
		printf("E: PHY Access fail\n\r");
		return (stPhyNoFound);
	}
	FEmac->SetPhyAddr(phy);

	if (!ResetPhy()) {
		printf("E: PHY Reset Error\n\r");
	}

	FEmac->EnableMdio();

	if (FRmiiMode) {
		FEmac->WritePhy(PHY_RBR, PHY_RMII_MODE);  // tryb RMII
	} else {
		FEmac->WritePhy(PHY_RBR, 0);  // tryb MII
	}

	FEmac->WritePhy(PHY_PHYCR, /*PHY_MDIX_EN |*/(0x01 << 5));  // MODE1 dla LED, ustawienie adresu na 0
	FEmac->SetPhyAddr(0);

	// w³¹czenie przerwañ
	FEmac->WritePhy(PHY_MISR, PHY_LINK_ENAB);
	FEmac->WritePhy(PHY_MICR, PHY_INTEN | PHY_INT_OE);
	FEmac->DisableMdio();

	FManualStart = true;

	PIO_ConfigureIt(&pinPHY[PHY_IRQ_PIN], PhyISR, phAFTER, 0); // przerwanie na obu zboczach
	PIO_EnableIt(&pinPHY[PHY_IRQ_PIN]);

	return (stOK);
}

bool TPHY::GetLinkSpeed(bool applySetting) {
	dword stat1, stat2;
	bool rc;

	FEmac->EnableMdio();

	rc = false;
	if (!FEmac->ReadPhy(PHY_BMSR, &stat1))
		goto GetLinkSpeedExit;

	if ((stat1 & PHY_LINK_STATUS) == 0) {
		trace_LOG(trace_DEBUG, "Pb: LinkStat: 0x%x\n\r", stat1);
		goto GetLinkSpeedExit;
	}

	if (applySetting) {
		// Re-configure Link speed

		if (!FEmac->ReadPhy(PHY_ANLPAR, &stat2)) {
			trace_LOG(trace_DEBUG, "Pb: rc: 0x%x\n\r", rc);
			goto GetLinkSpeedExit;
		}
		if ((stat1 & PHY_100BASE_TX_FD) && (stat2 & PHY_TX_FDX)) {
			// set Emac for 100BaseTX and Full Duplex
			FEmac->SetLinkSpeed(1, 1);
		} else if ((stat1 & PHY_10BASE_T_FD) && (stat2 & PHY_10_FDX)) {
			// set MII for 10BaseT and Full Duplex
			FEmac->SetLinkSpeed(0, 1);
		} else if ((stat1 & PHY_100BASE_T4_HD) && (stat2 & PHY_TX_HDX)) {
			// set MII for 100BaseTX and Half Duplex
			FEmac->SetLinkSpeed(1, 0);
		} else if ((stat1 & PHY_10BASE_T_HD) && (stat2 & PHY_10_HDX)) {
			// set MII for 10BaseT and Half Duplex
			FEmac->SetLinkSpeed(0, 0);
		}
	}
	rc = true;
	GetLinkSpeedExit: FEmac->DisableMdio();
	return (rc);
}

void TPHY::StartAutoNegotiate() {
	dword value;
	dword Id2Val;
	byte rc;

	printf("StartAutoNegotiate\n\r");

	FEmac->EnableMdio();

	rc = false;
	if (!FEmac->ReadPhy(PHY_PHYID1, &value)) {
		printf("Pb FEmac->ReadPhy Id1\n\r");
		goto AutoNegotiateExit;
	}

	if (!FEmac->ReadPhy(PHY_PHYID2, &Id2Val)) {
		trace_LOG(trace_DEBUG, "Pb FEmac->ReadPhy Id2\n\r");
		goto AutoNegotiateExit;
	}

	if ((value != PHY_OUI_MSB) || ((Id2Val & PHY_LSB_MASK) != PHY_OUI_LSB)) {
		printf("Phy:Problem OUI value\n\r");
	}
	printf("PhyVer:%u.%u\n\r", (Id2Val >> 4) & 0x3f, Id2Val & 0x0f);

	// odczyt rejestru statusu - kasowanie flag
	if (!FEmac->ReadPhy(PHY_BMSR, &value))
		goto AutoNegotiateExit;

	// Setup control register
	if (!FEmac->ReadPhy(PHY_BMCR, &value))
		goto AutoNegotiateExit;
	value &= ~PHY_AUTONEG;   // Remove autonegotiation enable
	value &= ~(PHY_LOOPBACK | PHY_POWER_DOWN);
	value |= PHY_ISOLATE;   // Electrically isolate PHY
	if (!FEmac->WritePhy(PHY_BMCR, value))
		goto AutoNegotiateExit;

	// Set the Auto_negotiation Advertisement Register
	// MII advertising for Next page
	// 100BaseTxFD and HD, 10BaseTFD and HD, IEEE 802.3
	//FphyAnar = PHY_NP | PHY_TX_FDX | PHY_TX_HDX | PHY_10_FDX | PHY_10_HDX | PHY_AN_IEEE_802_3;
	FphyAnar = PHY_TX_FDX | PHY_TX_HDX | PHY_10_FDX | PHY_10_HDX | PHY_AN_IEEE_802_3;
	if (!FEmac->WritePhy(PHY_ANAR, FphyAnar))
		goto AutoNegotiateExit;

	// Read & modify control register
	if (!FEmac->ReadPhy(PHY_BMCR, &value))
		goto AutoNegotiateExit;
	value |= PHY_SPEED_SELECT | PHY_AUTONEG | PHY_DUPLEX_MODE;
	if (!FEmac->WritePhy(PHY_BMCR, value))
		goto AutoNegotiateExit;
	// Restart Auto_negotiation
	value |= PHY_RESTART_AUTONEG;
	value &= ~PHY_ISOLATE;
	if (!FEmac->WritePhy(PHY_BMCR, value))
		goto AutoNegotiateExit;

	rc = true;
	AutoNegotiateExit: FEmac->DisableMdio();
	if (!rc)
		printf("Phy:StartAutoNegotiate_Error\n\r");
}

bool TPHY::CheckAutoNegotiate() {
	dword value;
	dword phyAnalpar;
	bool rc;

	rc = false;
	FEmac->EnableMdio();
	if (FEmac->ReadPhy(PHY_BMSR, &value)) {
		if (value & PHY_AUTONEG_COMP) {
			printf("AutoNegotiate complete\n\r");
			if (FEmac->ReadPhy(PHY_ANLPAR, &phyAnalpar)) { // Get the AutoNeg Link partner base page
				//printf("AN: phyAnalpar: 0x%04X FphyAnar: 0x%04X \n\r", phyAnalpar,FphyAnar);
				if ((phyAnalpar & PHY_RF) == 0) {
					if ((FphyAnar & phyAnalpar) & PHY_TX_FDX) {
						printf("AN: 100BaseTX and Full Duplex\n\r");
						FEmac->SetLinkSpeed(1, 1); // set MII for 100BaseTX and Full Duplex
					} else if ((FphyAnar & phyAnalpar) & PHY_10_FDX) {
						printf("AN: 10BaseT and Full Duplex\n\r");
						FEmac->SetLinkSpeed(0, 1); // set MII for 10BaseT and Full Duplex
					} else if ((FphyAnar & phyAnalpar) & PHY_TX_HDX) {
						printf("AN: 100BaseTX and half Duplex\n\r");
						FEmac->SetLinkSpeed(1, 0); // set MII for 100BaseTX and half Duplex
					} else if ((FphyAnar & phyAnalpar) & PHY_10_HDX) {
						printf("AN: 10BaseT and half Duplex\n\r");
						FEmac->SetLinkSpeed(0, 0); // set MII for 10BaseT and half Duplex
					}
					if (FRmiiMode)
						FEmac->EnableRMII();
					else
						FEmac->EnableMII();
				} else {
					printf("AN: Remote Fault, RemoteAck=%u\n\r", ((phyAnalpar & PHY_ACK) != 0));
				}
				rc = true;
			}
		}
	} else
		printf("PhyError\r\n");
	FEmac->DisableMdio();
	return (rc);
}

bool TPHY::GetIrqStatus(word *dt) {
	bool q;
	dword value;

	FEmac->EnableMdio();
	q = FEmac->ReadPhy(PHY_MISR, &value);
	if (!q)
		goto ExitP;
	dt[0] = (word) value;

	q = FEmac->ReadPhy(PHY_BMSR, &value);
	if (!q)
		goto ExitP;
	dt[1] = (word) value;

	q = FEmac->ReadPhy(PHY_PHYSTS, &value);
	if (!q)
		goto ExitP;
	dt[2] = (word) value;

	ExitP: //
	FEmac->DisableMdio();
	return q;
}

void TPHY::IrqHandler() {
	if (PIO_GetInput(&pinPHY[PHY_IRQ_PIN]) == 0) {
		FIrqCnt++;
	}
}

int irRdCnt;
void TPHY::tick() {
	if (PIO_GetInput(&pinPHY[PHY_IRQ_PIN]) == 0) {
		word dt[3];
		printf("PHYIrq ");
		if (GetIrqStatus(dt)) {
			printf("MISR=0x%04X BMSR=0x%04X PHYSTS=0x%04X ", dt[0], dt[1], dt[2]);
			if ((dt[2] & PHY_LINK_ST) == 0) {
				// linkStatus=0
				FConnected = false;
			}
		}
		irRdCnt++;
		printf("\r\n");
	}

	if (!FConnected) {
		if (!FAutoNegotiateStarted) {
			bool q = (gettickcount() - FAutoNegReTryTimer > NEGOTIATION_RETRY_TIME);
			if (FManualStart) {
				FManualStart = false;
				q = true;
			}
			if (q) {
				StartAutoNegotiate();
				FAutoNegCheckTimer = gettickcount();
				FAutoNegotiateStarted = true;
				FLastCheckedTick = 0;
			}
		} else {
			if (gettickcount() != FLastCheckedTick) {
				FLastCheckedTick = gettickcount();
				if (CheckAutoNegotiate()) {
					GetLinkSpeed(1);
					FConnected = true;
					FAutoNegotiateStarted = false;
				}
				if (gettickcount() - FAutoNegCheckTimer > NEGOTIATION_CHECK_TIME) {
					FAutoNegotiateStarted = false;
					FAutoNegReTryTimer = gettickcount();
					FManualStart = false;
				}
			}

		}
	}
}

void TPHY::TestIrq() {
	FEmac->EnableMdio();
	FEmac->WritePhy(PHY_MICR, PHY_INTEN | PHY_INT_OE | PHY_TINT);
	wait(10);
	FEmac->WritePhy(PHY_MICR, PHY_INTEN | PHY_INT_OE);
	FEmac->DisableMdio();
}

void TPHY::SetLoopBack(bool loop) {
	dword v;

	FEmac->EnableMdio();
	FEmac->ReadPhy(PHY_BMCR, &v);
	if (loop)
		v |= PHY_LOOPBACK;
	else
		v &= ~PHY_LOOPBACK;
	FEmac->WritePhy(PHY_BMCR, v);
	FEmac->DisableMdio();
}

void TPHY::TestLeds() {
	word v;
	int i;
	FEmac->EnableMdio();
	v = PHY_DRV_SPDLED | PHY_DRV_LINKLED | PHY_DRV_ACTLED;
	for (i = 0; i < 3; i++) {
		FEmac->WritePhy(PHY_LEDCR, v | PHY_LINKLED);
		wait(200);
		FEmac->WritePhy(PHY_LEDCR, v | PHY_ACTLED);
		wait(200);
		FEmac->WritePhy(PHY_LEDCR, v);
		wait(200);
	}
	FEmac->WritePhy(PHY_LEDCR, 0);
	FEmac->DisableMdio();
}

void TPHY::ShowStatics() {
	printf("=== PHY.Phy ===\n\r");
	printf(" FIrqCnt=%u\r\n", FIrqCnt);
	printf(" Connected=%u\n\r", FConnected);
	printf(" AutoNegotiateStarted=%u\n\r", FAutoNegotiateStarted);
}

