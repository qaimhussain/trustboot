/**
 * @file syscalls.c
 * @brief Minimal newlib system call stubs for bare-metal ARM
 *
 * Provides the stubs required by the newlib C library so that
 * basic libc functions (printf, etc.) can link. _write redirects
 * stdout/stderr to UART0.
 */

#include <sys/stat.h>
#include <sys/types.h>
#include <errno.h>
#include <stdint.h>

#include "uart.h"

/* Heap boundaries — defined by linker script */
extern uint32_t _ebss;          /* End of BSS = start of heap area */
extern uint32_t _estack;        /* Top of RAM */

static uint8_t *heap_ptr = (uint8_t *)&_ebss;

/**
 * @brief Increase program heap space.
 */
void *_sbrk(int incr)
{
    uint8_t *prev = heap_ptr;
    uint8_t *new_ptr = heap_ptr + incr;

    if (new_ptr >= (uint8_t *)&_estack) {
        errno = ENOMEM;
        return (void *)-1;
    }

    heap_ptr = new_ptr;
    return (void *)prev;
}

/**
 * @brief Write to a file descriptor. Redirects fd 1 (stdout) and fd 2 (stderr)
 *        to UART0.
 */
int _write(int fd, const char *buf, int len)
{
    if (fd == 1 || fd == 2) {
        for (int i = 0; i < len; i++) {
            if (buf[i] == '\n') {
                uart_putc('\r');
            }
            uart_putc(buf[i]);
        }
        return len;
    }
    errno = EBADF;
    return -1;
}

/**
 * @brief Read from a file descriptor — not supported.
 */
int _read(int fd, char *buf, int len)
{
    (void)fd; (void)buf; (void)len;
    return 0;
}

/**
 * @brief Close a file descriptor — not supported.
 */
int _close(int fd)
{
    (void)fd;
    return -1;
}

/**
 * @brief Status of an open file — reports character device.
 */
int _fstat(int fd, struct stat *st)
{
    (void)fd;
    st->st_mode = S_IFCHR;
    return 0;
}

/**
 * @brief Query whether fd refers to a terminal.
 */
int _isatty(int fd)
{
    (void)fd;
    return 1;
}

/**
 * @brief Seek within a file — not supported.
 */
int _lseek(int fd, int offset, int whence)
{
    (void)fd; (void)offset; (void)whence;
    return 0;
}

/**
 * @brief Terminate the process.
 */
void _exit(int status)
{
    (void)status;
    while (1) {
        __asm volatile ("wfi");
    }
}

/**
 * @brief Send a signal — not supported.
 */
int _kill(int pid, int sig)
{
    (void)pid; (void)sig;
    errno = EINVAL;
    return -1;
}

/**
 * @brief Get process ID — always returns 1.
 */
int _getpid(void)
{
    return 1;
}
