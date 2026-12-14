#include "pid.h"

// pid初始化
void pid_Init(PID* pid,float kp,float ki,float kd,int max_out)
{
	pid->kp = kp;
	pid->ki = ki;
	pid->kd = kd;
	pid->error = 0;
	pid->last_error = 0;
	pid->sum_error = 0;
	pid->p_out = 0;
	pid->max_out = max_out;
}

// pid计算
void pid_Calc(PID* pid,int error)
{
	pid->last_error = pid->error;
	pid->error = error;
	pid->sum_error += error;
	
	pid->p_out = pid->kp * pid->error + pid->ki * pid->sum_error + pid->kd * (pid->error - pid->last_error);
	
	// 输出限幅
	if(pid->p_out > pid->max_out)
	{
		pid->p_out = pid->max_out;
	}
	else if(pid->p_out < -pid->max_out)
	{
		pid->p_out = -pid->max_out;
	}
}

