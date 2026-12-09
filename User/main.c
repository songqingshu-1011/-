#include "stm32f10x.h"
#include "delay.h"
#include "beep/beep.h"
#include "led/bsp_rgb_led.h"

/**
  * @brief  RGB LED �ӷ���ɫ��ʾ������ƣ���������������
  *
  *  ѭ��չʾ������ɫ��ÿ����ɫͣ�� 1 �룩��
  *    1) ��      = R
  *    2) ��      = G
  *    3) ��      = B
  *    4) ��      = �� + ��   (�������)
  *    5) Ʒ��    = �� + ��   (�������)
  *    6) ��      = �� + ��   (�������)
  *    7) ��      = �� + �� + �� (��ɫȫ���������ʾ)
  *
  *  ˵����ָ���߿������ RGB LED Ϊ���������͵�ƽ������
  *        Ӳ�����ò�ͬ��ֵ�������裨R:470R / G:330R / B:100R��
  *        �����Ȳ����������·ͬʱ����ʱ����Ϊ��ɫ��
  *
  *  ע�⣺���� BEEP_Init() ��Ϊ���� PA8 ����ߵ�ƽʹ���������־�����
  *        �����ٵ��� BEEP_Tone()������ȫ�̲�����������
  */

/* ÿ����ɫͣ��ʱ�䣨���룩 */
#define RGB_STEP_MS             1000U
/* ��ɫͣ��ʱ�䣨���룩����������ɫ�Գ� */
#define RGB_WHITE_MS            2000U
/* ÿ���л���ɫ֮���ȫ���������룩 */
#define RGB_GAP_MS              200U

/* ��ʾ���У���ɫ + ͣ��ʱ�� */
typedef struct
{
    uint8_t  color;
    uint16_t hold_ms;
} RGB_DemoStep_t;

static const RGB_DemoStep_t RGB_DemoSeq[] =
{
    { RGB_COLOR_R,       RGB_STEP_MS  },  /* �� */
    { RGB_COLOR_G,       RGB_STEP_MS  },  /* �� */
    { RGB_COLOR_B,       RGB_STEP_MS  },  /* �� */
    { RGB_COLOR_YELLOW,  RGB_STEP_MS  },  /* �� + �� = ��  ��������ϣ� */
    { RGB_COLOR_MAGENTA, RGB_STEP_MS  },  /* �� + �� = Ʒ�죨������ϣ� */
    { RGB_COLOR_CYAN,    RGB_STEP_MS  },  /* �� + �� = ��  ��������ϣ� */
    { RGB_COLOR_WHITE,   RGB_WHITE_MS },  /* �� + �� + �� = �ף������ʾ�� */
};

#define RGB_DEMO_STEP_NUM   (sizeof(RGB_DemoSeq) / sizeof(RGB_DemoSeq[0]))

int main(void)
{
    uint8_t i;

    /* ��ʼ�� SysTick ��ʱ������������������RGB LED */
    Delay_Init();
    BEEP_Init();        /* PA8 ����ߵ�ƽ -> ������������ȫ�̲����� */
    RGB_LED_Init();

    while (1)
    {
        for (i = 0; i < RGB_DEMO_STEP_NUM; i++)
        {
            /* �л�ǰ��ȫ��һС���������ɫ�仯������ */
            RGB_LED_Off();
            Delay_ms(RGB_GAP_MS);

            /* ������ǰ��ɫ */
            RGB_LED_SetColor(RGB_DemoSeq[i].color);

            /* ���ָ���ɫ���޷�������ʾ���� */
            Delay_ms(RGB_DemoSeq[i].hold_ms);
        }
    }
}

/*********************************************END OF FILE**********************/
