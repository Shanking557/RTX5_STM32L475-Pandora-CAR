#ifndef __TEXT_H__
#define __TEXT_H__	  
//#include "fontupd.h"
#include "main.h"

// 正点原子字库在 W25Q128 中的固定起始地址
#define FONTINFOADDR 	1024*1024*2  

#define u8 uint8_t
#define u16 uint16_t
#define u32 uint32_t

//补全字库信息结构体(适配AC6)
typedef struct 
{
	u8 fontok;				//字库存在标志，0XAA
	u32 ugbkaddr;			//unigbk的地址
	u32 ugbksize;			//unigbk的大小
	u32 f12addr;			//gbk12地址
	u32 f12size;			//gbk12的大小
	u32 f16addr;			//gbk16地址
	u32 f16size;			//gbk16的大小
	u32 f24addr;			//gbk24地址
	u32 f24size;			//gbk24的大小
	u32 f32addr;			//gbk32地址
	u32 f32size;			//gbk32的大小
} __attribute__((packed)) _font_info;

extern _font_info ftinfo;

u8 font_init(void);
void Get_HzMat(unsigned char *code,unsigned char *mat,u8 size);		//得到汉字的点阵码
void Show_Font(u16 x,u16 y,u8 *font,u8 size);						//在指定位置显示一个汉字
void Show_Str(u16 x,u16 y,u16 width,u16 height,u8*str,u8 size);		//在指定位置显示一个字符串 
void Show_Str_Mid(u16 x,u16 y,u8*str,u8 size,u8 len);				//在指定宽度的中间显示字符串，
#endif
