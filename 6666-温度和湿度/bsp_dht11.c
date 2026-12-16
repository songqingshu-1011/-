#include "bsp_dht11.h"

/*
 * 时基说明：
 *   SysTick 每 1ms 中断一次，s_tickMs 提供毫秒计时；
 *   DHT11_UsNow() 结合 s_tickMs 与 SysTick->VAL 得到微秒级时间戳，
 *   用来测量应答信号和每一位数据高电平的宽度（24us / 71us）。
 */
#define DHT11_MS_TICKS        ((uint32_t)(SystemCoreClock / 1000U))     /* SysTick_Config 参数是 tick 数 */
#define DHT11_CYCLES_PER_US   ((uint32_t)(SystemCoreClock / 1000000U)) /* 72MHz -> 72 */

static volatile uint32_t s_tickMs = 0U;
static volatile uint8_t  s_lastError = DHT11_ERR_NONE;

/** @brief SysTick 中断服务函数：1ms 累加一次 */
void SysTick_Handler(void)
{
    s_tickMs++;
}

/** @brief 返回上电以来的毫秒数 */
uint32_t DHT11_GetTick(void)
{
    return s_tickMs;
}

/**
 * @brief 读取当前微秒时间戳（基于 SysTick）
 */
static uint32_t DHT11_UsNow(void)
{
    uint32_t ms;
    uint32_t val;

    /* 防止读到跨越 1ms 边界的不一致值 */
    do
    {
        ms  = s_tickMs;
        val = SysTick->VAL;
    } while (ms != s_tickMs);

    return (ms * 1000U) + ((SysTick->LOAD + 1U - val) / DHT11_CYCLES_PER_US);
}

/**
 * @brief 微秒级延时（忙等，SysTick 中断仍在运行）
 */
static void DHT11_DelayUs(uint32_t us)
{
    uint32_t start = DHT11_UsNow();

    while ((DHT11_UsNow() - start) < us)
    {
        /* 空循环等待 */
    }
}

/**
 * @brief 等待总线变为指定电平
 * @param level: 0 = 等待低电平, 1 = 等待高电平
 * @param timeoutUs: 超时时间（微秒）
 * @retval 1 = 等到了, 0 = 超时
 */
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

/**
 * @brief 主机强推低电平（起始信号）
 */
static void DHT11_PinDriveLow(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_Out_PP;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);

    GPIO_ResetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

/**
 * @brief 强推高电平 5us，让释放沿更干净（此时引脚仍为推挽输出）
 */
static void DHT11_PinDriveHigh(void)
{
    GPIO_SetBits(DHT11_GPIO_PORT, DHT11_GPIO_PIN);
}

/**
 * @brief 释放总线并切回上拉输入（用 MCU 内部上拉，短距离可不外接电阻）
 */
static void DHT11_PinRelease(void)
{
    GPIO_InitTypeDef GPIO_InitStructure;

    GPIO_InitStructure.GPIO_Pin   = DHT11_GPIO_PIN;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPU;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(DHT11_GPIO_PORT, &GPIO_InitStructure);
}

/**
 * @brief 初始化 SysTick 时基与 DHT11 数据引脚
 */
void DHT11_Init(void)
{
    /* 1ms 系统时基：72MHz / 1000 = 72000 ticks */
    (void)SysTick_Config(DHT11_MS_TICKS);

    RCC_APB2PeriphClockCmd(DHT11_GPIO_CLK, ENABLE);

    /*
     * 空闲时为上拉输入（总线高电平）。
     * 读取时临时切换为推挽输出低电平发起始信号，随后立刻切回上拉输入释放总线。
     * 这样即使没有外接 4.7kΩ，也能靠 MCU 内部上拉工作（长线仍建议外接）。
     */
    DHT11_PinRelease();
}

/**
 * @brief 读取一次 DHT11 温湿度数据（严格遵循单总线时序）
 * @param data: 存放解析后的温湿度
 * @retval 1 = 成功且校验通过, 0 = 超时或校验失败
 */
uint8_t DHT11_Read(DHT11_Data_t *data)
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

    /* 总线空闲时应为上拉高电平；若为低说明接线/供电异常 */
    if (GPIO_ReadInputDataBit(DHT11_GPIO_PORT, DHT11_GPIO_PIN) == Bit_RESET)
    {
        s_lastError = DHT11_ERR_IDLE_LOW;
        return 0U;
    }

    /* ---- 1. 主机起始信号：拉低 20ms（18~30ms），释放 10~35us ---- */
    DHT11_PinDriveLow();
    DHT11_DelayUs(20000U);
    DHT11_PinDriveHigh();     /* 强推高 5us，保证释放沿干净 */
    DHT11_DelayUs(5U);
    DHT11_PinRelease();
    DHT11_DelayUs(13U);       /* 释放总时长 18us，仍在 10~35us 内 */

    /* ---- 2. 应答信号：低 83us + 高 87us，之后是第一个数据位的低电平 ---- */
    if (DHT11_WaitLevel(0U, 200U) == 0U)
    {
        s_lastError = DHT11_ERR_NO_RESP_LOW;
        return 0U;
    }
    if (DHT11_WaitLevel(1U, 100U) == 0U)
    {
        s_lastError = DHT11_ERR_NO_RESP_HIGH;
        return 0U;
    }
    if (DHT11_WaitLevel(0U, 100U) == 0U)
    {
        s_lastError = DHT11_ERR_NO_DATA_START;
        return 0U;
    }

    /* ---- 3. 接收 40bit，高位先传 ---- */
    for (i = 0U; i < 40U; i++)
    {
        /* 当前位的低电平（典型 54us）结束，总线变高 */
        if (DHT11_WaitLevel(1U, 100U) == 0U)
        {
            s_lastError = DHT11_ERR_BIT_TIMEOUT;
            return 0U;
        }

        t0 = DHT11_UsNow();

        /* 测量高电平宽度：23~27us 为 0，68~74us 为 1 */
        if (DHT11_WaitLevel(0U, 100U) == 0U)
        {
            s_lastError = DHT11_ERR_BIT_TIMEOUT;
            return 0U;
        }
        highUs = DHT11_UsNow() - t0;
        bit = (highUs > 45U) ? 1U : 0U;

        if (bit != 0U)
        {
            buf[i / 8U] |= (uint8_t)(1U << (7U - (i & 7U)));
        }
    }

    /* 通信结束，释放总线 */
    DHT11_PinRelease();

    /* ---- 4. 校验：湿度高 + 湿度低 + 温度高 + 温度低 = 校验字节 ---- */
    if ((uint8_t)(buf[0] + buf[1] + buf[2] + buf[3]) != buf[4])
    {
        s_lastError = DHT11_ERR_CHECKSUM;
        return 0U;
    }

    data->humi_int = buf[0];
    data->humi_dec = buf[1];

    /* 温度低字节 bit7 = 1 表示负温度 */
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

/** @brief 返回最近一次读取失败的错误码 */
uint8_t DHT11_GetError(void)
{
    return s_lastError;
}

/*********************************************END OF FILE*********************************************/
