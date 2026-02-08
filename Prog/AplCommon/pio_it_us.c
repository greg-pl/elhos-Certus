
#ifndef NOTRACE
    #define NOTRACE
#endif

//------------------------------------------------------------------------------
//         Headers
//------------------------------------------------------------------------------

#include "pio_it_us.h"
#include "pio.h"
#include <aic.h>
#include <board.h>
#include <assert.h>
#include <trace.h>
#include <SysExec.h>
#include <SysCall.h>

//------------------------------------------------------------------------------
//         Local definitions
//------------------------------------------------------------------------------

/// Returns the current value of a register.
#define READ(peripheral, register)          (peripheral->register)
/// Modifies the current value of a register.
#define WRITE(peripheral, register, value)  (peripheral->register = value)

/// Maximum number of interrupt sources that can be defined.
#define MAX_INTERRUPT_SOURCES       7

//------------------------------------------------------------------------------
//         Local types
//------------------------------------------------------------------------------

/// Describes a PIO interrupt source, including the PIO instance triggering the
/// interrupt and the associated interrupt handler.

typedef struct _InterruptSource {
    const Pin *pPin;      
    FUN_PIN_HANDL handler;
    int Phase;
    void *Arg; 
} InterruptSource;

//------------------------------------------------------------------------------
//         Local variables
//------------------------------------------------------------------------------

/// List of interrupt sources.
static InterruptSource pSources[MAX_INTERRUPT_SOURCES];

/// Number of currently defined interrupt sources.
static unsigned int numSources;

//------------------------------------------------------------------------------
//         Local functions
//------------------------------------------------------------------------------

//------------------------------------------------------------------------------
/// Handles all interrupts on the given PIO controller.
/// \param id  PIO controller ID.
/// \param pBase  PIO controller base address.
//------------------------------------------------------------------------------
static dword Pio_handler(int Phase, dword id,dword status)
{
  int i;
  
  for(i=0;i<numSources;i++)
  {
    if (pSources[i].pPin->id == id) 
    {
      if (pSources[i].Phase==Phase || pSources[i].Phase==phTWICE)
      {
        if ((status & pSources[i].pPin->mask) != 0) 
        {
          if (pSources[i].handler(Phase,pSources[i].pPin,pSources[i].Arg))
          {
            status &= ~(pSources[i].pPin->mask);
          }            
        }
      }        
    }
    if (status == 0) break;
  }
  return(status);
}


//------------------------------------------------------------------------------
/// Initializes the PIO interrupt management logic.
/// \param priority  PIO controller interrupts priority.
//------------------------------------------------------------------------------
void PIO_InitializeInterrupts(void)
{
  numSources = 0;
  SysRegPioHandle(Pio_handler);
}

//------------------------------------------------------------------------------
/// Configures an interrupt source.
/// \param pPin  Interrupt source.
/// \param handler  Desired interrupt handler for the source.
//------------------------------------------------------------------------------
void PIO_ConfigureIt(const Pin *pPin, FUN_PIN_HANDL handler, int phase, void *arg)
{
  InterruptSource *pSource;

  ASSERT(numSources < MAX_INTERRUPT_SOURCES,
         "-F- PIO_ConfigureIt: Increase MAX_INTERRUPT_SOURCES\n\r");

  pSource = &(pSources[numSources]);
  pSource->pPin = pPin;
  pSource->handler = handler;
  pSource->Phase = phase;
  pSource->Arg = arg;
  
  numSources++;
}

//------------------------------------------------------------------------------
/// Enables the given interrupt source if it has been configured.
/// \param pPin  Interrupt source to enable.
//------------------------------------------------------------------------------
void PIO_EnableIt(const Pin *pPin)
{
  pPin->pio->PIO_ISR;
  pPin->pio->PIO_IER = pPin->mask;
}

//------------------------------------------------------------------------------
/// Disables a given interrupt source.
/// \param pPin  Interrupt source to disable.
//------------------------------------------------------------------------------
void PIO_DisableIt(const Pin *pPin)
{
  pPin->pio->PIO_IDR = pPin->mask;
}

