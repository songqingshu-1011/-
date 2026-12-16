#ifndef __BEEP_TASK_H
#define __BEEP_TASK_H

/*
 * 蜂鸣器任务模块（原 User/beep/beep.c 改名而来）
 * ------------------------------------------------------------------
 * 硬件：野火指南者蜂鸣器 PA8，NPN 驱动，高电平响。
 * 【改名对照】beep.c/.h  ->  beep_task.c/.h
 * 【职责收缩】只负责 SOS 节奏业务：接收命令 + 推进 SOS 状态机。
 */
#include "stm32f10x.h"

#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

#define BEEP_ON()           GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()          GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Task_HWInit(void);     /* 硬件初始化（main 调用） */
void BeepTask(void *argument);   /* 蜂鸣器任务入口（内核调度） */

#endif /* __BEEP_TASK_H */
