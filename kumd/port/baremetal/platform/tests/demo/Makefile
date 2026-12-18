# Demo and self-test programs (see check.sh). "make" builds demo; pick another with APP=...
#   demo             main.c: printf, malloc, time, timer interrupt, 3 PLIC interrupts -> exit code 0
#   demo_negative    the same with -DSKIP_PLIC_ENABLE: the PLIC part must FAIL, exit code 1
#   timer-interrupt  the SDK's own example, compiled unchanged; exit code 0
APP ?= demo
ifeq ($(APP),timer-interrupt)
SRCS = $(SDK)/software/timer-interrupt/timer-interrupt.c
else
SRCS := main.c
# main.c calls clock_gettime: these make newlib's <time.h> declare it and CLOCK_MONOTONIC
APP_CPPFLAGS := -D_POSIX_TIMERS -D_POSIX_MONOTONIC_CLOCK
endif
ifeq ($(APP),demo_negative)
APP_CPPFLAGS += -DSKIP_PLIC_ENABLE
endif
include ../../baremetal.mk
