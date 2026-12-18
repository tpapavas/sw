/* ========================================================================
 * Our file (not from the SDK).
 *
 * Minimal driver for gem5's 8250/16550 UART (src/dev/serial/uart8250.cc).
 * Metal has no 8250 driver (its sifive_uart0.c drives SiFive's own UART,
 * which has different registers), so this replaces metal_tty_putc().
 *
 * Registers (one byte each, at UART8250_BASE + offset):
 *   0 THR  write: transmit this byte
 *   1 IER  interrupt enable: bit 0 = "data received", bit 1 = "transmitter empty"
 *   2 IIR  read: which interrupt is pending (reading it acknowledges a TX one)
 *   5 LSR  line status: bit 5 = transmitter ready for the next byte
 * gem5's UART sends bytes to the "terminal" (m5out/system.platform.terminal).
 * It needs no baud-rate set-up and is always ready, but we still check LSR,
 * as real hardware requires.
 * ======================================================================== */
#include <stdint.h>

#include "uart8250.h"

#define UART_REG(off) (*(volatile uint8_t *)(UART8250_BASE + (off)))
#define UART_THR 0
#define UART_IER 1
#define UART_IIR 2
#define UART_LSR 5
#define UART_LSR_THRE 0x20

void uart8250_putc(char c)
{
    while ((UART_REG(UART_LSR) & UART_LSR_THRE) == 0)
        ;
    UART_REG(UART_THR) = (uint8_t)c;
}

uint8_t uart8250_read_iir(void) { return UART_REG(UART_IIR); }

void uart8250_write_ier(uint8_t v) { UART_REG(UART_IER) = v; }
