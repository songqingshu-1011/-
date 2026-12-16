#include "app_task.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

#include "led/LED_task.h"
#include "beep/beep_task.h"
#include "key/key_task.h"
#include "uart/uart_task.h"
#include "dht11/dht11_task.h"

/* ============================================================
 * task.c —— 主任务实现（需求指定新增文件）
 * ============================================================
 * 职责边界：
 *   main.c       : 硬件初始化 + 创建主任务 + 启动调度器
 *   task.c(本文件): 创建队列 + 创建 5 个业务子任务，创建完即自我删除
 *   5 个 xxx_task : 各自只负责自身业务
 *
 * 【关键改动点 D】裸机中模块之间靠全局变量直接耦合（g_uart_cmd 等），
 *   移植后统一改为队列通信，任务之间通过消息传递，避免共享数据竞态。
 * ============================================================ */

/* ---------- 全局队列句柄定义 ---------- */
QueueHandle_t g_ledQueue;
QueueHandle_t g_beepQueue;
QueueHandle_t g_dhtQueue;

/**
  * @brief  主任务：创建通信队列 + 创建 5 个同优先级业务子任务
  * @note   创建完成后调用 vTaskDelete(NULL) 自我删除，不再占用内存与 CPU
  */
void AppMainTask(void *argument)
{
    (void)argument;

    /* 1) 创建任务间通信队列（在子任务运行前必须先创建好） */
    g_ledQueue  = xQueueCreate(4U, sizeof(SysCmd_t));      /* LED 命令队列，深度 4 */
    g_beepQueue = xQueueCreate(4U, sizeof(SysCmd_t));      /* BEEP 命令队列，深度 4 */
    g_dhtQueue  = xQueueCreate(2U, sizeof(DhtMsg_t));      /* 温湿度消息队列，深度 2 */

    configASSERT(g_ledQueue  != NULL);
    configASSERT(g_beepQueue != NULL);
    configASSERT(g_dhtQueue  != NULL);

    /* 2) 创建 5 个业务子任务 —— 全部使用相同优先级 APP_TASK_PRIO_BUSINESS */
    xTaskCreate(LEDTask,   "LED",   APP_STK_LED,   NULL, APP_TASK_PRIO_BUSINESS, NULL);
    xTaskCreate(BeepTask,  "BEEP",  APP_STK_BEEP,  NULL, APP_TASK_PRIO_BUSINESS, NULL);
    xTaskCreate(KeyTask,   "KEY",   APP_STK_KEY,   NULL, APP_TASK_PRIO_BUSINESS, NULL);
    xTaskCreate(UartTask,  "UART",  APP_STK_UART,  NULL, APP_TASK_PRIO_BUSINESS, NULL);
    xTaskCreate(DHT11Task, "DHT11", APP_STK_DHT11, NULL, APP_TASK_PRIO_BUSINESS, NULL);

    /* 3) 使命完成，删除自身（传入 NULL 表示删除当前任务） */
    vTaskDelete(NULL);
}

/* ------------------------------------------------------------
 * FreeRTOS 钩子函数：FreeRTOSConfig.h 中 configCHECK_FOR_STACK_OVERFLOW=2、
 * configUSE_MALLOC_FAILED_HOOK=1，必须提供以下两个函数，否则链接报错。
 * ------------------------------------------------------------ */

/** @brief 栈溢出钩子：关闭中断并停机，便于调试定位栈设置过小的问题 */
void vApplicationStackOverflowHook(TaskHandle_t xTask, char *pcTaskName)
{
    (void)xTask;
    (void)pcTaskName;
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

/** @brief 内存分配失败钩子：configTOTAL_HEAP_SIZE 不足时触发 */
void vApplicationMallocFailedHook(void)
{
    taskDISABLE_INTERRUPTS();
    for (;;)
    {
    }
}

/*********************************************END OF FILE*********************************************/
