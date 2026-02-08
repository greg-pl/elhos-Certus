#include <string.h>
#include <stdlib.h>

#include <pio.h>
#include <aic.h>

#include <ADS8344.h>
#include <gtypes.h>
#include <noinit.h>
#include <main.h>
#include "Config.h"
#include "AplStdMessages.h"

#define ADS8344_CS            0
#define FRAM_U7_SPCK          1000000

//------------------------------------------------------------------------------
//         Macros
//------------------------------------------------------------------------------

/// Calculates the value of the SCBR field of the Chip Select Register given
/// MCK and SPCK.
#define SPID_CSR_SCBR(mck, spck)    ((((mck) / (spck)) << 8) & AT91C_SPI_SCBR)

/// Calculates the value of the DLYBS field of the Chip Select Register given
/// the delay in ns and MCK.
#define SPID_CSR_DLYBS(mck, delay) \
    ((((((delay) * ((mck) / 1000000)) / 1000) + 1)  << 16) & AT91C_SPI_DLYBS)

/// Calculates the value of the DLYBCT field of the Chip Select Register given
/// the delay in ns and MCK.
#define SPID_CSR_DLYBCT(mck, delay) \
    ((((((delay) / 32 * ((mck) / 1000000)) / 1000) + 1) << 24) & AT91C_SPI_DLYBCT)

#define SPID_CSR_BITS(bits) ((bits - 8) << 4)

/// SPI chip select configuration value.
#define CSR             (AT91C_SPI_NCPHA | \
	                       SPID_CSR_DLYBCT(BOARD_MCK, 0) | \
                         SPID_CSR_DLYBS(BOARD_MCK, 5) | \
                         SPID_CSR_SCBR(BOARD_MCK, FRAM_U7_SPCK) | \
                         SPID_CSR_BITS(8))

static const Pin SPIpins[] = {
		PINS_SPI
};
//--------------------------------------------------------------------
// TADS8344
//--------------------------------------------------------------------

static TADS8344 *ADS8344_Vec;

static void ISR_Spi(void) {
	ADS8344_Vec->Irq();
}

void *AcBufPtr;
bool FStopFlag;
bool StopFlag;

TADS8344::TADS8344() {
	int i;

	ADS8344_Vec = this;
	FRecordNr = 0;
	FHeadPtr = 0;
	FAcBuf = (TRecord*) malloc(AC_BUF_CNT * sizeof(TRecord));
	AcBufPtr = FAcBuf;
	for (i = 0; i < AC_CHANNEL_CNT; i++) {
		FUserDtPtr[i] = 0;
	}
	memset(&errData, 0, sizeof(errData));
}

bool TADS8344::IsBusy() {
	return (PIO_Get(&SPIpins[spiBUSY]));
}

void TADS8344::ShDown(bool Down) {
	if (Down)
		PIO_Clear(&SPIpins[spiSHDN]);
	else
		PIO_Set(&SPIpins[spiSHDN]);
}

void TADS8344::SetCS(bool Activ) {
	if (Activ) {
		PIO_Clear(&SPIpins[spiCLK]);
		PIO_Clear(&SPIpins[spiDIN]);
		PIO_Clear(&SPIpins[spiCS]);
	} else {
		PIO_Set(&SPIpins[spiCS]);
		PIO_Clear(&SPIpins[spiDIN]);
		PIO_Clear(&SPIpins[spiCLK]);
	}
}

const byte TabCd[] = {
	0,
	4,
	1,
	5,
	2,
	6,
	3,
	7 };

word TADS8344::ReadCh(byte ChNr) {
	byte i;
	word m;
	word val;

	val = 0x80 | (TabCd[ChNr & 0x07] << 4) | 0x03 | 0x04;
	m = 0x80;
	for (i = 0; i < 8; i++) {
		PIO_Out(&SPIpins[spiDIN], val & m);
		PIO_Set(&SPIpins[spiCLK]);
		m >>= 1;
		PIO_Clear(&SPIpins[spiCLK]);
	}

	PIO_Set(&SPIpins[spiCLK]);
	PIO_Out(&SPIpins[spiDIN], 0);
	m = 0x8000;
	PIO_Clear(&SPIpins[spiCLK]);
	val = 0;
	for (i = 0; i < 16; i++) {
		PIO_Set(&SPIpins[spiCLK]);
		if (PIO_Get(&SPIpins[spiDOUT]))
			val |= m;
		PIO_Clear(&SPIpins[spiCLK]);
		m >>= 1;
	}

	for (i = 0; i < 7; i++) {
		PIO_Set(&SPIpins[spiCLK]);
		PIO_Clear(&SPIpins[spiCLK]);
	}

	return (val);
}

