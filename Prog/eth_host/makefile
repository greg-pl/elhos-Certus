
# List C source files here. (C dependencies are automatically generated.)
# use file-extension c for "c-only"-files
SRC = noinit.c 
SRC += pio.c 
SRC += pit.c 
SRC += stdio.c 
SRC += ErrorsDef.c 
SRC += StrUtils.c 
SRC += dbgu.c 
SRC += pio_it_us.c 
SRC += aic.c 


# List C source files here which must be compiled in ARM-Mode.
# use file-extension c for "c-only"-files
SRCARM = 

# List C++ source files here.
# use file-extension cpp for C++-files (use extension .cpp)
CPPSRC = main.cpp 
CPPSRC += cpp_subst.cpp 
CPPSRC += uart.cpp 
CPPSRC += SysCfg.cpp 
CPPSRC += AplCommon.cpp 
CPPSRC += config.cpp 
CPPSRC += SysCall.cpp 
CPPSRC += CanBootClass.cpp
CPPSRC += AplStdMessages.cpp 

CPPSRC += iicdev.cpp
CPPSRC += UsbBootClass.cpp
CPPSRC += DataStrmBootClass.cpp
CPPSRC += ModbusMaster.cpp 
CPPSRC += rfm12b.cpp
CPPSRC += KeyLog.cpp
CPPSRC += hal_host.cpp
CPPSRC += DataStream.cpp

#ZigBee
CPPSRC += MRF24J40.cpp 
CPPSRC += ZigBee.cpp 
CPPSRC += ZigBeeDevice.cpp 
#Ethernet
CPPSRC += DP83848.cpp 
CPPSRC += emac.cpp 
CPPSRC += EthLayer.cpp 
CPPSRC += MiniIp.cpp 
CPPSRC += end.cpp



# List C++ source files here which must be compiled in ARM-Mode.
# use file-extension cpp for C++-files (use extension .cpp)
CPPSRCARM = 

# List Assembler source files here.
# Make them always end in a capital .S.  Files ending in a lowercase .s
# will not be considered source files but generated files (assembler
# output from the compiler), and will be deleted upon "make clean"!
# Even though the DOS/Win* filesystem matches both .s and .S the same,
# it will preserve the spelling of the filenames, and gcc itself does
# care about how the name is spelled on its command-line.
ASRC = 

# List Assembler source files here which must be assembled in ARM-Mode..
ASRCARM = cstartup.S

# Target file name (without extension).
TARGET = ethhost

# The place, where D6Setdate filling date
DATE_ADR = 30

## Create ROM-Image (final)
RUN_MODE=flash

## Nazwa p³yty
BOARD=BOARD_HOST_V5

## Nazwa kompilacji
#HWVER=H_VER2
HWVER=H_VER5

# Hide gcc calling
# 0 - show calling, 1-hide calling
HIDE_CMD = 1

# MCU name and submodel
MCU    = arm7tdmi
CHIP   = at91sam7xc256

# Extra path
VPATH =  ../common ../AplCommon ETH ZigBee


#THUMB    = -mthumb
#THUMB_IW = -mthumb-interwork


## not used in this example:
## Exception-Vector placement only supported for "ROM_RUN"
## (placement settings ignored when using "RAM_RUN")
## - Exception vectors in ROM:
#VECTOR_LOCATION=VECTORS_IN_ROM
## - Exception vectors in RAM:
#VECTOR_LOCATION=VECTORS_IN_RAM

TARGET_F = $(RUN_MODE)/$(TARGET)


## Using the Atmel AT91_lib produces warning with
## the default warning-levels. 
## yes - disable these warnings; no - keep default settings
#AT91LIBNOWARN = yes
AT91LIBNOWARN = no

## Output format. (can be ihex or binary)
#FORMAT = ihex
FORMAT = binary

# Optimization level, can be [0, 1, 2, 3, s]. 
# 0 = turn off optimization. s = optimize for size.
# (Note: 3 is not always the best optimization level. See avr-libc FAQ.)
OPT = s
#OPT = 0

