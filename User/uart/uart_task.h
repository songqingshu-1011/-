#ifndef __UART_TASK_H
#define __UART_TASK_H

/*
 * 串口任务模块（原 User/usart/bsp_usart.h 改名而来）
 * ------------------------------------------------------------------
 * 硬件：USART1 PA9(TX)/PA10(RX)，115200-8-N-1
 * 【改名对照】usart/bsp_usart.h  ->  uart/uart_task.h + uart/uart_task.c
 * 【职责收缩】只负责串口业务：字符回显、命令解析、温湿度打印。
 * 【结构变化】原版整个驱动写在 .h 里（含全局变量 g_uart_cmd）；
 *             移植后独立成 .c，中断只收字符入队，业务交给 UART 任务。
 */
#include "stm32f10x.h"

#define USART1_BAUDRATE     115200U

void UART_Task_HWInit(void);     /* 硬件初始化（main 调用） */
void UartTask(void *argument);   /* 串口任务入口（内核调度） */

#endif /* __UART_TASK_H */
