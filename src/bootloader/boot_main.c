/**
 * @file boot_main.c
 * @brief Secure bootloader — ECDSA P-256 firmware signature verification
 *
 * Boot sequence:
 *   1. Initialize UART0
 *   2. Read signed firmware image header from 0x10000
 *   3. Validate header magic
 *   4. Compute SHA-256 hash of firmware binary at 0x10200
 *   5. Verify ECDSA P-256 signature using hardcoded public key
 *   6. If valid: set VTOR, MSP, jump to firmware Reset_Handler
 *   7. If invalid: halt with error message
 *
 * Crypto stack:
 *   - micro-ecc (uECC) for ECDSA P-256 verification
 *   - Custom minimal SHA-256 (FIPS 180-4)
 */

#include <stdint.h>
#include <string.h>
#include "uart.h"
#include "uECC.h"
#include "sha256.h"
#include "pubkey.h"

/*--------------------------------------------------------------------------
 * Signed firmware image layout in flash
 *
 *   0x00010000  ┌─────────────────────────┐
 *               │  signed_fw_header_t     │  512 bytes
 *               │  (magic, size, sig)     │
 *   0x00010200  ├─────────────────────────┤
 *               │  Firmware binary        │  fw_size bytes
 *               │  (vector table + code)  │
 *               └─────────────────────────┘
 *------------------------------------------------------------------------*/

#define SIGNED_FW_ADDR      0x00010000U
#define FW_CODE_ADDR        0x00010200U   /* SIGNED_FW_ADDR + 512 */
#define FW_HEADER_SIZE      512U
#define FW_HDR_MAGIC        0x474D4953U   /* "SIMG" in little-endian */
#define FW_SIG_SIZE         64U           /* ECDSA P-256 raw (r||s) */

/* SCB->VTOR register address */
#define SCB_VTOR            (*(volatile uint32_t *)0xE000ED08U)

/* SysTick registers */
#define SYSTICK_CTRL        (*(volatile uint32_t *)0xE000E010U)
#define SYSTICK_LOAD        (*(volatile uint32_t *)0xE000E014U)
#define SYSTICK_VAL         (*(volatile uint32_t *)0xE000E018U)

typedef struct __attribute__((packed)) {
    uint32_t magic;             /* FW_HDR_MAGIC */
    uint32_t header_version;    /* 1 */
    uint32_t fw_size;           /* firmware binary size in bytes */
    uint32_t sig_size;          /* 64 */
    uint8_t  signature[64];     /* ECDSA P-256 raw (r || s) */
    uint8_t  reserved[432];     /* pad to 512 bytes */
} signed_fw_header_t;

/*--------------------------------------------------------------------------
 * Helper: print a uint32_t as hex
 *------------------------------------------------------------------------*/
static void print_hex32(uint32_t val)
{
    const char hex[] = "0123456789ABCDEF";
    char buf[11];
    buf[0] = '0';
    buf[1] = 'x';
    for (int i = 7; i >= 0; i--) {
        buf[9 - i] = hex[(val >> (i * 4)) & 0xF];
    }
    buf[10] = '\0';
    uart_puts(buf);
}

/*--------------------------------------------------------------------------
 * Helper: print a decimal number
 *------------------------------------------------------------------------*/
static void print_dec(uint32_t val)
{
    char buf[12];
    int i = 0;

    if (val == 0) {
        uart_putc('0');
        return;
    }

    while (val > 0) {
        buf[i++] = '0' + (val % 10);
        val /= 10;
    }

    /* Reverse */
    for (int j = i - 1; j >= 0; j--) {
        uart_putc(buf[j]);
    }
}

/*--------------------------------------------------------------------------
 * Verify firmware signature
 *
 * Returns 1 if valid, 0 if invalid.
 *------------------------------------------------------------------------*/
