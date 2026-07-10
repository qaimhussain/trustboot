/**
 * @file boot_startup.c
 * @brief Bootloader vector table and Reset_Handler for MPS2-AN386
 *
 * Bare-metal startup — no FreeRTOS. All exception handlers point
 * to Default_Handler (infinite loop).
 */

#include <stdint.h>

/*--------------------------------------------------------------------------
 * Linker-exported symbols
 *------------------------------------------------------------------------*/
extern uint32_t _estack;
extern uint32_t _sidata;
extern uint32_t _sdata;
extern uint32_t _edata;
extern uint32_t _sbss;
extern uint32_t _ebss;

/*--------------------------------------------------------------------------
 * Prototypes
 *------------------------------------------------------------------------*/
void Reset_Handler(void);
void Default_Handler(void);
extern int main(void);

/*--------------------------------------------------------------------------
 * Weak aliases — all exceptions go to Default_Handler
 *------------------------------------------------------------------------*/
void NMI_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void HardFault_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void MemManage_Handler(void)    __attribute__((weak, alias("Default_Handler")));
void BusFault_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void UsageFault_Handler(void)   __attribute__((weak, alias("Default_Handler")));
void SVC_Handler(void)          __attribute__((weak, alias("Default_Handler")));
void DebugMon_Handler(void)     __attribute__((weak, alias("Default_Handler")));
void PendSV_Handler(void)       __attribute__((weak, alias("Default_Handler")));
void SysTick_Handler(void)      __attribute__((weak, alias("Default_Handler")));

/*--------------------------------------------------------------------------
 * Vector table — placed at 0x00000000
 *------------------------------------------------------------------------*/
__attribute__((section(".isr_vector"), used))
void (* const vector_table[])(void) = {
    (void (*)(void))((uint32_t)&_estack),  /*  0: Initial SP           */
    Reset_Handler,                          /*  1: Reset                */
    NMI_Handler,                            /*  2: NMI                  */
    HardFault_Handler,                      /*  3: Hard Fault           */
    MemManage_Handler,                      /*  4: Memory Mgmt Fault    */
    BusFault_Handler,                       /*  5: Bus Fault            */
    UsageFault_Handler,                     /*  6: Usage Fault          */
    0, 0, 0, 0,                             /*  7-10: Reserved          */
    SVC_Handler,                            /* 11: SVCall               */
    DebugMon_Handler,                       /* 12: Debug Monitor        */
    0,                                      /* 13: Reserved             */
    PendSV_Handler,                         /* 14: PendSV               */
    SysTick_Handler,                        /* 15: SysTick              */
};

/*--------------------------------------------------------------------------
 * Reset_Handler — bootloader entry point
 *------------------------------------------------------------------------*/
void Reset_Handler(void)
{
    uint32_t *src, *dst;

    /* Copy .data from FLASH to RAM */
    src = &_sidata;
    dst = &_sdata;
    while (dst < &_edata) {
        *dst++ = *src++;
    }

    /* Zero .bss */
    dst = &_sbss;
    while (dst < &_ebss) {
        *dst++ = 0;
    }

    main();

    while (1) {
        __asm volatile ("wfi");
    }
}

/*--------------------------------------------------------------------------
 * Default_Handler — catch-all
 *------------------------------------------------------------------------*/
void Default_Handler(void)
{
    while (1) {
        __asm volatile ("wfi");
    }
}
