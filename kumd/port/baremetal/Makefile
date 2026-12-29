# kumd for bare-metal gem5 RISC-V, built by kumd's OWN Makefiles (umd/core/src/runtime, umd/apps/runtime): same
# sources, include paths and flags as the Linux build. Only the compiler and the output folder are different.
#
#   make           optimised, into umd/out-baremetal
#   make DEBUG=1   not optimised (-O0), for stepping in gdb, into umd/out-baremetal-debug
#   make DUMP=1    saves what was read (loadable, NVDLA memory) and exits before the first NVDLA task, into
#                  umd/out-baremetal-dump
#   make tests     builds the demo programs (tests/demo); make check also runs them and tests/fileio on gem5
#                  (GEM5_RISCV_BIN=<a RISC-V gem5.opt>), see platform/README.md
#   make NO_THREADS=0
#                  keeps kumd's emulator thread, into umd/out-baremetal...-threads. Bare-metal has no threads yet, so
#                  that program stops at pthread_create (runtime/src/pthread.c)
#   make HOST_PRINT=0
#                  prints over the UART, as on a real board, into umd/out-baremetal...-uart. Very slow with the NVDLA.
#                  Default 1: straight into the host files simout and simerr, as in SE (platform/src/gem5_port.c)
#   make MMIO=0    reads and writes the NVDLA's registers with gem5's m5 ops, as in SE, into umd/out-baremetal...-m5regs.
#                  Default 1: with ordinary loads and stores, as on real hardware (in kumd's
#                  dla_reg_read/dla_reg_write, port/linux/nvdla_core_callbacks.c)
#   make -k        -k: go on after a failed file, to see all errors
#
# This file is what joins the two halves (README.md): runtime/ (what kumd needs that bare-metal lacks) is compiled
# with kumd, and platform/ (what any bare-metal program needs on gem5) links the result.
#
# platform/baremetal.mk links the result into
# $(OUT)/port/nvdla_runtime/nvdla_runtime.elf.

HERE := $(patsubst %/,%,$(dir $(abspath $(lastword $(MAKEFILE_LIST)))))
UMD  := $(abspath $(HERE)/../../umd)
DEBUG ?= 0
# a folder per build: kumd's Makefiles do not notice changed flags, so the two must not share objects
DUMP ?= 0
# 1: no emulator thread, Emulator::submit() runs the task itself (Emulator.cpp)
NO_THREADS ?= 1
# 1: printing takes almost no simulated time
HOST_PRINT ?= 1
# 1: memory-mapped NVDLA registers
MMIO ?= 1
OUT  ?= $(UMD)/out-baremetal$(if $(filter 1,$(DEBUG)),-debug)$(if $(filter 1,$(DUMP)),-dump)$(if $(filter 0,$(NO_THREADS)),-threads)$(if $(filter 0,$(HOST_PRINT)),-uart)$(if $(filter 0,$(MMIO)),-m5regs)
CROSS ?= $(abspath $(HERE)/../../../../../tools/riscv-none-elf/bin)/riscv-none-elf-
PLATFORM ?= $(HERE)/platform
RUNTIME  := $(HERE)/runtime

# warnings we silence in the bare-metal build
WARN_FLAGS := -Wno-unused-variable

# NVDLA_VERILATED    register read protocol of the Verilated NVDLA; must match the gem5 build
# NVDLA_BAREMETAL    for the few places in kumd's own sources that differ bare-metal (Server.cpp leaves out the
#                    server mode, which needs a network)
# NVDLA_NO_THREADS   no emulator thread (NO_THREADS above)
# NVDLA_MMIO         NVDLA registers by loads and stores (MMIO above)
# _POSIX_*           make newlib's headers declare clock_gettime, nanosleep, CLOCK_MONOTONIC and the pthread functions
DEFINES := -DNVDLA_VERILATED \
           -DNVDLA_BAREMETAL \
           -D_POSIX_TIMERS \
           -D_POSIX_MONOTONIC_CLOCK \
           -D_POSIX_THREADS \
           $(if $(filter 1,$(NO_THREADS)),-DNVDLA_NO_THREADS) \
           $(if $(filter 1,$(MMIO)),-DNVDLA_MMIO) \
           $(if $(filter 1,$(DUMP)),-DNVDLA_DUMP_BEFORE_SUBMIT)

