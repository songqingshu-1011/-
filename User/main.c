#include "stm32f10x.h"
#include "delay.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"

/**
  * @brief  智能手环 RGB 灯演示 + 按键控制
  *
  *  功能：
  *    1) RGB 灯循环演示：红 -> 绿 -> 蓝（逐个亮）
  *                       -> 红+绿 -> 红+蓝 -> 绿+蓝（两两结合）
  *                       -> 红+绿+蓝（白，三色全亮）
  *    2) K1 (PA0)  按下：切换 RGB 灯的整体亮 / 灭（全局开关）
  *    3) K2 (PC13) 按下：切换蜂鸣器 SOS 求救音（三短三长三短）开 / 关
  *
  *  硬件：RGB LED 共阳极、低电平点亮（R=PB5, G=PB0, B=PB1）；
  *        蜂鸣器由 NPN 三极管 Q4 驱动，PA8 高电平响、低电平静音；
  *        K1/K2 按键按下为高电平（有 4.7K 下拉电阻）。
  */

/* 每种组合停留时间（毫秒） */
#define RGB_STEP_MS             1000U
/* 白色停留时间（毫秒），比其他颜色稍长 */
#define RGB_WHITE_MS            2000U
/* 每次切换颜色之间的全灭间隔（毫秒） */
#define RGB_GAP_MS              200U
/* 主循环中按键扫描的时间片（毫秒） */
#define KEY_SCAN_SLICE_MS       20U

/* 演示序列：颜色 + 停留时间 */
typedef struct
{
    uint8_t  color;
    uint16_t hold_ms;
} RGB_DemoStep_t;

static const RGB_DemoStep_t RGB_DemoSeq[] =
{
    { RGB_COLOR_R,       RGB_STEP_MS  },  /* 逐个亮：红 */
    { RGB_COLOR_G,       RGB_STEP_MS  },  /* 逐个亮：绿 */
    { RGB_COLOR_B,       RGB_STEP_MS  },  /* 逐个亮：蓝 */
    { RGB_COLOR_RG,      RGB_STEP_MS  },  /* 两两结合：红 + 绿 */
    { RGB_COLOR_RB,      RGB_STEP_MS  },  /* 两两结合：红 + 蓝 */
    { RGB_COLOR_GB,      RGB_STEP_MS  },  /* 两两结合：绿 + 蓝 */
    { RGB_COLOR_WHITE,   RGB_WHITE_MS },  /* 三色全亮：红 + 绿 + 蓝 = 白 */
};

#define RGB_DEMO_STEP_NUM   (sizeof(RGB_DemoSeq) / sizeof(RGB_DemoStep_t))

int main(void)
{
    uint8_t  step = 0U;
    uint16_t elapsed;
    uint8_t  led_enabled = 1U;   /* RGB 灯全局开关：1 = 允许演示, 0 = 全灭 */

    /* 初始化：延时、蜂鸣器（默认静音）、RGB LED、按键 */
    Delay_Init();
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();

    while (1)
    {
        /* 每次循环先处理按键（K1 切灯，K2 切蜂鸣器） */
        if (KEY1_Scan() != 0U)
        {
            led_enabled = (led_enabled == 0U) ? 1U : 0U;
            if (led_enabled == 0U)
            {
                RGB_LED_Off();
            }
        }

        if (KEY2_Scan() != 0U)
        {
            BEEP_Toggle();
        }

        /* 灯被 K1 关闭时，只保持全灭并继续扫描按键 */
        if (led_enabled == 0U)
        {
            Delay_ms(KEY_SCAN_SLICE_MS);
            BEEP_SOS_Tick(KEY_SCAN_SLICE_MS);
            continue;
        }

        /* 点亮当前步骤的颜色 */
        RGB_LED_SetColor(RGB_DemoSeq[step].color);

        /* 分段延时保持颜色，期间持续扫描按键以便及时响应 */
        elapsed = 0U;
        while (elapsed < RGB_DemoSeq[step].hold_ms)
        {
            if (KEY1_Scan() != 0U)
            {
                led_enabled = (led_enabled == 0U) ? 1U : 0U;
                if (led_enabled == 0U)
                {
                    RGB_LED_Off();
                }
                break;
            }

            if (KEY2_Scan() != 0U)
            {
                BEEP_Toggle();
            }

            Delay_ms(KEY_SCAN_SLICE_MS);
            BEEP_SOS_Tick(KEY_SCAN_SLICE_MS);
            elapsed += KEY_SCAN_SLICE_MS;
        }

        if (led_enabled == 0U)
        {
            Delay_ms(KEY_SCAN_SLICE_MS);
            BEEP_SOS_Tick(KEY_SCAN_SLICE_MS);
            continue;
        }

        /* 切换到下一种颜色前先全灭一小会儿 */
        RGB_LED_Off();
        Delay_ms(RGB_GAP_MS);
        BEEP_SOS_Tick(RGB_GAP_MS);

        step++;
        if (step >= RGB_DEMO_STEP_NUM)
        {
            step = 0U;
        }
    }
}

/*********************************************END OF FILE**********************/
