#ifndef __IRTRACKING_H__
#define __IRTRACKING_H__

#include "main.h"
#include "cmsis_os2.h"

#define WINDOW_SIZE 10 // 移动平均采样窗口大小
#define TRIGGER_THRESHOLD  WINDOW_SIZE/2 // 阈值大小，大于阈值判定为黑线

// 联合体所有的成员都起始地址是一样的，结构体的变量地址是一位一位排下去的
typedef union
{
	uint8_t all_bits;
	struct
	{
		uint8_t x1 :1;// :1表示位域，即只占1位的地址
		uint8_t x2 :1;
		uint8_t x3 :1;
		uint8_t x4 :1;
		uint8_t x5 :1;
		uint8_t x6 :1;
		uint8_t x7 :1;
		uint8_t x8 :1;
	}bit;
}IR_State_Typedef;

extern IR_State_Typedef irtracking_state;// 八路循迹状态
extern int irtracking_weight_sum;// 加权和
extern uint8_t irtracking_sensor_count;// 读取到黑线的传感器的数量

void irtracking_GetData_task(void* param);// 循迹获取数据任务

#endif
