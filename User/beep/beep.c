#include "beep.h"

/*
 * 蜂鸣器开关控制（NPN 三极管 Q4 驱动，PA8 高电平响、低电平静音）
 * 只做持续开 / 关，不播放任何提示音。
 */

/* 模块内部记录的蜂鸣器开关状态：0 = 静音, 1 = 响 */
static uint8_t s_beep_state = 0U;

/**
  * @brief  初始化蜂鸣器控制引脚 PA8（推挽输出，默认静音）
  * @param  无
  * @retval 无
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* NPN 驱动：输出低电平使 Q4 截止，蜂鸣器静音 */
    s_beep_state = 0U;
    BEEP_OFF();
}

/**
  * @brief  设置蜂鸣器开关状态
  * @param  state: 1 = 响, 0 = 静音
  * @retval 无
  */
void BEEP_Set(uint8_t state)
{
    s_beep_state = (state != 0U) ? 1U : 0U;

    if (s_beep_state != 0U)
    {
        BEEP_ON();
    }
    else
    {
        BEEP_OFF();
    }
}

/**
  * @brief  翻转蜂鸣器开关状态（供 K2 按键调用）
  * @param  无
  * @retval 无
  */
void BEEP_Toggle(void)
{
    BEEP_Set(s_beep_state == 0U ? 1U : 0U);
}

/**
  * @brief  获取当前蜂鸣器开关状态
  * @param  无
  * @retval 1 = 当前响, 0 = 当前静音
  */
uint8_t BEEP_GetState(void)
{
    return s_beep_state;
}
