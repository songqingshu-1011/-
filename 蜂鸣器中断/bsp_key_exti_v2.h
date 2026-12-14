#ifndef __BSP_KEY_EXTI_H
#define __BSP_KEY_EXTI_H

#include "stm32f10x.h"

/*
 * 按键外部中断驱动（依据野火_指南者原理图_2020-05-06.pdf 第 2 页"按键"电路）
 * ------------------------------------------------------------------
 *   K1 (KEY1) -> PA0   : 按下为高电平（外部 4.7K 下拉，内部 IPD）
 *   K2 (KEY2) -> PC13  : 按下为高电平（外部 4.7K 下拉，内部 IPD）
 *
 *   与轮询版 bsp_key.c 不同，本模块使用外部中断 EXTI：
 *     K1 -> EXTI_Line0   / EXTI0_IRQn
 *     K2 -> EXTI_Line13  / EXTI15_10_IRQn
 *   采用"双边沿触发 + 中断内置消抖状态机"，按键动作即时被捕获，
 *   主循环只需周期调用 KEY_EXTI_Tick() 推进消抖，不再阻塞等待按键，
 *   因此响应比轮询扫描更灵敏。
 *
 *   本模块只放在 keycrl/ 目录，仅包含按键相关代码。
 * ------------------------------------------------------------------
 */

/* 消抖时间：按下/释放各确认一次，20ms 足够过滤机械抖动 */
#define KEY_DEBOUNCE_MS         20U
/* K1 长按多久触发"重新运行"（软件复位），单位 ms */
#define KEY1_RESET_HOLD_MS      2000U

/* 按键事件：一次完整按下（按下 + 释放消抖完成）产生一次 */
#define KEY_EVT_NONE            0U
#define KEY_EVT_K1              1U
#define KEY_EVT_K2              2U

/**
  * @brief  初始化 K1(PA0/EXTI0)、K2(PC13/EXTI13) 为外部中断输入
  *         必须先调用（内部已配置 GPIO、AFIO、EXTI、NVIC）
  */
void KEY_EXTI_Init(void);

/**
  * @brief  在主循环中周期性调用（建议 1ms），推进按键消抖状态机
  * @param  ms: 距上次调用经过的毫秒数
  */
void KEY_EXTI_Tick(uint16_t ms);

/**
  * @brief  取出一个待处理的按键事件（读取后自动清除）
  * @retval KEY_EVT_NONE / KEY_EVT_K1 / KEY_EVT_K2
  */
uint8_t KEY_EXTI_GetEvent(void);

/**
  * @brief  返回 K1 当前已持续按下的时间（ms），用于长按复位判断
  */
uint16_t KEY1_GetHoldTime(void);

#endif /* __BSP_KEY_EXTI_H */
