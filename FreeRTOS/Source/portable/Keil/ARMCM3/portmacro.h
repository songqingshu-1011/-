/*
 * FreeRTOS Kernel V10.5.1
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * portmacro.h for ARMCC v5 (RealView) / Cortex-M3
 * 适配说明：内核官方仅提供 GCC/ARM_CM3 port，其内联汇编为 GAS 语法，
 *           Keil AC5(armcc) 不兼容。本文件按 ARMCC 语法重写，
 *           port.c 同步提供 ARMCC 版本（同目录）。
 * SPDX-License-Identifier: MIT
 */
#ifndef PORTMACRO_H
#define PORTMACRO_H

#include "stdint.h"
#include "stddef.h"

/*---------- 类型定义 ----------*/
#define portCHAR        char
#define portFLOAT       float
#define portDOUBLE      double
#define portLONG        long
#define portSHORT       short
#define portSTACK_TYPE  uint32_t
#define portBASE_TYPE   long

typedef portSTACK_TYPE   StackType_t;
typedef long             BaseType_t;
typedef unsigned long    UBaseType_t;
typedef uint32_t         TickType_t;
#define portMAX_DELAY    ( TickType_t ) 0xffffffffUL

/*---------- 硬件特性 ----------*/
#define portSTACK_GROWTH      ( -1 )
#define portTICK_PERIOD_MS    ( ( TickType_t ) 1000 / configTICK_RATE_HZ )
#define portBYTE_ALIGNMENT    8
#define portNOP()

/*---------- 临界区：用 BASEPRI 屏蔽可屏蔽中断 ----------*/
extern void vPortEnterCritical( void );
extern void vPortExitCritical( void );
#define portDISABLE_INTERRUPTS()   vPortSetBASEPRI( configMAX_SYSCALL_INTERRUPT_PRIORITY )
#define portENABLE_INTERRUPTS()    vPortSetBASEPRI( 0 )
#define portENTER_CRITICAL()       vPortEnterCritical()
#define portEXIT_CRITICAL()        vPortExitCritical()

/* FromISR 临界区：raise 返回进入前的 BASEPRI，退出时原样恢复，避免中断屏蔽泄漏 */
#define portSET_INTERRUPT_MASK_FROM_ISR()          ulPortRaiseBASEPRI()
#define portCLEAR_INTERRUPT_MASK_FROM_ISR( x )     vPortSetBASEPRI( ( x ) )

/*---------- 任务切换 / 调度相关 ----------*/
extern void vPortYield( void );
#define portYIELD()  vPortYield()

/* 从中断中请求上下文切换：设置 PendSV 挂起位 */
#define portYIELD_FROM_ISR( x )  do { if( ( x ) != pdFALSE ) { portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT; } } while( 0 )

/*---------- NVIC / SysTick 寄存器 ----------*/
#define portNVIC_INT_CTRL_REG              ( *( ( volatile uint32_t * ) 0xe000ed04 ) )
#define portNVIC_PENDSVSET_BIT             ( 1UL << 28UL )
#define portNVIC_SYSPRI2_REG               ( *( ( volatile uint32_t * ) 0xe000ed20 ) )
#define portNVIC_PENDSV_PRI                ( ( ( uint32_t ) configKERNEL_INTERRUPT_PRIORITY ) << 16UL )
#define portNVIC_SYSTICK_PRI               ( ( ( uint32_t ) configKERNEL_INTERRUPT_PRIORITY ) << 24UL )
#define portNVIC_SYSTICK_CTRL_REG          ( *( ( volatile uint32_t * ) 0xe000e010 ) )
#define portNVIC_SYSTICK_LOAD_REG          ( *( ( volatile uint32_t * ) 0xe000e014 ) )
#define portNVIC_SYSTICK_CURRENT_VALUE_REG ( *( ( volatile uint32_t * ) 0xe000e018 ) )
#define portNVIC_SYSTICK_CLK_BIT           ( 1UL << 2UL )
#define portNVIC_SYSTICK_INT_BIT           ( 1UL << 1UL )
#define portNVIC_SYSTICK_ENABLE_BIT        ( 1UL << 0UL )

/* 可调用 FreeRTOS API 的最高中断优先级（数值），供优先级校验 */
extern uint8_t ucMaxSysCallPriority;

/*---------- BASEPRI 操作（ARMCC 内联汇编） ----------*/
static __forceinline void vPortSetBASEPRI( uint32_t ulBASEPRI )
{
    __asm
    {
        msr basepri, ulBASEPRI
    }
}

static __forceinline uint32_t ulPortRaiseBASEPRI( void )
{
    uint32_t ulReturn, ulOriginalBASEPRI;
    uint32_t ulNewBASEPRI = configMAX_SYSCALL_INTERRUPT_PRIORITY;

    __asm
    {
        mrs ulOriginalBASEPRI, basepri
        msr basepri, ulNewBASEPRI
        mov ulReturn, ulOriginalBASEPRI
    }
    return ulReturn;
}

static __forceinline void vPortRaiseBASEPRI( void )
{
    uint32_t ulNewBASEPRI = configMAX_SYSCALL_INTERRUPT_PRIORITY;
    __asm
    {
        msr basepri, ulNewBASEPRI
        dsb
        isb
    }
}

static __forceinline void vPortClearBASEPRIFromISR( void )
{
    __asm
    {
        msr basepri, #0
    }
}

/*---------- 中断嵌套判断 ----------*/
static __forceinline BaseType_t xPortIsInsideInterrupt( void )
{
    uint32_t ulCurrentInterrupt;
    BaseType_t xReturn;

    __asm
    {
        mrs ulCurrentInterrupt, ipsr
    }

    if( ulCurrentInterrupt == 0 )
    {
        xReturn = pdFALSE;
    }
    else
    {
        xReturn = pdTRUE;
    }
    return xReturn;
}

/*
 * 【关键修复】旧写法 configASSERT((ulPortRaiseBASEPRI()==0)||...) 有严重副作用：
 *   ulPortRaiseBASEPRI() 会把 BASEPRI 抬到 configMAX_SYSCALL_INTERRUPT_PRIORITY(0x50)
 *   却不恢复。串口中断调用 xQueueSendFromISR 触发本宏后，BASEPRI 永久停在 0x50，
 *   屏蔽 SysTick/PendSV/USART1，调度器冻结 —— 表现为"发1发不上去"。
 *   改为调用 port.c 中无副作用的校验函数，只判断、不改 BASEPRI。
 */
extern void vPortValidateInterruptPriority( void );
#define portASSERT_IF_INTERRUPT_PRIORITY_INVALID()  vPortValidateInterruptPriority()

/*---------- 前导零计数（优化选任务用，本工程 configUSE_PORT_OPTIMISED_TASK_SELECTION=0，保留接口） ----------*/
#define portGET_HIGHEST_PRIORITY( uxTopPriority, uxReadyPriorities )  uxTopPriority = ( 31UL - ( uint32_t ) __clz( uxReadyPriorities ) )

/*---------- 内存屏障 ----------*/
#define portMEMORY_BARRIER()  __asm { dsb }

/*---------- 任务函数定义宏（ARMCC 兼容） ----------*/
#define portTASK_FUNCTION_PROTO( vFunction, pvParameters )  void vFunction( void *pvParameters )
#define portTASK_FUNCTION( vFunction, pvParameters )        void vFunction( void *pvParameters )

/*---------- 中断服务函数映射（在 port.c 中定义） ----------*/
void xPortPendSVHandler( void );
void xPortSysTickHandler( void );
void vPortSVCHandler( void );

#endif /* PORTMACRO_H */
