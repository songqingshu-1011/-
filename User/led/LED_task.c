#include "LED_task.h"
#include "app_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * LED 任务模块（原 bsp_rgb_led.c + rgb_demo.c 改造）
 * ============================================================
 * 【关键改动点】裸机版 LED 状态由主循环里的 K1 分支直接改写；
 *   移植后 LED 任务只做一件事：阻塞等待 g_ledQueue 的命令并控制 LED。
 *   没有命令时任务处于 Blocked 态，完全不占用 CPU。
 * ============================================================ */

static uint8_t s_ledOn = 0U;    /* 0=灭, 1=红灯亮（保留裸机 ledOn 语义） */

/* ---------- 底层引脚操作（供本文件内部使用，逻辑与原 bsp_rgb_led.c 相同） ---------- */
static void RGB_LED_SetColor(uint8_t color)
{
    if (color & RGB_COLOR_R) { RGB_R_ON();  } else { RGB_R_OFF(); }
    if (color & RGB_COLOR_G) { RGB_G_ON();  } else { RGB_G_OFF(); }
    if (color & RGB_COLOR_B) { RGB_B_ON();  } else { RGB_B_OFF(); }
}

static void RGB_LED_Off(void)
{
    GPIO_SetBits(GPIOB, RGB_LED_ALL_PINS);
}

/** @brief 硬件初始化：只配置 GPIO，不启动任何业务流程 */
void LED_Task_HWInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(RGB_LED_R_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = RGB_LED_ALL_PINS;   /* PB5(R) / PB0(G) / PB1(B) */
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOB, &GPIO_InitStructure);

    RGB_LED_Off();          /* 共阳极：上电全灭 */
    s_ledOn = 0U;
}

/** @brief 应用状态：红灯亮 / 灭切换（保留裸机 K1 的业务表现） */
static void LED_Apply(uint8_t on)
{
    s_ledOn = (on != 0U) ? 1U : 0U;
    if (s_ledOn != 0U)
    {
        RGB_LED_SetColor(RGB_COLOR_R);   /* K1 按下 -> 红灯亮 */
    }
    else
    {
        RGB_LED_Off();                   /* 再按 K1 -> 全灭 */
    }
}

/**
  * @brief  LED 任务入口
  * @note   阻塞等待命令：xQueueReceive(portMAX_DELAY) 在未收到命令时
  *         使任务进入 Blocked 态，主动让出 CPU，不参与空转消耗。
  */
void LEDTask(void *argument)
{
    SysCmd_t cmd;
    uint8_t  selfTest;

    (void)argument;

    /* 【上电自检】闪3次：能看到=LED任务在跑+PB5硬件正常；看不到=查灯/接线 */
    for (selfTest = 0U; selfTest < 3U; selfTest++)
    {
        RGB_LED_SetColor(RGB_COLOR_R);   /* 红灯亮 */
        vTaskDelay(pdMS_TO_TICKS(300U));
        RGB_LED_Off();                   /* 灭 */
        vTaskDelay(pdMS_TO_TICKS(300U));
    }
    s_ledOn = 0U;

    for (;;)
    {
        if (xQueueReceive(g_ledQueue, &cmd, portMAX_DELAY) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_LED_TOGGLE:
                    LED_Apply(s_ledOn == 0U ? 1U : 0U);
                    break;
                case CMD_LED_ON:            /* 串口 '1' */
                    LED_Apply(1U);
                    break;
                case CMD_LED_OFF:           /* 串口 '2' */
                    LED_Apply(0U);
                    break;
                default:
                    break;
            }
        }
    }
}

/*********************************************END OF FILE*********************************************/
