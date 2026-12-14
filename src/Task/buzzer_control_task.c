#include "car.h"

// 蜂鸣器控制任务
void buzzer_control_task(void* param)
{
	while(1)
	{
		osSemaphoreAcquire(buzzer_Semaphore,osWaitForever);// 等待信号量也是释放任务
		buzzer_ON();
		osDelay(1000);// 响1秒
		buzzer_OFF();
	}
}