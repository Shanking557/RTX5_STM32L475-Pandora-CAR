// 电机驱动代码
#include "motor.h"

void motor_Init(void)
{
//	TIM15->PSC = 80 - 1;// 计数频率1MHz
//	TIM15->ARR = 1000 - 1;// 1ms溢出一次
	__HAL_TIM_SET_PRESCALER(&htim15,MOTOR_PWM_PSC);
	__HAL_TIM_SET_AUTORELOAD(&htim15,MOTOR_PWM_ARR);
	
	HAL_TIM_PWM_Start(&htim15,TIM_CHANNEL_1);
	HAL_TIM_PWM_Start(&htim15,TIM_CHANNEL_2);
}


// 设置占空比
// location:选择哪个轮子
// target_duty:占空比目标值,范围是0%-100%,单位是"%"
void motor_SetDuty(uint8_t location,int8_t target_duty)
{
	// 占空比限幅
	if(target_duty >= 100)
	{
		target_duty = 100;
	}
	else if(target_duty <= 0)
	{
		target_duty = 0;
	}
	
	uint16_t myccr = (uint16_t)(target_duty / 100.0 * (TIM15->ARR + 1));
	if(location == MOTOR_LEFT)// 左轮
	{
//		TIM15->CCR1 = myccr;
		__HAL_TIM_SET_COMPARE(&htim15,TIM_CHANNEL_1,myccr);
	}
	else if(location == MOTOR_RIGHT)// 右轮
	{
//		TIM15->CCR2 = myccr;
		__HAL_TIM_SET_COMPARE(&htim15,TIM_CHANNEL_2,myccr);
	}
}


static void motor_SetRawSpeed(int8_t left_speed,int8_t right_speed)
{	
	// 设定方向
	if(left_speed < 0)// 电机反转
	{
		// 设定A是左轮
		HAL_GPIO_WritePin(MOTOR_AIN1_GPIO_Port,MOTOR_AIN1_Pin,GPIO_PIN_RESET);
		HAL_GPIO_WritePin(MOTOR_AIN2_GPIO_Port,MOTOR_AIN2_Pin,GPIO_PIN_SET);
	}
	else
	{
		HAL_GPIO_WritePin(MOTOR_AIN1_GPIO_Port,MOTOR_AIN1_Pin,GPIO_PIN_SET);
		HAL_GPIO_WritePin(MOTOR_AIN2_GPIO_Port,MOTOR_AIN2_Pin,GPIO_PIN_RESET);
	}
	motor_SetDuty(MOTOR_LEFT,abs(left_speed));// 设定速度
	
	if(right_speed < 0)
	{
		HAL_GPIO_WritePin(MOTOR_BIN1_GPIO_Port,MOTOR_BIN1_Pin,GPIO_PIN_RESET);
		HAL_GPIO_WritePin(MOTOR_BIN2_GPIO_Port,MOTOR_BIN2_Pin,GPIO_PIN_SET);
	}
	else
	{
		HAL_GPIO_WritePin(MOTOR_BIN1_GPIO_Port,MOTOR_BIN1_Pin,GPIO_PIN_SET);
		HAL_GPIO_WritePin(MOTOR_BIN2_GPIO_Port,MOTOR_BIN2_Pin,GPIO_PIN_RESET);
	}
	motor_SetDuty(MOTOR_RIGHT,abs(right_speed));// 设定速度
}


// 电机停止
/* Rewired chassis: channel A = left, B = right; positive means forward. */
void motor_SetSpeed(int8_t left_speed, int8_t right_speed)
{
    int left = left_speed;
    int right = right_speed;
    if (left > 100) left = 100;
    if (left < -100) left = -100;
    if (right > 100) right = 100;
    if (right < -100) right = -100;
    motor_SetRawSpeed((int8_t)left, (int8_t)right);
}

void motor_Stop(void)
{
	motor_SetSpeed(0,0);
}

