#include "stm32f10x.h"
#include "delay.h"
#include "bsp_rgb_led.h"
#include "rgb_demo.h"
#include "beep_switch.h"
#include "bsp_key_exti.h"

/*
 * 应用入口（文件名不叫 main.c，方便与其它任务的代码区分）
 * ==================================================================
 * 硬件（野火指南者 STM32F103VET6，依据原理图 2020-05-06）：
 *   RGB LED 共阳：R=PB5, G=PB0, B=PB1（低电平点亮）
 *   K1 = PA0（按下为高）  -> EXTI0    中断
 *   K2 = PC13（按下为高） -> EXTI15_10 中断
 *   蜂鸣器 = PA8，NPN 驱动，高电平响
 *
 * 功能：
 *   1) 上电后 RGB 灯自动循环演示：
 *      红 -> 绿 -> 蓝 -> 红+绿 -> 红+蓝 -> 绿+蓝 -> 红+绿+蓝(白)
 *      （按实际点亮的灯称呼，不换算成品红/青/黄等颜色名）
 *   2) K1 按一下：灯全灭；再按一下：从红色重新开始演示。
 *   3) K2 按一下：蜂鸣器响；再按一下：不响。
 *   4) K1 长按约 2 秒：软件复位，单片机重新运行（相当于按 NRST）。
 *   5) 按键全部由外部中断捕获，主循环不阻塞等按键，响应灵敏。
 *
 * 说明：
 *   - 未使用 TIM2~TIM5 等通用定时器；时间基准仅由 SysTick 轮询延时
 *     配合主循环 1ms tick 推进状态机（SysTick 不属于通用定时器外设）。
 *   - 原 User/main.c 保留不动（其它任务使用），本文件取代它参与编译。
 * ==================================================================
 */

/* 主循环节拍：1ms */
#define APP_TICK_MS             1U

int main(void)
{
    /* 初始化各模块 */
    Delay_Init();           /* SysTick 轮询延时，无定时器中断 */
    RGB_LED_Init();         /* PB5/PB0/PB1 推挽输出，默认全灭 */
    RGB_Demo_Init();        /* 从红色开始演示 */
    BEEP_SW_Init();         /* PA8 推挽输出，默认静音 */
    KEY_EXTI_Init();        /* K1/K2 外部中断，下降/上升沿均捕获 */

    while (1)
    {
        /* 1ms 节拍：先推进按键消抖与灯演示，再处理事件 */
        Delay_ms(APP_TICK_MS);
        KEY_EXTI_Tick(APP_TICK_MS);
        RGB_Demo_Tick(APP_TICK_MS);

        /* K1 长按 -> 软件复位，让单片机重新运行 */
        if (KEY1_GetHoldTime() >= KEY1_RESET_HOLD_MS)
        {
            NVIC_SystemReset();
        }

        /* 处理按键事件（一次完整按下只产生一次事件） */
        switch (KEY_EXTI_GetEvent())
        {
            case KEY_EVT_K1:
                RGB_Demo_Toggle();      /* 灯亮 <-> 灯灭 */
                break;

            case KEY_EVT_K2:
                BEEP_SW_Toggle();       /* 蜂鸣器响 <-> 不响 */
                break;

            default:
                break;
        }
    }
}

/*********************************************END OF FILE**********************/
