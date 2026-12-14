// maixcam串口通信
// 数据包格式(例):0.97e 0.40c 0.05b 0.02a 0.01d\r\n
#include "maixcam.h"
#include "car.h"
#define USART_Initialization		USART_3_Initialization
#define USART_Thread				USART_3_Thread
#define USART_Send					USART_3_Send
#define USART_Receive				USART_3_Receive
#define USART_Boudrate				USART_3_Boudrate
#define USART_RxBuffer				USART_3_RxBuffer
#define USART_TxBuffer				USART_3_TxBuffer

uint8_t maixcam_rx_byte;
uint16_t maixcam_rx_cnt = 0;
uint16_t maixcam_confidence = 0;// 接收到数据的置信度
uint8_t maixcam_category = '?';// 接收到的植物的种类 a:金枝玉叶 b:吉利红 c:仙人球 d:薄荷草 e:绿萝
uint8_t last_category = '?';// 上一次检测到的类别
uint8_t filter_count = 1;// 滤波计数器
uint8_t process_complete_flag;// 1:解析完成 0:解析未完成

void maixcam_Init(void)// 摄像头初始化
{
	USART_Initialization();
}

//		USART_Send(USART_RxBuffer,rxCount);
void maixcam_Control_task(void* param)// 摄像头控制任务
{
	maixcam_Init();// 摄像头初始化
	int maixcam_rx_cnt=0;
	
	while(1)
	{
		maixcam_rx_cnt = USART_Receive(USART_RxBuffer, osWaitForever);// 等待完整数据包
		process_complete_flag = 0;// 1:解析完成 0:解析未完成
		// 开始解析数据
		if(maixcam_Enable_RX_flag == 1)// 开始处理数据
		{
			for(int i = 4;i<maixcam_rx_cnt;i++)// i从4开始，防止数组越界
			{
				uint8_t ch = USART_RxBuffer[i];
				if(ch >= 'a' && ch <= 'e')// 发来的数据包，是根据置信度降序排列的
				{
					if(USART_RxBuffer[i-3] == '.')
					{
						uint8_t part1 = USART_RxBuffer[i-4];// 整数部分
						uint8_t part2 = USART_RxBuffer[i-2];// 小数点后第一位
						uint8_t part3 = USART_RxBuffer[i-1];// 小数点后第二位
						if(part1 >= '0' && part1 <= '9' && part2 >= '0' && part2 <= '9' && part3 >= '0' && part3 <= '9')
						{
							uint16_t temp_result = (part1 - '0')*100 + (part2 - '0')*10 + (part3 - '0');// 只有全是数字才计算
							if(temp_result >= 95)// 置信度>=95%才接收
							{
								// 滤波部分
								if(ch == last_category)
								{
									filter_count++;
								}
								else
								{
									filter_count = 1;
									last_category = ch;
								}
								if(filter_count >= FILTER_MAX_COUNT)
								{
									maixcam_confidence = temp_result;
									maixcam_category = ch;
									process_complete_flag = 1;// 解析完成标志位
									break;
								}
							}
						}
					}						
				}
			}
		}
		
		// 清空缓存区
		maixcam_rx_cnt = 0;
		memset(USART_RxBuffer,0,MAIXCAM_BUFFER_SIZE);
		
		osDelay(1);
	}
}
