/**
 * @file uart.h
 * @brief CMSDK UART driver for MPS2-AN386 (QEMU)
 */

#ifndef UART_H
#define UART_H

#include <stdint.h>

/**
 * @brief Initialize UART0 for transmit (polling mode).
 */
void uart_init(void);

/**
 * @brief Send a single character over UART0.
 * @param c Character to send.
 */
void uart_putc(char c);

/**
 * @brief Send a null-terminated string over UART0.
 * @param s Pointer to the string.
 */
void uart_puts(const char *s);

#endif /* UART_H */
