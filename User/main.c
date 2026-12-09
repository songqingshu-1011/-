#include "stm32f10x.h"
#include "delay.h"
#include "beep.h"

/**
  * @brief  主函数：蜂鸣器循环播放 SOS（三短三长三短）
  * @param  无
  * @retval 无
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
