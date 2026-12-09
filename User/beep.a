#include "beep.h"
#include "delay.h"

/*
 * SOS Morse code timing (milliseconds):
 *   dot      = 150 ms
 *   dash     = 450 ms (3 dots)
 *   intra gap = 150 ms (between dot/dash)
 *   letter gap = 450 ms (between S / O / S)
 *   repeat gap = 1050 ms (between SOS messages)
 */
#define BEEP_DOT_ON_MS        150U
#define BEEP_DASH_ON_MS       450U
#define BEEP_INTRA_GAP_MS     150U
#define BEEP_LETTER_GAP_MS    450U
#define BEEP_REPEAT_GAP_MS    1050U

/**
  * @brief  Initialize PA8 as the buzzer control pin.
  * @param  None
  * @retval None
  */
void BEEP_Init(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    RCC_APB2PeriphClockCmd(BEEP_GPIO_CLK, ENABLE);

    GPIO_InitStructure.GPIO_Pin   = BEEP_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(BEEP_GPIO_PORT, &GPIO_InitStructure);

    /* PNP driver: output high keeps the buzzer off */
    BEEP_OFF();
}

/**
  * @brief  Play one tone: buzzer on for on_ms, then off for off_ms.
  * @param  on_ms:  duration of the sound
  * @param  off_ms: duration of the following silence
  * @retval None
  */
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms)
{
    BEEP_ON();
    Delay_ms(on_ms);
    BEEP_OFF();
    Delay_ms(off_ms);
}

/**
  * @brief  Play standard SOS: three short, three long, three short.
  * @param  None
  * @retval None
  */
void BEEP_SOS(void)
{
    uint8_t i;

    /* S: three short dots */
    for (i = 0; i < 3; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* O: three long dashes */
    for (i = 0; i < 3; i++)
    {
        BEEP_Tone(BEEP_DASH_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* S: three short dots */
    for (i = 0; i < 3; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_REPEAT_GAP_MS - BEEP_INTRA_GAP_MS);
}