void TADS8344::ReadAll(word *buf) {
	byte i;

	SetCS(true);
	for (i = 0; i < 8; i++) {
		buf[i] = ReadCh(i);
	}
	SetCS(false);
}

void TADS8344::Init(void) {
	// Enable peryphial clock
	AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_SPI0;

	PIO_Configure(SPIpins, PIO_LISTSIZE(SPIpins));
	ShDown(false);
	/*
	 SetCS(false);
	 */
	// Execute a software reset of the SPI
	AT91C_BASE_SPI0->SPI_CR = AT91C_SPI_SWRST;

	// Configure SPI in Master Mode with No CS selected !!!
	AT91C_BASE_SPI0->SPI_MR = AT91C_SPI_MSTR | AT91C_SPI_MODFDIS | AT91C_SPI_PCS;

	// Disable the PDC transfer
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

	// Enable the SPI
	AT91C_BASE_SPI0->SPI_CR = AT91C_SPI_SPIEN;

	//Set Irq Vector
	AIC_ConfigureIT(AT91C_ID_SPI0, 0, ISR_Spi);  // przerwanie na najni¿szym priorytecie

	//Enable IRQ
	AIC_EnableIT(AT91C_ID_SPI0);

	// Configure the SPI chip select for the serial flash
	AT91C_BASE_SPI0->SPI_CSR[ADS8344_CS] = CSR;
}

int SPI_RDRCnt;

void TADS8344::ReadWriteBuf(byte spiCs, const void *w_data, void *r_data, int len) {
	dword spiMr;

	// Disable transmitter and receiver
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

	// Write to the MR register
	spiMr = AT91C_BASE_SPI0->SPI_MR;
	spiMr |= AT91C_SPI_PCS;
	spiMr &= ~((1 << spiCs) << 16);
	AT91C_BASE_SPI0->SPI_MR = spiMr;

	// Initialize the two SPI PDC buffer
	AT91C_BASE_SPI0->SPI_RPR = (int) r_data;
	AT91C_BASE_SPI0->SPI_RCR = len;
	AT91C_BASE_SPI0->SPI_TPR = (int) w_data;
	AT91C_BASE_SPI0->SPI_TCR = len;

	AT91C_BASE_SPI0->SPI_RNPR = 0;
	AT91C_BASE_SPI0->SPI_RNCR = 0;
	AT91C_BASE_SPI0->SPI_TNPR = 0;
	AT91C_BASE_SPI0->SPI_TNCR = 0;

	// Clear RDRF Flag
	if (AT91C_BASE_SPI0->SPI_SR & 0x0001) {
		SPI_RDRCnt++;
	}

#pragma GCC diagnostic ignored "-Wunused-variable"
	dword a = AT91C_BASE_SPI0->SPI_RDR;
#pragma GCC diagnostic warning "-Wunused-variable"

	// Enable transmitter and receiver
	AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTEN | AT91C_PDC_TXTEN;

	// Enable buffer complete interrupt
	AT91C_BASE_SPI0->SPI_IER = AT91C_SPI_RXBUFF;

	FWorking = true;
	FDone = false;
}

static const byte TabStart[] = {
	0x87,
	0x00,
	0x00,
	0x00,
	0xC7,
	0x00,
	0x00,
	0x00,
	0x97,
	0x00,
	0x00,
	0x00,
	0xD7,
	0x00,
	0x00,
	0x00,
	0xA7,
	0x00,
	0x00,
	0x00,
	0xE7,
	0x00,
	0x00,
	0x00,
	0xB7,
	0x00,
	0x00,
	0x00,
	0xF7,
	0x00,
	0x00,
	0x00,
	0x87,
	0x00,
	0x00,
	0x00,
	0xC7,
	0x00,
	0x00,
	0x00,
	0x97,
	0x00,
	0x00,
	0x00,
	0xD7,
	0x00,
	0x00,
	0x00,
	0xA7,
	0x00,
	0x00,
	0x00,
	0xE7,
	0x00,
	0x00,
	0x00,
	0xB7,
	0x00,
	0x00,
	0x00,
	0xF7,
	0x00,
	0x00,
	0x00,
	0x00 };

