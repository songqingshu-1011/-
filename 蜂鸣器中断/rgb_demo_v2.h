#ifndef __RGB_DEMO_H
#define __RGB_DEMO_H

#include "stm32f10x.h"

/*
 * RGB 灯演示状态机（非阻塞）
 * ------------------------------------------------------------------
 * 演示顺序（按实际点亮的灯称呼，不做颜色名称换算）：
 *   红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝(肉眼为白色)
 *   每种组合停留后短暂全灭，再进入下一种，循环往复。
 *
 * 硬件：共阳极 RGB LED，低电平点亮（R=PB5, G=PB0, B=PB1）。
 * 本模块不使用任何通用定时器：时间由主循环调用 RGB_Demo_Tick(ms) 推进。
 * 本模块只放在 led/ 目录，仅包含 LED 相关代码。
 * ------------------------------------------------------------------
 */

/* 每种颜色/组合停留时间 */
#define RGB_DEMO_STEP_MS        1000U
/* 白色（三色全亮）停留稍长 */
#define RGB_DEMO_WHITE_MS       2000U
/* 每次切换前的全灭间隔 */
#define RGB_DEMO_GAP_MS         200U

/**
  * @brief  初始化演示状态机（调用前需先 RGB_LED_Init()）
  */
void RGB_Demo_Init(void);

/**
  * @brief  推进演示状态机（主循环周期调用，建议 1ms）
  * @param  ms: 距上次调用经过的毫秒数
  */
void RGB_Demo_Tick(uint16_t ms);

/**
  * @brief  K1 用：翻转 RGB 灯总开关；关闭时立即全灭，开启时从头演示
  */
void RGB_Demo_Toggle(void);

/**
  * @brief  返回当前灯是否允许点亮（1=亮, 0=灭）
  */
uint8_t RGB_Demo_IsOn(void);

#endif /* __RGB_DEMO_H */
