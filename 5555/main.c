#include "stm32f10x.h"
#include "delay.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"
#include "usart/bsp_usart.h"

/**
  * @brief  USART1 RXNE 中断回显 + 按键控制（对应图1的 Task06 效果）
  *
  *  功能：
  *    1) 上电由 USART1_Init() 打印一次提示信息（图1中的三行英文）
  *    2) 串口调试助手发一个字符，单片机在中断中原样回一个字符
  *    3) K1 (PA0)  按下：切换 RGB LED 白灯亮 / 灭
  *    4) K2 (PC13) 按下：切换蜂鸣器 SOS 求救音开 / 关
  *
  *  串口参数：USART1，PA9(TX)/PA10(RX)，115200-8-N-1
  *  硬件：RGB LED 共阳极、低电平点亮；蜂鸣器 PA8 高电平响；
  *        K1/K2 按下为高电平。
  */

/* 主循环时间片（毫秒） */
#define LOOP_TICK_MS            10U

int main(void)
{
    uint8_t led_on = 0U;   /* 0 = 灯灭, 1 = 白灯亮 */

    /* 初始化：延时 -> 串口（含开机提示）-> 蜂鸣器 -> RGB LED -> 按键 */
    Delay_Init();
    USART1_Init();
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();

    RGB_LED_Off();         /* 上电默认灯灭 */

    while (1)
    {
        /* K1：切换 LED 亮 / 灭 */
        if (KEY1_Scan() != 0U)
        {
            led_on = (led_on == 0U) ? 1U : 0U;
            if (led_on != 0U)
            {
                RGB_LED_SetColor(RGB_COLOR_WHITE);
            }
            else
            {
                RGB_LED_Off();
            }
        }

        /* K2：切换蜂鸣器 SOS */
        if (KEY2_Scan() != 0U)
        {
            BEEP_Toggle();
        }

        /* 非阻塞推进 SOS 节奏，同时给出按键扫描节拍 */
        Delay_ms(LOOP_TICK_MS);
        BEEP_SOS_Tick(LOOP_TICK_MS);
    }
}

/*********************************************END OF FILE**********************/
