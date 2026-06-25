/**
 * @file uart.c
 * @brief CMSDK UART0 polling driver for MPS2-AN386 (QEMU)
 *
 * UART0 base address: 0x40004000
 * Register offsets:
 *   0x00  DATA      — Transmit/Receive data register
 *   0x04  STATE     — Status register (bit 0 = TX Full, bit 1 = RX Full)
 *   0x08  CTRL      — Control register (bit 0 = TX Enable, bit 1 = RX Enable)
 *   0x10  BAUDDIV   — Baud rate divider
 */

#include "uart.h"

/* CMSDK UART0 register structure */
typedef struct {
    volatile uint32_t DATA;       /* Offset 0x00 */
    volatile uint32_t STATE;      /* Offset 0x04 */
    volatile uint32_t CTRL;       /* Offset 0x08 */
    volatile uint32_t INTSTATUS;  /* Offset 0x0C */
    volatile uint32_t BAUDDIV;    /* Offset 0x10 */
} CMSDK_UART_TypeDef;

#define UART0_BASE      (0x40004000UL)
#define UART0           ((CMSDK_UART_TypeDef *)UART0_BASE)

/* STATE register bits */
#define UART_STATE_TXFULL   (1U << 0)
#define UART_STATE_RXFULL   (1U << 1)

/* CTRL register bits */
#define UART_CTRL_TXEN      (1U << 0)
#define UART_CTRL_RXEN      (1U << 1)

/* System clock for MPS2-AN386 (default QEMU) */
#define SYSTEM_CLOCK_HZ     (25000000UL)
#define UART_BAUD_RATE      (115200UL)

void uart_init(void)
{
    /* Set baud rate divider: BAUDDIV = SystemClock / BaudRate */
    UART0->BAUDDIV = SYSTEM_CLOCK_HZ / UART_BAUD_RATE;

    /* Enable transmitter */
    UART0->CTRL = UART_CTRL_TXEN;
}

void uart_putc(char c)
{
    /* Wait until TX buffer is not full */
    while (UART0->STATE & UART_STATE_TXFULL) {
        /* spin */
    }

    /* Write character to data register */
    UART0->DATA = (uint32_t)c;
}

void uart_puts(const char *s)
{
    while (*s) {
        if (*s == '\n') {
            uart_putc('\r');  /* Convert \n to \r\n for terminal */
        }
        uart_putc(*s++);
    }
}
