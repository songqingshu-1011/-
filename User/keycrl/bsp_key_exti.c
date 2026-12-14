#include "bsp_key_exti.h"
#include "stm32f10x_exti.h"
#include "misc.h"

/*
 * 按键状态机（每个按键独立一套）
 *   IDLE -> DEBOUNCE_DOWN -> WAIT_UP -> DEBOUNCE_UP -> IDLE
 * 中断只负责"把边沿转换为状态迁移请求"，消抖计时在 KEY_EXTI_Tick 中完成，
 * 不在中断里做延时，保证中断短小、响应灵敏。
 */
typedef enum
{
    KEY_ST_IDLE = 0,
    KEY_ST_DEBOUNCE_DOWN,
    KEY_ST_WAIT_UP,
    KEY_ST_DEBOUNCE_UP
} KeyState_t;

typedef struct
{
    KeyState_t  state;
    uint16_t    tick;        /* 消抖倒计时, 单位 ms */
    uint16_t    hold_ms;     /* 按下持续时间 */
    uint8_t     down_flag;   /* 1 = 已确认按下（等待释放） */
} KeyCtx_t;

static KeyCtx_t s_k1 = {KEY_ST_IDLE, 0U, 0U, 0U};
static KeyCtx_t s_k2 = {KEY_ST_IDLE, 0U, 0U, 0U};

/* 待处理事件缓存（中断与主循环之间用 volatile 传递） */
static volatile uint8_t s_event = KEY_EVT_NONE;

/**
  * @brief  边沿到来时由中断调用：启动对应按键的状态迁移
  * @param  ctx   : 按键状态
  * @param  level : 当前引脚电平（1=按下, 0=松开）
  */
static void KEY_OnEdge(KeyCtx_t *ctx, uint8_t level)
{
    if (ctx->state == KEY_ST_IDLE)
    {
        /* 空闲时检测到低->高：开始按下消抖 */
        if (level != 0U)
        {
            ctx->state = KEY_ST_DEBOUNCE_DOWN;
            ctx->tick  = KEY_DEBOUNCE_MS;
        }
    }
    else if (ctx->state == KEY_ST_WAIT_UP)
    {
        /* 已确认按下，检测到高->低：开始释放消抖 */
        if (level == 0U)
        {
            ctx->state = KEY_ST_DEBOUNCE_UP;
            ctx->tick  = KEY_DEBOUNCE_MS;
        }
    }
    /* 消抖过程中忽略新的边沿，避免抖动重复触发 */
}

/**
  * @brief  推进单个按键的状态机
  * @param  ctx   : 按键状态
  * @param  level : 当前引脚电平
  * @param  ms    : 经过的毫秒数
  * @param  evt   : 该按键对应的事件编号
  */
static void KEY_Tick(KeyCtx_t *ctx, uint8_t level, uint16_t ms, uint8_t evt)
{
    if (ctx->state == KEY_ST_DEBOUNCE_DOWN)
    {
        if (ctx->tick > ms)
        {
            ctx->tick -= ms;
        }
        else
        {
            ctx->tick = 0U;
            if (level != 0U)
            {
                /* 消抖后仍为按下：确认有效按下 */
                ctx->state     = KEY_ST_WAIT_UP;
                ctx->down_flag = 1U;
                ctx->hold_ms   = 0U;
            }
            else
            {
                /* 抖动或干扰，回到空闲 */
                ctx->state = KEY_ST_IDLE;
            }
        }
    }
    else if (ctx->state == KEY_ST_WAIT_UP)
    {
        /* 统计按压时长，超过阈值供应用层判断"重新运行" */
        if ((ctx->hold_ms + ms) < 0xFFFFU)
        {
            ctx->hold_ms += ms;
        }
    }
    else if (ctx->state == KEY_ST_DEBOUNCE_UP)
    {
        if (ctx->tick > ms)
        {
            ctx->tick -= ms;
        }
        else
        {
            ctx->tick = 0U;
            if (level == 0U)
            {
                /* 确认释放：一次完整按下完成 */
                if (ctx->down_flag != 0U)
                {
                    s_event = evt;      /* 后发生的事件覆盖先发生的 */
                    ctx->down_flag = 0U;
                }
                ctx->hold_ms = 0U;
                ctx->state   = KEY_ST_IDLE;
            }
            else
            {
                /* 未真正松开（抖动），继续等待释放 */
                ctx->state = KEY_ST_WAIT_UP;
            }
        }
    }
}

