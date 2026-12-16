#ifndef __KEY_TASK_H
#define __KEY_TASK_H

/*
 * 按键任务模块（原 User/keycrl/bsp_key.c 改名而来）
 * ------------------------------------------------------------------
 * 硬件：K1=PA0, K2=PC13，按键按下为高电平（内部下拉 + 外部 3V3）。
 * 【改名对照】keycrl/bsp_key.c/.h  ->  key/key_task.c/.h
 * 【职责收缩】只负责扫描按键并发出命令事件，不直接操作 LED / 蜂鸣器。
 */
#include "stm32f10x.h"

#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0
#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13

#define KEY1_IS_PRESSED()   (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET)
#define KEY2_IS_PRESSED()   (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET)

void KEY_Task_HWInit(void);      /* 硬件初始化（main 调用） */
void KeyTask(void *argument);    /* 按键任务入口（内核调度） */

#endif /* __KEY_TASK_H */
