#ifndef __BSP_KEY_H
#define __BSP_KEY_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板按键（依据原理图第 2 页"按键"电路）
 * ------------------------------------------------------------------
 *   K1 (KEY1) -> PA0   ：按键一端接 3V3，R4(4.7K) 下拉到 GND，按下为高电平
 *   K2 (KEY2) -> PC13  ：按键一端接 3V3，R5(4.7K) 下拉到 GND，按下为高电平
 *   采用"输入下拉 + 软件消抖"方式检测按键按下。
 * ------------------------------------------------------------------
 * 本模块只放在 keycrl/ 目录，仅包含按键相关代码。
 */

#define KEY1_GPIO_PORT      GPIOA
#define KEY1_GPIO_CLK       RCC_APB2Periph_GPIOA
#define KEY1_GPIO_PIN       GPIO_Pin_0

#define KEY2_GPIO_PORT      GPIOC
#define KEY2_GPIO_CLK       RCC_APB2Periph_GPIOC
#define KEY2_GPIO_PIN       GPIO_Pin_13

/* 读取引脚电平：按键按下时为 1 */
#define KEY1_IS_PRESSED()   (GPIO_ReadInputDataBit(KEY1_GPIO_PORT, KEY1_GPIO_PIN) == Bit_SET)
#define KEY2_IS_PRESSED()   (GPIO_ReadInputDataBit(KEY2_GPIO_PORT, KEY2_GPIO_PIN) == Bit_SET)

void KEY_Init(void);
uint8_t KEY1_Scan(void);    /* 返回 1 表示 K1 被按下一次（已消抖） */
uint8_t KEY2_Scan(void);    /* 返回 1 表示 K2 被按下一次（已消抖） */

#endif /* __BSP_KEY_H */
