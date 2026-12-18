/* ========================================================================
 * Our file (no Metal equivalent).
 *
 * gem5 "m5 ops": special instructions that the simulated program executes to
 * talk to the simulator (stop the simulation, dump statistics...). They are
 * not real RISC-V instructions; gem5 decodes them specially.
 *
 * Encoding copied from gem5 util/m5/src/abi/riscv/m5op.S:
 *     .long 0x0000007b | (func << 24)
 * and function numbers from gem5 include/gem5/asm/generic/m5ops.h:
 *     M5OP_EXIT 0x21, M5OP_FAIL 0x22, M5OP_RESET_STATS 0x40, M5OP_DUMP_STATS 0x41,
 *     M5OP_WRITE_FILE 0x4F
 * Arguments go in a0, a1 like a normal function call.
 *
 * The "fence" before each op makes sure all earlier memory and device writes
 * (e.g. the last characters sent to the UART) have completed before gem5
 * stops.
 * ======================================================================== */
#ifndef M5OPS_H
#define M5OPS_H

#include <stdint.h>

#define M5OP_INSN(func) ".word 0x0000007b | (" #func " << 24)\n"

/* Stop the simulation normally ("m5_exit instruction encountered"). */
static inline void m5_exit(uint64_t delay_ns)
{
    register uint64_t a0 __asm__("a0") = delay_ns;
    __asm__ volatile("fence iorw, iorw\n" M5OP_INSN(0x21) : "+r"(a0) :: "memory");
}

/* Stop the simulation with an error code ("m5_fail instruction encountered");
 * gem5's exit event then carries `code`. */
static inline void m5_fail(uint64_t delay_ns, uint64_t code)
{
    register uint64_t a0 __asm__("a0") = delay_ns;
    register uint64_t a1 __asm__("a1") = code;
    __asm__ volatile("fence iorw, iorw\n" M5OP_INSN(0x22)
                     : "+r"(a0) : "r"(a1) : "memory");
}

static inline void m5_reset_stats(void)
{
    register uint64_t a0 __asm__("a0") = 0;
    register uint64_t a1 __asm__("a1") = 0;
    __asm__ volatile(M5OP_INSN(0x40) : "+r"(a0) : "r"(a1) : "memory");
}

static inline void m5_dump_stats(void)
{
    register uint64_t a0 __asm__("a0") = 0;
    register uint64_t a1 __asm__("a1") = 0;
    __asm__ volatile(M5OP_INSN(0x41) : "+r"(a0) : "r"(a1) : "memory");
}

/* Copy len bytes at guest address buf into the HOST file <gem5 outdir>/<name>
 * (gem5 src/sim/pseudo_inst.cc writefile). offset 0 creates/truncates the
 * file; offset > 0 writes into the existing file at that offset. Returns the
 * number of bytes written. A gem5 pseudo-instruction like m5_exit: no
 * semihosting involved. Used by memfs.c to send files the program writes. */
static inline uint64_t m5_write_file(const void *buf, uint64_t len,
                                     uint64_t offset, const char *name)
{
    register uint64_t a0 __asm__("a0") = (uint64_t)buf;
    register uint64_t a1 __asm__("a1") = len;
    register uint64_t a2 __asm__("a2") = offset;
    register uint64_t a3 __asm__("a3") = (uint64_t)name;
    __asm__ volatile("fence iorw, iorw\n" M5OP_INSN(0x4F)
                     : "+r"(a0) : "r"(a1), "r"(a2), "r"(a3) : "memory");
    return a0;
}

#endif
