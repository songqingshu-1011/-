#include "beep.h"
#include "delay.h"

/*
 * Standard Morse timing, one unit = 150 ms:
 *   dot          = 1 unit  (150 ms)
 *   dash         = 3 units (450 ms)
 *   intra-letter gap = 1 unit  (150 ms)
 *   inter-letter gap = 3 units (450 ms)
 *   gap between SOS messages = 7 units (1050 ms)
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
  * @brief  Logical buzzer control: 1 = sound, 0 = silent.
  *         The S8550 PNP driver inverts the pin level.
  * @param  state: 1 turns the buzzer on, 0 turns it off
  * @retval None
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
  * @brief  Play one tone: buzzer on for on_ms, then off for off_ms.
  * @param  on_ms:  duration of the sound
  * @param  off_ms: duration of the following silence
  * @retval None
  */
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms)
{
    BEEP_Set(1U);
    Delay_ms(on_ms);
    BEEP_Set(0U);
    Delay_ms(off_ms);
}

/**
  * @brief  Play SOS: three short, three long, three short (... --- ...),
  *         then pause and repeat.
  * @param  None
  * @retval None
  */
void BEEP_SOS(void)
{
    uint8_t i;

    /* S: three short dots */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* O: three long dashes */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DASH_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_LETTER_GAP_MS - BEEP_INTRA_GAP_MS);

    /* S: three short dots */
    for (i = 0U; i < 3U; i++)
    {
        BEEP_Tone(BEEP_DOT_ON_MS, BEEP_INTRA_GAP_MS);
    }
    Delay_ms(BEEP_REPEAT_GAP_MS - BEEP_INTRA_GAP_MS);
}