bool TADS8344::ReadAnalogs() {
	ReadWriteBuf(ADS8344_CS, TabStart, DtBuffer, 32 * 2 + 1);
	return (true);
}

int AdcIrqCnt;
int AdcIrqCnt2;

word buf[16];
void TADS8344::Irq() {
	dword spiSr;
	byte i;
	dword a;
	word *DstPtr;

	AdcIrqCnt++;
	// Read the status register
	spiSr = AT91C_BASE_SPI0->SPI_SR;
	if (spiSr & AT91C_SPI_RXBUFF) {
		AdcIrqCnt2++;

		// Disable transmitter and receiver
		AT91C_BASE_SPI0->SPI_PTCR = AT91C_PDC_RXTDIS | AT91C_PDC_TXTDIS;

		// Disable buffer complete interrupt
		AT91C_BASE_SPI0->SPI_IDR = AT91C_SPI_RXBUFF;

		DstPtr = &FAcBuf[FRecordNr][0];
		FHeadPtr = FRecordNr;
		if (++FRecordNr == AC_BUF_CNT) {
			FRecordNr = 0;
			FStopFlag = StopFlag;
		}

		for (i = 0; i < 16; i++) {
			a = DtBuffer[4 * i + 1] << 16;
			a |= DtBuffer[4 * i + 2] << 8;
			a |= DtBuffer[4 * i + 3];
			a >>= 7;
			a &= 0xffff;
			buf[i] = a;
		}
		byte k;
		for (i = 0; i < 8; i++) {
			a = (buf[i] + buf[i + 8]) / 2;  // usrednianie dwóch próbek
			if (!FStopFlag) {
				DstPtr[i] = a;

				// sprawdzenie czy nie by³o wartoci zero dla kana³u testera amortyzatorów
				for (k = 0; k < 2; k++) {
					if (DevCfg.R.M[k].DamperDevCfg.Enabled) {
						if (i == DevCfg.R.M[k].DamperDevCfg.AnInutNr) {
							if (a == 0) {
								errData[k].Fl = true;
								errData[k].tick = gettickcount();
							}
						}
					}
				}
			}
		}

		// sprawdzenie czy nie by³o Utraty danych
		for (k = 0; k < 2; k++) {
			if (DevCfg.R.M[k].DamperDevCfg.Enabled) {
				byte kNr = DevCfg.R.M[k].DamperDevCfg.AnInutNr;

				if (FUserDtPtr[kNr] == FHeadPtr) {
					errData[k + 2].Fl = true;
					errData[k + 2].tick = gettickcount();
				}
			}
		}

		FWorking = false;
		FDone = true;
	}
}

void TADS8344::ResetUserPtr(byte ChNr) {
	FUserDtPtr[ChNr] = FHeadPtr;
}

bool TADS8344::PopMeasure(byte ChNr, word *dt) {
	int Tail;

	Tail = FUserDtPtr[ChNr];
	if (Tail != FHeadPtr) {
		*dt = GetMesure(ChNr, Tail);
		if (++Tail == AC_BUF_CNT) {
			Tail = 0;
		}
		FUserDtPtr[ChNr] = Tail;
		return (true);
	}
	return (false);
}

word TADS8344::PopMeasure(byte ChNr) {
	word dt;

	PopMeasure(ChNr, &dt);
	return (dt);
}

int TADS8344::GetBufDataCnt(byte ChNr) {
	int r;

	r = FHeadPtr - FUserDtPtr[ChNr];
	if (r < 0)
		r += AC_BUF_CNT;
	return (r);
}

#define AVR_CNT  32

int TADS8344::GetAvrAnalogSum(byte ChNr) {
	int ptr;
	int i;
	int s;

	ptr = FRecordNr - (AVR_CNT + 1);
	if (ptr < 0)
		ptr += AC_BUF_CNT;

	s = 0;
	for (i = 0; i < AVR_CNT; i++) {
		s += FAcBuf[ptr][ChNr];
		if (++ptr == AC_BUF_CNT)
			ptr = 0;
	}
	return (s);
}

