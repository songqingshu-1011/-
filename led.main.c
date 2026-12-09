#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "bsp_rgb_led.h"

/**
  * @brief  RGB LED 加法混色演示（仅点灯，蜂鸣器不发声）
  *
  *  循环展示以下颜色（每种颜色停留 1 秒）：
  *    1) 红      = R
  *    2) 绿      = G
  *    3) 蓝      = B
  *    4) 黄      = 红 + 绿   (两两结合)
  *    5) 品红    = 红 + 蓝   (两两结合)
  *    6) 青      = 绿 + 蓝   (两两结合)
  *    7) 白      = 红 + 绿 + 蓝 (三色全亮，最后显示)
  *
  *  说明：指南者开发板的 RGB LED 为共阳极，低电平点亮。
  *        硬件已用不同阻值限流电阻（R:470R / G:330R / B:100R）
  *        做亮度补偿，因此三路同时点亮时近似为白色。
  *
  *  注意：保留 BEEP_Init() 是为了让 PA8 输出高电平使蜂鸣器保持静音，
  *        程序不再调用 BEEP_Tone()，所以全程不会有声音。
  */

/* 每种颜色停留时间（毫秒） */
#define RGB_STEP_MS             1000U
/* 白色停留时间（毫秒），比其他颜色稍长 */
#define RGB_WHITE_MS            2000U
/* 每次切换颜色之间的全灭间隔（毫秒） */
#define RGB_GAP_MS              200U

/* 演示序列：颜色 + 停留时间 */
typedef struct
{
    uint8_t  color;
    uint16_t hold_ms;
} RGB_DemoStep_t;

static const RGB_DemoStep_t RGB_DemoSeq[] =
{
    { RGB_COLOR_R,       RGB_STEP_MS  },  /* 红 */
    { RGB_COLOR_G,       RGB_STEP_MS  },  /* 绿 */
    { RGB_COLOR_B,       RGB_STEP_MS  },  /* 蓝 */
    { RGB_COLOR_YELLOW,  RGB_STEP_MS  },  /* 红 + 绿 = 黄  （两两结合） */
    { RGB_COLOR_MAGENTA, RGB_STEP_MS  },  /* 红 + 蓝 = 品红（两两结合） */
    { RGB_COLOR_CYAN,    RGB_STEP_MS  },  /* 绿 + 蓝 = 青  （两两结合） */
    { RGB_COLOR_WHITE,   RGB_WHITE_MS },  /* 红 + 绿 + 蓝 = 白（最后显示） */
};

#define RGB_DEMO_STEP_NUM   (sizeof(RGB_DemoSeq) / sizeof(RGB_DemoSeq[0]))

int main(void)
{
    uint8_t i;

    /* 初始化 SysTick 延时、蜂鸣器（静音）、RGB LED */
    Delay_Init();
    BEEP_Init();        /* PA8 输出高电平 -> 蜂鸣器静音，全程不发声 */
    RGB_LED_Init();

    while (1)
    {
        for (i = 0; i < RGB_DEMO_STEP_NUM; i++)
        {
            /* 切换前先全灭一小会儿，让颜色变化更清晰 */
            RGB_LED_Off();
            Delay_ms(RGB_GAP_MS);

            /* 点亮当前颜色 */
            RGB_LED_SetColor(RGB_DemoSeq[i].color);

            /* 保持该颜色（无蜂鸣器提示音） */
            Delay_ms(RGB_DemoSeq[i].hold_ms);
        }
    }
}

/*********************************************END OF FILE**********************/