# Debugging format.
# Native formats for AVR-GCC's -g are stabs [default], or dwarf-2.
# AVR (extended) COFF requires stabs, plus an avr-objcopy run.
#DEBUG = stabs
DEBUG = dwarf-2


# List any extra directories to look for include files here.
#     Each directory must be seperated by a space.
EXTRAINCDIRS = ../common ../AplCommon ./ZigBee ./ETH

# List any extra directories to look for library files here.
#     Each directory must be seperated by a space.
#EXTRA_LIBDIRS = ../arm7_efsl_0_2_4
EXTRA_LIBDIRS = 


# Compiler flag to set the C Standard level.
# c89   - "ANSI" C
# gnu89 - c89 plus GCC extensions
# c99   - ISO C99 standard (not yet fully implemented)
# gnu99 - c99 plus GCC extensions
CSTANDARD = -std=gnu99

# Place -D or -U options for C here
CDEFS =  -D$(RUN_MODE) 

# Use small "_reent"
CDEFS += -D_REENT_SMALL 

CDEFS += -D$(BOARD) -DHOST  -DMAIN -DETHERNET

# Place -I options here
CINCS =

# Place -D or -U options for ASM here
ADEFS =  -D$(RUN_MODE)

ifdef VECTOR_LOCATION
CDEFS += -D$(VECTOR_LOCATION)
ADEFS += -D$(VECTOR_LOCATION)
endif

# Compiler flags.
#  -g*:          generate debugging information
#  -O*:          optimization level
#  -f...:        tuning, see GCC manual and avr-libc documentation
#  -Wall...:     warning level
#  -Wa,...:      tell GCC to pass this to the assembler.
#    -adhlns...: create assembler listing
#
# Flags for C and C++ (arm-elf-gcc/arm-elf-g++)
CFLAGS = -g$(DEBUG)
CFLAGS += $(CDEFS) $(CINCS)
CFLAGS += -O$(OPT)
CFLAGS += -Wall -Wcast-align  
CFLAGS += -Wpointer-arith -Wswitch
CFLAGS += -Wredundant-decls -Wreturn-type -Wshadow -Wunused
CFLAGS += -Wa,-adhlns=$(RUN_MODE)/$(notdir $(subst $(suffix $<),.lst,$<))

CFLAGS += $(patsubst %,-I%,$(EXTRAINCDIRS))

# flags only for C
CONLYFLAGS += -Wnested-externs -Wimplicit 
CONLYFLAGS += $(CSTANDARD)

ifneq ($(AT91LIBNOWARN),yes)
#AT91-lib warnings with:
CFLAGS += -Wcast-qual
CONLYFLAGS += -Wmissing-prototypes 
CONLYFLAGS += -Wstrict-prototypes
CONLYFLAGS += -Wmissing-declarations
endif

# flags only for C++ (arm-elf-g++)
CPPFLAGS = -fno-rtti -fno-exceptions
# CPPFLAGS = 

# Assembler flags.
#  -Wa,...:   tell GCC to pass this to the assembler.
#  -ahlms:    create listing
#  -g$(DEBUG):have the assembler create line number information
ASFLAGS = $(ADEFS) -Wa,-adhlns=$(RUN_MODE)/$(notdir $(<:.S=.lst),-g$(DEBUG))
ASFLAGS += $(patsubst %,-I%,$(EXTRAINCDIRS))


#Additional libraries.

# Extra libraries
#    Each library-name must be seperated by a space.
#    To add libxyz.a, libabc.a and libefsl.a: 
#    EXTRA_LIBS = xyz abc efsl
#EXTRA_LIBS = efsl
EXTRA_LIBS =

#Support for newlibc-lpc (file: libnewlibc-lpc.a)
# NEWLIBLPC = -lnewlib-lpc

MATH_LIB = -lm

# zakomentuj dla projektu w C
CPLUSPLUS_LIB = -lstdc++