static int verify_firmware(void)
{
    const volatile signed_fw_header_t *hdr =
        (const volatile signed_fw_header_t *)SIGNED_FW_ADDR;

    uart_puts("[BOOTLOADER] Reading firmware image header...\n");

    /* Check magic */
    uint32_t magic = hdr->magic;
    uart_puts("[BOOTLOADER]   Magic:    ");
    if (magic == FW_HDR_MAGIC) {
        uart_puts("OK (");
        print_hex32(magic);
        uart_puts(")\n");
    } else {
        uart_puts("BAD (");
        print_hex32(magic);
        uart_puts(") expected ");
        print_hex32(FW_HDR_MAGIC);
        uart_puts("\n");
        return 0;
    }

    /* Read firmware size */
    uint32_t fw_size = hdr->fw_size;
    uart_puts("[BOOTLOADER]   FW size:  ");
    print_dec(fw_size);
    uart_puts(" bytes\n");

    /* Sanity check */
    if (fw_size == 0 || fw_size > (4U * 1024U * 1024U)) {
        uart_puts("[BOOTLOADER]   ERROR: Invalid firmware size\n");
        return 0;
    }

    /* Read signature size */
    uint32_t sig_size = hdr->sig_size;
    uart_puts("[BOOTLOADER]   Sig size: ");
    print_dec(sig_size);
    uart_puts(" bytes\n");

    if (sig_size != FW_SIG_SIZE) {
        uart_puts("[BOOTLOADER]   ERROR: Unexpected signature size\n");
        return 0;
    }

    /* Copy signature from header (volatile → local) */
    uint8_t signature[FW_SIG_SIZE];
    for (uint32_t i = 0; i < FW_SIG_SIZE; i++) {
        signature[i] = hdr->signature[i];
    }

    /* Compute SHA-256 hash of firmware binary */
    uart_puts("[BOOTLOADER] Computing SHA-256 hash...\n");

    const uint8_t *fw_data = (const uint8_t *)FW_CODE_ADDR;
    uint8_t hash[SHA256_DIGEST_SIZE];

    sha256_hash(fw_data, fw_size, hash);

    /* Verify ECDSA P-256 signature */
    uart_puts("[BOOTLOADER] Verifying ECDSA P-256 signature...\n");

    const struct uECC_Curve_t *curve = uECC_secp256r1();
    int result = uECC_verify(ecdsa_public_key, hash, SHA256_DIGEST_SIZE,
                             signature, curve);

    return result;
}

/*--------------------------------------------------------------------------
 * Jump to firmware
 *
 * Reads initial SP and Reset_Handler from the firmware's vector table
 * at FW_CODE_ADDR, relocates VTOR, sets MSP, and branches.
 *------------------------------------------------------------------------*/
static void __attribute__((noreturn)) jump_to_firmware(void)
{
    uint32_t *fw_vector = (uint32_t *)FW_CODE_ADDR;
    uint32_t fw_sp    = fw_vector[0];   /* Initial Stack Pointer */
    uint32_t fw_reset = fw_vector[1];   /* Reset_Handler address */

    /* Disable interrupts during transition */
    __asm volatile ("cpsid i");

    /* Disable SysTick */
    SYSTICK_CTRL = 0;
    SYSTICK_LOAD = 0;
    SYSTICK_VAL  = 0;

    /* Relocate vector table to firmware */
    SCB_VTOR = FW_CODE_ADDR;

    /* Memory barriers */
    __asm volatile ("dsb" ::: "memory");
    __asm volatile ("isb");

    /* Set MSP to firmware's initial SP and jump to Reset_Handler */
    __asm volatile (
        "msr msp, %0   \n"
        "bx  %1        \n"
        :
        : "r" (fw_sp), "r" (fw_reset)
        : "memory"
    );

    /* Unreachable */
    __builtin_unreachable();
}

/*--------------------------------------------------------------------------
 * Bootloader main
 *------------------------------------------------------------------------*/
int main(void)
{
    uart_init();

    uart_puts("\n");
    uart_puts("[BOOTLOADER] ==============================\n");
    uart_puts("[BOOTLOADER]   Secure Boot v1.0\n");
    uart_puts("[BOOTLOADER]   ECDSA P-256 + SHA-256\n");
    uart_puts("[BOOTLOADER] ==============================\n");

    int valid = verify_firmware();

    if (valid) {
        uart_puts("[BOOTLOADER] Signature VALID - booting firmware\n");
        uart_puts("[BOOTLOADER] ==============================\n");
        uart_puts("\n");

        jump_to_firmware();
        /* Does not return */
    } else {
        uart_puts("[BOOTLOADER] Signature INVALID - halting\n");
        uart_puts("[BOOTLOADER] !! SECURE BOOT FAILED !!\n");
        uart_puts("[BOOTLOADER] ==============================\n");

        /* Halt — do not boot untrusted firmware */
        while (1) {
            __asm volatile ("wfi");
        }
    }

    return 0; /* Unreachable */
}
