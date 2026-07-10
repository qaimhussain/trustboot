/*
 * Firmware linker script — MPS2-AN386 (Cortex-M4) — QEMU
 *
 * For SECURE BOOT mode: firmware is loaded at 0x00010200
 * (after the 512-byte signed image header at 0x00010000).
 *
 * The bootloader verifies the firmware signature and jumps
 * to the firmware's Reset_Handler at 0x10200.
 *
 * Memory:
 *   FLASH: 0x00010200, ~4 MB (firmware code + rodata + data LMA)
 *   RAM:   0x20000000, 4 MB  (firmware data + bss + heap + stack)
 *
 * For STANDALONE mode (no bootloader), use linker.ld instead.
 */

ENTRY(Reset_Handler)

_estack = ORIGIN(RAM) + LENGTH(RAM);

MEMORY
{
    /* Firmware starts after the 512-byte signed image header */
    FLASH (rx)  : ORIGIN = 0x00010200, LENGTH = 4M - 64K - 512
    RAM   (rwx) : ORIGIN = 0x20000000, LENGTH = 4M
}

SECTIONS
{
    .isr_vector :
    {
        . = ALIGN(4);
        KEEP(*(.isr_vector))
        . = ALIGN(4);
    } > FLASH

    .text :
    {
        . = ALIGN(4);
        *(.text)
        *(.text*)
        *(.glue_7)
        *(.glue_7t)
        . = ALIGN(4);
        _etext = .;
    } > FLASH

    .rodata :
    {
        . = ALIGN(4);
        *(.rodata)
        *(.rodata*)
        . = ALIGN(4);
    } > FLASH

    _sidata = LOADADDR(.data);

    .data :
    {
        . = ALIGN(4);
        _sdata = .;
        *(.data)
        *(.data*)
        . = ALIGN(4);
        _edata = .;
    } > RAM AT > FLASH

    .bss :
    {
        . = ALIGN(4);
        _sbss = .;
        __bss_start__ = _sbss;
        *(.bss)
        *(.bss*)
        *(COMMON)
        . = ALIGN(4);
        _ebss = .;
        __bss_end__ = _ebss;
    } > RAM

    ._heap :
    {
        . = ALIGN(8);
        _heap_start = .;
        . = ALIGN(8);
    } > RAM

    .ARM.attributes 0 : { *(.ARM.attributes) }
}
