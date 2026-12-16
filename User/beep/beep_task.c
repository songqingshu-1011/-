#include "beep_task.h"
#include "app_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * 蜂鸣器任务模块（原 beep.c 改造）
 * ============================================================
 * SOS 节奏（与原版完全一致）：... --- ...（三短三长三短）
 *   短=150ms 长=450ms 码元间隔=150ms 字母间隔=450ms 一轮间隔=1050ms
 *
 * 【关键改动点】裸机版由 while(1) 每次循环调用 BEEP_SOS_Tick(dt) 推进节奏；
 *   移植后蜂鸣器任务自己：
 *     1) 非阻塞读取命令队列（超时 0），处理 K2/串口命令；
 *     2) 用 vTaskDelay(1 tick) 作为 10ms 节拍源，推进 SOS 状态机；
 *     3) 延时期间主动让出 CPU，供其它同优先级任务运行。
 * ============================================================ */

#define BEEP_SOS_UNIT_MS        150U
#define BEEP_SOS_DOT_MS         (1U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_DASH_MS        (3U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_GAP_MS         (1U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_LETTER_GAP_MS  (3U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_REPEAT_GAP_MS  (7U * BEEP_SOS_UNIT_MS)

/* 每个 tick 的毫秒数：configTICK_RATE_HZ=100 -> 10ms */
#define TASK_TICK_MS            (1000U / configTICK_RATE_HZ)

static const uint16_t s_sos_pattern[] =
{
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_LETTER_GAP_MS,

    BEEP_SOS_DASH_MS, BEEP_SOS_GAP_MS,
    BEEP_SOS_DASH_MS, BEEP_SOS_GAP_MS,
    BEEP_SOS_DASH_MS, BEEP_SOS_LETTER_GAP_MS,

    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_REPEAT_GAP_MS
};
#define BEEP_SOS_PATTERN_LEN  (sizeof(s_sos_pattern) / sizeof(s_sos_pattern[0]))

static uint8_t  s_beep_state = 0U;   /* 0=静音, 1=播放 SOS */
static uint8_t  s_sos_step   = 0U;
static uint16_t s_sos_remain = 0U;

/** @brief 按当前节奏段设置引脚电平（偶数段响，奇数段静音） */
static void BEEP_SOS_ApplyLevel(void)
{
    if ((s_sos_step & 1U) == 0U) { BEEP_ON(); } else { BEEP_OFF(); }
}

/** @brief 设置蜂鸣器开关（1=从头播放 SOS, 0=立即静音） */
static void BEEP_Set(uint8_t state)
{
    s_beep_state = (state != 0U) ? 1U : 0U;
    if (s_beep_state != 0U)
    {
        s_sos_step   = 0U;
        s_sos_remain = s_sos_pattern[0];
        BEEP_ON();
    }
    else
    {
        s_sos_remain = 0U;
        BEEP_OFF();
    }
}

/** @brief 非阻塞推进 SOS 节奏（逻辑与原 BEEP_SOS_Tick 完全一致） */
static void BEEP_SOS_Tick(uint16_t ms)
{
    uint16_t left = ms;

    if (s_beep_state == 0U)
    {
        return;
    }

    while (left > 0U)
    {
        if (left < s_sos_remain)
        {
            s_sos_remain -= left;
            left = 0U;
        }
        else
        {
            left -= s_sos_remain;
            s_sos_step++;
            if (s_sos_step >= BEEP_SOS_PATTERN_LEN)
            {
                s_sos_step = 0U;
            }
            s_sos_remain = s_sos_pattern[s_sos_step];
            BEEP_SOS_ApplyLevel();
        }
    }
}

/** @brief 硬件初始化：PA8 推挽输出，默认静音 */
void BEEP_Task_HWInit(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    s_beep_state = 0U;
    s_sos_step   = 0U;
    s_sos_remain = 0U;
    BEEP_OFF();
}

/**
  * @brief  蜂鸣器任务入口
  * @note   每 1 个 tick（10ms）循环一次：先处理命令，再推进 SOS 节奏，
  *         最后 vTaskDelay(1) 主动让出 CPU。
  */
void BeepTask(void *argument)
{
    SysCmd_t cmd;
    uint8_t  selfTest;

    (void)argument;

    /* 【上电自检】短鸣3声：能听到=BEEP任务在跑+PA8硬件正常；听不到=查蜂鸣器/接线 */
    for (selfTest = 0U; selfTest < 3U; selfTest++)
    {
        BEEP_ON();
        vTaskDelay(pdMS_TO_TICKS(150U));
        BEEP_OFF();
        vTaskDelay(pdMS_TO_TICKS(150U));
    }
    s_beep_state = 0U;

    for (;;)
    {
        /* 1) 非阻塞处理所有待处理命令（超时 0，不会卡住任务） */
        while (xQueueReceive(g_beepQueue, &cmd, 0U) == pdTRUE)
        {
            switch (cmd)
            {
                case CMD_BEEP_TOGGLE:
                    BEEP_Set(s_beep_state == 0U ? 1U : 0U);   /* K2 */
                    break;
                case CMD_BEEP_ON:                              /* 串口 '3' */
                    BEEP_Set(1U);
                    break;
                case CMD_BEEP_OFF:                             /* 串口 '4' */
                    BEEP_Set(0U);
                    break;
                default:
                    break;
            }
        }

        /* 2) 推进 SOS 节奏：一个 tick 对应 TASK_TICK_MS 毫秒 */
        BEEP_SOS_Tick((uint16_t)TASK_TICK_MS);

        /* 3) 阻塞 1 个 tick，主动让出 CPU（时间片 / 调度点） */
        vTaskDelay(1U);
    }
}

/*********************************************END OF FILE*********************************************/
