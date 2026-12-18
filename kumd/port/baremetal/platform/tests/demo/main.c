/* main.c -- our demo program, written against the SiFive SDK (Freedom Metal)
 * API in the same style as the SDK's own examples
 * (freedom-e-sdk/software/timer-interrupt, uart-interrupt, plic-interrupts).
 * It is also the self-test of the platform (make check).
 *
 * Checks, in order:
 *   1. printf    -> Metal gloss _write -> metal_tty_putc (src/gem5_port.c) -> 8250
 *   2. malloc, time() -> Metal gloss _sbrk / _gettimeofday (CLINT via Metal)
 *   3. timer interrupt                -> Metal CPU + CLINT drivers
 *   4. external interrupt via PLIC x3 -> Metal PLIC driver -- the NVDLA path
 *   5. return value -> exit -> Metal _exit -> metal_shutdown (ours) -> m5 op
 *
 * In step 4 gem5's 8250 UART plays the device: setting its IER "transmitter
 * empty" bit makes it raise PLIC source 10 at once. The UART is not in the
 * SDK's board description, so we register its handler with Metal's PLIC
 * driver by number (10) instead of through a Metal UART handle.
 *
 * Every wait has a timer deadline, so a missing interrupt prints FAIL
 * instead of hanging. Build with -DSKIP_PLIC_ENABLE to see that.
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#include <metal/cpu.h>
#include <metal/interrupt.h>

#include "uart8250.h"

static struct metal_cpu *cpu;
static struct metal_interrupt *cpu_intr, *tmr_intr, *plic;
static int tmr_id;

/* Shared with the interrupt handlers, hence volatile. */
static volatile int timer_irqs;
static volatile int deadline_passed;
static volatile int timer_is_deadline;
static volatile int uart_irqs;
static volatile int last_id;

static inline void wfi(void) { __asm__ volatile("wfi"); }   /* sleep until an interrupt */

/* Timer handler, registered with Metal like in the SDK's timer-interrupt.c. */
static void timer_isr(int id, void *data)
{
    (void)id; (void)data;
    metal_cpu_set_mtimecmp(cpu, UINT64_MAX);    /* "never again", clears it */
    if (timer_is_deadline)
        deadline_passed = 1;
    else
        timer_irqs++;
}

/* UART handler. Metal's PLIC dispatcher (__metal_plic0_handler) calls it
 * between claim and complete. Device side: acknowledge (read IIR) and
 * disable (IER = 0) the UART's interrupt. */
static void uart_isr(int id, void *data)
{
    (void)data;
    last_id = id;
    (void)uart8250_read_iir();
    uart8250_write_ier(0);
    uart_irqs++;
}

/* Sleep until *counter >= target, or `timeout` mtime ticks pass. */
static int wait_for(volatile int *counter, int target, unsigned long long timeout)
{
    deadline_passed = 0;
    timer_is_deadline = 1;
    metal_cpu_set_mtimecmp(cpu, metal_cpu_get_mtime(cpu) + timeout);
    while (*counter < target && !deadline_passed)
        wfi();
    metal_cpu_set_mtimecmp(cpu, UINT64_MAX);
    timer_is_deadline = 0;
    return *counter >= target;
}