# Linker flags.
#  -Wl,...:     tell GCC to pass this to linker.
#    -Map:      create map file
#    --cref:    add cross reference to  map file
LDFLAGS = -nostartfiles -Wl,-Map=$(TARGET_F).map,--cref
LDFLAGS += $(NEWLIBLPC) $(MATH_LIB)
LDFLAGS += -lc -lgcc
LDFLAGS += $(CPLUSPLUS_LIB)
LDFLAGS += $(patsubst %,-L%,$(EXTRA_LIBDIRS))
LDFLAGS += $(patsubst %,-l%,$(EXTRA_LIBS))

# Set Linker-Script Depending On Selected Memory and Controller
LDFLAGS +=-T$(RUN_MODE).lds


# Define directories, if needed.
## DIRARM = c:/WinARM/
## DIRARMBIN = $(DIRAVR)/bin/
## DIRAVRUTILS = $(DIRAVR)/utils/bin/

# Define programs and commands.
SHELL = sh
PREFIX = arm-elf
#PREFIX = arm-none-eabi
CC = $(PREFIX)-gcc
CPP = $(PREFIX)-g++
OBJCOPY = $(PREFIX)-objcopy
OBJDUMP = $(PREFIX)-objdump
SIZE = $(PREFIX)-size
NM = $(PREFIX)-nm
REMOVE = rm -f
COPY = cp
SDT = d6setdate

ifeq ($(HIDE_CMD),1)
  CC := @$(CC)
  CPP := @$(CPP)
  OBJCOPY := @$(OBJCOPY)
  OBJDUMP := @$(OBJDUMP)
#  SIZE := @$(SIZE)
  NM := @$(NM)
  SDT := @$(SDT)
endif
  


# Define Messages
# English
MSG_ERRORS_NONE = Errors: none
MSG_BEGIN = "-------- begin (mode: $(RUN_MODE)) --------"
MSG_END = --------  end  --------
MSG_SIZE_BEFORE = "**** Size before:" 
MSG_SIZE_AFTER = "**** Size after:"
MSG_FLASH = "**** Creating load file for Flash:"
MSG_EXTENDED_LISTING = "**** Creating Extended Listing: "
MSG_SYMBOL_TABLE = "**** Creating Symbol Table:"
MSG_LINKING = "**** Linking:"
MSG_COMPILING = "**** Compiling C:"
MSG_COMPILING_ARM = "**** Compiling C (ARM-only):"
MSG_COMPILINGCPP = "**** Compiling C++:"
MSG_COMPILINGCPP_ARM = "**** Compiling C++ (ARM-only):"
MSG_ASSEMBLING = "**** Assembling:"
MSG_ASSEMBLING_ARM = "**** Assembling (ARM-only):"
MSG_CLEANING = "**** Cleaning project:"
MSG_FORMATERROR = Can not handle output-format
MSG_LPC21_RESETREMINDER = You may have to bring the target in bootloader-mode now.

# Define all object files.
COBJ      = $(addprefix $(RUN_MODE)/, $(notdir $(SRC:.c=.o)))
AOBJ      = $(addprefix $(RUN_MODE)/, $(notdir $(ASRC:.S=.o)))
COBJARM   = $(addprefix $(RUN_MODE)/, $(notdir $(SRCARM:.c=.o)))
AOBJARM   = $(addprefix $(RUN_MODE)/, $(notdir $(ASRCARM:.S=.o)))
CPPOBJ    = $(addprefix $(RUN_MODE)/, $(notdir $(CPPSRC:.cpp=.o))) 
CPPOBJARM = $(addprefix $(RUN_MODE)/, $(notdir $(CPPSRCARM:.cpp=.o)))

# Define all listing files.

LST  = $(addprefix $(RUN_MODE)/, $(notdir $(ASRC:.S=.lst)))
LST += $(addprefix $(RUN_MODE)/, $(notdir $(SRCARM:.c=.lst)))
LST += $(addprefix $(RUN_MODE)/, $(notdir $(SRC:.c=.lst)))
LST += $(addprefix $(RUN_MODE)/, $(notdir $(ASRCARM:.S=.lst)))
LST += $(addprefix $(RUN_MODE)/, $(notdir $(CPPSRC:.cpp=.lst))) 
LST += $(addprefix $(RUN_MODE)/, $(notdir $(CPPSRCARM:.cpp=.lst)))

