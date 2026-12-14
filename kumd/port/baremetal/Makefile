# kumd for bare-metal gem5 RISC-V, built by kumd's OWN Makefiles (umd/core/src/runtime, umd/apps/runtime): same
# sources, include paths and flags as the Linux build. Only the compiler and the output folder are different.
#
#   make -k        -k: go on after a failed file, to see all errors
#
# So far this only compiles. Linking with the bare-metal port (nvdla_quantization, baremetal_port) is the next step.

HERE := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
UMD  := $(abspath $(HERE)/../../umd)
OUT  ?= $(UMD)/out-baremetal
CROSS ?= $(abspath $(HERE)/../../../../../tools/riscv-none-elf/bin)/riscv-none-elf-

# warnings we silence in the bare-metal build
WARN_FLAGS := -Wno-unused-variable

# NVDLA_VERILATED    register read protocol of the Verilated NVDLA; must match the gem5 build
# NVDLA_BAREMETAL    for the few places in kumd's own sources that differ bare-metal (Server.cpp leaves out the
#                    server mode, which needs a network)
# _POSIX_*           make newlib's headers declare clock_gettime, nanosleep, CLOCK_MONOTONIC and the pthread functions
DEFINES := -DNVDLA_VERILATED \
           -DNVDLA_BAREMETAL \
           -D_POSIX_TIMERS \
           -D_POSIX_MONOTONIC_CLOCK \
           -D_POSIX_THREADS

# the compiler, for the board's instruction set.
# -I include: our stand-ins for headers that only exist on Linux.
# -include compat.h: Linux names mapped to ordinary ones.
CC := $(CROSS)gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -g $(DEFINES) -I$(HERE)/include \
      -include $(HERE)/include/compat.h \
      $(WARN_FLAGS)

KUMD_MAKE = $(MAKE) ROOT=$(UMD) TOOLCHAIN_PREFIX=$(CROSS) MODULE_CC="$(CC)" BUILDOUT=$(OUT)

# src/*.c: the code kumd needs and bare-metal lacks (only what is specific to kumd; general things such as threads
# belong to the port). Our own files, so our own rule.
STUB_OBJS := $(patsubst $(HERE)/src/%.c,$(OUT)/stubs/%.o,$(wildcard $(HERE)/src/*.c))

.PHONY: all runtime app stubs clean
all: runtime app stubs
stubs: $(STUB_OBJS)
$(OUT)/stubs/%.o: $(HERE)/src/%.c $(HERE)/Makefile $(wildcard $(HERE)/include/*.h)
	@mkdir -p $(@D)
	$(CC) -std=c99 -Wall -c $< -o $@
runtime:
	$(KUMD_MAKE) -C $(UMD)/core/src/runtime
app:
	$(KUMD_MAKE) -C $(UMD)/apps/runtime
clean:
	rm -rf $(OUT)
