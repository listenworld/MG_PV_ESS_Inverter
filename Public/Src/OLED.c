/*
 * OLED.c
 *
 *  Created on: Dec 27, 2024
 *      Author: lilang
 *
 *	revised in: April 31, 2025
 *		Reviser: Qxb
 */


/***********************************
	本驱动文件仅适配HAL库版本
***********************************/
#include "stm32g4xx_hal.h"
#include "OLED_Font.h"	 					//字库文件
#include "OLED.h"									//声明
#include "stdio.h"
#include <string.h>

/**
  * @brief  向OLED写入命令
  * @param  command 要发送的命令字节
  */
void OLED_WriteCommand(uint8_t command)
{
	HAL_I2C_Mem_Write(&IICx, OLED_DEVADDR, OLED_CMDADDR, I2C_MEMADD_SIZE_8BIT, &command, 1, 1);
}

/**
  * @brief  向OLED写入数据
  * @param  Data 要发送的数据字节
  */
void OLED_WriteData(uint8_t Data)
{
	HAL_I2C_Mem_Write(&IICx, OLED_DEVADDR, OLED_DATAADDR, I2C_MEMADD_SIZE_8BIT, &Data, 1, 1);
}

/**
  * @brief  OLED初始化配置
  * @note   执行上电延时，发送初始化命令序列，配置显示参数并开启显示
  */
void OLED_Init(void)
{
	uint16_t i,j;
	for (i = 0; i < 1000; i++)			//上电延时
	{
		for (j = 0; j < 1000; j++);
	}

	OLED_WriteCommand(0xAE);	//关闭显示

	OLED_WriteCommand(0xD5);	//设置显示时钟分频比/振荡器频率
	OLED_WriteCommand(0x80);

	OLED_WriteCommand(0xA8);	//设置多路复用率
	OLED_WriteCommand(0x3F);

	OLED_WriteCommand(0xD3);	//设置显示偏移
	OLED_WriteCommand(0x00);

	OLED_WriteCommand(0x40);	//设置显示开始行

	OLED_WriteCommand(0xA1);	//设置左右方向，0xA1正常 0xA0左右反置

	OLED_WriteCommand(0xC8);	//设置上下方向，0xC8正常 0xC0上下反置

	OLED_WriteCommand(0xDA);	//设置COM引脚硬件配置
	OLED_WriteCommand(0x12);

	OLED_WriteCommand(0x81);	//设置对比度控制
	OLED_WriteCommand(0xCF);

	OLED_WriteCommand(0xD9);	//设置预充电周期
	OLED_WriteCommand(0xF1);

	OLED_WriteCommand(0xDB);	//设置VCOMH取消选择级别
	OLED_WriteCommand(0x30);

	OLED_WriteCommand(0xA4);	//设置整个显示打开/关闭

	OLED_WriteCommand(0xA6);	//设置正常/倒转显示

	OLED_WriteCommand(0x8D);	//设置充电泵
	OLED_WriteCommand(0x14);

	OLED_WriteCommand(0xAF);	//开启显示

}
/**
  * @brief  设置OLED显示起始位置
  * @param  x 列地址（0~127）
  * @param  y 页地址（0~7）
  */
void OLED_SetCursor(uint8_t x,uint8_t y)
{
	OLED_WriteCommand(0xB0|y);
	OLED_WriteCommand(0x10|((x&0xF0)>>4));
	OLED_WriteCommand(0x00|(x&0x0F));
}

/**
  * @brief  清空OLED显存缓冲区
  * @note   将整个显存填充为0x00，需调用OLED_Update刷新显示
  */
void OLED_Clear(void)
{
    // 直接清零整块连续内存（8行×128列=1024字节）
    memset(OLED_Buffer, 0, 8 * 128);
}

/**
  * @brief  刷新OLED显示内容
  * @note   将显存缓冲区数据批量写入OLED显示RAM
  */
void OLED_Update(void)
{
    for(uint8_t i=0; i<8; i++)
    { 
		// 设置第i页的起始位置
        OLED_SetCursor(0, i); 
        // 一次性传输当前页的128字节数据
		HAL_I2C_Mem_Write(&IICx, OLED_DEVADDR, OLED_DATAADDR, I2C_MEMADD_SIZE_8BIT, OLED_Buffer[i], 128, 100);
   }
	
//	for(uint8_t i=0;i<8;i++)  // 8页
//	{
//		OLED_SetCursor(0,i);   // 每页设置一次光标
//		for(uint8_t j=0;j<128;j++)  // 128列
//		{
//			OLED_WriteData(OLED_Buffer[i][j]);  // 逐字节写入
//		}
//	}
}

