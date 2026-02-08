OUTPUT_FORMAT("elf32-littlearm", "elf32-littlearm", "elf32-littlearm")
OUTPUT_ARCH(arm)
ENTRY(entry)

MEMORY
{
   flash  (RX)   : ORIGIN = 0x100000, LENGTH = 0xBC00
   produc2(RX)  : ORIGIN = 0x10BC00, LENGTH = 0x300     /* konfiguracja producenta - Indywidualna*/
   produc1(RX)  : ORIGIN = 0x10BF00, LENGTH = 0x100      /* konfiguracja producenta - Wspolna*/
    
   sram   (W!RX) : ORIGIN = 0x200000, LENGTH = 0x0600
   cfgcpy (W!RX) : ORIGIN = 0x200600, LENGTH = 0x0300    /* Kopia konfiguracji do wgrania */
   
   /* wolne 0x200600 - 0x20F900 */
   stack  (W!RX) : ORIGIN = 0x20EF00, LENGTH = 0x1000
   sram2  (W!RX) : ORIGIN = 0x20FF00, LENGTH = 0x0040
   sflags (W!RX) : ORIGIN = 0x20FF40, LENGTH = 0x0040
   sram3  (W!RX) : ORIGIN = 0x20FF80, LENGTH = 0x0080    /* wykorzystywane przez czêœæ main */
}

SECTIONS
{  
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
        _efixed = .;
    } >flash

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


    .relocate : AT (_efixed)
    {
        . = ALIGN(4);
        _srelocate = .;
        _sramfunc = .;
        *(.ramfunc)
        _eramfunc = .;
        *(.data)
        . = ALIGN(4);
        _erelocate = .;
    } >sram

    .bss1 (NOLOAD) : {
        . = ALIGN(4);
        _szero = .;
        *(.bss)
        *(COMMON)
        _ezero = .;
        *(.noinit2)
        . = ALIGN(4);
        _heap = .;
    } >sram
    
    .cfgcpy (NOLOAD) : {
      _scfgcpy = .;
      *(.cfgcpy)
      _ecfgcpy = .;
    } > cfgcpy
     
    
    .stack (NOLOAD) : {
        _heap_end = .;
       *(.stack)
       *(.noinitb)
    } >stack
    
    
    .bss (NOLOAD) : {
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

