/**********************************************************************************************************************
 * \file hal_uart.h
 * \brief 串口 HAL 层接口：与具体芯片、板卡无关的统一串口操作。
 *
 * 应用只调用本层；本层再调用 BSP 层，BSP 层使用 iLLD。
 *********************************************************************************************************************/
#ifndef HAL_UART_H
#define HAL_UART_H

#include "Ifx_Types.h"

#include "BSP/BspUart.h"

#define HAL_UART_WAIT_FOREVER   (0xFFFFFFFFu)

/* 初始化串口，成功返回 TRUE */
boolean HalUart_Init(uint32 baud);

/* 发送数据，返回实际写入的字节数 */
uint32 HalUart_Write(const uint8 *data, uint32 len);

/* 发送字符串，返回实际写入的字节数 */
uint32 HalUart_WriteString(const char *str);

/* 接收一个字节，超时返回 FALSE */
boolean HalUart_ReadByte(uint8 *byte, uint32 timeoutMs);

/* 接收指定长度，返回实际收到的字节数 */
uint32 HalUart_Read(uint8 *data, uint32 len, uint32 timeoutMs);

/* 查询发送 FIFO 是否能立即容纳 len 个字节 */
boolean HalUart_CanWrite(uint32 len);

#endif /* HAL_UART_H */
