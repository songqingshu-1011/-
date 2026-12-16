#ifndef __BSP_USART_H
#define __BSP_USART_H

#include "stm32f10x.h"

/*
 * USART1 串口模块（头文件内实现）
 * ------------------------------------------------------------------
 *   TX = PA9（复用推挽），RX = PA10（浮空输入）
 *   115200-8-N-1，接收中断逐字符回显
 *   采用寄存器直接操作，不依赖 stm32f10x_usart.c / misc.c，
 *   因此 Keil 工程里不需要新增任何源文件，避免工程文件被覆盖后丢代码。
 *
 *   串口命令（回显的同时写入 g_uart_cmd，由主循环执行）：
 *     '1' = 红灯亮    '2' = 红灯灭
 *     '3' = 蜂鸣器响  '4' = 蜂鸣器不响
 */

#define USART1_BAUDRATE         115200U

/* 寄存器位宏直接使用 stm32f10x.h 中已有的定义 */

/* 串口命令缓存：接收中断写入，主循环读取后清零 */
volatile uint8_t g_uart_cmd = 0U;

/**
 * @brief  发送单个字节（阻塞等待发送寄存器空）
 */
static void USART1_SendByte(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0U)
    {
        /* 等待上一个字节移入发送移位寄存器 */
    }
    USART1->DR = data;
}

/**
 * @brief  发送字符串，遇到 '\0' 结束
 */
static void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str++);
    }
}

/**
 * @brief  初始化 USART1，并打印一次开机提示
 */
static void USART1_Init(void)
{
    uint32_t tmp;

    /* 开启 GPIOA 与 USART1 时钟 */
    RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN);

    /* PA9 = AF_PP 50MHz (CNF=10, MODE=11 -> 0xB) */
    tmp = GPIOA->CRH;
    tmp &= ~(0xFUL << 4);
    tmp |=  (0xBUL << 4);
    /* PA10 = 浮空输入 (CNF=01, MODE=00 -> 0x4) */
    tmp &= ~(0xFUL << 8);
    tmp |=  (0x4UL << 8);
    GPIOA->CRH = tmp;

    /* 波特率：SystemCoreClock / 115200（72MHz 时为 625 = 0x0271） */
    USART1->BRR = (uint16_t)(SystemCoreClock / USART1_BAUDRATE);

    /* UE | RXNEIE | TE | RE */
    USART1->CR1 = USART_CR1_UE | USART_CR1_RXNEIE | USART_CR1_TE | USART_CR1_RE;
    USART1->CR2 = 0U;
    USART1->CR3 = 0U;

    /* 使能 USART1 中断 */
    NVIC_SetPriority(USART1_IRQn, 0U);
    NVIC_EnableIRQ(USART1_IRQn);

    g_uart_cmd = 0U;

    /* 上电打印一次提示（与 Task08 DHT11 调试助手截图一致） */
    USART1_SendString("\r\n==== Task08 DHT11 -> USART1 -> PC (SysTick timing) ====\r\n");
    USART1_SendString("Baud 115200 8-N-1. Sampling DHT11 every 2 seconds.\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP. Type a char to echo.\r\n");
}

/**
 * @brief  USART1 接收中断：原样回显收到的字符，并解析控制命令
 */
void USART1_IRQHandler(void)
{
    uint8_t ch;

    if ((USART1->SR & USART_SR_RXNE) != 0U)
    {
        /* 读 SR 再读 DR 会清除 RXNE */
        ch = (uint8_t)USART1->DR;

        /* 先原样回显，保证"发一个回一个" */
        USART1_SendByte(ch);

        /* 控制命令 '1'~'4' 只置标志，具体动作交给主循环 */
        if ((ch >= '1') && (ch <= '4'))
        {
            g_uart_cmd = ch;
        }
    }
}

#endif /* __BSP_USART_H */

/*********************************END OF FILE********************************/
