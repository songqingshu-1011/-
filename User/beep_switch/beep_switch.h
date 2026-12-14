#ifndef __BEEP_SWITCH_H
#define __BEEP_SWITCH_H

#include "stm32f10x.h"

/*
 * 蜂鸣器简单开关（依据野火_指南者原理图_2020-05-06.pdf 第 3 页 BEEP 电路）
 * ------------------------------------------------------------------
 *   控制脚 PA8 -> Q4(S8050 NPN) 基极：输出高电平蜂鸣器响，低电平静音。
 *   K2 每按一次翻转一次：响 -> 不响 -> 响 ...
 *
 *   本模块只放在 beep/ 目录，仅包含蜂鸣器相关代码。
 * ------------------------------------------------------------------
 */

/**
  * @brief  初始化蜂鸣器（调用 BEEP_Init，默认静音）
  */
void BEEP_SW_Init(void);

/**
  * @brief  翻转蜂鸣器开关状态：响 <-> 不响
  */
void BEEP_SW_Toggle(void);

/**
  * @brief  返回蜂鸣器当前是否响（1=响, 0=不响）
  */
uint8_t BEEP_SW_IsOn(void);

#endif /* __BEEP_SWITCH_H */