float TADS8344::GetAvrAnalogVal(byte ChNr) {
	return (GetAvrAnalogSum(ChNr) / AVR_CNT);
}

short TADS8344::GetAvrAnalogInt(byte ChNr) {
	return (GetAvrAnalogSum(ChNr) / AVR_CNT);
}

void TADS8344::tick() {
	int i;

	for (i = 0; i < ERR_REC_CNT; i++) {
		if (errData[i].Fl) {
			errData[i].Fl = false;
			if (errData[i].tickOverCnt != 0) {
				if (gettickcount() - errData[i].tickOverCnt > 10000) {
					errData[i].tickOverCnt = 0;
					errData[i].cnt = 0;
				}
			}
			if (errData[i].tickOverCnt == 0) {
				SendErrNotifyMsg(ntfAmorMax, 100 + i, errData[i].tick);
				if (++errData[i].cnt >= 10) {
					errData[i].tickOverCnt = gettickcount();
				}
			}
		}
	}
}

//-----------------------------------------------------------------------------
//  THdTimer
//-----------------------------------------------------------------------------
THdTimer *HdTimer0;
void HdTimer0Irq() {
	HdTimer0->TimerIrq();
}

THdTimer *HdTimer1;
void HdTimer1Irq() {
	HdTimer1->TimerIrq();
}

THdTimer *HdTimer2;
void HdTimer2Irq() {
	HdTimer2->TimerIrq();
}

THdTimer::THdTimer(int TrigTimerNr) {
	FTrigTimerNr = TrigTimerNr;
	switch (FTrigTimerNr) {
	default:
	case 0:
		HdTimer0 = this;
		break;
	case 1:
		HdTimer1 = this;
		break;
	case 2:
		HdTimer2 = this;
		break;
	}
}

THdTimer::~THdTimer() {

}

void THdTimer::OnTimer() {

}

void THdTimer::TimerIrq() {
	int w;

	w = FTC->TC_SR;
	if (w & AT91C_TC_MTIOA) {
		OnTimer();
	}
}

void THdTimer::Init(int Freq) {
	FUN_HANDL vec;

	// inicjalizacja Timera
	switch (FTrigTimerNr) {
	default:
	case 0:
		FTC = AT91C_BASE_TC0;
		TmID = AT91C_ID_TC0;
		vec = &HdTimer0Irq;
		break;
	case 1:
		FTC = AT91C_BASE_TC1;
		TmID = AT91C_ID_TC1;
		vec = &HdTimer1Irq;
		break;
	case 2:
		FTC = AT91C_BASE_TC2;
		TmID = AT91C_ID_TC2;
		vec = &HdTimer2Irq;
		break;
	}

	AT91C_BASE_PMC->PMC_PCER = (1 << TmID);   // Power ON

	FTC->TC_CMR = AT91C_TC_CLKS_TIMER_DIV1_CLOCK | AT91C_TC_BURST_NONE | AT91C_TC_WAVESEL_UP_AUTO | AT91C_TC_WAVE | AT91C_TC_ACPC_TOGGLE;
	Freq *= 2;  // wyjœcie timera jest u¿ywane jako TOGGLE
	FTC->TC_RC = BOARD_MCK / (2 * Freq);
	FTC->TC_IER = AT91C_TC_CPCS;   // za³¹czenie przerwañ, compare na RegC
	Start();
	SoftTrig();

	// konfiguracja przerwania
	AIC_ConfigureIT(TmID, 6, vec);           // 6 - Poziom przerwan
}

//w³¹czenie timera
void THdTimer::Start() {
	FTC->TC_CCR = AT91C_TC_CLKEN;  // enable
}

//wy³¹czenie timera
void THdTimer::Stop() {
	FTC->TC_CCR = AT91C_TC_CLKDIS;
}

//reset licznika i start timera
void THdTimer::SoftTrig() {
	FTC->TC_CCR = AT91C_TC_SWTRG;
}

void THdTimer::EnabIRQ() {
	AIC_EnableIT(TmID);
}

void THdTimer::DisabIRQ() {
	AIC_DisableIT(TmID);
}

