/**
 * @file startup.c
 * @brief Cortex-M4 vector table and Reset_Handler for MPS2-AN386 (QEMU)
 *
 * This file provides:
 *   - The initial vector table placed at address 0x00000000
 *   - Reset_Handler that initializes .data and .bss, then calls main()
 *   - Default stubs for all exception/interrupt handlers
 *   - Routing of SVC, PendSV, SysTick to FreeRTOS port handlers
 */

#include <stdint.h>

/*--------------------------------------------------------------------------
 * Linker-exported symbols
 *------------------------------------------------------------------------*/
extern uint32_t _estack;     /* Top of stack (initial SP)                  */
extern uint32_t _sidata;     /* Load address of .data in FLASH             */
extern uint32_t _sdata;      /* Start of .data in RAM                      */
extern uint32_t _edata;      /* End of .data in RAM                        */
extern uint32_t _sbss;       /* Start of .bss                              */
extern uint32_t _ebss;       /* End of .bss                                */

/*--------------------------------------------------------------------------
 * Prototypes
 *------------------------------------------------------------------------*/
void Reset_Handler(void);
void Default_Handler(void);
extern int main(void);

/* FreeRTOS port handlers (defined in port.c) */
extern void vPortSVCHandler(void);
extern void xPortPendSVHandler(void);
extern void xPortSysTickHandler(void);

/*--------------------------------------------------------------------------
 * Default (weak) exception handlers — can be overridden per-handler
 *------------------------------------------------------------------------*/
void NMI_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Default_Handler")));

/*--------------------------------------------------------------------------
 * Vector table — placed at 0x00000000 via .isr_vector section
 *------------------------------------------------------------------------*/
__attribute__((section(".isr_vector"), used))
void (* const vector_table[])(void) = {
    (void (*)(void))((uint32_t)&_estack),  /*  0: Initial Stack Pointer    */
    Reset_Handler,                          /*  1: Reset                    */
    NMI_Handler,                            /*  2: NMI                      */
    HardFault_Handler,                      /*  3: Hard Fault               */
    MemManage_Handler,                      /*  4: Memory Management Fault  */
    BusFault_Handler,                       /*  5: Bus Fault                */
    UsageFault_Handler,                     /*  6: Usage Fault              */
    0, 0, 0, 0,                             /*  7-10: Reserved              */
    vPortSVCHandler,                        /* 11: SVCall (FreeRTOS)        */
    DebugMon_Handler,                       /* 12: Debug Monitor            */
    0,                                      /* 13: Reserved                 */
    xPortPendSVHandler,                     /* 14: PendSV (FreeRTOS)        */
    xPortSysTickHandler,                    /* 15: SysTick (FreeRTOS)       */
    /* IRQ 0..239 — add more as needed */
};

/*--------------------------------------------------------------------------
 * Reset_Handler — system entry point
 *------------------------------------------------------------------------*/
void Reset_Handler(void)
{
    uint32_t *src, *dst;

    /* Copy .data section from FLASH (LMA) to RAM (VMA) */
    src = &_sidata;
    dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* Zero-fill .bss */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    /* Call application entry point */
    main();

    /* Should never return — hang if it does */
    while (1) {
        __asm volatile ("wfi");
    }
}

/*--------------------------------------------------------------------------
 * Default_Handler — catch-all for unhandled exceptions
 *------------------------------------------------------------------------*/
void Default_Handler(void)
{
    while (1) {
        __asm volatile ("wfi");
    }
}
