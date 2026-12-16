#ifndef __BSP_DHT11_H
#define __BSP_DHT11_H

#include "stm32f10x.h"

/*
 * DHT11 温湿度传感器驱动（依据奥松电子 DHT11 说明书 2022-12 版）
 * ------------------------------------------------------------------
 * 硬件连接（野火指南者 STM32F103VET6）：
 *   DHT11 VCC -> 3.3V
 *   DHT11 GND -> GND
 *   DHT11 SDA -> PB12（单总线数据脚；空闲用内部上拉，线长 > 1m 建议外接 4.7kΩ）
 *   DHT11 NC  -> 悬空
 *
 * 说明书关键时序：
 *   主机起始：拉低 18~30ms，释放 10~35us
 *   传感器应答：低 78~88us + 高 80~92us
 *   数据位：先低 50~58us，再高 23~27us 表示 0，68~74us 表示 1
 *   一帧 40bit：湿度整数/小数、温度整数/符号小数、校验和（高位先传）
 *   上电后等待 2s 再读；两次通信间隔至少 2s
 *
 * 本模块只放在 dht11/ 目录，仅包含 DHT11 相关代码。
 */

#define DHT11_GPIO_PORT      GPIOB
#define DHT11_GPIO_CLK       RCC_APB2Periph_GPIOB
#define DHT11_GPIO_PIN       GPIO_Pin_12

/* 读取失败错误码（用于串口定位硬件问题） */
#define DHT11_ERR_NONE          0U
#define DHT11_ERR_NO_RESP_LOW   1U   /* 等不到传感器应答低电平 */
#define DHT11_ERR_NO_RESP_HIGH  2U   /* 等不到应答高电平结束 */
#define DHT11_ERR_NO_DATA_START 3U   /* 等不到第一个数据位 */
#define DHT11_ERR_BIT_TIMEOUT   4U   /* 数据位超时 */
#define DHT11_ERR_CHECKSUM      5U   /* 校验和错误 */
#define DHT11_ERR_IDLE_LOW      6U   /* 总线空闲时被拉低，接线/供电异常 */

typedef struct
{
    uint8_t  humi_int;   /* 湿度整数部分，%RH */
    uint8_t  humi_dec;   /* 湿度小数部分 */
    int8_t   temp_int;   /* 温度整数部分，摄氏度；负数为零下 */
    uint8_t  temp_dec;   /* 温度小数部分（bit7 符号位已并入 temp_int） */
} DHT11_Data_t;

void     DHT11_Init(void);
uint8_t  DHT11_Read(DHT11_Data_t *data);   /* 1 = 读取成功且校验通过，0 = 失败 */
uint8_t  DHT11_GetError(void);             /* 返回上面的 DHT11_ERR_* 错误码 */
uint32_t DHT11_GetTick(void);              /* SysTick 提供的 1ms 系统时基 */

#endif /* __BSP_DHT11_H */
