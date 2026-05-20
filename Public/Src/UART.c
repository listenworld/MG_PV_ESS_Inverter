/*
 * UART.c
 *
 *  Created on: Mar  10, 2025
 *      Founder: lilang
 *
 *	revised in: April 1, 2025
 *		Reviser: Qxb
 */


/***********************************
	本驱动文件仅适配HAL库版本
***********************************/
#include "UART.h"


/**
  * @brief  串口发送一个字节
  * @param  Byte: 要发送的一个字节（0x00~0xFF）
  * @retval 无
  * @note   通过USART1发送单个字节，超时时间10ms
  *         依赖HAL库UART发送函数HAL_UART_Transmit
  */
void Serial_SendByte(uint8_t Byte)
{
	HAL_UART_Transmit(&UART_HANDLE, &Byte ,1,10);
}

/**
  * @brief  串口发送字符串
  * @param  String: 要发送的字符串（以'\0'结尾）
  * @retval 无
  * @note   1. 自动计算字符串长度并发送
  *         2. 超时时间10ms
  *         3. 依赖strlen函数和HAL_UART_Transmit
  */
void Serial_SendString(char *String)
{
	HAL_UART_Transmit(&UART_HANDLE,(uint8_t *)String,strlen(String),10);
}

/**
  * @brief  串口发送数组
  * @param  Array: 要发送的数组首地址
  * @param  Length: 要发送的字节数
  * @retval 无
  * @note   1. 发送指定长度的字节数组
  *         2. 超时时间10ms
  *         3. 依赖HAL库UART发送函数HAL_UART_Transmit
  */
void Serial_SendArray(uint8_t *Array, uint16_t Length)
{
	HAL_UART_Transmit(&UART_HANDLE,Array,Length,10);
}

/**
  * @brief  VOFA+ FireWater格式数据发送
  * @param  format: 格式化字符串（与printf格式兼容）
  * @param  ...: 可变参数列表（与格式化字符串匹配）
  * @retval 无
  * @note   1. 采用VOFA+ FireWater协议（文本格式+换行符结尾）
  *         2. 最大支持99字节数据（含换行符）
  *         3. 自动在字符串后添加换行符'\n'
  *         4. 依赖vsnprintf函数进行格式化
  *         5. 超时时间10ms
  */
void Vofa_FireWater(const char *format, ...)
{
    char buffer[100]; // 定义足够大的缓冲区存储格式化后的字符串
    va_list args;
    va_start(args, format);
    // 格式化可变参数到缓冲区
    vsnprintf(buffer, sizeof(buffer), format, args);
    va_end(args);
    // 拼接换行符（符合数据格式中换行不可省略的要求）
    strcat(buffer, "\n");
    // 调用串口发送字符串函数发送数据
    Serial_SendString(buffer);
}



/**
  * @brief  VOFA+ JustFloat格式多通道数据发送
  * @param  num: 浮点数个数（1~8）
  * @param  ...: 可变参数列表（double类型，自动转换为float）
  * @retval 无
  * @note   1. 采用VOFA+ JustFloat协议（二进制浮点数格式）
  *         2. 最大支持8个通道浮点数
  *         3. 帧尾固定为0x00 0x00 0x80 0x7f
  *         4. 先发送数据区，后发送帧尾
  *         5. 每个浮点数4字节，数据区总大小=num*4字节
  *         6. 超时时间10ms
  */
void Vofa_JustFloat(int num, ...)
{
    if(num > 8)return;	//发送数据个数上限，可修改
	va_list link;
	//从num存储数据
	va_start(link, num);
    // 定义数据结构
    float fdata[8];//发送数据个数上限，可修改
    unsigned char tail[4] = {0x00, 0x00, 0x80, 0x7f};//尾帧

	for (uint8_t i = 0; i < num; i++)
	{	// 不断取出可变参数
		fdata[i] = (float)va_arg(link, double );
	}
    // 发送浮点数数组
    Serial_SendArray((uint8_t *)fdata, 4 * num);
    // 发送帧尾
    Serial_SendArray(tail, 4);
	// 销毁数据
	va_end(link);
}



/**
  * @brief  VOFA+ RawData格式单字节数据发送
  * @param  Byte: 要发送的一个字节（0x00~0xFF）
  * @retval 无
  * @note   1. 采用VOFA+ RawData协议（原始字节流）
  *         2. 直接发送单字节数据
  *         3. 超时时间10ms
  *         4. 依赖HAL库UART发送函数HAL_UART_Transmit
  */
void Vofa_RawData(uint8_t Byte)
{
	HAL_UART_Transmit(&UART_HANDLE, &Byte ,1,10);
}

/*----------------------------------------------------------------------------------*/
/*--------------------------------	Custom Function	--------------------------------*/
/*----------------------------------------------------------------------------------*/
//串口接收函数按需修改
//注意接收数据类型，进行对应处理

volatile char udebug[100];
uint8_t udebug_len = 0;

/**
  * @brief  串口接收一个字节
  * @param  Byte: 要发送的一个字节（0x00~0xFF）
  * @retval 无
  * @note   通过USART1发送单个字节，超时时间10ms
  *         依赖HAL库UART发送函数HAL_UART_Receive
  *         轮询或阻塞时触发
  */
void Serial_AcceptByte(uint8_t Byte)
{
		HAL_UART_Receive(&UART_HANDLE,&Byte,1,10);
}
/**
  * @brief  串口首次等待接收中断触发函数
  * @retval 无
  * @note   需要首次执行
  */
void Serial_FirstAccept_IT(void)
{
		HAL_UART_Receive_IT(&UART_HANDLE,(uint8_t*)&udebug,1);
}

/**
  * @brief  串口接收完成中断回调函数
  * @param  huart: UART句柄指针
  * @retval 无
  * @note   1. HAL库标准回调函数，自动调用
  *         2. 收到换行符'\n'时回显已接收数据
  *         3. 支持连续接收，缓冲区满或收到结束符时处理
  *         4. 依赖HAL_UART_Transmit发送回显数据
  */
void HAL_UART_RxCpltCallback(UART_HandleTypeDef *huart)
{
    if (huart->Instance == USART1) // 确认是目标串口（如USART1）的中断
    { 
		if (udebug[udebug_len] == '\n') 
        {
            HAL_UART_Transmit(&UART_HANDLE, (uint8_t*)udebug, udebug_len + 1, 10);
            udebug_len = 0;
        } else 
        {
            udebug_len++;
        }

        HAL_UART_Receive_IT(&UART_HANDLE, (uint8_t*)&udebug[udebug_len], 1);
		
    }
}
