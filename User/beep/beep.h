#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板蜂鸣器 (STM32F103VET6):
 *   MCU 引脚 : PA8
 *   驱动管   : S8550 PNP, 基极经 1K 电阻驱动
 *   硬件极性 : PA8 输出低电平 -> 蜂鸣器响
 *              PA8 输出高电平 -> 蜂鸣器静音
 *   逻辑接口 : BEEP_Set(1) = 响, BEEP_Set(0) = 静音 (已做好极性转换)
 */
#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

/* 底层引脚控制 (低电平有效) */
#define BEEP_ON()           GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);
void BEEP_Set(uint8_t state);                  /* 1 = 响, 0 = 静音 */
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms);
void BEEP_SOS(void);                           /* 三短三长三短: ... --- ... */

#endif /* __BEEP_H */
