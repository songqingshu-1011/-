#ifndef __APP_TASK_H
#define __APP_TASK_H

/*
 * 应用任务公共声明
 * ------------------------------------------------------------------
 * 注意：本文件名叫 app_task.h 而不是 task.h，是为了避免与 FreeRTOS 内核的
 *       官方头文件 task.h 重名（两者会同时被 include）。
 *       应用主任务的实现文件仍按需求命名为 task.c。
 */
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

/* ---------- 任务优先级 ---------- */
/*
 * 【关键改动点】5 个业务任务使用完全相同的优先级 APP_TASK_PRIO_BUSINESS。
 * 依据需求：固定优先级 + 抢占式 + 同优先级时间片轮转（10ms）。
 * 因为优先级相同，任一任务不会长期独占 CPU：
 *   - 主动让出：调用 vTaskDelay / xQueueReceive 阻塞时立即让出 CPU；
 *   - 被动让出：若任务一直在运行，10ms 时间片到期后被内核挂起、轮到下一个任务。
 * 两者结合，避免裸机中"某个功能阻塞整个 while(1)"造成的系统假死。
 */
#define APP_TASK_PRIO_MAIN       (tskIDLE_PRIORITY + 1U)   /* 主任务：创建完子任务即删除 */
#define APP_TASK_PRIO_BUSINESS   (tskIDLE_PRIORITY + 2U)   /* 5 个业务任务：全部相同 */

/* ---------- 任务栈深度（单位：字 = 4 字节） ---------- */
#define APP_STK_MAIN             256U
#define APP_STK_LED              128U
#define APP_STK_BEEP             128U
#define APP_STK_KEY              160U
#define APP_STK_UART             192U
#define APP_STK_DHT11            256U

/* ---------- 系统控制命令 ----------
 * 裸机中按键 / 串口命令直接调用 RGB_LED_SetColor()、BEEP_Set() 修改全局状态。
 * 移植后改为消息传递：key/uart 任务产生命令，led/beep 任务消费命令。
 */
typedef enum
{
    CMD_NONE = 0U,
    CMD_LED_TOGGLE,     /* K1 / 串口'1'相关：红 LED 亮灭切换 */
    CMD_LED_ON,         /* 串口 '1'：红灯常亮 */
    CMD_LED_OFF,        /* 串口 '2'：红灯灭 */
    CMD_BEEP_TOGGLE,    /* K2：蜂鸣器 SOS 开/关切换 */
    CMD_BEEP_ON,        /* 串口 '3'：蜂鸣器响 */
    CMD_BEEP_OFF        /* 串口 '4'：蜂鸣器不响 */
} SysCmd_t;

/* ---------- 全局队列句柄（在 task.c 中定义） ---------- */
extern QueueHandle_t g_ledQueue;    /* LED 命令队列：key/uart -> led */
extern QueueHandle_t g_beepQueue;   /* BEEP 命令队列：key/uart -> beep */
extern QueueHandle_t g_dhtQueue;    /* DHT11 数据队列：dht11 -> uart 打印 */

/* ---------- 主任务入口 ---------- */
void AppMainTask(void *argument);

#endif /* __APP_TASK_H */
