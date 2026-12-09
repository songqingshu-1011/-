#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板蜂鸣器（依据原理图第 3 页 BEEP 电路）
 * ------------------------------------------------------------------
 *   MCU 引脚 : PA8 (STM32F103VET6)
 *   驱动管   : NPN 三极管 Q4，基极经 R19(1K) 接 PA8，
 *              并经 R12(10K) 下拉到 GND；集电极接蜂鸣器 BEEP1 到 3V3。
 *   硬件极性 : PA8 输出高电平 -> Q4 导通 -> 蜂鸣器响
 *              PA8 输出低电平 -> Q4 截止 -> 蜂鸣器静音
 * ------------------------------------------------------------------
 * 本模块只放在 beep/ 目录，仅包含蜂鸣器相关代码。
 */

#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

/* 底层引脚控制（NPN：高电平响，低电平静音） */
#define BEEP_ON()           GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()          GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);
void BEEP_Set(uint8_t state);     /* 1 = 播放 SOS, 0 = 静音 */
void BEEP_Toggle(void);           /* 翻转蜂鸣器开关状态 */
uint8_t BEEP_GetState(void);      /* 返回 1 = SOS 开启, 0 = 静音 */

/* SOS 节奏推进：在主循环每次 Delay_ms 之后调用，不阻塞其它功能 */
void BEEP_SOS_Tick(uint16_t ms);

/* 阻塞式播放一轮 SOS（... --- ...），播放完自动静音 */
void BEEP_SOS(void);

#endif /* __BEEP_H */
