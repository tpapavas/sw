# baremetal.mk -- how a bare-metal program for gem5 RISC-V is built. The one place with paths and compiler flags.
#
# A program has its own folder with a small Makefile:
#     APP  := fileio                  # name of the program
#     SRCS := main.c main_cxx.cpp     # its sources (.c, .cpp, .S), any folder
#     include <path to>/baremetal.mk
# Optional: APP_CPPFLAGS (include paths and defines, for the program's own sources only).
#           APP_LIBS     (ready-made objects and libraries to link in, for a program that compiles itself).
#
#   make            -> kumd/umd/out-baremetal-tests/release/<APP>/<APP>.elf      (-O2)
#   make DEBUG=1    -> kumd/umd/out-baremetal-tests/debug/<APP>/<APP>.elf        (-O0, for stepping in gdb)
#   (BUILD=<folder> chooses another place, as kumd/port/baremetal/Makefile does for kumd itself.)
#   make HOST_PRINT=1 -> prints straight into the host files simout and simerr, not over the UART (src/gem5_port.c).
#                      Fast, but not what a real board does. Built in a folder of its own (-hostprint).
#   make clean      -> removes that build folder. Needed after changing the compiler or the SDK.
#   make V=1        -> also print the full commands.
#
# One link produces the program from:
#   the program's objects (and APP_LIBS)
#   our overrides (src/*.c): linked as objects, so the linker always takes them
#   the file table: no_files.c (empty), or the files.c that sim/baremetal.py writes (FILE_TABLE=...)
#   libmetal.a, libmetal-gloss.a (the SDK, unchanged) and newlib: only what is still missing is taken
# So our functions replace Metal's ones of the same name (see src/gem5_port.c, src/memfs.c).

BAREMETAL := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
APP_MAKEFILE := $(abspath $(firstword $(MAKEFILE_LIST)))
# This file is kumd/port/baremetal/platform/baremetal.mk, in the workspace <workspace>/NVDLA/sw/.
KUMD      := $(abspath $(BAREMETAL)/../../..)
WORKSPACE := $(abspath $(BAREMETAL)/../../../../../..)

SDK   ?= $(WORKSPACE)/tools/freedom-e-sdk
CROSS ?= $(WORKSPACE)/tools/riscv-none-elf/bin/riscv-none-elf-
DEBUG ?= 0
HOST_PRINT ?= 0
Q := $(if $(filter 1,$(V)),,@)
BUILD ?= $(KUMD)/umd/out-baremetal-tests/$(if $(filter 1,$(DEBUG)),debug,release)$(if $(filter 1,$(HOST_PRINT)),-hostprint)
ELF   ?= $(BUILD)/$(APP)/$(APP).elf
FILE_TABLE ?= $(BAREMETAL)/no_files.c

METAL := $(SDK)/freedom-metal
# The SDK board closest to gem5's HiFive (README.md).
BSP   := $(SDK)/bsp/qemu-sifive-u54

CC  := $(CROSS)gcc
CXX := $(CROSS)g++
AR  := $(CROSS)ar

# rv64gc = the board's rv64imafdc + Zicsr + Zifencei (GCC >= 12 wants them named). medany: code at 0x80000000.
# Sections per function so that --gc-sections drops what is unused.
CFLAGS := -march=rv64gc -mabi=lp64d -mcmodel=medany $(if $(filter 1,$(DEBUG)),-O0,-O2) -g \
          -ffunction-sections -fdata-sections -I$(BUILD)/baremetal/include -I$(METAL) -I$(BAREMETAL)/include
# Heap 64 MiB, stack 1 MiB (the linker script's defaults are 2 KiB and 1 KiB).
# --wrap=main: arguments for main (src/args.c).
LDFLAGS := -nostartfiles -nostdlib -Wl,--gc-sections -Wl,--no-warn-rwx-segments -T $(BSP)/metal.default.lds \
           -Wl,--defsym=__heap_size=0x4000000 -Wl,--defsym=__stack_size=0x100000 \
           -Wl,--wrap=main

# ---- sources. An object's path mirrors its source's path: <dir>/obj/<absolute source path>.o ----
objs = $(patsubst %,$(1)/obj%.o,$(abspath $(2)))

