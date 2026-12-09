#include "bsp_rgb_led.h"

/**
  * @brief  初始化 RGB LED 所用的 GPIOB 引脚（PB5/PB0/PB1）
  *         推挽输出，50MHz；共阳极 LED，初始化后先全部熄灭
  * @param  无
  * @retval 无
  */
void RGB_LED_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    /* 使能 GPIOB 时钟 */
    RCC_APB2PeriphClockCmd(RGB_LED_GPIO_CLK, ENABLE);

    /* PB5 = R, PB0 = G, PB1 = B */
    GPIO_InitStructure.GPIO_Pin   = RGB_LED_ALL_PINS;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    /* 共阳极：高电平熄灭，上电先全灭 */
    RGB_LED_Off();
}

/**
  * @brief  设置 RGB LED 颜色
  * @param  color: RGB_COLOR_R/G/B 按位或组合的结果，例如：
  *                RGB_COLOR_R                 只亮红灯
  *                RGB_COLOR_R | RGB_COLOR_G   红+绿 = 黄
  *                RGB_COLOR_WHITE             红+绿+蓝 = 白
  * @retval 无
  */
void RGB_LED_SetColor(uint8_t color)
{
    /* 共阳极：对应位为 1 则输出低电平点亮，否则输出高电平熄灭 */
    if (color & RGB_COLOR_R)
    {
        RGB_R_ON();
    }
    else
    {
        RGB_R_OFF();
    }

    if (color & RGB_COLOR_G)
    {
        RGB_G_ON();
    }
    else
    {
        RGB_G_OFF();
    }

    if (color & RGB_COLOR_B)
    {
        RGB_B_ON();
    }
    else
    {
        RGB_B_OFF();
    }
}

/**
  * @brief  熄灭 RGB LED（三路全关）
  * @param  无
  * @retval 无
  */
void RGB_LED_Off(void)
{
    GPIO_SetBits(GPIOB, RGB_LED_ALL_PINS);
}
