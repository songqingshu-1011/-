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
    ucCurrentPriority = ( uint8_t )( ulCurrentInterrupt & 0x1FFUL );
    configASSERT( ucCurrentPriority >= ucMaxSysCallPriority );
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
