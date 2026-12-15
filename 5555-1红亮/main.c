#include "stm32f10x.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"
#include "usart/bsp_usart.h"

/**
  * @brief  RGB 红 / 绿 / 蓝 三色循环闪烁（SysTick 精准 500ms）
  *       + USART1 串口回显 + 串口命令控制
  *
  *  闪烁时序（循环）：
  *    红灯亮 500ms -> 全灭 100ms -> 绿灯亮 500ms -> 全灭 100ms
  *    -> 蓝灯亮 500ms -> 灭 100ms -> 回到红灯……
  *
  *  串口命令（调试助手发送，原样回显的同时执行）：
  *    发 '1' : 红灯亮（暂停三色循环，红灯常亮）
  *    发 '2' : 红灯灭（保持暂停，LED 全灭）
  *    发 '3' : 蜂鸣器响（持续 SOS 音）
  *    发 '4' : 蜂鸣器不响（静音）
  *    发其它字符：仅回显，不改变状态
  *
  *  按键：
  *    K1 (PA0)  按下：暂停 / 继续 三色循环（继续时从头红灯开始）
  *    K2 (PC13) 按下：切换蜂鸣器 SOS 开 / 关
  *
  *  串口参数：USART1，PA9(TX)/PA10(RX)，115200-8-N-1
  *  LED 硬件：共阳极、低电平点亮（R=PB5, G=PB0, B=PB1）
  */

/* ---------- SysTick 系统节拍 ---------- */
#define SYSTICK_MS_TICKS         (SystemCoreClock / 1000U)  /* 1ms 重载值 */
#define LED_ON_MS                500U                       /* 每色点亮 500ms */
#define LED_OFF_MS               100U                       /* 切换间熄灭 100ms */
#define KEY_DEBOUNCE_MS          20U

/* 串口命令码 */
#define CMD_RED_ON              '1'
#define CMD_RED_OFF             '2'
#define CMD_BEEP_ON             '3'
#define CMD_BEEP_OFF            '4'

static volatile uint32_t g_uwTick = 0U;   /* 1ms 累加的系统时基 */

/** @brief SysTick 中断服务函数：每 1ms 累加一次 */
void SysTick_Handler(void)
{
    g_uwTick++;
}

/* 三色循环序列：红 / 绿 / 蓝（单色，不带组合色） */
static const uint8_t s_color_seq[] =
{
    RGB_COLOR_R,
    RGB_COLOR_G,
    RGB_COLOR_B
};
#define COLOR_SEQ_NUM   (sizeof(s_color_seq) / sizeof(s_color_seq[0]))

/* LED 当前阶段：点亮 / 熄灭 */
typedef enum
{
    LED_PHASE_ON = 0U,
    LED_PHASE_OFF = 1U
} LedPhase_t;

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
                event = 1U;
            }
        }
    }

    return event;
}

int main(void)
{
    uint8_t   color_idx = 0U;          /* 当前颜色序号：0=红 1=绿 2=蓝 */
    LedPhase_t phase = LED_PHASE_ON;   /* 当前阶段 */
    uint8_t   demo_on = 1U;            /* 1 = 循环运行, 0 = 暂停 */
    uint32_t  phase_tick;              /* 本阶段开始时刻（ms） */
    uint32_t  prev_tick;
    uint32_t  now;
    uint32_t  dt;
    uint8_t   cmd;

    /* 配置 SysTick：1ms 中断一次，作为系统时基 */
    SysTick_Config(SYSTICK_MS_TICKS);

    /* 初始化各模块 */
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();
    USART1_Init();               /* 上电打印提示 */

    /* 上电立即点亮红灯，不再等第一个 500ms */
    RGB_LED_SetColor(s_color_seq[color_idx]);
    phase = LED_PHASE_ON;
    phase_tick = g_uwTick;
    prev_tick  = g_uwTick;

    while (1)
    {
        now = g_uwTick;
        dt = now - prev_tick;    /* 距上次循环经过的毫秒数 */
        prev_tick = now;

        /* ---------- 串口命令处理 ---------- */
        cmd = g_uart_cmd;
        if (cmd != 0U)
        {
            g_uart_cmd = 0U;     /* 先清零，避免重复执行 */

            switch (cmd)
            {
                case CMD_RED_ON:         /* 发 1：红灯亮 */
                    demo_on = 0U;        /* 暂停三色循环，否则会被状态机切走 */
                    RGB_LED_SetColor(RGB_COLOR_R);
                    phase = LED_PHASE_ON;
                    break;

                case CMD_RED_OFF:        /* 发 2：红灯灭 */
                    demo_on = 0U;
                    RGB_LED_Off();
                    break;

                case CMD_BEEP_ON:        /* 发 3：蜂鸣器响 */
                    BEEP_Set(1U);
                    break;

                case CMD_BEEP_OFF:       /* 发 4：蜂鸣器不响 */
                    BEEP_Set(0U);
                    break;

                default:
                    break;
            }
        }

        /* K1：暂停 / 继续 三色循环 */
        if (Key_PressEvent(KEY1_IS_PRESSED() ? 1U : 0U, &s_key1) != 0U)
        {
            demo_on = (demo_on == 0U) ? 1U : 0U;
            if (demo_on == 0U)
            {
                RGB_LED_Off();
            }
            else
            {
                color_idx = 0U;
                RGB_LED_SetColor(s_color_seq[color_idx]);
                phase = LED_PHASE_ON;
                phase_tick = now;
            }
        }

        /* K2：切换蜂鸣器 SOS */
        if (Key_PressEvent(KEY2_IS_PRESSED() ? 1U : 0U, &s_key2) != 0U)
        {
            BEEP_Toggle();
        }

        /* 三色闪烁状态机：亮 500ms -> 灭 100ms -> 下一色 */
        if (demo_on != 0U)
        {
            if ((phase == LED_PHASE_ON) && ((now - phase_tick) >= LED_ON_MS))
            {
                /* 点亮时间到：熄灭，进入 OFF 阶段 */
                RGB_LED_Off();
                phase = LED_PHASE_OFF;
                phase_tick = now;
            }
            else if ((phase == LED_PHASE_OFF) && ((now - phase_tick) >= LED_OFF_MS))
            {
                /* 熄灭时间到：切换到下一种颜色并点亮 */
                color_idx++;
                if (color_idx >= COLOR_SEQ_NUM)
                {
                    color_idx = 0U;   /* 蓝 -> 红，循环 */
                }
                RGB_LED_SetColor(s_color_seq[color_idx]);
                phase = LED_PHASE_ON;
                phase_tick = now;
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
