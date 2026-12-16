#include "stm32f10x.h"
#include "FreeRTOS.h"
#include "task.h"

#include "app_task.h"          /* 应用任务公共声明（主任务入口、优先级、队列句柄） */
#include "led/LED_task.h"
#include "beep/beep_task.h"
#include "key/key_task.h"
#include "uart/uart_task.h"
#include "dht11/dht11_task.h"

/**
  * @brief  FreeRTOS 版主函数 —— 只做两件事：初始化硬件 + 创建主任务 + 启动调度器
  *
  *  【关键改动点 A】裸机版 main() 里那个 while(1) 大循环被彻底删除。
  *    原来塞在循环里的"按键扫描 / SOS 推进 / DHT11 采样 / 串口命令"
  *    全部拆分到 5 个独立任务中，由 RTOS 内核调度，main() 不再参与业务。
  *
  *  【关键改动点 B】硬件初始化与业务逻辑分离：
  *    各 xxx_Task_HWInit() 只配置 GPIO/外设（不带任何循环、不启动业务），
  *    真正的业务在对应任务函数里执行。
  *
  *  【关键改动点 C】创建主任务而非直接创建 5 个业务任务：
  *    main() -> AppMainTask() -> 5 个业务子任务，形成两级创建结构。
  */
int main(void)
{
    /* ---------- 1. 硬件底层初始化（仅外设，不含业务循环） ---------- */
    LED_Task_HWInit();      /* 原 RGB_LED_Init：PB5/PB0/PB1 推挽输出，默认全灭 */
    BEEP_Task_HWInit();     /* 原 BEEP_Init：PA8 推挽输出，默认静音 */
    KEY_Task_HWInit();      /* 原 KEY_Init：PA0/PC13 内部下拉输入 */
    UART_Task_HWInit();     /* 原 USART1_Init：115200-8-N-1，中断优先级改为 5 */
    DHT11_Task_HWInit();    /* 原 DHT11_Init：PB12 上拉输入 + 使能 DWT 微秒计时器 */

    /* ---------- 2. 创建主任务（由它再创建 5 个业务子任务） ---------- */
    xTaskCreate(AppMainTask,
                "AppMain",
                APP_STK_MAIN,
                NULL,
                APP_TASK_PRIO_MAIN,
                NULL);

    /* ---------- 3. 启动调度器：此后由内核接管 CPU，本函数不再返回 ---------- */
    vTaskStartScheduler();

    /* 只有堆内存不足、调度器启动失败时才会到达这里 */
    for (;;)
    {
    }
}

/*********************************************END OF FILE*********************************************/
