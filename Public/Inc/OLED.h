/*
 * OLED.h
 *
 *  Created on: Dec 27, 2024
 *      Author: lilang
 */

#ifndef INC_OLED_H_
#define INC_OLED_H_

#include "main.h"

// extern I2C_HandleTypeDef hi2c1;
#define			IICx			hi2c1

#define		OLED_DEVADDR		0x78
#define		OLED_CMDADDR		0x00
#define		OLED_DATAADDR		0x40



void OLED_WriteCommand(uint8_t command);
void OLED_WriteData(uint8_t Data);
void OLED_Init(void);
void OLED_SetCursor(uint8_t x,uint8_t y);
void OLED_Clear(void);
void OLED_Char(uint8_t x,uint8_t y,char Char);
void OLED_string(uint8_t x,uint8_t y,char *string);
void OLED_Image(uint8_t x,uint8_t y,uint8_t Width,uint8_t High,const uint8_t *Img);
void OLED_Chinese(uint8_t x, uint8_t y, char *Chinese);
void OLED_Unsigned_Num(uint8_t x,uint8_t y,uint32_t num);
void OLED_Signed_Num(uint8_t x,uint8_t y,int32_t num);
void OLED_FNum1(uint8_t x,uint8_t y,float Fnum);
void OLED_FNum2(uint8_t x,uint8_t y,float Fnum);
uint32_t OLED_Pow(uint32_t X, uint32_t Y);
void OLED_HexNum(uint8_t x, uint8_t y, uint32_t Number, uint8_t Length);
void OLED_BinNum(uint8_t x, uint8_t y, uint32_t Number, uint8_t Length);
void OLED_Update(void);
void OLED_DrawPoint(uint8_t x,uint8_t y);
void OLED_DrawLine(int16_t X0, int16_t Y0, int16_t X1, int16_t Y1);




void OLED_ReverseArea(uint8_t x, uint8_t y, uint8_t Width, uint8_t Height);
void OLED_ClearArea(int16_t X, int16_t Y, uint8_t Width, uint8_t Height);


#endif /* INC_OLED_H_ */



