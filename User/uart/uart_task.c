#include "uart_task.h"
#include "app_task.h"
#include "dht11/dht11_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * 串口任务模块（原 bsp_usart.h 改造）
 * ============================================================
 * 【关键改动点 1：中断里不能做耗时操作】
 *   裸机 USART1_IRQHandler 里直接回显、并写全局变量 g_uart_cmd。
 *   移植后中断只做一件事：xQueueSendFromISR() 把收到的字符放入队列，
 *   回显与命令解析交给 UART 任务在任务上下文完成。
 *
 * 【关键改动点 2：中断优先级必须 >= 5】
 *   调用 FromISR API 的中断，其数值优先级必须 >= configLIBRARY_MAX_SYSCALL_
 *   INTERRUPT_PRIORITY(5)。裸机原来设为 0（最高），在 FreeRTOS 下会破坏
 *   内核临界区，必须改为 5。
 *
 * 【关键改动点 3：取消全局变量 g_uart_cmd】
 *   该变量原本"中断写、主循环读"，是典型竞态源。移植后完全由队列取代。
 * ============================================================ */

/* 串口接收队列句柄：中断 -> UART 任务（在 UART_Task_HWInit 中创建） */
static QueueHandle_t s_uartRxQueue;

/* ---------- 底层字节发送（阻塞等待 TXE，逻辑与原版相同） ---------- */
static void USART1_SendByte(uint8_t data)
{
    while ((USART1->SR & USART_SR_TXE) == 0U)
    {
    }
    USART1->DR = data;
}

static void USART1_SendString(const char *str)
{
    while (*str != '\0')
    {
        USART1_SendByte((uint8_t)*str++);
    }
}

/** @brief 发送无符号十进制数（不依赖 printf 重定向，与原版一致） */
static void USART1_SendDec(uint32_t value)
{
    char    digits[10];
    uint8_t len = 0U;

    do
    {
        digits[len++] = (char)('0' + (value % 10U));
        value /= 10U;
    } while (value != 0U);

    while (len > 0U)
    {
        USART1_SendByte((uint8_t)digits[--len]);
    }
}

/** @brief 打印一行温湿度：Temp:29C Humi:16%（格式与原版完全一致） */
static void USART1_PrintDHT11(const DHT11_Data_t *data)
{
    USART1_SendString("Temp:");
    if (data->temp_int < 0)
    {
        USART1_SendByte((uint8_t)'-');
        USART1_SendDec((uint32_t)(-(int16_t)data->temp_int));
    }
    else
    {
        USART1_SendDec((uint32_t)data->temp_int);
    }
    USART1_SendString("C Humi:");
    USART1_SendDec((uint32_t)data->humi_int);
    USART1_SendString("%\r\n");
}

/** @brief 读取失败错误提示（与原版一致） */
static void USART1_PrintDHT11Error(uint8_t err)
{
    switch (err)
    {
        case DHT11_ERR_NO_RESP_LOW:   USART1_SendString("DHT11 ERR: no response (check SDA / pull-up)\r\n"); break;
        case DHT11_ERR_NO_RESP_HIGH:  USART1_SendString("DHT11 ERR: response high timeout\r\n"); break;
        case DHT11_ERR_NO_DATA_START: USART1_SendString("DHT11 ERR: data start timeout\r\n"); break;
        case DHT11_ERR_BIT_TIMEOUT:   USART1_SendString("DHT11 ERR: bit timeout\r\n"); break;
        case DHT11_ERR_CHECKSUM:      USART1_SendString("DHT11 ERR: checksum\r\n"); break;
        case DHT11_ERR_IDLE_LOW:      USART1_SendString("DHT11 ERR: idle line low (check wiring)\r\n"); break;
        default: break;
    }
}

