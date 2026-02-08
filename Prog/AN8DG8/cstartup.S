
#include "board.h"
#include "noinit.h"

//------------------------------------------------------------------------------
//         Definitions
//------------------------------------------------------------------------------

#define IRQ_STACK_SIZE   8*3*4

#define ARM_MODE_ABT     0x17
#define ARM_MODE_FIQ     0x11
#define ARM_MODE_IRQ     0x12
#define ARM_MODE_SVC     0x13

#define I_BIT            0x80
#define F_BIT            0x40

//------------------------------------------------------------------------------
//         Startup routine
//------------------------------------------------------------------------------
            .align      4
            .arm
        
            .section    .vectors, "a"

VecProgStart:
        b     ProgStart          
VecTimerIrq:
        b       NoDefIrq           
VecSysIrq:
        b       NoDefIrq           
Vec3:
        b       NoDefIrq           
Vec4:
        b       NoDefIrq           
Vec5:
        b       NoDefIrq           
Vec6:
        b       NoDefIrq           
Vec7:
        b       NoDefIrq           

//------------------------------------------------------------------------------
/// Nazwa i SetDate
//------------------------------------------------------------------------------
        .global Soft_Ver
        .byte   PROG_SIGN
Soft_Ver:        
        .space  0x40,0x20
        .ascii "****************"
        .ascii "*    CERTUS    *"
        .ascii "*    AN8DG8    *"
        .ascii "****************"
        
	

//------------------------------------------------------------------------------
/// Initializes the chip and branches to the main() function.
//------------------------------------------------------------------------------
            .section    .noinit2
            .global     R1,R2

SysRet:     .word    0


//------------------------------------------------------------------------------
/// Initializes the chip and branches to the main() function.
//------------------------------------------------------------------------------

            .section    .text
            .global     entry

entry:
ProgStart:


/* Perform low-level initialization of the chip using LowLevelInit() */
1:
        ldr     r0, =SysRet
        mov     r1, lr
        str     r1, [r0]

	      ldr     r0, =LowLevelInit
        mov     lr, pc
        bx      r0

/* Initialize the relocate segment */

        ldr     r0, =_efixed
        ldr     r1, =_srelocate
        ldr     r2, =_erelocate
1:
        cmp     r1, r2
        ldrcc   r3, [r0], #4
        strcc   r3, [r1], #4
        bcc     1b

/* Clear the zero segment */
	      ldr     r0, =_szero
        ldr     r1, =_ezero
        mov     r2, #0
1:
        cmp     r0, r1
        strcc   r2, [r0], #4
        bcc     1b

/* Branch to main()
 ******************/
        ldr     r0, =main
        mov     lr, pc
        bx      r0
/* powrót do systemu jeœli coœ posz³o ¿le   */      
        ldr     r0, =SysRet
        ldr     r1, [r0]
        bx      r1
        
        
        
/* Loop indefinitely when program is finished 
1:
        b       1b

*/
