#ifndef __LEDS_HOST__
#define __LEDS_HOST__

#include "pio.h"

#define LED1_ON   PIO_Clear(&pinsLeds[0])
#define LED1_OFF  PIO_Set(&pinsLeds[0])
#define LED1_CPL  PIO_Cpl(&pinsLeds[0])
#define LED1_RD   PIO_Get(&pinsLeds[0])

#define LED2_ON   PIO_Clear(&pinsLeds[1])
#define LED2_OFF  PIO_Set(&pinsLeds[1])
#define LED2_CPL  PIO_Cpl(&pinsLeds[1])

//dioda Radio
#define LED3_ON   PIO_Clear(&pinsLeds[2])
#define LED3_OFF  PIO_Set(&pinsLeds[2])
#define LED3_CPL  PIO_Cpl(&pinsLeds[2])

//dioda ZigBee
#define LED4_ON   PIO_Clear(&pinsLeds[3])
#define LED4_OFF  PIO_Set(&pinsLeds[3])
#define LED4_CPL  PIO_Cpl(&pinsLeds[3])


extern const Pin *pinsLeds;


#endif
