/* gem5_port.c -- what we ADD to the SiFive SDK so it runs on gem5.
 *
 * The SDK (Freedom Metal library + the qemu-sifive-u54 board description) is
 * used unchanged. Two things on gem5's HiFive board differ from the board the
 * SDK describes, and Metal has one function for each (two more overrides,
 * _gettimeofday and _write, fix Metal bugs; see below):
 *
 *   metal_tty_putc(c)    Metal: send c to the SiFive UART at 0x10013000
 *                        (src/tty.c -> src/drivers/sifive_uart0.c).
 *                        gem5:  there is an 8250 UART at 0x10000000 instead.
 *   metal_shutdown(code) Metal: write to the SiFive "test" device at 0x100000
 *                        (src/shutdown.c -> src/drivers/sifive_test0.c).
 *                        gem5:  stop the simulation with an m5 op.
 *
 * How the override works: Metal is linked as a library (libmetal.a). The
 * linker only takes a file from a library if it still needs a symbol from it.
 * baremetal.mk puts this file's object directly on the link line, so metal_tty_putc,
 * metal_shutdown, _gettimeofday and _write are always already defined and
 * Metal's tty.c, shutdown.c, gloss/sys_gettimeofday.c and gloss/sys_write.c
 * are never taken from the library -- no SDK file is edited. (The link map,
 * <out>/<prog>.map, shows this.)
 */
#include <errno.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>

#include <metal/cpu.h>

#include "m5ops.h"
#include "memfs.h"
#include "uart8250.h"

/* Called by _write (below) for every byte of printf. */
int metal_tty_putc(int c)
{
    uart8250_putc((char)c);
    return 0;
}

#ifdef HOST_PRINT
/* Built with HOST_PRINT=1 (baremetal.mk): what the program prints goes straight into the host files simout and simerr
 * in gem5's output folder, the names gem5 SE uses, with one m5 op per call instead of two UART accesses per character.
 * It takes almost no simulated time, as in SE. That matters with the NVDLA: gem5 simulates it on every cycle, also
 * while the program prints. */
static void print_to_host(int file, const void *ptr, size_t len)
{
    static uint64_t out_len, err_len;       /* how much each file has so far */
    uint64_t *done = file == STDERR_FILENO ? &err_len : &out_len;
    if (len == 0)
        return;
    m5_write_file(ptr, len, *done, file == STDERR_FILENO ? "simerr" : "simout");
    *done += len;
}
#endif

/* printf / puts / fwrite to stdout, and everything written to stderr, end here. Both go to the UART (or to the host,
 * see HOST_PRINT above). On the UART, each line that stderr starts is tagged "[stderr] ".
 * Differs from Metal's gloss/sys_write.c in two ways.
 * Metal takes stdout only, so stderr output was lost. And its return value is
 * wrong: the freedom-metal version the SDK pins (1cec4a2)
 * returns 0 ("nothing written") instead of len. newlib then marks stdout as
 * failed and drops the rest of the string it was flushing: printf("\n=== x
 * ===\n") printed only the first "\n". Fixed upstream in freedom-metal PR #432
 * (commit fa026d2, 2022-01), which the SDK does not pin; this is that fix.
 * Writes to files (fd >= 3) go to memfs.c, which sends them to the host. */
ssize_t _write(int file, const void *ptr, size_t len)
{
    if (file > STDERR_FILENO)       /* a file opened with fopen/open: memfs.c */
        return memfs_write(file, ptr, len);
    if (file != STDOUT_FILENO && file != STDERR_FILENO) {
        errno = ENOSYS;
        return -1;
    }
#ifdef HOST_PRINT
    print_to_host(file, ptr, len);
#else
    /* Tag once per line, not once per call: stderr is not buffered, so one line
     * arrives in several calls (a std::cerr << for each piece). at_line_start is
     * shared with stdout, as both write to the same UART. */
    static int at_line_start = 1;
    const char *bptr = ptr;
    for (size_t i = 0; i < len; ++i) {
        if (file == STDERR_FILENO && at_line_start)
            for (const char *t = "[stderr] "; *t; ++t)
                metal_tty_putc(*t);
        metal_tty_putc(bptr[i]);
        at_line_start = bptr[i] == '\n';
    }
#endif
    return len;
}
/* Metal's file also provides write() as a weak alias; keep that, so nothing
 * can pull Metal's sys_write.o in (it would clash with our _write). */
extern __typeof(_write) write __attribute__((__weak__, __alias__("_write")));

/* time() / gettimeofday() end here. Metal's own version (gloss/sys_gettimeofday.c
 * -> src/timer.c metal_timer_get_cyclecount -> metal_cpu_get_timer) divides
 * the CPU CYCLE counter (mcycle, 1 GHz in our gem5 config) by the TIMER rate
 * (timebase, 10 MHz), so time ran 100x too fast (time() = 4 s after ~40 ms).
 * We divide the timer (mtime) by the timer rate instead, using Metal's API.
 * Because this file defines _gettimeofday, Metal's sys_gettimeofday.c is not
 * linked. */
int _gettimeofday(struct timeval *tp, void *tzp)
{
    struct metal_cpu *cpu = metal_cpu_get(metal_cpu_get_current_hartid());
    unsigned long long t = metal_cpu_get_mtime(cpu);
    unsigned long long hz = metal_cpu_get_timebase(cpu);
    (void)tzp;
    tp->tv_sec = t / hz;
    tp->tv_usec = t % hz * 1000000 / hz;
    return 0;
}

/* Called by Metal's _exit (gloss/sys_exit.c) when main returns or exit() is
 * called. code 0 -> "m5_exit instruction encountered"; otherwise
 * "m5_fail instruction encountered" with the code. */
void metal_shutdown(int code)
{
    if (code == 0)
        m5_exit(0);
    else
        m5_fail(0, (unsigned)code);
    for (;;)
        ;
}
