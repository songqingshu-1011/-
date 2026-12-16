#include "key_task.h"
#include "app_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * 按键任务模块（原 keycrl/bsp_key.c 改造）
 * ============================================================
 * 【关键改动点 1】裸机 KEY1_Scan() 使用 Delay_ms(20) 阻塞消抖、并 while 等释放，
 *   在裸机主循环里会卡住整个系统；移植后改为"基于系统节拍的非阻塞消抖"，
 *   任务每次扫描完就 vTaskDelay(1) 让出 CPU，绝不阻塞其它任务。
 * 【关键改动点 2】裸机里检测到 K1/K2 后直接调用 RGB_LED_SetColor()/BEEP_Toggle()；
 *   移植后只往队列发命令，由 LED/BEEP 任务各自执行，任务之间零耦合。
 * ============================================================ */

#define KEY_DEBOUNCE_MS     20U
#define TASK_TICK_MS        (1000U / configTICK_RATE_HZ)   /* 10ms */

typedef struct
{
    uint8_t  last_level;    /* 上次采样电平 */
    uint8_t  stable_level;  /* 消抖后稳定电平 */
    uint32_t change_tick;   /* 电平变化时刻(ms) */
} Key_Debounce_t;

static Key_Debounce_t s_key1 = {0U, 0U, 0U};
static Key_Debounce_t s_key2 = {0U, 0U, 0U};

/** @brief 检测一次稳定的按键"按下"沿（高电平），逻辑与原主循环一致 */
static uint8_t Key_PressEvent(uint8_t level, Key_Debounce_t *key, uint32_t now)
{
    uint8_t event = 0U;

    if (level != key->last_level)
    {
        key->last_level  = level;
        key->change_tick = now;
    }
    else if ((now - key->change_tick) >= KEY_DEBOUNCE_MS)
    {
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

/** @brief 硬件初始化：K1/K2 内部下拉输入 */
void KEY_Task_HWInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(KEY1_GPIO_CLK | KEY2_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = KEY1_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(KEY1_GPIO_PORT, &GPIO_InitStructure);

    GPIO_InitStructure.GPIO_Pin   = KEY2_GPIO_PIN;
    GPIO_Init(KEY2_GPIO_PORT, &GPIO_InitStructure);
}

/**
  * @brief  按键任务入口
  * @note   用 xTaskGetTickCount() 取毫秒时基（替代裸机 DHT11_GetTick()），
  *         因为 SysTick 已由 FreeRTOS 内核接管。
  */
void KeyTask(void *argument)
{
    uint32_t now;
    SysCmd_t cmd;

    (void)argument;

    for (;;)
    {
        /* FreeRTOS 毫秒时基：tick 数 * 每 tick 毫秒数 */
        now = xTaskGetTickCount() * TASK_TICK_MS;

        /* K1 -> 红灯亮/灭切换命令 */
        if (Key_PressEvent(KEY1_IS_PRESSED() ? 1U : 0U, &s_key1, now) != 0U)
        {
            cmd = CMD_LED_TOGGLE;
            (void)xQueueSend(g_ledQueue, &cmd, 0U);   /* 非阻塞发送 */
        }

        /* K2 -> 蜂鸣器 SOS 开/关命令 */
        if (Key_PressEvent(KEY2_IS_PRESSED() ? 1U : 0U, &s_key2, now) != 0U)
        {
            cmd = CMD_BEEP_TOGGLE;
            (void)xQueueSend(g_beepQueue, &cmd, 0U);
        }

        /* 扫描周期 1 tick，主动让出 CPU */
        vTaskDelay(1U);
    }
}

/*********************************************END OF FILE*********************************************/
