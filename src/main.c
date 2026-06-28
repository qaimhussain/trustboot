/**
 * @file main.c
 * @brief Embedded Security Demo — FreeRTOS boot application
 *
 * Creates a single FreeRTOS task that prints a boot banner over UART0,
 * then idles. Designed as a minimal skeleton for adding secure boot
 * verification logic.
 */

#include <stdio.h>
#include "FreeRTOS.h"
#include "task.h"
#include "uart.h"

/*-----------------------------------------------------------
 * Firmware metadata
 *----------------------------------------------------------*/
#define FW_VERSION      "0.1.0-dev"
#define FW_TARGET       "MPS2-AN386 (Cortex-M4)"

/*-----------------------------------------------------------
 * Boot task
 *----------------------------------------------------------*/
static void vBootTask(void *pvParameters)
{
    (void)pvParameters;

    uart_puts("\n");
    uart_puts("==============================\n");
    uart_puts("  Firmware boot OK\n");
    uart_puts("  Version: " FW_VERSION "\n");
    uart_puts("  Target:  " FW_TARGET "\n");
    uart_puts("==============================\n");
    uart_puts("\n");

    /*
     * NOTE: Secure boot verification has been moved to the bootloader stage.
     *   - Validate firmware signature
     *   - Check secure boot fuses
     *   - Verify chain of trust
     */

    uart_puts("[boot] System ready. Entering idle.\n");

    /* Task complete — delete self and let idle task run */
    vTaskDelete(NULL);
}

/*-----------------------------------------------------------
 * Main entry point
 *----------------------------------------------------------*/
int main(void)
{
    /* Initialize UART0 for serial output */
    uart_init();

    /* Create the boot task */
    xTaskCreate(
        vBootTask,                      /* Task function          */
        "BootTask",                     /* Name (debug only)      */
        configMINIMAL_STACK_SIZE,       /* Stack depth (words)    */
        NULL,                           /* Parameters             */
        tskIDLE_PRIORITY + 1,           /* Priority               */
        NULL                            /* Task handle (unused)   */
    );

    /* Start the FreeRTOS scheduler — does not return */
    vTaskStartScheduler();

    /* Should never reach here */
    uart_puts("[FATAL] Scheduler exited!\n");
    while (1) {
        __asm volatile ("wfi");
    }

    return 0;
}

/*-----------------------------------------------------------
 * FreeRTOS hooks (required when configUSE_IDLE_HOOK = 0)
 *----------------------------------------------------------*/
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    uart_puts("[FATAL] Stack overflow!\n");
    while (1) { __asm volatile ("bkpt #0"); }
}
