#ifndef __CAR_H__
#define __CAR_H__

// 小车整车资源头文件
// 整车资源(变量)放在car.h中，其余的各个模块用的资源放置在各个模块的.h中

#include "cmsis_os2.h" 
#include "main.h"
#include "stdlib.h"
#include "stdio.h"
#include "string.h"
#include "LED.h" // LED灯
#include "LCD.h" // lcd屏幕
#include "motor.h" // 电机驱动
#include "maixcam.h" // 摄像头数据接收
#include "irtracking.h" // 循迹
#include "text.h" // 字模库头文件
#include "buzzer.h"// 蜂鸣器头文件
#include "pid.h"// pid头文件
#include "Usart.h"

extern osSemaphoreId_t Key0_Semaphore;// 按键按下的信号量
extern osSemaphoreId_t Car_irtracking_Start_Semaphore;// 小车开始循迹信号量
extern osSemaphoreId_t Car_ContinueDriving_Semaphore;// 小车继续行驶的信号量
extern osSemaphoreId_t Car_Crossing_Complete_Semaphore;// 小车十字路口循迹完成的信号量
extern osSemaphoreId_t maixcam_DataReady_Semaphore;// 摄像头数据准备就绪信号量
extern osSemaphoreId_t buzzer_Semaphore;// 蜂鸣器控制信号量(节点处响)
extern osSemaphoreId_t LCD_writer;// 显示陀螺仪数据的信号量

extern uint8_t crossing_cnt;// 路口数
extern PID pid_motor;// 底盘两个电机的pid结构体
extern Motor_Control_Typedef motor_control;// 电机控制结构体

#endif
