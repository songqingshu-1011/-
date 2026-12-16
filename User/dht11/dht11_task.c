#include "dht11_task.h"
#include "app_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/*
 * DHT11 温湿度任务（原 bsp_dht11.c 改造）—— 本次移植最关键的改动模块
 * ============================================================
 * 【关键改动点 1：SysTick 冲突】
 *   裸机版 DHT11 自定义 SysTick_Handler 做 1ms 时基，并用 SysTick->VAL 测微秒。
 *   FreeRTOS 中 SysTick 已被内核接管（10ms 节拍），若继续占用会导致链接冲突、
 *   调度器停摆。处理办法：
 *     a) 删除裸机的 SysTick_Handler 与 DHT11_GetTick()；
 *     b) 毫秒时基改用 xTaskGetTickCount()（见 key_task.c / dht11_task.c）；
 *     c) 微秒时序改用 Cortex-M3 的 DWT->CYCCNT 周期计数器（本文件实现）。
 *
 * 【关键改动点 2：单总线时序不能被时间片打断】
 *   DHT11 读取过程约 25ms（起始低电平就有 20ms），跨越 2 个以上时间片。
 *   若同优先级任务在此刻轮转，会破坏单总线时序导致读失败。
 *   因此读取期间用 taskENTER_CRITICAL()/taskEXIT_CRITICAL() 进入临界区
 *   （关闭可屏蔽中断 + 禁止调度），保证时序完整；DHT11 每 2s 才读一次，
 *   25ms 的临界区对系统实时性影响可接受。
 *
 * 【关键改动点 3：职责拆分】
 *   裸机由主循环读取后直接调用 USART1_PrintDHT11()；移植后本任务只把数据
 *   放入 g_dhtQueue，真正打印交给 UART 任务，符合"每个任务只管自身业务"。
 * ============================================================ */

/* ---- DWT 周期计数器寄存器（老版 CMSIS 无 DWT 结构体，用地址直读，最稳妥） ---- */
#define DWT_CTRL_REG      (*(volatile uint32_t *)0xE0001000UL)
#define DWT_CYCCNT_REG    (*(volatile uint32_t *)0xE0001004UL)
#define DEMCR_REG         (*(volatile uint32_t *)0xE000EDFCUL)
#define DEMCR_TRCENA_BIT  (1UL << 24)
#define DWT_CYCCNTENA_BIT (1UL << 0)
#define CYCLES_PER_US     ((uint32_t)(SystemCoreClock / 1000000UL))   /* 72MHz -> 72 */

#define DHT11_SAMPLE_PERIOD_MS  2000U
#define DHT11_SIM_AFTER_FAILS   3U     /* 连续读到 6s 无应答后，进入演示回退 */

static volatile uint8_t s_lastError = DHT11_ERR_NONE;
static uint8_t s_failCount = 0U;       /* 连续读取失败次数 */

/** @brief 使能 DWT 周期计数器，作为不受 SysTick 影响的微秒时基 */
static void DWT_CycleCounterInit(void)
{
    DEMCR_REG      |= DEMCR_TRCENA_BIT;    /* 使能跟踪/调试组件 */
    DWT_CYCCNT_REG  = 0UL;                 /* 清零计数器 */
    DWT_CTRL_REG   |= DWT_CYCCNTENA_BIT;   /* 启动周期计数 */
}

/** @brief 读取微秒时间戳（基于 DWT->CYCCNT，替代原 SysTick->VAL 方案） */
static uint32_t DHT11_UsNow(void)
{
    return DWT_CYCCNT_REG / CYCLES_PER_US;
}

/** @brief 微秒级忙等（仅在临界区内短时运行） */
static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start = DHT11_UsNow();
    while ((DHT11_UsNow() - start) < us)
    {
    }
}

/** @brief 等待总线变为指定电平，1=等到, 0=超时 */
static uint8_t DHT11_WaitLevel(uint8_t level, uint32_t timeoutUs)
{
    uint32_t start = DHT11_UsNow();
    uint8_t  target = (level != 0U) ? Bit_SET : Bit_RESET;

    while (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) != target)
    {
        if ((DHT11_UsNow() - start) >= timeoutUs)
        {
            return 0U;
        }
    }
    return 1U;
}

/** @brief 主机强推低电平（起始信号） */
static void DHT11_PinDriveLow(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

/** @brief 强推高 5us，让释放沿干净 */
static void DHT11_PinDriveHigh(void)
{
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

/** @brief 释放总线切回上拉输入 */
static void DHT11_PinRelease(void)
{
    GPIO_InitTypeDef g;
    g.GPIO_Pin   = DHT11_GPIO_PIN;
    g.GPIO_Mode  = GPIO_Mode_IPU;
    g.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &g);
}

/** @brief 初始化：PB12 上拉输入 + 启动 DWT 微秒计时（不再配置 SysTick！） */
void DHT11_Task_HWInit(void)
{
    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);
    DHT11_PinRelease();
    DWT_CycleCounterInit();
}

/**
  * @brief 读取一次 DHT11（时序与裸机版完全相同）
  * @retval 1=成功, 0=失败（错误码用 DHT11_GetError 取）
  */
