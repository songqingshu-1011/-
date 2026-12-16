; FreeRTOS Kernel V10.5.1 - Cortex-M3 port assembly for Keil armasm
; SPDX-License-Identifier: MIT
;
; 【2026-12-16 关键修复】
;   旧版 PendSV 错误地把 ulCriticalNesting 压入/弹出任务栈（9 个 word），
;   但 pxPortInitialiseStack() 只按 8 个 word(r4-r11) 布局，导致第一次任务
;   切换时栈错位 -> HardFault -> 表现为"横幅打印后所有功能无反应"。
;   本版严格按官方标准：PendSV 只保存/恢复 r4-r11，共 8 个 word。
;   ulCriticalNesting 是全局变量，临界区内禁止调度，不随任务切换保存。

                AREA    |.text|, CODE, READONLY, ALIGN=2
                THUMB
                REQUIRE8
                PRESERVE8

; -----------------------------------------------------------
; 启动第一个任务：重置 MSP 到向量表初始 SP，然后 SVC 进入第一个任务
; -----------------------------------------------------------
                EXPORT  prvPortStartFirstTask
prvPortStartFirstTask
                LDR   r0, =0xE000ED08        ; VTOR
                LDR   r0, [r0]                ; 向量表基址
                LDR   r0, [r0]                ; 初始 MSP
                MSR   msp, r0
                CPSIE i
                CPSIE f
                DSB
                ISB
                SVC   #0
                NOP
                ALIGN

; -----------------------------------------------------------
; SVC：恢复第一个任务的 r4-r11，切到 PSP，返回 Thread 模式
; 【关键】启动文件向量表用 SVC_Handler，宏对汇编无效，必须导出同名符号
;         同时保留 vPortSVCHandler 别名以兼容 port.c 的 extern 声明
; -----------------------------------------------------------
                IMPORT  pxCurrentTCB
                EXPORT  vPortSVCHandler
                EXPORT  SVC_Handler
vPortSVCHandler
SVC_Handler
                LDR   r3, =pxCurrentTCB
                LDR   r1, [r3]
                LDR   r0, [r1]                ; r0 = 第一个任务栈顶
                LDMIA r0!, {r4-r11}           ; 恢复 r4-r11（8 word，与栈初始化一致）
                MSR   psp, r0
                ISB
                MOV   r0, #0
                MSR   basepri, r0
                ORR   r14, r14, #0xD          ; 返回 Thread 模式 + 使用 PSP
                BX    r14
                ALIGN

; -----------------------------------------------------------
; PendSV：保存当前任务 r4-r11 -> 切上下文 -> 恢复新任务 r4-r11
; 注意：r3 保存 &pxCurrentTCB 的地址，PUSH/POP 保护它跨越 C 函数调用
; -----------------------------------------------------------
                IMPORT  pxCurrentTCB
                IMPORT  vTaskSwitchContext
                EXPORT  xPortPendSVHandler
                EXPORT  PendSV_Handler
xPortPendSVHandler
PendSV_Handler
                MRS   r0, psp                 ; r0 = 当前任务栈指针
                ISB
                LDR   r3, =pxCurrentTCB        ; r3 = &pxCurrentTCB
                LDR   r2, [r3]                ; r2 = 当前 TCB
                STMDB r0!, {r4-r11}           ; 保存 r4-r11（只 8 个 word）
                STR   r0, [r2]                ; 新栈顶写回 TCB
                PUSH  {r3, r14}               ; 保存 &pxCurrentTCB 与 EXC_RETURN
                MOV   r0, #0x50               ; BASEPRI=0x50, 屏蔽优先级>=5 的中断
                MSR   basepri, r0
                DSB
                ISB
                BL    vTaskSwitchContext      ; pxCurrentTCB 切到下一个就绪任务
                MOV   r0, #0
                MSR   basepri, r0
                POP   {r3, r14}               ; 恢复 r3(&pxCurrentTCB)、r14(EXC_RETURN)
                LDR   r1, [r3]                ; r1 = 新 TCB
                LDR   r0, [r1]                ; r0 = 新任务栈顶
                LDMIA r0!, {r4-r11}           ; 恢复新任务 r4-r11（8 word）
                MSR   psp, r0
                ISB
                BX    r14                     ; 异常返回，硬件自动恢复 R0-R3/R12/LR/PC/xPSR
                ALIGN

                END