/**
  * @brief  在指定位置显示单个ASCII字符
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Char 要显示的ASCII字符（支持空格到~的可见字符）
  */
void OLED_Char(uint8_t x,uint8_t y,char Char)
{
		OLED_Image(x,y,8,16,OLED_F8x16[Char-' ']);
}

/**
  * @brief  在指定位置显示字符串
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  string 要显示的C风格字符串（以'\0'结尾）
  */
void OLED_string(uint8_t x,uint8_t y,char *string)
{
	for(uint8_t i=0;string[i]!='\0';i++)
	{
		OLED_Char(x+i*8,y,string[i]);
	}
}
/**
  * @brief  在指定位置显示图像
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Width 图像宽度（像素）
  * @param  High 图像高度（像素）
  * @param  Img 图像数据指针（按垂直8像素分页存储）
  */
void OLED_Image(uint8_t x,uint8_t y,uint8_t Width,uint8_t High,const uint8_t *Img)
{
	uint8_t i = 0, j = 0;
	int16_t Page, Shift;

	/*将图像所在区域清空*/
	OLED_ClearArea(x, y, Width, High);

	/*遍历指定图像涉及的相关页*/
	/*(Height - 1) / 8 + 1的目的是Height / 8并向上取整*/
	for (j = 0; j < (High - 1) / 8 + 1; j ++)
	{
		/*遍历指定图像涉及的相关列*/
		for (i = 0; i < Width; i ++)
		{
			if (x + i >= 0 && x + i <= 127)		//超出屏幕的内容不显示
			{
				/*负数坐标在计算页地址和移位时需要加一个偏移*/
				Page = y / 8;
				Shift = y % 8;
				if (y < 1)
				{
					Page -= 1;
					Shift += 8;
				}

				if (Page + j >= 0 && Page + j <= 7)		//超出屏幕的内容不显示
				{
					/*显示图像在当前页的内容*/
					OLED_Buffer[Page + j][x + i] |= Img[j * Width + i] << (Shift);
				}

				if (Page + j + 1 >= 0 && Page + j + 1 <= 7)		//超出屏幕的内容不显示
				{
					/*显示图像在下一页的内容*/
					OLED_Buffer[Page + j + 1][x + i] |= Img[j * Width + i] >> (8 - Shift);
				}
			}
		}
	}
}
/**
  * @brief  在指定位置显示中文字符
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Chinese 中文字符串（需GB2312编码）
  * @note   每个汉字尺寸为16x16像素，需预存字库
  */
void OLED_Chinese(uint8_t x, uint8_t y, char *Chinese)
{
	char SigleChinese[4] = {0};
	uint8_t pChinese = 0;
	uint8_t pIndex;

	for (uint8_t i = 0; Chinese[i] != '\0'; i ++)
	{
		SigleChinese[pChinese] = Chinese[i];
		pChinese ++;

		if (pChinese >= 3)
		{
			pChinese = 0;

			{
			for (pIndex = 0; strcmp(Chinese16x16[pIndex].Index, "") != 0; pIndex ++)
				if (strcmp(Chinese16x16[pIndex].Index, SigleChinese) == 0)
				{
					break;
				}
			}
			OLED_Image(x + ((i + 1) / 3 - 1) * 16, y, 16, 16, Chinese16x16[pIndex].Data);
		}
	}
}
/**
  * @brief  显示无符号十进制整数
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  num 要显示的无符号整数（0~4294967295）
  */
void OLED_Unsigned_Num(uint8_t x,uint8_t y,uint32_t num)
{
	char Data[6]= {0};
	sprintf(Data , "%u" , num);
	OLED_string(x,y,Data);
}

/**
  * @brief  显示有符号十进制整数
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  num 要显示的有符号整数（-2147483648~2147483647）
  */
void OLED_Signed_Num(uint8_t x,uint8_t y,int32_t num)
{
	char Data[6]= {0};	
	sprintf(Data , "%d" , num);
	OLED_string(x,y,Data);
}
/**
  * @brief  显示浮点数（保留两位小数）
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Fnum 要显示的浮点数（范围±999999.99）
  */