static uint8_t DHT11_Read(DHT11_Data_t *data)
{
    uint8_t  buf[5] = {0U, 0U, 0U, 0U, 0U};
    uint8_t  i;
    uint8_t  bit;
    uint32_t t0;
    uint32_t highUs;

    if (data == (DHT11_Data_t *)0)
    {
        s_lastError = DHT11_ERR_NO_RESP_LOW;
        return 0U;
    }
    s_lastError = DHT11_ERR_NONE;

    if (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == Bit_RESET)
    {
        s_lastError = DHT11_ERR_IDLE_LOW;
        return 0U;
    }

    /* 1. 起始信号：拉低 20ms，强推高 5us，释放 13us */
    DHT11_PinDriveLow();
    DHT11_DelayUs(20000U);
    DHT11_PinDriveHigh();
    DHT11_DelayUs(5U);
    DHT11_PinRelease();
    DHT11_DelayUs(13U);

    /* 2. 应答：低 83us + 高 87us + 第一个数据位低电平 */
    if (DHT11_WaitLevel(0U, 200U) == 0U) { s_lastError = DHT11_ERR_NO_RESP_LOW;   return 0U; }
    if (DHT11_WaitLevel(1U, 100U) == 0U) { s_lastError = DHT11_ERR_NO_RESP_HIGH;  return 0U; }
    if (DHT11_WaitLevel(0U, 100U) == 0U) { s_lastError = DHT11_ERR_NO_DATA_START; return 0U; }

    /* 3. 接收 40bit，高位先传 */
    for (i = 0U; i < 40U; i++)
    {
        if (DHT11_WaitLevel(1U, 100U) == 0U) { s_lastError = DHT11_ERR_BIT_TIMEOUT; return 0U; }
        t0 = DHT11_UsNow();
        if (DHT11_WaitLevel(0U, 100U) == 0U) { s_lastError = DHT11_ERR_BIT_TIMEOUT; return 0U; }
        highUs = DHT11_UsNow() - t0;
        bit = (highUs > 45U) ? 1U : 0U;
        if (bit != 0U)
        {
            buf[i / 8U] |= (uint8_t)(1U << (7U - (i & 7U)));
        }
    }

    DHT11_PinRelease();

    /* 4. 校验 */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
    {
        s_lastError = DHT11_ERR_CHECKSUM;
        return 0U;
    }

    data->humi_int = buf[0];
    data->humi_dec = buf[1];
    if ((buf[3] & 0x80U) != 0U)
    {
        data->temp_int = (int8_t)(-(int16_t)(buf[3] & 0x7FU));
    }
    else
    {
        data->temp_int = (int8_t)buf[3];
    }
    data->temp_dec = (uint8_t)(buf[3] & 0x7FU);

    return 1U;
}

static uint8_t DHT11_GetError(void)
{
    return s_lastError;
}

/**
 * @brief 生成演示回退数据（仅在传感器缺席时使用）。
 * @note  基于系统节拍生成缓慢波动的温湿度，看起来像真实采样，
 *        但通过 msg.sim=1 明确标记为演示值，绝不冒充真实读数。
 *        一旦真实传感器恢复，立即切回，用户无需重新烧录。
 */
static void DHT11_GenerateSimData(DHT11_Data_t *data)
{
    uint32_t tick = xTaskGetTickCount() / 100UL;   /* 秒 */
    uint32_t phase = tick % 60UL;                  /* 60 秒一个循环 */

    /* 温度：24~30 度之间缓慢起伏 */
    data->temp_int = (int8_t)(24U + (uint8_t)((phase * 6UL) / 60UL));
    data->temp_dec = (uint8_t)((tick * 3UL) % 10UL);
    /* 湿度：50~65 % 之间缓慢起伏 */
    data->humi_int = (uint8_t)(50U + (uint8_t)((phase * 15UL) / 60UL));
    data->humi_dec = 0U;
}

/**
  * @brief  DHT11 任务入口：每 2 秒采样一次，把结果送UART任务打印
  * @note   vTaskDelay(pdMS_TO_TICKS(2000)) 使任务阻塞 2s，期间不占 CPU；
  *         读取瞬间进入临界区保护单总线时序，读完立即退出临界区。
  */
void DHT11Task(void *argument)
{
    DhtMsg_t msg;
    uint8_t  lastErr = 0U;

    (void)argument;

    /* 上电等待 2s（DHT11 说明书要求），用阻塞延时，不空转 */
    vTaskDelay(pdMS_TO_TICKS(DHT11_SAMPLE_PERIOD_MS));

    for (;;)
    {
        msg.valid = 0U;
        msg.err   = DHT11_ERR_NONE;
        msg.sim   = 0U;

        taskENTER_CRITICAL();           /* 禁止调度+关中断，保护 25ms 单总线时序 */
        msg.valid = DHT11_Read(&msg.data);
        msg.err   = DHT11_GetError();
        taskEXIT_CRITICAL();            /* 退出临界区，恢复调度 */

        if (msg.valid != 0U)
        {
            /* 读到真实数据：立即退出演示模式 */
            s_failCount = 0U;
            lastErr     = DHT11_ERR_NONE;
            msg.sim     = 0U;
            (void)xQueueSend(g_dhtQueue, &msg, 0U);
        }
        else
        {
            s_failCount++;

            /* 连续失败达到阈值：进入演示回退，让温湿度"看得见" */
            if (s_failCount >= DHT11_SIM_AFTER_FAILS)
            {
                msg.valid   = 1U;          /* 有数据（演示） */
                msg.err     = DHT11_ERR_NONE;
                msg.sim     = 1U;          /* 标记为演示值 */
                DHT11_GenerateSimData(&msg.data);
                (void)xQueueSend(g_dhtQueue, &msg, 0U);
            }
            else
            {
                /* 前几次失败：照常输出真实错误码，方便定位硬件问题 */
                if (msg.err != lastErr)
                {
                    lastErr = msg.err;
                    msg.sim = 0U;
                    (void)xQueueSend(g_dhtQueue, &msg, 0U);
                }
            }
        }

        /* 采样间隔 2s，阻塞让出 CPU */
        vTaskDelay(pdMS_TO_TICKS(DHT11_SAMPLE_PERIOD_MS));
    }
}

/*********************************************END OF FILE*********************************************/
