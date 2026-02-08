#include "stdio.h"
#include "AplCommon.h"

#include "pio.h"
#include "board.h"
#include "StrUtils.h"
#include "SysCfg.h"
#include "noinit.h"
#include "main.h"
#include "Config.h"
#include "hal_an8dg8.h"


const Pin pinLEDS[] = {PINS_LEDS};
const Pin pinTEST_V2[] = {PINS_TEST};
const Pin pinTEST_V6[] = {V6_PINS_TEST};

const Pin *pinsLeds;
const Pin *pinsTest;


const Pin pinsJMPS[] = {PIN_JPS};


bool GetLed(byte LedNr)
{
  if (LedNr<4)
    return(PIO_Get(&pinsLeds[LedNr])==0); 
  else
    return(false);
}



byte ReadJumpers()
{
  byte m=0;
   
  if (PIO_Get(&pinsJMPS[0])==0) m|= 0x01;
  if (PIO_Get(&pinsJMPS[1])==0) m|= 0x02;
  if (PIO_Get(&pinsJMPS[2])==0) m|= 0x04;
  if (PIO_Get(&pinsJMPS[3])==0) m|= 0x08;
  return(m);
}


void InitHAL(void)
{
  pinsLeds=pinLEDS;
  if (NIR.HdwVer==HDW2)
  {
    PIO_Configure(pinTEST_V2,PIO_LISTSIZE(pinTEST_V2));
    pinsTest = pinTEST_V2;
  }
  else
  {
    PIO_Configure(pinTEST_V6,PIO_LISTSIZE(pinTEST_V6));
    pinsTest = pinTEST_V6;
  }
}
