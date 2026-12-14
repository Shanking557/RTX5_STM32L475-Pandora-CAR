#include "car.h"

uint8_t maixcam_Enable_RX_flag = 0;// 开始接收摄像头数据的标志位，0:不接收 1:接收

void irtracking_line_car_task(void* param)// 循迹任务
{
	int middle_speed = 30;// 中位速度
	
	// 写两层while是因为方便在结束后加一些动作
	while(1)
	{
		osSemaphoreAcquire(Car_irtracking_Start_Semaphore,osWaitForever);// 等待循迹开始的信号量
		while(1)
		{
			int stop_flag = 0;// 用于弹出一层while
			switch(motor_control.motor_state)
			{
				case MOTOR_State_Prestart:// 预启动状态
					break;
				case MOTOR_State_Crossing:// 十字路口状态
					motor_Stop();
//					osSemaphoreRelease(buzzer_Semaphore);// 到路口蜂鸣器响
					osDelay(1000);// 停1秒再去识别，要求路口停一下
					maixcam_Enable_RX_flag = 1;// 摄像头开始处理数据
					osSemaphoreAcquire(Car_ContinueDriving_Semaphore,osWaitForever);// 等待摄像头串口发送信号量
					maixcam_Enable_RX_flag = 0;// 停止接收摄像头数据
					// 往前走一段
					motor_SetSpeed(20,20);
					osDelay(300);
					osSemaphoreRelease(Car_Crossing_Complete_Semaphore);//十字路口部分处理完成，告诉总控可以继续置事件标志了(防止多次判定十字路口)

					motor_control.motor_state = MOTOR_State_Running;
					break;
				case MOTOR_State_Running:// 运行状态
					pid_Calc(&pid_motor,irtracking_weight_sum);// 计算pid，权重和作为底盘电机的误差值
					motor_SetSpeed(middle_speed - pid_motor.p_out,middle_speed + pid_motor.p_out);
					break;
				case MOTOR_State_Stop:// 停止状态
					motor_Stop();
					stop_flag = 1;
					break;
				default:
					break;
			}
			if(stop_flag)
			{
				break;
			}
			osDelay(1);
		}
	}
}