void OLED_FNum1(uint8_t x,uint8_t y,float Fnum)
{
	char Data[6]= {0};
	sprintf(Data , "%.1f" , Fnum);
	OLED_string(x,y,Data);
}
/**
  * @brief  显示浮点数（保留两位小数）
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Fnum 要显示的浮点数（范围±999999.99）
  */
void OLED_FNum2(uint8_t x,uint8_t y,float Fnum)
{
	char Data[6]= {0};
	sprintf(Data , "%.2f" , Fnum);
	OLED_string(x,y,Data);
}




/**
  * @brief  计算整数次幂（辅助函数）
  * @param  X 基数
  * @param  Y 指数
  * @return X的Y次幂计算结果
  */
uint32_t OLED_Pow(uint32_t X, uint32_t Y)
{
	uint32_t Result = 1;
	while (Y--)
	{
		Result *= X;
	}
	return Result;
}

/**
  * @brief  显示十六进制数
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Number 要显示的数值（0~0xFFFFFFFF）
  * @param  Length 显示位数（1~8）
  */
void OLED_HexNum(uint8_t x, uint8_t y, uint32_t Number, uint8_t Length)
{
	uint8_t i, SingleNumber;
	for (i = 0; i < Length; i++)
	{
		SingleNumber = Number / OLED_Pow(16, Length - i - 1) % 16;
		if (SingleNumber < 10)
		{
			OLED_Char(x + i * 8, y, SingleNumber + '0');
		}
		else
		{
			OLED_Char(x + i * 8, y, SingleNumber - 10 + 'A');
		}
	}
}
/**
  * @brief  显示二进制数
  * @param  x 列起始位置（0~127）
  * @param  y 页起始位置（0~7）
  * @param  Number 要显示的数值（0~0xFFFFFFFF）
  * @param  Length 显示位数（1~32）
  */
void OLED_BinNum(uint8_t x, uint8_t y, uint32_t Number, uint8_t Length)
{
	uint8_t i;
	for (i = 0; i < Length; i++)							
	{
		OLED_Char(x+i* 8, y, Number / OLED_Pow(2, Length - i - 1) % 2 + '0');
	}
}

/**
  * @brief  在指定坐标绘制像素点
  * @param  x 列坐标（0~127）
  * @param  y 行坐标（0~63）
  */
void OLED_DrawPoint(uint8_t x,uint8_t y)
{
	OLED_Buffer[y/8][x]|=0x01<<(y%8);
}
/**
  * @brief  反转指定显示区域
  * @param  x 区域起始列（0~127）
  * @param  y 区域起始行（0~63）
  * @param  Width 区域宽度（1~128）
  * @param  Height 区域高度（1~64）
  */
void OLED_ReverseArea(uint8_t x, uint8_t y, uint8_t Width, uint8_t Height)
{
	uint8_t i, j;

	/*参数检查，保证指定区域不会超出屏幕范围*/
	if (x > 127) {return;}
	if (y > 63) {return;}
	if (x + Width > 128) {Width = 128 - x;}
	if (y + Height > 64) {Height = 64 - y;}

	for (j = y; j < y + Height; j ++)		//遍历指定页
	{
		for (i = x; i < x + Width; i ++)	//遍历指定列
		{
			OLED_Buffer[j / 8][i] ^= 0x01 << (j % 8);	//将显存数组指定数据取反
		}
	}
}

/**
  * @brief  清除指定显示区域
  * @param  X 区域起始列（允许负值，自动截断）
  * @param  Y 区域起始行（允许负值，自动截断）
  * @param  Width 区域宽度
  * @param  Height 区域高度
  */
void OLED_ClearArea(int16_t X, int16_t Y, uint8_t Width, uint8_t Height)
{
	int16_t i, j;

	for (j = Y; j < Y + Height; j ++)		//遍历指定页
	{
		for (i = X; i < X + Width; i ++)	//遍历指定列
		{
			if (i >= 0 && i <= 127 && j >=0 && j <= 63)				//超出屏幕的内容不显示
			{
				OLED_Buffer[j / 8][i] &= ~(0x01 << (j % 8));	//将显存数组指定数据清零
			}
		}
	}
}


