#include "bsp_key.h"
#include "delay.h"

/*
 * 按键检测说明：
 *   硬件上按键一端接 3V3，另有 4.7K 下拉电阻，因此按下 = 高电平。
 *   GPIO 配置为 IPD（内部下拉），无按键时为低电平。
 *   软件消抖：检测到按下后延时 20ms 再确认，确认后等待按键释放，
 *   保证一次按下只返回一次"按下"事件。
 */

#define KEY_DEBOUNCE_MS     20U

/**
  * @brief  初始化 K1(PA0)、K2(PC13) 按键引脚
  * @param  无
  * @retval 无
  */
void KEY_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    /* K1 = PA0，内部下拉输入 */
    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    /* K2 = PC13，内部下拉输入 */
    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  检测 K1 是否完成一次按下（带消抖，等待释放）
  * @param  无
  * @retval 1 = 按下一次, 0 = 未按下
  */
uint8_t KEY1_Scan(void)
{
    if (KEY1_IS_PRESSED())
    {
        Delay_ms(KEY_DEBOUNCE_MS);
        if (KEY1_IS_PRESSED())
        {
            while (KEY1_IS_PRESSED())
            {
                /* 等待按键释放 */
            }
            Delay_ms(KEY_DEBOUNCE_MS);
            return 1U;
        }
    }
    return 0U;
}

/**
  * @brief  检测 K2 是否完成一次按下（带消抖，等待释放）
  * @param  无
  * @retval 1 = 按下一次, 0 = 未按下
  */
uint8_t KEY2_Scan(void)
{
    if (KEY2_IS_PRESSED())
    {
        Delay_ms(KEY_DEBOUNCE_MS);
        if (KEY2_IS_PRESSED())
        {
            while (KEY2_IS_PRESSED())
            {
                /* 等待按键释放 */
            }
            Delay_ms(KEY_DEBOUNCE_MS);
            return 1U;
        }
    }
    return 0U;
}
