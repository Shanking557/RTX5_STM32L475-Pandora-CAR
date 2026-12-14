#include "car.h"

void app_main (void *argument);// 根任务
void ICM_20608_com (void *argument);// 陀螺仪串口监视任务
void ICM_20608_view (void *argument);// 陀螺仪显示屏监视任务
void buzzer_control_task(void* param);// 蜂鸣器控制任务
void key_GetNum_task(void* param);// 获取按键状态任务
void irtracking_line_car_task(void* param);// 小车循迹任务
void maixcam_Control_task(void* param);// 摄像头控制任务
void master_control_task(void* param);// 总控任务
void lcd_Show_task(void* param);// 显示屏显示任务
void test_task(void* param);// 测试任务

osSemaphoreId_t Key0_Semaphore;// 按键按下的信号量
osSemaphoreId_t Car_irtracking_Start_Semaphore;// 小车开始循迹信号量
osSemaphoreId_t Car_ContinueDriving_Semaphore;// 小车继续行驶的信号量
osSemaphoreId_t Car_Crossing_Complete_Semaphore;// 小车十字路口循迹完成的信号量
osSemaphoreId_t maixcam_DataReady_Semaphore;// 摄像头数据准备就绪信号量
osSemaphoreId_t buzzer_Semaphore;// 蜂鸣器控制信号量(节点处响)
osSemaphoreId_t LCD_writer;// 显示陀螺仪数据的信号量


uint32_t HAL_GetTick (void) 
{
	static uint32_t ticks = 0U;
	uint32_t i;
	if (osKernelGetState () == osKernelRunning) 
	{
		return ((uint32_t)osKernelGetTickCount ());
	} 
	/* If Kernel is not running wait approximately 1 ms then increment and return auxiliary tick counter value */
	for (i = (SystemCoreClock >> 14U); i > 0U; i--) 
	{ 
		__NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); 
		__NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); 
	}
	return ++ticks; 
}

void usSleep(uint32_t us)
{
//注意：微秒级的延时仅仅用于SysTimer32位计数器从0到溢出时间内的延时
//RTX5的系统tick是uint64_t，时间间隔设置为1ms时，tick计数从0到溢出将耗时5.8亿年
//但是osKernelGetSysTimerCount在计算时强制转换为(uint32_t)，所以存在32位计数值溢出情况。
	unsigned int SysTimerCount, SysTimerCount0, us_Count, temp;
	#define MaxSysTimerCount 0xFFFFFFFF
	us_Count = osKernelGetSysTimerFreq()/1000000 * us;//微秒计数值
	SysTimerCount0 = osKernelGetSysTimerCount();
	while(1){
		SysTimerCount  = osKernelGetSysTimerCount();//取出当前时钟计数值
		temp = (SysTimerCount>SysTimerCount0) ? 
				(SysTimerCount - SysTimerCount0) : 
				(MaxSysTimerCount-SysTimerCount0 + SysTimerCount);//溢出情况
		if( temp>=us_Count) break;
	}
}


void app_main (void *argument) 
{
	LED_Initialize();// LED初始化
    /* RX-only test: never start TIM15. Hold both motor PWM inputs low. */
    GPIO_InitTypeDef pins = {0};
    pins.Pin = PWMA_Pin | PWMB_Pin;
    pins.Mode = GPIO_MODE_OUTPUT_PP;
    pins.Pull = GPIO_NOPULL;
    pins.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_WritePin(GPIOB, pins.Pin, GPIO_PIN_RESET);
    HAL_GPIO_Init(GPIOB, &pins);
	motor_control.motor_state = MOTOR_State_Stop;
	pid_Init(&pid_motor,0.4,0,0,25);// 底盘电机pid参数初始化
	
	LCD_writer = osSemaphoreNew(1, 1, NULL);
	Key0_Semaphore = osSemaphoreNew(1,0,NULL);
	Car_irtracking_Start_Semaphore = osSemaphoreNew(1,0,NULL);
	Car_ContinueDriving_Semaphore = osSemaphoreNew(1,0,NULL);
	Car_Crossing_Complete_Semaphore = osSemaphoreNew(1,0,NULL);
	buzzer_Semaphore = osSemaphoreNew(1,0,NULL);
	maixcam_DataReady_Semaphore = osSemaphoreNew(1,0,NULL);
	
	
	//	osThreadNew(ICM_20608_com, NULL, NULL);
	//	osThreadNew(ICM_20608_view, NULL, NULL);
	
    // KEY0 and all motion tasks remain disabled.
    osThreadNew(buzzer_control_task,NULL,NULL);
    osThreadNew(test_task,NULL,NULL);// 测试任务
	
	while (1) 
	{
		LED_On(2);
		osDelay(500);
		LED_Off(2);
		osDelay(500);
	}
	
}

