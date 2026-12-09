#ifndef __RGB_LED_H
#define __RGB_LED_H

#include "stm32f10x.h"

/*
 * 野火"指南者"开发板 RGB 灯 (STM32F103VET6):
 *   红灯 LED_R -> PB5
 *   绿灯 LED_G -> PB0
 *   蓝灯 LED_B -> PB1
 *   共阳接法: GPIO 输出低电平点亮, 高电平熄灭
 */
#define RGB_R_GPIO_PORT    GPIOB
#define RGB_R_GPIO_CLK     RCC_APB2Periph_GPIOB
#define RGB_R_GPIO_PIN     GPIO_Pin_5

#define RGB_G_GPIO_PORT    GPIOB
#define RGB_G_GPIO_CLK     RCC_APB2Periph_GPIOB
#define RGB_G_GPIO_PIN     GPIO_Pin_0

#define RGB_B_GPIO_PORT    GPIOB
#define RGB_B_GPIO_CLK     RCC_APB2Periph_GPIOB
#define RGB_B_GPIO_PIN     GPIO_Pin_1

/* 底层引脚控制 (低电平点亮) */
#define RGB_R_ON()         GPIO_ResetBits(RGB_R_GPIO_PORT, RGB_R_GPIO_PIN)
#define RGB_R_OFF()        GPIO_SetBits(RGB_R_GPIO_PORT, RGB_R_GPIO_PIN)
#define RGB_G_ON()         GPIO_ResetBits(RGB_G_GPIO_PORT, RGB_G_GPIO_PIN)
#define RGB_G_OFF()        GPIO_SetBits(RGB_G_GPIO_PORT, RGB_G_GPIO_PIN)
#define RGB_B_ON()         GPIO_ResetBits(RGB_B_GPIO_PORT, RGB_B_GPIO_PIN)
#define RGB_B_OFF()        GPIO_SetBits(RGB_B_GPIO_PORT, RGB_B_GPIO_PIN)

/* 颜色位定义, 用按位或组合可以同时点亮多个灯 */
#define RGB_COLOR_RED      (1U << 0)
#define RGB_COLOR_GREEN    (1U << 1)
#define RGB_COLOR_BLUE     (1U << 2)
#define RGB_COLOR_WHITE    (RGB_COLOR_RED | RGB_COLOR_GREEN | RGB_COLOR_BLUE)

void RGB_LED_Init(void);
void RGB_LED_SetColor(uint8_t color);
void RGB_LED_AllOff(void);
void RGB_LED_Demo(void);                 /* 红绿蓝 -> 两两组合 -> 白色, 循环 */

#endif /* __RGB_LED_H */
