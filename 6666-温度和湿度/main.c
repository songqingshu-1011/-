#include "stm32f10x.h"
#include "dht11/bsp_dht11.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"
#include "keycrl/bsp_key.h"
#include "usart/bsp_usart.h"

/**
  * @brief  Task08：DHT11 -> USART1 -> PC（SysTick 精准时基）
  *
  *  功能：
  *    1) 上电打印提示后，每 2 秒读取一次 DHT11，并通过 USART1 输出：
  *         Temp:29C Humi:16%
  *       （温度/湿度整数部分，格式与野火多功能调试助手截图一致）
  *    2) K1 (PA0)  按下：红 LED 亮 / 灭 切换
  *    3) K2 (PC13) 按下：蜂鸣器 SOS 开 / 关 切换
  *    4) 串口收到任意字符原样回显
  *
  *  硬件连接：
  *    DHT11: VCC=3.3V, GND=GND, SDA=PB12（4.7kΩ 上拉到 3.3V）
  *    USART1: PA9(TX) -> USB 转串口 RX, PA10(RX) -> USB 转串口 TX
  *    串口参数：115200-8-N-1
  *    RGB LED 共阳极、低电平点亮（R=PB5, G=PB0, B=PB1）
  *    蜂鸣器：PA8 高电平响（NPN 驱动）
  *
  *  说明：SysTick_Handler 由 dht11/bsp_dht11.c 提供，本文件不再定义。
  */

#define KEY_DEBOUNCE_MS          20U
#define DHT11_SAMPLE_PERIOD_MS   2000U

/* 基于 SysTick 的非阻塞按键消抖 */
typedef struct
{
    uint8_t  last_level;    /* 上次采样的原始电平 */
    uint8_t  stable_level;  /* 消抖后的稳定电平 */
    uint32_t change_tick;   /* 原始电平变化的时刻 */
} Key_Debounce_t;

static Key_Debounce_t s_key1 = {0U, 0U, 0U};
static Key_Debounce_t s_key2 = {0U, 0U, 0U};

/**
 * @brief 检测一次稳定的按键“按下”沿（高电平）
 */
static uint8_t Key_PressEvent(uint8_t level, Key_Debounce_t *key)
{
    uint8_t  event = 0U;
    uint32_t now = DHT11_GetTick();

    if (level != key->last_level)
    {
        key->last_level = level;
        key->change_tick = now;
    }
    else if ((now - key->change_tick) >= KEY_DEBOUNCE_MS)
    {
        if (level != key->stable_level)
        {
            key->stable_level = level;
            if (level == 1U)
            {
                event = 1U;
            }
        }
    }

    return event;
}

/**
 * @brief 通过串口发送无符号十进制数（不依赖 printf 重定向）
 */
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

/**
 * @brief 输出一行温湿度，格式：Temp:29C Humi:16%
 */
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

/**
 * @brief 读取失败时输出错误提示，便于定位接线问题（读取成功时不会打印）
 */
static void USART1_PrintDHT11Error(uint8_t err)
{
    switch (err)
    {
        case DHT11_ERR_NO_RESP_LOW:
            USART1_SendString("DHT11 ERR: no response (check SDA / pull-up)\r\n");
            break;
        case DHT11_ERR_NO_RESP_HIGH:
            USART1_SendString("DHT11 ERR: response high timeout\r\n");
            break;
        case DHT11_ERR_NO_DATA_START:
            USART1_SendString("DHT11 ERR: data start timeout\r\n");
            break;
        case DHT11_ERR_BIT_TIMEOUT:
            USART1_SendString("DHT11 ERR: bit timeout\r\n");
            break;
        case DHT11_ERR_CHECKSUM:
            USART1_SendString("DHT11 ERR: checksum\r\n");
            break;
        case DHT11_ERR_IDLE_LOW:
            USART1_SendString("DHT11 ERR: idle line low (check wiring)\r\n");
            break;
        default:
            break;
    }
}

int main(void)
{
    DHT11_Data_t dht11Data;
    uint32_t     lastSample;
    uint32_t     prevTick;
    uint32_t     now;
    uint32_t     dt;
    uint8_t      err;
    uint8_t      lastErr = 0U;
    uint8_t      ledOn = 0U;

    /* DHT11_Init 内部配置 SysTick 1ms 时基与 PB12 开漏数据脚 */
    DHT11_Init();
    BEEP_Init();
    RGB_LED_Init();
    KEY_Init();
    USART1_Init();               /* 打印与截图一致的上电提示 */

    /*
     * 说明书要求上电后等待 2s 再读传感器，
     * 因此第一次采样也在 2s 之后进行。
     */
    lastSample = DHT11_GetTick();
    prevTick   = lastSample;

    while (1)
    {
        now = DHT11_GetTick();
        dt  = now - prevTick;
        prevTick = now;

        /* K1：红灯亮 / 灭切换 */
        if (Key_PressEvent(KEY1_IS_PRESSED() ? 1U : 0U, &s_key1) != 0U)
        {
            ledOn = (ledOn == 0U) ? 1U : 0U;
            if (ledOn != 0U)
            {
                RGB_LED_SetColor(RGB_COLOR_R);
            }
            else
            {
                RGB_LED_Off();
            }
        }

        /* K2：蜂鸣器 SOS 开 / 关切换 */
        if (Key_PressEvent(KEY2_IS_PRESSED() ? 1U : 0U, &s_key2) != 0U)
        {
            BEEP_Toggle();
        }

        /* 非阻塞推进 SOS 节奏 */
        if ((dt > 0U) && (dt <= 65535U))
        {
            BEEP_SOS_Tick((uint16_t)dt);
        }

        /* 每 2 秒读一次 DHT11（说明书最小采样间隔 2s） */
        if ((now - lastSample) >= DHT11_SAMPLE_PERIOD_MS)
        {
            lastSample = now;

            if (DHT11_Read(&dht11Data) != 0U)
            {
                lastErr = DHT11_ERR_NONE;
                USART1_PrintDHT11(&dht11Data);
            }
            else
            {
                /* 只在错误码变化时打印一次，避免每 2s 刷屏 */
                err = DHT11_GetError();
                if (err != lastErr)
                {
                    lastErr = err;
                    USART1_PrintDHT11Error(err);
                }
            }
        }
    }
}

/*********************************************END OF FILE*********************************************/
