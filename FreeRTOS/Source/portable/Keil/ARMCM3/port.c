/*
 * FreeRTOS Kernel V10.5.1
 * Copyright (C) 2021 Amazon.com, Inc. or its affiliates.  All Rights Reserved.
 *
 * port.c for ARMCC v5 (RealView) / Cortex-M3
 * Assembly context-switch routines live in portasm.s (Keil armasm).
 * SPDX-License-Identifier: MIT
 */
#include "FreeRTOS.h"
#include "task.h"

extern void * volatile pxCurrentTCB;

volatile uint32_t ulCriticalNesting = 0xAAAAAAAAUL;   /* global: referenced by portasm.s */

uint8_t ucMaxSysCallPriority = configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY;
const uint32_t ulPortMaxSyscallBASEPRI = configMAX_SYSCALL_INTERRUPT_PRIORITY;

extern void prvPortStartFirstTask( void );
extern void vPortSVCHandler( void );
extern void xPortPendSVHandler( void );

/*-----------------------------------------------------------*/

StackType_t *pxPortInitialiseStack( StackType_t *pxTopOfStack,
                                     TaskFunction_t pxCode,
                                     void *pvParameters )
{
    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) 0x01000000UL;   /* xPSR Thumb bit */
    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) pxCode;         /* PC */
    pxTopOfStack--;
    *pxTopOfStack = ( StackType_t ) 0x00000000UL;   /* LR */
    pxTopOfStack -= 5;                              /* R12 R3 R2 R1 */
    *pxTopOfStack = ( StackType_t ) pvParameters;   /* R0 */
    pxTopOfStack -= 8;                              /* R11..R4 */
    return pxTopOfStack;
}
/*-----------------------------------------------------------*/

void xPortSysTickHandler( void )
{
    portDISABLE_INTERRUPTS();
    {
        if( xTaskIncrementTick() != pdFALSE )
        {
            portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT;
        }
    }
    portENABLE_INTERRUPTS();
}
/*-----------------------------------------------------------*/

void vPortYield( void )
{
    portNVIC_INT_CTRL_REG = portNVIC_PENDSVSET_BIT;
    portMEMORY_BARRIER();
}
/*-----------------------------------------------------------*/

void vPortEnterCritical( void )
{
    portDISABLE_INTERRUPTS();
    ulCriticalNesting++;
}
/*-----------------------------------------------------------*/

void vPortExitCritical( void )
{
    if( ulCriticalNesting > 0UL )
    {
        ulCriticalNesting--;
        if( ulCriticalNesting == 0UL )
        {
            portENABLE_INTERRUPTS();
        }
    }
}
/*-----------------------------------------------------------*/

void vPortSetupTimerInterrupt( void )
{
    portNVIC_SYSTICK_LOAD_REG = ( configCPU_CLOCK_HZ / configTICK_RATE_HZ ) - 1UL;
    portNVIC_SYSTICK_CURRENT_VALUE_REG = 0UL;
    portNVIC_SYSTICK_CTRL_REG = portNVIC_SYSTICK_CLK_BIT |
                                portNVIC_SYSTICK_INT_BIT |
                                portNVIC_SYSTICK_ENABLE_BIT;
}
/*-----------------------------------------------------------*/

void vPortValidateInterruptPriority( void )
{
    uint32_t ulCurrentInterrupt;
    uint8_t  ucCurrentPriority;

    __asm { MRS ulCurrentInterrupt, IPSR }
    ulCurrentInterrupt &= 0x1FFUL;

    /* 仅外部中断(编号>=16)受 FromISR API 约束；系统异常(<=15)无此限制 */
    if( ulCurrentInterrupt >= 16UL )
    {
        /* NVIC IP 寄存器基址 0xE000E400，每个外部中断占 1 字节。
         * 本工程 configPRIO_BITS=4，优先级在字节中左移 4 位存放：
         * USART1 设为数值优先级 5 => IP 字节 = 0x50。 */
        ucCurrentPriority = *( ( volatile uint8_t * )( 0xE000E400UL + ( ulCurrentInterrupt - 16UL ) ) );
        /* 右移 4 位还原为数值优先级后比较；数值 >=5 才允许调用 FromISR API。
         * 校验只读寄存器、不修改 BASEPRI，避免屏蔽泄漏。 */
        configASSERT( ( ucCurrentPriority >> 4 ) >= ucMaxSysCallPriority );
    }
}
/*-----------------------------------------------------------*/

BaseType_t xPortStartScheduler( void )
{
    portNVIC_SYSPRI2_REG |= portNVIC_PENDSV_PRI;
    portNVIC_SYSPRI2_REG |= portNVIC_SYSTICK_PRI;

    vPortSetupTimerInterrupt();

    ulCriticalNesting = 0UL;

    prvPortStartFirstTask();

    return 0;
}
/*-----------------------------------------------------------*/

void vPortEndScheduler( void )
{
    taskDISABLE_INTERRUPTS();
    for( ;; );
}
/*-----------------------------------------------------------*/
