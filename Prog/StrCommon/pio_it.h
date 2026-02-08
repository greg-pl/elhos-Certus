#ifndef  __PIO_IT_MODULE__
#define  __PIO_IT_MODULE__

#include "pio.h"
#include "SysCallBoot.h"

_BEGIN_STD_C


typedef void (*FUN_PIN_HANDL)(const Pin *);

extern void PIO_InitializeInterrupts(unsigned int priority);

extern void PIO_ConfigureIt(const Pin *pPin, void (*handler)(const Pin *));

extern void PIO_EnableIt(const Pin *pPin);

extern void PIO_DisableIt(const Pin *pPin);

extern void registrpiohandler(pio_handler_func piohandlerfunc);

_END_STD_C

#endif
