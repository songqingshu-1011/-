#include "stm32f10x.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"
#include "usart/bsp_usart.h"

/**
  * @brief  USART1 RXNE 中断回显 + 按键控制 + SysTick 系统节拍（对应图1 Task06）
  *
  *  与上一版（轮询 Delay_ms）的区别：
  *    1) 用 SysTick 产生 1ms 中断，g_uwTick 作为全系统统一时基；
  *    2) 主循环非阻塞：按键消抖、蜂鸣器 SOS 节奏全部靠 g_uwTick 推进，
  *       不再调用 delay.c 的轮询延时（否则会破坏 SysTick 中断）；
  *    3) 串口回显仍由 USART1 接收中断完成：发一个字符回一个字符。
  *
  *  功能：
  *    1) 上电由 USART1_Init() 打印一次提示信息（图1中的三行英文）
  *    2) 串口调试助手发一个字符，单片机在中断中原样回一个字符
  *    3) K1 (PA0)  按下：切换 RGB LED 白灯亮 / 灭
  *    4) K2 (PC13) 按下：切换蜂鸣器 SOS 求救音开 / 关
  *
  *  串口参数：USART1，PA9(TX)/PA10(RX)，115200-8-N-1
  *  SysTick ：1ms 中断一次，g_uwTick 累加
  */

/* ---------- SysTick 系统节拍 ---------- */
#define SYSTICK_MS_TICKS         (SystemCoreClock / 1000U)  /* 1ms */
#define KEY_DEBOUNCE_MS          20U

static volatile uint32_t g_uwTick = 0U;   /* 1ms 累加的系统时基 */

/** @brief SysTick 中断服务函数：每 1ms 累加一次 */
void SysTick_Handler(void)
{
    g_uwTick++;
}

/** @brief 基于 SysTick 的独立按键消抖（非阻塞，不依赖 delay.c） */
typedef struct
{
    uint8_t  last_level;    /* 上次采样的原始电平 */
    uint8_t  stable_level;  /* 消抖后的稳定电平 */
    uint32_t change_tick;   /* 原始电平变化的时刻 */
} Key_Debounce_t;

static Key_Debounce_t s_key1 = {0U, 0U, 0U};
static Key_Debounce_t s_key2 = {0U, 0U, 0U};

/**
 * @brief  检测一次稳定的"按下"沿
 * @param  level: 当前引脚电平（1 = 按下）
 * @param  key:   按键消抖状态
 * @retval 1 = 本次检测到一次新的按下；0 = 无
 */
static uint8_t Key_PressEvent(uint8_t level, Key_Debounce_t *key)
{
    uint8_t  event = 0U;
    uint32_t now = g_uwTick;

    if (level != key->last_level)
    {
        /* 电平变化，重新开始计时消抖 */
        key->last_level = level;
        key->change_tick = now;
    }
    else if ((now - key->change_tick) >= KEY_DEBOUNCE_MS)
    {
        /* 电平已稳定超过消抖时间 */
        if (level != key->stable_level)
        {
            key->stable_level = level;
            if (level == 1U)
            {
                event = 1U;   /* 稳定的按下沿 */
            }
        }
    }

    return event;
}

int main(void)
{
    uint8_t  led_on = 0U;        /* 0 = 灯灭, 1 = 白灯亮 */
    uint32_t prev_tick;
    uint32_t now;
    uint32_t dt;

    /* 配置 SysTick：1ms 中断一次，作为系统时基 */
    SysTick_Config(SYSTICK_MS_TICKS);

    /* 初始化各模块（不再调用 Delay_Init，SysTick 由上面接管） */
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();
    USART1_Init();               /* 最后初始化串口：上电打印图1的三行提示 */

    RGB_LED_Off();               /* 上电默认灯灭 */
    prev_tick = g_uwTick;

    while (1)
    {
        now = g_uwTick;
        dt = now - prev_tick;    /* 距上次循环经过的毫秒数 */
        prev_tick = now;

        /* K1：切换 LED 亮 / 灭（基于 SysTick 的非阻塞消抖） */
        if (Key_PressEvent(KEY1_IS_PRESSED() ? 1U : 0U, &s_key1) != 0U)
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
        if (Key_PressEvent(KEY2_IS_PRESSED() ? 1U : 0U, &s_key2) != 0U)
        {
            BEEP_Toggle();
        }

        /* 用 SysTick 的毫秒差推进 SOS 节奏，非阻塞 */
        if (dt != 0U)
        {
            BEEP_SOS_Tick((uint16_t)dt);
        }
    }
}

/*********************************************END OF FILE**********************/
