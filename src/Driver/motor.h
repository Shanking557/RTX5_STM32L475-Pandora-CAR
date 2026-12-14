#ifndef __MOTOR_H__
#define __MOTOR_H__

#include "main.h"
#include "cmsis_os2.h"
#include "math.h"
#include "stdlib.h"

#define MOTOR_LEFT 0 // 左边的轮子
#define MOTOR_RIGHT 1 // 右边的轮子

// 电机PID参数
#define KP_MOTOR 0.22
#define KI_MOTOR 0
#define KD_MOTOR 0

#define MOTOR_PWM_PSC 80 - 1 // 预分频值
#define MOTOR_PWM_ARR 1000 - 1 // 自动重装值

// 电机运行状态类型
typedef enum
{
	MOTOR_State_Stop = 0, // 电机停止状态
	MOTOR_State_Running, // 电机运行状态
	MOTOR_State_Prestart, // 电机预启动状态
	MOTOR_State_Crossing // 小车碰到十字路口的电机状态
}Motor_State;

// 电机控制结构体
typedef struct
{
	Motor_State motor_state; // 电机状态
}Motor_Control_Typedef;

extern TIM_HandleTypeDef htim15;

void motor_Init(void);
void motor_SetDuty(uint8_t location,int8_t target_duty);
void motor_SetSpeed(int8_t left_speed,int8_t right_speed);
void motor_Stop(void);

#endif
