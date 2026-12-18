/* uart8250.h -- gem5's 8250/16550 UART. (Not in the SDK: Metal only
 * has a driver for SiFive's own UART, which has different registers.)
 *
 * Address and interrupt number: gem5 src/dev/riscv/HiFive.py
 *   uart = RiscvUart8250(pio_addr=0x10000000), uart_int_id = 0xA
 * Registers (one byte each): gem5 src/dev/serial/uart8250.cc, 16550 standard.
 */
#ifndef UART8250_H
#define UART8250_H

#include <stdint.h>

#define UART8250_BASE      0x10000000UL
#define UART8250_PLIC_IRQ  10            /* PLIC source number */

#define UART8250_IER_THRI  0x02          /* interrupt when transmitter empty */

void    uart8250_putc(char c);
uint8_t uart8250_read_iir(void);         /* reading IIR acknowledges a TX irq */
void    uart8250_write_ier(uint8_t v);   /* interrupt enable register */

#endif
