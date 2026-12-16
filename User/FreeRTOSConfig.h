/*
 * FreeRTOSConfig.h  ——  FreeRTOS 内核配置文件（STM32F103 / Cortex-M3）
 * ============================================================
 * 【组件来源 / 协议声明】
 *   FreeRTOS Kernel V10.5.1 (c) Amazon.com, Inc. or its affiliates.
 *   MIT License（SPDX: MIT），可商用，分发时保留版权声明（见 FreeRTOS/LICENSE）。
 *
 * 【本次需求对应的默认配置】
 *   - 固定优先级 + 抢占式调度        configUSE_PREEMPTION = 1
 *   - 同优先级时间片轮转              configUSE_TIME_SLICING = 1
 *   - SysTick 作为时间基准            由 port.c/portasm.s 接管 SysTick_Handler
 *   - 默认时间片 10ms                 configTICK_RATE_HZ = 100
 *   - 所有业务子任务相同优先级        APP_TASK_PRIO_BUSINESS（见 app_task.h）
 *
 * 【关键改动点】裸机 bsp_dht11.c 的 SysTick_Handler 必须删除，否则与内核冲突。
 * 【注意】用于 #if 判断的宏一律用纯数字（不带 (Type) 强制转换），
 *        否则 armcc 预处理会报 configMAX_PRIORITIES 未定义。
 */
#ifndef FREERTOS_CONFIG_H
#define FREERTOS_CONFIG_H

#include "stm32f10x.h"

/* ---------- 调度策略：抢占式 + 时间片轮转 ---------- */
#define configUSE_PREEMPTION                    1
#define configUSE_TIME_SLICING                  1
#define configUSE_PORT_OPTIMISED_TASK_SELECTION 0
#define configUSE_TICKLESS_IDLE                 0
#define configUSE_16_BIT_TICKS                  0
#define configIDLE_SHOULD_YIELD                 1

/* ---------- 内核功能 ---------- */
#define configUSE_MUTEXES                       1
#define configUSE_RECURSIVE_MUTEXES             1
#define configUSE_COUNTING_SEMAPHORES           1
#define configUSE_TASK_NOTIFICATIONS            1
#define configUSE_QUEUE_SETS                    0
#define configUSE_APPLICATION_TASK_TAG          0

/* ---------- 时钟与内存 ---------- */
#define configTICK_RATE_HZ                      100
#define configCPU_CLOCK_HZ                      72000000UL
#define configMAX_PRIORITIES                    6
#define configMINIMAL_STACK_SIZE                128
#define configMAX_TASK_NAME_LEN                 16
#define configTOTAL_HEAP_SIZE                   (20 * 1024)
#define configSUPPORT_STATIC_ALLOCATION         0
#define configSUPPORT_DYNAMIC_ALLOCATION        1
#define configUSE_NEWLIB_REENTRANT              0
#define configQUEUE_REGISTRY_SIZE               0

/* ---------- 必须启用的 API（V10.5.1 默认全为 0） ---------- */
#define INCLUDE_vTaskDelete                     1
#define INCLUDE_vTaskDelay                      1
#define INCLUDE_vTaskSuspend                    1
#define INCLUDE_xTaskDelayUntil                 1
#define INCLUDE_xTaskGetHandle                  1
#define INCLUDE_xTaskGetSchedulerState          1
#define INCLUDE_uxTaskGetStackHighWaterMark     1
#define INCLUDE_xTaskGetCurrentTaskHandle       1

/* ---------- Cortex-M3 中断优先级（4 位，共 16 级） ---------- */
/* FromISR API 要求中断数值优先级 >= 5，串口中断已改为 5 */
#define configPRIO_BITS                         4
#define configLIBRARY_LOWEST_INTERRUPT_PRIORITY         15
#define configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY    5
#define configKERNEL_INTERRUPT_PRIORITY \
        (configLIBRARY_LOWEST_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))
#define configMAX_SYSCALL_INTERRUPT_PRIORITY \
        (configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY << (8 - configPRIO_BITS))

/* ---------- 调试辅助 ---------- */
#define configASSERT(x)  if ((x) == 0) { taskDISABLE_INTERRUPTS(); for (;;); }
#define configCHECK_FOR_STACK_OVERFLOW          2
#define configUSE_MALLOC_FAILED_HOOK            1
#define configUSE_IDLE_HOOK                     0
#define configUSE_TICK_HOOK                     0

/* ---------- 内核中断向量映射（port.c 定义对应函数） ---------- */
#define vPortSVCHandler        SVC_Handler
#define xPortPendSVHandler     PendSV_Handler
#define xPortSysTickHandler    SysTick_Handler

#endif /* FREERTOS_CONFIG_H */
