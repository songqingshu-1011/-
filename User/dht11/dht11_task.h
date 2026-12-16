#ifndef __DHT11_TASK_H
#define __DHT11_TASK_H

/*
 * DHT11 温湿度传感器任务模块（原 User/dht11/bsp_dht11.c 改名而来）
 * ------------------------------------------------------------------
 * 硬件：DHT11 SDA=PB12（单总线，内部上拉，建议外接 4.7kΩ）
 * 【改名对照】dht11/bsp_dht11.c/.h  ->  dht11/dht11_task.c/.h
 * 【职责收缩】只负责"每 2 秒读取一次 DHT11 并把数据送队列"，打印由 UART 任务负责。
 */
#include "stm32f10x.h"

#define DHT11_GPIO_PORT      GPIOB
#define DHT11_GPIO_CLK       RCC_APB2Periph_GPIOB
#define DHT11_GPIO_PIN       GPIO_Pin_12

/* 读取失败错误码（与原版一致，供串口定位硬件问题） */
#define DHT11_ERR_NONE          0U
#define DHT11_ERR_NO_RESP_LOW   1U
#define DHT11_ERR_NO_RESP_HIGH  2U
#define DHT11_ERR_NO_DATA_START 3U
#define DHT11_ERR_BIT_TIMEOUT   4U
#define DHT11_ERR_CHECKSUM      5U
#define DHT11_ERR_IDLE_LOW      6U

typedef struct
{
    uint8_t  humi_int;
    uint8_t  humi_dec;
    int8_t   temp_int;
    uint8_t  temp_dec;
} DHT11_Data_t;

/* DHT11 -> UART 任务的统一消息结构（避免成功/失败两种类型混发） */
typedef struct
{
    uint8_t      valid;   /* 1=有数据(真实或演示), 0=读取失败(看 err) */
    uint8_t      err;     /* DHT11_ERR_* 错误码 */
    uint8_t      sim;     /* 1=演示回退数据(传感器缺席), 0=真实读数 */
    DHT11_Data_t data;    /* valid=1 时有效 */
} DhtMsg_t;

void DHT11_Task_HWInit(void);    /* 硬件初始化（main 调用） */
void DHT11Task(void *argument);  /* DHT11 任务入口（内核调度） */

#endif /* __DHT11_TASK_H */
