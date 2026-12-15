#include "stm32f10x.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"
#include "usart/bsp_usart.h"

/**
  * @brief  RGB 七色循环灯（SysTick 精准 500ms）+ USART1 串口回显
  *
  *  功能：
  *    1) SysTick 产生 1ms 中断，g_uwTick 作为系统时基；
  *    2) RGB 三色灯按 7 种组合循环点亮，每种颜色精准停留 500ms：
  *       红 -> 绿 -> 蓝 -> 红+绿 -> 红+蓝 -> 绿+蓝 -> 红+绿+蓝(白)
  *    3) K1 (PA0)  按下：暂停 / 继续 七色循环演示
  *    4) K2 (PC13) 按下：切换蜂鸣器 SOS 求救音开 / 关
  *    5) USART1 接收中断：调试助手发一个字符，原样回一个字符；
  *       上电打印一次提示信息（图1中的三行英文）。
  *
  *  串口参数：USART1，PA9(TX)/PA10(RX)，115200-8-N-1
  *  LED 硬件：共阳极、低电平点亮（R=PB5, G=PB0, B=PB1）
  */

/* ---------- SysTick 系统节拍 ---------- */
#define SYSTICK_MS_TICKS         (SystemCoreClock / 1000U)  /* 1ms 重载值 */
#define LED_COLOR_MS             500U                       /* 每色精准 500ms */
#define KEY_DEBOUNCE_MS          20U

static volatile uint32_t g_uwTick = 0U;   /* 1ms 累加的系统时基 */

/** @brief SysTick 中断服务函数：每 1ms 累加一次 */
void SysTick_Handler(void)
{
    g_uwTick++;
}

/* 7 种颜色循环序列：红 / 绿 / 蓝 / 红+绿 / 红+蓝 / 绿+蓝 / 白 */
static const uint8_t s_color_seq[] =
{
    RGB_COLOR_R,
    RGB_COLOR_G,
    RGB_COLOR_B,
    RGB_COLOR_RG,
    RGB_COLOR_RB,
    RGB_COLOR_GB,
    RGB_COLOR_WHITE
};
#define COLOR_SEQ_NUM   (sizeof(s_color_seq) / sizeof(s_color_seq[0]))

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
    uint8_t  color_idx = 0U;      /* 当前颜色序号 */
    uint8_t  demo_on = 1U;        /* 1 = 七色循环运行, 0 = 暂停 */
    uint32_t color_tick;          /* 上次切色的时刻（ms） */
    uint32_t prev_tick;
    uint32_t now;
    uint32_t dt;

    /* 配置 SysTick：1ms 中断一次，作为系统时基 */
    SysTick_Config(SYSTICK_MS_TICKS);

    /* 初始化各模块（不调用 Delay_Init，SysTick 由上面接管） */
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();
    USART1_Init();               /* 最后初始化串口：上电打印图1的三行提示 */

    color_tick = g_uwTick;
    prev_tick  = g_uwTick;

    while (1)
    {
        now = g_uwTick;
        dt = now - prev_tick;    /* 距上次循环经过的毫秒数 */
        prev_tick = now;

        /* K1：暂停 / 继续 七色循环 */
        if (Key_PressEvent(KEY1_IS_PRESSED() ? 1U : 0U, &s_key1) != 0U)
        {
            demo_on = (demo_on == 0U) ? 1U : 0U;
            if (demo_on == 0U)
            {
                RGB_LED_Off();
            }
            else
            {
                /* 继续时从当前颜色重新计时 500ms */
                color_idx = 0U;
                color_tick = now;
                RGB_LED_SetColor(s_color_seq[color_idx]);
            }
        }

        /* K2：切换蜂鸣器 SOS */
        if (Key_PressEvent(KEY2_IS_PRESSED() ? 1U : 0U, &s_key2) != 0U)
        {
            BEEP_Toggle();
        }

        /* 精准 500ms 切换一种颜色；用 += 累加，避免 Long 时间运行漂移 */
        if ((demo_on != 0U) && ((now - color_tick) >= LED_COLOR_MS))
        {
            color_tick += LED_COLOR_MS;
            RGB_LED_SetColor(s_color_seq[color_idx]);
            color_idx++;
            if (color_idx >= COLOR_SEQ_NUM)
            {
                color_idx = 0U;
            }
        }

        /* 用 SysTick 的毫秒差推进 SOS 节奏，非阻塞 */
        if (dt != 0U)
        {
            BEEP_SOS_Tick((uint16_t)dt);
        }
    }
}

/*********************************************END OF FILE**********************/
