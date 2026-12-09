#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

/**
  * @brief  ��������������ѭ������ SOS�������������̣�
  * @param  ��
  * @retval ��
  */

int main(void)
{
    Delay_Init();
    BEEP_Init();

    while (1)
    {
        BEEP_SOS();
    }
}

/*********************************************END OF FILE**********************/