/**
  * @brief  初始化 K1/K2 外部中断
  */
void KEY_EXTI_Init(void)
{
    GPIO_InitTypeDef   GPIO_InitStructure;
    EXTI_InitTypeDef   EXTI_InitStructure;
    NVIC_InitTypeDef   NVIC_InitStructure;

    /* 打开 GPIOA / GPIOC / AFIO 时钟（EXTI 映射需要 AFIO） */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOC |
                           RCC_APB2Periph_AFIO, ENABLE);

    /* K1 = PA0，内部下拉输入；按键按下接 3V3 为高 */
    GPIO_InitStructure.GPIO_Pin   = GPIO_Pin_0;
    GPIO_InitStructure.GPIO_Mode  = GPIO_Mode_IPD;
    GPIO_InitStructure.GPIO_Speed = GPIO_Speed_50MHz;
    GPIO_Init(GPIOA, &GPIO_InitStructure);

    /* K2 = PC13，内部下拉输入 */
    GPIO_InitStructure.GPIO_Pin = GPIO_Pin_13;
    GPIO_Init(GPIOC, &GPIO_InitStructure);

    /* 将 PA0 / PC13 映射到 EXTI0 / EXTI13 */
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, GPIO_PinSource0);
    GPIO_EXTILineConfig(GPIO_PortSourceGPIOC, GPIO_PinSource13);

    /* EXTI 公共参数：中断模式、双边沿触发（上升沿按下，下降沿释放） */
    EXTI_InitStructure.EXTI_Line    = EXTI_Line0 | EXTI_Line13;
    EXTI_InitStructure.EXTI_Mode    = EXTI_Mode_Interrupt;
    EXTI_InitStructure.EXTI_Trigger = EXTI_Trigger_Rising_Falling;
    EXTI_InitStructure.EXTI_LineCmd = ENABLE;
    EXTI_Init(&EXTI_InitStructure);

    /* 2 位抢占优先级：K1 高于 K2 */
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI0_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 1;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_InitStructure.NVIC_IRQChannelCmd                = ENABLE;
    NVIC_Init(&NVIC_InitStructure);

    NVIC_InitStructure.NVIC_IRQChannel                   = EXTI15_10_IRQn;
    NVIC_InitStructure.NVIC_IRQChannelPreemptionPriority = 2;
    NVIC_InitStructure.NVIC_IRQChannelSubPriority        = 1;
    NVIC_Init(&NVIC_InitStructure);
}

/**
  * @brief  K1(PA0 / EXTI0) 中断服务函数
  */
void EXTI0_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line0) != RESET)
    {
        /* 直接读取当前电平，交给状态机判断是按下沿还是释放沿 */
        KEY_OnEdge(&s_k1,
                   (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == Bit_SET) ? 1U : 0U);
        EXTI_ClearITPendingBit(EXTI_Line0);
    }
}

/**
  * @brief  K2(PC13 / EXTI15_10) 中断服务函数
  */
void EXTI15_10_IRQHandler(void)
{
    if (EXTI_GetITStatus(EXTI_Line13) != RESET)
    {
        KEY_OnEdge(&s_k2,
                   (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == Bit_SET) ? 1U : 0U);
        EXTI_ClearITPendingBit(EXTI_Line13);
    }
}

/**
  * @brief  主循环周期调用，推进两路按键消抖状态机
  */
void KEY_EXTI_Tick(uint16_t ms)
{
    uint8_t k1_level = (GPIO_ReadInputDataBit(GPIOA, GPIO_Pin_0) == Bit_SET) ? 1U : 0U;
    uint8_t k2_level = (GPIO_ReadInputDataBit(GPIOC, GPIO_Pin_13) == Bit_SET) ? 1U : 0U;

    KEY_Tick(&s_k1, k1_level, ms, KEY_EVT_K1);
    KEY_Tick(&s_k2, k2_level, ms, KEY_EVT_K2);
}

/**
  * @brief  读取并清除一个按键事件
  */
uint8_t KEY_EXTI_GetEvent(void)
{
    uint8_t evt;

    /* 关中断读-改-写，避免与中断服务函数产生竞态 */
    __disable_irq();
    evt    = s_event;
    s_event = KEY_EVT_NONE;
    __enable_irq();

    return evt;
}

/**
  * @brief  返回 K1 当前已确认按下的持续时间
  */
uint16_t KEY1_GetHoldTime(void)
{
    return s_k1.hold_ms;
}