/** @brief 硬件初始化：PA9/PA10 + 115200 + 中断优先级改为 5 */
void UART_Task_HWInit(void)
{
    uint32_t tmp;

    /* 接收队列必须在使能串口中断之前创建好 */
    s_uartRxQueue = xQueueCreate(16U, sizeof(uint8_t));
    configASSERT(s_uartRxQueue != NULL);

    RCC->APB2ENR |= (RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN);

    /* PA9 = AF_PP 50MHz (0xB), PA10 = 浮空输入 (0x4) */
    tmp = GPIOA->CRH;
    tmp &= ~(0xFUL << 4);
    tmp |=  (0xBUL << 4);
    tmp &= ~(0xFUL << 8);
    tmp |=  (0x4UL << 8);
    GPIOA->CRH = tmp;

    USART1->BRR  = (uint16_t)(SystemCoreClock / USART1_BAUDRATE);
    USART1->CR1  = USART_CR1_UE | USART_CR1_RXNEIE | USART_CR1_TE | USART_CR1_RE;
    USART1->CR2  = 0U;
    USART1->CR3  = 0U;

    /* 【改动】原版为 0（最高优先级）；FromISR API 要求数值优先级 >= 5 */
    NVIC_SetPriority(USART1_IRQn, configLIBRARY_MAX_SYSCALL_INTERRUPT_PRIORITY);
    /* 中断使能放到 UartTask() 中（调度器启动后），避免启动前触发 FromISR */

    USART1_SendString("\r\n==== FreeRTOS Demo: DHT11 + LED + BEEP + KEY + UART ====\r\n");
    USART1_SendString("Baud 115200 8-N-1. Cmd: 1=LED on 2=LED off 3=BEEP on 4=BEEP off\r\n");
    USART1_SendString("KEY1 toggles LED, KEY2 toggles BEEP. Echo enabled.\r\n");
}

/**
  * @brief USART1 接收中断：只入队，不做业务（原版在此直接回显+置全局变量）
  */
void USART1_IRQHandler(void)
{
    uint8_t ch;
    BaseType_t xHigherPriorityTaskWoken = pdFALSE;

    if ((USART1->SR & USART_SR_RXNE) != 0U)
    {
        ch = (uint8_t)USART1->DR;    /* 读 SR 再读 DR 清 RXNE */
        (void)xQueueSendFromISR(s_uartRxQueue, &ch, &xHigherPriorityTaskWoken);
        portYIELD_FROM_ISR(xHigherPriorityTaskWoken);
    }
}

/**
  * @brief 串口任务入口：串口字符回显/命令解析 + DHT11 数据打印
  * @note   两个数据源都用队列接收，无数据时任务阻塞，不占用 CPU。
  */
void UartTask(void *argument)
{
    uint8_t  ch;
    DhtMsg_t dhtMsg;
    SysCmd_t cmd;

    (void)argument;

    /* 调度器已启动，此时使能串口中断才是安全的 */
    NVIC_EnableIRQ(USART1_IRQn);

    for (;;)
    {
        /* 1) 串口接收：先回显（保持"发一个回一个"表现），再解析命令 */
        if (xQueueReceive(s_uartRxQueue, &ch, 0U) == pdTRUE)
        {
            USART1_SendByte(ch);       /* 原样回显，上层表现不变 */

            switch (ch)
            {
                case '1':              /* 红灯亮 */
                    cmd = CMD_LED_ON;
                    (void)xQueueSend(g_ledQueue, &cmd, 0U);
                    break;
                case '2':              /* 红灯灭 */
                    cmd = CMD_LED_OFF;
                    (void)xQueueSend(g_ledQueue, &cmd, 0U);
                    break;
                case '3':              /* 蜂鸣器响 */
                    cmd = CMD_BEEP_ON;
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;
                case '4':              /* 蜂鸣器不响 */
                    cmd = CMD_BEEP_OFF;
                    (void)xQueueSend(g_beepQueue, &cmd, 0U);
                    break;
                default:
                    break;             /* 其它字符只回显，不改状态 */
            }
        }

        /* 2) DHT11 数据/错误：由 DHT11 任务通过队列送来 */
        if (xQueueReceive(g_dhtQueue, &dhtMsg, 0U) == pdTRUE)
        {
            if (dhtMsg.valid != 0U)
            {
                USART1_PrintDHT11(&dhtMsg.data);
            }
            else
            {
                USART1_PrintDHT11Error(dhtMsg.err);
            }
        }

        /* 3) 让出 CPU（本任务无阻塞等待长延时，用 1 tick 主动调度） */
        vTaskDelay(1U);
    }
}

/*********************************************END OF FILE*********************************************/
