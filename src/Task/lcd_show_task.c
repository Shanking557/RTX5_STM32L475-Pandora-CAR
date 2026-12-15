#include "car.h"

extern uint8_t process_complete_flag;// 1:解析完成 0:解析未完成
extern uint8_t maixcam_category;// 接收到的植物的种类 a:金枝玉叶 b:吉利红 c:仙人球 d:薄荷草 e:绿萝
char plant_name[40];// 需要显示的植物名字

void lcd_Show_task(void* param)
{
	LCD_Init();// LCD显示屏初始化
	if(!font_init())// 字库初始化(内部包含初始化Flash)
    {
        // 如果返回0，说明字库有问题
        LCD_ShowString(30, 30, 200, 16, 16, "Font Error!");
    }
    else
    {
        // 字库正常，可以清屏准备显示
        LCD_Clear(WHITE); 
    }
	
	while(1)
	{
		if(process_complete_flag == 1)// 解析完成(带滤波)
		{
			osSemaphoreRelease(Car_ContinueDriving_Semaphore);// 告诉小车可以继续行驶
		
			if(maixcam_category == 'a')// 金枝玉叶
			{
				strcpy(plant_name,"\xBD\xF0\xD6\xA6\xD3\xF1\xD2\xB6"); /* GBK: 金枝玉叶 */
			}
			else if(maixcam_category == 'b')// 吉利红
			{
				strcpy(plant_name,"\xBC\xAA\xC0\xFB\xBA\xEC"); /* GBK: 吉利红 */
			}
			else if(maixcam_category == 'c')// 仙人球
			{
				strcpy(plant_name,"\xCF\xC9\xC8\xCB\xC7\xF2"); /* GBK: 仙人球 */
			}
			else if(maixcam_category == 'd')// 薄荷草
			{
				strcpy(plant_name,"\xB1\xA1\xBA\xC9\xB2\xDD"); /* GBK: 薄荷草 */
			}
			else if(maixcam_category == 'e')// 绿萝
			{
				strcpy(plant_name,"\xC2\xCC\xC2\xDC"); /* GBK: 绿萝 */
			}
			
			if(crossing_cnt == 1)// 第一个路口
			{
				Show_Str(30, 20, 200, 32, (uint8_t*)plant_name, 32);
			}
			else if(crossing_cnt == 2)// 第二个路口
			{
				Show_Str(30, 60, 200, 32, (uint8_t*)plant_name, 32);
			}
			else if(crossing_cnt == 3)// 第三个路口
			{
				Show_Str(30, 100, 200, 32, (uint8_t*)plant_name, 32);
			}
		}
		osDelay(1);
	}
}
