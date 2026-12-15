#include "car.h"

uint8_t crossing_cnt = 0;// 路口数
PID pid_motor;// 底盘两个电机的pid结构体
Motor_Control_Typedef motor_control;// 电机控制结构体

void master_control_task(void* param)// 总控任务
{
	while(1)
	{
		osSemaphoreAcquire(Key0_Semaphore,osWaitForever);// 等待开始的信号量(按键按下)
		
		// 初始化变量
		osSemaphoreRelease(Car_irtracking_Start_Semaphore);// 发送循迹开始的信号量
		crossing_cnt = 0;
		while(crossing_cnt < 3)// 最多三个十字路口，超过就不执行任务，即小车停在原地
		{
			if(irtracking_sensor_count >= 5 && irtracking_weight_sum >= -40 && irtracking_weight_sum <= 40)// 读取到黑色数量>=5,且权重在限定范围内，认为是十字路口
			{
				crossing_cnt++;
				motor_control.motor_state = MOTOR_State_Crossing;// 设置十字路口状态
				osSemaphoreAcquire(Car_Crossing_Complete_Semaphore,osWaitForever);// 等待十字路口循迹完成
			}
			else
			{
				motor_control.motor_state = MOTOR_State_Running;
			}
			osDelay(1);
		}
		motor_control.motor_state = MOTOR_State_Stop;		
	}
}

