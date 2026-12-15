#include "car.h"

// 获取按键状态任务
void key_GetNum_task(void* param)
{
	while(1)
	{
		if(HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin) == GPIO_PIN_RESET)
		{
			osDelay(20);// 消抖
			if(HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin) == GPIO_PIN_RESET)// 看看是不是真的按下
			{
				while(HAL_GPIO_ReadPin(KEY0_GPIO_Port,KEY0_Pin) == GPIO_PIN_RESET)
				{
					osDelay(1);// 等待释放按键
				}
				osSemaphoreRelease(Key0_Semaphore);
			}
		}
		osDelay(1);
	}
}