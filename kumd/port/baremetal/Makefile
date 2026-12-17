# kumd for bare-metal gem5 RISC-V, built by kumd's OWN Makefiles (umd/core/src/runtime, umd/apps/runtime): same
# sources, include paths and flags as the Linux build. Only the compiler and the output folder are different.
#
#   make           optimised, into umd/out-baremetal
#   make DEBUG=1   not optimised (-O0), for stepping in gdb, into umd/out-baremetal-debug
#   make DUMP=1    saves what was read (loadable, NVDLA memory) and exits before the first NVDLA task, into
#                  umd/out-baremetal-dump
#   make -k        -k: go on after a failed file, to see all errors
#
# Then the bare-metal port (nvdla_quantization, baremetal_port/baremetal.mk) links the result into
# $(OUT)/port/nvdla_runtime/nvdla_runtime.elf.

HERE := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
UMD  := $(abspath $(HERE)/../../umd)
DEBUG ?= 0
# a folder per build: kumd's Makefiles do not notice changed flags, so the two must not share objects
DUMP ?= 0
OUT  ?= $(UMD)/out-baremetal$(if $(filter 1,$(DEBUG)),-debug)$(if $(filter 1,$(DUMP)),-dump)
CROSS ?= $(abspath $(HERE)/../../../../../tools/riscv-none-elf/bin)/riscv-none-elf-
PORT  ?= $(abspath $(HERE)/../../../../../nvdla_quantization-baremetal/baremetal_port)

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
           -D_POSIX_THREADS \
           $(if $(filter 1,$(DUMP)),-DNVDLA_DUMP_BEFORE_SUBMIT)

# the compiler, for the board's instruction set.
# -I include: our stand-ins for headers that only exist on Linux.
# -include compat.h: Linux names mapped to ordinary ones.
CC := $(CROSS)gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -g $(DEFINES) -I$(HERE)/include \
      -include $(HERE)/include/compat.h \
      $(WARN_FLAGS)

# MODULE_LD: kumd's ld for the combine step. This toolchain's ld assumes 32 bit unless told otherwise.
KUMD_MAKE = $(MAKE) ROOT=$(UMD) TOOLCHAIN_PREFIX=$(CROSS) MODULE_CC="$(CC)" MODULE_LD="$(CROSS)ld -m elf64lriscv" \
            BUILDOUT=$(OUT) $(if $(filter 1,$(DEBUG)),MODULE_OPTFLAGS=-O0)
# (MODULE_OPTFLAGS replaces kumd's own -O2 (runtime) and -Os (app), for debugging only)

# the gem5 instructions (m5_nvdla_*) the runtime combines into itself; kumd's Makefile names the ARM object
M5OPS := $(UMD)/core/src/runtime/include/gem5/m5ops_plus_riscv.o

# What kumd's Makefiles give us: one *.mod.o per "module" (folder), its objects bundled with ld -r. Bare-metal does
# not need the bundling; it is how kumd's build is written, the same for Linux and SE. There the runtime's bundle then
# goes into libnvdla_runtime.a, and the app's bundle is linked against it into a Linux program (-pthread, libjpeg).
# We ask for the two bundles only and stop there: the program is linked by the bare-metal port instead.
RUNTIME_OBJ := $(OUT)/libnvdla_runtime/libnvdla_runtime.mod.o
APP_OBJ     := $(OUT)/nvdla_runtime/nvdla_runtime.mod.o

# src/*.c: the code kumd needs and bare-metal lacks (only what is specific to kumd; general things such as threads
# belong to the port). Our own files, so our own rule.
STUB_OBJS := $(patsubst $(HERE)/src/%.c,$(OUT)/stubs/%.o,$(wildcard $(HERE)/src/*.c))

.PHONY: all runtime app stubs link clean
all: link
stubs: $(STUB_OBJS)
$(OUT)/stubs/%.o: $(HERE)/src/%.c $(HERE)/Makefile $(wildcard $(HERE)/include/*.h)
	@mkdir -p $(@D)
	$(CC) $(if $(filter 1,$(DEBUG)),-O0,-O2) -std=c99 -Wall -I$(UMD)/external/libjpeg-turbo -I$(UMD)/external/include \
	    -c $< -o $@
runtime:
	$(KUMD_MAKE) MODULE_EXTRA_OBJS=$(M5OPS) -C $(UMD)/core/src/runtime $(RUNTIME_OBJ)
app:
	$(KUMD_MAKE) -C $(UMD)/apps/runtime $(APP_OBJ)
# The program: what was built above, handed to the port's build as ready-made objects (SRCS is empty). It runs as a
# make of its own, because baremetal.mk has its own CC, all and clean.
link: runtime app stubs
	$(MAKE) -f $(PORT)/baremetal.mk APP=nvdla_runtime SRCS= APP_LIBS="$(APP_OBJ) $(RUNTIME_OBJ) $(STUB_OBJS)" \
	    CROSS=$(CROSS) DEBUG=$(DEBUG) BUILD=$(OUT)/port
clean:
	rm -rf $(OUT)