//-----------------------------------------------------------------------------
//  Wejœcia binarne jako analogi
//-----------------------------------------------------------------------------
enum {
	SHTIM = 15,               // 0..15  czas dla Sample and Hold
	STARTUP = 20,             // 0..31  StartUp Time ???
	PRESCAL = 32,            // 0..63  dzielni zegara taktuj¹cego ADC
	ADC_CHANNEL_ON = 0xFF,
// za³¹czone kana³y: 0,4,5,6,7
};

TAdc *pAdc;

void AdIrq() {
	pAdc->ISR();
}

TAdc::TAdc() {
	pAdc = this;
}

TAdc::~TAdc() {

}

int AcIrqDtCnt;
int AcIrqCnt;
int AcIrqOvrCnt;

void TAdc::ISR() {
	dword w;

	PIN2_UP;

	AcIrqCnt++;
	w = AT91C_BASE_ADC->ADC_SR;
	if (w & AT91C_ADC_EOC7) {
		AnTab[0] = AT91C_BASE_ADC->ADC_CDR0 & 0x3FF;
		AnTab[1] = AT91C_BASE_ADC->ADC_CDR1 & 0x3FF;
		AnTab[2] = AT91C_BASE_ADC->ADC_CDR2 & 0x3FF;
		AnTab[3] = AT91C_BASE_ADC->ADC_CDR3 & 0x3FF;
		AnTab[4] = AT91C_BASE_ADC->ADC_CDR4 & 0x3FF;
		AnTab[5] = AT91C_BASE_ADC->ADC_CDR5 & 0x3FF;
		AnTab[6] = AT91C_BASE_ADC->ADC_CDR6 & 0x3FF;
		AnTab[7] = AT91C_BASE_ADC->ADC_CDR7 & 0x3FF;
		AcIrqDtCnt++;
		OnAdcIrq();
	}
	if (w & (ADC_CHANNEL_ON << 8)) {
		AcIrqOvrCnt++;
	}
	PIN2_DN;
}

void TAdc::OnAdcIrq() {

}

void TAdc::SoftTrigAC() {
	AT91C_BASE_ADC->ADC_CR = AT91C_ADC_START;      // start konwersji
}

// TimerNr - numer Timer, który uruchamia ADC
//          dopuszczalne wartoœæ 0,1,2
//          jeœli -1 to brak wyzwalania z timera

void TAdc::Init(int TimerNr) {
	dword w;

	// inicjalizacja ADC
	AT91C_BASE_PMC->PMC_PCER = 1 << AT91C_ID_ADC;   // Power ON
	AT91C_BASE_ADC->ADC_CR = AT91C_ADC_SWRST;      // Reset;

	w = 0;
	if (TimerNr >= 0) {
		switch (TimerNr) {
		case 0:
			w = AT91C_ADC_TRGSEL_TIOA0;
			break;
		case 1:
			w = AT91C_ADC_TRGSEL_TIOA1;
			break;
		case 2:
			w = AT91C_ADC_TRGSEL_TIOA2;
			break;
		}
		w |= AT91C_ADC_TRGEN_EN;
	} else {

	}
	w |= (SHTIM << 24);
	w |= (STARTUP << 16);
	w |= (PRESCAL << 8);
	AT91C_BASE_ADC->ADC_MR = AT91C_ADC_LOWRES_10_BIT | AT91C_ADC_SLEEP_NORMAL_MODE | w;

	// w³¹czenie aktywnych kana³ów
	AT91C_BASE_ADC->ADC_CHER = ADC_CHANNEL_ON;  // za³¹czone kana³y

	// w³¹czenie przerwañ
	AT91C_BASE_ADC->ADC_IER = AT91C_ADC_EOC7 /*| (ADC_CHANNEL_ON << 8)*/;  // tylko przerwanie od ostatniego kana³u

	// konfiguracja przerwania
	AIC_ConfigureIT(AT91C_ID_ADC, 5, AdIrq);     // 6 - Poziom przerwan
}

void TAdc::EnabIRQ() {
	// w³¹czenie przerwan od ADC
	AIC_EnableIT(AT91C_ID_ADC);
}

void TAdc::DisabIRQ() {
	// wy³¹czenie przerwan od ADC
	AIC_DisableIT(AT91C_ID_ADC);
}

