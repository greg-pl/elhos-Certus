#ifndef __MAIN_BOARD__
#define __MAIN_BOARD__

#include "_ansi.h"

_BEGIN_STD_C

#include "pio.h"
#include "gtypes.h"
#include "SysCall.h"

#define MAX_CTRL 0x10

extern void wait(dword dt);

#ifdef __cplusplus

#include "CanBootClass.h"
#include "AplCommon.h"
#include "ADS8344.h"

extern void SendStdMessage(TCanUsrMsg *Msg);
extern void SendIrqMessage(TCanUsrMsg *Msg);
extern void SendDeviceState();
extern void ZeroDeviceState();
extern void StartPomiarFunc(bool aMotocyklMode);
extern byte GetDevInfoSpecData(byte nr);
extern void ResetTm(int tm);


#define PIN1_DN   PIO_Clear(&pinsTest[0])
#define PIN1_UP   PIO_Set(&pinsTest[0])
#define PIN1_CPL  PIO_Cpl(&pinsTest[0])
#define PIN2_DN   PIO_Clear(&pinsTest[1])
#define PIN2_UP   PIO_Set(&pinsTest[1])
#define PIN2_CPL  PIO_Cpl(&pinsTest[1])

typedef void (*ADC_IRQFUN)(void *Arg, bool state);   /// Interrupt handler.

class TAd8Adc: public TAdc {
private:
	bool State[8];
	word UpLevel[8];
	word DnLevel[8];
	ADC_IRQFUN IrqFunTab[8];
	void *IrqArgTab[8];
protected:
	virtual void OnAdcIrq();
public:
	TAd8Adc();
	void InitAd8(int TimerNr);
	bool AsBin(byte nr);
	word AsAc(byte nr);
	byte GetAsBin();
	void SetIrqProc(byte nr, ADC_IRQFUN IrqProc, void *arg);
	void ClrIrqProc(byte nr);
	void Show();
};

extern TAd8Adc *Adc;

#endif

_END_STD_C

//

#endif
