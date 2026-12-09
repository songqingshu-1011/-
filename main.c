#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"
#include "bsp_rgb_led.h"

/**
  * @brief  RGB LED 两两结合演示（仅点灯，蜂鸣器全程不发声）
  *
  *  循环展示以下组合（每种停留 1 秒，白色停留 2 秒）：
  *    1) 红 + 绿   (RGB_COLOR_RG)
  *    2) 红 + 蓝   (RGB_COLOR_RB)
  *    3) 绿 + 蓝   (RGB_COLOR_GB)
  *    4) 白        = 红 + 绿 + 蓝 (RGB_COLOR_WHITE，最后显示)
  *
  *  说明：指南者开发板的 RGB LED 为共阳极，低电平点亮。
  *        硬件已用不同阻值限流电阻做亮度补偿，三路同时点亮时近似白色。
  *
  *  注意：保留 BEEP_Init() 是为了让 PA8 输出低电平使 NPN 三极管 Q4 截止、
  *        蜂鸣器保持静音，程序不调用 BEEP_Tone() / BEEP_SOS()，全程不会有声音。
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
    { RGB_COLOR_RG,    RGB_STEP_MS  },  /* 红 + 绿（两两结合） */
    { RGB_COLOR_RB,    RGB_STEP_MS  },  /* 红 + 蓝（两两结合） */
    { RGB_COLOR_GB,    RGB_STEP_MS  },  /* 绿 + 蓝（两两结合） */
    { RGB_COLOR_WHITE, RGB_WHITE_MS },  /* 红 + 绿 + 蓝 = 白（最后显示） */
};

#define RGB_DEMO_STEP_NUM   (sizeof(RGB_DemoSeq) / sizeof(RGB_DemoSeq[0]))

int main(void)
{
    uint8_t i;

    /* 初始化 SysTick 延时、蜂鸣器（静音）、RGB LED */
    Delay_Init();
    BEEP_Init();        /* PA8 输出低电平 -> Q4 截止 -> 蜂鸣器静音，全程不发声 */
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
