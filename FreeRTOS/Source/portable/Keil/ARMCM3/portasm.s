; FreeRTOS Kernel V10.5.1 - Cortex-M3 port for Keil armasm
; SPDX-License-Identifier: MIT

        AREA    |.text|, CODE, READONLY, ALIGN=2
        THUMB
        REQUIRE8
        PRESERVE8

; -----------------------------------------------------------
        EXPORT  prvPortStartFirstTask
prvPortStartFirstTask
        LDR   r0, =0xE000ED08
        LDR   r0, [r0]
        LDR   r0, [r0]
        MSR   msp, r0
        CPSIE i
        CPSIE f
        DSB
        ISB
        SVC   #0
        NOP
        ALIGN

; -----------------------------------------------------------
        IMPORT  pxCurrentTCB
        EXPORT  vPortSVCHandler
vPortSVCHandler
        LDR   r3, =pxCurrentTCB
        LDR   r1, [r3]
        LDR   r0, [r1]
        LDMIA r0!, {r4-r11}
        MSR   psp, r0
        ISB
        MOV   r0, #0
        MSR   basepri, r0
        ORR   r14, r14, #0xD
        BX    r14
        ALIGN

; -----------------------------------------------------------
        IMPORT  pxCurrentTCB
        IMPORT  vTaskSwitchContext
        IMPORT  ulCriticalNesting
        IMPORT  ulPortMaxSyscallBASEPRI
        EXPORT  xPortPendSVHandler
xPortPendSVHandler
        MRS   r0, psp
        DSB
        LDR   r3, =ulPortMaxSyscallBASEPRI
        LDR   r3, [r3]
        MSR   basepri, r3
        LDR   r1, =pxCurrentTCB
        LDR   r2, [r1]
        STMDB r0!, {r4-r11}
        LDR   r3, =ulCriticalNesting
        LDR   r4, [r3]
        STMDB r0!, {r4}
        STR   r0, [r2]
        PUSH  {r0-r3, r12, lr}
        BL    vTaskSwitchContext
        POP   {r0-r3, r12, lr}
        LDR   r1, =pxCurrentTCB
        LDR   r2, [r1]
        LDR   r0, [r2]
        LDR   r3, =ulCriticalNesting
        LDMIA r0!, {r4}
        STR   r4, [r3]
        LDMIA r0!, {r4-r11}
        MSR   psp, r0
        ISB
        MOV   r0, #0
        MSR   basepri, r0
        BX    r14
        ALIGN

        END