/**
  * 函    数：OLED画线
  * 参    数：X0 指定一个端点的横坐标，范围：-32768~32767，屏幕区域：0~127
  * 参    数：Y0 指定一个端点的纵坐标，范围：-32768~32767，屏幕区域：0~63
  * 参    数：X1 指定另一个端点的横坐标，范围：-32768~32767，屏幕区域：0~127
  * 参    数：Y1 指定另一个端点的纵坐标，范围：-32768~32767，屏幕区域：0~63
  * 返 回 值：无
  * 说    明：调用此函数后，要想真正地呈现在屏幕上，还需调用更新函数
  */
void OLED_DrawLine(int16_t X0, int16_t Y0, int16_t X1, int16_t Y1)
{
	int16_t x, y, dx, dy, d, incrE, incrNE, temp;
	int16_t x0 = X0, y0 = Y0, x1 = X1, y1 = Y1;
	uint8_t yflag = 0, xyflag = 0;
	
	if (y0 == y1)		//横线单独处理
	{
		/*0号点X坐标大于1号点X坐标，则交换两点X坐标*/
		if (x0 > x1) {temp = x0; x0 = x1; x1 = temp;}
		
		/*遍历X坐标*/
		for (x = x0; x <= x1; x ++)
		{
			OLED_DrawPoint(x, y0);	//依次画点
		}
	}
	else if (x0 == x1)	//竖线单独处理
	{
		/*0号点Y坐标大于1号点Y坐标，则交换两点Y坐标*/
		if (y0 > y1) {temp = y0; y0 = y1; y1 = temp;}
		
		/*遍历Y坐标*/
		for (y = y0; y <= y1; y ++)
		{
			OLED_DrawPoint(x0, y);	//依次画点
		}
	}
	else				//斜线
	{
		/*使用Bresenham算法画直线，可以避免耗时的浮点运算，效率更高*/
		/*参考文档：https://www.cs.montana.edu/courses/spring2009/425/dslectures/Bresenham.pdf*/
		/*参考教程：https://www.bilibili.com/video/BV1364y1d7Lo*/
		
		if (x0 > x1)	//0号点X坐标大于1号点X坐标
		{
			/*交换两点坐标*/
			/*交换后不影响画线，但是画线方向由第一、二、三、四象限变为第一、四象限*/
			temp = x0; x0 = x1; x1 = temp;
			temp = y0; y0 = y1; y1 = temp;
		}
		
		if (y0 > y1)	//0号点Y坐标大于1号点Y坐标
		{
			/*将Y坐标取负*/
			/*取负后影响画线，但是画线方向由第一、四象限变为第一象限*/
			y0 = -y0;
			y1 = -y1;
			
			/*置标志位yflag，记住当前变换，在后续实际画线时，再将坐标换回来*/
			yflag = 1;
		}
		
		if (y1 - y0 > x1 - x0)	//画线斜率大于1
		{
			/*将X坐标与Y坐标互换*/
			/*互换后影响画线，但是画线方向由第一象限0~90度范围变为第一象限0~45度范围*/
			temp = x0; x0 = y0; y0 = temp;
			temp = x1; x1 = y1; y1 = temp;
			
			/*置标志位xyflag，记住当前变换，在后续实际画线时，再将坐标换回来*/
			xyflag = 1;
		}
		
		/*以下为Bresenham算法画直线*/
		/*算法要求，画线方向必须为第一象限0~45度范围*/
		dx = x1 - x0;
		dy = y1 - y0;
		incrE = 2 * dy;
		incrNE = 2 * (dy - dx);
		d = 2 * dy - dx;
		x = x0;
		y = y0;
		
		/*画起始点，同时判断标志位，将坐标换回来*/
		if (yflag && xyflag){OLED_DrawPoint(y, -x);}
		else if (yflag)		{OLED_DrawPoint(x, -y);}
		else if (xyflag)	{OLED_DrawPoint(y, x);}
		else				{OLED_DrawPoint(x, y);}
		
		while (x < x1)		//遍历X轴的每个点
		{
			x ++;
			if (d < 0)		//下一个点在当前点东方
			{
				d += incrE;
			}
			else			//下一个点在当前点东北方
			{
				y ++;
				d += incrNE;
			}
			
			/*画每一个点，同时判断标志位，将坐标换回来*/
			if (yflag && xyflag){OLED_DrawPoint(y, -x);}
			else if (yflag)		{OLED_DrawPoint(x, -y);}
			else if (xyflag)	{OLED_DrawPoint(y, x);}
			else				{OLED_DrawPoint(x, y);}
		}	
	}
}


