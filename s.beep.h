#ifndef __BEEP_H
#define __BEEP_H

#include "stm32f10x.h"

/*
 * Fire "Zhizhe" (Pathfinder) board buzzer:
 *   MCU pin  : PA8 (STM32F103VET6)
 *   Driver   : S8550 PNP transistor, base driven through R9 = 1K
 *   Polarity : LOW  -> buzzer ON
 *              HIGH -> buzzer OFF
 */
#define BEEP_GPIO_PORT      GPIOA
#define BEEP_GPIO_CLK       RCC_APB2Periph_GPIOA
#define BEEP_GPIO_PIN       GPIO_Pin_8

/* Low-level (active-low) pin control */
#define BEEP_ON()           GPIO_ResetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)
#define BEEP_OFF()          GPIO_SetBits(BEEP_GPIO_PORT, BEEP_GPIO_PIN)

void BEEP_Init(void);
void BEEP_Set(uint8_t state);                  /* 1 = sound, 0 = silent */
void BEEP_Tone(uint16_t on_ms, uint16_t off_ms);
void BEEP_SOS(void);                           /* ... --- ... */

#endif /* __BEEP_H */
