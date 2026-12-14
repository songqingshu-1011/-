#include "beep_switch.h"
#include "beep.h"

/* 模块内部状态：0 = 静音, 1 = 长鸣 */
static uint8_t s_beep_on = 0U;

/**
  * @brief  初始化蜂鸣器引脚，默认静音
  */
void BEEP_SW_Init(void)
{
    s_beep_on = 0U;
    BEEP_Init();        /* PA8 推挽输出，内部已输出低电平静音 */
    BEEP_OFF();
}

/**
  * @brief  K2 用：翻转蜂鸣器开关（长鸣 <-> 静音）
  */
void BEEP_SW_Toggle(void)
{
    if (s_beep_on != 0U)
    {
        s_beep_on = 0U;
        BEEP_OFF();
    }
    else
    {
        s_beep_on = 1U;
        BEEP_ON();
    }
}

/**
  * @brief  返回蜂鸣器当前状态
  */
uint8_t BEEP_SW_IsOn(void)
{
    return s_beep_on;
}
