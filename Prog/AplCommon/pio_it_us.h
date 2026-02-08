#ifndef  __PIO_IT_MODULE__
#define  __PIO_IT_MODULE__

#include "pio.h"
#include "gtypes.h"

_BEGIN_STD_C


typedef bool (*FUN_PIN_HANDL)(int Phase,const Pin *, void *Arg);   /// Interrupt handler.


extern void PIO_InitializeInterrupts(void);

extern void PIO_ConfigureIt(const Pin *pPin, FUN_PIN_HANDL handler, int phase, void *arg);


extern void PIO_EnableIt(const Pin *pPin);

extern void PIO_DisableIt(const Pin *pPin);






_END_STD_C

#endif