# Compiler flags to generate dependency files.
### GENDEPFLAGS = -Wp,-M,-MP,-MT,$(*F).o,-MF,.dep/$(@F).d
GENDEPFLAGS = -MD -MP -MF .dep/$(@F).d

# Combine all necessary flags and optional flags.
# Add target processor to flags.
ALL_CFLAGS  = -mcpu=$(MCU) $(THUMB_IW) -I. $(CFLAGS) $(GENDEPFLAGS) -D$(CHIP)
ALL_ASFLAGS = -mcpu=$(MCU) $(THUMB_IW) -I. -x assembler-with-cpp $(ASFLAGS) -D$(CHIP) -D__ASSEMBLY__


# Default target.
#all: begin gccversion sizebefore build sizeafter finished setdate end
all: begin gccversion build finished setdate copy_to end

ifeq ($(FORMAT),ihex)
build: elf hex sym 
#build: elf hex lss sym
hex: $(TARGET_F).hex
else 
ifeq ($(FORMAT),binary)
#build: elf bin lss sym
build: elf bin sym
bin: $(TARGET_F).bin
else 
$(error "$(MSG_FORMATERROR) $(FORMAT)")
endif
endif

elf: $(TARGET_F).elf
lss: $(TARGET_F).lss 
sym: $(TARGET_F).sym

# Eye candy.
begin:
	@echo
	@echo $(MSG_BEGIN)

copy_to:
	$(COPY) $(TARGET_F).bin ../../Firmware
	$(COPY) $(TARGET_F).hst ../../Firmware

setdate:
	$(SDT) $(DATE_ADR) $(TARGET_F).bin -R -CRC

finished:
	@echo $(MSG_ERRORS_NONE)

end:
	@echo $(MSG_END)
	@echo


# Display size of file.
HEXSIZE = $(SIZE) --target=$(FORMAT) $(TARGET_F).hex
ELFSIZE = $(SIZE) -A -d $(TARGET_F).elf
ELFSIZEX = $(SIZE) -A -x $(TARGET_F).elf

sizebefore:
	@if [ -f $(TARGET_F).elf ]; then  echo $(MSG_SIZE_BEFORE); $(ELFSIZE); echo; fi

sizeafter:
	@if [ -f $(TARGET_F).elf ]; then  echo $(MSG_SIZE_AFTER); $(ELFSIZE); echo; fi

size: sizeafter
  
sizex:
	@if [ -f $(TARGET_F).elf ]; then  echo $(MSG_SIZE_AFTER); $(ELFSIZEX); echo; fi

# Display compiler version information.
gccversion : 
  ifneq ($(HIDE_CMD),1) 
	@$(CC) --version
  endif


# Create final output files (.hex, .eep) from ELF output file.
# TODO: handle an .eeprom-section but should be redundant
%.hex: %.elf
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_FLASH) $(subst \,/, $@)
	$(OBJCOPY) -O $(FORMAT) $< $@
	
# Create final output file (.bin) from ELF output file.
%.bin: %.elf
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_FLASH) $(subst \,/, $@)
	$(OBJCOPY) -O $(FORMAT) $< $@


# Create extended listing file from ELF output file.
# testing: option -C
%.lss: %.elf
  ifneq ($(HIDE_CMD),1) 
	@echo 
  endif
	@echo $(MSG_EXTENDED_LISTING) $@ 
#	$(OBJDUMP) -h -S -C $(subst \,/, $<) > $@
	$(OBJDUMP) -h -S -C $< > $@


# Create a symbol table from ELF output file.
%.sym: %.elf
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_SYMBOL_TABLE) $@
#	$(NM) -n $(subst \,/, $<) > $@
	$(NM) -n $< > $@


