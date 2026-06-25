/**
 * @file FreeRTOSConfig.h
 * @brief FreeRTOS kernel configuration for MPS2-AN386 (Cortex-M4, QEMU)
 *
 * Minimal configuration — only essential features enabled.
 * Designed for a security demo firmware; unused features disabled
 * to reduce code size and attack surface.
 */

#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

/*-----------------------------------------------------------
 * Application-specific definitions
 *----------------------------------------------------------*/

/* Scheduler */
#define configUSE_PREEMPTION                    1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0
#define configUSE_TICKLESS_IDLE                 0

/* Clock */
#define configCPU_CLOCK_HZ                      (25000000UL)  /* MPS2-AN386 default */
#define configTICK_RATE_HZ                      ((TickType_t)1000)

/* Memory */
#define configMINIMAL_STACK_SIZE                ((uint16_t)256)
#define configTOTAL_HEAP_SIZE                   ((size_t)(16 * 1024))
#define configMAX_TASK_NAME_LEN                 16
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1

/* Task */
#define configMAX_PRIORITIES                    5
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1
#define configUSE_TASK_NOTIFICATIONS            1

/* Synchronization — disabled for minimal build */
#define configUSE_MUTEXES                       0
#define configUSE_RECURSIVE_MUTEXES             0
#define configUSE_COUNTING_SEMAPHORES           0
#define configQUEUE_REGISTRY_SIZE               0

/* Timers — disabled */
#define configUSE_TIMERS                        0
#define configTIMER_TASK_PRIORITY               2
#define configTIMER_QUEUE_LENGTH                5
#define configTIMER_TASK_STACK_DEPTH            configMINIMAL_STACK_SIZE

/* Co-routines — disabled */
#define configUSE_CO_ROUTINES                   0
#define configMAX_CO_ROUTINE_PRIORITIES         1

/* Runtime stats — disabled */
#define configGENERATE_RUN_TIME_STATS           0
#define configUSE_TRACE_FACILITY                0
#define configUSE_STATS_FORMATTING_FUNCTIONS    0

/* Hook functions */
#define configCHECK_FOR_STACK_OVERFLOW          0
#define configUSE_MALLOC_FAILED_HOOK            0

/*-----------------------------------------------------------
 * Cortex-M4 NVIC / interrupt configuration
 *
 * The MPS2-AN386 (Cortex-M4) implements 3 priority bits.
 * FreeRTOS requires the lowest priority for the kernel
 * interrupts (PendSV, SysTick).
 *----------------------------------------------------------*/
#ifdef __NVIC_PRIO_BITS
    #define configPRIO_BITS __NVIC_PRIO_BITS
#else
    #define configPRIO_BITS 3  /* MPS2-AN386 uses 3 priority bits */
#endif

/* Lowest priority = (2^PRIO_BITS - 1) shifted to the MSBs of the 8-bit field */
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         ((1U << configPRIO_BITS) - 1)
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    2

#define configKERNEL_INTERRUPT_PRIORITY \
    (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
    (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/*-----------------------------------------------------------
 * Optional: assert macro for debugging
 *----------------------------------------------------------*/
#define configASSERT(x) do { if (!(x)) { __asm volatile("bkpt #0"); for(;;); } } while(0)

/*-----------------------------------------------------------
 * FreeRTOS API function inclusion
 * Set to 1 to include, 0 to exclude
 *----------------------------------------------------------*/
#define INCLUDE_vTaskPrioritySet                0
#define INCLUDE_uxTaskPriorityGet               0
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskSuspend                    0
#define INCLUDE_xResumeFromISR                  0
#define INCLUDE_vTaskDelayUntil                 0
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_xTaskGetSchedulerState          0
#define INCLUDE_xTaskGetCurrentTaskHandle       0

#endif /* FREERTOS_CONFIG_H */
