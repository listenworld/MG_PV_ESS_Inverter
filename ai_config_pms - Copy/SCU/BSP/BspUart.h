/**********************************************************************************************************************
 * \file bsp_uart.h
 * \brief 串口 BSP 层接口：板级串口（ASCLIN4，P22.5 / P22.6）。
 *
 * 采用实例（handle）方式：上层通过 BspUart_GetDefault() 取得板上默认串口实例，
 * 再调用读写接口。
 *********************************************************************************************************************/
#ifndef BSP_UART_H
#define BSP_UART_H

#include "Ifx_Types.h"
#include "IfxAsclin_Asc.h"

#define BSP_UART_DEFAULT_BAUD   (9600u)
#define BSP_UART_WAIT_FOREVER   (0xFFFFFFFFu)

/* 软件 FIFO 大小（字节） */
#define BSP_UART_TX_BUFFER_SIZE     (256u)
#define BSP_UART_RX_BUFFER_SIZE     (64u)

/* 中断优先级，1~255，每个中断源不能重复 */
#define BSP_UART_INTPRIO_TX         (19u)
#define BSP_UART_INTPRIO_RX         (18u)
#define BSP_UART_INTPRIO_ER         (17u)

/* 单个串口的配置 */
typedef struct
{
    const IfxAsclin_Tx_Out *txPin;          /* TX 引脚描述符 */
    const IfxAsclin_Rx_In  *rxPin;          /* RX 引脚描述符 */
    IfxPort_OutputMode      txMode;
    IfxPort_InputMode       rxMode;
    IfxPort_PadDriver       padDriver;
    uint32                  baudrate;
    uint16                  txPriority;
    uint16                  rxPriority;
    uint16                  erPriority;
    IfxSrc_Tos              tos;
    void                   *txBuffer;
    Ifx_SizeT               txBufferSize;
    void                   *rxBuffer;
    Ifx_SizeT               rxBufferSize;
} BspUart_Config;

/* 串口实例 */
typedef struct
{
    IfxAsclin_Asc   asc;                    /* iLLD 驱动句柄 */
    BspUart_Config  config;                 /* 配置副本 */
    boolean         initialized;
} BspUart_Handle;

/* 取得板上默认串口实例 */
BspUart_Handle *BspUart_GetDefault(void);

/* 初始化板上默认串口，成功返回 TRUE */
boolean BspUart_InitDefault(uint32 baud);

/* 发送数据，返回实际写入的字节数 */
uint32 BspUart_Write(BspUart_Handle *handle, const uint8 *data, uint32 len);

/* 接收一个字节，超时返回 FALSE */
boolean BspUart_ReadByte(BspUart_Handle *handle, uint8 *byte, uint32 timeoutMs);

/* 接收指定长度，返回实际收到的字节数 */
uint32 BspUart_Read(BspUart_Handle *handle, uint8 *data, uint32 len, uint32 timeoutMs);

/* 查询发送 FIFO 是否能立即容纳 len 个字节 */
boolean BspUart_CanWrite(BspUart_Handle *handle, uint32 len);

#endif /* BSP_UART_H */
