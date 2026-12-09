#include "beep.h"
#include "delay.h"

/*
 * SOS 求救音（非阻塞状态机），以 150 ms 为 1 个时间单位：
 *   短 = 1 单位 (150 ms)，长 = 3 单位 (450 ms)
 *   码元间隔 1 单位，字母间隔 3 单位，一轮结束间隔 7 单位
 *   完整序列：... --- ...（三短、三长、三短）
 *
 * 偶数下标 = 响，奇数下标 = 静音。
 */
#define BEEP_SOS_UNIT_MS        150U
#define BEEP_SOS_DOT_MS         (1U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_DASH_MS        (3U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_GAP_MS         (1U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_LETTER_GAP_MS  (3U * BEEP_SOS_UNIT_MS)
#define BEEP_SOS_REPEAT_GAP_MS  (7U * BEEP_SOS_UNIT_MS)

static const uint16_t s_sos_pattern[] =
{
    /* S：三短 */
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_LETTER_GAP_MS,

    /* O：三长 */
    BEEP_SOS_DASH_MS, BEEP_SOS_GAP_MS,
    BEEP_SOS_DASH_MS, BEEP_SOS_GAP_MS,
    BEEP_SOS_DASH_MS, BEEP_SOS_LETTER_GAP_MS,

    /* S：三短 */
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_GAP_MS,
    BEEP_SOS_DOT_MS,  BEEP_SOS_REPEAT_GAP_MS
};

#define BEEP_SOS_PATTERN_LEN   (sizeof(s_sos_pattern) / sizeof(s_sos_pattern[0]))
#define BEEP_SOS_CYCLE_MS      5100U   /* 上面 18 段之和 */

/* 模块内部状态：0 = 静音, 1 = 正在播放 SOS */
static uint8_t  s_beep_state  = 0U;
static uint8_t  s_sos_step    = 0U;
static uint16_t s_sos_remain  = 0U;

/**
  * @brief  根据当前节奏段设置引脚电平
  * @param  无
  * @retval 无
  */
static void BEEP_SOS_ApplyLevel(void)
{
    if ((s_sos_step & 1U) == 0U)
    {
        BEEP_ON();
    }
    else
    {
        BEEP_OFF();
    }
}

/**
  * @brief  初始化蜂鸣器控制引脚 PA8（推挽输出，默认静音）
  * @param  无
  * @retval 无
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* NPN 驱动：输出低电平使 Q4 截止，蜂鸣器静音 */
    s_beep_state = 0U;
    s_sos_step = 0U;
    s_sos_remain = 0U;
    BEEP_OFF();
}

/**
  * @brief  设置蜂鸣器开关状态（1 开始/继续 SOS，0 立即静音）
  * @param  state: 1 = 播放 SOS, 0 = 静音
  * @retval 无
  */
void BEEP_Set(uint8_t state)
{
    s_beep_state = (state != 0U) ? 1U : 0U;

    if (s_beep_state != 0U)
    {
        /* 每次开启都从头播放 SOS */
        s_sos_step = 0U;
        s_sos_remain = s_sos_pattern[0];
        BEEP_ON();
    }
    else
    {
        s_sos_remain = 0U;
        BEEP_OFF();
    }
}

/**
  * @brief  翻转蜂鸣器开关状态（供 K2 按键调用）
  * @param  无
  * @retval 无
  */
void BEEP_Toggle(void)
{
    BEEP_Set(s_beep_state == 0U ? 1U : 0U);
}

/**
  * @brief  获取当前蜂鸣器开关状态
  * @param  无
  * @retval 1 = SOS 已开启, 0 = 静音
  */
uint8_t BEEP_GetState(void)
{
    return s_beep_state;
}

/**
  * @brief  推进 SOS 节奏（由主循环在延时处调用）
  * @param  ms: 距离上次调用经过的毫秒数
  * @retval 无
  */
void BEEP_SOS_Tick(uint16_t ms)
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

/**
  * @brief  阻塞式播放一轮 SOS（... --- ...），播放完自动静音
  * @param  无
  * @retval 无
  */
void BEEP_SOS(void)
{
    uint16_t i;

    BEEP_Set(1U);
    for (i = 0U; i < BEEP_SOS_CYCLE_MS; i++)
    {
        BEEP_SOS_Tick(1U);
        Delay_ms(1U);
    }
    BEEP_Set(0U);
}
