#ifndef __LED_TASK_H
#define __LED_TASK_H

/*
 * LED 任务模块（原 User/led/bsp_rgb_led.c 改名而来）
 * ------------------------------------------------------------------
 * 硬件：野火指南者共阳极 RGB LED，低电平点亮
 *       R=PB5, G=PB0, B=PB1
 *
 * 【改名对照】bsp_rgb_led.c/.h  ->  LED_task.c/.h
 * 【职责收缩】原文件只提供底层函数；移植后本模块只负责"LED 业务"：
 *            从 g_ledQueue 接收命令，控制红灯亮/灭，其它颜色接口保留备用。
 */
#include "stm32f10x.h"

/* 引脚定义（与原 bsp_rgb_led.h 完全一致） */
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

/* 共阳极：低电平点亮 */
#define RGB_R_ON()   GPIO_ResetBits(RGB_LED_R_GPIO_PORT, RGB_LED_R_GPIO_PIN)
#define RGB_R_OFF()  GPIO_SetBits(RGB_LED_R_GPIO_PORT, RGB_LED_R_GPIO_PIN)
#define RGB_G_ON()   GPIO_ResetBits(RGB_LED_G_GPIO_PORT, RGB_LED_G_GPIO_PIN)
#define RGB_G_OFF()  GPIO_SetBits(RGB_LED_G_GPIO_PORT, RGB_LED_G_GPIO_PIN)
#define RGB_B_ON()   GPIO_ResetBits(RGB_LED_B_GPIO_PORT, RGB_LED_B_GPIO_PIN)
#define RGB_B_OFF()  GPIO_SetBits(RGB_LED_B_GPIO_PORT, RGB_LED_B_GPIO_PIN)

/* 颜色位定义 */
#define RGB_COLOR_OFF   ((uint8_t)0x00)
#define RGB_COLOR_R     ((uint8_t)0x01)
#define RGB_COLOR_G     ((uint8_t)0x02)
#define RGB_COLOR_B     ((uint8_t)0x04)
#define RGB_COLOR_RG    ((uint8_t)(RGB_COLOR_R | RGB_COLOR_G))
#define RGB_COLOR_RB    ((uint8_t)(RGB_COLOR_R | RGB_COLOR_B))
#define RGB_COLOR_GB    ((uint8_t)(RGB_COLOR_G | RGB_COLOR_B))
#define RGB_COLOR_WHITE ((uint8_t)(RGB_COLOR_R | RGB_COLOR_G | RGB_COLOR_B))

/* 对外接口 */
void LED_Task_HWInit(void);          /* 硬件初始化（main 调用） */
void LEDTask(void *argument);        /* LED 任务入口（内核调度） */

#endif /* __LED_TASK_H */