# Link: create ELF output file from object files.
.SECONDARY : $(TARGET_F).elf
.PRECIOUS : $(AOBJARM) $(AOBJ) $(COBJARM) $(COBJ) $(CPPOBJ) $(CPPOBJARM)
%.elf:  $(AOBJARM) $(AOBJ) $(COBJARM) $(COBJ) $(CPPOBJ) $(CPPOBJARM) $(RUN_MODE).lds
	@echo $(MSG_LINKING) $(subst \,/, $@) 
	$(CC) $(THUMB) $(ALL_CFLAGS) $(AOBJARM) $(AOBJ) $(COBJARM) $(COBJ) $(CPPOBJ) $(CPPOBJARM) --output $@ $(LDFLAGS)

# Compile: create object files from C source files. ARM/Thumb
$(COBJ) : $(RUN_MODE)/%.o : %.c Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_COMPILING) $< 
	$(CC) -c $(THUMB) $(ALL_CFLAGS) $(CONLYFLAGS) $< -o $@ 

# Compile: create object files from C source files. ARM-only
$(COBJARM) : $(RUN_MODE)/%.o : %.c Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_COMPILING_ARM) $<
	$(CC) -c $(ALL_CFLAGS) $(CONLYFLAGS) $< -o $@ 

# Compile: create object files from C++ source files. ARM/Thumb
$(CPPOBJ) : $(RUN_MODE)/%.o : %.cpp Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_COMPILINGCPP) $<
	$(CPP) -c $(THUMB) $(ALL_CFLAGS) $(CPPFLAGS) $< -o $@ 

# Compile: create object files from C++ source files. ARM-only
$(CPPOBJARM) : $(RUN_MODE)/%.o : %.cpp Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_COMPILINGCPP_ARM) $<
	$(CPP) -c $(ALL_CFLAGS) $(CPPFLAGS) $< -o $@ 


# Assemble: create object files from assembler source files. ARM/Thumb
$(AOBJ) : $(RUN_MODE)/%.o : %.S Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_ASSEMBLING) $<
	$(CC) -c $(THUMB) $(ALL_ASFLAGS) $< -o $@


# Assemble: create object files from assembler source files. ARM-only
$(AOBJARM) : $(RUN_MODE)/%.o : %.S Makefile
  ifneq ($(HIDE_CMD),1) 
	@echo
  endif
	@echo $(MSG_ASSEMBLING_ARM) $<
	$(CC) -c $(ALL_ASFLAGS) $< -o $@


# Target: clean project.
clean: begin clean_list finished end


clean_list :
	@echo
	@echo $(MSG_CLEANING)
	$(REMOVE) $(TARGET_F).hex
	$(REMOVE) $(TARGET_F).bin
	$(REMOVE) $(TARGET_F).obj
	$(REMOVE) $(TARGET_F).elf
	$(REMOVE) $(TARGET_F).map
	$(REMOVE) $(TARGET_F).obj
	$(REMOVE) $(TARGET_F).a90
	$(REMOVE) $(TARGET_F).sym
	$(REMOVE) $(TARGET_F).lnk
	$(REMOVE) $(TARGET_F).lss
	$(REMOVE) $(COBJ)
	$(REMOVE) $(CPPOBJ)
	$(REMOVE) $(AOBJ)
	$(REMOVE) $(COBJARM)
	$(REMOVE) $(CPPOBJARM)
	$(REMOVE) $(AOBJARM)
	$(REMOVE) $(LST)
	$(REMOVE) $(SRC:.c=.s)
	$(REMOVE) $(SRC:.c=.d)
	$(REMOVE) $(SRCARM:.c=.s)
	$(REMOVE) $(SRCARM:.c=.d)
	$(REMOVE) $(CPPSRC:.cpp=.s) 
	$(REMOVE) $(CPPSRC:.cpp=.d)
	$(REMOVE) $(CPPSRCARM:.cpp=.s) 
	$(REMOVE) $(CPPSRCARM:.cpp=.d)
	$(REMOVE) .dep/*


# Include the dependency files.
-include $(shell mkdir .dep 2>/dev/null) $(wildcard .dep/*)


# Listing of phony targets.
.PHONY : all begin finish end sizebefore sizeafter gccversion \
build elf hex bin lss sym clean clean_list program