int main(void)
{
    int failures = 0;

    /* Our choice, not the SDK's: Metal's _fstat always fails, so newlib
     * would buffer stdout fully and print everything only at exit (and
     * nothing if the program crashes). Print each line as it ends. */
    setvbuf(stdout, NULL, _IOLBF, 0);

    printf("\n=== gem5 RISC-V bare-metal demo (SiFive SDK, unmodified) ===\n");

    /* 1+2: C library basics */
    char *buf = malloc(1 << 20);
    if (buf) {
        memset(buf, 0xA5, 1 << 20);
        printf("[ok]   malloc(1 MiB) at %p\n", (void *)buf);
    } else {
        printf("[FAIL] malloc(1 MiB) returned NULL\n");
        failures++;
    }
    free(buf);

    /* Same set-up sequence as the SDK examples. */
    cpu = metal_cpu_get(metal_cpu_get_current_hartid());
    cpu_intr = metal_cpu_interrupt_controller(cpu);
    metal_interrupt_init(cpu_intr);              /* tables + mtvec */
    tmr_intr = metal_cpu_timer_interrupt_controller(cpu);
    metal_interrupt_init(tmr_intr);
    tmr_id = metal_cpu_timer_get_interrupt_id(cpu);
    metal_interrupt_register_handler(tmr_intr, tmr_id, timer_isr, cpu);

    unsigned long long t0 = metal_cpu_get_mtime(cpu);
    printf("[info] mtime = %llu, time() = %ld s, timebase = %llu Hz\n", t0,
           (long)time(NULL), metal_cpu_get_timebase(cpu));

    metal_cpu_set_mtimecmp(cpu, UINT64_MAX);
    metal_interrupt_enable(tmr_intr, tmr_id);    /* mie.MTIE    */
    metal_interrupt_enable(cpu_intr, 0);         /* mstatus.MIE */

    /* 3: one timer interrupt, 100 ticks from now (10 us at 10 MHz) */
    metal_cpu_set_mtimecmp(cpu, metal_cpu_get_mtime(cpu) + 100);
    for (int spin = 0; spin < 10000000 && timer_irqs == 0; spin++)
        wfi();
    if (timer_irqs == 1) {
        printf("[ok]   timer interrupt: %d\n", timer_irqs);
    } else {
        printf("[FAIL] timer interrupt: %d (expected 1)\n", timer_irqs);
        failures++;
    }

    /* 4: external interrupt through the PLIC, 3 times */
    plic = metal_interrupt_get_controller(METAL_PLIC_CONTROLLER, 0);
    metal_interrupt_init(plic);                  /* all sources off, mie.MEIE */
    metal_interrupt_register_handler(plic, UART8250_PLIC_IRQ, uart_isr, NULL);
    metal_interrupt_set_priority(plic, UART8250_PLIC_IRQ, 1);
#ifndef SKIP_PLIC_ENABLE
    metal_interrupt_enable(plic, UART8250_PLIC_IRQ);
#else
    printf("[info] SKIP_PLIC_ENABLE: source 10 left disabled, expect FAIL\n");
#endif
    for (int round = 1; round <= 3; round++) {
        uart8250_write_ier(UART8250_IER_THRI);    /* "kick the device" */
        if (!wait_for(&uart_irqs, round, 10000)) { /* 1 ms deadline */
            printf("[FAIL] PLIC round %d: no interrupt (uart_irqs=%d)\n",
                   round, uart_irqs);
            uart8250_write_ier(0);
            failures++;
            break;
        }
    }
    if (uart_irqs == 3 && last_id == UART8250_PLIC_IRQ)
        printf("[ok]   PLIC interrupts: %d, claimed id %d\n", uart_irqs,
               last_id);

    metal_interrupt_disable(cpu_intr, 0);

    /* 5: clock_gettime counts at the timer's real rate: 10000 ticks at 10 MHz are 1 ms (with Metal's default
     * rate it would report about 305 ms; baremetal.mk sets the right one) */
    struct timespec before, after;
    clock_gettime(CLOCK_MONOTONIC, &before);
    for (unsigned long long start = metal_cpu_get_mtime(cpu); metal_cpu_get_mtime(cpu) - start < 10000;)
        ;
    clock_gettime(CLOCK_MONOTONIC, &after);
    long long ns = (after.tv_sec - before.tv_sec) * 1000000000LL + (after.tv_nsec - before.tv_nsec);
    if (ns >= 1000000 && ns < 1100000) {
        printf("[ok]   clock_gettime: 10000 ticks = %lld ns\n", ns);
    } else {
        printf("[FAIL] clock_gettime: 10000 ticks = %lld ns (expected 1 ms)\n", ns);
        failures++;
    }

    printf("[info] elapsed mtime ticks: %llu\n", metal_cpu_get_mtime(cpu) - t0);
    printf("=== %s (%d failure%s) ===\n", failures ? "FAIL" : "PASS", failures,
           failures == 1 ? "" : "s");
    return failures;
}