# the compiler, for the board's instruction set.
# -I runtime/include: our stand-ins for headers that only exist on Linux (see runtime/README.md). This flag is for
#     kumd's compile only. platform/baremetal.mk does not have it (it uses -I platform/include), otherwise these files
#     would hide newlib's headers of the same names from the SDK.
# -include compat.h: Linux names mapped to ordinary ones.
CC := $(CROSS)gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -g $(DEFINES) -I$(RUNTIME)/include \
      -include $(RUNTIME)/include/compat.h \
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

# runtime/src/*.c: the functions kumd calls that bare-metal lacks (opendir, mmap, pthread, jpeg, ...). Compiled here
# with kumd's flags and linked in as ready-made objects. They are not in platform/src/, because baremetal.mk compiles
# every file there itself, with the SDK's flags.
STUB_OBJS := $(patsubst $(RUNTIME)/src/%.c,$(OUT)/stubs/%.o,$(wildcard $(RUNTIME)/src/*.c))

.PHONY: all runtime app stubs link tests check clean FORCE
all: link

# kumd's Makefiles recompile a file only when that file itself changed. They do not see our headers (runtime/include,
# above all compat.h, which comes in by -include) nor our flags, so a change there would leave old kumd objects in
# $(OUT) (2026-12-21: an old debug folder failed to link, as its kumd objects predated a change in compat.h).
# So: the flags are written into kumd-flags.txt, rewritten only when they differ, and when that file or a header of
# runtime/include is newer than the stamp, kumd's objects are deleted and the next step rebuilds them (about 40 s).
KUMD_FLAGS_FILE := $(OUT)/kumd-flags.txt
KUMD_STAMP      := $(OUT)/kumd-objects.stamp
KUMD_FLAGS      := $(CC) | $(KUMD_MAKE)
$(KUMD_FLAGS_FILE): FORCE
	@mkdir -p $(@D)
	@echo '$(KUMD_FLAGS)' | cmp -s - $@ || echo '$(KUMD_FLAGS)' > $@
$(KUMD_STAMP): $(KUMD_FLAGS_FILE) $(wildcard $(RUNTIME)/include/*.h $(RUNTIME)/include/*/*.h)
	@echo "  kumd's flags or runtime/include changed: deleting its old objects in $(OUT)"
	rm -rf $(OUT)/libnvdla_runtime $(OUT)/nvdla_runtime
	@touch $@

stubs: $(STUB_OBJS)
$(OUT)/stubs/%.o: $(RUNTIME)/src/%.c $(HERE)/Makefile $(wildcard $(RUNTIME)/include/*.h $(RUNTIME)/include/*/*.h)
	@mkdir -p $(@D)
	$(CC) $(if $(filter 1,$(DEBUG)),-O0,-O2) -std=c99 -Wall -I$(UMD)/external/libjpeg-turbo -I$(UMD)/external/include \
	    -c $< -o $@
runtime: $(KUMD_STAMP)
	$(KUMD_MAKE) MODULE_EXTRA_OBJS=$(M5OPS) -C $(UMD)/core/src/runtime $(RUNTIME_OBJ)
app: $(KUMD_STAMP)
	$(KUMD_MAKE) -C $(UMD)/apps/runtime $(APP_OBJ)
# The program: what was built above, handed to the port's build as ready-made objects (SRCS is empty). It runs as a
# make of its own, because baremetal.mk has its own CC, all and clean.
link: runtime app stubs
	$(MAKE) -f $(PLATFORM)/baremetal.mk APP=nvdla_runtime SRCS= APP_LIBS="$(APP_OBJ) $(RUNTIME_OBJ) $(STUB_OBJS)" \
	    CROSS=$(CROSS) DEBUG=$(DEBUG) HOST_PRINT=$(HOST_PRINT) BUILD=$(OUT)/port

# The self-tests of the platform (they are not kumd): programs in platform/tests/, run on gem5 by their check.sh.
tests:
	for a in demo demo_negative timer-interrupt; do $(MAKE) -C $(PLATFORM)/tests/demo APP=$$a CROSS=$(CROSS) || exit 1; done
check:
	$(PLATFORM)/tests/demo/check.sh
	$(PLATFORM)/tests/fileio/check.sh
clean:
	rm -rf $(OUT)
