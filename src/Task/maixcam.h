#ifndef __MAIXCAM_H__
#define __MAIXCAM_H__

#include "main.h"
#include "cmsis_os2.h"
#include "string.h"
#include "text.h"
#include "Usart.h"

#define MAIXCAM_BUFFER_SIZE 128
#define FILTER_MAX_COUNT 3 //有连续3次一样才算有效数据

extern UART_HandleTypeDef huart3;

extern uint8_t maixcam_Enable_RX_flag;// 开始接收的标志位，0:不接收 1:接收


#endif
