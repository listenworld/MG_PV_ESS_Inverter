/*
 * UART.h
 *
 *  Created on: Mar 10, 2025
 *      Author: lilang
 *	revised in: April 1, 2025
 *		Reviser: Qxb
 */

#ifndef INC_USART_H_
#define INC_USART_H_

#include "main.h"
#include <stdint.h>
#include <string.h>
#include <stdio.h>
#include <stdarg.h>



#define UART_HANDLE     huart1





#define VA_NUM_ARGS_IMPL(_1,_2,_3,_4,_5,_6,_7,_8,N,...) N
#define VA_NUM_ARGS(...) VA_NUM_ARGS_IMPL(__VA_ARGS__, 8,7,6,5,4,3,2,1,0)
#define Vofa_JustFloat_Send(...) Vofa_JustFloat(VA_NUM_ARGS(__VA_ARGS__), __VA_ARGS__)




extern UART_HandleTypeDef UART_HANDLE;
//发送字符串
void Serial_SendString(char *String);
//发送数组
void Serial_SendArray(uint8_t *Array, uint16_t Length);
//vofa发送函数
void Vofa_FireWater(const char *format, ...);
void Vofa_JustFloat(int num, ...);
void Vofa_RawData(uint8_t Byte);

#endif /* INC_UART_H_ */


