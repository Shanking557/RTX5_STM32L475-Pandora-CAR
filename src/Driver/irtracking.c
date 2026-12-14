// 红外循迹模块，使用移动平均法(减去旧值，加上新值，总值和阈值进行比较)
#include "irtracking.h"

GPIO_TypeDef* IR_PORTS[8] = 
{
	IRTRACKING1_GPIO_Port,IRTRACKING2_GPIO_Port,IRTRACKING3_GPIO_Port,IRTRACKING4_GPIO_Port,
	IRTRACKING5_GPIO_Port,IRTRACKING6_GPIO_Port,IRTRACKING7_GPIO_Port,IRTRACKING8_GPIO_Port
};

uint16_t IR_PINS[8] = 
{
	IRTRACKING1_Pin,IRTRACKING2_Pin,IRTRACKING3_Pin,IRTRACKING4_Pin,
	IRTRACKING5_Pin,IRTRACKING6_Pin,IRTRACKING7_Pin,IRTRACKING8_Pin
};

uint8_t irtracking_history[8][WINDOW_SIZE] = {0};// 滑动窗口缓存：[8路传感器][窗口历史数据]
uint8_t irtracking_sums[8] = {0};// 每一路传感器当前的窗口累加和
uint8_t window_index = 0;// 滑动窗口的当前索引

IR_State_Typedef irtracking_state;// 八路循迹状态，读取到黑线为1，没有读到为0，从左到右(x8-x1)分别对应八路循迹
int8_t weight[8] = {-40,-25,-9,-4,4,9,25,40};// 八路循迹每一路的权重(从右到左赋值的权重)
int irtracking_weight_sum = 0;// 加权和
uint8_t irtracking_sensor_count = 0;// 读取到黑线的传感器的数量


void irtracking_GetData_task(void* param)// 循迹获取数据任务
{
	while(1)
	{
		uint8_t new_val;// 循迹获取到的新值
		uint8_t final_states[8]; // 暂存最终计算出的 0 或 1
		uint8_t current_all_bits = 0;// 暂存八路状态
		
		int temp_weight_sum = 0;
		int temp_sensor_count = 0;
		
        for(int i = 0; i < 8; i++)// 循环处理8路传感器
        {
            new_val = HAL_GPIO_ReadPin(IR_PORTS[i], IR_PINS[i]);// 读取当前传感器的新值            
            irtracking_sums[i] -= irtracking_history[i][window_index];// 先从总和里减去即将要被覆盖的那个旧值
            irtracking_history[i][window_index] = new_val;// 把新值存入历史数组
            irtracking_sums[i] += new_val;// 把新值加到总和里

			// 根据累加和判断当前状态
            if(irtracking_sums[i] > TRIGGER_THRESHOLD)
            {
                current_all_bits |= (1 << i);// 判定为黑，把位置1
				temp_sensor_count++;
				temp_weight_sum += weight[i];
            }
        }
		
		//更新窗口索引
		window_index++;
		window_index %= WINDOW_SIZE;
		
		// 更新值
		irtracking_state.all_bits = current_all_bits;
		irtracking_weight_sum = temp_weight_sum;
		irtracking_sensor_count = temp_sensor_count;
		
		osDelay(5);
	}
}
	