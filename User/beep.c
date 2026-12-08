#include "beep.h"

/* Timing constants for the "two short, one long" pattern (milliseconds). */
#define BEEP_SHORT_ON_MS     100U
#define BEEP_SHORT_OFF_MS    150U
#define BEEP_LONG_ON_MS      600U
#define BEEP_LONG_OFF_MS     1000U

/**
  * @brief  Delay for one millisecond using SysTick (polling, no interrupt).
  * @param  None
  * @retval None
  */
static void BEEP_Delay_1ms(void)
{
    /* SystemCoreClock is set by SystemInit() before main() */
    SysTick->CTRL = 0U;
    SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;
    SysTick->VAL  = 0U;
    /* CLKSOURCE = 1: core clock; ENABLE = 1 */
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;

    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
    {
        /* wait until the counter reaches zero */
    }

    SysTick->CTRL = 0U;
}

/**
  * @brief  Millisecond delay.
  * @param  ms: number of milliseconds to wait
  * @retval None
  */
void BEEP_Delay_ms(uint32_t ms)
{
    while (ms > 0U)
    {
        BEEP_Delay_1ms();
        ms--;
    }
}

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
    BEEP_Delay_ms(on_ms);
    BEEP_OFF();
    BEEP_Delay_ms(off_ms);
}

/**
  * @brief  Play the pattern: short, short, long (then a pause).
  * @param  None
  * @retval None
  */
void BEEP_TwoShortOneLong(void)
{
    BEEP_Tone(BEEP_SHORT_ON_MS, BEEP_SHORT_OFF_MS);
    BEEP_Tone(BEEP_SHORT_ON_MS, BEEP_SHORT_OFF_MS);
    BEEP_Tone(BEEP_LONG_ON_MS,  BEEP_LONG_OFF_MS);
}
