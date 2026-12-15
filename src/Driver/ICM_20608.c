#include "cmsis_os2.h"
#include "LED.h"
#include "stdio.h"
#include "string.h"
#include "inv_icm20608.h"
#include "icm20608.h"
#include "Usart.h"
#include "lcd.h"
extern short gyro[3], accel_short[3];
extern osSemaphoreId_t LCD_writer;
void usart1_niming_report(uint8_t fun, uint8_t* data, uint8_t len)
{
    uint8_t send_buf[32];
    uint8_t i;

    if(len > 28)return;	//最多28字节数据
    send_buf[len + 4] = 0;	//校验数置零
    send_buf[0] = 0XAA;	//帧头
    send_buf[1] = 0XAA;	//帧头
    send_buf[2] = fun;	//功能字
    send_buf[3] = len;	//数据长度
    for(i = 0; i < len; i++)send_buf[4 + i] = data[i];				//复制数据
    for(i = 0; i < len + 4; i++)send_buf[4 + len] += send_buf[i];	//计算校验和
//    USART_1_Send(send_buf, len + 5);
}
void icm20608_send_data(short aacx, short aacy, short aacz, short gyrox, short gyroy, short gyroz)
{
    uint8_t tbuf[18];
    tbuf[0] = (aacx >> 8) & 0XFF;
    tbuf[1] = aacx & 0XFF;
    tbuf[2] = (aacy >> 8) & 0XFF;
    tbuf[3] = aacy & 0XFF;
    tbuf[4] = (aacz >> 8) & 0XFF;
    tbuf[5] = aacz & 0XFF;
    tbuf[6] = (gyrox >> 8) & 0XFF;
    tbuf[7] = gyrox & 0XFF;
    tbuf[8] = (gyroy >> 8) & 0XFF;
    tbuf[9] = gyroy & 0XFF;
    tbuf[10] = (gyroz >> 8) & 0XFF;
    tbuf[11] = gyroz & 0XFF;
    tbuf[12] = 0; //无数据全部用0代替
    tbuf[13] = 0;
    tbuf[14] = 0;
    tbuf[15] = 0;
    tbuf[16] = 0;
    tbuf[17] = 0;
    usart1_niming_report(0X02, tbuf, 18); //传感器帧,0X02
}
void usart1_report_imu(short roll, short pitch, short yaw)
{
    uint8_t tbuf[12];
    tbuf[0] = (roll >> 8) & 0XFF;
    tbuf[1] = roll & 0XFF;
    tbuf[2] = (pitch >> 8) & 0XFF;
    tbuf[3] = pitch & 0XFF;
    tbuf[4] = (yaw >> 8) & 0XFF;
    tbuf[5] = yaw & 0XFF;
    tbuf[6] = 0;
    tbuf[7] = 0;
    tbuf[8] = 0;
    tbuf[9] = 0;
    tbuf[10] = 0;
    tbuf[11] = 0;
    usart1_niming_report(0X01, tbuf, 12); //状态帧,0X01
}
osSemaphoreId_t ICM20608_Data_Ready;
short temp;						//温度值
float pitch, roll, yaw; 		//欧拉角
void ICM_20608_com(void* argument)
{
    short aacx, aacy, aacz;		//加速度传感器原始数据
    short gyrox, gyroy, gyroz;	//陀螺仪原始数据
	
	ICM20608_Data_Ready = osSemaphoreNew(1, 0, NULL);
    while(mpu_mpl_init())
        osDelay(500);
    while(1)
    {
//读陀螺仪的备用方法		    MPU_Get_Accelerometer(&aacx,&aacy,&aacz);	//得到加速度传感器数据
//读陀螺仪的备用方法		    MPU_Get_Gyroscope(&gyrox,&gyroy,&gyroz);	//得到陀螺仪数据
        if(mpu_mpl_get_data(&pitch, &roll, &yaw) == 0)
        {
            temp = MPU_Get_Temperature();	//得到温度值
            icm20608_send_data(accel_short[0], accel_short[1], accel_short[2], 
									gyro[0], 	gyro[1], 		gyro[2]); 				//发送加速度+陀螺仪原始数据
            usart1_report_imu((int)(roll * 100), (int)(pitch * 100), (int)(yaw * 100));	//发送姿态角
			osSemaphoreRelease(ICM20608_Data_Ready);
        }
        osDelay(20);
    }

}
void ICM_20608_view (void *argument) 
{
	char str[40];
	osSemaphoreAcquire (LCD_writer, osWaitForever);
	POINT_COLOR = BLACK;				//设置字体为黑色
	LCD_ShowString(30, 100, 200, 16, 16, "temperature");
	LCD_ShowString(30, 120, 200, 16, 16, "roll");
	LCD_ShowString(30, 140, 200, 16, 16, "pitch");
	LCD_ShowString(30, 160, 200, 16, 16, "yaw");
	POINT_COLOR = BLUE;					//设置字体为蓝色
	osSemaphoreRelease(LCD_writer);
	while (1) 
	{
		osSemaphoreAcquire (ICM20608_Data_Ready, osWaitForever);
		osSemaphoreAcquire (LCD_writer, osWaitForever);
		LCD_ShowNum(30 + 80, 100, temp/100-20, 5, 16);	//显示temperature数据
		sprintf(str,"%10.4f",roll);
		LCD_ShowString(30 + 80, 120, 80, 16, 16, str);	//显示roll数据
		sprintf(str,"%10.4f",pitch);
		LCD_ShowString(30 + 80, 140, 80, 16, 16, str);	//显示pitch数据
		sprintf(str,"%10.4f",yaw);
		LCD_ShowString(30 + 80, 160, 80, 16, 16, str);	//显示yaw数据
		osSemaphoreRelease(LCD_writer);
		osDelay(10);
	}
}