#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板蜂鸣器（依据原理图第 3 页 BEEP 电路）：
 *   MCU pin  : PA8 (STM32F103VET6)
 *   Driver   : NPN 三极管 Q4，基极经 R19(1K) 接 PA8，
 *              并经 R12(10K) 下拉到 GND；集电极接蜂鸣器 BEEP1 到 3V3。
 *   Polarity : HIGH -> Q4 导通 -> 蜂鸣器响
 *              LOW  -> Q4 截止 -> 蜂鸣器不响（静音）
 */
#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

#define BEEP_ON()           GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()          GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms);
void BEEP_SOS(void);

#endif /* __BEEP_H */
