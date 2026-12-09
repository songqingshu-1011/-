#include "beep.h"
#include "delay.h"

/*
 * SOS 摩尔斯电码节奏, 1 个时间单位 = 150 ms:
 *   短音 (dot)  = 1 单位 = 150 ms
 *   长音 (dash) = 3 单位 = 450 ms
 *   音与音之间间隔       = 1 单位 = 150 ms
 *   字母 (S/O/S) 之间间隔 = 3 单位 = 450 ms
 *   两遍 SOS 之间间隔     = 7 单位 = 1050 ms
 */
#define BEEP_DOT_ON_MS        150U
#define BEEP_DASH_ON_MS       450U
#define BEEP_INTRA_GAP_MS     150U
#define BEEP_LETTER_GAP_MS    450U
#define BEEP_REPEAT_GAP_MS    1050U

/**
  * @brief  初始化蜂鸣器控制引脚 PA8 (推挽输出, 默认静音)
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

    /* S8550 PNP 驱动: 输出高电平关闭蜂鸣器 */
    BEEP_OFF();
}

/**
  * @brief  逻辑控制: 1 = 响, 0 = 静音
  *         S8550 PNP 驱动会反相, 这里已完成极性转换
  * @param  state: 1 响, 0 静音
  * @retval 无
  */
void BEEP_Set(uint8_t state)
{
    if (state != 0U)
    {
        BEEP_ON();
    }
    else
    {
        BEEP_OFF();
    }
}

/**
  * @brief  发一个音: 响 on_ms 毫秒, 然后停 off_ms 毫秒
  * @param  on_ms:  响的时长
  * @param  off_ms: 之后的静音时长
  * @retval 无
  */
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms)
{
    BEEP_Set(1U);
    Delay_ms(on_ms);
    BEEP_Set(0U);
    Delay_ms(off_ms);
}

/**
  * @brief  播放标准 SOS 求救信号: 三短 + 三长 + 三短 (... --- ...)
  *         播完后停顿, 然后循环重复
  * @param  无
  * @retval 无
  */
void BEEP_SOS(void)
{
    uint8_t i;

    /* S: 三个短音 */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* O: 三个长音 */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DASH_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* S: 三个短音 */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_REPEAT_GAP_MS - BEEP_INTRA_GAP_MS);
}
