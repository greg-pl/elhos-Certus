OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(entry)

MEMORY
{
   produc2(RX)  : ORIGIN = 0x10BC00, LENGTH = 0x300     /* konfiguracja producenta - Indywidualna*/
   produc1(RX)  : ORIGIN = 0x10BF00, LENGTH = 0x100      /* konfiguracja producenta - Wspolna*/
   flash  (RX)  : ORIGIN = 0x10C000, LENGTH = 0x34000   /* program */

   cfgcpy (W!RX) : ORIGIN = 0x200600, LENGTH = 0x0300    /* Kopia konfiguracji do wgrania */
   sram   (W!RX) : ORIGIN = 0x200900, LENGTH = 0xE600   /* koniec */
    /* zmienne 0x200900 - 0x20EF00 */
   stack  (W!RX) : ORIGIN = 0x20EF00, LENGTH = 0x1000
   sram2  (W!RX) : ORIGIN = 0x20FF00, LENGTH = 0x0040
   sflags (W!RX) : ORIGIN = 0x20FF40, LENGTH = 0x0040
   sram3  (W!RX) : ORIGIN = 0x20FF80, LENGTH = 0x0080    /* wykorzystywane przez czêœæ main */
}


SECTIONS
{  
    .prod_mem (NOLOAD) :
    {
      . = ALIGN(4);
      _sproduc = .;
      *(.producer)
      _eproduc = .;
    } > produc1

    .prod_mem2 (NOLOAD) :
    {
      . = ALIGN(4);
      _sproduc2 = .;
      *(.producer2)
      _eproduc2 = .;
    } > produc2
    

    .fixed :
    {
        . = ALIGN(4);
        _sfixed = .;
        *(.vectors)
        *(.text*)
        *(.rodata*)
        . = ALIGN(4);
        *(.gcc_except_table)
        . = ALIGN(4);
        __ctors = .;
        *(.ctors)
        __ctors_end = .;
        __dtors = .;
        *(.dtors)
        __dtors_end = .;
            
        . = ALIGN(4);
    } >flash
    
    .ARM.extab   : 
     { 
       *(.ARM.extab* .gnu.linkonce.armextab.*) 
     } >flash
    
	.ARM.exidx : 
	{
    	__exidx_start = .;
    	*(.ARM.exidx* .gnu.linkonce.armexidx.*)
    	__exidx_end = .;
	} >flash

	  .preinit_array     :
	  {
	    PROVIDE_HIDDEN (__preinit_array_start = .);
	    KEEP (*(.preinit_array))
	    PROVIDE_HIDDEN (__preinit_array_end = .);
	  } >flash
	  
	.init_array :
	{
		PROVIDE_HIDDEN (__init_array_start = .);
		KEEP (*(SORT(.init_array.*)))
	    KEEP (*(.init_array ))
		PROVIDE_HIDDEN (__init_array_end = .);
	} >flash    

	  .fini_array     :
	{
	    PROVIDE_HIDDEN (__fini_array_start = .);
	    KEEP (*(SORT(.fini_array.*)))
	    KEEP (*(.fini_array ))
	    PROVIDE_HIDDEN (__fini_array_end = .);
	} >flash
    
       _efixed = .;
    
    
    .relocate : AT (_efixed)
    {
        . = ALIGN(4);
        _srelocate = .;
        *(.ramfunc)
        *(.relocate)
        *(.relocate.*)
        _eramfunc = .;
        *(.data)
        *(.data.*)
        . = ALIGN(4);
        _erelocate = .;
    } >sram

    .bss1 (NOLOAD) : {
        . = ALIGN(4);
        _szero = .;
        *(.bss)
        *(COMMON)
        _ezero = .;
        _data_end = .;
    } >sram
    
    .cfgcpy (NOLOAD) : {
      _scfgcpy = .;
      *(.cfgcpy)
      _ecfgcpy = .;
    } > cfgcpy
      
    
    .bss2 (NOLOAD) : {
        _snoinit = .;
        *(.noinit)
        _enoinit = .;
    } > sram2
    
    .bss3 (NOLOAD) : {
        _snoinit2 = .;
        *(.noinit2)
        _enoinit2 = .;
    } > sram3
    
    .bss4 (NOLOAD) : {
        _sflags = .;
        *(.flags)
        _eflags = .;
    } > sflags
    
}
end = .;

