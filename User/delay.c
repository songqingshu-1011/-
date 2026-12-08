#include "delay.h"

/**
  * @brief  Initialize/reset SysTick for the polling delay.
  * @param  None
  * @retval None
  */
void Delay_Init(void)
{
    SysTick->CTRL = 0U;
}

/**
  * @brief  Delay for one millisecond using SysTick (polling, no interrupt).
  * @param  None
  * @retval None
  */
static void Delay_1ms(void)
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
void Delay_ms(uint32_t ms)
{
    while (ms > 0U)
    {
        Delay_1ms();
        ms--;
    }
}
