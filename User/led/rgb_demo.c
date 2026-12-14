#include "rgb_demo.h"
#include "bsp_rgb_led.h"

/*
 * 演示序列：只按"哪几路 LED 被点亮"命名，避免与品红/青/黄等色名混淆。
 * 最后一项三路全亮，人眼观察到白色。
 */
static const uint8_t s_demo_colors[] =
{
    RGB_COLOR_R,                                    /* 红 */
    RGB_COLOR_G,                                    /* 绿 */
    RGB_COLOR_B,                                    /* 蓝 */
    RGB_COLOR_R | RGB_COLOR_G,                      /* 红 + 绿 */
    RGB_COLOR_R | RGB_COLOR_B,                      /* 红 + 蓝 */
    RGB_COLOR_G | RGB_COLOR_B,                      /* 绿 + 蓝 */
    RGB_COLOR_R | RGB_COLOR_G | RGB_COLOR_B         /* 红 + 绿 + 蓝 = 白 */
};

#define RGB_DEMO_STEP_NUM   (sizeof(s_demo_colors) / sizeof(s_demo_colors[0]))

/* 状态机内部变量 */
static uint8_t  s_on       = 1U;    /* 总开关：1=允许亮, 0=全灭 */
static uint8_t  s_index    = 0U;    /* 当前演示步骤 */
static uint16_t s_elapsed  = 0U;    /* 当前步骤已停留时间 */
static uint8_t  s_in_gap   = 0U;    /* 1 = 正处于切换前的全灭间隔 */

/**
  * @brief  返回某一步应停留的时间
  */
static uint16_t RGB_Demo_HoldTime(uint8_t index)
{
    if (index == (RGB_DEMO_STEP_NUM - 1U))
    {
        return RGB_DEMO_WHITE_MS;   /* 白色多停留一会儿 */
    }
    return RGB_DEMO_STEP_MS;
}

/**
  * @brief  进入下一步：先关灯进入间隔，间隔结束后再点亮新组合
  */
static void RGB_Demo_NextStep(void)
{
    RGB_LED_Off();
    s_in_gap  = 1U;
    s_elapsed = 0U;
}

/**
  * @brief  初始化演示状态机，从红色开始
  */
void RGB_Demo_Init(void)
{
    s_on      = 1U;
    s_index   = 0U;
    s_elapsed = 0U;
    s_in_gap  = 0U;

    RGB_LED_Off();
    RGB_LED_SetColor(s_demo_colors[s_index]);
}

/**
  * @brief  翻转灯总开关
  */
void RGB_Demo_Toggle(void)
{
    if (s_on != 0U)
    {
        s_on = 0U;
        RGB_LED_Off();              /* 再按一下 K1：全灭 */
    }
    else
    {
        s_on      = 1U;
        s_index   = 0U;             /* 重新按一下 K1：从头开始演示 */
        s_elapsed = 0U;
        s_in_gap  = 0U;
        RGB_LED_SetColor(s_demo_colors[s_index]);
    }
}

/**
  * @brief  返回当前灯状态
  */
uint8_t RGB_Demo_IsOn(void)
{
    return s_on;
}

/**
  * @brief  非阻塞推进：只累计时间，到点切颜色，不调用任何阻塞延时
  */
void RGB_Demo_Tick(uint16_t ms)
{
    if (s_on == 0U)
    {
        return;                     /* 灯被关掉时状态机冻结 */
    }

    if (s_in_gap != 0U)
    {
        /* 全灭间隔 */
        s_elapsed += ms;
        if (s_elapsed >= RGB_DEMO_GAP_MS)
        {
            s_in_gap  = 0U;
            s_elapsed = 0U;
            s_index++;
            if (s_index >= RGB_DEMO_STEP_NUM)
            {
                s_index = 0U;       /* 一轮结束，回到红色 */
            }
            RGB_LED_SetColor(s_demo_colors[s_index]);
        }
        return;
    }

    /* 正常显示当前颜色 */
    s_elapsed += ms;
    if (s_elapsed >= RGB_Demo_HoldTime(s_index))
    {
        RGB_Demo_NextStep();
    }
}
