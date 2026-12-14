#ifndef __PID_H__
#define __PID_H__

#include "main.h"

// pid结构体
typedef struct
{
	// PID参数
	float kp;
	float ki;
	float kd;
	
	// 误差值
	int error;
	int sum_error;
	int last_error;
	
	// 最大输出
	int max_out;
	
	// 输出值
	int p_out;
}PID;

void pid_Init(PID* pid,float kp,float ki,float kd,int max_out);// pid初始化
void pid_Calc(PID* pid,int error);// pid计算

#endif
