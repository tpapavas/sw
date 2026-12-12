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

# the board's instruction set; NVDLA_VERILATED must match the gem5 build.
# -I include: our stand-ins for headers that only exist on Linux.
CC := $(CROSS)gcc -march=rv64gc -mabi=lp64d -mcmodel=medany -g -DNVDLA_VERILATED -I$(HERE)/include \
      $(WARN_FLAGS)

KUMD_MAKE = $(MAKE) ROOT=$(UMD) TOOLCHAIN_PREFIX=$(CROSS) MODULE_CC="$(CC)" BUILDOUT=$(OUT)

.PHONY: all runtime app clean
all: runtime app
runtime:
	$(KUMD_MAKE) -C $(UMD)/core/src/runtime
app:
	$(KUMD_MAKE) -C $(UMD)/apps/runtime
clean:
	rm -rf $(OUT)
