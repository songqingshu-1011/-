#ifndef __BSP_RGB_LED_H
#define __BSP_RGB_LED_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板 RGB 全彩 LED 驱动
 * ------------------------------------------------------------------
 * 硬件依据：野火_指南者原理图_2020-05-06.pdf 第 2 页 LED 电路
 *
 *   D3 (RGBLED_5MM) 为共阳极接法：三个 LED 的阳极共同接 3V3，
 *   阴极分别经限流电阻接到 MCU 引脚：
 *
 *     红灯 R  <-- PB5 (TIM3_CH2) -- 470R (R26)
 *     绿灯 G  <-- PB0 (TIM3_CH3) -- 330R (R24)
 *     蓝灯 B  <-- PB1 (TIM3_CH4) -- 100R (R44)
 *
 *   因此：输出低电平 = 点亮，输出高电平 = 熄灭。
 *
 * 两两结合说明（按点亮的灯命名，不做颜色名称换算）：
 *   红 + 绿   (RGB_COLOR_RG)
 *   红 + 蓝   (RGB_COLOR_RB)
 *   绿 + 蓝   (RGB_COLOR_GB)
 *   红 + 绿 + 蓝 = 白  (RGB_COLOR_WHITE，最后显示)
 * ------------------------------------------------------------------
 */

/* 引脚定义 */
#define RGB_LED_R_GPIO_PORT     GPIOB
#define RGB_LED_R_GPIO_CLK      RCC_APB2Periph_GPIOB
#define RGB_LED_R_GPIO_PIN      GPIO_Pin_5

#define RGB_LED_G_GPIO_PORT     GPIOB
#define RGB_LED_G_GPIO_CLK      RCC_APB2Periph_GPIOB
#define RGB_LED_G_GPIO_PIN      GPIO_Pin_0

#define RGB_LED_B_GPIO_PORT     GPIOB
#define RGB_LED_B_GPIO_CLK      RCC_APB2Periph_GPIOB
#define RGB_LED_B_GPIO_PIN      GPIO_Pin_1

#define RGB_LED_GPIO_CLK        (RGB_LED_R_GPIO_CLK | RGB_LED_G_GPIO_CLK | RGB_LED_B_GPIO_CLK)
#define RGB_LED_ALL_PINS        (RGB_LED_R_GPIO_PIN | RGB_LED_G_GPIO_PIN | RGB_LED_B_GPIO_PIN)

/* 单路控制（共阳极，低电平点亮） */
#define RGB_R_ON()              GPIO_ResetBits(RGB_LED_R_GPIO_PORT, RGB_LED_R_GPIO_PIN)
#define RGB_R_OFF()             GPIO_SetBits(RGB_LED_R_GPIO_PORT, RGB_LED_R_GPIO_PIN)
#define RGB_G_ON()              GPIO_ResetBits(RGB_LED_G_GPIO_PORT, RGB_LED_G_GPIO_PIN)
#define RGB_G_OFF()             GPIO_SetBits(RGB_LED_G_GPIO_PORT, RGB_LED_G_GPIO_PIN)
#define RGB_B_ON()              GPIO_ResetBits(RGB_LED_B_GPIO_PORT, RGB_LED_B_GPIO_PIN)
#define RGB_B_OFF()             GPIO_SetBits(RGB_LED_B_GPIO_PORT, RGB_LED_B_GPIO_PIN)

/* 颜色位定义，可按位或组合出任意颜色 */
#define RGB_COLOR_OFF           ((uint8_t)0x00)
#define RGB_COLOR_R             ((uint8_t)0x01)
#define RGB_COLOR_G             ((uint8_t)0x02)
#define RGB_COLOR_B             ((uint8_t)0x04)

/* 两两结合（按实际点亮的灯组合命名） */
#define RGB_COLOR_RG            ((uint8_t)(RGB_COLOR_R | RGB_COLOR_G))               /* 红 + 绿 */
#define RGB_COLOR_RB            ((uint8_t)(RGB_COLOR_R | RGB_COLOR_B))               /* 红 + 蓝 */
#define RGB_COLOR_GB            ((uint8_t)(RGB_COLOR_G | RGB_COLOR_B))               /* 绿 + 蓝 */
#define RGB_COLOR_WHITE         ((uint8_t)(RGB_COLOR_R | RGB_COLOR_G | RGB_COLOR_B)) /* 红 + 绿 + 蓝 = 白 */

/* 函数声明 */
void RGB_LED_Init(void);
void RGB_LED_SetColor(uint8_t color);
void RGB_LED_Off(void);

#endif /* __BSP_RGB_LED_H */