METAL_OBJS    := $(call objs,$(BUILD)/baremetal,$(wildcard $(METAL)/src/*.[cS] $(METAL)/src/drivers/*.[cS]))
GLOSS_OBJS    := $(call objs,$(BUILD)/baremetal,$(wildcard $(METAL)/gloss/*.[cS]))
OVERRIDE_OBJS := $(call objs,$(BUILD)/baremetal,$(wildcard $(BAREMETAL)/src/*.c))
APP_OBJS      := $(call objs,$(BUILD)/$(APP),$(SRCS))

# Metal's clock_gettime divides the timer by 32768 Hz unless told its rate. The board's timer runs at 10 MHz, the
# same rate sim/run.sh gives gem5 (--rtc-freq 10MHz).
$(GLOSS_OBJS): CFLAGS += -DMTIME_RATE_HZ_DEF=10000000

ifeq ($(HOST_PRINT),1)
$(OVERRIDE_OBJS): CFLAGS += -DHOST_PRINT
endif

# The names Metal's sources #include, pointing at the board's headers (nothing copied or changed).
BOARD_HEADERS := $(addprefix $(BUILD)/baremetal/include/metal/,machine.h machine/inline.h machine/platform.h)

.PHONY: all clean
all: $(ELF)

$(ELF): $(APP_OBJS) $(APP_LIBS) $(OVERRIDE_OBJS) $(FILE_TABLE) $(BUILD)/baremetal/libmetal.a $(BUILD)/baremetal/libmetal-gloss.a $(BAREMETAL)/baremetal.mk
	@mkdir -p $(@D) && echo "  LINK $@"
	$(Q)$(CC) $(CFLAGS) -std=gnu23 $(APP_OBJS) $(APP_LIBS) $(OVERRIDE_OBJS) $(FILE_TABLE) $(LDFLAGS) \
	    -Wl,--start-group -lstdc++ -lc -lgcc -lm $(BUILD)/baremetal/libmetal.a $(BUILD)/baremetal/libmetal-gloss.a -Wl,--end-group \
	    -Wl,-Map,$(basename $@).map -o $@

$(BUILD)/baremetal/libmetal.a: $(METAL_OBJS)
$(BUILD)/baremetal/libmetal-gloss.a: $(GLOSS_OBJS)
$(BUILD)/baremetal/%.a:
	@rm -f $@ && echo "  AR $@"
	$(Q)$(AR) rcs $@ $^

$(BUILD)/baremetal/include/metal/machine.h: ;              @mkdir -p $(@D) && ln -sfn $(BSP)/metal.h $@
$(BUILD)/baremetal/include/metal/machine/inline.h: ;       @mkdir -p $(@D) && ln -sfn $(BSP)/metal-inline.h $@
$(BUILD)/baremetal/include/metal/machine/platform.h: ;     @mkdir -p $(@D) && ln -sfn $(BSP)/metal-platform.h $@

# ---- one compile rule per language. -MMD -MP records which headers each object used ----
define compile
	@mkdir -p $(@D) && echo "  $(1) $<"
	$(Q)$(2) $(CFLAGS) $(3) -MMD -MP -c $< -o $@
endef

$(BUILD)/baremetal/obj/%.c.o: /%.c $(BAREMETAL)/baremetal.mk | $(BOARD_HEADERS)
	$(call compile,CC,$(CC))
$(BUILD)/baremetal/obj/%.S.o: /%.S $(BAREMETAL)/baremetal.mk | $(BOARD_HEADERS)
	$(call compile,AS,$(CC))
$(BUILD)/$(APP)/obj/%.c.o: /%.c $(BAREMETAL)/baremetal.mk $(APP_MAKEFILE) | $(BOARD_HEADERS)
	$(call compile,CC,$(CC),$(APP_CPPFLAGS))
$(BUILD)/$(APP)/obj/%.S.o: /%.S $(BAREMETAL)/baremetal.mk $(APP_MAKEFILE) | $(BOARD_HEADERS)
	$(call compile,AS,$(CC),$(APP_CPPFLAGS))
$(BUILD)/$(APP)/obj/%.cpp.o: /%.cpp $(BAREMETAL)/baremetal.mk $(APP_MAKEFILE) | $(BOARD_HEADERS)
	$(call compile,CXX,$(CXX),$(APP_CPPFLAGS))

clean:
	rm -rf $(BUILD)

-include $(patsubst %.o,%.d,$(APP_OBJS) $(OVERRIDE_OBJS) $(METAL_OBJS) $(GLOSS_OBJS))
