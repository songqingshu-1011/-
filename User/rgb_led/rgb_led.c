#include "rgb_led.h"
#include "delay.h"

/* 每种颜色/组合显示的时长, 单位 ms */
#define RGB_STEP_MS        800U

/**
  * @brief  初始化 RGB 灯引脚 PB5/PB0/PB1 为推挽输出, 默认全灭
  * @param  无
  * @retval 无
  */
void RGB_LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RGB_R_GPIO_CLK | RGB_G_GPIO_CLK | RGB_B_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_R_GPIO_PIN | RGB_G_GPIO_PIN | RGB_B_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    RGB_LED_AllOff();
}

/**
  * @brief  关闭 RGB 灯全部颜色
  * @param  无
  * @retval 无
  */
void RGB_LED_AllOff(void)
{
    RGB_R_OFF();
    RGB_G_OFF();
    RGB_B_OFF();
}

/**
  * @brief  按颜色位设置 RGB 灯, 1 = 点亮, 0 = 熄灭
  *         color 可用 RGB_COLOR_RED/GREEN/BLUE 按位或组合
  * @param  color: 颜色位组合
  * @retval 无
  */
void RGB_LED_SetColor(uint8_t color)
{
    if (color & RGB_COLOR_RED)
    {
        RGB_R_ON();
    }
    else
    {
        RGB_R_OFF();
    }

    if (color & RGB_COLOR_GREEN)
    {
        RGB_G_ON();
    }
    else
    {
        RGB_G_OFF();
    }

    if (color & RGB_COLOR_BLUE)
    {
        RGB_B_ON();
    }
    else
    {
        RGB_B_OFF();
    }
}

/**
  * @brief  循环演示:
  *         红 -> 绿 -> 蓝 -> 红绿 -> 红蓝 -> 绿蓝 -> 红绿蓝(白) -> 全灭
  *         其中"红绿/红蓝/绿蓝"是两个灯同时点亮;
  *         最后三个灯一起亮, 肉眼观察为白色。
  * @param  无
  * @retval 无
  */
void RGB_LED_Demo(void)
{
    /* 1. 三个单色 */
    RGB_LED_SetColor(RGB_COLOR_RED);
    Delay_ms(RGB_STEP_MS);

    RGB_LED_SetColor(RGB_COLOR_GREEN);
    Delay_ms(RGB_STEP_MS);

    RGB_LED_SetColor(RGB_COLOR_BLUE);
    Delay_ms(RGB_STEP_MS);

    /* 2. 两两结合: 两个灯同时点亮 */
    RGB_LED_SetColor(RGB_COLOR_RED | RGB_COLOR_GREEN);
    Delay_ms(RGB_STEP_MS);

    RGB_LED_SetColor(RGB_COLOR_RED | RGB_COLOR_BLUE);
    Delay_ms(RGB_STEP_MS);

    RGB_LED_SetColor(RGB_COLOR_GREEN | RGB_COLOR_BLUE);
    Delay_ms(RGB_STEP_MS);

    /* 3. 三色全亮 = 白色 */
    RGB_LED_SetColor(RGB_COLOR_WHITE);
    Delay_ms(RGB_STEP_MS);

    /* 4. 短暂全灭, 区分下一轮 */
    RGB_LED_AllOff();
    Delay_ms(RGB_STEP_MS);
}
